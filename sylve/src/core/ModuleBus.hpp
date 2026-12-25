#pragma once
// (2026-11-23, plateau) A module of the rack as the effect of one of Core's
// buses, by an invisible cable. Pure C++17, no Rack header
// (tests/test_module_bus.cpp); the Rack side is in core/PushCore.cpp
// (modScan, the UI thread; modBusStep, the audio thread).
//
// The modules: Valley's PLATEAU (a reverb) and Alright Devices' CHRONOBLOB 2
// (a delay). Their code is theirs and stays theirs: Core writes its send into
// their audio inputs and reads their outputs as its return, no cable drawn,
// nothing written in the patch (a port is not saved; their settings are, by
// them, as when they are turned with the mouse).
//
//   TYPE of the bus      PLATEAU / CHRONO, after CHORUS (sfx::FAM_MODULE).
//   carried when         the module is in the rack, no cable in Core's RETURN
//                        of that bus, no ORAGE declared on it; two buses of the
//                        same TYPE: the first one carries it (the other is
//                        silent and says why).
//   lets go when         another TYPE, the module removed, a cable in RETURN:
//                        send and return fade out in kFadeSeconds, then the
//                        module's inputs are let go (free ports again, as if
//                        no cable). Removed: the last sample it gave fades.
//   one of its inputs    has a real cable: Core does not write that one (the
//                        cable feeds it), it still reads the outputs.
//   a new Core           (not read from a patch): bus A takes PLATEAU when a
//                        Plateau is in the rack and A still has its factory
//                        TYPE (224), B CHRONO likewise (ECHO). A saved patch
//                        keeps the TYPE it saved, and says once that the
//                        module is there and how to take it.
//   its settings         Volume > Device > BUSES: encoders 2-8 are the
//                        module's own (names, ranges, units read in its
//                        ParamQuantity); more than seven: encoder 8 = PAGE,
//                        2-7 six a page. Written in the module (its panel
//                        moves), in Core's Undo (Mix::ext).
//
// Timing: the send of frame f is in the module's inputs during frame f; the
// module reads it in f or f + 1 depending on the order Rack runs them in, and
// its output comes back the same way: one or two samples late, as a cable
// (one) would be.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {
namespace modbus {

constexpr int kKinds = 2;  // index = sfx::BusModuleKind - 1
struct Slug {
	const char* plugin;
	const char* model;
	const char* word;  // the screens' (and the TYPE's) word
	const char* name;  // what the sentences say
};
constexpr Slug kSlugs[kKinds] = {{"Valley", "Plateau", "PLATEAU", "Plateau"},
                                 {"AlrightDevices", "Chronoblob2", "CHRONO", "Chronoblob 2"}};
/// The kind (1, 2) of a plugin / model, 0 = none.
inline int kindOf(const char* plugin, const char* model) {
	for (int k = 0; k < kKinds; k++)
		if (plugin && model && std::strcmp(plugin, kSlugs[k].plugin) == 0 && std::strcmp(model, kSlugs[k].model) == 0)
			return k + 1;
	return 0;
}
inline const char* wordOf(int kind) { return kind >= 1 && kind <= kKinds ? kSlugs[kind - 1].word : "MODULE"; }
inline const char* nameOf(int kind) { return kind >= 1 && kind <= kKinds ? kSlugs[kind - 1].name : "module"; }

constexpr int kMaxParams = 40;
constexpr int kNameLen = 8;   // a column of the Push
constexpr int kTextLen = 12;  // a value (cut to a column on the screen, whole in the sentences)
constexpr int kLongLen = 24;  // the whole name, for the sentences
constexpr float kFadeSeconds = 0.005f;

/// The screen's name of a setting in eight letters: "Decay" DECAY, "Pre-delay"
/// PREDELAY, "Input low cut" INPLOCUT (each word cut, the first one longest).
inline void shortName(const char* in, char* out, size_t n) {
	if (!n)
		return;
	out[0] = 0;
	if (!in)
		return;
	char up[64];
	size_t u = 0;
	for (const char* p = in; *p && u + 1 < sizeof(up); p++) {
		char c = *p;
		if (c >= 'a' && c <= 'z')
			c = static_cast<char>(c - 'a' + 'A');
		if (c == '-' || c == '_' || c == '/' || c == '.')
			c = ' ';
		if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '%' || c == '+')
			up[u++] = c;
	}
	up[u] = 0;
	// The words.
	const char* w[8];
	size_t wl[8];
	int nw = 0;
	for (size_t i = 0; i < u && nw < 8;) {
		while (i < u && up[i] == ' ')
			i++;
		if (i >= u)
			break;
		size_t s = i;
		while (i < u && up[i] != ' ')
			i++;
		w[nw] = up + s;
		wl[nw] = i - s;
		nw++;
	}
	size_t room = n - 1 < static_cast<size_t>(kNameLen) ? n - 1 : static_cast<size_t>(kNameLen);
	// With spaces, when it fits.
	size_t total = 0;
	for (int i = 0; i < nw; i++)
		total += wl[i] + (i ? 1 : 0);
	size_t o = 0;
	if (total <= room) {
		for (int i = 0; i < nw; i++) {
			if (i)
				out[o++] = ' ';
			for (size_t j = 0; j < wl[i]; j++)
				out[o++] = w[i][j];
		}
		out[o] = 0;
		return;
	}
	// Without, each word cut to its share (the first one gets what is left).
	size_t joined = 0;
	for (int i = 0; i < nw; i++)
		joined += wl[i];
	if (joined <= room) {
		for (int i = 0; i < nw; i++)
			for (size_t j = 0; j < wl[i]; j++)
				out[o++] = w[i][j];
		out[o] = 0;
		return;
	}
	if (nw <= 0)
		return;
	size_t share = room / static_cast<size_t>(nw);
	if (share < 2)
		share = 2;
	size_t keep[8];
	size_t used = 0;
	for (int i = 0; i < nw; i++) {
		keep[i] = wl[i] < share ? wl[i] : share;
		used += keep[i];
	}
	// What is left goes to the last word first ("Input low cut" INPLOCUT: the cut stays a CUT).
	for (int j = 0; j < nw && used < room; j++) {
		int i = j == 0 ? nw - 1 : j - 1;  // the last word, then from the first on
		size_t more = wl[i] - keep[i];
		size_t add = more < room - used ? more : room - used;
		keep[i] += add;
		used += add;
	}
	for (int i = 0; i < nw && o < room; i++)
		for (size_t j = 0; j < keep[i] && o < room; j++)
			out[o++] = w[i][j];
	out[o] = 0;
}

