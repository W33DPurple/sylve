#include "Keys.hpp"
#include "Control.hpp"
#include "Dj.hpp"
#include "Host.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/core/SpscQueue.hpp"
#include "../../src/core/XlDevice.hpp"
#include "../../src/theory/Theory.hpp"
#include <rack.hpp>
#include <atomic>
#include <map>

using namespace rack;
using push::PushEvent;

namespace keys {

// What a pad does on each machine, in Note (guide/): a keyboard in the scale on
// so many rows from the lowest, or something else.
static const char kOwn[] = "On a MIDI keyboard every key is its own note.";
static const char kLow[] = "On a MIDI keyboard every key is its own note, the last one pressed; a bass is played low, under C3. A small keyboard starts higher: press its Octave - button.";
static const char kLayers[] = "On a MIDI keyboard the keys are the pads, not notes: C3 is the lower left one, then one key a pad.";
static const char kPads[] = "On a MIDI keyboard C2 is the lower left pad, then one key a pad, from left to right. A small keyboard starts higher: press its Octave - button.";
static const struct { const char* slug; Layout l; } kLayouts[] = {
	{"Foret", {0, 36, 4, 16, "The eight drums: Z X C V and A S D F, or the lower left pads. The upper rows are the steps.",
	           "On a MIDI keyboard C2 is the first drum, G2 the eighth; from G#2 their other hits. A small keyboard starts higher: press its Octave - button."}},
	{"Epine", {0, 36, 8, 64, "Each pad is a sound, a row for each role.", kPads}},
	{"Racine", {8, 48, 8, 64, "A keyboard in the scale, low at the bottom left. One note at a time.", kLow}},
	{"Spore", {7, 48, 8, 64, "A keyboard in the scale, low at the bottom left. The top row: the cries of the acid.", kLow}},
	{"Chant", {8, 48, 8, 64, "A keyboard in the scale: the machines that follow the melody play it.", kOwn}},
	{"Canopee", {4, 48, 8, 64, "The four lower rows: a keyboard in the scale. The four upper ones: chords, one pad each.", kOwn}},
	{"Pollen", {4, 48, 8, 64, "The four lower rows: a keyboard in the scale. The four upper ones: chords, one pad each.", kOwn}},
	{"Source", {4, 48, 8, 64, "The four lower rows: a keyboard in the scale. The four upper ones: chords, one pad each.", kOwn}},
	{"Atelier", {8, 48, 8, 64, "A keyboard in the scale, low at the bottom left.", kOwn}},
	{"Lisiere", {8, 48, 8, 64, "A keyboard in the scale for the track chosen, low at the bottom left.", kOwn}},
	{"Rosee", {0, 48, 8, 64, "A column is a voice: a pad strikes it, low at the bottom.", "On a MIDI keyboard, AS PLAYED: every key is its own note, struck on the voice chosen. IN KEY: C3 is the lower left pad, then one key a pad."}},
	{"Brume", {0, 48, 8, 64, "A column is a layer: a pad gives it its note, and it stays.", kLayers}},
	{"Friche", {0, 48, 8, 64, "A column is a layer: a pad gives it its note, and it stays.", kLayers}},
	{"Graine", {0, 36, 8, 64, "The two lower rows play the sample chosen; the top row, the eight samples.",
	            "On a MIDI keyboard C2 is the lower left pad, then one key a pad. AS PLAYED, a sample whose Mode is NOTES: every key is its own note, C4 the sample as it is."}},
	{"Recolte", {0, 36, 8, 64, "A column is a loop, its eight slices from top to bottom.",
	             "On a MIDI keyboard C2 to G2 are the loops 1 to 8, their last slice; eight keys higher, the slice before it. A small keyboard starts higher: press its Octave - button."}},
	{"Orage", {0, 36, 8, 64, "A pad held is an effect on everything. The two lower rows: the favourites."}},
	{"Confluence", {0, 36, 8, 64, "Two decks side by side. Lower row: CUE, PLAY, headphones; the two upper rows: the cues.", kPads}},
	{"Luciole", {0, 36, 8, 64, "The pads choose the image: scenes, styles, colours."}},
};
Layout layout(const std::string& slug) {
	for (auto& k : kLayouts)
		if (slug == k.slug) return k.l;
	return {0, 36, 8, 0, "The pads of this machine, as on a Push."};
}

// ------------------------------------------------------------------ UI thread

static SpscQueue<appcore::PadAsk, 256> fromUi;
static SpscQueue<uint16_t, 128> fromPage;  // note << 8 | velocity, 0 = let go
static std::atomic<int64_t> machine{-1};
static std::atomic<int> rows{8}, base{48}, across{8}, most{0};

static void ask(const PushEvent& e, bool notes = false) {
	appcore::PadAsk q;
	q.machine = machine.load(std::memory_order_relaxed), q.notes = notes, q.e = e;
	fromUi.push(q);
}
void target(int64_t id, const std::string& slug) {
	if (id == machine.load(std::memory_order_relaxed)) return;
	const Layout l = layout(slug);
	rows = l.rows, base = l.base, across = l.across, most = l.most;
	machine.store(id, std::memory_order_release);
}
void show() { ask(PushEvent(), true); }
void pad(bool down, int r, int c, int v) { ask(down ? PushEvent::padDown(r, c, v) : PushEvent::padUp(r, c)); }
void chord(int64_t to, push::Button held, const PushEvent& down, const PushEvent& up) {
	appcore::PadAsk q;
	q.machine = to, q.notes = true;
	fromUi.push(q);  // it takes the Push, on its notes
	q.notes = false;
	const bool two = held != push::Button::None;
	if (two) q.e = PushEvent::buttonPress(held, true), fromUi.push(q);
	q.e = down, fromUi.push(q), q.e = up, fromUi.push(q);
	if (two) q.e = PushEvent::buttonPress(held, false), fromUi.push(q);
}
bool note(bool down, int n, int v) { return n < 0 || n > 127 || fromPage.push(uint16_t(n << 8 | (down ? math::clamp(v, 1, 127) : 0))); }
void press(push::Button b) { ask(PushEvent::buttonPress(b, true)), ask(PushEvent::buttonPress(b, false)); }

// ------------------------------------------------------------- a MIDI keyboard

std::string midi;
std::atomic<bool> asPlayed{true};
struct Port {
	rack::midi::InputQueue in;
	std::string name;
	std::atomic<uint32_t> tag{0};    // of its name (Control.hpp)
	std::atomic<bool> plays{true};   // a keyboard; else its knobs only
};
static constexpr int kPorts = 8;
static std::atomic<Port*> ports[kPorts];
static std::atomic<uint32_t> notes{0};
static std::atomic<bool> gone{false};  // a port was closed: what its keys held is let go
static std::atomic<bool> away_{false};

static bool mayBe(const std::string& n) {
	const std::string l = string::lowercase(n);
	for (const char* no : {"push", "launch control", "lcxl"})
		if (l.find(no) != std::string::npos) return false;
	return !n.empty() && !xldev::classify(n.c_str()).xl;
}
/// The second ports of a keyboard ("MIDIIN2 (...)", "... DAW In") speak to a studio program: only when asked for.
static bool mainPort(const std::string& n) { return n.rfind("MIDIIN", 0) != 0 && n.find("DAW") == std::string::npos && n.find("MCU") == std::string::npos; }

/// Without the number Windows gives the port: it changes with what is plugged in.
std::string bare(std::string n) {
#ifndef ARCH_MAC  // there, no number is added: "Inpulse 200" is its name
	size_t e = n.size();
	while (e > 0 && std::isdigit(uint8_t(n[e - 1]))) e--;
	if (e > 0 && n[e - 1] == ' ') n.resize(e);
#endif
	return string::trim(n);
}

struct Found { int driver, device; std::string name; };
static std::vector<Found> all() {
	std::vector<Found> v;
	for (int d : rack::midi::getDriverIds()) {
		rack::midi::Driver* dr = d >= 0 ? rack::midi::getDriver(d) : nullptr;  // < 0: Rack's own, the computer's keys among them
		if (!dr) continue;
		try {
			for (int id : dr->getInputDeviceIds())
				if (const std::string n = dr->getInputDeviceName(id); mayBe(n)) v.push_back({d, id, n});
		}
		catch (Exception& e) { WARN("MIDI: %s", e.what()); }
	}
	return v;
}
std::vector<std::string> inputs() {
	std::vector<std::string> v;
	for (const Found& f : all())
		if (std::find(v.begin(), v.end(), bare(f.name)) == v.end()) v.push_back(bare(f.name));
	return v;
}
std::string playing() {
	std::string s;
	for (auto& a : ports)
		if (Port* p = a.load(); p && !p->name.empty() && p->plays) s += (s.empty() ? "" : ", ") + bare(p->name);
	return s;
}
static std::string taken;
std::string busy() { return taken; }
static double lookAt = 0.0;
static bool every_ = false;
static std::vector<std::string> named_;
static std::vector<Seen> seen_;
void controllers(bool every, const std::vector<std::string>& names) {
	if (every == every_ && names == named_) return;
	every_ = every, named_ = names, lookAt = 0.0;
}
std::vector<Seen> seen() { return seen_; }
std::string nameOf(uint32_t tag) {
	for (auto& a : ports)
		if (Port* p = a.load(); p && !p->name.empty() && p->tag.load() == tag) return bare(p->name);
	return "";
}
void away(bool on) { away_ = on, gone = true; }
void letGo() { gone.store(true, std::memory_order_release); }
void step(double now) {
	static std::string asked;
	if (now < lookAt && asked == midi) return;
	lookAt = now + 2.0, asked = midi;
	const std::vector<Found> f = all();
	auto plays = [&](const Found& x) { return midi.empty() ? mainPort(x.name) && !dj::known(bare(x.name)) : midi == bare(x.name); };
	auto wanted = [&](const Found& x) { return plays(x) || dj::wants(bare(x.name)) || (every_ && mainPort(x.name)) || std::find(named_.begin(), named_.end(), bare(x.name)) != named_.end(); };
	for (auto& a : ports) {  // gone, or no longer wanted. The port itself stays: the audio thread may be reading it
		Port* p = a.load();
		if (!p || p->name.empty()) continue;
		bool here = false;
		for (const Found& x : f) here = here || (x.name == p->name && wanted(x));
		for (const Found& x : f)
			if (here && x.name == p->name && p->plays.exchange(plays(x)) != plays(x)) gone.store(true, std::memory_order_release);  // its knobs only, from here
		if (!here) INFO("MIDI keyboard closed: %s", p->name.c_str()), p->in.setDeviceId(-1), p->name.clear(), gone.store(true, std::memory_order_release);
	}
	static std::map<std::string, double> refused;  // held by another program: asked again half a minute later
	std::string held;
	auto no = [&](const Found& x) {
		if (plays(x)) held += (held.empty() ? "" : ", ") + bare(x.name);
	};
	for (const Found& x : f) {
		if (!wanted(x)) continue;
		if (refused.count(x.name) && now < refused[x.name]) {
			no(x);
			continue;
		}
		bool open = false;
		for (auto& a : ports)
			if (Port* p = a.load()) open = open || p->name == x.name;
		if (open) continue;
		for (auto& a : ports) {
			Port* p = a.load();
			if (p && !p->name.empty()) continue;
			if (!p) p = new Port;
			p->tag = control::tagOf(bare(x.name)), p->plays = plays(x);
			try {
				p->in.setDriverId(x.driver), p->in.setDeviceId(x.device);
			}
			catch (Exception& e) { WARN("MIDI keyboard %s: %s", x.name.c_str(), e.what()); }
			if (p->in.getDeviceId() == x.device) p->name = x.name, INFO("MIDI keyboard: %s", x.name.c_str());
			else refused[x.name] = now + 30.0, no(x);
			a.store(p, std::memory_order_release);
			break;
		}
	}
	taken = held;
	const std::vector<Seen> before = seen_;
	seen_.clear();
	for (const Found& x : f) {
		Seen s;
		s.name = bare(x.name), s.state = refused.count(x.name) && now < refused[x.name] ? Seen::HELD : Seen::CLOSED;
		for (auto& a : ports)
			if (Port* p = a.load(); p && p->name == x.name) s.state = Seen::OPEN;
		if (mainPort(x.name) || s.state == Seen::OPEN) seen_.push_back(s);
	}
	static bool first = true;
	for (const Seen& s : seen_)
		if (!first && !dj::known(s.name) && std::none_of(before.begin(), before.end(), [&](const Seen& b) { return b.name == s.name; }))
			host::get().notice(s.name + (s.state == Seen::HELD ? " is held by another program" : midi == "-" ? ": found. MIDI, LEARN: its knobs" : ": its keys play the machine shown. MIDI, LEARN: its knobs"), s.state == Seen::HELD);
	first = false;
}
void close() {
	for (auto& a : ports)
		if (Port* p = a.exchange(nullptr)) p->in.setDeviceId(-1), delete p;
}
bool heard() {
	static uint32_t seen = 0;
	static double at = -1.0;
	if (const uint32_t n = notes.load(std::memory_order_relaxed); n != seen) seen = n, at = system::getTime();
	return system::getTime() - at < 0.5;
}

// --------------------------------------------------------------- audio thread

struct Hands {
	static constexpr int kOut = 128;
	appcore::PadAsk out[kOut];
	int first = 0, count = 0;
	int8_t padOf[128];         // of a note held, -1 = none
	uint8_t held[push::kPadCount] = {};
	int8_t own[push::kPadCount];  // the note a pad plays as it is, -1 = the pad's
	bool pedal = false, waits[128] = {};
	bool paged[128] = {};  // struck by the page, which lets it go: not a key held on a keyboard
	int64_t of = -1;
	rack::midi::Message m;
	Hands() { std::fill(padOf, padOf + 128, int8_t(-1)), std::fill(own, own + push::kPadCount, int8_t(-1)); }

