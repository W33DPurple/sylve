#pragma once
// LUCIOLE: what the image computes on the UI thread at each frame, Rack-free:
// the routing matrix applied (the eight moves of the scene), the palette
// (cosine palettes, Core's key), the spectrum (an FFT of 1024 points) and its
// last seconds, the scenes of points and lines (the fireflies, the mycelium,
// the beam of SCOPE), the figures of CHLADNI, the change of scene, the quality
// that follows the graphics card. Stage holds it all; Render.hpp draws it
// (OpenGL), for the panel, a second screen and tools/luciole_planche.cpp.
#include "Analyse.hpp"
#include "Pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace luciole {

inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

inline float clampTo(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

/// The value of a source from what the module published.
inline float lookSource(const Look& k, int s) {
	switch (s) {
		case SRC_SUB: return clamp01(k.band[B_SUB] * 2.f);
		case SRC_GRAVE: return clamp01(k.band[B_GRAVE] * 2.f);
		case SRC_MEDIUM: return clamp01(k.band[B_MEDIUM] * 2.f);
		case SRC_AIGU: return clamp01(k.band[B_AIGU] * 2.f);
		case SRC_KICK: return k.kick;
		case SRC_CAISSE: return k.snare;
		case SRC_CHARLEY: return k.hat;
		case SRC_BRILL: return clamp01(k.centroid * 1.5f);
		case SRC_MONTEE: return clamp01(k.build);
		case SRC_TEMPS: {
			double f = k.beatPhase;
			return static_cast<float>((1.0 - f) * (1.0 - f));
		}
		case SRC_MACHINE: return clamp01(k.link * 2.f);  // (lot mot5)
		case SRC_NOTE: return k.linkOn ? clamp01((k.note + 24.f) / 48.f) : 0.f;
		case SRC_DROP: return clamp01(k.drop);
		case SRC_ENERGY: return clamp01(k.v[P_ENERGY] + k.rackEnergy);
		default: return 0.f;
	}
}

/// The moves of the scene at this frame (the controls, the matrix, ENERGY, the beat).
struct Mods {
	float zoom = 0.f, speed = 0.f, warp = 0.f, hue = 0.f, bright = 0.f, feedback = 0.f, shake = 0.f;
	int sym = 1;
	float route[D_COUNT] = {};  // what the matrix adds to each destination (0..~1)
	float beatPulse = 0.f, barPulse = 0.f;
	float energy = 0.5f;
	float react = 1.f;  // (lot mot5) how strongly the scenes answer the hits: DEPTH and ENERGY (1 at rest)
	float strike = 0.f; // the kick, or a hit of the machine followed
	float loop[L_COUNT] = {};  // (lot 12) the loop and the pictures as they move now (LoopDest)
};
/// (lot 12) A two-way control pushed by the sound: farther the way it already goes.
inline float pushed(float v, float by) { return clampTo(v + (v < 0.f ? -by : by), -1.5f, 1.5f); }

inline float energyOf(const Look& k) { return clamp01(k.v[P_ENERGY] + k.rackEnergy); }

inline Mods computeMods(const Look& k) {
	Mods m;
	const float* v = k.v;
	m.energy = energyOf(k);
	const float depth = v[P_DEPTH] * (0.4f + 1.2f * m.energy);
	m.react = clampTo(v[P_DEPTH] / 0.7f * (0.4f + 1.2f * m.energy), 0.f, 1.5f);
	// (corr3) A machine followed takes the master's kick's place, as much as FolwAmt says (the two
	// together struck twice a beat).
	const float follow = k.linkOn && v[P_FOLLOWAMT] > 0.05f ? v[P_FOLLOWAMT] : 0.f;
	m.strike = follow > 0.f ? std::max(k.kick * (1.f - follow), k.strike * follow) : k.kick;
	for (int r = 0; r < kRoutes; r++) {
		int s = static_cast<int>(std::lround(v[P_SRC1 + r]));
		float x = lookSource(k, s);
		if (x <= 0.f)
			continue;
		for (int d = 0; d < D_COUNT; d++)
			m.route[d] += v[cellParam(r, d)] * x * depth;
		for (int d = 0; d < L_COUNT; d++)
			m.loop[d] += v[loopCell(r, d)] * x * depth;
	}
	static const int base[L_COUNT] = {P_TRZOOM, P_TRTURN, P_LPX, P_LPY, P_LPHUE, P_LPWARP, P_PICLOOP, P_PICWARP};
	for (int d = 0; d < L_COUNT; d++)
		m.loop[d] = d < L_IMAGE ? pushed(v[base[d]], m.loop[d]) : clamp01(v[base[d]] + m.loop[d]);
	double f = k.beatPhase;  // (corr3) the rack's meter (4/4: as before)
	double fb = k.barPhase;
	m.beatPulse = static_cast<float>((1.0 - f) * (1.0 - f) * (1.0 - f));
	m.barPulse = static_cast<float>((1.0 - fb) * (1.0 - fb) * (1.0 - fb) * (1.0 - fb));
	const float sync = v[P_BEATSYNC];
	m.zoom = clamp01(v[P_ZOOM] + 0.6f * m.route[D_ZOOM] + 0.15f * v[P_ZOOMBEAT] * m.beatPulse + 0.2f * v[P_BARKICK] * m.barPulse +
	                 0.4f * k.ev[EV_ZOOM]);
	m.speed = v[P_SPEED] * (0.4f + 1.2f * m.energy) * (1.f + sync * 0.8f * m.beatPulse) + 0.8f * m.route[D_SPEED];
	m.warp = clamp01(v[P_WARP] + m.route[D_WARP]);
	m.hue = v[P_HUE] + 0.5f * m.route[D_HUE] + v[P_HUEBEAT] * static_cast<float>(k.barNumber) * 0.125f;
	if (k.linkOn)  // (lot mot5) the colour of the note played, a turn an octave
		m.hue += v[P_FOLLOWAMT] * 0.6f * (k.note / 12.f - std::floor(k.note / 12.f));
	m.hue -= std::floor(m.hue);
	m.bright = clamp01(v[P_BRIGHT] * (0.55f + 0.9f * m.energy) + 0.5f * m.route[D_BRIGHT] + 0.25f * v[P_BARKICK] * m.barPulse);
	m.feedback = v[P_FEEDBACK] + 0.5f * m.route[D_FEEDBACK];
	m.feedback = m.feedback < 0.f ? 0.f : (m.feedback > 0.97f ? 0.97f : m.feedback);
	m.shake = v[P_SHAKE] * m.strike * 0.5f + m.route[D_SHAKE] * 0.6f + 0.8f * k.ev[EV_SHAKE];
	int si = static_cast<int>(std::lround(v[P_SYM])) + static_cast<int>(std::lround(m.route[D_SYM] * 3.f));
	if (k.ev[EV_MIROIR] > 0.05f)
		si += 2;
	si = si < 0 ? 0 : (si >= kSymCount ? kSymCount - 1 : si);
	m.sym = kSymValues[si];
	return m;
}

// --- colours ---------------------------------------------------------------------------------
/// A cosine palette (I. Quilez): colour(t) = a + b * cos(2 pi (c t + d)).
struct Pal {
	float a[3], b[3], c[3], d[3];
};

inline void rgbOf(uint32_t rgb, float out[3]) {
	out[0] = static_cast<float>((rgb >> 16) & 0xFF) / 255.f;
	out[1] = static_cast<float>((rgb >> 8) & 0xFF) / 255.f;
	out[2] = static_cast<float>(rgb & 0xFF) / 255.f;
}
/// The hue (0..1) of a colour.
inline float hueOf(const float c[3]) {
	float mx = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);
	float mn = c[0] < c[1] ? (c[0] < c[2] ? c[0] : c[2]) : (c[1] < c[2] ? c[1] : c[2]);
	float d = mx - mn;
	if (d < 1e-5f)
		return 0.f;
	float h;
	if (mx == c[0])
		h = (c[1] - c[2]) / d;
	else if (mx == c[1])
		h = 2.f + (c[2] - c[0]) / d;
	else
		h = 4.f + (c[0] - c[1]) / d;
	h /= 6.f;
	return h < 0.f ? h + 1.f : h;
}

