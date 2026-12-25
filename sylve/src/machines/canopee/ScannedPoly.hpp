#pragma once
// (lot 2412, moteurs 3) CANOPEE's SCANNED: scanned synthesis (Bill Verplank, Max
// Mathews, Rob Shaw, 1998-2000) for eight notes. A ring of 64 masses and springs moves
// slowly, a few times a second; the note is the speed at which its shape is read, the
// timbre is its motion. The ring, its hammers and its reading are BRUME's
// (brume/Scanned.hpp, whose head says what is published; ref/moteurs/scanned/SOURCES.md);
// here each note has its own ring, struck by its own velocity. Pure C++17, no Rack header.
//
//   STRING  HAMMER its shape, PLACE where it leans, KEEP how much of that shape stays,
//           DAMPING, TENSION how fast it moves, CENTRE the springs to the earth, STIR a
//           slow hand that keeps it moving, BRIGHT its corners rounded or sharpened
//   MOTION  HIT the push of the velocity, PRESS the pressure stirs, WIDTH the left and
//           the right read at two speeds, SPREAD the notes, the vibrato
//   AMP     the envelope, TUNE, LEVEL
// (est.): every range, WIDTH, the sounds below.
#include "../brume/Scanned.hpp"
#include "OwnPoly.hpp"

