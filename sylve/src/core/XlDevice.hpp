#pragma once
// (lot 0712, xl3) WHICH Launch Control XL is there, and how each one talks.
// Pure C++17, no Rack header (tests/test_xl3.cpp); Core opens the ports and
// sends (core/PushCore.cpp, the XL's block).
//
// Two models behind the same modes, planes, LEARN and pickup (core/XlModes.hpp):
//   mk2  (2015, USB 1235:0061): 24 pots, templates, LEDs by "Set LEDs" sysex
//        (core/LaunchXl.hpp). One MIDI port.
//   XL 3 (2025): 24 endless encoders with LEDs, 8 faders, 16 buttons, a screen.
//        Played in its DAW mode on its DAW interface (Windows: "MIDIIN2 (...)",
//        macOS: "... DAW In"), the encoders relative: no pickup, no jump.
//
// What comes from Novation's documents:
//   - Launch Control XL 3 programmer's reference guide v1.0 (PDF, Focusrite):
//     the header F0 00 20 29 02 15, DAW mode on / off (sysex 02 7F / 02 00),
//     the CCs of the DAW mode (faders 5-12, encoders 13-36 on channel 16,
//     relative rows 77-84 / 85-92 / 93-100 around 64 after B6 45/48/49 7F;
//     buttons on channel 1: rows 37-44 / 45-52, Solo/Arm 65, Mute/Select 66,
//     Page 106 / 107, Track 103 / 102, Record 118, Play 116; Shift ch 7 CC 63),
//     the mode report (ch 7 CC 30: 1 DAW Mixer, 2 DAW Control, else a Custom
//     Mode), fader pickup (B6 46), the colours (B0 <cc> <palette>), the screen
//     (04 configure, 06 text; targets 35h stationary, 36h temporary).
//     Its interfaces: MIDI (first), DAW (second), two "to DIN" (third, fourth).
//   - Launch Control XL programmer's reference (mk2): one port named "Launch
//     Control XL n", n its device ID, not shown for ID 1 (so "Launch Control
//     XL 2" / "3" may be an mk2 too); the template sysex 02 11 77.
// What is SUPPOSED (no XL here to try): that both answer the universal
// identity request (F0 7E 7F 06 01 F7) with Novation's 00 20 29; that the mk2's
// family code is 61h 00h (its USB product id, as Novation's other devices do);
// that any other family on a port of that name is an XL 3; Track < = 103 and
// > = 102 (the guide's picture reads "103/102" under "< >"); the colours of
// the palette (index 5 red, 9 orange, 13 yellow, 21 green, +2 dimmer: read on
// the guide's picture); a button sends 127 pressed, 0 released; 16 characters
// a line of the screen.
//
// Windows names are no help alone: Rack (RtMidi) puts the port's index after
// the name ("Launch Control XL 3" may be an mk2 on port 3), and an XL 3 may be
// named "Launch Control XL" too. So the scan ASKS each port (identity) and
// only falls back on the name (an mk2, as before) when nothing answers.
#include "LaunchXl.hpp"

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace xldev {

enum Model : uint8_t { M_UNKNOWN = 0, M_MK2 = 1, M_XL3 = 2 };
constexpr const char* kModelNames[3] = {"?", "mk2", "XL 3"};
/// The interfaces of a unit: the main one (mk2: its only one), the DAW one of
/// the XL 3, its "to DIN" ones (never taken).
enum Iface : uint8_t { I_MAIN = 0, I_DAW = 1, I_DIN = 2 };
/// How the model was found.
enum Source : uint8_t { S_NONE = 0, S_NAME, S_SNIFF, S_IDENTITY, S_MENU };
constexpr const char* kSourceNames[5] = {"-", "by name", "by its sysex", "identity", "menu"};

// --- the names of the ports --------------------------------------------------------
struct PortInfo {
	bool xl = false;           // a Launch Control XL (any model)
	uint8_t iface = I_MAIN;
	uint8_t hint = M_UNKNOWN;  // M_XL3 when the name can only be an XL 3 ("LCXL3", "DAW")
	char key[48] = {};         // the unit: the name without index, interface, direction
};

inline bool hasWord(const char* s, const char* w) {
	const size_t n = std::strlen(w);
	for (const char* p = std::strstr(s, w); p; p = std::strstr(p + 1, w)) {
		const bool left = p == s || p[-1] == ' ' || p[-1] == '(';
		const bool right = p[n] == 0 || p[n] == ' ' || p[n] == ')';
		if (left && right)
			return true;
	}
	return false;
}

/// One port's name, as Rack lists it, case ignored:
///   "Launch Control XL 3"            main, key "launch control xl" (3 = Rack's index)
///   "MIDIIN2 (Launch Control XL) 4"  the second interface (an XL 3's DAW one)
///   "LCXL3 1 DAW In"                 an XL 3's DAW interface (macOS), key "lcxl3 1"
///   "MIDIOUT3 (LCXL3 1)", "... DIN"  to DIN: never taken
inline PortInfo classify(const char* name) {
	PortInfo p;
	if (!name)
		return p;
	char s[96];
	size_t n = 0;
	for (const char* c = name; *c && n + 1 < sizeof(s); c++)
		s[n++] = static_cast<char>(std::tolower(static_cast<unsigned char>(*c)));
	s[n] = 0;
	auto trim = [&]() {
		while (n && s[n - 1] == ' ')
			s[--n] = 0;
	};
	trim();
#ifdef __linux__
	// ALSA, by RtMidi: "Launch Control XL 3:Launch Control XL 3 MIDI 1 24:0" (card:port, then their numbers).
	int alsa = 0;  // the interface, from 1; 0 = its name says it
	{
		size_t k = n;
		while (k && (std::isdigit(static_cast<unsigned char>(s[k - 1])) || s[k - 1] == ':'))
			k--;
		if (k && k < n && s[k - 1] == ' ' && std::strchr(s + k, ':')) {
			s[n = k] = 0;
			trim();
		}
		if (const char* c = std::strchr(s, ':')) {
			n = std::strlen(c + 1);
			std::memmove(s, c + 1, n + 1);
		}
		if (n > 7 && std::strncmp(s + n - 7, " midi ", 6) == 0 && std::isdigit(static_cast<unsigned char>(s[n - 1]))) {
			alsa = s[n - 1] - '0';
			s[n -= 7] = 0;
			trim();
		}
	}
#endif
	const char* b = s;
	while (*b == ' ')
		b++;
	// Windows' "2- Launch Control XL" (the second of two of the same name).
	{
		const char* d = b;
		while (std::isdigit(static_cast<unsigned char>(*d)))
			d++;
		if (d != b && d[0] == '-' && d[1] == ' ')
			b = d + 2;
	}
	// Rack's index after the name: "... 3".
	auto dropIndex = [&]() {
		size_t k = n;
		while (k && std::isdigit(static_cast<unsigned char>(s[k - 1])))
			k--;
		if (k < n && k > 0 && s[k - 1] == ' ' && s + k - 1 > b) {
			n = k - 1;
			s[n] = 0;
			trim();
		}
	};
	dropIndex();
	// "MIDIIN2 (inner)" / "MIDIOUT3 (inner)": the interface of Windows.
	char inner[96];
	const char* body = b;
	for (const char* pre : {"midiin", "midiout"}) {
		const size_t l = std::strlen(pre);
		if (std::strncmp(b, pre, l) == 0 && std::isdigit(static_cast<unsigned char>(b[l]))) {
			const int k = b[l] - '0';
			const char* open = std::strchr(b + l, '(');
			const char* close = std::strrchr(b, ')');
			if (open && close && close > open) {
				const size_t m = static_cast<size_t>(close - open - 1);
				std::memcpy(inner, open + 1, m < sizeof(inner) - 1 ? m : sizeof(inner) - 1);
				inner[m < sizeof(inner) - 1 ? m : sizeof(inner) - 1] = 0;
				body = inner;
				p.iface = k == 2 ? I_DAW : (k >= 3 ? I_DIN : I_MAIN);
			}
			break;
		}
	}
#ifdef __linux__
	if (alsa)
		p.iface = alsa == 2 ? I_DAW : (alsa >= 3 ? I_DIN : I_MAIN);
#endif
	if (hasWord(body, "daw"))
		p.iface = I_DAW;
	if (hasWord(body, "din"))
		p.iface = I_DIN;
	// The key: the words left once the direction and the interface are gone.
	char key[96];
	std::snprintf(key, sizeof(key), "%s", body);
	size_t kn = std::strlen(key);
	for (bool cut = true; cut;) {
		cut = false;
		while (kn && key[kn - 1] == ' ')
			key[--kn] = 0;
		for (const char* w : {"in", "out", "input", "output", "midi", "daw", "port", "din", "to"}) {
			const size_t l = std::strlen(w);
			if (kn > l && key[kn - l - 1] == ' ' && std::strcmp(key + kn - l, w) == 0) {
				kn -= l + 1;
				key[kn] = 0;
				cut = true;
				break;
			}
		}
	}
	std::snprintf(p.key, sizeof(p.key), "%s", key);
	p.xl = std::strstr(p.key, "launch control xl") || std::strstr(p.key, "lcxl");
	if (p.xl && (std::strstr(p.key, "lcxl3") || std::strstr(p.key, "xl3") || (p.iface == I_DAW && hasWord(body, "daw"))))
		p.hint = M_XL3;
	return p;
}

// --- the identity --------------------------------------------------------------------
constexpr uint8_t kIdentityRequest[6] = {0xF0, 0x7E, 0x7F, 0x06, 0x01, 0xF7};
constexpr int kMk2Family = 0x61;  // supposed: the mk2's USB product id

struct Ident {
	int family = -1, member = -1;
	uint8_t model = M_UNKNOWN;
};
/// F0 7E <id> 06 02 00 20 29 <family lo hi> <member lo hi> <version 4> F7:
/// true when it is one, from Novation (`id.model` its model, see above).
inline bool parseIdentity(const uint8_t* b, int size, Ident& id) {
	if (!b || size < 13 || b[0] != 0xF0 || b[1] != 0x7E || b[3] != 0x06 || b[4] != 0x02)
		return false;
	if (b[5] != 0x00 || b[6] != 0x20 || b[7] != 0x29)
		return false;  // not Novation: not an XL
	id.family = b[8] | (b[9] << 7);
	id.member = b[10] | (b[11] << 7);
	id.model = id.family == kMk2Family ? M_MK2 : M_XL3;
	return true;
}

/// The model the XL's own sysex shows (M_UNKNOWN: none): 02 11 = mk2, 02 15 = XL 3.
inline uint8_t sniff(const uint8_t* b, int size) {
	if (!b || size < 7 || b[0] != 0xF0 || b[1] != 0x00 || b[2] != 0x20 || b[3] != 0x29 || b[4] != 0x02)
		return M_UNKNOWN;
	return b[5] == 0x11 ? M_MK2 : (b[5] == 0x15 ? M_XL3 : M_UNKNOWN);
}

// --- the ports of the units -----------------------------------------------------------
struct Port {
	int driver = -1, id = -1;
	std::string name;
};
/// An input and an output of the same interface of the same unit.
struct Pair {
	int driver = -1, in = -1, out = -1;
	std::string inName, outName, key;
	uint8_t iface = I_MAIN, hint = M_UNKNOWN;
	int ordinal = 0;  // the first, second... unit of that key
	bool valid() const { return in >= 0 && out >= 0; }
	bool same(const Pair& o) const { return driver == o.driver && in == o.in && out == o.out && inName == o.inName && outName == o.outName; }
	bool sameUnit(const Pair& o) const { return driver == o.driver && key == o.key && ordinal == o.ordinal; }
	std::string unit() const { return key + "#" + std::to_string(ordinal + 1); }
};

/// The XL's pairs among the ports (never "to DIN"), unit by unit, the main
/// interface first: the k-th input of a key and interface goes with its k-th output.
inline std::vector<Pair> pairs(const std::vector<Port>& ins, const std::vector<Port>& outs) {
	std::vector<Pair> r;
	auto ordinalOf = [](const std::vector<Port>& ports, size_t i, const PortInfo& pi) {
		int k = 0;
		for (size_t j = 0; j < i; j++) {
			PortInfo q = classify(ports[j].name.c_str());
			if (ports[j].driver == ports[i].driver && q.xl && q.iface == pi.iface && !std::strcmp(q.key, pi.key))
				k++;
		}
		return k;
	};
	for (size_t i = 0; i < ins.size(); i++) {
		PortInfo pi = classify(ins[i].name.c_str());
		if (!pi.xl || pi.iface == I_DIN)
			continue;
		const int ord = ordinalOf(ins, i, pi);
		for (size_t j = 0; j < outs.size(); j++) {
			PortInfo po = classify(outs[j].name.c_str());
			if (outs[j].driver != ins[i].driver || !po.xl || po.iface != pi.iface || std::strcmp(po.key, pi.key))
				continue;
			if (ordinalOf(outs, j, po) != ord)
				continue;
			Pair p;
			p.driver = ins[i].driver;
			p.in = ins[i].id;
			p.out = outs[j].id;
			p.inName = ins[i].name;
			p.outName = outs[j].name;
			p.key = pi.key;
			p.iface = pi.iface;
			p.hint = pi.hint != M_UNKNOWN ? pi.hint : po.hint;
			p.ordinal = ord;
			r.push_back(p);
			break;
		}
	}
	// Unit by unit (the order they came in), the main interface first.
	std::vector<Pair> sorted;
	for (size_t i = 0; i < r.size(); i++) {
		bool seen = false;
		for (const Pair& s : sorted)
			seen = seen || s.sameUnit(r[i]);
		if (seen)
			continue;
		for (int f = I_MAIN; f <= I_DAW; f++)
			for (const Pair& q : r)
				if (q.sameUnit(r[i]) && q.iface == f)
					sorted.push_back(q);
	}
	return sorted;
}
/// The pair of interface `iface` of the unit of `p` in `list` (`p` when it has none).
inline Pair twin(const std::vector<Pair>& list, const Pair& p, uint8_t iface) {
	for (const Pair& q : list)
		if (q.sameUnit(p) && q.iface == iface)
			return q;
	return p;
}
/// Model `m` plays on: the XL 3 its DAW interface, the mk2 its main one.
inline uint8_t ifaceOf(uint8_t m) { return m == M_XL3 ? I_DAW : I_MAIN; }

// --- the scan: ask each port, keep the one that answers, watch it ---------------------
/// UI thread only (it allocates). Core calls tick() every frame; `now` is the
/// list of pairs when it looked at the ports (nullptr: not this time).
struct Finder {
	enum State : uint8_t { IDLE, PROBING, OPEN };
	State state = IDLE;
	uint8_t model = M_UNKNOWN, source = S_NONE;
	Pair chosen;
	Pair opened;  // the pair Core has open now (asked, or kept)
	std::vector<Pair> list;
	size_t probe = 0;
	float t = 0.f, beat = 0.f;
	uint32_t seen = 0;
	int missed = 0;
	bool everAnswered = false;
	bool answered = true;  // the last request has its answer
	// The times (seconds).
	float probeWait = 0.8f;  // an answer comes in a few ms; a port that says nothing: the next one
	float beatEvery = 4.f;   // an identity request while open: is it still there (sleep, a cable)
	int lostAfter = 3;       // requests unanswered in a row = gone (it had answered before)

	struct Do {
		bool close = false;     // close both ports (and the XL 3's DAW mode)
		bool open = false;      // open `pair`
		Pair pair;
		bool identity = false;  // send the identity request
		bool init = false;      // set the XL 3 up again (DAW mode, relative rows, screen, every LED)
		int announce = 0;       // 1: "connected", -1: "lost"
	};

	void reset() {
		state = IDLE;
		model = M_UNKNOWN;
		source = S_NONE;
		chosen = Pair();
		opened = Pair();
		list.clear();
		probe = 0;
		missed = 0;
		everAnswered = false;
	}

	/// `reply`: the count of identity answers heard (the audio thread), `replyModel`
	/// the last one's; `sniffed`: the model the XL's sysex showed since the last
	/// tick; `force`: the menu's model (M_UNKNOWN = auto); `unit`: the unit the
	/// menu chose ("" = the first one found).
	Do tick(float dt, const std::vector<Pair>* now, uint32_t reply, uint8_t replyModel, uint8_t sniffed, uint8_t force,
	        const std::string& unit) {
		Do d;
		t += dt;
		beat += dt;
		switch (state) {
			case IDLE: {
				if (!now || now->empty())
					return d;
				list.clear();
				for (const Pair& p : *now)
					if (unit.empty() || p.unit() == unit)
						list.push_back(p);
				if (list.empty())
					list = *now;  // the unit chosen is not there: the first one
				// Only the first unit: a second one is left alone.
				std::vector<Pair> first;
				for (const Pair& p : list)
					if (p.sameUnit(list[0]))
						first.push_back(p);
				list = first;
				seen = reply;
				missed = 0;
				everAnswered = false;
				if (force != M_UNKNOWN)
					return settle(force, S_MENU, list[0]);
				probe = 0;
				t = 0.f;
				state = PROBING;
				d.open = true;
				d.pair = opened = list[0];
				d.identity = true;
				return d;
			}
			case PROBING: {
				if (now && !present(*now, list[probe]))
					return lost(d);
				if (reply != seen) {
					seen = reply;
					everAnswered = true;
					return settle(replyModel, S_IDENTITY, list[probe]);
				}
				if (sniffed != M_UNKNOWN)
					return settle(sniffed, S_SNIFF, list[probe]);
				if (t < probeWait)
					return d;
				t = 0.f;
				if (++probe < list.size()) {
					d.open = true;
					d.pair = opened = list[probe];
					d.identity = true;
					return d;
				}
				// Nobody answered: by its name (an mk2, as before, unless it can only be an XL 3).
				probe = 0;
				return settle(list[0].hint == M_XL3 ? M_XL3 : M_MK2, S_NAME, list[0]);
			}
			case OPEN: {
				if (now && !present(*now, chosen))
					return lost(d);
				if (force != M_UNKNOWN && force != model)
					return settle(force, S_MENU, chosen);
				if (force == M_UNKNOWN && source == S_MENU) {  // back to auto: ask again
					reset();
					d.close = true;
					return d;
				}
				if (force == M_UNKNOWN && sniffed != M_UNKNOWN && sniffed != model)
					return settle(sniffed, S_SNIFF, chosen);
				if (reply != seen) {  // an answer: it is there
					seen = reply;
					everAnswered = true;
					answered = true;
					if (missed > 0)
						d.init = model == M_XL3;  // it was away (asleep, unplugged): set it up again
					missed = 0;
				}
				if (beat >= beatEvery) {
					beat = 0.f;
					if (everAnswered && !answered && ++missed > lostAfter)
						return lost(d);
					answered = false;
					d.identity = true;
				}
				return d;
			}
		}
		return d;
	}

	static bool present(const std::vector<Pair>& now, const Pair& p) {
		for (const Pair& q : now)
			if (q.same(p))
				return true;
		return false;
	}

private:
	Do settle(uint8_t m, uint8_t src, const Pair& from) {
		Do d;
		model = m == M_UNKNOWN ? static_cast<uint8_t>(M_MK2) : m;
		source = src;
		const Pair to = twin(list, from, ifaceOf(model));
		d.open = !to.same(opened);
		d.pair = to;
		chosen = opened = to;
		state = OPEN;
		beat = 0.f;
		missed = 0;
		d.init = model == M_XL3;
		d.announce = 1;
		if (d.open && src == S_IDENTITY)
			d.identity = true;  // the new port answers too (the heartbeat counts from there)
		answered = !d.identity;
		return d;
	}
	Do lost(Do& d) {
		const bool was = state == OPEN;
		reset();
		d.close = true;
		d.announce = was ? -1 : 0;
		return d;
	}
};

}  // namespace xldev