/// The palette of the frame: the base set, then the hue (the knob, the
/// matrix, Core's key when KEYFOLLOW), the spread, the saturation.
/// `pic`: the picture shown, ImgPal says how much of its colours.
inline Pal paletteOf(const Look& k, float hue, const Picture* pic = nullptr) {
	static const float base[PL_COUNT][4][3] = {
		// a                  b                    c                  d
		{{0.22f, 0.32f, 0.18f}, {0.25f, 0.35f, 0.2f}, {1.f, 1.f, 1.f}, {0.30f, 0.20f, 0.45f}},     // FORET: moss, fern, sap
		{{0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f}, {1.f, 1.f, 1.f}, {0.00f, 0.33f, 0.67f}},          // ACIDE: the full rainbow
		{{0.12f, 0.12f, 0.25f}, {0.18f, 0.2f, 0.35f}, {1.f, 1.f, 0.8f}, {0.55f, 0.65f, 0.75f}},    // NUIT: indigo, violet
		{{0.45f, 0.18f, 0.08f}, {0.5f, 0.28f, 0.12f}, {1.f, 1.f, 1.f}, {0.00f, 0.10f, 0.20f}},     // BRAISE: ember, gold
		{{0.4f, 0.5f, 0.45f}, {0.4f, 0.45f, 0.5f}, {1.f, 0.8f, 0.6f}, {0.35f, 0.15f, 0.65f}},      // AURORE: green, pink, cyan
		{{0.35f, 0.3f, 0.35f}, {0.35f, 0.3f, 0.4f}, {0.7f, 1.f, 1.3f}, {0.80f, 0.40f, 0.10f}},     // SPORE: lichen, purple
		{{0.15f, 0.35f, 0.45f}, {0.15f, 0.35f, 0.4f}, {1.f, 1.f, 1.f}, {0.50f, 0.55f, 0.60f}},     // OCEAN
		{{0.5f, 0.5f, 0.5f}, {0.45f, 0.45f, 0.45f}, {0.6f, 0.6f, 0.6f}, {0.f, 0.f, 0.f}},          // GAMME: from Core's key
		{{0.55f, 0.25f, 0.6f}, {0.45f, 0.35f, 0.4f}, {1.f, 1.f, 1.f}, {0.95f, 0.45f, 0.75f}},      // NEON: pink, violet, cyan
		{{0.42f, 0.33f, 0.24f}, {0.42f, 0.3f, 0.22f}, {1.f, 1.f, 0.9f}, {0.05f, 0.30f, 0.55f}},    // CUIVRE: copper, its green
		{{0.6f, 0.42f, 0.5f}, {0.38f, 0.38f, 0.3f}, {1.f, 1.f, 1.f}, {0.05f, 0.45f, 0.20f}},       // SAKURA: rose, leaf, cream
		{{0.35f, 0.5f, 0.6f}, {0.3f, 0.4f, 0.4f}, {0.5f, 1.f, 1.f}, {0.40f, 0.50f, 0.55f}},        // GLACE: ice, deep water
		{{0.55f, 0.2f, 0.05f}, {0.5f, 0.3f, 0.12f}, {1.f, 1.f, 1.2f}, {0.00f, 0.06f, 0.12f}},      // LAVE: black, red, white gold
		{{0.3f, 0.5f, 0.12f}, {0.35f, 0.5f, 0.25f}, {1.f, 1.f, 1.f}, {0.15f, 0.05f, 0.55f}},       // TOXINE: acid green, violet
		{{0.42f, 0.44f, 0.5f}, {0.42f, 0.42f, 0.4f}, {1.f, 1.f, 1.f}, {0.00f, 0.01f, 0.03f}},      // LUNE: silver
		{{0.5f, 0.42f, 0.45f}, {0.5f, 0.45f, 0.5f}, {2.f, 1.f, 1.5f}, {0.10f, 0.25f, 0.60f}},      // VITRAIL: the colours of glass
	};
	int pl = static_cast<int>(std::lround(k.v[P_PALETTE]));
	pl = pl < 0 ? 0 : (pl >= PL_COUNT ? PL_COUNT - 1 : pl);
	Pal p;
	for (int i = 0; i < 3; i++) {
		p.a[i] = base[pl][0][i];
		p.b[i] = base[pl][1][i];
		p.c[i] = base[pl][2][i];
		p.d[i] = base[pl][3][i];
	}
	const float ofPic = pic ? k.v[P_PICPAL] : 0.f;
	float shift = hue;
	const bool follow = k.v[P_KEYFOLLOW] > 0.5f;
	if (pl == PL_GAMME) {
		float key[3];
		rgbOf(k.keyRgb, key);
		float h = hueOf(key);
		for (int i = 0; i < 3; i++)
			p.d[i] = h + 0.08f * static_cast<float>(i);
		if (k.minor)  // a minor key: deeper, cooler
			for (int i = 0; i < 3; i++)
				p.a[i] *= 0.7f;
	}
	if (ofPic > 0.f)  // (lot 12)
		for (int i = 0; i < 3; i++) {
			p.a[i] += ofPic * (pic->pal[0][i] - p.a[i]);
			p.b[i] += ofPic * (pic->pal[1][i] - p.b[i]);
			p.c[i] += ofPic * (1.f - p.c[i]);
			const float to = pic->pal[2][i] - p.d[i];
			p.d[i] += ofPic * (to - std::round(to));
		}
	if (follow)
		shift += static_cast<float>(k.root) / 12.f;
	const float spread = 0.3f + 1.4f * k.v[P_SPREAD];
	const float sat = k.v[P_SAT];
	for (int i = 0; i < 3; i++) {
		p.d[i] += shift;
		p.c[i] *= spread;
	}
	float bm = (p.b[0] + p.b[1] + p.b[2]) / 3.f;
	for (int i = 0; i < 3; i++)
		p.b[i] = bm + (p.b[i] - bm) * (0.2f + 1.2f * sat) * (0.6f + 0.6f * sat);
	return p;
}
inline void palColor(const Pal& p, float t, float out[3]) {
	for (int i = 0; i < 3; i++) {
		float x = p.a[i] + p.b[i] * std::cos(6.2831853f * (p.c[i] * t + p.d[i]));
		out[i] = clamp01(x);
	}
}

