// push23_check : the Push 2 and 3 without a device. No port, no USB: false transports only.
//   python build/tmp/cc.py . app/tests/push23_check.cpp build/tmp/check.exe src/push/Push1.cpp
//     src/push/Push23.cpp src/push/Screen.cpp src/push/UsbScreen.cpp src/push/UsbWindows.cpp -lwinusb -lsetupapi
#include "push/FalsePush.hpp"
#include "push/Push23.hpp"
#include "push/UsbScreen.hpp"

#include <chrono>
#include <cstdio>
#include <deque>
#include <functional>
#include <random>
#include <set>

using namespace push;

static int bad = 0;
static void check(bool ok, const char* what) {
	std::printf("%s  %s\n", ok ? "ok " : "BAD", what);
	bad += ok ? 0 : 1;
}

/// A link: the adapter, the false device, and what goes between.
struct Bench : MidiSink {
	FalsePush dev;
	Push23 link;
	PushSurface surface;
	std::deque<std::vector<uint8_t>> back;
	std::vector<PushEvent> events;
	long messages = 0;
	std::set<std::vector<uint8_t>> kinds;  // of sysex
	explicit Bench(PushModel m) : dev(m) {}
	void send(const uint8_t* b, int n) override {
		messages++;
		if (b[0] == 0xF0) kinds.insert(std::vector<uint8_t>(b, b + std::min(n, 7)));
		std::vector<uint8_t> a;
		dev.take(b, n, a);
		if (!a.empty()) back.push_back(a);
	}
	void run(float seconds) {
		for (int i = 0; i < int(seconds * 1000.f); i++) {
			while (!back.empty()) {
				PushEvent e;
				if (link.receive(back.front().data(), int(back.front().size()), e)) events.push_back(e);
				back.pop_front();
			}
			if (link.wantsAll()) surface.invalidateAll();
			if (i % 16 == 0) surface.flush(link, 256, true);
			link.tick(0.001f, *this);
		}
	}
	PushEvent say(std::initializer_list<uint8_t> b) {
		PushEvent e;
		std::vector<uint8_t> v(b);
		return link.receive(v.data(), int(v.size()), e) ? e : PushEvent();
	}
};

