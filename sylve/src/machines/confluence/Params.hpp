#pragma once
// CONFLUENCE's settings: one table for the module, the Push, the panel, the controllers, the lanes.
// The numbers are Rack's param ids, kept in the sessions: a new setting goes after kParams, never between two.
#include "Track.hpp"
#include <cstdio>

namespace confluence {

enum DeckParam {
	D_TEMPO, D_RANGE, D_KEYLOCK, D_KEY, D_SYNC, D_QUANT, D_SLIP,
	D_TRIM, D_LOW, D_MID, D_HIGH, D_KLOW, D_KMID, D_KHIGH, D_FILTER, D_RESO,
	D_FADER, D_SIDE, D_CUE, D_LOOP, D_JUMP, D_START, D_BRAKE,
	D_COUNT
};
constexpr int kDeckParams = D_COUNT;
enum SessionParam { S_TRIM, S_LOW, S_MID, S_HIGH, S_FILTER, S_FADER, S_SIDE, S_CUE, S_COUNT };
enum GlobalParam { G_XFADE, G_CURVE, G_MASTER, G_AUTOGAIN, G_CUEMIX, G_CUELEVEL, G_LEAD, G_PLAYAT, G_SPLIT, G_COUNT };
/// The parts of the piece (Stems.hpp): the level of each, then each cut out.
enum StemParam { T_VOICE, T_DRUMS, T_BASS, T_REST, T_XVOICE, T_XDRUMS, T_XBASS, T_XREST, T_COUNT };
constexpr int kStemParts = 4;
constexpr int kFirstSession = kDecks * kDeckParams, kFirstGlobal = kFirstSession + S_COUNT, kFirstStem = kFirstGlobal + G_COUNT, kParams = kFirstStem + kDecks * T_COUNT;
constexpr int deckParam(int deck, int p) { return deck * kDeckParams + p; }
constexpr int sessionParam(int p) { return kFirstSession + p; }
constexpr int globalParam(int p) { return kFirstGlobal + p; }
constexpr int stemParam(int deck, int p) { return kFirstStem + deck * T_COUNT + p; }

constexpr const char* kRangeSteps = "4%|8%|16%|50%";
constexpr double kRanges[4] = {0.04, 0.08, 0.16, 0.5};
constexpr const char* kSizeSteps = "1/32|1/16|1/8|1/4|1/2|1|2|4|8|16|32|64";
constexpr double kSizes[12] = {0.03125, 0.0625, 0.125, 0.25, 0.5, 1, 2, 4, 8, 16, 32, 64};
constexpr int kSizeCount = 12;

enum Unit : uint8_t { U_NONE, U_SWITCH, U_PCT, U_BIP, U_DB, U_SEMI, U_BAND, U_FADER, U_TEMPO, U_SECONDS };
struct ParamDef {
	const char* key = nullptr;   // kept in the sessions; null: a place kept empty
	const char* name = "";
	const char* shortName = "";  // seven letters
	float min = 0.f, max = 1.f, def = 0.f;
	Unit unit = U_NONE;
	const char* steps = nullptr;
};
inline const ParamDef& deckDef(int p) {
	static const ParamDef none, t[D_COUNT] = {
		{"TEMPO", "Tempo", "Tempo", -1.f, 1.f, 0.f, U_TEMPO, nullptr},
		{"RANGE", "Tempo range", "Range", 0.f, 3.f, 1.f, U_SWITCH, kRangeSteps},
		{"KEYLOCK", "Key lock: the tempo leaves the pitch alone", "KeyLock", 0.f, 1.f, 1.f, U_SWITCH, "OFF|ON"},
		{"KEY", "Key", "Key", -12.f, 12.f, 0.f, U_SEMI, nullptr},
		{"SYNC", "Sync: held to the clock", "Sync", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON"},
		{"QUANT", "Quantize: cues, loops and jumps on the grid", "Quant", 0.f, 1.f, 1.f, U_SWITCH, "OFF|ON"},
		{"SLIP", "Slip: the piece goes on under loops and scratches", "Slip", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON"},
		{"TRIM", "Gain", "Gain", -12.f, 12.f, 0.f, U_DB, nullptr},
		{"LOW", "Low", "Low", 0.f, 1.f, 0.5f, U_BAND, nullptr},
		{"MID", "Mid", "Mid", 0.f, 1.f, 0.5f, U_BAND, nullptr},
		{"HIGH", "High", "High", 0.f, 1.f, 0.5f, U_BAND, nullptr},
		{"KLOW", "Low cut out", "LowKill", 0.f, 1.f, 0.f, U_SWITCH, "OFF|KILL"},
		{"KMID", "Mid cut out", "MidKill", 0.f, 1.f, 0.f, U_SWITCH, "OFF|KILL"},
		{"KHIGH", "High cut out", "HiKill", 0.f, 1.f, 0.f, U_SWITCH, "OFF|KILL"},
		{"FILTER", "Filter: low pass to the left, high pass to the right", "Filter", -1.f, 1.f, 0.f, U_BIP, nullptr},
		{"RESO", "Resonance of the filter", "Reso", 0.f, 1.f, 0.3f, U_PCT, nullptr},
		{"FADER", "Volume", "Volume", 0.f, 1.f, 1.f, U_FADER, nullptr},
		{"SIDE", "Side of the crossfader", "Side", 0.f, 2.f, 1.f, U_SWITCH, "A|THRU|B"},
		{"CUE", "In the headphones", "Phones", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON"},
		{"LOOP", "Length of the loop, beats", "Loop", 0.f, 11.f, 7.f, U_SWITCH, kSizeSteps},
		{"JUMP", "Length of the jump, beats", "Jump", 0.f, 11.f, 7.f, U_SWITCH, kSizeSteps},
		{"START", "Time the motor takes to start", "Start", 0.f, 1.f, 0.f, U_SECONDS, nullptr},
		{"BRAKE", "Time it takes to stop", "Brake", 0.f, 1.f, 0.f, U_SECONDS, nullptr},
	};
	return p >= 0 && p < D_COUNT ? t[p] : none;
}
inline const ParamDef& sessionDef(int p) {
	static const ParamDef none, t[S_COUNT] = {
		{"S_TRIM", "Session: gain", "Gain", -12.f, 12.f, 0.f, U_DB, nullptr},
		{"S_LOW", "Session: low", "Low", 0.f, 1.f, 0.5f, U_BAND, nullptr},
		{"S_MID", "Session: mid", "Mid", 0.f, 1.f, 0.5f, U_BAND, nullptr},
		{"S_HIGH", "Session: high", "High", 0.f, 1.f, 0.5f, U_BAND, nullptr},
		{"S_FILTER", "Session: filter", "Filter", -1.f, 1.f, 0.f, U_BIP, nullptr},
		{"S_FADER", "Session: volume", "Volume", 0.f, 1.f, 1.f, U_FADER, nullptr},
		{"S_SIDE", "Session: side of the crossfader", "Side", 0.f, 2.f, 1.f, U_SWITCH, "A|THRU|B"},
		{"S_CUE", "Session: in the headphones", "Phones", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON"},
	};
	return p >= 0 && p < S_COUNT ? t[p] : none;
}
inline const ParamDef& globalDef(int p) {
	static const ParamDef none, t[G_COUNT] = {
		{"XFADE", "Crossfader", "X-Fade", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"CURVE", "Crossfader: from a long blend to a cut", "Curve", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"MASTER", "Level of the table", "Master", -24.f, 6.f, 0.f, U_DB, nullptr},
		{"AUTOGAIN", "Every piece at the same loudness", "AutoGn", 0.f, 1.f, 1.f, U_SWITCH, "OFF|ON"},
		{"CUEMIX", "Headphones: the cue, to the whole mix", "PhMix", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"CUELEVEL", "Headphones: level", "PhLevel", 0.f, 1.f, 0.7f, U_FADER, nullptr},
		{"LEAD", "Who gives the tempo: the session, or the deck that leads", "Lead", 0.f, 1.f, 0.f, U_SWITCH, "SESSION|DECK"},
		{"PLAYAT", "A deck starts: at once, on the beat, on the bar", "PlayAt", 0.f, 2.f, 0.f, U_SWITCH, "NOW|BEAT|BAR"},
		{"SPLIT", "Headphones: the cue on the left, the mix on the right", "Split", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON"},
	};
	return p >= 0 && p < G_COUNT ? t[p] : none;
}
inline const ParamDef& stemDef(int p) {
	static const ParamDef none, t[T_COUNT] = {
		{"VOICE", "Stems: level of the voice", "Voice", 0.f, 1.f, 1.f, U_FADER, nullptr},
		{"DRUMS", "Stems: level of the drums", "Drums", 0.f, 1.f, 1.f, U_FADER, nullptr},
		{"BASS", "Stems: level of the bass", "Bass", 0.f, 1.f, 1.f, U_FADER, nullptr},
		{"REST", "Stems: level of the rest", "Rest", 0.f, 1.f, 1.f, U_FADER, nullptr},
		{"XVOICE", "Stems: voice cut out", "VoiceX", 0.f, 1.f, 0.f, U_SWITCH, "OFF|CUT"},
		{"XDRUMS", "Stems: drums cut out", "DrumsX", 0.f, 1.f, 0.f, U_SWITCH, "OFF|CUT"},
		{"XBASS", "Stems: bass cut out", "BassX", 0.f, 1.f, 0.f, U_SWITCH, "OFF|CUT"},
		{"XREST", "Stems: rest cut out", "RestX", 0.f, 1.f, 0.f, U_SWITCH, "OFF|CUT"},
	};
	return p >= 0 && p < T_COUNT ? t[p] : none;
}
/// Any of them; `key` null: nobody lives there.
inline const ParamDef& def(int id) {
	static const ParamDef none;
	if (id < 0 || id >= kParams) return none;
	return id < kFirstSession ? deckDef(id % kDeckParams) : id < kFirstGlobal ? sessionDef(id - kFirstSession) : id < kFirstStem ? globalDef(id - kFirstGlobal) : stemDef((id - kFirstStem) % T_COUNT);
}
inline int deckOf(int id) { return id >= 0 && id < kFirstSession ? id / kDeckParams : -1; }
/// The deck a setting belongs to, its stems too; -1: the session's, the table's.
inline int ownerOf(int id) { return id >= kFirstStem && id < kParams ? (id - kFirstStem) / T_COUNT : deckOf(id); }
inline float clampParam(int id, float v) {
	const ParamDef& d = def(id);
	if (!(v == v)) v = d.def;
	if (d.unit == U_SWITCH) v = std::round(v);
	return std::max(d.min, std::min(d.max, v));
}
inline void stepText(const char* steps, int n, char* out, size_t size) {
	while (n > 0 && steps && *steps) if (*steps++ == '|') n--;
	size_t k = 0;
	for (; steps && *steps && *steps != '|' && k + 1 < size; steps++) out[k++] = *steps;
	if (size) out[k] = 0;
}
/// `range`: of the deck (D_TEMPO).
inline void valueText(int id, float v, float range, char* out, size_t size) {
	const ParamDef& d = def(id);
	switch (d.unit) {
		case U_SWITCH: stepText(d.steps, int(std::lround(v - d.min)), out, size); break;
		case U_DB: std::snprintf(out, size, "%+.1fdB", double(v)); break;
		case U_SEMI: std::snprintf(out, size, "%+.1f", double(v)); break;
		case U_BIP: std::snprintf(out, size, v < -0.02f ? "LP %d" : v > 0.02f ? "HP %d" : "OFF", int(std::lround(std::fabs(v) * 100.f))); break;
		case U_BAND:
			if (v <= 0.f) std::snprintf(out, size, "OUT");
			else if (std::fabs(v - 0.5f) < 0.004f) std::snprintf(out, size, "0dB");
			else std::snprintf(out, size, "%+d", int(std::lround((v - 0.5f) * 200.f)));
			break;
		case U_TEMPO: std::snprintf(out, size, "%+.2f%%", double(v * range) * 100.0); break;
		case U_SECONDS: std::snprintf(out, size, "%.2fs", double(v * v * 4.f)); break;
		default: std::snprintf(out, size, "%d%%", int(std::lround(v * 100.f))); break;
	}
}

}  // namespace confluence
