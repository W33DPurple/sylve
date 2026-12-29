#pragma once
// ÉPINE (lot 16): the settings of a sound's lines, movers and effect that are not knobs
// (Motion.hpp, PadFx.hpp), one number each: what the pages DRAWN, MOVER and PAD FX of the Push
// turn, what the panel sets, how each reads. Their depths are knobs of the pad (Params.hpp).
#include "Hosts.hpp"

#include <string>

namespace epine {

enum MoveCtl { MC_WAVE, MC_TO, MC_RATE, MC_CLIMB, MC_START, MC_STEP, MC_VALUE, MC_COUNT };
enum LifeCtl { LF_LINE, LF_CYCLE, LF_FORM, LF_POINT, LF_TIME, LF_VALUE, LF_BEND, LF_MOVE, LF_FX = LF_MOVE + kMovers * MC_COUNT, LF_COUNT };

/// Where the hand is: the line and its point, the step of each mover. Not saved.
struct LifeCursor {
	int line = DR_PITCH, pt = 0, step[kMovers] = {};
};

inline const char* lifeName(int c) {
	static const char* const line[LF_MOVE] = {"Line", "Cycle", "Form", "Point", "Time", "Value", "Bend"};
	static const char* const move[MC_COUNT] = {"Wave", "Moves", "Rate", "Climb", "Start", "Step", "Value"};
	return c < 0 || c >= LF_COUNT ? "" : (c == LF_FX ? "Effect" : c >= LF_MOVE ? move[(c - LF_MOVE) % MC_COUNT] : line[c]);
}
inline void lifeKey(int c, char* out, size_t size) {
	static const char* const line[LF_MOVE] = {"DRAW_LINE", "DRAW_CYCLE", "DRAW_FORM", "DRAW_POINT", "DRAW_TIME", "DRAW_VALUE", "DRAW_BEND"};
	static const char* const move[MC_COUNT] = {"WAVE", "TO", "RATE", "CLIMB", "START", "STEP", "VALUE"};
	if (c == LF_FX)
		std::snprintf(out, size, "PADFX");
	else if (c >= LF_MOVE)
		std::snprintf(out, size, "MOVE%d_%s", (c - LF_MOVE) / MC_COUNT + 1, move[(c - LF_MOVE) % MC_COUNT]);
	else
		std::snprintf(out, size, "%s", line[c < 0 ? 0 : c]);
}
inline void lifeRange(int c, float& lo, float& hi) {
	lo = 0.f;
	hi = 100.f;
	switch (c) {
		case LF_LINE: hi = DR_COUNT - 1; return;
		case LF_CYCLE: hi = kDrawCycleN - 1; return;
		case LF_FORM: lo = -1.f; hi = kDrawForms - 1; return;
		case LF_POINT: hi = kDrawPts - 1; return;
		case LF_TIME: hi = 255.f; return;
		case LF_VALUE: case LF_BEND: lo = -100.f; return;
		case LF_FX: hi = PX_COUNT - 1; return;
		default: break;
	}
	switch ((c - LF_MOVE) % MC_COUNT) {
		case MC_WAVE: hi = MW_COUNT - 1; break;
		case MC_TO: hi = MT_COUNT - 1; break;
		case MC_RATE: hi = kMoveRates - 1; break;
		case MC_CLIMB: case MC_VALUE: lo = -100.f; break;
		case MC_STEP: hi = kMoveSteps - 1; break;
		default: break;
	}
}
inline int lifeValue(const Sound& s, const LifeCursor& at, int c) {
	const Drawn& d = s.draw[at.line];
	const int pt = at.pt < d.n ? at.pt : d.n - 1;
	switch (c) {
		case LF_LINE: return at.line;
		case LF_CYCLE: return d.cycle;
		case LF_FORM: return drawFormOf(at.line, d);
		case LF_POINT: return pt;
		case LF_TIME: return d.x[pt];
		case LF_VALUE: return d.y[pt];
		case LF_BEND: return d.bend[pt];
		case LF_FX: return s.fx;
		default: break;
	}
	const int i = (c - LF_MOVE) / MC_COUNT;
	if (i < 0 || i >= kMovers)
		return 0;
	const Mover& m = s.move[i];
	switch ((c - LF_MOVE) % MC_COUNT) {
		case MC_WAVE: return m.wave;
		case MC_TO: return m.to;
		case MC_RATE: return m.rate;
		case MC_CLIMB: return m.climb;
		case MC_START: return m.start;
		case MC_STEP: return at.step[i];
		default: return m.step[at.step[i] & (kMoveSteps - 1)];
	}
}
/// A line or a mover touched while its depth is 0 would say nothing: it takes one that is heard.
inline void lineHeard(Sound& s, int line) {
	static constexpr float kDepth[DR_COUNT] = {24.f, 0.6f, 1.f};
	float& k = s.k[K_DPITCH + line];
	if (k == 0.f)
		k = kDepth[line];
}
/// The effect chosen: its two settings where it speaks at once (they are another effect's), its mix kept.
inline void setPadFx(Sound& s, int kind) {
	static constexpr float kStart[PX_COUNT][3] = {{0.5f, 0.5f, 0.f}, {0.5f, 0.6f, 1.f}, {0.5f, 0.55f, 0.6f}, {0.45f, 0.8f, 0.7f}, {0.45f, 0.6f, 0.8f}, {0.72f, 0.35f, 0.8f},
	                                              {0.5f, 1.f, 0.8f}, {0.5f, 0.2f, 0.8f}, {0.43f, 0.7f, 1.f}, {0.43f, 0.55f, 0.45f}, {0.5f, 0.4f, 0.4f}, {0.f, 0.5f, 0.85f}};
	kind = kind < 0 ? 0 : (kind >= PX_COUNT ? PX_COUNT - 1 : kind);
	if (kind == s.fx)
		return;
	s.fx = static_cast<uint8_t>(kind);
	s.k[K_FXA] = kStart[kind][0];
	s.k[K_FXB] = kStart[kind][1];
	if (kind != PX_OFF && s.k[K_FXMIX] == 0.f)
		s.k[K_FXMIX] = kStart[kind][2];
}
inline void lifeSet(Sound& s, LifeCursor& at, int c, int v) {
	float lo, hi;
	lifeRange(c, lo, hi);
	v = v < static_cast<int>(lo) ? static_cast<int>(lo) : (v > static_cast<int>(hi) ? static_cast<int>(hi) : v);
	Drawn& d = s.draw[at.line];
	const bool level = at.line == DR_LEVEL;
	const int pt = at.pt < d.n ? at.pt : d.n - 1;
	switch (c) {
		case LF_LINE: at.line = v; at.pt = 0; return;
		case LF_CYCLE: d.cycle = static_cast<uint8_t>(v); return;
		case LF_FORM:
			if (v >= 0) {
				const uint8_t cycle = d.cycle;
				d = drawForm(at.line, v).d;
				d.cycle = cycle;
				at.pt = 0;
				lineHeard(s, at.line);
			}
			return;
		case LF_POINT: at.pt = v < d.n ? v : d.n - 1; return;
		case LF_TIME: d.put(pt, v, d.y[pt], level); lineHeard(s, at.line); return;
		case LF_VALUE: d.put(pt, d.x[pt], v, level); lineHeard(s, at.line); return;
		case LF_BEND: d.bend[pt] = static_cast<int8_t>(v); lineHeard(s, at.line); return;
		case LF_FX: setPadFx(s, v); return;
		default: break;
	}
	const int i = (c - LF_MOVE) / MC_COUNT;
	if (i < 0 || i >= kMovers)
		return;
	Mover& m = s.move[i];
	const int mc = (c - LF_MOVE) % MC_COUNT;
	switch (mc) {
		case MC_WAVE: m.wave = static_cast<uint8_t>(v); break;
		case MC_TO: m.to = static_cast<uint8_t>(v); break;
		case MC_RATE: m.rate = static_cast<uint8_t>(v); break;
		case MC_CLIMB: m.climb = static_cast<int8_t>(v); break;
		case MC_START: m.start = static_cast<uint8_t>(v); break;
		case MC_STEP: at.step[i] = v; return;
		default: m.step[at.step[i] & (kMoveSteps - 1)] = static_cast<int8_t>(v); break;
	}
	if (s.k[K_MOVE1 + i] == 0.f)
		s.k[K_MOVE1 + i] = 0.5f;
}
/// Setting `c` at value `v`, in words (`s`, `at`: the sound and the hand's place, for what it means).
inline void lifeText(const Sound& s, const LifeCursor& at, int c, int v, char* out, size_t size) {
	switch (c) {
		case LF_LINE: std::snprintf(out, size, "%s", kDrawNames[v < 0 ? 0 : (v >= DR_COUNT ? DR_COUNT - 1 : v)]); return;
		case LF_CYCLE: listName(kDrawCycles, v, out, size); return;
		case LF_FORM: std::snprintf(out, size, "%s", v < 0 ? "by hand" : drawForm(at.line, v).name); return;
		case LF_POINT: std::snprintf(out, size, "%d/%d", v + 1, s.draw[at.line].n); return;
		case LF_TIME: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v / 2.55f))); return;
		case LF_VALUE:
			if (at.line == DR_PITCH && s.k[K_DPITCH] != 0.f)
				std::snprintf(out, size, "%+.1fst", static_cast<double>(0.01f * static_cast<float>(v) * s.k[K_DPITCH]));
			else
				std::snprintf(out, size, at.line == DR_LEVEL ? "%d%%" : "%+d%%", v);
			return;
		case LF_BEND: std::snprintf(out, size, "%+d%%", v); return;
		case LF_FX: listName(kPadFxNames, v, out, size); return;
		default: break;
	}
	switch ((c - LF_MOVE) % MC_COUNT) {
		case MC_WAVE: listName(kMoveWaves, v, out, size); break;
		case MC_TO: listName(kMoveTos, v, out, size); break;
		case MC_RATE: moveRateText(v, out, size); break;
		case MC_CLIMB: std::snprintf(out, size, "%+d%%", v); break;
		case MC_START: std::snprintf(out, size, "%d%%", v); break;
		case MC_STEP: std::snprintf(out, size, "%d/%d", v + 1, kMoveSteps); break;
		default: std::snprintf(out, size, "%+d%%", v); break;
	}
}
/// STEPS' own eight values mean something with that wave alone.
inline bool lifeDead(const Sound& s, int c) {
	if (c < LF_MOVE || c >= LF_FX)
		return false;
	const int mc = (c - LF_MOVE) % MC_COUNT;
	return (mc == MC_STEP || mc == MC_VALUE) && s.move[(c - LF_MOVE) / MC_COUNT].wave != MW_STEPS;
}
/// A knob of the pad in words: the two settings of its effect speak as that effect does, a vowel,
/// a chord, a kind of hit by its name.
inline void padKnobText(const Sound& s, int k, float v, char* out, size_t size) {
	const char* place = s.on ? knobPlaceName(s.fam, k, v) : nullptr;
	if (place)
		std::snprintf(out, size, "%s", place);
	else if (k == K_FXA || k == K_FXB)
		padFxText(s.fx, k - K_FXA, v, out, size);
	else
		knobText(k, v, out, size);
}

