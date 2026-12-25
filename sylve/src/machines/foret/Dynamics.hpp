#pragma once
// FORÊT — the sends to Core's shared effects and the detail of the dynamics
// (2026-11-05, sound batch). Pure C++17, no Rack (tests/test_son_foret.cpp).
//
// Each track has, on Device > FX 4/4 DYN (the FX tab's last sub-page):
//   SEND A  to Core's shared reverb (core/SharedFx.hpp), after LEVEL and PAN
//   SEND B  to Core's shared echo
// and its dynamics, the same pieces as the rest of PushRack (core/Dyn.hpp):
//   DUCK    under the side chain (SC Trk, MACHINE 1/5): DEPTH is the track's
//           old Duck knob (FX 1/3, the macro), then ATTACK, HOLD, RELEASE,
//           CURVE. Until one of these four is turned, the track ducks exactly
//           as before (the machine's envelope, SC Rel); the first turn takes
//           the old values over (attack 0.5 ms, no hold, SC Rel, linear) and
//           from then on the track has its own envelope.
//   GATE    THRESH (its bottom = OFF, the default), ATTACK, HOLD, RELEASE,
//           RANGE (the bottom = shut), keyed by the track's own sound.
// The glue of the master bus (MACHINE 1/5 Glue, the macro): THRESH, RATIO,
// ATTACK, RELEASE, KNEE, then SC HP, MAKEUP, MIX, AUTO. Until one of them is
// turned the bus glues exactly as before (the one-knob compressor); the first
// turn takes the knob's law over (threshold -20 dB x Glue, ratio
// 1 / (1 - 0.75 Glue), make-up +5.4 dB x Glue, 5 / 150 ms, hard knee), and a
// turn of the Glue knob on the Push gives the knob its law back.
//
// The values are kept as 0..1 (the encoders' travel) and read through the
// laws below. Saved with the patch and the Undo; not in the scenes nor the
// kits (decided 2026-11-05: the hand's, as MASTER).
#include "../../core/Dyn.hpp"
#include "Params.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace foret {

enum DynSlot {
	DS_SENDA, DS_SENDB,
	DS_DATK, DS_DHOLD, DS_DREL, DS_DCURVE,
	DS_GTHR, DS_GATK, DS_GHOLD, DS_GREL, DS_GRANGE,
	DS_SENDC, DS_SENDD,  // (2026-11-20, volume2) to Core's buses C and D (FX 4/4 DYN, section SENDS)
	DS_COUNT
};
enum GlueSlot { GS_THR, GS_RATIO, GS_ATK, GS_REL, GS_KNEE, GS_SCHP, GS_MAKEUP, GS_MIX, GS_AUTO, GS_COUNT };
constexpr const char* kDynKeys[DS_COUNT] = {"senda", "sendb", "datk", "dhold", "drel", "dcurve", "gthr", "gatk", "ghold", "grel", "grange", "sendc", "sendd"};
// (dekel vue) SEND A / SEND B are named after where they go: Core's REVERB and ECHO.
constexpr const char* kDynNames[DS_COUNT] = {"REVERB", "ECHO", "ATTACK", "HOLD", "RELEASE", "CURVE", "THRESH", "ATTACK", "HOLD", "RELEASE", "RANGE", "GRAINS", "SHIMMER"};
constexpr const char* kGlueKeys[GS_COUNT] = {"thr", "ratio", "atk", "rel", "knee", "schp", "makeup", "mix", "auto"};
constexpr const char* kGlueNames[GS_COUNT] = {"THRESH", "RATIO", "ATTACK", "RELEASE", "KNEE", "SC HP", "MAKEUP", "MIX", "AUTO"};

