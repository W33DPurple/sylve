#include "Keys.hpp"
#include "Host.hpp"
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
static const struct { const char* slug; Layout l; } kLayouts[] = {
	{"Foret", {0, 36, 4, 16, "The eight drums: Z X C V and A S D F, or the lower left pads. The upper rows are the steps."}},
	{"Racine", {8, 48, 8, 64, "A keyboard in the scale, low at the bottom left. One note at a time."}},
	{"Spore", {7, 48, 8, 64, "A keyboard in the scale, low at the bottom left. The top row: the cries of the acid."}},
	{"Chant", {8, 48, 8, 64, "A keyboard in the scale: the machines that follow the melody play it."}},
	{"Canopee", {4, 48, 8, 64, "The four lower rows: a keyboard in the scale. The four upper ones: chords, one pad each."}},
	{"Pollen", {4, 48, 8, 64, "The four lower rows: a keyboard in the scale. The four upper ones: chords, one pad each."}},
	{"Source", {4, 48, 8, 64, "The four lower rows: a keyboard in the scale. The four upper ones: chords, one pad each."}},
	{"Atelier", {8, 48, 8, 64, "A keyboard in the scale, low at the bottom left."}},
	{"Lisiere", {8, 48, 8, 64, "A keyboard in the scale for the track chosen, low at the bottom left."}},
	{"Rosee", {0, 48, 8, 64, "A column is a voice: a pad strikes it, low at the bottom."}},
	{"Brume", {0, 48, 8, 64, "A column is a layer: a pad gives it its note, and it stays."}},
	{"Friche", {0, 48, 8, 64, "A column is a layer: a pad gives it its note, and it stays."}},
	{"Graine", {0, 36, 8, 64, "The two lower rows play the sample chosen; the top row, the eight samples."}},
	{"Recolte", {0, 36, 8, 64, "Each pad is a slice of the loop."}},
	{"Orage", {0, 36, 8, 64, "A pad held is an effect on everything. The two lower rows: the favourites."}},
	{"Luciole", {0, 36, 8, 64, "The pads choose the image: scenes, styles, colours."}},
};
Layout layout(const std::string& slug) {
	for (auto& k : kLayouts)
		if (slug == k.slug) return k.l;
	return {0, 36, 8, 0, "The pads of this machine, as on a Push."};
}

// ------------------------------------------------------------------ UI thread

static SpscQueue<appcore::PadAsk, 256> fromUi;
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
void press(push::Button b) { ask(PushEvent::buttonPress(b, true)), ask(PushEvent::buttonPress(b, false)); }

// ------------------------------------------------------------- a MIDI keyboard

std::string midi;
struct Port {
	rack::midi::InputQueue in;
	std::string name;
};
static constexpr int kPorts = 4;
static std::atomic<Port*> ports[kPorts];
static std::atomic<uint32_t> notes{0};

static bool mayBe(const std::string& n) {
	const std::string l = string::lowercase(n);
	for (const char* no : {"push", "launch control", "lcxl"})
		if (l.find(no) != std::string::npos) return false;
	return !n.empty() && !xldev::classify(n.c_str()).xl;
}
/// The second ports of a keyboard ("MIDIIN2 (...)", "... DAW In") speak to a studio program: only when asked for.
static bool mainPort(const std::string& n) { return n.rfind("MIDIIN", 0) != 0 && n.find("DAW") == std::string::npos && n.find("MCU") == std::string::npos; }

/// Without the number Windows gives the port: it changes with what is plugged in.
static std::string bare(std::string n) {
	while (!n.empty() && std::isdigit(uint8_t(n.back()))) n.pop_back();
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
		if (Port* p = a.load(); p && !p->name.empty()) s += (s.empty() ? "" : ", ") + bare(p->name);
	return s;
}
static double lookAt = 0.0;
void step(double now) {
	static std::string asked;
	if (now < lookAt && asked == midi) return;
	lookAt = now + 2.0, asked = midi;
	const std::vector<Found> f = all();
	auto wanted = [&](const Found& x) { return midi.empty() ? mainPort(x.name) : midi == bare(x.name); };
	for (auto& a : ports) {  // gone, or no longer wanted. The port itself stays: the audio thread may be reading it
		Port* p = a.load();
		if (!p || p->name.empty()) continue;
		bool here = false;
		for (const Found& x : f) here = here || (x.name == p->name && wanted(x));
		if (!here) INFO("MIDI keyboard closed: %s", p->name.c_str()), p->in.setDeviceId(-1), p->name.clear();
	}
	static std::map<std::string, double> refused;  // held by another program: asked again half a minute later
	for (const Found& x : f) {
		if (!wanted(x) || (refused.count(x.name) && now < refused[x.name])) continue;
		bool open = false;
		for (auto& a : ports)
			if (Port* p = a.load()) open = open || p->name == x.name;
		if (open) continue;
		for (auto& a : ports) {
			Port* p = a.load();
			if (p && !p->name.empty()) continue;
			if (!p) p = new Port;
			try {
				p->in.setDriverId(x.driver), p->in.setDeviceId(x.device);
			}
			catch (Exception& e) { WARN("MIDI keyboard %s: %s", x.name.c_str(), e.what()); }
			if (p->in.getDeviceId() == x.device) p->name = x.name, INFO("MIDI keyboard: %s", x.name.c_str());
			else refused[x.name] = now + 30.0;
			a.store(p, std::memory_order_release);
			break;
		}
	}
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
	bool pedal = false, waits[128] = {};
	int64_t of = -1;
	rack::midi::Message m;
	Hands() { std::fill(padOf, padOf + 128, int8_t(-1)); }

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
	void up(int p) {
		if (p >= 0 && held[p] && !--held[p]) give(PushEvent::padUp(p / push::kPadCols, p % push::kPadCols));
	}
	void off(int n) {
		if (pedal) waits[n] = padOf[n] >= 0;
		else up(padOf[n]), padOf[n] = -1;
	}
	void on(int n, int v) {
		up(padOf[n]), padOf[n] = -1, waits[n] = false;
		const int p = find(n);
		notes.fetch_add(1, std::memory_order_relaxed);
		if (p < 0) return;
		if (held[p]) give(PushEvent::padUp(p / push::kPadCols, p % push::kPadCols));  // struck again
		held[p]++, padOf[n] = int8_t(p);
		give(PushEvent::padDown(p / push::kPadCols, p % push::kPadCols, v));
	}
	void sustain(bool on) {
		pedal = on;
		if (!on)
			for (int n = 0; n < 128; n++)
				if (waits[n]) waits[n] = false, up(padOf[n]), padOf[n] = -1;
	}
	void silence() {
		pedal = false;
		for (int n = 0; n < 128; n++) waits[n] = false, up(padOf[n]), padOf[n] = -1;
	}
	void take() {
		if (m.getSize() < 2) return;
		const int a = m.bytes[1] & 127, b = m.getSize() > 2 ? m.bytes[2] & 127 : 0;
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
		for (auto& a : ports)
			if (keys::Port* p = a.load(std::memory_order_acquire))
				while (h.count < Hands::kOut / 2 && p->in.tryPop(&h.m, frame)) h.take();
	}
	if (!h.count) return false;
	out = h.out[h.first];
	h.first = (h.first + 1) % Hands::kOut, h.count--;
	return true;
}
}  // namespace appcore
