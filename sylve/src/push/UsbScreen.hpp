#pragma once
// The display of the Push 2 and 3 over USB.
//
// A wrong message there can make the device unusable (the other headers and sizes are its
// firmware's and its tests'), so there is ONE function that writes: FrameWriter::write(). It lets
// through the documented header followed by exactly one picture, to a device whose vendor, product,
// interface and endpoint are the right ones, and refuses and counts everything else. The transports
// (UsbWindows.cpp, UsbMac.cpp, the false one of the tests) keep their bulk() private to it.
//
// Pure C++17 but for the transports. Numbers: docs_push23/SOURCES.md.
#include "Push23.hpp"
#include "Screen.hpp"

#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace push {

namespace usb {
constexpr uint16_t kVendor = 0x2982;
constexpr uint16_t kProduct2 = 0x1967;
constexpr uint16_t kProduct3 = 0x1969;
constexpr int kInterface = 0;
constexpr uint8_t kEndpoint = 0x01;
constexpr int kHeaderSize = 16;
constexpr uint8_t kHeader[kHeaderSize] = {0xFF, 0xCC, 0xAA, 0x88, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
constexpr int kLineSize = 2048;                         // 1920 of pixels, 128 unused
constexpr int kFrameSize = kLineSize * kScreenHeight;   // 327,680 = 640 blocks of 512
constexpr int kBlock = 16384;                           // one transfer
constexpr uint8_t kMask[4] = {0xE7, 0xF3, 0xE7, 0xFF};
constexpr uint16_t productOf(PushModel m) { return m == PushModel::Push2 ? kProduct2 : m == PushModel::Push3 ? kProduct3 : uint16_t(0); }
}  // namespace usb

/// What the opened device says of itself (its descriptors, not its name).
struct UsbIdentity {
	uint16_t vendor = 0, product = 0;
	int part = -1;  // the interface; not that word, a macro of windows.h
	uint8_t endpoint = 0;
	bool bulkOut = false;
};

/// A way to the device. One small file for each system.
class UsbPort {
public:
	virtual ~UsbPort() = default;
	/// Looks for the display of this model and opens it: nullptr when done, or why not (a few words).
	/// Only looks: no driver installed, nothing written.
	virtual const char* open(PushModel m) = 0;
	virtual void close() = 0;
	virtual UsbIdentity identity() = 0;

private:
	friend class FrameWriter;
	/// One bulk transfer. Nobody but FrameWriter::write() may call it.
	virtual bool bulk(const uint8_t* bytes, int size) = 0;
};
/// The system's own; nullptr where there is none yet.
std::unique_ptr<UsbPort> systemUsbPort();
/// The calling thread gives way to the sound.
void quietThread();

/// The only one that writes to the device.
class FrameWriter {
public:
	/// False: refused (counted) or not transferred (the port is to be opened again).
	bool write(UsbPort& port, PushModel m, const uint8_t* header, int headerSize, const uint8_t* picture, int pictureSize);
	uint32_t sent() const { return sent_.load(std::memory_order_relaxed); }
	uint32_t refused() const { return refused_.load(std::memory_order_relaxed); }

private:
	std::atomic<uint32_t> sent_{0}, refused_{0};
};

/// kScreenWidth * kScreenHeight * 3 bytes, red first -> kFrameSize bytes for the device.
void encodeFrame(const uint8_t* rgb, uint8_t* frame);
/// The other way, for the tests and the mode without a device.
void decodeFrame(const uint8_t* frame, uint8_t* rgb);

/// The thread of the display: draws and sends when something changed, 30 times a second at most,
/// and once every half second at least (the device goes black after two).
class ScreenLink {
public:
	~ScreenLink() { stop(); }
	/// `port`: the way to the device (nullptr: none on this system).
	void start(PushModel m, std::unique_ptr<UsbPort> port);
	void stop();
	bool running() const { return thread_.joinable(); }
	/// The sound thread: leaves the state for the display, never waits.
	void show(const ScreenState& s);
	/// What to say of it: "on", "no display found", ...
	const char* text() const { return text_.load(std::memory_order_acquire); }
	const FrameWriter& writer() const { return writer_; }

private:
	void loop();

	PushModel model_ = PushModel::None;
	std::unique_ptr<UsbPort> port_;
	std::thread thread_;
	std::atomic<bool> stop_{false};
	std::atomic<const char*> text_{"off"};
	FrameWriter writer_;
	// Three states: one written, one read, one between (bit 2 = new).
	ScreenState states_[3];
	std::atomic<int> middle_{1};
	int back_ = 0, front_ = 2;
	std::vector<uint8_t> rgb_, frame_;
};

}  // namespace push
