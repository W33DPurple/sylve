#pragma once
// (lot 0312, nappes) WAVE TERRAIN — CANOPEE's 34th engine (the last place of
// its list, so POLLEN's and SOURCE's too), of the house: wave terrain
// synthesis. A surface z = f(x, y) is read along an orbit that turns once a
// period of the note: the height under the orbit is the wave. A small orbit
// reads a gentle slope (near a sine), a wide one crosses hills and valleys
// (rich); the orbit moving over the surface (ROTATE, DRIFT, CHAOS, the
// envelope on SIZE) is the timbre moving by itself: pads that breathe,
// textures that churn. No machine of the trade is copied: the method is
// Rich Gold's (Bischoff, Gold and Horton, "Music for an interactive network of
// microcomputers", Computer Music Journal 2(3), 1978), Mitsuhashi's ("Audio
// signal synthesis by functions of two variables", JAES 30(10), 1982) and
// Borgonovo and Haus's ("Sound synthesis by means of two-variable functions",
// CMJ 10(3), 1986); C. Roads, The Computer Music Tutorial (1996), wave terrain
// synthesis. The six surfaces, the orbits and every range here are the
// house's (est.): buildef/WAVE_TERRAIN.md. Pure C++17, no Rack header.
//
//   ORBIT    ELLIPSE (RATIO: a circle .. a thin ellipse), LISSAJOU (RATIO: the
//            figure 1:1 .. 3:5), CHAOS (a logistic map moves the orbit at each
//            period: CHAOS from period two, an octave under, to full chaos)
//   SIZE     the orbit's radius (the envelope ENV SIZE opens it at each note,
//            SIZE DEC closes it again; the pressure of a pad opens its note)
//   CENTER   where on the surface (X, Y; Shift + strip moves X and it stays)
//   ROTATE   the surface turning under the orbit (0 .. 4 Hz): the sweep
//   TERRAIN  SINES > RIPPLE > SADDLE > PEAKS > DUNES > HYPER, morphed
//   WARP     how many hills (1 .. 4 times), FOLD the height folded back
//   SPREAD   the right channel's orbit turned a quarter turn at most: stereo
// Each voice keeps its loudness whatever the orbit (its wave measured each
// period, the gain set for the next one: no ripple), so SIZE and TERRAIN are
// the timbre, not the level. Above 1.5 kHz the orbit shrinks (the aliasing).
// GEN (Host::drawOwn): a surface and an orbit drawn for the style's role.
#include "OwnPoly.hpp"