	void give(const PushEvent& e) {
		if (count >= kOut) return;
		appcore::PadAsk& q = out[(first + count++) % kOut];
		q.machine = of, q.notes = e.type == PushEvent::Type::PadDown, q.e = e;  // a keyboard plays notes, never the steps
	}
	/// The pad of a note: on a keyboard the nearest one of the scale, an octave
	/// away when the pads stop before; elsewhere one pad after the other.
	int find(int note) const {
		const int n = rows.load(std::memory_order_relaxed), b = base.load(std::memory_order_relaxed), a = across.load(std::memory_order_relaxed);
		if (n <= 0) {
			const int k = note - b, r = theory::floorDiv(k, a);
			return k < 0 || k >= most.load(std::memory_order_relaxed) || r >= push::kPadRows ? -1 : r * push::kPadCols + k % a;
		}
		const core::Transport& t = core::Registry::get().transport;
		const theory::Scale& s = theory::mood(t.mood.load(std::memory_order_relaxed));
		const int top = 3 * (n - 1) + push::kPadCols - 1;
		int d = theory::pitchToDegree(s, t.root.load(std::memory_order_relaxed), note - b);
		while (d < 0) d += s.size;
		while (d > top) d -= s.size;
		const int r = math::clamp((d - 2) / 3, 0, n - 1);
		return r * push::kPadCols + d - 3 * r;
	}
	/// The pads of the machine as a keyboard, when the keys play their own notes.
	appcore::NoteGrid grid() const {
		appcore::NoteGrid g;
		if (asPlayed.load(std::memory_order_relaxed))
			core::Registry::get().forEach([&](Instrument* i) {
				if (i->id == of) g = i->appNotes();
			});
		return g;
	}
	/// The place of a note played as it is: the pad of the scale nearest to it, else the
	/// nearest one free. Every pad held (the pedal): the nearest one, taken over.
	int place(int note, const appcore::NoteGrid& g) {
		const core::Transport& t = core::Registry::get().transport;
		const theory::Scale& s = theory::mood(t.mood.load(std::memory_order_relaxed));
		const int n = std::min(g.rows, push::kPadRows), top = g.across * (n - 1) + push::kPadCols - 1;
		int d = theory::pitchToDegree(s, t.root.load(std::memory_order_relaxed), note - g.low);
		while (d < 0) d += s.size;
		while (d > top) d -= s.size;
		int best = -1, any = 0, near = 1 << 20, nearAny = 1 << 20;
		for (int p = 0; p < n * push::kPadCols; p++) {
			const int c = p % push::kPadCols, gap = 16 * std::abs(p / push::kPadCols * g.across + c - d) + std::abs(c - 3);
			if (gap < nearAny) nearAny = gap, any = p;
			if (!held[p] && gap < near) near = gap, best = p;
		}
		if (best >= 0) return best;
		for (int k = 0; k < 128; k++)
			if (padOf[k] == any) padOf[k] = -1, waits[k] = false;
		held[any] = 1, up(any);
		return any;
	}
	void let(int p) {
		PushEvent e = PushEvent::padUp(p / push::kPadCols, p % push::kPadCols);
		e.note = own[p], own[p] = -1;
		give(e);
	}
	void up(int p) {
		if (p >= 0 && held[p] && !--held[p]) let(p);
	}
	void off(int n) {
		if (pedal) waits[n] = padOf[n] >= 0;
		else up(padOf[n]), padOf[n] = -1;
	}
	void on(int n, int v) {
		up(padOf[n]), padOf[n] = -1, waits[n] = paged[n] = false;
		const appcore::NoteGrid g = grid();
		const int p = g.rows > 0 ? place(n, g) : find(n);
		notes.fetch_add(1, std::memory_order_relaxed);
		if (p < 0) return;
		if (held[p]) let(p);  // struck again
		held[p]++, padOf[n] = int8_t(p);
		PushEvent e = PushEvent::padDown(p / push::kPadCols, p % push::kPadCols, v);
		if (g.rows > 0) e.note = own[p] = int8_t(n);
		give(e);
	}
	void page(int n, int v) {
		if (!v) {
			if (paged[n]) paged[n] = false, off(n);
			return;
		}
		const bool hand = padOf[n] >= 0 && !paged[n];
		on(n, v), paged[n] = !hand;
	}
	void sustain(bool on) {
		pedal = on;
		if (!on)
			for (int n = 0; n < 128; n++)
				if (waits[n]) waits[n] = false, up(padOf[n]), padOf[n] = -1;
	}
	void silence() {
		pedal = false;
		for (int n = 0; n < 128; n++) waits[n] = paged[n] = false, up(padOf[n]), padOf[n] = -1;
	}
	void take(uint32_t tag, bool plays) {
		if (dj::take(tag, m)) return;
		if (m.getSize() < 2) return;
		const int a = m.bytes[1] & 127, b = m.getSize() > 2 ? m.bytes[2] & 127 : 0;
		if (m.bytes[0] >> 4 == 0xB && a < 120 && a != 64) {  // a knob, a fader, a button (Control.cpp)
			control::Event e;
			e.tag = tag, e.channel = m.bytes[0] & 15, e.cc = uint8_t(a), e.value = uint8_t(b);
			return control::post(e);
		}
		if (!plays) return;
		switch (m.bytes[0] >> 4) {
			case 0x9: b ? on(a, b) : off(a); break;
			case 0x8: off(a); break;
			case 0xB:
				if (a == 64) sustain(b >= 64);
				else if (a == 120 || a == 123) silence();
				break;
			case 0xD: {
				PushEvent e;
				e.type = PushEvent::Type::ChannelPressure, e.value = uint8_t(a);
				bool any = false;
				for (uint8_t h : held) any = any || h;
				if (any) give(e);
				break;
			}
			default: break;
		}
	}
};
static Hands hands;
}  // namespace keys