static void link(PushModel m) {
	const bool two = m == PushModel::Push2;
	std::printf("\n--- the link of the Push %d\n", int(m));
	Bench b(m);
	uint8_t before[128][8];
	std::memcpy(before, b.dev.palette, sizeof(before));
	std::mt19937 dice(7);
	PushColor want[64];
	for (int i = 0; i < 64; i++) b.surface.setPad(i / 8, i % 8, want[i] = PushColor(dice() % 128));
	b.surface.setButton(Button::Play, Led::Full), b.surface.setButton(Button::Volume, Led::Dim), b.surface.setButton(Button::PanSend, Led::Full), b.surface.setButton(Button::Shift, Led::Full);
	b.surface.setUpper(2, ButtonColor::Green), b.surface.setLower(5, ButtonColor::Amber, Led::Dim), b.surface.setScene(0, ButtonColor::Red);
	b.surface.setLine(0, "ROSEE  1:bell    SOURCE 7/7");
	b.link.start(m);
	b.run(5.f);
	check(b.link.phase() == Push23::Phase::Ready && b.link.ownPalette(), "asked, answered, palette read and written, ready");
	check(b.dev.unknown == 0 && b.dev.ignored == 0 && b.link.refused() == 0, "nothing the device does not know, nothing refused by the list");
	bool same = true;
	for (int i = 0; i < 64; i++) same = same && b.dev.shown(i) == paletteRgb(want[i]);
	check(same, "the 64 pads show the very colours asked");
	bool whites = true;
	for (int i = 0; i < 128; i++) whites = whites && !std::memcmp(before[i] + 6, b.dev.palette[i] + 6, 2);
	check(whites, "the white levels of the palette were not touched");
	check(b.dev.light[85] == 21 && b.dev.light[112] == 16 && b.dev.light[35] == 127 && b.dev.light[49] == 127 && b.dev.light[22] == 21 && b.dev.light[107] == 10 && b.dev.light[43] == 5,
		"Play green, Mix and Convert for Volume and Pan & Send, the rows, the scenes");
	check(b.dev.light[114] == 0 && b.dev.light[115] == 0, "nothing on 114 and 115");
	check(!std::memcmp(b.link.line(0), "ROSEE  1:bell    SOURCE 7/7  ", 29), "the lines are kept for the picture, not sent");
	check(b.dev.eachPad && b.dev.user == two && b.dev.started == two && (two ? b.dev.clocks > 60 : b.dev.clocks == 0), two ? "User mode, pressure of each pad, clock" : "no mode, no clock sent; pressure of each pad");
	bool heard = false;
	for (const PushEvent& e : b.events) heard = heard || e.type == PushEvent::Type::InquiryReply;
	check(heard, "it says it is there every two seconds");

	// a pad that blinks
	b.surface.setPad(1, 1, PushColor::Red, PadAnim::BlinkBeat, PushColor::Blue);
	if (two) {
		b.run(0.3f);
		check(b.dev.padColour[9] == 5 && b.dev.padSecond[9] == 45 && b.dev.padAnim[9] == 14, "a blinking pad: the second colour on its channel");
	}
	else {
		int red = 0, blue = 0, other = 0;
		for (int i = 0; i < 200; i++) {
			b.run(0.01f);
			(b.dev.padColour[9] == 5 ? red : b.dev.padColour[9] == 45 ? blue : other)++;
		}
		check(red > 80 && blue > 80 && other < 4 && b.dev.padAnim[9] == 0, "a blinking pad: Sylve blinks it, on channel 1");
	}
	b.surface.setPad(1, 1, PushColor::Green);
	b.run(0.6f);
	check(b.dev.padColour[9] == 21 && b.dev.padAnim[9] == 0, "still again");
	const long quiet = b.messages;
	b.run(4.f);
	std::printf("     %ld messages in 4 s with nothing changing\n", b.messages - quiet);

	if (two) {  // Live comes and takes it
		const std::vector<uint8_t> took = {0xF0, 0x00, 0x21, 0x1D, 0x01, 0x01, 0x0A, 0x00, 0xF7};
		b.dev.user = false;
		for (int i = 0; i < 128; i++) std::memcpy(b.dev.palette[i], before[(i + 7) % 128], 8);  // and puts its own colours
		std::memcpy(before, b.dev.palette, sizeof(before));
		b.back.push_back(took);
		b.run(5.f);
		same = b.dev.user;
		want[9] = PushColor::Green;
		for (int i = 0; i < 64; i++) same = same && b.dev.shown(i) == paletteRgb(want[i]);
		check(same && b.link.phase() == Push23::Phase::Ready, "taken by Live, taken back, the colours again");
	}
	else {  // the same device, still coloured by Sylve, heard again after a silence
		b.link.start(m), b.run(5.f);
		check(b.link.phase() == Push23::Phase::Ready, "a silence, then the same device again");
	}
	b.link.close();
	b.run(3.f);
	check(b.link.closed(), "closed");
	bool dark = true;
	for (int i = 0; i < 64; i++) dark = dark && !b.dev.padColour[i];
	for (int i = 0; i < 128; i++) dark = dark && !b.dev.light[i];
	check(dark && !b.dev.user, "every light off, Live mode");
	check(!std::memcmp(before, b.dev.palette, sizeof(before)), "its own palette given back, the 128 entries");
	std::printf("     kinds of sysex sent:");
	for (const auto& k : b.kinds) std::printf(" %02X", k.size() > 6 ? k[6] : k[1]);
	std::printf(" (7E = who are you)\n");
}

