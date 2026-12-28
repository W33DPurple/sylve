// push1_bytes OUT.txt : everything src/core/PushIO.cpp sends to a Push 1 and hears from it, over a long
// made-up evening: random gestures and lights, the cable pulled, Live taking the device, a silence, the end.
// Built twice (push1_trees.py), with the code of before and the code of now: the two files must be the same,
// byte for byte. With -DAPRES, the Push 2 and 3 through the same PushIO too, with false devices.
#include "plugin.hpp"
#include "push/Push1.hpp"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <memory>
#include <random>
#include <thread>
#ifdef APRES
#include "push/FalsePush.hpp"
#endif
#define private public  // to wait until what was queued has left: the same answers at the same place in both runs
#include "core/PushIO.hpp"
#undef private
#ifdef APRES
#include <filesystem>
#endif

using namespace push;
// What leaves and what is heard are on two threads: a list each, written one after the other.
static std::string gone, heard;
static std::mutex om;
static void line(const char* what, const std::vector<uint8_t>& b, bool event = false) {
	std::lock_guard<std::mutex> l(om);
	std::string s = what;
	char h[4];
	for (uint8_t v : b) std::snprintf(h, sizeof(h), " %02X", v), s += h;
	(event ? heard : gone) += s + "\n";
}
static void save(const std::string& path) {
	std::FILE* f = std::fopen(path.c_str(), "w");
	if (f) std::fprintf(f, "%s==== heard\n%s", gone.c_str(), heard.c_str()), std::fclose(f);
	gone.clear(), heard.clear();
}
static int bad = 0;
[[maybe_unused]] static void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "ok " : "BAD", what), bad += !ok; }

struct Evening {
	PushIO io;
	PushSurface s;
	std::mt19937 dice{5};
	int64_t frame = 0;
	std::vector<PushEvent> events;
	/// One sixtieth of a second of the sound at 6 kHz (the link counts in seconds, not in samples), then the sender's turn.
	void image(bool log = true, bool still = false) {
		if (!still)
			for (int k = 0; k < 6; k++) {
				const int r = int(dice() % 8), c = int(dice() % 8);
				switch (dice() % 8) {
					case 0: case 1: s.setPad(r, c, PushColor(dice() % 128), PadAnim(dice() % 4 ? 1 : 7 + dice() % 10), PushColor(dice() % 128)); break;
					case 2: s.setButton(kAllButtons[dice() % kButtonCount], Led(dice() % 7)); break;
					case 3: s.setUpper(c, ButtonColor(dice() % 5), Led(dice() % 7)); break;
					case 4: s.setLower(c, ButtonColor(dice() % 5), Led(dice() % 7)); break;
					case 5: s.setScene(c, ButtonColor(dice() % 5), Led(dice() % 7)); break;
					default: s.setColumn(int(dice() % 4), c, std::to_string(dice() % 100000).c_str());
				}
			}
		io.uiPoll(1.f / 60.f);
		for (int i = 0; i < 100; i++) {
			io.drainInput(frame++, [&](const PushEvent& e) {
				events.push_back(e);
				if (log) line("event", {uint8_t(e.type), e.row, e.col, e.index, e.value, uint8_t(e.delta), uint8_t(e.down), uint8_t(e.encoder), uint8_t(e.button), uint8_t(int(e.strip * 200.f))}, true);
			});
			io.process(s, 1.f / 6000.f);
		}
		settle();
	}
	void settle() {
		while (io.outPending_.load() > 0) std::this_thread::sleep_for(std::chrono::microseconds(200));
	}
	void hear(std::vector<uint8_t> b) { midi::Message m; m.bytes = std::move(b); io.input.onMessage(m); }
	void gesture() {
		static const uint8_t status[] = {0x90, 0x90, 0x80, 0xB0, 0xB0, 0xB0, 0xE0, 0xD0, 0xA0, 0x91};
		const uint8_t st = status[dice() % 10];
		if (st == 0xD0) hear({st, uint8_t(dice() % 128)});
		else hear({st, uint8_t(dice() % 128), uint8_t(dice() % 128)});
	}
};