namespace appcore {
bool nextPad(int64_t frame, PadAsk& out) {
	using namespace keys;
	if (fromUi.pop(out)) return true;
	Hands& h = hands;
	if (!h.count && !(frame & 15)) {
		const int64_t now = machine.load(std::memory_order_acquire);
		if (now != h.of) h.silence(), h.of = now;  // what is held is let go where it was struck
		const bool shut = gone.load(std::memory_order_relaxed) && gone.exchange(false, std::memory_order_acquire), deaf = away_.load(std::memory_order_relaxed);
		for (auto& a : ports)
			if (keys::Port* p = a.load(std::memory_order_acquire)) {
				if (shut || deaf)
					while (p->in.tryPop(&h.m, INT64_MAX)) {}  // what it sent last is not played after it
				while (h.count < Hands::kOut / 2 && p->in.tryPop(&h.m, frame)) h.take(p->tag.load(std::memory_order_relaxed), p->plays.load(std::memory_order_relaxed));
			}
		if (shut) h.silence();
		for (uint16_t w; h.count < Hands::kOut / 2 && fromPage.pop(w);) h.page(w >> 8, w & 127);
	}
	if (!h.count) return false;
	out = h.out[h.first];
	h.first = (h.first + 1) % Hands::kOut, h.count--;
	return true;
}
}  // namespace appcore