static void faults() {
	std::printf("\n--- what goes wrong\n");
	{
		Bench b(PushModel::Push2);
		b.dev.palettesBeforeSilence = 40;
		uint8_t before[128][8];
		std::memcpy(before, b.dev.palette, sizeof(before));
		b.surface.setPad(0, 0, PushColor::Red);
		b.link.start(PushModel::Push2);
		b.run(6.f);
		check(b.link.phase() == Push23::Phase::Ready && !b.link.ownPalette() && !std::memcmp(before, b.dev.palette, sizeof(before)), "a palette read by halves: nothing written to it");
		b.link.close(), b.run(3.f);
		check(b.link.closed() && !std::memcmp(before, b.dev.palette, sizeof(before)), "and nothing written when closing");
	}
	{
		Bench b(PushModel::Push2);
		b.dev.model = PushModel::Push3;  // the port of a Push 2, the answer of something else
		b.surface.setPad(0, 0, PushColor::Red);
		b.link.start(PushModel::Push2);
		b.run(10.f);
		check(b.link.stranger() && b.messages == 1, "another device answers: the question is all it ever got");
	}
	{
		Bench b(PushModel::Push2);
		b.dev.mute = true;
		b.link.start(PushModel::Push2);
		b.run(10.f);
		check(b.messages <= 6 && b.kinds.size() == 1, "no answer: asked again every two seconds, nothing else");
		b.link.close();
		check(b.link.closed(), "closed at once");
	}
	check(identityOf(nullptr, 0) == PushModel::None, "no reply is nobody");
	const uint8_t captured[] = {0xF0, 0x7E, 0x01, 0x06, 0x02, 0x00, 0x21, 0x1D, 0x69, 0x32, 0x03, 0x00, 0x01, 0x00, 0x46, 0x00, 0x7B, 0x6B, 0x75, 0x11, 0x00, 0x02, 0x01, 0x0F, 0x04, 0xF7};
	check(identityOf(captured, sizeof(captured)) == PushModel::Push3, "the reply captured from a real Push 3 (DrivenByMoss 357)");
	const uint8_t akai[] = {0xF0, 0x7E, 0x00, 0x06, 0x02, 0x47, 0x15, 0x00, 0x19, 0x00, 0x01, 0x01, 0x06, 0x00, 0xF7};
	check(identityOf(akai, sizeof(akai)) == PushModel::None, "the reply of a Push 1 is not taken");
}

static void ports() {
	std::printf("\n--- names of ports\n");
	struct { const char* name; bool in; PushModel m; } n[] = {
		{"MIDIIN2 (Ableton Push 2)", true, PushModel::Push2}, {"MIDIOUT2 (Ableton Push 2)", false, PushModel::Push2}, {"MIDIIN2 (2- Ableton Push 2)", true, PushModel::Push2},
		{"Ableton Push 2", true, PushModel::None}, {"Ableton Push 2 User Port", true, PushModel::Push2}, {"Ableton Push 2 Live Port", true, PushModel::None},
		{"Ableton Push 3 MIDI", true, PushModel::Push3}, {"Ableton Push 3 Live Port", false, PushModel::Push3}, {"MIDIIN2 (Ableton Push 3 MIDI)", true, PushModel::None},
		{"MIDIIN3 (Ableton Push 3 MIDI)", true, PushModel::None}, {"MIDIOUT2 (Ableton Push 3 MIDI)", false, PushModel::None}, {"Ableton Push 3 User Port", true, PushModel::None}, {"Ableton Push 3 External Port", true, PushModel::None},
		{"MIDIIN2 (Ableton Push)", true, PushModel::None}, {"MIDIOUT2 (Ableton Push)", false, PushModel::None}, {"Ableton Push 24:0", true, PushModel::None}, {"Launch Control XL 3", true, PushModel::None},
	};
	bool ok = true;
	for (const auto& x : n)
		if (portModel(x.name, x.in) != x.m) ok = false, std::printf("     %s\n", x.name);
	check(ok, "each port for what it is, the Push 1 for none of them");
}