// --- the XL 3's own words (its DAW mode) ------------------------------------------------
namespace xl3 {

constexpr uint8_t kHead[6] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0x15};
constexpr int kFader0 = 5, kEnc0 = 13, kRel0 = 77;  // 8 faders, 3 rows of 8 (absolute / relative)
constexpr int kRow0 = 37, kRow1 = 45;               // the two rows of buttons
constexpr int kSoloArm = 65, kMuteSelect = 66, kPageUp = 106, kPageDown = 107, kTrackLeft = 103, kTrackRight = 102;
constexpr int kRecord = 118, kPlay = 116;
constexpr int kModeCc = 30, kShiftCc = 63;
enum SurfaceMode : uint8_t { DAW_MIXER = 1, DAW_CONTROL = 2 };

/// One MIDI message of the XL 3 in DAW mode into Core's actions, the same as
/// the mk2's at the same place:
///   faders                          Fader
///   encoders, top / middle / bottom SendA / SendB / Pan (the rows of the modes);
///                                   relative: `rel` = the steps (+ clockwise)
///   buttons, top / bottom row       Mute / Solo (the mk2's Track Focus / Control)
///   Mute/Select                     Device (held = plane 2, a tap = latched)
///   Solo/Arm                        Record Arm (held + a button = now)
///   Record                          side Mute (LEARN)
///   Play                            side Solo (held in LEARN = clear)
///   Page up / down                  Up / Down (Send Select)
///   Track < / >                     Left / Right (the banks)
///   mode report (ch 7 CC 30)        Surface, value = its mode
inline lcxl::Action decode(const uint8_t* b, int size) {
	using lcxl::Kind;
	lcxl::Action a;
	if (!b || size < 3 || (b[0] & 0xF0) != 0xB0)
		return a;  // its sysex (an answer of the screen) and anything else: nothing
	const int ch = b[0] & 0x0F, num = b[1] & 0x7F, val = b[2] & 0x7F;
	a.channel = ch;
	a.value = val;
	a.down = val > 0;
	if (ch == 15) {
		auto row = [&](int first, Kind k) {
			if (num >= first && num < first + 8) {
				a.kind = k;
				a.col = num - first;
				return true;
			}
			return false;
		};
		static const Kind kRows[3] = {Kind::SendA, Kind::SendB, Kind::Pan};
		if (row(kFader0, Kind::Fader))
			return a;
		for (int r = 0; r < 3; r++) {
			if (row(kEnc0 + 8 * r, kRows[r]))
				return a;
			if (row(kRel0 + 8 * r, kRows[r])) {
				a.rel = val - 64;
				if (!a.rel)
					a.kind = Kind::None;  // the pivot: no movement
				return a;
			}
		}
		return a;
	}
	if (ch == 6) {
		if (num == kModeCc) {
			a.kind = Kind::Surface;
		}
		return a;  // Shift (CC 63) is the XL's own (preview, menus)
	}
	if (ch != 0)
		return a;
	if (num >= kRow0 && num < kRow0 + 8) {
		a.kind = Kind::Mute;
		a.col = num - kRow0;
	}
	else if (num >= kRow1 && num < kRow1 + 8) {
		a.kind = Kind::Solo;
		a.col = num - kRow1;
	}
	else {
		switch (num) {
			case kMuteSelect: a.kind = Kind::Device; break;
			case kSoloArm: a.kind = Kind::RecArm; break;
			case kRecord: a.kind = Kind::SideMute; break;
			case kPlay: a.kind = Kind::SideSolo; break;
			case kPageUp: a.kind = Kind::Up; break;
			case kPageDown: a.kind = Kind::Down; break;
			case kTrackLeft: a.kind = Kind::Left; break;
			case kTrackRight: a.kind = Kind::Right; break;
			default: break;
		}
	}
	return a;
}