static void evening(const std::vector<std::string>& more) {
	auto& d = midi::desk();
	d.ins = {"Launch Control XL 3", "Ableton Push", "MIDIIN2 (Ableton Push)"}, d.outs = {"Microsoft GS", "Ableton Push", "MIDIOUT2 (Ableton Push)"};
	for (const std::string& n : more) d.ins.push_back("MIDIIN2 (" + n + ")"), d.outs.push_back("MIDIOUT2 (" + n + ")"), d.ins.push_back(n), d.outs.push_back(n);
	d.opened.clear();
	Evening e;
	bool answers = true;
	d.sent = [&](const std::string& port, const std::vector<uint8_t>& b) {
		line(port.c_str(), b);
		if (answers && b.size() == 6 && b[1] == 0x7E) e.hear({0xF0, 0x7E, 0x00, 0x06, 0x02, 0x47, 0x15, 0x00, 0x19, 0x00, 0xF7});
	};
	const auto images = [&](int n) { for (int i = 0; i < n; i++) { if (i % 3 == 0) e.gesture(); e.image(); } };
	images(300);
	line("-- Live takes it", {}), e.hear({0xF0, 0x47, 0x7F, 0x15, 0x62, 0x00, 0x01, 0x00, 0xF7}), images(120);
	line("-- the cable", {});
	const auto ins = d.ins, outs = d.outs;
	e.image(true, true);
	d.ins = {"Launch Control XL 3"}, d.outs = {"Microsoft GS"};
	for (int i = 0; i < 180; i++) e.image(true, true);
	d.ins = ins, d.outs = outs;
	images(300);
	line("-- silence", {}), answers = false;
	for (int i = 0; i < 600; i++) e.image(true, true);
	answers = true, images(200);
	line("-- the end", {});
	e.io.shutdown(e.s);
	d.sent = nullptr;
	for (const std::string& n : d.opened) line(("opened " + n).c_str(), {});
}