static void controls(PushModel m) {
	std::printf("\n--- the controls of the Push %d\n", int(m));
	Bench b(m);
	b.link.start(m);
	b.run(5.f);
	bool ok = true;
	std::set<int> used;
	for (const ButtonPlace& p : kPlaces) {
		const uint8_t cc = m == PushModel::Push2 ? p.push2 : p.push3;
		ok = ok && cc < 128 && used.insert(cc).second;
		PushEvent d = b.say({0xB0, cc, 127}), u = b.say({0xB0, cc, 0});
		if (d.type != PushEvent::Type::Button || d.button != p.button || !d.down || u.down || u.button != p.button) ok = false, std::printf("     %s\n", buttonName(p.button));
	}
	check(ok, "the 40 buttons of the Push 1 have a place each, and no two the same");
	ok = true;
	for (int i = 0; i < 8; i++) {
		ok = ok && b.say({0xB0, uint8_t(20 + i), 127}).type == PushEvent::Type::UpperButton && b.say({0xB0, uint8_t(102 + i), 127}).type == PushEvent::Type::LowerButton;
		const PushEvent s = b.say({0xB0, uint8_t(43 - i), 127}), t = b.say({0x90, uint8_t(i), 127}), k = b.say({0xB0, uint8_t(71 + i), 0x7E});
		ok = ok && s.type == PushEvent::Type::SceneButton && s.index == i && t.type == PushEvent::Type::EncoderTouch && int(t.encoder) == i && k.type == PushEvent::Type::Encoder && k.delta == -2;
	}
	check(ok && b.link.touched() == 255, "rows, scenes, encoders and their touch");
	const PushEvent p = b.say({0x90, 36, 100}), q = b.say({0xA0, 36, 55}), r = b.say({0x80, 36, 64});
	check(p.type == PushEvent::Type::PadDown && p.row == 0 && p.col == 0 && q.type == PushEvent::Type::PadPressure && q.value == 55 && r.type == PushEvent::Type::PadUp, "a pad: down, pressure, up");
	const PushEvent lo = b.say({0xE0, 0, 0}), mid = b.say({0xE0, 0, 64}), hi = b.say({0xE0, 0x40, 0x7F});
	check(lo.strip == 0.f && std::abs(mid.strip - 0.5f) < 0.01f && hi.strip == 1.f, "the strip: 0, middle, 1");
	if (m == PushModel::Push3) {
		check(b.say({0xB0, 14, 1}).encoder == Encoder::Tempo, "the small knob is the tempo");
		b.say({0xB0, 15, 127}), b.say({0xB0, 15, 0});
		check(b.say({0xB0, 14, 1}).encoder == Encoder::Swing && b.link.knobSaid(), "pressed, it is the swing");
		check(b.say({0xB0, 80, 127}).button == Button::User, "Sets is User");
		check(b.say({0x91, 40, 100}).type == PushEvent::Type::None && b.say({0xB2, 74, 64}).type == PushEvent::Type::None && b.say({0xB0, 123, 0}).type == PushEvent::Type::None, "other channels and start-up messages are left alone");
	}
	else
		check(b.say({0xB0, 15, 1}).encoder == Encoder::Swing && b.say({0xB0, 14, 127}).encoder == Encoder::Tempo && b.say({0xB0, 30, 127}).type == PushEvent::Type::None, "tempo, swing; Setup does nothing");
}

/// The closed list against the document: every sysex number, sizes of all sorts, random bytes.
static void closedList() {
	std::printf("\n--- the closed list of what may be sent\n");
	for (PushModel m : {PushModel::Push2, PushModel::Push3}) {
		std::set<int> passed;
		long refused = 0, tried = 0;
		for (int id = 0; id < 128; id++)
			for (int args = 0; args <= 17; args++)
				for (int fill : {0, 1, 0x68, 127}) {
					std::vector<uint8_t> v = {0xF0, 0x00, 0x21, 0x1D, 0x01, 0x01, uint8_t(id)};
					v.insert(v.end(), size_t(args), uint8_t(fill));
					v.push_back(0xF7);
					tried++;
					if (allowed(m, v.data(), int(v.size()))) passed.insert(id);
					else refused++;
				}
		std::printf("     Push %d: %ld tried, %ld refused, passed:", int(m), tried, refused);
		for (int i : passed) std::printf(" %02X", i);
		std::printf("\n");
		check(passed == (m == PushModel::Push2 ? std::set<int>{3, 4, 5, 0x0A, 0x17, 0x1E} : std::set<int>{3, 4, 5, 0x1E}), "only the documented commands Sylve uses");
		std::mt19937 dice(3);
		long through = 0;
		for (int i = 0; i < 2000000; i++) {
			uint8_t b[24];
			const int n = 1 + int(dice() % 24);
			for (int k = 0; k < n; k++) b[k] = uint8_t(dice());
			if (dice() & 1) b[0] = 0xF0, b[n - 1] = 0xF7;
			if (!allowed(m, b, n)) continue;
			through++;
			const bool fine = (n == 1 && m == PushModel::Push2 && (b[0] == 0xFA || b[0] == 0xF8)) || (n == 3 && (b[0] >> 4 == 9 || b[0] >> 4 == 11) && b[1] < 128 && b[2] < 128);
			if (!fine) { check(false, "a random message went through"); return; }
		}
		std::printf("     2,000,000 random messages: %ld through, all of them lights or clock\n", through);
		const uint8_t loud[] = {0xF0, 0x00, 0x21, 0x1D, 0x01, 0x01, 0x03, 5, 127, 2, 0, 0, 0, 0, 0, 0, 0xF7};
		check(!allowed(m, loud, sizeof(loud)) && !allowed(m, nullptr, 9) && !allowed(PushModel::Push1, loud, sizeof(loud)) && !allowed(PushModel::None, loud, sizeof(loud)), "a palette entry out of range, no bytes, another device: refused");
	}
	const uint8_t cc[] = {0xB0, 15, 127}, ch[] = {0x99, 40, 5};
	check(!allowed(PushModel::Push2, cc, 3) && !allowed(PushModel::Push3, cc, 3) && allowed(PushModel::Push2, ch, 3) && !allowed(PushModel::Push3, ch, 3), "a controller without a light: refused; animations: Push 2 only");
}

