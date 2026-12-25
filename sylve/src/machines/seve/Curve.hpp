#pragma once
// (02/12) A drawn curve of SEVE (the type CURVE): its points, how it is read,
// edited, drawn at random, written in the patch. Pure C++17, no Rack, nothing
// allocated outside of encodeCurve() / decodeCurve() callers (tests/test_seve_curve.cpp).
//
// 2 to 16 points, in order: a place (0 = the start, 1 = the end), a value
// (-1..1) and a SHAPE towards the next point: LINE, FAST (it leaves fast and
// lands softly), SLOW (it leaves softly and lands fast), HOLD (the value
// stays, then jumps). The first point is always at 0, the last one at 1; two
// points are never closer than kCurveGap.
//
// PLAY   LOOP, or ONCE at each trigger (the triggers of ENV): ONCE ends on the
//        END point and stays there until the next one.
// SYNC   TEMPO: RATE = 8 BAR ... 1/16, on Core's clock; FREE: 60 s ... 50 ms.
// GRID   where a point lands when it is placed or moved (FREE, 1/8, 1/16,
//        1/8T, 1/16T); the points already there do not move. With SYNC FREE,
//        or a curve shorter than two cells, the grid cuts it as one bar.
//
// Places and values are kept as whole millionths: what the patch writes (whole
// numbers: no decimal point, the same in any language) is exactly what plays.
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace seve {

constexpr int kCurvePoints = 16;
constexpr float kCurveGap = 0.002f;
constexpr long kCurveUnit = 1000000;

enum CurveForm : uint8_t { CF_LINE, CF_FAST, CF_SLOW, CF_HOLD, kCurveForms };
constexpr const char* kCurveFormNames[kCurveForms] = {"LINE", "FAST", "SLOW", "HOLD"};
enum CurveGrid : uint8_t { CG_FREE, CG_8, CG_16, CG_8T, CG_16T, kCurveGrids };
constexpr const char* kCurveGridNames[kCurveGrids] = {"FREE", "1/8", "1/16", "1/8T", "1/16T"};
constexpr int kCurveGridTicks[kCurveGrids] = {0, 12, 6, 8, 4};

/// The lengths at the tempo (ticks of 24 ppqn), slowest first (RATE).
constexpr int kCurveDivs = 13;
constexpr int kCurveDivTicks[kCurveDivs] = {768, 384, 192, 96, 48, 36, 32, 24, 18, 16, 12, 8, 6};
constexpr const char* kCurveDivNames[kCurveDivs] = {"8 BAR", "4 BAR", "2 BAR", "1 BAR", "1/2", "1/4D", "1/2T", "1/4", "1/8D", "1/4T", "1/8", "1/8T", "1/16"};
/// RATE holds the same division as on LFO, RANDOM and SEQ (steps of 1/11: a
/// type turned to CURVE keeps its length); 8 BAR takes the 0 of 4 BAR, which
/// is at half the first step.
constexpr float kCurveDv = 1.f / (kCurveDivs - 2);
inline int curveDivOf(float rate) {
	float r = rate / kCurveDv;
	if (!(r >= 0.75f))
		return r >= 0.25f ? 1 : 0;
	int i = 1 + static_cast<int>(r + 0.5f);
	return i >= kCurveDivs ? kCurveDivs - 1 : i;
}
inline float curveRateOf(int div) {
	return div <= 0 ? 0.f : (div == 1 ? 0.5f * kCurveDv : static_cast<float>((div < kCurveDivs ? div : kCurveDivs - 1) - 1) * kCurveDv);
}
/// The length in seconds with SYNC = FREE: RATE up = faster, as everywhere.
inline float curveFreeSec(float rate) {
	rate = rate < 0.f ? 0.f : (rate > 1.f ? 1.f : rate);
	return 60.f * std::pow(0.05f / 60.f, rate);
}

/// The shapes to start from (New held + a pad of row 2; LINE: row 3, pad 1).
enum CurveStart : uint8_t { CS_PLUCK, CS_BOUNCE, CS_SWELL, CS_STAIRS, CS_GATE, CS_WOBBLE, CS_LINE, kCurveStarts };
constexpr const char* kCurveStartNames[kCurveStarts] = {"PLUCK", "BOUNCE", "SWELL", "STAIRS", "GATE", "WOBBLE", "LINE"};

struct CurvePoint {
	float x, y;
	uint8_t form;
};

/// Plain data without padding (Undo, the scenes, the anchor copy it whole);
/// what is past the last point is always zero.
struct Curve {
	float x[kCurvePoints];
	float y[kCurvePoints];
	uint8_t form[kCurvePoints];
	uint8_t n;
	uint8_t once;      // 0 = LOOP, 1 = ONCE
	uint8_t trig;      // what starts a ONCE (seve::Trig)
	uint8_t freeTime;  // 0 = TEMPO, 1 = FREE
	uint8_t grid;      // CurveGrid
	uint8_t spare[3];

	Curve() { defaults(); }
	void defaults() {
		std::memset(static_cast<void*>(this), 0, sizeof(*this));
		trig = 3;  // 1 BAR: turned to ONCE, it plays at once
		grid = CG_16;
		start(CS_LINE);
	}
	static float clampY(float v) { return v < -1.f ? -1.f : (v > 1.f ? 1.f : v); }
	/// A whole number of millionths (what the patch holds; + 0: never -0, its bytes are compared).
	static float whole(float v) { return static_cast<float>(std::lround(static_cast<double>(v) * kCurveUnit)) / static_cast<float>(kCurveUnit) + 0.f; }
	bool same(const Curve& o) const { return std::memcmp(this, &o, sizeof(*this)) == 0; }

	// --- reading -------------------------------------------------------------
	/// The value at `p` (0..1 of its length).
	float at(float p) const {
		if (!(p > 0.f))
			return y[0];
		if (p >= 1.f)
			return y[n - 1];
		int i = 0;
		while (i + 2 < n && p >= x[i + 1])
			i++;
		float t = (p - x[i]) / (x[i + 1] - x[i]);
		float a = y[i], d = y[i + 1] - y[i];
		switch (form[i]) {
			case CF_FAST: {
				float u = 1.f - t;
				return a + d * (1.f - u * u * u);
			}
			case CF_SLOW: return a + d * t * t * t;
			case CF_HOLD: return a;
			default: return a + d * t;
		}
	}

	// --- the grid --------------------------------------------------------------
	/// A cell of the grid as a part of the curve, 0 = free. `ticks`: its length
	/// at the tempo.
	float cell(int ticks) const {
		int g = kCurveGridTicks[grid < kCurveGrids ? grid : 0];
		if (g == 0)
			return 0.f;
		return static_cast<float>(g) / static_cast<float>(freeTime || ticks < 2 * g ? 96 : ticks);
	}
	static float snap(float v, float g) { return g > 0.f ? std::round(v / g) * g : v; }

	// --- editing: every one leaves a curve in order --------------------------------
	bool inner(int i) const { return i > 0 && i < n - 1; }
	/// A point at `px` (its SHAPE: the one of the segment it cuts). Its index;
	/// -1: sixteen already, or no room there.
	int insert(float px, float py) {
		if (n >= kCurvePoints || !std::isfinite(px) || !std::isfinite(py))
			return -1;
		px = whole(px);
		int i = 1;
		while (i < n - 1 && px >= x[i])
			i++;
		if (px < x[i - 1] + kCurveGap || px > x[i] - kCurveGap)
			return -1;
		for (int k = n; k > i; k--) {
			x[k] = x[k - 1];
			y[k] = y[k - 1];
			form[k] = form[k - 1];
		}
		n++;
		x[i] = px;
		y[i] = whole(clampY(py));
		form[i] = form[i - 1];
		return i;
	}
	/// START and END stay.
	bool erase(int i) {
		if (!inner(i))
			return false;
		for (int k = i; k < n - 1; k++) {
			x[k] = x[k + 1];
			y[k] = y[k + 1];
			form[k] = form[k + 1];
		}
		n--;
		x[n] = y[n] = 0.f;
		form[n] = 0;
		return true;
	}
	/// `px` is between the neighbours of `i`, with room.
	bool fits(int i, float px) const { return inner(i) && px >= x[i - 1] + kCurveGap && px <= x[i + 1] - kCurveGap; }
	/// Between its neighbours (START and END do not move).
	bool place(int i, float px) {
		if (!inner(i) || !std::isfinite(px))
			return false;
		float lo = x[i - 1] + kCurveGap, hi = x[i + 1] - kCurveGap;
		if (hi < lo)
			return false;
		px = whole(px < lo ? lo : (px > hi ? hi : px));
		if (px == x[i])
			return false;
		x[i] = px;
		return true;
	}
	/// One or more cells of the grid `g` (> 0), never past a neighbour.
	bool step(int i, int cells, float g) {
		if (!inner(i) || g <= 0.f)
			return false;
		int dir = cells > 0 ? 1 : -1;
		bool moved = false;
		for (int k = 0; k != cells; k += dir) {
			float at = x[i] / g;
			float to = whole((dir > 0 ? std::floor(at + 0.01f) + 1.f : std::ceil(at - 0.01f) - 1.f) * g);
			if (!fits(i, to))
				break;
			x[i] = to;
			moved = true;
		}
		return moved;
	}
	void value(int i, float v) {
		if (i >= 0 && i < n && std::isfinite(v))
			y[i] = whole(clampY(v));
	}

	// --- what it may hold after a patch, a set ---------------------------------------
	/// Points put back in order, the broken ones left out, START at 0 and END
	/// at 1; fewer than two points left: the LINE. Settings out of their lists:
	/// the default.
	void sanitize() {
		CurvePoint p[kCurvePoints];
		int count = 0, m = n > kCurvePoints ? kCurvePoints : n;
		for (int i = 0; i < m; i++) {
			if (!std::isfinite(x[i]) || !std::isfinite(y[i]))
				continue;
			CurvePoint c;
			c.x = whole(x[i] < 0.f ? 0.f : (x[i] > 1.f ? 1.f : x[i]));
			c.y = whole(clampY(y[i]));
			c.form = form[i] < kCurveForms ? form[i] : static_cast<uint8_t>(CF_LINE);
			int k = count++;
			for (; k > 0 && p[k - 1].x > c.x; k--)
				p[k] = p[k - 1];
			p[k] = c;
		}
		once = once ? 1 : 0;
		freeTime = freeTime ? 1 : 0;
		if (trig > 9)  // seve::kTrigs - 1
			trig = 3;
		if (grid >= kCurveGrids)
			grid = CG_16;
		std::memset(spare, 0, sizeof(spare));
		if (count < 2) {
			start(CS_LINE);
			return;
		}
		p[0].x = 0.f;
		p[count - 1].x = 1.f;
		// (half the gap: one against its neighbour, rounded to a millionth, is never lost)
		constexpr float kRoom = 0.5f * kCurveGap;
		int kept = 1;  // START; then the ones with room on both sides; then END
		for (int i = 1; i < count - 1; i++)
			if (p[i].x >= p[kept - 1].x + kRoom && p[i].x <= 1.f - kRoom)
				p[kept++] = p[i];
		p[kept++] = p[count - 1];
		set(p, kept);
	}
	/// Its points, replaced (its settings stay). `p` in order, from 0 to 1.
	void set(const CurvePoint* p, int count) {
		for (int i = 0; i < kCurvePoints; i++) {
			x[i] = i < count ? whole(p[i].x) : 0.f;
			y[i] = i < count ? whole(clampY(p[i].y)) : 0.f;
			form[i] = i < count ? p[i].form : static_cast<uint8_t>(0);
		}
		n = static_cast<uint8_t>(count);
		form[n - 1] = CF_LINE;  // END goes nowhere
	}

	// --- the shapes to start from ------------------------------------------------------
	void start(int s) {
		constexpr float k8 = 0.125f, k16 = 0.0625f;
		constexpr float k3 = 1.f / 3.f;
		static constexpr CurvePoint pluck[] = {{0.f, 1.f, CF_FAST}, {1.f, -1.f, CF_LINE}};
		// It opens fast, bounces twice (lower each time), closes.
		static constexpr CurvePoint bounce[] = {{0.f, -1.f, CF_FAST},      {k8, 1.f, CF_SLOW},        {3 * k8, -0.4f, CF_FAST}, {4 * k8, 0.5f, CF_SLOW},
		                                    {5 * k8, -0.6f, CF_FAST}, {6 * k8, 0.f, CF_SLOW}, {1.f, -1.f, CF_LINE}};
		static constexpr CurvePoint swell[] = {{0.f, -1.f, CF_SLOW}, {7 * k8, 1.f, CF_FAST}, {1.f, -1.f, CF_LINE}};
		static constexpr CurvePoint stairs[] = {{0.f, -1.f, CF_HOLD}, {2 * k8, -k3, CF_HOLD}, {4 * k8, k3, CF_HOLD}, {6 * k8, 1.f, CF_HOLD}, {1.f, -1.f, CF_LINE}};
		static constexpr CurvePoint gate[] = {{0.f, 1.f, CF_HOLD},     {k8, -1.f, CF_HOLD},    {2 * k8, 1.f, CF_HOLD},  {3 * k8, -1.f, CF_HOLD}, {4 * k8, 1.f, CF_HOLD},
		                                  {5 * k8, -1.f, CF_HOLD}, {6 * k8, 1.f, CF_HOLD}, {7 * k8, -1.f, CF_HOLD}, {1.f, -1.f, CF_LINE}};
		// Each swing shorter than the one before.
		static constexpr CurvePoint wobble[] = {{0.f, -1.f, CF_LINE},      {4 * k16, 1.f, CF_LINE},   {7 * k16, -1.f, CF_LINE}, {10 * k16, 1.f, CF_LINE},
		                                    {12 * k16, -1.f, CF_LINE}, {13 * k16, 1.f, CF_LINE}, {14 * k16, -1.f, CF_LINE}, {15 * k16, 1.f, CF_LINE},
		                                    {1.f, -1.f, CF_LINE}};
		static constexpr CurvePoint line[] = {{0.f, 1.f, CF_LINE}, {1.f, -1.f, CF_LINE}};
		switch (s) {
			case CS_PLUCK: set(pluck, 2); break;
			case CS_BOUNCE: set(bounce, 7); break;
			case CS_SWELL: set(swell, 3); break;
			case CS_STAIRS: set(stairs, 5); break;
			case CS_GATE: set(gate, 9); break;
			case CS_WOBBLE: set(wobble, 9); break;
			default: set(line, 2); break;
		}
	}
	/// A curve drawn at random on the grid `g` (free: on sixteenths): three to
	/// seven points between START and END, up and down, END = START (a LOOP
	/// turns without a jump). `rnd()`: 0..1.
	template <class R>
	void random(R&& rnd, float g) {
		int cells = g > 0.f ? static_cast<int>(1.f / g + 0.01f) : 16;
		if (cells < 2 || cells > 4096) {
			cells = 16;
			g = 0.f;
		}
		if (g <= 0.f)
			g = 1.f / static_cast<float>(cells);
		auto pick = [&](int count) {
			int v = static_cast<int>(rnd() * static_cast<float>(count));
			return v < 0 ? 0 : (v >= count ? count - 1 : v);
		};
		auto shape = [&]() {
			float r = rnd();
			return static_cast<uint8_t>(r < 0.35f ? CF_LINE : (r < 0.6f ? CF_FAST : (r < 0.82f ? CF_SLOW : CF_HOLD)));
		};
		float first = rnd() * 2.f - 1.f;
		CurvePoint ends[2] = {{0.f, first, shape()}, {1.f, first, CF_LINE}};
		set(ends, 2);
		int want = 3 + pick(5), up = first < 0.f ? 1 : 0;
		for (int tries = 0; n < want + 2 && tries < 64; tries++)
			insert(static_cast<float>(1 + pick(cells)) * g, 0.f);  // (the last cell may be END: no room, drawn again)
		for (int i = 1; i < n - 1; i++) {
			float v = 0.25f + 0.75f * rnd();
			value(i, (i + up) % 2 ? v : -v);
			if (rnd() < 0.2f)
				value(i, -y[i]);
			form[i] = shape();
		}
	}
	/// The same curve, a little elsewhere (`a` 0..1 = how far): the values, some
	/// places (by a cell of the grid, free: a little), a few SHAPEs. START and
	/// END stay equal when they were.
	template <class R>
	void vary(R&& rnd, float a, float g) {
		bool seam = y[0] == y[n - 1];
		for (int i = 0; i < n; i++)
			value(i, y[i] + (rnd() * 2.f - 1.f) * 0.8f * a);
		for (int i = 1; i < n - 1; i++) {
			float r = rnd(), d = rnd();
			if (g <= 0.f)
				place(i, x[i] + (d * 2.f - 1.f) * 0.1f * a);
			else if (r < 0.4f * a)
				step(i, d < 0.5f ? -1 : 1, g);
		}
		for (int i = 0; i < n - 1; i++) {
			float r = rnd(), d = rnd();
			if (r < 0.2f * a)
				form[i] = static_cast<uint8_t>(static_cast<int>(d * kCurveForms) % kCurveForms);
		}
		if (seam)
			y[n - 1] = y[0];
	}
};
static_assert(sizeof(Curve) == kCurvePoints * 9 + 8, "no padding: Undo, the panel compare its bytes");

// --- the patch: "1 once trig free grid n  x y form ..." -----------------------------------
constexpr int kCurveText = 64 + kCurvePoints * 24;  // the room encodeCurve() needs
inline void encodeCurve(const Curve& c, char* out, size_t size) {
	int at = std::snprintf(out, size, "1 %d %d %d %d %d", c.once, c.trig, c.freeTime, c.grid, c.n);
	for (int i = 0; i < c.n && i < kCurvePoints; i++) {
		if (at < 0 || static_cast<size_t>(at) >= size)
			return;
		int w = std::snprintf(out + at, size - static_cast<size_t>(at), " %ld %ld %d", std::lround(static_cast<double>(c.x[i]) * kCurveUnit),
		                      std::lround(static_cast<double>(c.y[i]) * kCurveUnit), c.form[i]);
		if (w < 0)
			return;
		at += w;
	}
}
/// Absent, cut short, or wrong: what can be read, in order (sanitize()); else
/// the default curve. False = the default.
inline bool decodeCurve(const char* text, Curve& c) {
	c.defaults();
	if (!text)
		return false;
	const char* p = text;
	auto next = [&](long& v) {
		char* end = nullptr;
		v = std::strtol(p, &end, 10);
		if (end == p)
			return false;
		p = end;
		return true;
	};
	auto small = [](long v) { return static_cast<uint8_t>(v < 0 || v > 255 ? 255 : v); };
	long v[6];
	for (long& k : v)
		if (!next(k))
			return false;
	if (v[0] != 1)  // a version of later
		return false;
	Curve r;
	r.once = v[1] == 1 ? 1 : 0;
	r.trig = small(v[2]);
	r.freeTime = v[3] == 1 ? 1 : 0;
	r.grid = small(v[4]);
	int count = 0;
	for (long px, py, f; count < kCurvePoints && next(px) && next(py) && next(f); count++) {
		auto unit = [](long k, long lo) { return static_cast<float>(k < lo ? lo : (k > kCurveUnit ? kCurveUnit : k)) / static_cast<float>(kCurveUnit); };
		r.x[count] = unit(px, 0);
		r.y[count] = unit(py, -kCurveUnit);
		r.form[count] = small(f);
	}
	r.n = static_cast<uint8_t>(count);
	r.sanitize();
	c = r;
	return count >= 2;
}

// --- the curves the panel reads -----------------------------------------------------------
/// The audio thread edits the curves between two samples (so it never plays
/// one half written) and publishes them here; the panel and the save copy them
/// whole, or try again (a sequence count: nobody waits).
template <int kCount>
struct CurveLink {
	static constexpr int kWords = static_cast<int>(sizeof(Curve) / sizeof(uint32_t));
	std::atomic<uint32_t> seq{0};
	std::atomic<uint32_t> word[kCount * kWords] = {};
	Curve last[kCount];  // the writer's
	bool primed = false;

	/// The writer: only what changed is written.
	void publish(const Curve* c) {
		if (primed && std::memcmp(static_cast<const void*>(last), static_cast<const void*>(c), sizeof(last)) == 0)
			return;
		primed = true;
		std::memcpy(static_cast<void*>(last), static_cast<const void*>(c), sizeof(last));
		uint32_t s = seq.load(std::memory_order_relaxed);
		seq.store(s + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		const unsigned char* from = reinterpret_cast<const unsigned char*>(last);
		for (int i = 0; i < kCount * kWords; i++) {
			uint32_t w;
			std::memcpy(&w, from + i * sizeof(uint32_t), sizeof(w));
			word[i].store(w, std::memory_order_relaxed);
		}
		seq.store(s + 2, std::memory_order_release);
	}
	/// Curve `k`, whole. False: it was being written, `out` unchanged.
	bool read(int k, Curve& out) const {
		uint32_t s = seq.load(std::memory_order_acquire);
		if (s == 0 || (s & 1u))
			return false;
		uint32_t w[kWords];
		for (int i = 0; i < kWords; i++)
			w[i] = word[k * kWords + i].load(std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_acquire);
		if (seq.load(std::memory_order_relaxed) != s)
			return false;
		std::memcpy(static_cast<void*>(&out), w, sizeof(out));
		return true;
	}
};

}  // namespace seve