/// What the UI thread found of one module, for the audio thread (published
/// whole, core::modbus::Shared).
struct Found {
	int64_t id = -1;          // -1: none in the rack
	const void* model = nullptr;  // its rack::plugin::Model (the audio thread checks the module is still that)
	int inL = -1, inR = -1, outL = -1, outR = -1;
	bool inCabled[2] = {false, false};  // a real cable in its input L / R
	int nParams = 0;
	int16_t param[kMaxParams] = {};
	float min[kMaxParams] = {}, max[kMaxParams] = {}, def[kMaxParams] = {};
	uint8_t snap[kMaxParams] = {};
	char name[kMaxParams][kNameLen + 1] = {};
	char longName[kMaxParams][kLongLen + 1] = {};
	char text[kMaxParams][kTextLen + 1] = {};
	// (2026-11-23, plateau) The setting that lets the dry through (Plateau's
	// Dry level, Chronoblob's Dry/Wet) and the value a send bus wants of it.
	int dryParam = -1;
	float dryTarget = 0.f;
	uint32_t serial = 0;  // one more at each publication
	bool present() const { return id >= 0 && inL >= 0 && outL >= 0; }
};

/// The port of a module by its name: "Left", "In L", "Audio left input"...
/// `side` 0 left, 1 right; `skipCv`: a name with CV / clock / trig / gate is not audio.
inline bool audioPortName(const char* name, int side) {
	if (!name)
		return false;
	char low[64];
	size_t i = 0;
	for (; name[i] && i + 1 < sizeof(low); i++) {
		char c = name[i];
		low[i] = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
	}
	low[i] = 0;
	const char* bad[] = {"cv", "clock", "trig", "gate", "freeze", "clear", "sync", "tap", "reset", "mod", "time", "feedback", "mix"};
	for (const char* b : bad)
		if (std::strstr(low, b))
			return false;
	if (std::strstr(low, side ? "right" : "left"))
		return true;
	// A word alone: "l", "in l", "l in", "out l".
	const char want = side ? 'r' : 'l';
	for (size_t k = 0; k < i; k++)
		if (low[k] == want && (k == 0 || low[k - 1] == ' ') && (k + 1 == i || low[k + 1] == ' '))
			return true;
	return false;
}
/// A setting worth an encoder: not a CV attenuator, not a button of the panel
/// that only makes sense held ("Clear"), named.
inline bool settingName(const char* name) {
	if (!name || !name[0])
		return false;
	char low[64];
	size_t i = 0;
	for (; name[i] && i + 1 < sizeof(low); i++) {
		char c = name[i];
		low[i] = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
	}
	low[i] = 0;
	if (std::strstr(low, " cv") || std::strncmp(low, "cv", 2) == 0 || std::strstr(low, "attenu"))
		return false;
	// A button that acts while held (Plateau's Clear, its Hold beside Hold toggle): not for an encoder.
	const char* held[] = {"clear", "hold", "reset", "tap", "trigger"};
	for (const char* h : held)
		if (std::strcmp(low, h) == 0)
			return false;
	return true;
}

