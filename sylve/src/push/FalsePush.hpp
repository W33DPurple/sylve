#pragma once
// A Push 2 or 3 that is not there: it answers as the document says, and writes what it is told in
// files. For the tests, and for Sylve's mode without a device (the robot command "push2"). It opens
// no port and no USB.
//   <folder>/midi.txt     every message, in hexadecimal: "> " to the device, "< " from it
//   <folder>/0001.png ... every picture that is not the one before, read back from the USB bytes
#include "ScreenPng.hpp"
#include "UsbScreen.hpp"

#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace push {

/// The MIDI side.
class FalsePush {
public:
	PushModel model = PushModel::Push2;
	bool user = false;               // MIDI mode
	bool mute = false;               // answers nothing (tests)
	int palettesBeforeSilence = -1;  // stops giving its palette after so many entries (tests)
	uint8_t palette[128][8];
	uint8_t padColour[kPadCount] = {}, padSecond[kPadCount] = {}, padAnim[kPadCount] = {};
	uint8_t light[128] = {};
	int reapplied = 0, clocks = 0, unknown = 0, ignored = 0;
	bool started = false, eachPad = false;
	std::FILE* log = nullptr;

	explicit FalsePush(PushModel m = PushModel::Push2) : model(m) {
		for (int i = 0; i < 128; i++) {  // any palette that is not the machines'
			const uint8_t c[4] = {uint8_t(i * 2), uint8_t(255 - i * 2), uint8_t(i * 37), uint8_t(i)};
			for (int k = 0; k < 4; k++)
				palette[i][2 * k] = c[k] & 127, palette[i][2 * k + 1] = c[k] >> 7;
		}
	}
	~FalsePush() { if (log) std::fclose(log); }

	/// A message for the device; its answer, if it has one, in `answer`.
	void take(const uint8_t* b, int n, std::vector<uint8_t>& answer) {
		answer.clear();
		write('>', b, n);
		static const uint8_t head[6] = {0xF0, 0x00, 0x21, 0x1D, 0x01, 0x01};
		if (n == 6 && b[0] == 0xF0 && b[1] == 0x7E && b[3] == 0x06 && b[4] == 0x01) {
			answer = {0xF0, 0x7E, 0x01, 0x06, 0x02, 0x00, 0x21, 0x1D, uint8_t(model == PushModel::Push2 ? 0x67 : 0x69), 0x32, uint8_t(model == PushModel::Push2 ? 2 : 3), 0x00,
				0x01, 0x00, 0x2A, 0x00, 1, 2, 3, 4, 5, 0x01, 0xF7};
		}
		else if (n >= 8 && !std::memcmp(b, head, 6)) {
			switch (b[6]) {
				case 0x03: std::memcpy(palette[b[7]], b + 8, 8); break;
				case 0x04:
					if (palettesBeforeSilence >= 0 && palettesBeforeSilence-- == 0) {
						palettesBeforeSilence = 0;
						break;
					}
					answer.assign(head, head + 6);
					answer.push_back(0x04), answer.push_back(b[7]);
					answer.insert(answer.end(), palette[b[7]], palette[b[7]] + 8);
					answer.push_back(0xF7);
					break;
				case 0x05: reapplied++; break;
				case 0x0A: user = b[7] == 1; answer.assign(b, b + n); break;
				case 0x17: break;
				case 0x1E: eachPad = b[7] == 1; break;
				default: unknown++;
			}
		}
		else if (n == 1 && b[0] == 0xFA) started = true;
		else if (n == 1 && b[0] == 0xF8) clocks++;
		else if (model == PushModel::Push2 && !user) ignored++;  // the User port has no lights in Live mode
		else if (n == 3 && (b[0] & 0xF0) == 0x90 && isPadNote(b[1])) {
			const int p = b[1] - 36, ch = b[0] & 15;
			if (ch) padSecond[p] = b[2], padAnim[p] = uint8_t(ch);
			else padColour[p] = b[2], padAnim[p] = 0;
		}
		else if (n == 3 && (b[0] & 0xF0) == 0xB0) {
			if (!(b[0] & 15)) light[b[1] & 127] = b[2];
		}
		else unknown++;
		if (mute) answer.clear();
		if (!answer.empty()) write('<', answer.data(), int(answer.size()));
	}
	void write(char way, const uint8_t* b, int n) {
		if (!log) return;
		std::fprintf(log, "%c", way);
		for (int i = 0; i < n; i++) std::fprintf(log, " %02X", b[i]);
		std::fprintf(log, "\n");
		if (n > 1) std::fflush(log);
	}
	/// What a pad shows, by the device's palette.
	uint32_t shown(int pad) const {
		const uint8_t* v = palette[padColour[pad]];
		return uint32_t(v[0] | v[1] << 7) << 16 | uint32_t(v[2] | v[3] << 7) << 8 | uint32_t(v[4] | v[5] << 7);
	}
};

/// The USB side: takes the blocks as the device would, and writes each new picture as a PNG.
class FalseScreen : public UsbPort {
public:
	explicit FalseScreen(std::string folder) : folder_(std::move(folder)) {}
	const char* open(PushModel m) override {
		id_ = UsbIdentity();
		id_.vendor = usb::kVendor, id_.product = usb::productOf(m), id_.part = usb::kInterface, id_.endpoint = usb::kEndpoint, id_.bulkOut = true;
		return nullptr;
	}
	void close() override { id_ = UsbIdentity(); }
	UsbIdentity identity() override { return id_; }

private:
	bool bulk(const uint8_t* b, int n) override {
		if (n == usb::kHeaderSize && !std::memcmp(b, usb::kHeader, usb::kHeaderSize)) {
			got_.clear();
			return true;
		}
		got_.insert(got_.end(), b, b + n);
		if (got_.size() == size_t(usb::kFrameSize) && got_ != last_) {
			last_ = got_;
			std::vector<uint8_t> rgb(size_t(kScreenWidth) * kScreenHeight * 3);
			decodeFrame(got_.data(), rgb.data());
			char name[16];
			std::snprintf(name, sizeof(name), "/%04d.png", ++count_);
			png::write(folder_ + name, rgb.data(), kScreenWidth, kScreenHeight);
		}
		return got_.size() <= size_t(usb::kFrameSize);
	}
	std::string folder_;
	UsbIdentity id_;
	std::vector<uint8_t> got_, last_;
	int count_ = 0;
};

}  // namespace push
