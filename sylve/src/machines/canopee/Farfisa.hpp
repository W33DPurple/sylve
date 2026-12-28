#pragma once
// (2026-12-24, lot 2412 moteurs) CANOPEE's FARFISA: the Farfisa Compact (Italy,
// 1964), a transistor organ. Not a wheel like the ORGAN of the house: twelve
// oscillators, their dividers, a pulse of two thirds; its bite is its filters.
// Pure C++17, no Rack header, nothing allocated.
//
// Sources (ref/moteurs/farfisa/SOURCES.md):
//   [F] the maker's schematics, "Electronic portable organ mod. Compact", SE-10 to
//       SE-15 (combo-organ.com, FarfisaCompact.zip), read:
//       - twelve generators G 10, one for each note name: every A comes from the
//         same oscillator by division (so the octaves are locked together), 3520
//         Hz at its top, 110 Hz five dividers down;
//       - the vibrato acts on the oscillators themselves, SLOW / FAST, LIGHT / HEAVY;
//       - three contacts a key: 16', 8', 4', each through 47 k to a bar for its octave;
//       - the round tones (bass, flute): filter FD 10, a ladder of 33 k, 15 k, 33 k
//         for each octave, its three capacitors 33 n, 15 n, 6.8 n, 3.9 n, 1.8 n, 1 n: kept;
//       - the sharp ones (oboe, trumpet, strings): what FD 10 lets by unfiltered,
//         through FA 10 (two coils whose henries are not written, 10 n and 8.2 n);
//       - the tabs: Bass 16, Strings 16, Flute 8, Oboe 8, Trumpet 8, Strings 8, Flute
//         4, Piccolo 4, Strings 4; the Multi-Tone Booster, 16 8 4, apart from them;
//       - an ECC83 at the output.
//   [C] combo-organ.com, the Compact line: the 67 % pulse, the booster (that pulse
//       rounded, and a thin one added by the knee lever), the percussion LONG / SHORT
//       of the Compact I.
// (est.): the centres of the oboe and the trumpet (the coils), the levels of the
// tabs against each other, the vibrato's hertz and depth, SOUR (how far the
// twelve oscillators drift apart), the percussion's times. Here each tab is a
// drawbar. The Piccolo, the bass pedals and the spring are not there.
#include "../../core/MoteurParts.hpp"
#include "OwnPoly.hpp"