// --- the spectrum ------------------------------------------------------------------------------
struct Spectrum {
	static constexpr int kN = 1024;
	static constexpr int kBands = 32;
	float re[kN], im[kN];
	float bands[kBands] = {};
	float window[kN];
	Spectrum() {
		for (int i = 0; i < kN; i++)
			window[i] = 0.5f - 0.5f * std::cos(6.2831853f * static_cast<float>(i) / (kN - 1));
	}
	static void fft(float* xr, float* xi, int n) {
		for (int i = 1, j = 0; i < n; i++) {
			int bit = n >> 1;
			for (; j & bit; bit >>= 1)
				j ^= bit;
			j ^= bit;
			if (i < j) {
				float t = xr[i];
				xr[i] = xr[j];
				xr[j] = t;
				t = xi[i];
				xi[i] = xi[j];
				xi[j] = t;
			}
		}
		for (int len = 2; len <= n; len <<= 1) {
			float ang = -6.2831853f / static_cast<float>(len);
			float wr = std::cos(ang), wi = std::sin(ang);
			for (int i = 0; i < n; i += len) {
				float cr = 1.f, ci = 0.f;
				for (int k = 0; k < len / 2; k++) {
					int a = i + k, b = i + k + len / 2;
					float tr = xr[b] * cr - xi[b] * ci, ti = xr[b] * ci + xi[b] * cr;
					xr[b] = xr[a] - tr;
					xi[b] = xi[a] - ti;
					xr[a] += tr;
					xi[a] += ti;
					float nr = cr * wr - ci * wi;
					ci = cr * wi + ci * wr;
					cr = nr;
				}
			}
		}
	}
	/// The lowest bin of band `b` (log from 40 Hz to 11 kHz at `rate`).
	static int edge(int b, float rate) {
		float hz = 40.f * std::pow(11000.f / 40.f, static_cast<float>(b) / kBands);
		int bin = static_cast<int>(hz / rate * kN);
		return bin < 1 ? 1 : (bin > kN / 2 ? kN / 2 : bin);
	}
	/// `x`: kN samples of the ring (oldest first) at `rate` (the ring's: half the engine's).
	/// `dt`: the frame's seconds (the bands fall by it).
	void compute(const float* x, float rate, float dt) {
		for (int i = 0; i < kN; i++) {
			re[i] = x[i] * window[i];
			im[i] = 0.f;
		}
		fft(re, im, kN);
		const float fall = std::exp(-dt / 0.25f);
		for (int b = 0; b < kBands; b++) {
			int lo = edge(b, rate), hi = edge(b + 1, rate);
			if (hi <= lo)
				hi = lo + 1;
			float m = 0.f;
			for (int i = lo; i < hi && i < kN / 2; i++) {
				float p = re[i] * re[i] + im[i] * im[i];
				m = p > m ? p : m;
			}
			float db = 10.f * std::log10(m + 1e-12f) - 20.f * std::log10(static_cast<float>(kN) / 4.f);
			float v = clamp01((db + 60.f) / 60.f);
			bands[b] = v > bands[b] ? v : bands[b] * fall + v * (1.f - fall);
		}
	}
};

// --- a small random ------------------------------------------------------------------------------
struct Rng {
	uint32_t s = 0x9E3779B9u;
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	float bi() { return uni() * 2.f - 1.f; }
};

// --- LUCIOLES: the fireflies -----------------------------------------------------------------
struct Particle {
	float x = 0.f, y = 0.f, vx = 0.f, vy = 0.f, life = 0.f, size = 0.f, hue = 0.f;
};
struct Swarm {
	static constexpr int kMax = 900;
	static constexpr int kAmbient = 110;  // the fireflies that always wander
	Particle p[kMax];
	int n = 0;
	Rng rng;
	float aspect = 2.f;
	float t = 0.f;
	void clear() { n = 0; }
	Particle* add() { return n < kMax ? &p[n++] : nullptr; }
	/// An onset: kind 0 KICK (a ring from the centre), 1 CAISSE (bursts), 2 CHARLEY (sparks), 3 DROP (everything).
	void burst(int kind, float energy, int variant) {
		int count = kind == 0 ? 34 : kind == 1 ? 22 : kind == 2 ? 6 : 220;
		count = static_cast<int>(static_cast<float>(count) * (0.5f + energy));
		float cx = 0.f, cy = 0.f;
		if (kind == 1 || variant == 2) {
			cx = rng.bi() * aspect * 0.7f;
			cy = rng.bi() * 0.7f;
		}
		for (int i = 0; i < count; i++) {
			Particle* q = add();
			if (!q)
				return;
			float a = rng.uni() * 6.2831853f;
			float sp = kind == 2 ? 0.2f + rng.uni() * 0.3f : 0.3f + rng.uni() * (kind == 3 ? 1.6f : 0.9f);
			q->x = kind == 2 ? rng.bi() * aspect : cx;
			q->y = kind == 2 ? rng.bi() : cy;
			q->vx = std::cos(a) * sp;
			q->vy = std::sin(a) * sp;
			q->life = 1.f;
			q->size = kind == 2 ? 2.f + rng.uni() * 2.f : 4.f + rng.uni() * 7.f;
			q->hue = (kind == 0 ? 0.1f : kind == 1 ? 0.45f : kind == 2 ? 0.75f : rng.uni()) + 0.1f * rng.bi();
		}
	}
	/// One frame: the ambient ones kept at kAmbient, the flow moves them, life falls.
	void update(float dt, float speed, float flow, float energy, int variant) {
		t += dt;
		int ambient = 0;
		for (int i = 0; i < n; i++)
			ambient += p[i].life > 1.5f ? 1 : 0;
		for (; ambient < kAmbient; ambient++) {
			Particle* q = add();
			if (!q)
				break;
			q->x = rng.bi() * aspect;
			q->y = rng.bi();
			q->vx = q->vy = 0.f;
			q->life = 2.f + rng.uni();  // over 1.5: an ambient firefly (it blinks, it never dies)
			q->size = 3.f + rng.uni() * 4.f;
			q->hue = 0.15f + 0.1f * rng.bi();
		}
		const float drag = std::exp(-dt * (variant == 1 ? 0.5f : 1.6f));
		for (int i = 0; i < n;) {
			Particle& q = p[i];
			// A slow curl of sines: the flow of the forest air.
			float fx = std::sin(q.y * 2.3f + t * 0.7f) + 0.5f * std::sin(q.y * 5.1f - t * 1.3f);
			float fy = std::cos(q.x * 1.9f - t * 0.5f) + 0.5f * std::cos(q.x * 4.3f + t * 1.1f);
			float k = (0.05f + 0.6f * flow) * (0.5f + speed);
			if (variant == 3) {  // a vortex
				fx += -q.y * 0.8f;
				fy += q.x * 0.8f;
			}
			q.vx = q.vx * drag + fx * k * dt;
			q.vy = q.vy * drag + fy * k * dt;
			q.x += q.vx * dt;
			q.y += q.vy * dt;
			if (q.life > 1.5f) {
				if (q.x > aspect)
					q.x -= 2.f * aspect;
				if (q.x < -aspect)
					q.x += 2.f * aspect;
				if (q.y > 1.f)
					q.y -= 2.f;
				if (q.y < -1.f)
					q.y += 2.f;
				i++;
				continue;
			}
			q.life -= dt * (0.35f + 0.4f * (1.f - energy));
			if (q.life <= 0.f) {
				p[i] = p[--n];
				continue;
			}
			i++;
		}
	}
	/// The glow of particle `i` now (an ambient one blinks slowly).
	float glow(int i) const {
		const Particle& q = p[i];
		if (q.life > 1.5f) {
			float ph = std::sin(t * (0.8f + 0.6f * (q.life - 2.f)) + q.x * 3.f + q.y * 5.f);
			return ph > 0.f ? ph * ph : 0.f;
		}
		return q.life;
	}
};