/// The template the modes see for a surface mode: DAW Mixer = factory 1
/// (JEU), DAW Control = factory 2 (MIX); -1 = a Custom Mode (its controls go
/// to the MIDI interface: Core hears nothing of them).
inline int templateOf(int surface) {
	if (surface == DAW_MIXER)
		return 8;
	if (surface == DAW_CONTROL)
		return 9;
	return -1;
}

/// The CC whose LED is index `i` of lcxl::Leds (-1: none on the XL 3).
inline int ledCc(int i) {
	if (i >= lcxl::kLedKnobs && i < lcxl::kLedKnobs + 24)
		return kEnc0 + i;
	if (i >= lcxl::kLedFocus && i < lcxl::kLedFocus + 8)
		return kRow0 + i - lcxl::kLedFocus;
	if (i >= lcxl::kLedControl && i < lcxl::kLedControl + 8)
		return kRow1 + i - lcxl::kLedControl;
	static const int kSide[8] = {kMuteSelect, kRecord, kPlay, kSoloArm, kPageUp, kPageDown, kTrackLeft, kTrackRight};
	if (i >= lcxl::kLedSide && i < lcxl::kLedSide + 8)
		return kSide[i - lcxl::kLedSide];
	return -1;
}

/// The mk2's LED byte (16 x green + red + 12) as a colour of the XL 3's palette:
/// red 5, orange (amber) 9, yellow 13, green 21; dim = the index + 2; off 0.
inline uint8_t colour(uint8_t v) {
	const int r = v & 3, g = (v >> 4) & 3;
	if (!r && !g)
		return 0;
	int hue;
	if (!g)
		hue = 5;
	else if (!r)
		hue = 21;
	else if (r >= g)
		hue = 9;
	else
		hue = 13;
	const bool full = r == 3 || g == 3;
	return static_cast<uint8_t>(full ? hue : hue + 2);
}