namespace farfisa {

using ownpoly::clamp01;
using ownpoly::clampf;

enum Param {
	P_BASS16, P_STRING16, P_FLUTE8, P_OBOE8, P_TRUMPET8, P_STRING8, P_FLUTE4, P_STRING4,
	P_BOOST, P_KNEE, P_VIBRATO, P_VIBRATE, P_PERC, P_PERCDEC, P_SOUR, P_DRIVE,
	P_ATTACK, P_RELEASE, P_BRIGHT, P_WIDTH, P_TUNE, P_LEVEL,
	P_COUNT
};
constexpr int kKeys = 24;  // held or dying at once (the instrument has no limit: every key has its contacts)
constexpr int kOctaves = 6;

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Bass 16", 0.f, 1.f, 0.6f, false, core::DEV_PERCENT, nullptr},
		{"Strng 16", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Flute 8", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
		{"Oboe 8", 0.f, 1.f, 0.35f, false, core::DEV_PERCENT, nullptr},
		{"Trumpt 8", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Strng 8", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},
		{"Flute 4", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Strng 4", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Booster", 0.f, 7.f, 0.f, true, core::DEV_SWITCH, "OFF|16|8|4|16+8|8+4|16+4|ALL"},
		{"Knee", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},
		{"Vibrato", 0.f, 1.f, 0.35f, false, core::DEV_PERCENT, nullptr},
		{"Vib Rate", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Perc", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Perc Dec", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"Sour", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Drive", 0.f, 1.f, 0.15f, false, core::DEV_PERCENT, nullptr},
		{"Attack", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.15f, false, core::DEV_DIAL, nullptr},
		{"Bright", 0.f, 1.f, 0.7f, false, core::DEV_DIAL, nullptr},
		{"Width", 0.f, 1.f, 0.35f, false, core::DEV_PERCENT, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 3;
	static constexpr const char* kPageNames[kPages] = {"TABS", "BOOST+VIB", "PREAMP"};
	static constexpr int kPageParams[kPages][8] = {
		{P_BASS16, P_STRING16, P_FLUTE8, P_OBOE8, P_TRUMPET8, P_STRING8, P_FLUTE4, P_STRING4},
		{P_BOOST, P_KNEE, P_VIBRATO, P_VIBRATE, P_PERC, P_PERCDEC, P_SOUR, P_DRIVE},
		{P_ATTACK, P_RELEASE, P_BRIGHT, P_WIDTH, P_TUNE, P_LEVEL, -1, -1},
	};
	static constexpr int kFirst[8] = {P_BASS16, P_STRING16, P_FLUTE8, P_OBOE8, P_TRUMPET8, P_STRING8, P_FLUTE4, P_STRING4};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "BASS+FLUTE round  OBOE STRNG sharp  BOOSTER = other tabs";
	static constexpr const char* kPressWhat = "the hardest key = the knee lever";
	static constexpr bool kPerVoice = false;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Compact", {}},
		{"Garage Boost", {{P_BOOST, 5.f}, {P_KNEE, 0.7f}, {P_VIBRATO, 0.5f}, {P_DRIVE, 0.4f}}},
		{"Dark Flutes", {{P_BASS16, 0.9f}, {P_FLUTE8, 0.8f}, {P_OBOE8, 0.f}, {P_STRING8, 0.f}, {P_FLUTE4, 0.5f}, {P_VIBRATO, 0.25f}, {P_BRIGHT, 0.5f}}},
		{"Sour Reeds", {{P_BASS16, 0.f}, {P_FLUTE8, 0.2f}, {P_OBOE8, 1.f}, {P_TRUMPET8, 0.6f}, {P_STRING8, 0.f}, {P_FLUTE4, 0.f}, {P_SOUR, 0.8f}, {P_VIBRATO, 0.45f}}},
		{"Psyche Drone", {{P_BASS16, 0.8f}, {P_STRING16, 0.5f}, {P_STRING8, 0.6f}, {P_STRING4, 0.4f}, {P_SOUR, 0.65f}, {P_VIBRATO, 0.6f}, {P_VIBRATE, 0.35f}, {P_ATTACK, 0.6f}, {P_RELEASE, 0.75f}, {P_WIDTH, 0.8f}}},
		{"Rave Organ", {{P_BASS16, 0.9f}, {P_FLUTE8, 0.3f}, {P_OBOE8, 0.f}, {P_STRING8, 0.f}, {P_FLUTE4, 0.8f}, {P_PERC, 0.8f}, {P_PERCDEC, 0.25f}, {P_VIBRATO, 0.f}, {P_RELEASE, 0.05f}, {P_DRIVE, 0.3f}}},
		{"Thin Strings", {{P_BASS16, 0.f}, {P_FLUTE8, 0.f}, {P_OBOE8, 0.f}, {P_STRING8, 0.9f}, {P_FLUTE4, 0.f}, {P_STRING4, 0.8f}, {P_STRING16, 0.5f}, {P_ATTACK, 0.35f}, {P_RELEASE, 0.5f}, {P_WIDTH, 0.7f}}},
		{"All Booster", {{P_BOOST, 7.f}, {P_KNEE, 1.f}, {P_VIBRATO, 0.6f}, {P_VIBRATE, 0.75f}, {P_DRIVE, 0.6f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	/// The twelve oscillators: the phase of each at the bottom of its dividers
	/// (MIDI octave -1): the note k octaves up reads it times 2^k.
	double phase[12] = {};
	float inc[12] = {};
	float sour[12] = {};  // how far each has drifted, -1..1 (est., fixed: this organ)
	struct Key {
		int key = -1;
		ownpoly::Adsr env;
		float perc = 0.f;
	} k[kKeys];
	ownpoly::Alloc<kKeys> alloc;
	ownpoly::Rng rng;
	int slowCount = 0;
	float bendSemi = 0.f, stripKnee = -1.f, vib = 0.f, knee = 0.f, press = 0.f;
	float aC = 0.f, rC = 0.f, pC = 0.f, outGain = 1.f, bright = 0.3f;
	/// (lot 19) Where a key held falls to, in the time of PERC DEC (set by the host): 1 = it holds,
	/// as the organ does.
	float sustain = 1.f, dC = 0.f;
	float gRound[3] = {}, gStr[3] = {}, gOboe = 0.f, gTrp = 0.f, gThin[3] = {};  // 16 8 4, moved in 5 ms
	float toRound[3] = {}, toStr[3] = {}, toOboe = 0.f, toTrp = 0.f, toThin[3] = {}, perc = 0.f, move = 0.01f;
	bool primed = false;
	struct Bus {
		core::mot::Edge e;
		float sum = 0.f;
		float take() {
			const float y = e.out(sum);
			sum = 0.f;
			return y;
		}
	};
	struct Pole {
		float s = 0.f;
		float lp(float x, float c) { return s += c * (x - s); }
	};
	Bus round[2][kOctaves], str[2], oboe, trp;
	Pole fd[2][kOctaves][3], strHp[2], strLp[2], air[2], thump[2];
	float fdC[kOctaves][3] = {}, hpC = 0.f, lpC = 0.f, thumpC = 0.f;
	core::mot::Svf reedO, reedT;
	float gO = 0.1f, gT = 0.1f;

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
		static constexpr float kSour[12] = {0.3f, -0.8f, 0.55f, -0.25f, 0.9f, -0.5f, 0.1f, 0.7f, -1.f, 0.f, -0.35f, 0.65f};
		for (int i = 0; i < 12; i++) {
			sour[i] = kSour[i];
			phase[i] = 0.083 * i;
		}
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		// [F] FD 10: three RC cells an octave, 33 k, 15 k, 33 k (taken one by one: they load each other a little, est.)
		static constexpr float kFarad[kOctaves] = {33e-9f, 15e-9f, 6.8e-9f, 3.9e-9f, 1.8e-9f, 1e-9f};
		static constexpr float kOhm[3] = {33e3f, 15e3f, 33e3f};
		for (int o = 0; o < kOctaves; o++)
			for (int c = 0; c < 3; c++)
				fdC[o][c] = 1.f - std::exp(-1.f / (kOhm[c] * kFarad[o] * sr));
		hpC = 1.f - std::exp(-1.f / (47e3f * 10e-9f * sr));  // [F] C805 10 n on R806 47 k: 339 Hz
		lpC = 1.f - std::exp(-6.2831853f * 6500.f / sr);
		thumpC = 1.f - std::exp(-6.2831853f * 25.f / sr);
		gO = core::mot::warp(1150.f, sr);  // (est.)
		gT = core::mot::warp(620.f, sr);   // (est.)
		slowCount = 0;
		primed = false;
	}
	static float seconds(float x) { return 0.0015f * std::pow(2500.f, clamp01(x)); }
	static float percSeconds(float x) { return 0.05f * std::pow(24.f, clamp01(x)); }
	static float vibHz(float x) { return 3.5f + 4.5f * clamp01(x); }
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }

	void noteOn(int key, int) {  // no velocity: a contact
		const int i = alloc.take(key, [this](int x) { return k[x].env.stage == ownpoly::Adsr::OFF; });
		k[i].key = key;
		k[i].env.on();
		k[i].perc = 1.f;
	}
	void noteOff(int key) {
		const uint32_t m = alloc.release(key);
		for (int i = 0; i < kKeys; i++)
			if (m & (1u << i))
				k[i].env.off();
	}
	void allOff() {
		for (int i = 0; i < kKeys; i++)
			if (alloc.held[i]) {
				alloc.held[i] = false;
				k[i].env.off();
			}
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	/// Shift + strip: the knee lever, and it stays.
	void strip(bool, float x) {
		if (x >= 0.f)
			stripKnee = clamp01(x);
	}
	void slow() {
		vib += vibHz(v[P_VIBRATE]) * 16.f / sr;
		vib -= std::floor(vib);
		const float vb = 0.45f * v[P_VIBRATO] * v[P_VIBRATO] * ownpoly::sin01(vib);  // semitones, on the oscillators [F]
		const float sr0 = clamp01(v[P_SOUR]);
		for (int c = 0; c < 12; c++)
			inc[c] = 8.1757989f * ownpoly::fastExp2((static_cast<float>(c) + bendSemi + v[P_TUNE] + vb + 0.14f * sr0 * sr0 * sour[c]) / 12.f) / sr;
		aC = ownpoly::coef(seconds(v[P_ATTACK]), sr);
		rC = ownpoly::coef(seconds(v[P_RELEASE]), sr);
		pC = std::exp(-1.f / (percSeconds(v[P_PERCDEC]) * sr));
		dC = 1.f - pC;  // (lot 19)
		outGain = clamp01(v[P_LEVEL]);
		bright = 1.f - std::exp(-6.2831853f * core::mot::clamp(500.f * std::pow(36.f, clamp01(v[P_BRIGHT])), 100.f, 0.4f * sr) / sr);
		move = 1.f - std::exp(-1.f / (0.005f * sr));
		knee = clamp01((stripKnee >= 0.f ? stripKnee : v[P_KNEE]) + 0.8f * press);
		const int b = iv(P_BOOST);
		float e = 0.f;
		if (b == 0) {  // the white tabs
			toRound[0] = v[P_BASS16];
			toRound[1] = v[P_FLUTE8];
			toRound[2] = v[P_FLUTE4];
			toStr[0] = v[P_STRING16];
			toStr[1] = v[P_STRING8];
			toStr[2] = v[P_STRING4];
			toOboe = v[P_OBOE8];
			toTrp = v[P_TRUMPET8];
			toThin[0] = toThin[1] = toThin[2] = 0.f;
		}
		else {  // [F] the booster alone: its footages rounded, and what the knee lets by of the thin pulse
			static constexpr uint8_t kFoot[8] = {0, 1, 2, 4, 3, 6, 5, 7};
			for (int f = 0; f < 3; f++) {
				const float on = (kFoot[b] >> f) & 1 ? 1.f : 0.f;
				toRound[f] = on;
				toStr[f] = 0.f;
				toThin[f] = 1.1f * on * knee;
			}
			toOboe = toTrp = 0.f;
		}
		for (int f = 0; f < 3; f++)
			e += toRound[f] * toRound[f] + toStr[f] * toStr[f] + toThin[f] * toThin[f];
		e += toOboe * toOboe + toTrp * toTrp;
		// many tabs at once: louder, but not eight times (the bars load each other, est.)
		const float n = 1.f / std::sqrt(0.6f + 0.55f * e);
		for (int f = 0; f < 3; f++) {
			toRound[f] *= n;
			toStr[f] *= n;
			toThin[f] *= n;
		}
		toOboe *= n;
		toTrp *= n;
		perc = 4.f * n * clamp01(v[P_PERC]);
		if (!primed) {
			primed = true;
			for (int f = 0; f < 3; f++) {
				gRound[f] = toRound[f];
				gStr[f] = toStr[f];
				gThin[f] = toThin[f];
			}
			gOboe = toOboe;
			gTrp = toTrp;
		}
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		if (--slowCount <= 0) {
			slowCount = 16;
			press += 0.05f * (p.most - press);
			slow();
		}
		for (int f = 0; f < 3; f++) {
			gRound[f] += move * (toRound[f] - gRound[f]);
			gStr[f] += move * (toStr[f] - gStr[f]);
			gThin[f] += move * (toThin[f] - gThin[f]);
		}
		gOboe += move * (toOboe - gOboe);
		gTrp += move * (toTrp - gTrp);
		for (int c = 0; c < 12; c++) {
			phase[c] += inc[c];
			if (phase[c] >= 1.0)
				phase[c] -= 1.0;
		}
		bool any = false;
		for (int i = 0; i < kKeys; i++) {
			Key& key = k[i];
			if (key.env.stage == ownpoly::Adsr::OFF)
				continue;
			const float a = sustain < 1.f ? key.env.next(aC, dC, sustain, rC) : key.env.next(aC, 0.001f, 1.f, rC);
			key.perc *= pC;
			if (key.env.stage == ownpoly::Adsr::OFF || key.key < 0) {
				alloc.held[i] = false;
				continue;
			}
			any = true;
			for (int f = 0; f < 3; f++) {
				const int n = key.key + 12 * (f - 1);  // 16' an octave under the key, 4' one over
				if (n < 0 || n > 136)
					continue;
				const int c = n % 12, o = n / 12;
				const float mul = static_cast<float>(1 << o), in = inc[c] * mul;
				if (in >= 0.4f)
					continue;  // the organ stops there too
				const float gs = a * (gStr[f] + gThin[f] + (f == 1 ? perc * key.perc : 0.f)), gr = a * gRound[f];
				const float go = f == 1 ? a * gOboe : 0.f, gt = f == 1 ? a * gTrp : 0.f;
				if (gs + gr + go + gt < 1e-6f)
					continue;
				double pd = phase[c] * static_cast<double>(1 << o);
				const float t = static_cast<float>(pd - std::floor(pd));
				// the 67 % pulse [C], no DC: 0.66 up, -1.34 down
				constexpr float W = 0.67f;
				const float y = (t < W ? 1.f : -1.f) - (2.f * W - 1.f);
				float h = 0.f, x = 0.f;
				if (t < in) {
					h = 2.f;
					x = t / in;
				}
				else if (t >= W && t - W < in) {
					h = -2.f;
					x = (t - W) / in;
				}
				const int side = c & 1;  // the generators, one card left, one right (WIDTH)
				const int oct = o - 3 < 0 ? 0 : (o - 3 > kOctaves - 1 ? kOctaves - 1 : o - 3);  // [F] 33 n under the C of 131 Hz ... 1 n from 2093 Hz
				auto put = [&](Bus& b, float g) {
					b.sum += g * y;
					if (h != 0.f)
						b.e.step(g * h, x);
				};
				if (gr > 0.f)
					put(round[side][oct], gr);
				if (gs > 0.f)
					put(str[side], gs);
				if (go > 0.f)
					put(oboe, go);
				if (gt > 0.f)
					put(trp, gt);
			}
		}
		if (!any && quiet > static_cast<int>(sr)) {  // a second after the last key: nothing left to filter
			l = r = 0.f;
			return;
		}
		quiet = any ? 0 : quiet + 1;
		// the sharp tones that have a voice of their own: two resonances for the coils of FA 10 (est.)
		reedO.step(oboe.take(), gO, 0.55f);
		reedT.step(trp.take(), gT, 0.8f);
		const float mid = 1.15f * reedO.bp + 0.25f * reedO.hp + 1.1f * reedT.bp + 0.2f * reedT.hp;
		float side[2];
		for (int s = 0; s < 2; s++) {
			float rnd = 0.f;
			for (int o = 0; o < kOctaves; o++) {
				float x = round[s][o].take();
				for (int c = 0; c < 3; c++)
					x = fd[s][o][c].lp(x, fdC[o][c]);
				rnd += x;
			}
			float x = str[s].take();
			x -= strHp[s].lp(x, hpC);
			x = strLp[s].lp(x, lpC);
			side[s] = 1.2f * rnd + 0.6f * x + 0.33f * mid;
		}
		const float w = 0.5f * (1.f - clamp01(v[P_WIDTH]));
		float out[2] = {side[0] + w * (side[1] - side[0]), side[1] + w * (side[0] - side[1])};
		const float dr = clamp01(v[P_DRIVE]), pre = 1.5f + 4.5f * dr * dr, post = 1.5f * (1.f + 0.7f * dr) / pre;
		for (int s = 0; s < 2; s++) {
			float x = air[s].lp(out[s], bright);
			x -= thump[s].lp(x, thumpC);
			// [F] the ECC83: a chord of four at DRIVE 0 stays under its bend
			const float head = 9.f - 5.f * dr;
			x = head * (ownpoly::fastTanh(pre * x / head + 0.12f * dr) - ownpoly::fastTanh(0.12f * dr)) * post * 1.15f;
			out[s] = 10.f * ownpoly::fastTanh(x * outGain * 0.1f);
		}
		l = out[0];
		r = out[1];
		if (!std::isfinite(l + r)) {
			l = r = 0.f;
			reedO.reset();
			reedT.reset();
			for (int s = 0; s < 2; s++) {
				for (int o = 0; o < kOctaves; o++)
					for (Pole& c : fd[s][o])
						c.s = 0.f;
				strHp[s].s = strLp[s].s = air[s].s = thump[s].s = 0.f;
			}
		}
	}
	int quiet = 0;
	bool valueText(int id, char* out, size_t size) const {
		switch (id) {
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_VIBRATE: std::snprintf(out, size, "%.1fHz", static_cast<double>(vibHz(v[id]))); return true;
			case P_ATTACK: case P_RELEASE: case P_PERCDEC: {
				const float s = id == P_PERCDEC ? percSeconds(v[id]) : seconds(v[id]);
				std::snprintf(out, size, s < 1.f ? "%.0fms" : "%.1fs", static_cast<double>(s < 1.f ? s * 1000.f : s));
				return true;
			}
			default: return false;
		}
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0xFA2F15Au;
		if (!rng.s)
			rng.s = 1;
		for (int t = P_BASS16; t <= P_STRING4; t++)
			v[t] = rng.uni() < 0.5f ? rng.in(0.3f, 1.f) : 0.f;
		if (v[P_FLUTE8] + v[P_OBOE8] + v[P_TRUMPET8] + v[P_STRING8] < 0.3f)
			v[rng.uni() < 0.6f ? P_FLUTE8 : P_OBOE8] = rng.in(0.6f, 1.f);  // the note itself is always there
		v[P_BOOST] = rng.uni() < 0.3f ? static_cast<float>(1 + static_cast<int>(rng.uni() * 6.999f)) : 0.f;
		if (v[P_BOOST] == 1.f || v[P_BOOST] == 3.f)
			v[P_BOOST] = 4.f;
		v[P_KNEE] = rng.in(0.1f, 0.9f);
		v[P_VIBRATO] = rng.uni() < 0.75f ? rng.in(0.15f, 0.6f) : 0.f;
		v[P_VIBRATE] = rng.in(0.3f, 0.8f);
		v[P_SOUR] = rng.in(0.15f, 0.65f);
		v[P_DRIVE] = rng.uni() < 0.4f ? rng.in(0.2f, 0.7f) : rng.in(0.f, 0.2f);
		v[P_BRIGHT] = rng.in(0.5f, 0.95f);
		v[P_WIDTH] = rng.in(0.2f, 0.8f);
		v[P_PERC] = 0.f;
		v[P_ATTACK] = 0.f;
		v[P_RELEASE] = rng.in(0.05f, 0.3f);
		switch (role) {
			case ownpoly::R_BASS:
				v[P_BASS16] = rng.in(0.8f, 1.f);
				v[P_STRING4] = v[P_FLUTE4] = 0.f;
				v[P_BOOST] = 0.f;
				v[P_VIBRATO] = 0.f;
				v[P_WIDTH] = 0.f;
				break;
			case ownpoly::R_KEYS:
			case ownpoly::R_PLUCK:
			case ownpoly::R_BELL:
				v[P_PERC] = rng.in(0.4f, 1.f);
				v[P_PERCDEC] = rng.in(0.1f, 0.5f);
				break;
			case ownpoly::R_PAD:
			case ownpoly::R_STRINGS:
			case ownpoly::R_TEXTURE:
				v[P_ATTACK] = rng.in(0.45f, 0.75f);
				v[P_RELEASE] = rng.in(0.5f, 0.8f);
				v[P_WIDTH] = rng.in(0.5f, 1.f);
				break;
			default: break;
		}
	}
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace farfisa

namespace canopee {
/// (lot 19) The added Sustain, handed to its keys.
struct FarfisaHost : OwnHost<farfisa::Engine> {
	explicit FarfisaHost(int id) : OwnHost<farfisa::Engine>(id) {}
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		e.sustain = envOf(ENV_SUSTAIN);
		OwnHost<farfisa::Engine>::process(c, p, l, r);
	}
};
inline std::unique_ptr<Host> makeFarfisaHost(int id) { return std::make_unique<FarfisaHost>(id); }
}  // namespace canopee