namespace scannedpoly {

using ownpoly::clamp01;
using ownpoly::clampf;

enum Param {
	P_HAMMER, P_PLACE, P_KEEP, P_DAMP, P_TENSION, P_CENTRE, P_STIR, P_BRIGHT,
	P_HIT, P_PRESS, P_WIDTH, P_SPREAD, P_LFORATE, P_VIBRATO,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_TUNE, P_LEVEL,
	P_COUNT
};
constexpr int kVoices = 8;

struct Engine {
	using Ring = brume::scanned::Scanned;
	static constexpr int kCount = P_COUNT, kN = Ring::kN;
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Hammer", 0.f, 3.f, 1.f, true, core::DEV_SWITCH, brume::scanned::kHammerSteps},
		{"Place", 0.f, 1.f, 0.35f, false, core::DEV_PERCENT, nullptr},
		{"Keep", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},
		{"Damping", 0.f, 1.f, 0.35f, false, core::DEV_PERCENT, nullptr},
		{"Tension", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},
		{"Centre", 0.f, 1.f, 0.2f, false, core::DEV_PERCENT, nullptr},
		{"Stir", 0.f, 1.f, 0.2f, false, core::DEV_PERCENT, nullptr},
		{"Bright", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Hit", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},
		{"Press", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Width", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Spread", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},
		{"LFO Rate", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Vibrato", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Attack", 0.f, 1.f, 0.1f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.8f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 3;
	static constexpr const char* kPageNames[kPages] = {"STRING", "MOTION", "AMP"};
	static constexpr int kPageParams[kPages][8] = {
		{P_HAMMER, P_PLACE, P_KEEP, P_DAMP, P_TENSION, P_CENTRE, P_STIR, P_BRIGHT},
		{P_HIT, P_PRESS, P_WIDTH, P_SPREAD, P_LFORATE, P_VIBRATO, -1, -1},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_TUNE, P_LEVEL, -1, -1},
	};
	static constexpr int kFirst[8] = {P_HAMMER, P_PLACE, P_KEEP, P_DAMP, P_TENSION, P_STIR, P_BRIGHT, P_HIT};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "HAMMER the shape  TENSION its motion  STIR keeps it alive";
	static constexpr const char* kPressWhat = "each key: its string is stirred (PRESS)";
	static constexpr bool kPerVoice = true;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Slow Ring", {{P_HAMMER, 1.f}, {P_KEEP, 0.25f}, {P_DAMP, 0.1f}, {P_TENSION, 0.2f}, {P_STIR, 0.35f}, {P_BRIGHT, 0.4f}, {P_WIDTH, 0.6f}, {P_SPREAD, 0.7f}, {P_ATTACK, 0.55f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.7f}}},
		{"Live Saw", {{P_HAMMER, 1.f}, {P_PLACE, 0.1f}, {P_KEEP, 0.8f}, {P_TENSION, 0.6f}, {P_STIR, 0.3f}, {P_BRIGHT, 0.75f}, {P_HIT, 0.6f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.3f}, {P_VIBRATO, 0.15f}}},
		{"Struck", {{P_HAMMER, 2.f}, {P_PLACE, 0.5f}, {P_KEEP, 0.f}, {P_DAMP, 0.6f}, {P_TENSION, 0.75f}, {P_STIR, 0.f}, {P_BRIGHT, 0.7f}, {P_HIT, 0.9f}, {P_ATTACK, 0.f}, {P_DECAY, 0.55f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.4f}}},
		{"Low Coil", {{P_HAMMER, 3.f}, {P_PLACE, 0.3f}, {P_KEEP, 0.5f}, {P_DAMP, 0.5f}, {P_TENSION, 0.55f}, {P_STIR, 0.1f}, {P_BRIGHT, 0.35f}, {P_HIT, 0.7f}, {P_WIDTH, 0.05f}, {P_SPREAD, 0.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.5f}, {P_SUSTAIN, 0.6f}, {P_RELEASE, 0.25f}}},
		{"Hand Glass", {{P_HAMMER, 0.f}, {P_PLACE, 0.5f}, {P_KEEP, 0.7f}, {P_DAMP, 0.2f}, {P_TENSION, 0.5f}, {P_STIR, 0.55f}, {P_BRIGHT, 0.6f}, {P_WIDTH, 0.5f}, {P_ATTACK, 0.35f}, {P_SUSTAIN, 0.9f}, {P_RELEASE, 0.6f}}},
		{"Swarm", {{P_HAMMER, 2.f}, {P_PLACE, 0.6f}, {P_KEEP, 0.1f}, {P_DAMP, 0.05f}, {P_TENSION, 0.9f}, {P_CENTRE, 0.5f}, {P_STIR, 0.9f}, {P_BRIGHT, 0.8f}, {P_WIDTH, 0.8f}, {P_SPREAD, 0.8f}, {P_ATTACK, 0.4f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.6f}}},
		{"Coil Keys", {{P_HAMMER, 3.f}, {P_PLACE, 0.65f}, {P_KEEP, 0.2f}, {P_DAMP, 0.65f}, {P_TENSION, 0.65f}, {P_STIR, 0.f}, {P_BRIGHT, 0.45f}, {P_HIT, 0.6f}, {P_ATTACK, 0.f}, {P_DECAY, 0.68f}, {P_SUSTAIN, 0.1f}, {P_RELEASE, 0.4f}}},
		{"Breathing", {{P_HAMMER, 1.f}, {P_PLACE, 0.8f}, {P_KEEP, 0.f}, {P_DAMP, 0.f}, {P_TENSION, 0.05f}, {P_CENTRE, 0.1f}, {P_STIR, 0.25f}, {P_BRIGHT, 0.3f}, {P_WIDTH, 0.4f}, {P_SPREAD, 0.6f}, {P_ATTACK, 0.65f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.75f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	struct Voice {
		int key = -1;
		float vel = 1.f, inc = 0.005f, press = 0.f, pan = 0.f, gl = 0.7f, gr = 0.7f;
		ownpoly::Adsr env;
		Ring::Voice o;
		float ph[2] = {}, sharp = 0.f;
		bool fresh = true;
	} voice[kVoices];
	Ring ring;  // the hammer's shape, the reading; not its voices
	ownpoly::Alloc<kVoices> alloc;
	ownpoly::Rng rng;
	ownpoly::VoiceMod vm;
	static bool voiceParam(int p) { return p == P_BRIGHT || p == P_STIR || p == P_LEVEL; }
	static bool noteParam(int p) { return p >= ownpoly::VP_PITCH || p == P_TUNE || p == P_KEEP || p == P_DAMP || p == P_TENSION; }
	bool vmOn = false;
	int slowCount = 0, turn = 0;
	double clock = 0.0;
	float bendSemi = 0.f, stripStir = 0.f, lfo = 0.f, width = 0.f;
	float aC = 0.f, dC = 0.f, rC = 0.f, sus = 0.f, outGain = 1.f;

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
		ring.setSampleRate(sr);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		ring.setSampleRate(sr);
		slowCount = 0;
		clock = 0.0;
	}
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	static float lfoHz(float x) { return 0.2f * std::pow(60.f, clamp01(x)); }
	float incOf(int key, int i) const {
		const float vib = 0.5f * clamp01(v[P_VIBRATO]) * ownpoly::sin01(lfo);
		float semi = static_cast<float>(key - 60) + bendSemi + v[P_TUNE] + vib;
		if (vm.noteMask)
			semi += vm.semis(i, P_TUNE);
		return clampf(261.6256f * ownpoly::fastExp2(semi / 12.f) / sr, 1e-5f, 0.4f);
	}
	float own(int i, int p) const { return clamp01(vmOn ? v[p] + vm.offset(i, p) : v[p]); }
	void shape() {
		int h = static_cast<int>(std::lround(v[P_HAMMER]));
		h = h < 0 ? 0 : (h > 3 ? 3 : h);
		const float at = clamp01(v[P_PLACE]);
		if (h != ring.shapeOf || std::fabs(at - ring.shapeAt) > 0.004f) {
			ring.makeShape(h, at);
			ring.shapeOf = h;
			ring.shapeAt = at;
		}
	}
	float dark(int i) const {
		const float b = own(i, P_BRIGHT);
		return b < 0.5f ? 1.f - 2.f * b : 0.f;
	}
	void noteOn(int key, int velocity) {
		const int i = alloc.take(key, [this](int x) { return voice[x].env.stage == ownpoly::Adsr::OFF; });
		Voice& vo = voice[i];
		vm.start(i, velocity, vo.env.stage != ownpoly::Adsr::OFF);
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.inc = incOf(key, i);
		if (vo.env.stage == ownpoly::Adsr::OFF) {  // at rest: the ring takes the hammer's shape
			shape();
			vo.o = Ring::Voice();
			for (int k = 0; k < kN; k++)
				vo.o.x[k] = ring.shape[k], vo.o.s[k] = 0.f;
			ring.view(vo.o, vo.o.b, vo.inc * sr, dark(i));
			for (int k = 0; k < kN + 3; k++)
				vo.o.a[k] = vo.o.b[k];
			vo.ph[0] = vo.ph[1] = vo.press = 0.f;
			vo.fresh = true;
		}
		vo.o.hit = 0.02f;  // struck again while it sounds: only the push
		turn = (turn + 1) & 3;
		static constexpr float kPan[4] = {-0.7f, 0.7f, -0.25f, 0.25f};
		vo.pan = kPan[turn];
		vo.env.on();
	}
	void noteOff(int key) {
		const uint32_t m = alloc.release(key);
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
	/// Shift + strip: STIR, and it stays.
	void strip(bool, float x) {
		if (x >= 0.f)
			stripStir = 0.8f * (clamp01(x) - 0.5f);
	}
	void slow() {
		aC = ownpoly::coef(seconds(v[P_ATTACK]) * 0.6f, sr);
		dC = ownpoly::coef(seconds(v[P_DECAY]), sr);
		rC = ownpoly::coef(seconds(v[P_RELEASE]) * 0.5f, sr);
		sus = clamp01(v[P_SUSTAIN]);
		outGain = kLevel * clamp01(v[P_LEVEL]);
		width = 0.0058f * v[P_WIDTH] * v[P_WIDTH];  // the two readings, to +-10 cents
		lfo += lfoHz(v[P_LFORATE]) * 16.f / sr;
		lfo -= std::floor(lfo);
		const float spread = clamp01(v[P_SPREAD]);
		vm.tick(16.f / sr);
		vmOn = vm.count > 0;
		if (vmOn)
			vm.amps();
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.env.stage == ownpoly::Adsr::OFF || vo.key < 0)
				continue;
			vo.inc = incOf(vo.key, i);
			const float b = own(i, P_BRIGHT), to = b > 0.5f ? 2.f * b - 1.f : 0.f;
			vo.sharp = vo.fresh ? to : vo.sharp + 0.05f * (to - vo.sharp);
			vo.fresh = false;
			const float pan = vmOn ? vm.pan(i, spread * vo.pan) : spread * vo.pan;
			vo.gl = std::sqrt(0.5f * (1.f - pan));
			vo.gr = std::sqrt(0.5f * (1.f + pan));
		}
	}
	/// The ring of voice `i`, one move of 1/600 s (the equation of brume/Scanned.hpp).
	void move(int i) {
		constexpr float kStep = Ring::kStep, kPi = brume::scanned::kPi;
		Ring::Voice& o = voice[i].o;
		const float w1 = 2.f * kPi * 0.1f * ownpoly::fastExp2(5.9f * own(i, P_TENSION));
		const float s1 = 2.f * std::sin(kPi / kN), ce = clamp01(v[P_CENTRE]), wc = 2.f * kPi * 5.f * ce * ce;
		const float K = std::fmin((w1 / s1) * (w1 / s1), 0.8f / (kStep * kStep)), C = wc * wc + 0.4f;
		const float D = 0.02f * ownpoly::fastExp2(9.f * own(i, P_DAMP)), keep = own(i, P_KEEP);
		const float stir = clamp01(own(i, P_STIR) + stripStir + v[P_PRESS] * voice[i].press);
		const float push = o.hit > 0.f ? 50.f / 0.02f * clamp01(v[P_HIT]) * voice[i].vel * voice[i].vel : 0.f;
		o.hit -= kStep;
		if (--o.handFor <= 0) {
			o.hand = ring.bi();
			o.handAt = static_cast<int>(ring.seed >> 8) & (kN - 1);
			o.handFor = static_cast<int>((0.2f + 0.1f * ring.bi()) / kStep);
		}
		const float poke = stir * (0.3f + 0.7f * stir) * 150.f * o.hand, slows = 1.f / (1.f + kStep * D);
		float acc[kN], off[kN];
		for (int k = 0; k < kN; k++)
			off[k] = o.x[k] - keep * ring.shape[k];
		for (int k = 0; k < kN; k++)
			acc[k] = K * (off[(k + kN - 1) & (kN - 1)] - 2.f * off[k] + off[(k + 1) & (kN - 1)]) - C * off[k] + push * ring.shape[k];
		for (int d = -4; d <= 4; d++)
			acc[(o.handAt + d) & (kN - 1)] += poke * (1.f - 0.2f * std::fabs(static_cast<float>(d)));
		for (int k = 0; k < kN; k++) {
			o.s[k] = (o.s[k] + kStep * acc[k]) * slows;
			o.x[k] = clampf(o.x[k] + kStep * o.s[k], -20.f, 20.f);
		}
		for (int k = 0; k < kN + 3; k++)
			o.a[k] = o.b[k];
		ring.view(o, o.b, voice[i].inc * sr, dark(i));
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
		}
		clock += 1.0 / (sr * Ring::kStep);
		const bool step = clock >= 1.0;
		if (step) {
			clock -= 1.0;
			shape();
		}
		const float t = static_cast<float>(clock);
		float sl = 0.f, sR = 0.f;
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.env.stage == ownpoly::Adsr::OFF)
				continue;
			const float a = vo.env.next(aC, dC, sus, rC);
			if (vo.env.stage == ownpoly::Adsr::OFF) {
				alloc.held[i] = false;
				continue;
			}
			const float pt = vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f;
			vo.press += 0.002f * (pt - vo.press);
			if (step)
				move(i);
			float y[2];
			for (int c = 0; c < 2; c++) {
				vo.ph[c] += vo.inc * (c ? 1.f - width : 1.f + width);
				vo.ph[c] -= vo.ph[c] >= 1.f ? 1.f : 0.f;
				const float at = vo.ph[c] * kN;
				int i0 = static_cast<int>(at);
				i0 = i0 >= kN ? kN - 1 : i0;
				const float f = at - static_cast<float>(i0);
				float q[4];
				for (int k = 0; k < 4; k++)
					q[k] = vo.o.a[i0 + k] + (vo.o.b[i0 + k] - vo.o.a[i0 + k]) * t;
				const float c1 = 0.5f * (q[2] - q[0]), c2 = q[0] - 2.5f * q[1] + 2.f * q[2] - 0.5f * q[3], c3 = 0.5f * (q[3] - q[0]) + 1.5f * (q[1] - q[2]);
				y[c] = ((c3 * f + c2) * f + c1) * f + q[1];
				if (vo.sharp > 0.f)  // BRIGHT's upper half: the slope of the shape mixed in
					y[c] = (1.f - 0.5f * vo.sharp) * y[c] + 2.2f * vo.sharp * ((3.f * c3 * f + 2.f * c2) * f + c1);
			}
			float g = a * (0.45f + 0.55f * vo.vel);
			if (vmOn && vm.on(P_LEVEL)) {
				const float lz = clamp01(v[P_LEVEL]);
				g *= lz > 1e-4f ? clamp01(lz + vm.offset(i, P_LEVEL)) / lz : 0.f;
			}
			if (vm.ampOn && vmOn)
				g *= vm.amp(i);
			sl += y[0] * g * vo.gl;
			sR += y[1] * g * vo.gr;
		}
		l = sl * outGain;
		r = sR * outGain;
		l = std::isfinite(l) ? 10.f * ownpoly::fastTanh(l * 0.1f) : 0.f;
		r = std::isfinite(r) ? 10.f * ownpoly::fastTanh(r * 0.1f) : 0.f;
	}
	static constexpr float kLevel = 1.5f;
	bool valueText(int id, char* out, size_t size) const {
		switch (id) {
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_LFORATE: std::snprintf(out, size, "%.1fHz", static_cast<double>(lfoHz(v[id]))); return true;
			case P_TENSION: std::snprintf(out, size, "%.1fHz", static_cast<double>(0.1f * std::exp2(5.9f * clamp01(v[id])))); return true;
			case P_ATTACK: case P_DECAY: case P_RELEASE: {
				const float s = seconds(v[id]);
				std::snprintf(out, size, s < 1.f ? "%.0fms" : "%.1fs", static_cast<double>(s < 1.f ? s * 1000.f : s));
				return true;
			}
			default: return false;
		}
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	/// (mot5 son) A wave going round the ring moves each partial off the note by its speed: harmonic n by
	/// n times the slowest wave, the same cents for all (3 Hz under C3: 40). One draw in four was heard 10
	/// to 48 cents beside its note (tests/son/balai_canopee.cpp gen). GEN's law 11: about 12 cents at the
	/// place the role plays, and the hammer's own shape, which stays on the note, never under a third.
	bool nearNote = false;
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0x5CA22EDu;
		if (!rng.s)
			rng.s = 1;
		v[P_HAMMER] = static_cast<float>(static_cast<int>(rng.uni() * 3.999f));
		v[P_PLACE] = rng.in(0.f, 1.f);
		v[P_KEEP] = rng.in(0.f, 0.8f);
		v[P_DAMP] = rng.in(0.05f, 0.5f);
		v[P_TENSION] = rng.in(0.15f, 0.7f);
		v[P_CENTRE] = rng.in(0.f, 0.5f);
		v[P_STIR] = rng.in(0.1f, 0.5f);
		v[P_BRIGHT] = rng.in(0.3f, 0.8f);
		v[P_HIT] = rng.in(0.2f, 0.8f);
		v[P_PRESS] = rng.in(0.3f, 0.7f);
		v[P_WIDTH] = rng.in(0.2f, 0.6f);
		v[P_SPREAD] = rng.in(0.2f, 0.7f);
		v[P_LFORATE] = rng.in(0.4f, 0.65f);
		switch (role) {
			case ownpoly::R_BASS:
				v[P_KEEP] = rng.in(0.3f, 0.8f);
				v[P_BRIGHT] = rng.in(0.2f, 0.6f);
				v[P_WIDTH] = v[P_SPREAD] = 0.f;
				v[P_ATTACK] = 0.f;
				v[P_DECAY] = rng.in(0.4f, 0.6f);
				v[P_SUSTAIN] = rng.in(0.4f, 0.8f);
				v[P_RELEASE] = rng.in(0.15f, 0.3f);
				break;
			case ownpoly::R_BELL:
			case ownpoly::R_KEYS:
			case ownpoly::R_PLUCK:
				v[P_KEEP] = rng.in(0.f, 0.4f);
				v[P_DAMP] = rng.in(0.4f, 0.75f);
				v[P_TENSION] = rng.in(0.5f, 0.9f);
				v[P_STIR] = rng.in(0.f, 0.2f);
				v[P_HIT] = rng.in(0.5f, 1.f);
				v[P_ATTACK] = 0.f;
				v[P_DECAY] = rng.in(0.5f, 0.7f);
				v[P_SUSTAIN] = role == ownpoly::R_KEYS ? rng.in(0.1f, 0.4f) : 0.f;
				v[P_RELEASE] = rng.in(0.35f, 0.55f);
				break;
			case ownpoly::R_LEAD:
			case ownpoly::R_BRASS:
				v[P_KEEP] = rng.in(0.4f, 0.9f);
				v[P_BRIGHT] = rng.in(0.5f, 0.9f);
				v[P_ATTACK] = role == ownpoly::R_BRASS ? rng.in(0.15f, 0.3f) : rng.in(0.f, 0.1f);
				v[P_SUSTAIN] = rng.in(0.7f, 1.f);
				v[P_RELEASE] = rng.in(0.3f, 0.45f);
				v[P_VIBRATO] = rng.in(0.f, 0.3f);
				break;
			case ownpoly::R_FX:
			case ownpoly::R_TEXTURE:
				v[P_KEEP] = rng.in(0.f, 0.3f);
				v[P_DAMP] = rng.in(0.f, 0.2f);
				v[P_STIR] = rng.in(0.5f, 1.f);
				v[P_ATTACK] = rng.in(0.2f, 0.6f);
				v[P_SUSTAIN] = rng.in(0.6f, 1.f);
				v[P_RELEASE] = rng.in(0.5f, 0.75f);
				break;
			default:  // pad, strings
				v[P_DAMP] = rng.in(0.f, 0.25f);
				v[P_TENSION] = rng.in(0.05f, 0.45f);
				v[P_BRIGHT] = rng.in(0.25f, 0.6f);
				v[P_WIDTH] = rng.in(0.4f, 0.8f);
				v[P_SPREAD] = rng.in(0.5f, 0.9f);
				v[P_ATTACK] = rng.in(0.4f, 0.7f);
				v[P_SUSTAIN] = rng.in(0.8f, 1.f);
				v[P_RELEASE] = rng.in(0.55f, 0.8f);
				break;
		}
		if (nearNote && role != ownpoly::R_FX && role != ownpoly::R_TEXTURE) {
			const float top = role == ownpoly::R_BASS ? 0.3f : (role == ownpoly::R_LEAD || role == ownpoly::R_BRASS ? 0.55f : 0.45f);
			v[P_TENSION] = std::min(v[P_TENSION], top * (0.6f + 0.4f * v[P_TENSION]));  // still spread out under it
			v[P_CENTRE] *= role == ownpoly::R_BASS ? 0.5f : 0.7f;
			v[P_KEEP] = std::max(v[P_KEEP], 0.33f + 0.3f * v[P_KEEP]);
		}
	}
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace scannedpoly

namespace canopee {
inline std::unique_ptr<Host> makeScannedHost(int id) { return std::make_unique<OwnHost<scannedpoly::Engine>>(id); }
}  // namespace canopee