namespace terrain {

using ownpoly::clamp01;
using ownpoly::clampf;
using ownpoly::sin01;

enum Param {
	P_ORBIT, P_SIZE, P_RATIO, P_ROTATE, P_CENTERX, P_CENTERY, P_CHAOS, P_DRIFT,
	P_TERRAIN, P_WARP, P_FOLD, P_ENVSIZE, P_SIZEDEC, P_PRESS, P_SPREAD,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_CUTOFF, P_RESO, P_TUNE, P_LEVEL,
	P_COUNT
};
enum Orbit { O_ELLIPSE, O_LISSAJOUS, O_CHAOS, O_COUNT };
constexpr int kTerrains = 6;
constexpr const char* kTerrainNames[kTerrains] = {"SINES", "RIPPLE", "SADDLE", "PEAKS", "DUNES", "HYPER"};
/// LISSAJOU's figures (x turns, y turns a period), RATIO 0 .. 1.
constexpr int kFigures = 8;
constexpr int kFigX[kFigures] = {1, 1, 2, 2, 3, 1, 3, 3};
constexpr int kFigY[kFigures] = {1, 2, 1, 3, 2, 3, 4, 5};
constexpr int kVoices = 8;

/// The height of surface `t` at (x, y), about -1 .. 1; `k` its hills (1 .. 4).
/// Each has a slope in x (a fundamental under every orbit, even one centred).
inline float field(int t, float x, float y, float k) {
	switch (t) {
		case 0:  // SINES: sin(pi k x) cos(pi k y), the egg box
			return sin01(0.5f * k * x) * sin01(0.5f * k * y + 0.25f);
		case 1: {  // RIPPLE: rings from the middle, fading out
			float r2 = x * x + y * y;
			return sin01(0.35f * k * r2 + 0.2f * x) / (1.f + 0.5f * r2);
		}
		case 2: {  // SADDLE: Re((x + iy)^3) (Mitsuhashi's polynomials), on a slope
			float a = 0.35f * k;
			return ownpoly::fastTanh(0.8f * x + a * (x * x * x - 3.f * x * y * y));
		}
		case 3: {  // PEAKS: two hills, two hollows
			float s = 3.f * k, z = 0.f;
			const float px[4] = {0.6f, -0.6f, 0.6f, -0.6f}, py[4] = {0.6f, 0.6f, -0.6f, -0.6f}, sg[4] = {1.f, -1.f, -1.f, 1.f};
			for (int i = 0; i < 4; i++) {
				float dx = x - px[i], dy = y - py[i];
				z += sg[i] / (1.f + s * (dx * dx + dy * dy));
			}
			return clampf(0.9f * z + 0.3f * x, -1.2f, 1.2f);
		}
		case 4:  // DUNES: ridges bent by a slower wave
			return sin01(0.5f * k * x + 0.3f * sin01(0.25f * k * y));
		default:  // HYPER: sin(pi k x y), the hyperbolic ridges
			return sin01(0.5f * k * x * y + 0.2f * x);
	}
}

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr const char* kOrbitSteps = "ELLIPSE|LISSAJOU|CHAOS";
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Orbit", 0.f, 2.f, 0.f, true, core::DEV_SWITCH, kOrbitSteps},
		{"Size", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"Ratio", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"Rotate", 0.f, 1.f, 0.3f, false, core::DEV_DIAL, nullptr},
		{"Center X", -1.f, 1.f, 0.35f, false, core::DEV_BIPOLAR, nullptr},
		{"Center Y", -1.f, 1.f, 0.1f, false, core::DEV_BIPOLAR, nullptr},
		{"Chaos", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Drift", 0.f, 1.f, 0.25f, false, core::DEV_PERCENT, nullptr},
		{"Terrain", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"Warp", 0.f, 1.f, 0.3f, false, core::DEV_DIAL, nullptr},
		{"Fold", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Env Size", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Size Dec", 0.f, 1.f, 0.55f, false, core::DEV_DIAL, nullptr},
		{"Press", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Spread", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Attack", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.85f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Cutoff", 0.f, 1.f, 0.85f, false, core::DEV_DIAL, nullptr},
		{"Reso", 0.f, 1.f, 0.1f, false, core::DEV_DIAL, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 3;
	static constexpr const char* kPageNames[kPages] = {"ORBIT", "TERRAIN", "AMP"};
	static constexpr int kPageParams[kPages][8] = {
		{P_ORBIT, P_SIZE, P_RATIO, P_ROTATE, P_CENTERX, P_CENTERY, P_CHAOS, P_DRIFT},
		{P_TERRAIN, P_WARP, P_FOLD, P_ENVSIZE, P_SIZEDEC, P_PRESS, P_SPREAD, -1},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_CUTOFF, P_RESO, P_TUNE, P_LEVEL},
	};
	static constexpr int kFirst[8] = {P_ORBIT, P_SIZE, P_TERRAIN, P_ROTATE, P_WARP, P_FOLD, P_CHAOS, P_DRIFT};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "SIZE small = round  TERRAIN the surface  ROTATE sweeps it";
	static constexpr const char* kPressWhat = "each key: its orbit wider (PRESS)";
	static constexpr bool kPerVoice = true;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Terrain Pad", {{P_SIZE, 0.45f}, {P_ROTATE, 0.35f}, {P_DRIFT, 0.4f}, {P_ATTACK, 0.55f}, {P_RELEASE, 0.7f}}},
		{"Chaos Garden", {{P_ORBIT, 2.f}, {P_CHAOS, 0.55f}, {P_TERRAIN, 0.2f}, {P_SIZE, 0.5f}, {P_ATTACK, 0.4f}, {P_RELEASE, 0.65f}, {P_DRIFT, 0.3f}}},
		{"Saddle Lead", {{P_TERRAIN, 0.4f}, {P_SIZE, 0.6f}, {P_ENVSIZE, 0.5f}, {P_ATTACK, 0.05f}, {P_SUSTAIN, 0.8f}, {P_RELEASE, 0.4f}, {P_ROTATE, 0.15f}, {P_DRIFT, 0.f}}},
		{"Round Bass", {{P_SIZE, 0.22f}, {P_ENVSIZE, 0.45f}, {P_SIZEDEC, 0.35f}, {P_ROTATE, 0.f}, {P_DRIFT, 0.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.45f}, {P_SUSTAIN, 0.7f}, {P_RELEASE, 0.3f}, {P_CUTOFF, 0.6f}, {P_SPREAD, 0.1f}}},
		{"Lissajous Bell", {{P_ORBIT, 1.f}, {P_RATIO, 0.45f}, {P_TERRAIN, 1.f}, {P_SIZE, 0.35f}, {P_ENVSIZE, 0.8f}, {P_SIZEDEC, 0.35f}, {P_ATTACK, 0.f}, {P_DECAY, 0.55f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.55f}, {P_DRIFT, 0.f}}},
		{"Dune Pluck", {{P_TERRAIN, 0.8f}, {P_SIZE, 0.3f}, {P_ENVSIZE, 0.7f}, {P_SIZEDEC, 0.25f}, {P_ATTACK, 0.f}, {P_DECAY, 0.4f}, {P_SUSTAIN, 0.1f}, {P_RELEASE, 0.35f}, {P_DRIFT, 0.f}}},
		{"Peak Drift", {{P_TERRAIN, 0.6f}, {P_SIZE, 0.5f}, {P_ROTATE, 0.2f}, {P_DRIFT, 0.7f}, {P_CHAOS, 0.1f}, {P_ATTACK, 0.6f}, {P_RELEASE, 0.75f}}},
		{"Fold Storm", {{P_ORBIT, 2.f}, {P_CHAOS, 0.95f}, {P_FOLD, 0.7f}, {P_TERRAIN, 1.f}, {P_ROTATE, 0.7f}, {P_SIZE, 0.6f}, {P_ATTACK, 0.3f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	struct Voice {
		int key = -1;
		float vel = 1.f, hz = 261.6f, press = 0.f;
		ownpoly::Adsr env;
		float senv = 0.f;  // the size envelope, 1 at the note .. 0
		float ph = 0.f;    // the orbit's turn, 0..1
		// The chaos: the logistic maps (CHAOS) or the jitter, and the offsets they
		// give, from the last period's (o0) to this one's (o1) along the turn.
		float lx = 0.37f, ly = 0.61f;
		float o0x = 0.f, o0y = 0.f, o0r = 1.f, o1x = 0.f, o1y = 0.f, o1r = 1.f;
		// The level each period: the sum of squares, the samples, the gain.
		float acc = 0.f, accN = 0.f, gain = 1.f, gainTo = 1.f;
		float dcL = 0.f, dcR = 0.f;
	} voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	ownpoly::Rng rng;
	// (lot1512 son, 10) VEL / ENV of CANOPEE's MOD voice by voice on SIZE (the orbit) and LEVEL
	ownpoly::VoiceMod vm;
	static bool voiceParam(int p) { return p == P_SIZE || p == P_LEVEL; }
	// (parnote)
	static bool noteParam(int p) { return p >= ownpoly::VP_PITCH || p == P_TUNE || p == P_CENTERX || p == P_CENTERY || p == P_WARP || p == P_RATIO || p == P_ENVSIZE; }
	bool vmOn = false;
	int slowCount = 0;
	float bendSemi = 0.f, stripX = 0.f;
	float rotPh = 0.f, d1 = 0.f, d2 = 0.3f;
	float cL = 1.f, sL = 0.f, cR = 1.f, sR = 0.f;  // the surface's turn, left and right
	float aC = 0.f, dC = 0.f, sus = 0.f, rC = 0.f, senvC = 0.f, dcC = 0.f;
	float cx = 0.f, cy = 0.f, size = 0.5f, ratio = 0.f, chaos = 0.f, tpos = 0.f, k = 2.f, fold = 0.f, envSize = 0.f, pressAmt = 0.f;
	int orbit = 0;
	ownpoly::Svf fl, fr;
	float fg = 0.5f, fk = 1.f, outGain = 1.f;

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
	}
	void setSampleRate(float rate) { sr = rate > 1000.f ? rate : 48000.f; }
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	static float rotateHz(float x) { return x < 0.01f ? 0.f : 0.02f * std::pow(200.f, clamp01(x)); }
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	float hzOf(int key, int i) const {
		float semi = static_cast<float>(key - 60) + bendSemi + v[P_TUNE];
		if (vm.noteMask)  // (parnote)
			semi += vm.semis(i, P_TUNE);
		return 261.6256f * ownpoly::fastExp2(semi / 12.f);
	}
	// (parnote) What a voice adds to the orbit: SIZE, the centre, WARP, RATIO, ENV SIZE; gliding (no steps).
	enum { NS_SIZE, NS_X, NS_Y, NS_WARP, NS_RATIO, NS_ENV, kNs };
	float nsTo[kVoices][kNs] = {}, nsNow[kVoices][kNs] = {};
	void voiceMods(int i, bool jump) {
		static constexpr int kP[kNs] = {P_SIZE, P_CENTERX, P_CENTERY, P_WARP, P_RATIO, P_ENVSIZE};
		for (int n = 0; n < kNs; n++) {
			nsTo[i][n] = vm.offset(i, kP[n]);
			if (jump)
				nsNow[i][n] = nsTo[i][n];
		}
	}

	void noteOn(int key, int velocity) {
		int i = alloc.take(key, [this](int x) { return voice[x].env.stage == ownpoly::Adsr::OFF; });
		Voice& vo = voice[i];
		const bool sounding = vo.env.stage != ownpoly::Adsr::OFF;
		vm.start(i, velocity, sounding);  // (lot1512 son, 10)
		if (vm.noteMask)
			voiceMods(i, !sounding);  // (parnote)
		if (vo.env.stage == ownpoly::Adsr::OFF) {
			vo.press = 0.f;
			vo.ph = 0.f;
			vo.gain = vo.gainTo;
			vo.acc = vo.accN = 0.f;
		}
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.hz = hzOf(key, i);
		vo.senv = 1.f;
		vo.env.on();
	}
	void noteOff(int key) {
		uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i))
				voice[i].env.off();
	}
	void allOff() {
		for (int i = 0; i < kVoices; i++)
			if (alloc.held[i]) {
				alloc.held[i] = false;
				voice[i].env.off();
			}
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	/// Shift + strip: the centre moved left .. right, and it stays.
	void strip(bool, float x) {
		if (x >= 0.f)
			stripX = 1.2f * (clamp01(x) - 0.5f);
	}

	void slow() {
		const float dt = 16.f / sr;
		aC = ownpoly::coef(seconds(v[P_ATTACK]) * 0.6f, sr);
		dC = ownpoly::coef(seconds(v[P_DECAY]), sr);
		sus = clamp01(v[P_SUSTAIN]);
		rC = ownpoly::coef(seconds(v[P_RELEASE]), sr);
		senvC = std::exp(-1.f / (0.6f * seconds(v[P_SIZEDEC]) * sr));
		dcC = 1.f - std::exp(-6.2831853f * 12.f / sr);
		float hz = 40.f * std::pow(500.f, clamp01(v[P_CUTOFF]));
		fg = ownpoly::prewarp(hz, sr);
		fk = 2.f - 1.85f * clamp01(v[P_RESO]);
		outGain = 2.1f * clamp01(v[P_LEVEL]);
		rotPh += rotateHz(v[P_ROTATE]) * dt;
		rotPh -= std::floor(rotPh);
		d1 += 0.071f * dt;
		d2 += 0.053f * dt;
		d1 -= std::floor(d1);
		d2 -= std::floor(d2);
		const float drift = 0.35f * clamp01(v[P_DRIFT]);
		cx = 0.6f * clampf(v[P_CENTERX], -1.f, 1.f) + stripX + drift * sin01(d1);
		cy = 0.6f * clampf(v[P_CENTERY], -1.f, 1.f) + drift * sin01(d2 + 0.25f);
		float spread = 0.25f * clamp01(v[P_SPREAD]);
		cL = sin01(rotPh + 0.25f);
		sL = sin01(rotPh);
		cR = sin01(rotPh + spread + 0.25f);
		sR = sin01(rotPh + spread);
		orbit = iv(P_ORBIT);
		size = clamp01(v[P_SIZE]);
		ratio = clamp01(v[P_RATIO]);
		chaos = clamp01(v[P_CHAOS]);
		tpos = clamp01(v[P_TERRAIN]) * static_cast<float>(kTerrains - 1);
		k = 1.f + 3.f * clamp01(v[P_WARP]);
		fold = clamp01(v[P_FOLD]);
		envSize = clamp01(v[P_ENVSIZE]);
		pressAmt = clamp01(v[P_PRESS]);
		vm.tick(dt);  // (lot1512 son, 10) each voice's ENV (no route: nothing)
		vmOn = vm.count > 0;
		if (vmOn)
			vm.amps();
		if (vm.noteMask)
			for (int i = 0; i < kVoices; i++)
				voiceMods(i, false);
		for (int i = 0; i < kVoices; i++)
			if (voice[i].env.stage != ownpoly::Adsr::OFF && voice[i].key >= 0)
				voice[i].hz = hzOf(voice[i].key, i);
	}
	/// A new period of voice `vo`: the chaos moves its orbit, its gain follows its last period.
	void period(Voice& vo) {
		vo.o0x = vo.o1x;
		vo.o0y = vo.o1y;
		vo.o0r = vo.o1r;
		if (orbit == O_CHAOS) {
			// The logistic map x -> r x (1 - x): r 3.0 .. 3.99 (period two, the octave
			// under, .. chaos), its two values the orbit's centre and radius.
			float r = 3.f + 0.99f * chaos;
			vo.lx = r * vo.lx * (1.f - vo.lx);
			vo.ly = (r - 0.03f) * vo.ly * (1.f - vo.ly);
			if (!(vo.lx > 1e-4f && vo.lx < 0.9999f))
				vo.lx = 0.37f;
			if (!(vo.ly > 1e-4f && vo.ly < 0.9999f))
				vo.ly = 0.61f;
			vo.o1x = 0.5f * (vo.lx - 0.5f);
			vo.o1y = 0.5f * (vo.ly - 0.5f);
			vo.o1r = 0.6f + 0.8f * vo.ly;  // 0.6 .. 1.4 of SIZE
		}
		else {
			float j = 0.15f * chaos;
			vo.o1x = j * rng.bi();
			vo.o1y = j * rng.bi();
			vo.o1r = 1.f;
		}
		if (vo.accN > 8.f) {
			float rms = std::sqrt(vo.acc / vo.accN);
			vo.gainTo = clampf(0.5f / (rms > 0.02f ? rms : 0.02f), 0.6f, 5.f);
		}
		vo.acc = vo.accN = 0.f;
	}
	/// The height under orbit point (x, y) after the surface's turn (c, s): the morph and the fold.
	float height(float x, float y, float c, float s, float kk) const {
		float X = c * x - s * y, Y = s * x + c * y;
		int t0 = static_cast<int>(tpos);
		t0 = t0 > kTerrains - 1 ? kTerrains - 1 : t0;
		float f = tpos - static_cast<float>(t0);
		float z = field(t0, X, Y, kk);
		if (f > 1e-3f && t0 + 1 < kTerrains)
			z += f * (field(t0 + 1, X, Y, kk) - z);
		if (fold > 0.005f)
			z += fold * (sin01(0.25f * z * (1.f + 5.f * fold)) - z);
		return z;
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
		}
		float sl = 0.f, sr2 = 0.f;
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.env.stage == ownpoly::Adsr::OFF)
				continue;
			float a = vo.env.next(aC, dC, sus, rC);
			if (vo.env.stage == ownpoly::Adsr::OFF) {
				alloc.held[i] = false;
				vo.dcL = vo.dcR = 0.f;
				continue;
			}
			float pt = vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f;
			vo.press += 0.002f * (pt - vo.press);
			vo.senv *= senvC;
			vo.ph += vo.hz / sr;
			if (vo.ph >= 1.f) {
				vo.ph -= std::floor(vo.ph);
				period(vo);
			}
			vo.gain += 0.0015f * (vo.gainTo - vo.gain);
			// The orbit: its radius (SIZE, the envelope, the pressure, a little velocity), smaller up high.
			float at = vo.hz > 1500.f ? clampf(1500.f / vo.hz, 0.4f, 1.f) : 1.f;
			float sz = vmOn && vm.on(P_SIZE) ? clamp01(size + vm.offset(i, P_SIZE)) : size;  // (lot1512 son, 10)
			float cxV = cx, cyV = cy, kV = k, ratioV = ratio, envV = envSize;
			if (vm.noteMask) {  // (parnote)
				float* o = nsNow[i];
				for (int n = 0; n < kNs; n++)
					o[n] += 0.05f * (nsTo[i][n] - o[n]);
				sz = clamp01(size + o[NS_SIZE]);
				cxV += 0.6f * o[NS_X];
				cyV += 0.6f * o[NS_Y];
				kV = clampf(k + 3.f * o[NS_WARP], 1.f, 4.f);
				ratioV = clamp01(ratio + o[NS_RATIO]);
				envV = clamp01(envSize + o[NS_ENV]);
			}
			float rad = sz + envV * vo.senv * (1.f - sz) + 0.5f * pressAmt * vo.press + 0.08f * vo.vel;
			rad = clampf(rad, 0.02f, 1.f) * at;
			const float u = vo.ph;
			float ox = vo.o0x + (vo.o1x - vo.o0x) * u, oy = vo.o0y + (vo.o1y - vo.o0y) * u;
			float orr = vo.o0r + (vo.o1r - vo.o0r) * u;
			float x, y;
			if (orbit == O_LISSAJOUS) {
				int fgi = static_cast<int>(ratioV * (kFigures - 0.001f));
				x = sin01(static_cast<float>(kFigX[fgi]) * u + 0.25f);
				y = sin01(static_cast<float>(kFigY[fgi]) * u);
			}
			else {
				x = sin01(u + 0.25f);
				y = (orbit == O_ELLIPSE ? 1.f - 0.85f * ratioV : 0.8f) * sin01(u);
			}
			x = cxV + ox + rad * orr * x;
			y = cyV + oy + rad * orr * y;
			float kk = kV * (at < 1.f ? at : 1.f);
			float zl = height(x, y, cL, sL, kk), zr = height(x, y, cR, sR, kk);
			// The DC of the orbit taken away (a period's mean drifts as the orbit moves).
			vo.dcL += dcC * (zl - vo.dcL);
			vo.dcR += dcC * (zr - vo.dcR);
			zl -= vo.dcL;
			zr -= vo.dcR;
			vo.acc += 0.5f * (zl * zl + zr * zr);
			vo.accN += 1.f;
			float g = a * vo.gain * (0.55f + 0.45f * vo.vel);
			if (vmOn && vm.on(P_LEVEL)) {  // (lot1512 son, 10) the voice's own LEVEL, over the machine's
				const float lv = clamp01(v[P_LEVEL]);
				g *= lv > 1e-4f ? clamp01(lv + vm.offset(i, P_LEVEL)) / lv : 0.f;
			}
			if (vm.noteMask) {  // (parnote) its loudness, its place
				g *= vm.ampOn ? vm.amp(i) : 1.f;
				const float pan = vm.pan(i, 0.f);
				zl *= 1.f - (pan > 0.f ? pan : 0.f);
				zr *= 1.f + (pan < 0.f ? pan : 0.f);
			}
			sl += zl * g;
			sr2 += zr * g;
		}
		fl.step(sl, fg, fk);
		fr.step(sr2, fg, fk);
		l = fl.lp * outGain;
		r = fr.lp * outGain;
		l = std::isfinite(l) ? 10.f * ownpoly::fastTanh(l * 0.1f) : 0.f;
		r = std::isfinite(r) ? 10.f * ownpoly::fastTanh(r * 0.1f) : 0.f;
		if (!std::isfinite(fl.s1 + fr.s1)) {
			fl.reset();
			fr.reset();
		}
	}
	bool valueText(int id, char* out, size_t size_) const {
		switch (id) {
			case P_TERRAIN: {
				float t = clamp01(v[id]) * static_cast<float>(kTerrains - 1);
				int n = static_cast<int>(std::lround(t));
				std::snprintf(out, size_, "%s", kTerrainNames[n < 0 ? 0 : (n >= kTerrains ? kTerrains - 1 : n)]);
				return true;
			}
			case P_RATIO:
				if (iv(P_ORBIT) == O_LISSAJOUS) {
					int fgi = static_cast<int>(clamp01(v[id]) * (kFigures - 0.001f));
					std::snprintf(out, size_, "%d:%d", kFigX[fgi], kFigY[fgi]);
					return true;
				}
				return false;
			case P_ROTATE: {
				float hz = rotateHz(v[id]);
				if (hz <= 0.f)
					std::snprintf(out, size_, "%s", "STILL");
				else
					std::snprintf(out, size_, hz < 1.f ? "%.2fHz" : "%.1fHz", static_cast<double>(hz));
				return true;
			}
			case P_SIZEDEC: {
				float s = 0.6f * seconds(v[id]);
				std::snprintf(out, size_, s < 1.f ? "%.0fms" : "%.1fs", static_cast<double>(s < 1.f ? s * 1000.f : s));
				return true;
			}
			case P_TUNE: std::snprintf(out, size_, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_CUTOFF: {
				float hz = 40.f * std::pow(500.f, clamp01(v[id]));
				std::snprintf(out, size_, hz < 1000.f ? "%.0fHz" : "%.1fk", static_cast<double>(hz < 1000.f ? hz : hz / 1000.f));
				return true;
			}
			default: return false;
		}
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0x7E44A1Du;
		if (!rng.s)
			rng.s = 1;
		// The surface, the orbit and where it stands: any, in every role.
		v[P_TERRAIN] = rng.uni();
		v[P_WARP] = rng.in(0.f, 0.7f);
		v[P_CENTERX] = rng.in(-0.8f, 0.8f);
		v[P_CENTERY] = rng.in(-0.6f, 0.6f);
		v[P_RATIO] = rng.uni();
		v[P_SPREAD] = rng.in(0.3f, 0.9f);
		v[P_PRESS] = rng.in(0.3f, 0.8f);
		v[P_CUTOFF] = rng.in(0.7f, 0.95f);
		v[P_RESO] = rng.in(0.f, 0.25f);
		float u = rng.uni();
		v[P_ORBIT] = static_cast<float>(u < 0.55f ? O_ELLIPSE : (u < 0.85f ? O_LISSAJOUS : O_CHAOS));
		v[P_CHAOS] = v[P_ORBIT] == O_CHAOS ? rng.in(0.1f, 0.7f) : (rng.uni() < 0.3f ? rng.in(0.f, 0.2f) : 0.f);
		v[P_FOLD] = rng.uni() < 0.3f ? rng.in(0.1f, 0.6f) : 0.f;
		switch (role) {
			case ownpoly::R_BASS:
				v[P_ORBIT] = O_ELLIPSE;
				v[P_CHAOS] = 0.f;
				v[P_FOLD] = 0.f;
				v[P_SIZE] = rng.in(0.12f, 0.35f);
				v[P_ENVSIZE] = rng.in(0.2f, 0.6f);
				v[P_SIZEDEC] = rng.in(0.25f, 0.5f);
				v[P_ROTATE] = 0.f;
				v[P_DRIFT] = 0.f;
				v[P_SPREAD] = rng.in(0.f, 0.2f);
				v[P_CUTOFF] = rng.in(0.5f, 0.75f);
				v[P_ATTACK] = 0.f;
				v[P_DECAY] = rng.in(0.35f, 0.55f);
				v[P_SUSTAIN] = rng.in(0.5f, 0.85f);
				v[P_RELEASE] = rng.in(0.2f, 0.4f);
				break;
			case ownpoly::R_BELL:
			case ownpoly::R_PLUCK:
			case ownpoly::R_KEYS:
				v[P_SIZE] = rng.in(0.2f, 0.45f);
				v[P_ENVSIZE] = rng.in(0.5f, 0.9f);
				v[P_SIZEDEC] = rng.in(0.2f, 0.45f);
				v[P_ROTATE] = rng.uni() < 0.5f ? 0.f : rng.in(0.1f, 0.3f);
				v[P_DRIFT] = rng.in(0.f, 0.2f);
				v[P_ATTACK] = rng.in(0.f, 0.05f);
				v[P_DECAY] = rng.in(0.4f, 0.65f);
				v[P_SUSTAIN] = rng.in(0.f, 0.3f);
				v[P_RELEASE] = rng.in(0.35f, 0.6f);
				break;
			case ownpoly::R_LEAD:
			case ownpoly::R_BRASS:
				v[P_SIZE] = rng.in(0.45f, 0.75f);
				v[P_ENVSIZE] = rng.in(0.3f, 0.7f);
				v[P_SIZEDEC] = rng.in(0.35f, 0.6f);
				v[P_ROTATE] = rng.in(0.f, 0.3f);
				v[P_DRIFT] = rng.in(0.f, 0.15f);
				v[P_ATTACK] = role == ownpoly::R_BRASS ? rng.in(0.15f, 0.35f) : rng.in(0.f, 0.15f);
				v[P_DECAY] = rng.in(0.4f, 0.6f);
				v[P_SUSTAIN] = rng.in(0.7f, 1.f);
				v[P_RELEASE] = rng.in(0.3f, 0.5f);
				break;
			case ownpoly::R_FX:
			case ownpoly::R_TEXTURE:
				if (rng.uni() < 0.5f) {
					v[P_ORBIT] = O_CHAOS;
					v[P_CHAOS] = rng.in(0.4f, 1.f);
				}
				v[P_SIZE] = rng.in(0.35f, 0.8f);
				v[P_ENVSIZE] = rng.in(0.f, 0.4f);
				v[P_SIZEDEC] = rng.in(0.5f, 0.85f);
				v[P_ROTATE] = rng.in(0.2f, 0.75f);
				v[P_DRIFT] = rng.in(0.3f, 0.9f);
				v[P_ATTACK] = rng.in(0.2f, 0.6f);
				v[P_SUSTAIN] = rng.in(0.7f, 1.f);
				v[P_RELEASE] = rng.in(0.5f, 0.85f);
				break;
			default:  // pad, strings
				v[P_SIZE] = rng.in(0.25f, 0.6f);
				v[P_ENVSIZE] = rng.in(0.f, 0.4f);
				v[P_SIZEDEC] = rng.in(0.55f, 0.9f);
				v[P_ROTATE] = rng.in(0.1f, 0.45f);
				v[P_DRIFT] = rng.in(0.2f, 0.7f);
				v[P_ATTACK] = rng.in(0.4f, 0.75f);
				v[P_SUSTAIN] = rng.in(0.75f, 1.f);
				v[P_RELEASE] = rng.in(0.55f, 0.85f);
				break;
		}
	}
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace terrain

namespace canopee {
inline std::unique_ptr<Host> makeTerrainHost(int id) { return std::make_unique<OwnHost<terrain::Engine>>(id); }
}  // namespace canopee