// --- MYCELIUM: roots that grow ---------------------------------------------------------------
struct Segment {
	float x0, y0, x1, y1, w, hue, born;
	float dist;  // (lot mot5) the way from its root
};
struct Mycelium {
	static constexpr int kMaxSeg = 4200;
	static constexpr float kSeg = 0.022f;  // a segment is drawn at that length, then another starts
	static constexpr int kMaxTips = 72;
	struct Tip {
		float x, y, ang, w, hue, run, dist = 0.f;
		int seg = -1;  // the segment it lengthens
	};
	Segment seg[kMaxSeg];
	int nseg = 0;
	Tip tip[kMaxTips];
	int ntip = 0;
	Rng rng;
	float aspect = 2.f;
	float t = 0.f;
	int variant = -1;
	bool fading = false;   // full: the image fades it before it starts again
	float fadeLeft = 0.f;
	void seed(int v) {
		variant = v;
		nseg = ntip = 0;
		fading = false;
		int seeds = v == 1 ? 7 : 5;
		for (int i = 0; i < seeds; i++) {
			Tip& q = tip[ntip++];
			switch (v) {
				case 1:  // from the centre, out
					q.x = 0.f;
					q.y = 0.f;
					q.ang = 6.2831853f * static_cast<float>(i) / seeds;
					break;
				case 2:  // from the ground, up
					q.x = (rng.bi()) * aspect * 0.9f;
					q.y = -1.f;
					q.ang = 1.5708f + 0.3f * rng.bi();
					break;
				case 3:  // from the edges, in
					q.x = (i & 1 ? -1.f : 1.f) * aspect;
					q.y = rng.bi() * 0.8f;
					q.ang = (i & 1 ? 0.f : 3.14159f) + 0.3f * rng.bi();
					break;
				default:  // from the top, down: the roots
					q.x = rng.bi() * aspect * 0.9f;
					q.y = 1.f;
					q.ang = -1.5708f + 0.3f * rng.bi();
					break;
			}
			q.w = 3.f;
			q.hue = rng.uni() * 0.2f;
			q.run = q.dist = 0.f;
			q.seg = -1;
		}
	}
	void branchAll(float chance) {
		int now = ntip;
		for (int i = 0; i < now && ntip < kMaxTips; i++)
			if (rng.uni() < chance) {
				Tip q = tip[i];
				q.ang += (rng.uni() < 0.5f ? -1.f : 1.f) * (0.4f + 0.5f * rng.uni());
				q.w = tip[i].w * 0.75f;
				q.hue = tip[i].hue + 0.05f;
				q.seg = -1;
				tip[ntip++] = q;
			}
	}
	/// One frame. `kick`: an onset came (every tip may branch).
	void grow(float dt, float speed, float warp, bool kick, int v) {
		t += dt;
		if (v != variant)
			seed(v);
		if (fading) {
			fadeLeft -= dt;
			if (fadeLeft <= 0.f)
				seed(v);
			return;
		}
		if (kick)
			branchAll(0.35f);
		const float step = dt * (0.04f + 0.5f * speed);
		for (int i = 0; i < ntip;) {
			Tip& q = tip[i];
			q.ang += rng.bi() * (0.15f + 1.2f * warp) * std::sqrt(dt * 60.f) * 0.3f;
			float nx = q.x + std::cos(q.ang) * step, ny = q.y + std::sin(q.ang) * step;
			q.run += step;
			q.dist += step;
			if (q.seg >= 0 && q.seg < nseg) {  // it lengthens
				Segment& g = seg[q.seg];
				g.x1 = nx;
				g.y1 = ny;
				const float dx = g.x1 - g.x0, dy = g.y1 - g.y0;
				if (dx * dx + dy * dy > kSeg * kSeg)
					q.seg = -1;
			}
			else if (nseg < kMaxSeg) {
				q.seg = nseg;
				seg[nseg++] = {q.x, q.y, nx, ny, q.w, q.hue, t, q.dist};
			}
			q.x = nx;
			q.y = ny;
			if (q.run > 0.12f && ntip < kMaxTips && rng.uni() < 0.04f) {
				q.run = 0.f;
				Tip b = q;
				b.ang += (rng.uni() < 0.5f ? -1.f : 1.f) * (0.5f + 0.4f * rng.uni());
				b.w = q.w * 0.7f;
				b.seg = -1;
				tip[ntip++] = b;
			}
			q.w = q.w > 0.6f ? q.w * (1.f - 0.02f * step * 30.f) : 0.6f;
			bool out = q.x < -aspect * 1.1f || q.x > aspect * 1.1f || q.y < -1.1f || q.y > 1.1f;
			if (out) {
				tip[i] = tip[--ntip];
				continue;
			}
			i++;
		}
		if (nseg >= kMaxSeg || ntip == 0) {
			fading = true;
			fadeLeft = 2.f;
		}
	}
};

/// The zoom of MANDEL: a cycle that dives toward one of four places and comes
/// back (float precision: e^-11 at the deepest). `phase` grows with time.
inline void mandelView(int variant, float phase, float zoomKnob, double& cx, double& cy, double& scale) {
	static const double px[4] = {-0.743643887, -0.10109636, -0.16070135, 0.001643721971153};
	static const double py[4] = {0.131825904, 0.95628651, 1.0375665, -0.822467633298876};
	int v = variant < 0 ? 0 : (variant > 3 ? 3 : variant);
	double f = phase - std::floor(phase);
	double tri = f < 0.5 ? f * 2.0 : (1.0 - f) * 2.0;  // in, then out
	double depth = 2.0 + 6.8 * zoomKnob;  // (lot mot5) not past what the card's floats hold (it was 9)
	cx = px[v];
	cy = py[v];
	scale = 1.6 * std::exp(-depth * tri);
}