/// The sections of FX 4/4 DYN (encoder 3), encoders 4-8 of each.
// (2026-11-20, volume2) SENDS: encoders 4-5 = SEND C, SEND D (Core's buses C and D).
enum DynSection { SEC_DUCK, SEC_GATE, SEC_GLUE, SEC_GLUE2, SEC_SENDS, kDynSections };
constexpr const char* kDynSectionSteps = "DUCK|GATE|GLUE|GLUE+|SENDS";
constexpr const char* kDynSectionShort[kDynSections] = {"DUCK", "GATE", "GLUE", "GLUE+", "SENDS"};
/// Encoders 4-8 (slot 0-4) of section `sec`: a track's DynSlot (>= 0), a
/// GlueSlot + kGlueCode, kDynDepth (the track's Duck param), kDynGlueKnob
/// (the Glue param), -1 = nothing.
constexpr int kGlueCode = 100, kDynDepth = -2, kDynGlueKnob = -3;
constexpr int dynSlotOf(int sec, int slot) {
	return slot < 0 || slot > 4 ? -1
	     : sec == SEC_DUCK ? (slot == 0 ? kDynDepth : DS_DATK + slot - 1)
	     : sec == SEC_GATE ? DS_GTHR + slot
	     : sec == SEC_GLUE ? kGlueCode + GS_THR + slot
	     : sec == SEC_GLUE2 ? (slot == 4 ? kDynGlueKnob : kGlueCode + GS_SCHP + slot)
	     : sec == SEC_SENDS ? (slot == 0 ? DS_SENDC : slot == 1 ? DS_SENDD : -1)
	     : -1;
}
inline bool isDuckSlot(int code) { return code >= DS_DATK && code <= DS_DCURVE; }

// --- the laws (0..1 -> the unit) ---------------------------------------------------------
inline float dynExp(float n, float lo, float hi) { return lo * std::pow(hi / lo, n < 0.f ? 0.f : (n > 1.f ? 1.f : n)); }
inline float dynLog(float v, float lo, float hi) { return v <= lo ? 0.f : (v >= hi ? 1.f : std::log(v / lo) / std::log(hi / lo)); }
// DUCK
inline float duckAttackMs(float n) { return dynExp(n, 0.05f, 50.f); }
inline float duckHoldMs(float n) { return 500.f * n; }
inline float duckReleaseMs(float n) { return dynExp(n, 10.f, 2000.f); }
// GATE
inline float gateThresholdDb(float n) { return n <= 0.f ? core::dyn::kGateOffDb : -80.f + 80.f * (n > 1.f ? 1.f : n); }
inline float gateAttackMs(float n) { return dynExp(n, 0.05f, 50.f); }
inline float gateHoldMs(float n) { return 500.f * n; }
inline float gateReleaseMs(float n) { return dynExp(n, 5.f, 2000.f); }
inline float gateRangeDb(float n) { return -80.f + 80.f * n; }
// GLUE
inline float glueThresholdDb(float n) { return -40.f + 40.f * n; }
inline float glueRatio(float n) { return dynExp(n, 1.f, 20.f); }
inline float glueAttackMs(float n) { return dynExp(n, 0.1f, 100.f); }
inline float glueReleaseMs(float n) { return dynExp(n, 20.f, 1500.f); }
inline float glueKneeDb(float n) { return 18.f * n; }
inline float glueScHpHz(float n) { return n <= 0.f ? 0.f : dynExp(n, 20.f, 300.f); }
inline float glueMakeupDb(float n) { return 24.f * n; }

/// The release of the machine's side chain (SC Rel), in ms: 50 ms x 2^(4 SC Rel).
inline float scReleaseMs(float scRel) { return 50.f * std::exp2(4.f * scRel); }

/// The bus glue's knob, as it always sounded, in the detail's words.
inline core::dyn::GlueSet glueKnobLaw(float a) {
	a = a < 0.f ? 0.f : (a > 1.f ? 1.f : a);
	core::dyn::GlueSet s;
	s.thresholdDb = -20.f * a;
	s.ratio = 1.f / (1.f - 0.75f * a);
	s.attackMs = 5.f;
	s.releaseMs = 150.f;
	s.autoRelease = 0.f;
	s.kneeDb = 0.f;
	s.scHpHz = 0.f;
	s.makeupDb = 5.4f * a + (a > 0.3f ? 6.5f * (a - 0.3f) / 0.7f : 0.f);  // (2026-11-17) the knob's makeup at the top, as Fx.hpp
	s.mix = 1.f;
	return s;
}