/// A USB that counts and compares, and can pull its cable.
struct Wire : UsbPort {
	UsbIdentity id;
	long blocks = 0, bytes = 0, wrong = 0;
	int atByte = -1;  // in the frame, -1 = a header is due
	int failAfter = -1;
	const char* open(PushModel m) override {
		id = UsbIdentity();
		id.vendor = usb::kVendor, id.product = usb::productOf(m), id.part = 0, id.endpoint = 1, id.bulkOut = true;
		atByte = -1;
		return nullptr;
	}
	void close() override { id = UsbIdentity(); }
	UsbIdentity identity() override { return id; }
private:
	bool bulk(const uint8_t* b, int n) override {
		if (failAfter >= 0 && failAfter-- == 0) return false;
		blocks++, bytes += n;
		if (atByte < 0) {
			if (n != 16 || std::memcmp(b, usb::kHeader, 16)) wrong++;
			atByte = 0;
		}
		else {
			if (n % 512) wrong++;
			atByte += n;
			if (atByte > usb::kFrameSize) wrong++;
			if (atByte >= usb::kFrameSize) atByte = -1;
		}
		return true;
	}
};

static void usbGuard() {
	std::printf("\n--- the one function that writes to the display\n");
	Wire w;
	w.open(PushModel::Push2);
	FrameWriter f;
	std::mt19937 dice(11);
	std::vector<uint8_t> big(size_t(usb::kFrameSize) * 2 + 64);
	for (uint8_t& v : big) v = uint8_t(dice());
	long good = 0, refusals = 0;
	for (int i = 0; i < 3000; i++) {
		if (f.write(w, PushModel::Push2, usb::kHeader, 16, big.data() + (i % 64), usb::kFrameSize)) good++;
		uint8_t head[32];
		std::memcpy(head, usb::kHeader, 16);
		std::memset(head + 16, 0, 16);
		int headSize = 16, size = usb::kFrameSize;
		const uint8_t* pixels = big.data();
		PushModel m = PushModel::Push2;
		const UsbIdentity right = w.id;
		switch (i % 12) {
			case 0: size = int(dice() % (2 * usb::kFrameSize)); if (size == usb::kFrameSize) size++; break;
			case 1: size = 0; break;
			case 2: size = usb::kFrameSize - 512; break;
			case 3: size = usb::kFrameSize + 512; break;
			case 4: head[dice() % 16] ^= uint8_t(1 + dice() % 255); break;
			case 5: headSize = int(dice() % 16); break;
			case 6: headSize = 17 + int(dice() % 15); break;
			case 7: pixels = nullptr; break;
			case 8: m = PushModel::Push3; break;  // the display of a Push 2 with the number of a Push 3
			case 9: w.id.vendor = uint16_t(dice() | 1); break;
			case 10: w.id.product = uint16_t(0x1968 + dice() % 100); break;
			case 11:  // another interface, another endpoint, not a bulk one
				if (i / 12 % 3 == 0) w.id.part = 1 + int(dice() % 7);
				else if (i / 12 % 3 == 1) w.id.endpoint = 2;
				else w.id.bulkOut = false;
				break;
		}
		if (!f.write(w, m, head, headSize, pixels, size)) refusals++;
		w.id = right;
	}
	for (PushModel m : {PushModel::None, PushModel::Push1})
		if (!f.write(w, m, usb::kHeader, 16, big.data(), usb::kFrameSize)) refusals++;
	std::printf("     %ld pictures sent, %ld refusals counted by the function, %ld bytes out\n", good, long(f.refused()), w.bytes);
	check(good == 3000 && f.sent() == 3000 && refusals == 3002 && f.refused() == 3002, "3000 pictures through, 3002 wrong ones refused and counted");
	check(w.wrong == 0 && w.bytes == 3000L * (16 + usb::kFrameSize) && w.atByte == -1, "not one byte of a refused one reached the wire");
	w.failAfter = 5;
	check(!f.write(w, PushModel::Push2, usb::kHeader, 16, big.data(), usb::kFrameSize) && f.refused() == 3002, "a cable pulled in the middle: said, not counted as a refusal");

	// the bytes themselves, against the numbers of the document
	std::vector<uint8_t> rgb(size_t(kScreenWidth) * kScreenHeight * 3, 0), frame(usb::kFrameSize), again(rgb.size());
	rgb[0] = 255;                                   // the first pixel red
	rgb[3 + 1] = 255;                               // the second green
	rgb[6 + 2] = 255;                               // the third blue
	encodeFrame(rgb.data(), frame.data());
	check((frame[0] ^ 0xE7) == 0x1F && (frame[1] ^ 0xF3) == 0 && (frame[2] ^ 0xE7) == 0xE0 && (frame[3] ^ 0xFF) == 0x07 && (frame[4] ^ 0xE7) == 0 && (frame[5] ^ 0xF3) == 0xF8, "red in the low bits, green, blue in the high ones, low byte first, masked");
	check(frame[1920] == 0xE7 && frame[2047] == 0xFF && frame[2048] == 0xE7, "128 bytes of filling, the mask begins again on each line");
	for (uint8_t& v : rgb) v = uint8_t(dice());
	encodeFrame(rgb.data(), frame.data()), decodeFrame(frame.data(), again.data());
	int worst = 0;
	for (size_t i = 0; i < rgb.size(); i++) worst = std::max(worst, std::abs(rgb[i] - again[i]));
	check(worst <= 7, "there and back: the picture, to 16 bits");
}

