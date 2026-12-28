#include "UsbScreen.hpp"

#include <chrono>
#include <cstring>

namespace push {

using namespace usb;

bool FrameWriter::write(UsbPort& port, PushModel m, const uint8_t* header, int headerSize, const uint8_t* picture, int pictureSize) {
	const UsbIdentity id = port.identity();
	const bool right = (m == PushModel::Push2 || m == PushModel::Push3) && id.vendor == kVendor && id.product == productOf(m)
		&& id.part == kInterface && id.endpoint == kEndpoint && id.bulkOut;
	if (!right || !header || headerSize != kHeaderSize || std::memcmp(header, kHeader, kHeaderSize) || !picture || pictureSize != kFrameSize) {
		refused_.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	if (!port.bulk(header, kHeaderSize))
		return false;
	for (int at = 0; at < kFrameSize; at += kBlock)
		if (!port.bulk(picture + at, kBlock))
			return false;
	sent_.fetch_add(1, std::memory_order_relaxed);
	return true;
}

void encodeFrame(const uint8_t* rgb, uint8_t* frame) {
	for (int y = 0; y < kScreenHeight; y++) {
		uint8_t* line = frame + y * kLineSize;
		for (int x = 0; x < kScreenWidth; x++, rgb += 3) {
			const int v = (rgb[2] >> 3) << 11 | (rgb[1] >> 2) << 5 | rgb[0] >> 3;
			line[2 * x] = uint8_t(v), line[2 * x + 1] = uint8_t(v >> 8);
		}
		std::memset(line + 2 * kScreenWidth, 0, size_t(kLineSize - 2 * kScreenWidth));
		for (int i = 0; i < kLineSize; i++)
			line[i] ^= kMask[i & 3];
	}
}

void decodeFrame(const uint8_t* frame, uint8_t* rgb) {
	for (int y = 0; y < kScreenHeight; y++)
		for (int x = 0; x < kScreenWidth; x++, rgb += 3) {
			const uint8_t* p = frame + y * kLineSize + 2 * x;
			const int v = (p[0] ^ kMask[2 * x & 3]) | (p[1] ^ kMask[(2 * x + 1) & 3]) << 8;
			const int r = v & 31, g = v >> 5 & 63, b = v >> 11;
			rgb[0] = uint8_t(r << 3 | r >> 2), rgb[1] = uint8_t(g << 2 | g >> 4), rgb[2] = uint8_t(b << 3 | b >> 2);
		}
}

void ScreenLink::start(PushModel m, std::unique_ptr<UsbPort> port) {
	stop();
	model_ = m;
	port_ = std::move(port);
	if (!port_) {
		text_.store("the display is not driven on this system yet", std::memory_order_release);
		return;
	}
	stop_.store(false, std::memory_order_release);
	text_.store("looking for the display", std::memory_order_release);
	thread_ = std::thread([this] { loop(); });
}

void ScreenLink::stop() {
	stop_.store(true, std::memory_order_release);
	if (thread_.joinable())
		thread_.join();
	port_.reset();
	text_.store("off", std::memory_order_release);
}

void ScreenLink::show(const ScreenState& s) {
	states_[back_] = s;
	back_ = middle_.exchange(back_ | 4, std::memory_order_acq_rel) & 3;
}

void ScreenLink::loop() {
	using Clock = std::chrono::steady_clock;
	using std::chrono::milliseconds;
	quietThread();
	rgb_.assign(size_t(kScreenWidth) * kScreenHeight * 3, 0);
	frame_.assign(kFrameSize, 0);
	bool open = false, drawn = false;
	Clock::time_point tried{}, sentAt{};
	while (!stop_.load(std::memory_order_acquire)) {
		const Clock::time_point now = Clock::now();
		if (!open) {
			if (tried == Clock::time_point{} || now - tried >= milliseconds(2000)) {
				tried = now;
				const char* why = port_->open(model_);
				open = !why;
				drawn = false;
				text_.store(why ? why : "on", std::memory_order_release);
			}
			if (!open) {
				std::this_thread::sleep_for(milliseconds(50));
				continue;
			}
		}
		bool fresh = !drawn;
		if (middle_.load(std::memory_order_acquire) & 4) {
			front_ = middle_.exchange(front_, std::memory_order_acq_rel) & 3;
			fresh = true;
		}
		if (fresh) {
			drawScreen(states_[front_], rgb_.data());
			encodeFrame(rgb_.data(), frame_.data());
			drawn = true;
		}
		if (fresh || now - sentAt >= milliseconds(500)) {
			if (!writer_.write(*port_, model_, kHeader, kHeaderSize, frame_.data(), int(frame_.size()))) {
				port_->close();
				open = false;
				tried = now;
				text_.store("the display went away", std::memory_order_release);
				continue;
			}
			sentAt = now;
			std::this_thread::sleep_for(milliseconds(33));
		}
		else
			std::this_thread::sleep_for(milliseconds(8));
	}
	if (open)
		port_->close();
}

#if !defined(_WIN32) && !defined(__APPLE__)
std::unique_ptr<UsbPort> systemUsbPort() { return nullptr; }  // Linux: libusb would go here
void quietThread() {}
#endif

}  // namespace push