// --- the rules -------------------------------------------------------------------
/// The bus that carries module `kind` now: the first whose TYPE is it, when
/// the module is in the rack and nothing else answers on that bus (a cable in
/// its RETURN, an ORAGE declared on it); -1 = none. `typeKind[b]`: the module
/// of bus b's TYPE (sfx::moduleOfBusType), 0 = an engine of the plugin, OFF.
inline int carrier(int kind, const int* typeKind, bool present, const bool* taken, int buses = 4) {
	if (!present || kind <= 0)
		return -1;
	for (int b = 0; b < buses; b++)
		if (typeKind[b] == kind && !taken[b])
			return b;
	return -1;
}
/// The first bus whose TYPE is module `kind`, carried or not; -1 none.
inline int firstOfType(int kind, const int* typeKind, int buses = 4) {
	for (int b = 0; b < buses; b++)
		if (typeKind[b] == kind)
			return b;
	return -1;
}

/// One invisible cable: which bus, which module, its fade.
struct Link {
	float g = 0.f;      // 0..1, the send and the return
	int bus = -1;       // the bus carried (while fading out: the one it carried)
	int64_t id = -1;    // the module
	bool driving = false;  // the module's free inputs are Core's
	float lastL = 0.f, lastR = 0.f;  // the last sample it gave (it may go)
	float step = 1.f / (kFadeSeconds * 48000.f);

	struct Step {
		bool write = false;    // write the send into its inputs, read its outputs
		bool release = false;  // let its inputs go now (it is still there)
		bool held = false;     // it is gone: the return is lastL / lastR fading
		int bus = -1;          // the bus to take the send from and give the return to
		float g = 0.f;
	};
	void setSampleRate(float sr) { step = 1.f / (kFadeSeconds * (sr > 1000.f ? sr : 48000.f)); }
	/// One sample. `wantBus` / `wantId`: what should be carried now (-1: none);
	/// `valid`: module `id` (the one held now) is still in the rack.
	Step advance(int wantBus, int64_t wantId, bool valid) {
		Step s;
		if (driving && !valid) {
			// Gone under us: no port to let go, its last sample fades.
			g -= step;
			if (g <= 0.f) {
				g = 0.f;
				driving = false;
				bus = -1;
				id = -1;
				lastL = lastR = 0.f;
				return s;
			}
			s.held = true;
			s.bus = bus;
			s.g = g;
			return s;
		}
		bool same = driving && wantBus == bus && wantId == id;
		if (driving && !same) {
			g -= step;
			if (g <= 0.f) {
				g = 0.f;
				driving = false;
				s.release = true;
				s.bus = bus;
				bus = -1;
				id = -1;
				lastL = lastR = 0.f;
				return s;
			}
		}
		else if (!driving && wantBus >= 0 && wantId >= 0) {
			driving = true;
			bus = wantBus;
			id = wantId;
			g = 0.f;
		}
		if (!driving)
			return s;
		if (same && g < 1.f)
			g = g + step < 1.f ? g + step : 1.f;
		s.write = true;
		s.bus = bus;
		s.g = g;
		return s;
	}
	/// The return of this sample: what the module gave (`l`, `r`, when write) or what it gave last.
	void back(const Step& s, float l, float r, float& ol, float& orr) {
		if (s.write) {
			if (!std::isfinite(l) || !std::isfinite(r))
				l = r = 0.f;
			lastL = l;
			lastR = r;
			ol = l * s.g;
			orr = r * s.g;
		}
		else if (s.held) {
			ol = lastL * s.g;
			orr = lastR * s.g;
		}
		else
			ol = orr = 0.f;
	}
};