/// (lot mot5) The size of the image computed, that follows the graphics card: the
/// sound and the screen of the machines come first. One size a scene (each has its
/// cost), in sixteenths; the image shown keeps its size, the pixels grow.
struct Quality {
	static constexpr float kBudgetMs = 6.5f;       // the card's time for one image (60 a second: 16.7)
	static constexpr double kMaxPixels = 2.1e6;    // 1920 x 1080 computed at most (a 4K screen shows it larger)
	int sixteenths[SC_COUNT];
	float slowFor = 0.f, fastFor = 0.f, ms = 0.f;
	Quality() {
		for (int& s : sixteenths)
			s = 16;
	}
	/// The card took `gpu` ms for an image of `scene` (< 0: it does not say; then only the frames do).
	void frame(int scene, float gpu, float dt) {
		if (scene < 0 || scene >= SC_COUNT || !(dt > 0.f) || dt > 1.f)
			return;  // a pause says nothing of the card
		const bool told = gpu >= 0.f;
		if (told)
			ms += (ms <= 0.f ? 1.f : 0.2f) * (gpu - ms);
		int& s = sixteenths[scene];
		if (told ? ms > kBudgetMs : dt > 1.f / 24.f) {
			fastFor = 0.f;
			slowFor += dt;
			if (slowFor >= (told && ms > 2.f * kBudgetMs ? 0.08f : 0.3f)) {
				slowFor = 0.f;
				int to = told ? static_cast<int>(std::floor(s * std::sqrt(0.85f * kBudgetMs / ms))) : s - 2;
				s = to < 5 ? 5 : (to >= s ? s - 1 : to);
				if (s < 5)
					s = 5;
				ms = 0.f;
			}
		}
		else {
			slowFor = 0.f;
			const float up = static_cast<float>((s + 1) * (s + 1)) / static_cast<float>(s * s);
			const bool room = told ? ms * up < 0.8f * kBudgetMs : dt < 1.f / 45.f;
			fastFor = room && s < 16 ? fastFor + dt : 0.f;
			if (fastFor >= 2.f) {
				fastFor = 0.f;
				s++;
				ms = 0.f;
			}
		}
	}
	/// The size computed for an image of w x h; `mode` QUALITY (0 AUTO, 1 FULL, 2 HALF, 3 LOW).
	void size(int scene, int mode, int w, int h, int& rw, int& rh) const {
		float k = mode == 1 ? 1.f : mode == 2 ? 0.5f : mode == 3 ? 0.35f : static_cast<float>(sixteenths[scene < 0 || scene >= SC_COUNT ? 0 : scene]) / 16.f;
		const double px = static_cast<double>(w) * h;
		if (px > kMaxPixels)
			k *= static_cast<float>(std::sqrt(kMaxPixels / px));
		rw = std::max(16, static_cast<int>(w * k + 0.5f));
		rh = std::max(16, static_cast<int>(h * k + 0.5f));
	}
};

/// (lot mot5) The note played, found in the sound itself when no machine is followed
/// (an autocorrelation over 45 Hz to 1 kHz): CHLADNI's figure.
struct PitchEar {
	float note = 0.f;
	bool on = false;
	int same = 0, last = 1000;
	/// `x`: `n` samples (2048) at `rate`.
	void hear(const float* x, int n, float rate) {
		static constexpr int kWin = 512, kLag = 266;
		float y[kWin + kLag];
		if (n < 2 * (kWin + kLag))
			return;
		const float* from = x + n - 2 * (kWin + kLag);
		for (int i = 0; i < kWin + kLag; i++)
			y[i] = 0.5f * (from[2 * i] + from[2 * i + 1]);
		const float r = rate * 0.5f;
		float e0 = 1e-9f;
		for (int i = 0; i < kWin; i++)
			e0 += y[i] * y[i];
		if (e0 < 1e-3f) {
			on = false;
			return;
		}
		float best = 0.f, c[kLag] = {};
		int at = 0;
		const int lo = std::max(8, static_cast<int>(r / 1000.f));
		float el = 1e-9f;
		for (int i = lo; i < lo + kWin; i++)
			el += y[i] * y[i];
		for (int l = lo; l < kLag; l++) {
			float s = 0.f;
			for (int i = 0; i < kWin; i++)
				s += y[i] * y[i + l];
			c[l] = s / std::sqrt(e0 * el);
			el += y[l + kWin] * y[l + kWin] - y[l] * y[l];
			if (el < 1e-9f)
				el = 1e-9f;
			if (c[l] > best) {
				best = c[l];
				at = l;
			}
		}
		if (best < 0.6f)
			return;
		for (int l = lo + 1; l < at; l++)  // the first top nearly as high: not an octave under
			if (c[l] > 0.92f * best && c[l] >= c[l - 1] && l + 1 < kLag && c[l] >= c[l + 1]) {
				at = l;
				break;
			}
		const int semi = static_cast<int>(std::lround(12.f * std::log2(r / static_cast<float>(at) / 261.6256f)));
		same = semi == last ? same + 1 : 0;
		last = semi;
		if (same >= 2) {
			note = static_cast<float>(semi);
			on = true;
		}
	}
};

/// The figure of CHLADNI for a note: one a semitone from C1, more lines as it climbs
/// (the frequencies of a plate go as n2 + m2: the pairs in that order), then again.
inline void chladniMode(float semitones, float& n, float& m) {
	static const uint8_t pair[][2] = {{2, 1}, {3, 1}, {3, 2}, {4, 1}, {4, 2}, {4, 3}, {5, 1}, {5, 2}, {5, 3}, {6, 1}, {6, 2}, {5, 4},
	                                  {6, 3}, {7, 1}, {6, 4}, {7, 2}, {7, 3}, {6, 5}, {7, 4}, {8, 1}, {8, 2}, {8, 3}, {7, 5}, {8, 4},
	                                  {9, 1}, {9, 2}, {7, 6}, {8, 5}, {9, 4}, {8, 6}, {10, 1}, {10, 3}, {9, 5}, {8, 7}, {10, 5}, {9, 7}};
	constexpr int count = static_cast<int>(sizeof(pair) / sizeof(pair[0]));
	int i = static_cast<int>(std::lround(semitones)) + 36;
	while (i < 0)
		i += 12;
	while (i >= count)
		i -= 12;
	n = pair[i][0];
	m = pair[i][1];
}

/// A corner of a line or a point, as the shaders take it: x, y in the image (-1..1),
/// t across the line (or the size of the point), the colour.
struct Vertex {
	float x, y, t, r, g, b, a;
};