/// Everything: a plain struct (the Undo copies it whole, two compare byte for byte).
struct DynState {
	float t[kTracks][DS_COUNT];
	float glue[GS_COUNT];
	uint8_t duckOwn[kTracks];  // the track's own envelope (a detail turned)
	uint8_t glueOwn;           // the detail of the glue (a detail turned)
	uint8_t spare[3];

	DynState() { clear(); }
	static float def(int k) {
		switch (k) {
			case DS_DATK: return dynLog(0.5f, 0.05f, 50.f);
			case DS_DREL: return dynLog(scReleaseMs(0.4f), 10.f, 2000.f);
			case DS_GATK: return dynLog(0.5f, 0.05f, 50.f);
			case DS_GHOLD: return 30.f / 500.f;
			case DS_GREL: return dynLog(120.f, 5.f, 2000.f);
			default: return 0.f;
		}
	}
	static float glueDef(int k, float knob = 0.5f) {
		core::dyn::GlueSet s = glueKnobLaw(knob);
		switch (k) {
			case GS_THR: return (s.thresholdDb + 40.f) / 40.f;
			case GS_RATIO: return dynLog(s.ratio, 1.f, 20.f);
			case GS_ATK: return dynLog(s.attackMs, 0.1f, 100.f);
			case GS_REL: return dynLog(s.releaseMs, 20.f, 1500.f);
			case GS_KNEE: return 0.f;
			case GS_SCHP: return 0.f;
			case GS_MAKEUP: return s.makeupDb / 24.f;
			case GS_MIX: return 1.f;
			default: return 0.f;
		}
	}
	void clear() {
		std::memset(this, 0, sizeof(DynState));
		for (int tr = 0; tr < kTracks; tr++)
			for (int k = 0; k < DS_COUNT; k++)
				t[tr][k] = def(k);
		for (int k = 0; k < GS_COUNT; k++)
			glue[k] = glueDef(k);
	}
	bool operator==(const DynState& o) const { return std::memcmp(this, &o, sizeof(DynState)) == 0; }
	bool operator!=(const DynState& o) const { return !(*this == o); }

	/// A switch (AUTO) or a 0..1 value.
	static bool glueStepped(int k) { return k == GS_AUTO; }

	/// The first turn of a duck detail: the old envelope, then the track's own.
	void ownDuck(int tr, float scRel) {
		if (tr < 0 || tr >= kTracks || duckOwn[tr])
			return;
		duckOwn[tr] = 1;
		t[tr][DS_DATK] = def(DS_DATK);
		t[tr][DS_DHOLD] = 0.f;
		t[tr][DS_DREL] = dynLog(scReleaseMs(scRel), 10.f, 2000.f);
		t[tr][DS_DCURVE] = 0.f;
	}
	/// The first turn of a glue detail: the knob's law, then the detail.
	void ownGlue(float knob) {
		if (glueOwn)
			return;
		glueOwn = 1;
		for (int k = 0; k < GS_COUNT; k++)
			glue[k] = glueDef(k, knob);
	}