// --- the patch's text: tags after those of before, each only when it is not at rest ----------------
inline void lifeWrite(const Sound& s, std::string& out) {
	char b[64];
	bool any = false;
	for (int k = K_BASE; k < K_COUNT; k++)
		any = any || s.k[k] != knob(k).def;
	if (any) {  // " K <how many> <values>"
		std::snprintf(b, sizeof(b), " K %d", K_NEW);
		out += b;
		for (int k = K_BASE; k < K_COUNT; k++) {
			std::snprintf(b, sizeof(b), " %.9g", static_cast<double>(s.k[k]));
			out += b;
		}
	}
	for (int i = 0; i < DR_COUNT; i++) {
		const Drawn& d = s.draw[i];
		if (d.same(drawRest(i)))
			continue;
		std::snprintf(b, sizeof(b), " D %d %d %d", i, d.n, d.cycle);  // " D <line> <points> <cycle> (x y bend)..."
		out += b;
		for (int p = 0; p < d.n; p++) {
			std::snprintf(b, sizeof(b), " %d %d %d", d.x[p], d.y[p], d.bend[p]);
			out += b;
		}
	}
	for (int i = 0; i < kMovers; i++) {
		const Mover& m = s.move[i];
		if (m.same(Mover()))
			continue;
		std::snprintf(b, sizeof(b), " M %d %d %d %d %d %d", i, m.wave, m.to, m.rate, m.climb, m.start);
		out += b;
		for (int8_t v : m.step) {
			std::snprintf(b, sizeof(b), " %d", v);
			out += b;
		}
	}
	if (s.fx != PX_OFF) {
		std::snprintf(b, sizeof(b), " X %d", s.fx);
		out += b;
	}
	if (s.clean)
		out += " Q 1";
	if (s.fenv != 0.f && s.model == 0) {  // (29/12) its ENV on the family's own filter (a tag of its own: before, an ENV without a MODEL was not heard)
		std::snprintf(b, sizeof(b), " V %.6g", static_cast<double>(s.fenv));
		out += b;
	}
	if (!s.shape.plain()) {  // (29/12) by key; last (a reader of before stops there)
		char t[512];
		core::shape::writeSet(s.shape, t, sizeof(t));
		out += " Z";
		out += t;
	}
}
/// Reads the tag `p` stands on if it is one of lifeWrite's; `num(fallback)` reads the next number.
template <class Num>
inline bool lifeRead(Sound& s, const char*& p, Num num) {
	auto in = [&num](int lo, int hi, int def) {
		const double v = num(static_cast<double>(def));
		return !(v >= lo) ? lo : (v > hi ? hi : static_cast<int>(v));
	};
	const char tag = p[0];
	if (!tag || p[1] != ' ')
		return false;
	switch (tag) {
		case 'Z':
			p = core::shape::readSet(s.shape, p + 2);
			return true;
		case 'V':
			p += 2;
			s.fenv = clampFenv(static_cast<float>(num(0.0)));
			return true;
		case 'K': {
			p += 2;
			const int n = in(0, 64, 0);
			for (int i = 0; i < n; i++) {
				const int k = K_BASE + i;
				const float v = static_cast<float>(num(k < K_COUNT ? knob(k).def : 0.f));
				if (k < K_COUNT)
					s.k[k] = clampKnob(k, v);
			}
			return true;
		}
		case 'D': {
			p += 2;
			const int i = in(0, DR_COUNT - 1, 0);
			Drawn d;
			d.n = static_cast<uint8_t>(in(2, kDrawPts, 2));
			d.cycle = static_cast<uint8_t>(in(0, kDrawCycleN - 1, 0));
			for (int q = 0; q < d.n; q++) {
				d.x[q] = static_cast<uint8_t>(in(0, 255, 0));
				d.y[q] = static_cast<int8_t>(in(-100, 100, 0));
				d.bend[q] = static_cast<int8_t>(in(-100, 100, 0));
			}
			d.clamp(i == DR_LEVEL);
			s.draw[i] = d;
			return true;
		}
		case 'M': {
			p += 2;
			Mover& m = s.move[in(0, kMovers - 1, 0)];
			m.wave = static_cast<uint8_t>(in(0, MW_COUNT - 1, 0));
			m.to = static_cast<uint8_t>(in(0, MT_COUNT - 1, 0));
			m.rate = static_cast<uint8_t>(in(0, kMoveRates - 1, 0));
			m.climb = static_cast<int8_t>(in(-100, 100, 0));
			m.start = static_cast<uint8_t>(in(0, 100, 0));
			for (int8_t& v : m.step)
				v = static_cast<int8_t>(in(-100, 100, 0));
			return true;
		}
		case 'X':
			p += 2;
			s.fx = static_cast<uint8_t>(in(0, PX_COUNT - 1, 0));
			return true;
		case 'Q':
			p += 2;
			s.clean = static_cast<uint8_t>(in(0, 1, 0));
			return true;
		default: return false;
	}
}

}  // namespace epine