// The messages Core sends it (to its DAW interface). Each returns its size.
constexpr int kTextMax = 16;  // supposed: what a line of the screen shows
constexpr int kMsgMax = 6 + 3 + kTextMax + 1;
/// DAW mode on / off: F0 00 20 29 02 15 02 7F|00 F7.
inline int dawMode(bool on, uint8_t* out) {
	int n = 0;
	for (uint8_t h : kHead)
		out[n++] = h;
	out[n++] = 0x02;
	out[n++] = on ? 0x7F : 0x00;
	out[n++] = 0xF7;
	return n;
}
/// A feature control: B6 <cc> <value> (relative rows 45h / 48h / 49h, fader pickup 46h).
inline int feature(uint8_t cc, uint8_t value, uint8_t* out) {
	out[0] = 0xB6;
	out[1] = cc & 0x7F;
	out[2] = value & 0x7F;
	return 3;
}
constexpr uint8_t kRelRows[3] = {0x45, 0x48, 0x49};
constexpr uint8_t kFaderPickup = 0x46;
/// The LED of control `cc`: B0 <cc> <palette index>.
inline int led(int cc, uint8_t colour, uint8_t* out) {
	out[0] = 0xB0;
	out[1] = static_cast<uint8_t>(cc & 0x7F);
	out[2] = colour & 0x7F;
	return 3;
}
// The screen.
constexpr uint8_t kStationary = 0x35, kTemporary = 0x36;
constexpr uint8_t kThreeLines = 2;   // arrangement: title, name, value
constexpr uint8_t kTrigger = 0x7F;
/// Configure display `target`: F0 ... 04 <target> <config> F7. For a control's
/// own display (5-36) config 1 = 2 lines, bits 5 and 6 clear: no display of
/// its own when it moves (Core says it on the temporary display).
inline int configure(uint8_t target, uint8_t config, uint8_t* out) {
	int n = 0;
	for (uint8_t h : kHead)
		out[n++] = h;
	out[n++] = 0x04;
	out[n++] = target & 0x7F;
	out[n++] = config & 0x7F;
	out[n++] = 0xF7;
	return n;
}
/// Text of field `field` of display `target`: F0 ... 06 <target> <field> <text> F7;
/// printable ASCII only (anything else: a space), kTextMax characters at most.
inline int text(uint8_t target, uint8_t field, const char* s, uint8_t* out) {
	int n = 0;
	for (uint8_t h : kHead)
		out[n++] = h;
	out[n++] = 0x06;
	out[n++] = target & 0x7F;
	out[n++] = field & 0x7F;
	for (int i = 0; s && s[i] && i < kTextMax; i++) {
		const unsigned char c = static_cast<unsigned char>(s[i]);
		out[n++] = c >= 0x20 && c <= 0x7E ? c : ' ';
	}
	out[n++] = 0xF7;
	return n;
}