/// (lot mot5) Everything the image needs at a frame. The view gives it the Look and the
/// ring; it moves the time and the scenes and says what to draw (Render.hpp).
struct Stage {
	static constexpr int kRing = 2048, kHistRows = 128;
	static constexpr int kVerts = 4 * (Mycelium::kMaxSeg + 200) + 1200;
	Look k;
	Mods mods;
	Pal pal;
	Spectrum spec;
	float left[kRing] = {}, right[kRing] = {}, mono[kRing] = {};
	Swarm swarm;
	Mycelium myc;
	Rng rng;
	PitchEar ear;
	Quality quality;
	Vertex vtx[kVerts];
	int quads = 0, points = 0;  // corners of the lines, then of the points after them
	int histRow = 0;            // the row of the history the spectrum of this frame goes to
	float histTime = 0.f;
	bool histNew = false;
	float T = 0.f, travel = 0.f, zoomPhase = 0.f, rot = 0.f, shakeX = 0.f, shakeY = 0.f, dt = 0.f;
	float aspect = 1.7778f;  // width over height
	float run = 0.f;  // the kick, falling slower: the strength of what it sends across the image
	float kick = 0.f, snare = 0.f, hat = 0.f, build = 0.f, drop = 0.f, bass = 0.f, mid = 0.f, high = 0.f;
	float kickT = 9.f, snareT = 9.f, dropT = 9.f;
	int kickN = 0, snareN = 0, hatN = 0;
	uint32_t seenKicks = 0, seenSnares = 0, seenHats = 0, seenDrops = 0, seenHits = 0;
	float mode[4] = {3.f, 2.f, 3.f, 2.f}, modeMix = 1.f;
	bool first = true, frozen = false;
	// The change of scene.
	int scene = -1, variant = 0;
	bool cut = false;      // this frame: the image shown leaves (the drawer takes it)
	bool fresh = true;     // this frame: the scene starts (its liquids too)
	float mix = 1.f, mixTime = 1.f;
	int how = 0;
	// What the pads put over it.
	float flash = 0.f, invert = 0.f, noir = 0.f;
	// (lot 12) The pictures: the list (the view's, nullptr: none), the one shown, the one that leaves.
	const Pictures* book = nullptr;
	PicturePtr picNow, picWas;
	float picMix = 1.f;
	// (lot 12) Two scenes at once: B (-1 none), how much of it now.
	int sceneB = -1, variantB = 0;
	bool freshB = false;
	float ab = 0.f;
	bool usesPicture() const { return scene == SC_IMAGE || sceneB == SC_IMAGE || mods.loop[L_IMAGE] > 0.f || mods.loop[L_IMGWARP] > 0.f || k.v[P_PICTINT] > 0.f || k.v[P_PICPAL] > 0.f; }