	core::dyn::DuckSet duckSet(int tr, float depth) const {
		core::dyn::DuckSet s;
		s.depth = depth;
		s.attackMs = duckAttackMs(t[tr][DS_DATK]);
		s.holdMs = duckHoldMs(t[tr][DS_DHOLD]);
		s.releaseMs = duckReleaseMs(t[tr][DS_DREL]);
		s.curve = t[tr][DS_DCURVE];
		return s;
	}
	core::dyn::GateSet gateSet(int tr) const {
		core::dyn::GateSet s;
		s.thresholdDb = gateThresholdDb(t[tr][DS_GTHR]);
		s.attackMs = gateAttackMs(t[tr][DS_GATK]);
		s.holdMs = gateHoldMs(t[tr][DS_GHOLD]);
		s.releaseMs = gateReleaseMs(t[tr][DS_GREL]);
		s.rangeDb = gateRangeDb(t[tr][DS_GRANGE]);
		return s;
	}
	bool gateOn(int tr) const { return t[tr][DS_GTHR] > 0.f; }
	core::dyn::GlueSet glueSet() const {
		core::dyn::GlueSet s;
		s.thresholdDb = glueThresholdDb(glue[GS_THR]);
		s.ratio = glueRatio(glue[GS_RATIO]);
		s.attackMs = glueAttackMs(glue[GS_ATK]);
		s.releaseMs = glueReleaseMs(glue[GS_REL]);
		s.kneeDb = glueKneeDb(glue[GS_KNEE]);
		s.scHpHz = glueScHpHz(glue[GS_SCHP]);
		s.makeupDb = glueMakeupDb(glue[GS_MAKEUP]);
		s.mix = glue[GS_MIX];
		s.autoRelease = glue[GS_AUTO] >= 0.5f ? 1.f : 0.f;
		return s;
	}

	/// The patch: "1.senda=0.30000 ... glue.thr=... duckown=5 glueown=1": only
	/// what differs from the defaults ("" = all of them).
	void write(char* out, size_t size) const {
		if (!size)
			return;
		out[0] = 0;
		size_t n = 0;
		auto put = [&](const char* fmt, auto... args) {
			if (n + 1 >= size)
				return;
			int w = std::snprintf(out + n, size - n, fmt, args...);
			if (w > 0)
				n += static_cast<size_t>(w);
			if (n >= size)
				n = size - 1;
		};
		for (int tr = 0; tr < kTracks; tr++)
			for (int k = 0; k < DS_COUNT; k++)
				if (std::fabs(t[tr][k] - def(k)) > 1e-6f)
					put("%s%d.%s=%.5f", n ? " " : "", tr + 1, kDynKeys[k], static_cast<double>(t[tr][k]));
		if (glueOwn)
			for (int k = 0; k < GS_COUNT; k++)
				put("%sglue.%s=%.5f", n ? " " : "", kGlueKeys[k], static_cast<double>(glue[k]));
		unsigned mask = 0;
		for (int tr = 0; tr < kTracks; tr++)
			mask |= duckOwn[tr] ? 1u << tr : 0u;
		if (mask)
			put("%sduckown=%u", n ? " " : "", mask);
		if (glueOwn)
			put("%sglueown=1", n ? " " : "");
	}
	/// Back from write()'s text (null or "" = the defaults; unknown words left out).
	void read(const char* text) {
		clear();
		if (!text)
			return;
		const char* c = text;
		while (*c) {
			while (*c == ' ')
				c++;
			const char* start = c;
			while (*c && *c != ' ')
				c++;
			size_t len = static_cast<size_t>(c - start);
			char tok[48];
			if (!len || len >= sizeof(tok))
				continue;
			std::memcpy(tok, start, len);
			tok[len] = 0;
			char* eq = std::strchr(tok, '=');
			if (!eq)
				continue;
			*eq = 0;
			float v = static_cast<float>(std::atof(eq + 1));
			if (!std::isfinite(v))
				continue;
			float c01 = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			if (!std::strcmp(tok, "duckown")) {
				unsigned m = static_cast<unsigned>(std::strtoul(eq + 1, nullptr, 10));
				for (int tr = 0; tr < kTracks; tr++)
					duckOwn[tr] = (m >> tr) & 1u;
				continue;
			}
			if (!std::strcmp(tok, "glueown")) {
				glueOwn = v >= 0.5f ? 1 : 0;
				continue;
			}
			char* dot = std::strchr(tok, '.');
			if (!dot)
				continue;
			*dot = 0;
			const char* key = dot + 1;
			if (!std::strcmp(tok, "glue")) {
				for (int k = 0; k < GS_COUNT; k++)
					if (!std::strcmp(kGlueKeys[k], key))
						glue[k] = glueStepped(k) ? (v >= 0.5f ? 1.f : 0.f) : c01;
				continue;
			}
			int tr = std::atoi(tok) - 1;
			if (tr < 0 || tr >= kTracks)
				continue;
			for (int k = 0; k < DS_COUNT; k++)
				if (!std::strcmp(kDynKeys[k], key))
					t[tr][k] = c01;
		}
	}
};