/// What Core said ("XL: RACINE Cutoff", "XL Top3 > RACINE CUTOFF") on two lines
/// of the screen: the "XL" in front goes, a ": " or " > " cuts it, else the
/// last space that leaves kTextMax characters on the first line.
inline void screenLines(const char* said, char* name, char* value, size_t size) {
	name[0] = value[0] = 0;
	if (!said || !size)
		return;
	const char* s = said;
	if (!std::strncmp(s, "XL: ", 4))
		s += 4;
	else if (!std::strncmp(s, "XL ", 3))
		s += 3;
	const char* cut = std::strstr(s, ": ");
	size_t skip = 2;
	if (const char* g = std::strstr(s, " > "); g && (!cut || g < cut)) {
		cut = g;
		skip = 3;
	}
	if (!cut && std::strlen(s) > static_cast<size_t>(kTextMax)) {
		for (const char* p = s + kTextMax; p > s; p--)
			if (*p == ' ') {
				cut = p;
				skip = 1;
				break;
			}
	}
	if (!cut) {
		std::snprintf(name, size, "%s", s);
		return;
	}
	const size_t l = static_cast<size_t>(cut - s);
	std::snprintf(name, size, "%.*s", static_cast<int>(l < size - 1 ? l : size - 1), s);
	std::snprintf(value, size, "%s", cut + skip);
}