#ifdef APRES
// The real transport (UsbWindows.cpp) is NOT linked here: PushIO asks for the system's USB, it gets this
// one. A test never looks at the USB of the PC it runs on.
static int asked = 0;
namespace push {
std::unique_ptr<UsbPort> systemUsbPort() { asked++; return std::make_unique<FalseScreen>("build/tmp/faux"); }
void quietThread() {}
}
static void modern(PushModel m) {
	std::printf("\n--- a Push %d through PushIO\n", int(m));
	auto& d = midi::desk();
	const bool two = m == PushModel::Push2;
	asked = 0;
	if (two) d.ins = {"Ableton Push 2", "MIDIIN2 (Ableton Push 2)"}, d.outs = {"Microsoft GS", "Ableton Push 2", "MIDIOUT2 (Ableton Push 2)"};
	else d.ins = {"Ableton Push 3 MIDI", "MIDIIN2 (Ableton Push 3 MIDI)", "MIDIIN3 (Ableton Push 3 MIDI)"}, d.outs = {"Ableton Push 3 MIDI", "MIDIOUT2 (Ableton Push 3 MIDI)"};
	d.opened.clear();
	FalsePush dev(m);
	uint8_t before[128][8];
	std::memcpy(before, dev.palette, sizeof(before));
	Evening e;
	long sent = 0;
	std::string port;
	d.sent = [&](const std::string& p, const std::vector<uint8_t>& b) {
		sent++, port = p;
		std::vector<uint8_t> a;
		dev.take(b.data(), int(b.size()), a);
		if (!a.empty()) e.hear(a);
	};
	for (int i = 0; i < 180; i++) e.image(false);
	check(sent == 0 && d.opened.empty() && !e.io.modern() && !asked, "off in SETTINGS: no port opened, no USB asked for, nothing sent");
	trial23() = true;
	for (int i = 0; i < 500; i++) e.image(false);
	for (int i = 0; i < 60; i++) e.image(false, true);
	bool same = true;
	for (int i = 0; i < 64; i++) {
		const PadState& p = e.s.pad(i / 8, i % 8);
		if (p.anim == PadAnim::Steady) same = same && dev.shown(i) == paletteRgb(p.color);
	}
	check(e.io.status() == PushIO::Status::Connected && same, "on: found, greeted, the pads of the surface on the device");
	check(port == (two ? "MIDIOUT2 (Ableton Push 2)" : "Ableton Push 3 MIDI") && d.opened.size() == 2, "on its own port, the only one opened");
	check(!dev.unknown && !dev.ignored, "nothing it does not know");
	check(asked > 0 && e.io.modernText().find("display: on") != std::string::npos, "its display opened once the device has answered (a false one)");
	asked = 0;
	std::printf("     SETTINGS says: %s\n", e.io.modernText().c_str());
	e.events.clear();
	e.hear({0xB0, 112, 127}), e.hear({0x90, 36, 90}), e.hear({0xA0, 36, 50}), e.hear({0xB0, 71, 3});
	e.image(false);
	bool volume = false, pad = false, press = false, turn = false;
	for (const PushEvent& v : e.events) {
		volume |= v.type == PushEvent::Type::Button && v.button == Button::Volume && v.down, pad |= v.type == PushEvent::Type::PadDown && v.value == 90;
		press |= v.type == PushEvent::Type::PadPressure && v.value == 50, turn |= v.type == PushEvent::Type::Encoder && v.delta > 0;
	}
	check(volume && pad && press && turn, "Mix, a pad, its pressure, an encoder: heard by Core");
	e.events.clear();
	trial23() = false;
	for (int i = 0; i < 400; i++) e.image(false);
	bool dark = true, up = false;
	for (int i = 0; i < 64; i++) dark = dark && !dev.padColour[i];
	for (const PushEvent& v : e.events) up |= v.type == PushEvent::Type::PadUp;
	check(dark && !dev.user && !std::memcmp(before, dev.palette, sizeof(before)) && !e.io.modern(), "off again: dark, its own palette, its Live mode, the ports closed");
	check(up, "the pad that was held is let go");
	trial23() = true;
	for (int i = 0; i < 500; i++) e.image(false);
	e.io.shutdown(e.s);
	dark = true;
	for (int i = 0; i < 64; i++) dark = dark && !dev.padColour[i];
	check(dark && !dev.user && !std::memcmp(before, dev.palette, sizeof(before)), "Sylve closed while it plays: given back too");
	trial23() = false;
	d.sent = nullptr;
}
static void notThere() {
	std::printf("\n--- the mode without a device\n");
	auto& d = midi::desk();
	d.ins = {"MIDIIN2 (Ableton Push)"}, d.outs = {"MIDIOUT2 (Ableton Push)"};  // a real Push 1 is plugged in: not touched
	d.opened.clear();
	d.sent = [](const std::string&, const std::vector<uint8_t>&) { check(false, "something was sent to a real port"); };
	std::filesystem::create_directories("build/tmp/faux");
	pretend().model = 2, pretend().folder = "build/tmp/faux";
	Evening e;
	e.s.setLine(0, "ROSEE  1:bell    SOURCE 7/7"), e.s.setLine(1, "Cutoff   Reso"), e.s.setLine(2, "47%      12%");
	for (int i = 0; i < 400; i++) e.image(false, true);
	check(e.io.modern() && d.opened.empty(), "a Push 2 as if it were there, no port opened");
	std::printf("     SETTINGS says: %s\n", e.io.modernText().c_str());
	e.io.pretendMessage({0x90, 0, 127}), e.io.pretendMessage({0xB0, 71, 1});
	for (int i = 0; i < 60; i++) e.image(false, true);
	bool turn = false;
	for (const PushEvent& v : e.events) turn |= v.type == PushEvent::Type::Encoder;
	check(turn, "a message of its hands comes through");
	d.ins.clear(), d.outs.clear();
	pretend().model = 0;
	for (int i = 0; i < 300; i++) e.image(false, true);
	check(!e.io.modern() && d.opened.empty(), "over");
	check(std::filesystem::exists("build/tmp/faux/0001.png") && std::filesystem::file_size("build/tmp/faux/midi.txt") > 1000, "its pictures and its messages are in the folder");
	d.sent = nullptr;
}
#endif

int main(int n, char** v) {
#ifdef APRES
	std::filesystem::create_directories("build/tmp/faux");
#endif
	const std::string path = n > 1 ? v[1] : "octets.txt";
	evening({});
	line("== a Push 2 and a Push 3 plugged in too", {});
	evening({"Ableton Push 2", "Ableton Push 3 MIDI"});
	save(path);
#ifdef APRES
	trial23() = true;
	evening({});
	line("== a Push 2 and a Push 3 plugged in too", {});
	evening({"Ableton Push 2", "Ableton Push 3 MIDI"});  // SETTINGS on: the Push 1 is still the one
	save(path + ".essai");
	trial23() = false;
	modern(PushModel::Push2), modern(PushModel::Push3), notThere();
	std::printf("\n%s: %d fault%s\n", bad ? "BAD" : "ALL GOOD", bad, bad == 1 ? "" : "s");
#endif
	return bad != 0;
}