	/// `dtReal`: seconds since the last frame; `rate` the ring's samples a second; `asp` width / height.
	void advance(const Look& look, const ScopeRing& ring, float rate, float dtReal, float asp) {
		k = look;
		aspect = asp > 0.1f ? asp : 1.f;
		dt = first ? 1.f / 60.f : clampTo(dtReal, 0.f, 0.1f);
		dtFree = dt;
		if (first) {
			seenKicks = k.kicks;
			seenSnares = k.snares;
			seenHats = k.hats;
			seenDrops = k.drops;
			seenHits = k.linkHits;
		}
		frozen = k.ev[EV_FREEZE] > 0.3f && !first;
		if (frozen)
			dt = 0.f;
		mods = computeMods(k);
		{
			const int b = static_cast<int>(std::lround(k.v[P_SCENEB])) - 1, vb = static_cast<int>(std::lround(k.v[P_VARIANTB])) & 3;
			freshB = b >= 0 && (b != sceneB || vb != variantB);
			sceneB = b < SC_COUNT ? b : -1;
			variantB = vb;
		}
		scenePicture();
		pal = paletteOf(k, mods.hue, picNow.get());
		const float re = mods.react, soft = std::min(1.2f, re);
		kick = clampTo(mods.strike * re, 0.f, 1.4f);
		snare = clampTo(k.snare * re, 0.f, 1.4f);
		hat = clampTo(k.hat * re, 0.f, 1.4f);
		drop = clampTo(k.drop * re, 0.f, 1.4f);
		build = clamp01(k.build * soft);
		bass = clamp01((k.band[B_SUB] + k.band[B_GRAVE]) * 1.1f * soft);
		mid = clamp01(k.band[B_MEDIUM] * 1.6f * soft);
		high = clamp01(k.band[B_AIGU] * 1.6f * soft);
		const bool hitK = k.linkOn && k.v[P_FOLLOWAMT] > 0.05f ? k.linkHits != seenHits : k.kicks != seenKicks;  // (corr3) one of the two, not both
		const bool hitS = k.snares != seenSnares, hitH = k.hats != seenHats, hitD = k.drops != seenDrops;
		kickT = hitK ? 0.f : std::min(9.f, kickT + dt);
		run = std::max(run * std::exp(-dt * 2.8f), kick);
		snareT = hitS ? 0.f : std::min(9.f, snareT + dt);
		dropT = hitD && re > 0.05f ? 0.f : std::min(9.f, dropT + dt);
		kickN = (kickN + (hitK ? 1 : 0)) & 1023;
		snareN = (snareN + (hitS ? 1 : 0)) & 1023;
		hatN = (hatN + (hitH ? 1 : 0)) & 1023;
		seenKicks = k.kicks;
		seenSnares = k.snares;
		seenHats = k.hats;
		seenDrops = k.drops;
		seenHits = k.linkHits;

		change(static_cast<int>(std::lround(k.v[P_SCENE])), static_cast<int>(std::lround(k.v[P_VARIANT])));
		fadeAB();

		T += dt * (0.15f + 1.6f * mods.speed);
		travel += dt * (0.2f + 1.7f * mods.speed) * (1.f + 1.1f * kick + 1.2f * build);
		zoomPhase += dt * (0.008f + 0.04f * mods.speed);
		rot += dt * k.v[P_ROTATE] * 1.5f;
		rot -= 6.2831853f * std::floor(rot / 6.2831853f);
		const float sh = mods.shake * 0.05f + 0.006f * build * build;
		shakeX = sh * rng.bi();
		shakeY = sh * rng.bi();

		ring.read(left, right, kRing);
		for (int i = 0; i < kRing; i++)
			mono[i] = 0.5f * (left[i] + right[i]);
		spec.compute(mono + kRing - Spectrum::kN, rate, dt > 0.f ? dt : 1.f / 60.f);
		histTime += dt;
		histNew = histTime >= 1.f / 40.f || first;
		if (histNew) {
			histTime = histTime > 0.2f ? 0.f : std::max(0.f, histTime - 1.f / 40.f);
			histRow = (histRow + 1) % kHistRows;
		}
		if (scene == SC_CHLADNI || sceneB == SC_CHLADNI)
			figure(rate);
		events();
		if (dt > 0.f || first) {
			swarm.aspect = myc.aspect = aspect;
			if (scene == SC_LUCIOLE || sceneB == SC_LUCIOLE) {
				const int va = scene == SC_LUCIOLE ? variant : variantB;
				if (hitK)
					swarm.burst(0, mods.energy, va);
				if (hitS)
					swarm.burst(1, mods.energy, va);
				if (hitH)
					swarm.burst(2, mods.energy, va);
				if (hitD)
					swarm.burst(3, mods.energy, va);
				swarm.update(dt, mods.speed, k.v[P_FLOW] + mods.warp * 0.5f, mods.energy, va);
			}
			if (scene == SC_MYCEL || sceneB == SC_MYCEL)
				myc.grow(dt, mods.speed, mods.warp, hitK, scene == SC_MYCEL ? variant : variantB);
		}
		vertices();
		first = false;
	}
	/// (lot 12) The drawer, between the two scenes: this is B now; then A again.
	void turnTo(bool b) {
		std::swap(scene, sceneB);
		std::swap(variant, variantB);
		if (b)
			vertices();
	}

private:
	/// What the processor draws of the scene.
	void vertices() {
		quads = points = 0;
		if (scene == SC_LUCIOLE)
			drawSwarm();
		else if (scene == SC_MYCEL)
			drawMycelium();
		else if (scene == SC_SCOPE)
			drawScope();
	}
	/// (lot 12) From A to B: the hand's place; what moves it pushes it to the other side.
	void fadeAB() {
		const float x = clamp01(k.v[P_AB]);
		float m = 0.f, soft = 0.012f;
		const int64_t bar = static_cast<int64_t>(std::floor(k.barNumber));
		switch (static_cast<int>(std::lround(k.v[P_ABMOVE]))) {
			case AM_BEAT: m = k.running && (static_cast<int64_t>(std::floor(k.beat)) & 1) ? 1.f : 0.f; break;
			case AM_BAR: m = k.running && (bar & 1) ? 1.f : 0.f; soft = 0.05f; break;
			case AM_BARS4: m = k.running && (bar >> 2 & 1) ? 1.f : 0.f; soft = 0.25f; break;
			case AM_SLOW: m = k.running ? 0.5f - 0.5f * static_cast<float>(std::cos(6.283185307 * (static_cast<double>(bar % 8) + k.barPhase) / 8.0)) : 0.f; soft = 0.05f; break;
			case AM_KICK: m = clamp01(run); break;
			case AM_SNARE: m = clamp01(snare); break;
			case AM_BASS: m = bass; soft = 0.03f; break;
			case AM_RISE: m = build; soft = 0.05f; break;
			default: break;
		}
		const float to = x + (1.f - 2.f * x) * m;
		ab = first || freshB ? to : ab + (to - ab) * (1.f - std::exp(-dt / soft));
	}
	/// (lot 12) The picture asked for; one that is not read yet, or cannot be: the one before stays.
	void scenePicture() {
		if (!usesPicture() && static_cast<int>(std::lround(k.v[P_SCENE])) != SC_IMAGE) {  // `scene` is still the one before
			picNow.reset();
			picWas.reset();
			return;
		}
		const int n = book ? book->count() : 0;
		PicturePtr want = n > 0 ? book->get(((k.picture % n) + n) % n) : nullptr;
		if (!want)
			want = picNow && (n > 0 || picNow == pictures::own()) ? picNow : pictures::own();
		const float f = k.v[P_PICFADE], time = f * f * 4.f;
		if (want != picNow) {
			picWas = picNow;
			picNow = want;
			picMix = picWas && time > 0.01f ? 0.f : 1.f;
		}
		else if (picMix < 1.f)
			picMix = std::min(1.f, picMix + dt / std::max(0.01f, time));
		if (picMix >= 1.f)
			picWas.reset();
	}
	void change(int sc, int va) {
		sc = sc < 0 ? 0 : (sc >= SC_COUNT ? SC_COUNT - 1 : sc);
		va = va < 0 ? 0 : (va > 3 ? 3 : va);
		cut = fresh = false;
		if (sc != scene || va != variant) {
			const bool other = sc != scene;
			const float f = k.v[P_FADE];
			mixTime = f * f * 6.f * (other ? 1.f : 0.5f);
			if (scene >= 0 && mixTime > 0.02f) {
				cut = true;
				mix = 0.f;
				how = static_cast<int>(std::lround(k.v[P_TRANSIT]));
				if (how >= TR_RANDOM)
					how = static_cast<int>(rng.next() % TR_RANDOM);
			}
			else
				mix = 1.f;
			scene = sc;
			variant = va;
			fresh = true;
			quality.ms = quality.slowFor = quality.fastFor = 0.f;
		}
		else if (mix < 1.f)
			mix = std::min(1.f, mix + dt / std::max(0.02f, mixTime));
	}
	void figure(float rate) {
		float note = ear.note;
		if (k.linkOn && k.noteOn)
			ear.note = note = k.note;
		else if (!k.linkOn) {
			ear.hear(mono, kRing, rate);
			note = ear.note;
		}
		float n, m;
		chladniMode(note, n, m);
		if (n != mode[2] || m != mode[3]) {
			if (modeMix > 0.5f) {
				mode[0] = mode[2];
				mode[1] = mode[3];
			}
			mode[2] = n;
			mode[3] = m;
			modeMix = 0.f;
		}
		else
			modeMix = std::min(1.f, modeMix + dt / 0.22f);
	}
	float dtFree = 0.f;       // (corr3) the frame's time, FREEZE or not
	double strobeBeat = 0.0;  // STROBE's own beats while the rack is stopped
	void events() {
		const float* ev = k.ev;
		invert = ev[EV_INVERT] > 0.01f ? ev[EV_INVERT] : 0.f;
		noir = ev[EV_NOIR] > 0.01f ? clamp01(ev[EV_NOIR]) : 0.f;
		float strobe = 0.f;
		if (ev[EV_STROBE] > 0.01f) {
			int d = static_cast<int>(std::lround(k.v[P_STROBEDIV]));
			if (!k.running)
				strobeBeat += dtFree * k.bpm / 60.f;
			const double ph = (k.running ? k.barBeat : strobeBeat) / kStrobeBeats[d < 0 ? 0 : (d > 4 ? 4 : d)];
			strobe = (ph - std::floor(ph)) < 0.18 ? ev[EV_STROBE] : 0.f;
		}
		else
			strobeBeat = 0.0;
		flash = clamp01(std::max(ev[EV_FLASH], strobe) + 0.5f * drop * drop * mods.energy);
	}
	/// One corner; x in -aspect..aspect, y in -1..1.
	void put(float x, float y, float t, const float c[3], float a) {
		if (quads + points >= kVerts)
			return;
		vtx[quads + points] = {(x + 2.f * shakeX) / aspect, y + 2.f * shakeY, t, c[0], c[1], c[2], a};
	}
	void point(float x, float y, float size, const float c[3], float a) {
		if (quads + points < kVerts) {
			put(x, y, size, c, a);
			points++;
		}
	}
	/// A line of half width w0 .. w1 (before the points).
	void line(float x0, float y0, float x1, float y1, float w0, float w1, const float c0[3], const float c1[3], float a0, float a1) {
		if (points > 0 || quads + 4 > kVerts)
			return;
		float dx = x1 - x0, dy = y1 - y0, l = std::sqrt(dx * dx + dy * dy);
		if (l < 1e-5f) {
			dx = 1.f;
			dy = 0.f;
			l = 1.f;
		}
		const float nx = -dy / l, ny = dx / l;
		const float ex = dx / l, ey = dy / l;  // a little longer: no hole at the joints
		put(x0 + nx * w0 - ex * w0 * 0.3f, y0 + ny * w0 - ey * w0 * 0.3f, 1.f, c0, a0);
		quads++;
		put(x0 - nx * w0 - ex * w0 * 0.3f, y0 - ny * w0 - ey * w0 * 0.3f, -1.f, c0, a0);
		quads++;
		put(x1 - nx * w1 + ex * w1 * 0.3f, y1 - ny * w1 + ey * w1 * 0.3f, -1.f, c1, a1);
		quads++;
		put(x1 + nx * w1 + ex * w1 * 0.3f, y1 + ny * w1 + ey * w1 * 0.3f, 1.f, c1, a1);
		quads++;
	}
	void drawSwarm() {
		const float z = 0.75f + 0.6f * mods.zoom;
		for (int i = 0; i < swarm.n; i++) {
			const Particle& q = swarm.p[i];
			const bool amb = q.life > 1.5f;
			const float g = swarm.glow(i), far = amb ? 0.5f + 0.5f * (q.life - 2.f) : 1.f;
			float c[3];
			palColor(pal, q.hue, c);
			for (float& x : c)
				x = 0.12f + x;
			point(q.x * z, q.y * z, q.size * (amb ? 3.2f * far * (1.f + 1.1f * kick) : 2.6f), c, g * (amb ? 0.8f + 0.8f * kick + 1.2f * hat : 0.9f));
		}
	}
	void drawMycelium() {
		const float fade = myc.fading ? clamp01(myc.fadeLeft / 2.f) : 1.f, z = 0.8f + 0.5f * mods.zoom;
		for (int i = 0; i < myc.nseg; i++) {
			const Segment& s = myc.seg[i];
			const float age = myc.t - s.born;
			// The signal: from the roots outward at the kick, back at the snare.
			const float w = s.dist - kickT * 2.6f, sg = std::exp(-w * w * 45.f) * run;
			const float young = std::exp(-age * 0.9f);
			float c[3], d[3];
			palColor(pal, s.hue + s.dist * 0.10f, c);
			palColor(pal, s.hue + 0.45f, d);
			const float wd = (0.0022f + 0.0030f * s.w) * (1.f + 0.8f * sg), flick = snare * ((i * 7 + snareN * 13) % 17 == 0 ? 2.2f : 0.f);
			for (int j = 0; j < 3; j++)
				c[j] = c[j] * (0.22f + 0.10f * s.w + 0.7f * young + 0.35f * mid + 2.6f * sg) + d[j] * (0.10f * bass + flick);
			line(s.x0 * z, s.y0 * z, s.x1 * z, s.y1 * z, wd * 1.6f, wd * 1.6f, c, c, fade, fade);
		}
		const float px = 9.f + 9.f * kick;
		for (int i = 0; i < myc.ntip; i++) {  // the tips glow
			float c[3];
			palColor(pal, myc.tip[i].hue + 0.35f, c);
			for (float& x : c)
				x += 0.15f;
			point(myc.tip[i].x * z, myc.tip[i].y * z, px * (1.f + (((i + hatN) % 3) == 0 ? 1.4f * hat : 0.f)), c, fade * (0.8f + 1.2f * hat));
		}
	}
	/// The beam: 1 left against right (turned a quarter: a mono sound stands up), 2 the sound
	/// against itself a moment before, 3 around a circle, 4 three traces.
	void drawScope() {
		static constexpr int kN = 1100;
		float peak = 0.02f, side = 0.f;
		for (int i = kRing - kN; i < kRing; i++) {
			peak = std::max(peak, std::max(std::fabs(left[i]), std::fabs(right[i])));
			side = std::max(side, std::fabs(left[i] - right[i]) * 0.5f);
		}
		sideGain += (side > sideGain ? 0.5f : 0.03f) * (side - sideGain);
		scopeGain += (peak > scopeGain ? 0.5f : 0.03f) * (peak - scopeGain);
		const float g = (0.55f + 0.55f * mods.zoom) / std::max(0.05f, scopeGain), cs = std::cos(T * 0.15f), sn = std::sin(T * 0.15f);
		const int from = trigger(kRing - kN - 60);
		const int rows = variant == 3 ? 3 : 1, n = variant == 3 ? 520 : kN - 60;
		for (int row = 0; row < rows; row++) {
			float px = 0.f, py = 0.f, pc[3] = {}, pa = 0.f;
			for (int i = 0; i < n; i++) {
				const float l = left[from + i], r = right[from + i], u = static_cast<float>(i) / n;
				float x = 0.f, y = 0.f;
				if (variant == 0) {
					const float m = (l + r) * 0.5f, s = (l - r) * 0.5f, tw = 0.35f * mods.warp;
					x = g * (s * std::min(8.f, std::max(1.9f, 0.9f * scopeGain / std::max(0.01f, sideGain))) + tw * mono[from + i - 9]);
					y = g * m * 0.9f;
				}
				else if (variant == 1) {
					x = g * mono[from + i] * 0.9f;
					y = g * mono[from + i - 22 - static_cast<int>(30.f * mods.warp)] * 0.9f;
					const float xx = x * cs - y * sn;
					y = x * sn + y * cs;
					x = xx;
				}
				else if (variant == 2) {
					const float a = 6.2831853f * u, w = std::min(1.f, 12.f * std::min(u, 1.f - u)), rad = 0.48f + 0.10f * bass + 0.42f * g * mono[from + i] * w;
					x = rad * std::cos(a + T * 0.2f);
					y = rad * std::sin(a + T * 0.2f);
				}
				else {
					x = (2.f * u - 1.f) * aspect;
					const float w = row == 0 ? mono[from + i] : row == 1 ? left[from + i] - right[from + i] : slowed(from + i);
					y = 0.52f * static_cast<float>(row - 1) + 0.42f * g * w;
				}
				float c[3];
				palColor(pal, 0.1f + 0.35f * u + 0.27f * row + T * 0.03f, c);
				const float len = std::sqrt((x - px) * (x - px) + (y - py) * (y - py));
				const float a = (0.10f + 0.030f / (0.012f + len)) * (0.6f + 0.6f * kick + 0.5f * (1.f - u)) * (snare > 0.05f && (i / 40) % 2 ? 1.f + 1.6f * snare : 1.f);
				for (float& q : c)
					q = q * 0.9f + 0.10f + (i % 97 == (hatN * 31) % 97 ? 1.5f * hat : 0.f);
				const float w = 0.011f + 0.012f * kick;
				if (i > 0 && quads + 4 <= kVerts)
					line(px, py, x, y, w, w, pc, c, pa, a);
				px = x;
				py = y;
				pc[0] = c[0];
				pc[1] = c[1];
				pc[2] = c[2];
				pa = a;
			}
		}
	}
	float sideGain = 0.2f;  // SCOPE 1: a narrow mix opens too
	float scopeGain = 0.3f;
	/// The first rise through zero from `at - 400`: the trace stands still.
	int trigger(int at) const {
		int from = at - 400 < 60 ? 60 : at - 400;
		for (int i = from; i < at; i++)
			if (mono[i - 1] < 0.f && mono[i] >= 0.f)
				return i;
		return from;
	}
	float slowed(int i) const { return (mono[i] + mono[i - 6] + mono[i - 12] + mono[i - 18] + mono[i - 24] + mono[i - 30]) / 4.f; }
};

}  // namespace luciole