// (lot 1612, xlecran) The value of the control turned, at each step, on the
// third line: a head ("72%", "+24", "L24", or the machine's own "1.2 kHz")
// then a bar to the end of the line ("72% [=======   ]").
enum Shape : uint8_t { V_UNI, V_BI, V_PAN };
/// "72%" (0..1), "+24" / "0" / "-50" (the middle = 0), "L24" / "C" / "R24" (pan).
inline void valueHead(float v, uint8_t shape, char* out, size_t size) {
	if (!out || !size)
		return;
	v = v < 0.f ? 0.f : v > 1.f ? 1.f : v;
	if (shape == V_UNI) {
		std::snprintf(out, size, "%d%%", static_cast<int>(v * 100.f + 0.5f));
		return;
	}
	const float c = (v - 0.5f) * 100.f;
	const int d = static_cast<int>(c < 0.f ? c - 0.5f : c + 0.5f);
	if (shape == V_PAN)
		std::snprintf(out, size, d == 0 ? "C" : d < 0 ? "L%d" : "R%d", d < 0 ? -d : d);
	else
		std::snprintf(out, size, d == 0 ? "0" : "%+d", d);
}
/// `head` then, if 5 characters at least are left on the line, a bar of `v`
/// (0..1) to kTextMax: filled from the left, or from the middle ("|") for a
/// bipolar control. Printable ASCII only (the screen shows nothing else).
inline void valueLine(const char* head, float v, uint8_t shape, char* out, size_t size) {
	if (!out || !size)
		return;
	std::snprintf(out, size, "%.*s", kTextMax, head ? head : "");
	const int len = static_cast<int>(std::strlen(out));
	int w = kTextMax - len - 3;  // a space, "[", "]"
	if (w < 3 || static_cast<size_t>(kTextMax) + 1 > size)
		return;
	v = v < 0.f ? 0.f : v > 1.f ? 1.f : v;
	char* p = out + len;
	*p++ = ' ';
	if (shape != V_UNI && !(w & 1)) {  // a bipolar bar has a middle: odd, one more space
		*p++ = ' ';
		w--;
	}
	*p++ = '[';
	if (shape == V_UNI) {
		const int n = static_cast<int>(v * w + 0.5f);
		for (int i = 0; i < w; i++)
			*p++ = i < n ? '=' : ' ';
	}
	else {
		const int mid = (w - 1) / 2, pos = static_cast<int>(v * (w - 1) + 0.5f);
		const int lo = pos < mid ? pos : mid, hi = pos < mid ? mid : pos;
		for (int i = 0; i < w; i++)
			*p++ = i == mid ? '|' : i >= lo && i <= hi ? '=' : ' ';
	}
	*p++ = ']';
	*p = 0;
}

}  // namespace xl3