/// A value as the Push writes it, 8 characters at most.
inline void dynText(int k, float n, char* out, size_t size) {
	switch (k) {
		case DS_SENDA: case DS_SENDB: case DS_DCURVE: case DS_SENDC: case DS_SENDD:
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(n * 100.f)));
			return;
		case DS_DATK: case DS_GATK: {
			float ms = k == DS_DATK ? duckAttackMs(n) : gateAttackMs(n);
			std::snprintf(out, size, ms < 10.f ? "%.1fms" : "%.0fms", static_cast<double>(ms));
			return;
		}
		case DS_DHOLD: case DS_GHOLD:
			std::snprintf(out, size, "%.0fms", static_cast<double>(500.f * n));
			return;
		case DS_DREL: case DS_GREL: {
			float ms = k == DS_DREL ? duckReleaseMs(n) : gateReleaseMs(n);
			if (ms >= 1000.f)
				std::snprintf(out, size, "%.2fs", static_cast<double>(ms / 1000.f));
			else
				std::snprintf(out, size, "%.0fms", static_cast<double>(ms));
			return;
		}
		case DS_GTHR:
			if (n <= 0.f)
				std::snprintf(out, size, "OFF");
			else
				std::snprintf(out, size, "%.0fdB", static_cast<double>(gateThresholdDb(n)));
			return;
		case DS_GRANGE:
			if (n <= 0.f)
				std::snprintf(out, size, "shut");
			else
				std::snprintf(out, size, "%.0fdB", static_cast<double>(gateRangeDb(n)));
			return;
		default: std::snprintf(out, size, "%s", ""); return;
	}
}
inline void glueText(int k, float n, char* out, size_t size) {
	switch (k) {
		case GS_THR: std::snprintf(out, size, "%.1fdB", static_cast<double>(glueThresholdDb(n))); return;
		case GS_RATIO: std::snprintf(out, size, "%.1f:1", static_cast<double>(glueRatio(n))); return;
		case GS_ATK: {
			float ms = glueAttackMs(n);
			std::snprintf(out, size, ms < 10.f ? "%.1fms" : "%.0fms", static_cast<double>(ms));
			return;
		}
		case GS_REL: {
			float ms = glueReleaseMs(n);
			if (ms >= 1000.f)
				std::snprintf(out, size, "%.2fs", static_cast<double>(ms / 1000.f));
			else
				std::snprintf(out, size, "%.0fms", static_cast<double>(ms));
			return;
		}
		case GS_KNEE: std::snprintf(out, size, "%.0fdB", static_cast<double>(glueKneeDb(n))); return;
		case GS_SCHP:
			if (n <= 0.f)
				std::snprintf(out, size, "OFF");
			else
				std::snprintf(out, size, "%.0fHz", static_cast<double>(glueScHpHz(n)));
			return;
		case GS_MAKEUP: std::snprintf(out, size, "+%.1fdB", static_cast<double>(glueMakeupDb(n))); return;
		case GS_MIX: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(n * 100.f))); return;
		case GS_AUTO: std::snprintf(out, size, "%s", n >= 0.5f ? "AUTO" : "off"); return;
		default: std::snprintf(out, size, "%s", ""); return;
	}
}

}  // namespace foret