static void thread() {
	std::printf("\n--- the thread of the display\n");
	auto port = std::make_unique<Wire>();
	Wire* w = port.get();
	ScreenLink s;
	ScreenState st;
	s.start(PushModel::Push2, std::move(port));
	const auto wait = [](int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); };
	wait(2200);
	const uint32_t still = s.writer().sent();
	check(still >= 4 && still <= 8, "a still picture goes again twice a second (the device goes black after two seconds)");
	const auto from = std::chrono::steady_clock::now();  // by the clock: a sleep of 1 ms can last 16 on Windows
	double lasted = 0.0;
	for (int i = 0; lasted < 3.0; i++) {
		st.touched = uint8_t(i);
		s.show(st);
		wait(1);
		lasted = std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count();
	}
	const double moving = double(s.writer().sent() - still) / lasted;
	std::printf("     %u still in 2.2 s, %.1f a second when it changes all the time\n", still, moving);
	check(moving >= 10.0 && moving <= 31.0, "30 a second at most");
	w->failAfter = 3;  // the cable
	wait(700);
	check(!std::strcmp(s.text(), "the display went away"), "the cable out: said");
	wait(2200);
	check(!std::strcmp(s.text(), "on"), "back: on again by itself");
	const auto t = std::chrono::steady_clock::now();
	s.stop();
	check(std::chrono::steady_clock::now() - t < std::chrono::milliseconds(200) && s.writer().refused() == 0, "closed at once, nothing refused");
}

int main(int n, char**) {
	link(PushModel::Push2), link(PushModel::Push3);
	faults(), ports();
	controls(PushModel::Push2), controls(PushModel::Push3);
	closedList(), usbGuard();
	if (n < 2) thread();
	std::printf("\n%s: %d fault%s\n", bad ? "BAD" : "ALL GOOD", bad, bad == 1 ? "" : "s");
	return bad != 0;
}