/// The setting that lets the dry through, by kind: its name, and whether a
/// send bus wants it at its minimum (Plateau's Dry level 0) or its maximum
/// (Chronoblob's Dry/Wet all wet).
struct DrySpec {
	const char* name;
	bool toMax;
};
constexpr DrySpec kDry[kKinds] = {{"Dry level", false}, {"Dry/Wet", true}};

/// On a send bus the dry must not come back (it would be the channel twice):
/// when Core takes the module (the cable made), that setting goes to the
/// send's value once; when the cable goes (another TYPE, a cable in RETURN,
/// Core removed or bypassed) the value of before comes back, if the module is
/// still there and the setting was not touched since. Turned meanwhile (the
/// mouse, the Push): left as it is. A patch saved while carried reloads what
/// it saved (the value of before is then the one it saved).
struct DryTake {
	bool on = false;
	int64_t id = -1;
	int param = -1;
	float before = 0.f, set = 0.f;
	/// The cable is made: true = write `write` into `param` of module `id`.
	bool take(int64_t mod, int p, float now, float target, float& write) {
		on = false;
		if (mod < 0 || p < 0 || !std::isfinite(now))
			return false;
		on = true;
		id = mod;
		param = p;
		before = now;
		set = target;
		write = target;
		return now != target;
	}
	/// The cable goes, the module still there (`now`: the setting now): true =
	/// write `write` back. Forgotten either way.
	bool giveBack(float now, float& write) {
		bool was = on;
		on = false;
		if (!was || !std::isfinite(now) || std::fabs(now - set) > 1e-6f)
			return false;  // turned since: his
		write = before;
		return before != now;
	}
	/// The module went with the cable: nothing to give back.
	void forget() { on = false; }
};

/// A new Core: A takes PLATEAU, B CHRONO, when the module shows up and the
/// bus still has its factory TYPE. A patch read: disarmed (it keeps its TYPE).
struct Defaults {
	bool armed[kKinds] = {true, true};
	static constexpr int kBusOf[kKinds] = {0, 1};
	/// The TYPE bus kBusOf[k] takes now, -1 = nothing to do. `factory`: its
	/// TYPE in a new Core; `now`: its TYPE now; `moduleType`: the module's TYPE.
	int take(int k, bool present, int now, int factory, int moduleType) {
		if (k < 0 || k >= kKinds || !armed[k] || !present)
			return -1;
		armed[k] = false;
		return now == factory ? moduleType : -1;
	}
	void disarm() { armed[0] = armed[1] = false; }
	void arm() { armed[0] = armed[1] = true; }
};

/// The pages of a module's settings on encoders 2-8 (enc 1..7 here; 0 is TYPE).
struct Pages {
	static int perPage(int n) { return n <= 7 ? 7 : 6; }
	static int count(int n) { return n <= 7 ? 1 : (n + 5) / 6; }
	static bool pageKnob(int n, int enc) { return n > 7 && enc == 7; }
	/// The setting under encoder `enc` (1..7) on page `page`, -1 none.
	static int at(int n, int page, int enc) {
		if (enc < 1 || enc > 7 || pageKnob(n, enc))
			return -1;
		int pc = count(n);
		page = page < 0 ? 0 : (page >= pc ? pc - 1 : page);
		int i = page * perPage(n) + enc - 1;
		return i < n ? i : -1;
	}
	static int clampPage(int n, int page) {
		int pc = count(n);
		return page < 0 ? 0 : (page >= pc ? pc - 1 : page);
	}
};

/// A turn of a setting: a stepped one (a switch, a list) one step a detent,
/// a continuous one 1 % of its range (Shift: 0.1 %).
inline float turned(float v, float lo, float hi, bool snap, int delta, bool fine) {
	if (!std::isfinite(v))
		v = lo;
	if (hi < lo) {
		float t = lo;
		lo = hi;
		hi = t;
	}
	float r;
	if (snap)
		r = std::round(v) + static_cast<float>(delta);
	else
		r = v + static_cast<float>(delta) * (hi - lo) * (fine ? 0.001f : 0.01f);
	return r < lo ? lo : (r > hi ? hi : r);
}

/// What Core's Undo keeps of the modules' settings (clairiere::Mix::ext): only
/// an entry kept for a turn of a module's setting carries them (`own`), so an
/// Undo of anything else never moves a module turned with the mouse since.
struct ExtMix {
	uint8_t own = 0;
	int64_t id[kKinds] = {-1, -1};
	uint8_t n[kKinds] = {0, 0};
	int16_t param[kKinds][kMaxParams] = {};
	float v[kKinds][kMaxParams] = {};
};

}  // namespace modbus
}  // namespace core
