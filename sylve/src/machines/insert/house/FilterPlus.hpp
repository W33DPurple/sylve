#pragma once
// (corr console, A5, 14/12) FILTER+: the insert FILTER with a MODE (LP, BP, HP,
// NOTCH), a CLEAN filter (a plain state-variable filter, 12 and 24 dB) and the
// nine filters of RACINE that FILTER lacks. Free of <rack.hpp>.
//
// FILTER keeps its eight settings and its sound to the bit (an insert has eight
// settings at most: core/Insert.hpp kInsertParams); FILTER+ is its sister in the
// Filters family: CUTOFF, RESO, MODEL, MODE, ENV, RATE, DEPTH, DRIVE (its LFO a
// sine). Each circuit plays only the outputs it has:
//   LADDER, 303, JUPITER, PROPHET, POLYSIX, ODYSSEY, LOPASS G, BELGRAD  LP
//   MS-20      LP, HP (the same Korg 35 cell at its high-pass input, as its HPF)
//   POLIVOKS   LP, BP (its switch)
//   SEM        LP, BP, HP, NOTCH (its four outputs; NOTCH = LP + HP)
//   WASP       LP, BP, HP (the circuit's three taps)
//   CLEAN 12 / CLEAN 24   the four (24: two cells, Butterworth at RESO 0)
//   FORMANT  BP ; HP 24  HP ; BANDPASS  BP
// A MODE the circuit does not have: its own mode plays, the display says it
// ("LP only"), nothing is faked. The six of FILTER are FILTER's own cells
// (housefx::ModelFilter: in LP the same sound as FILTER); the nine of RACINE are
// RACINE's adapters (racine::BodyFilter), not copied.
#include "Filters.hpp"
#include "../../racine/Filters.hpp"

namespace housefx {

constexpr const char* kLabelsModelPlus[] = {"LADDER",  "303",     "MS-20",   "POLIVOKS", "SEM",     "WASP",
                                            "CLEAN 12", "CLEAN 24", "JUPITER", "PROPHET",  "POLYSIX", "ODYSSEY",
                                            "LOPASS G", "FORMANT", "HP 24",   "BANDPASS", "BELGRAD",
                                            "HP 12",    "BP 12",
                                            "NOTCH",    "COMB+",    "COMB-",   "VOWEL",    "MORPH",   "SCREAM",  "SYNTHI"};
enum ModelPlus {
	P_LADDER, P_303, P_MS20, P_POLIVOKS, P_SEM, P_WASP,  // FILTER's, in its order
	P_CLEAN12, P_CLEAN24,
	P_JUPITER, P_PROPHET, P_POLYSIX, P_ODYSSEY, P_LPG, P_FORMANT, P_HP24, P_BANDPASS, P_BELGRAD,  // RACINE's
	// (lot2012 onde) a high-pass and a band-pass by their names (CLEAN 12's cell in
	// that mode alone): "no HP in the insert" (the owner, on CANOPEE)
	P_HP12, P_BP12,
	// (corrfiltres, manques § 3) the ones the list missed, through RACINE's body too (racine/ExtraFilters.hpp)
	P_NOTCH, P_COMBP, P_COMBM, P_VOWEL, P_MORPH, P_SCREAM, P_SYNTHI,
	kModelsPlus
};
/// (lot2012 onde) The models of before: MODEL as a MOD target, a lock, a lane
/// keeps their scale (core/Insert.hpp insertNormSteps).
constexpr int kModelsPlusOld = P_BELGRAD + 1;
/// (corrfiltres) The models of lot2012 restes (InsertState::modelScale: "fpw=1").
constexpr int kModelsPlus19 = P_BP12 + 1;
/// One of RACINE's bodies (racine::BodyFilter).
constexpr bool plusBody(int m) { return (m >= P_JUPITER && m <= P_BELGRAD) || (m >= P_NOTCH && m < kModelsPlus); }
/// CLEAN 12's cell (CLEAN 12, HP 12, BP 12).
constexpr bool plusClean12(int m) { return m == P_CLEAN12 || m == P_HP12 || m == P_BP12; }
static_assert(sizeof(kLabelsModelPlus) / sizeof(kLabelsModelPlus[0]) == kModelsPlus, "a label per model");
constexpr const char* kLabelsFMode[] = {"LP", "BP", "HP", "NOTCH"};
enum FMode { FM_LP, FM_BP, FM_HP, FM_NOTCH, kFModes };

/// The modes model `m` has, a bit each (1 << FM_x).
inline unsigned plusModes(int m) {
	switch (m) {
		case P_MS20: return 1u << FM_LP | 1u << FM_HP;
		case P_POLIVOKS: return 1u << FM_LP | 1u << FM_BP;
		case P_SEM:
		case P_CLEAN12:
		case P_CLEAN24: return 0xFu;
		case P_WASP: return 1u << FM_LP | 1u << FM_BP | 1u << FM_HP;
		case P_FORMANT:
		case P_BANDPASS: return 1u << FM_BP;
		case P_HP24:
		case P_HP12: return 1u << FM_HP;
		case P_VOWEL:
		case P_BP12: return 1u << FM_BP;
		case P_NOTCH: return 1u << FM_NOTCH;
		default: return 1u << FM_LP;
	}
}
/// The mode that plays: `mode` when model `m` has it, else its own (the first it has).
inline int plusModePlayed(int m, int mode) {
	unsigned b = plusModes(m);
	if (mode >= 0 && mode < kFModes && ((b >> mode) & 1u))
		return mode;
	for (int k = 0; k < kFModes; k++)
		if ((b >> k) & 1u)
			return k;
	return FM_LP;
}
/// RACINE's filter type of model `m` (P_JUPITER..P_BELGRAD).
inline int plusRacineType(int m) {
	switch (m) {
		case P_JUPITER: return racine::FT_JUPITER;
		case P_PROPHET: return racine::FT_PROPHET;
		case P_POLYSIX: return racine::FT_POLYSIX;
		case P_ODYSSEY: return racine::FT_ODYSSEY;
		case P_LPG: return racine::FT_LPG;
		case P_FORMANT: return racine::FT_FORMANT;
		case P_HP24: return racine::FT_HP24;
		case P_BANDPASS: return racine::FT_BANDPASS;
		case P_NOTCH: return racine::FT_NOTCH;
		case P_COMBP: return racine::FT_COMBP;
		case P_COMBM: return racine::FT_COMBM;
		case P_VOWEL: return racine::FT_VOWEL;
		case P_MORPH: return racine::FT_MORPH;
		case P_SCREAM: return racine::FT_SCREAM;
		case P_SYNTHI: return racine::FT_SYNTHI;
		default: return racine::FT_BELGRAD;
	}
}

// (corr2 console, A6, U15 / U16) The level of each model and mode, matched on pink
// noise at FILTER+'s factory settings (CUTOFF 0.6, RESO 0.3) to CLEAN 12 in the same
// mode (tools/corr2_console_fplus_probe.cpp `gains`): the 303 no longer drops the
// track by 15 dB. And RACINE's bodies held just under their own oscillation (`caps`:
// RESO 1 rings out under -60 dBFS in 300 ms once the sound stops; the 2 s guard
// below stays as the last resort). FILTER+ is new (14/12): its level changes for the
// patches made since, FILTER keeps its sound to the bit.
// Linear and signed, [model][mode played]; a mode a model does not have: 1 (never played).
constexpr float kPlusGain[kModelsPlus][kFModes] = {
#include "FilterPlusGains.inc"
};
/// RESO's top for RACINE's bodies (P_JUPITER..P_BELGRAD): RESO x this.
constexpr float kPlusBodyReso[kModelsPlusOld - P_JUPITER] = {
#include "FilterPlusCaps.inc"
};
/// (corrfiltres) RESO's top for model `m`, a body: the clean ones do not ring on their own (1).
constexpr float kPlusScreamReso = 0.625f, kPlusSynthiReso = 0.702f;  // -62 dBFS 300 ms after the sound, less 0.01
inline float plusBodyReso(int m) {
	return m >= P_JUPITER && m <= P_BELGRAD ? kPlusBodyReso[m - P_JUPITER] : m == P_SCREAM ? kPlusScreamReso : m == P_SYNTHI ? kPlusSynthiReso : 1.f;
}
/// (corr2 console, A5) Samples each model delays its sound by at 48 kHz (wide open,
/// tools/finale2_effets.cpp fpalign: the peak of the cross-correlation), the dry
/// side of MIX as late: no comb under 100 % (HP 24 was -49.7 dB at 8 kHz).
constexpr int kPlusLag48[kModelsPlus] = {
#include "FilterPlusLags.inc"
};
inline int plusLatency(int m, float sr) {
	m = m < 0 ? 0 : (m >= kModelsPlus ? kModelsPlus - 1 : m);
	float k = sr / 48000.f;
	int n = static_cast<int>(kPlusLag48[m] * (k < 1.f ? 1.f : k) + 0.5f);
	return n < 0 ? 0 : n;
}

/// A clean state-variable cell (trapezoidal, Zavalishin / Simper): the four outputs.
struct CleanSvf {
	float ic1 = 0.f, ic2 = 0.f;
	void reset() { ic1 = ic2 = 0.f; }
	float process(float x, float g, float k, int mode) {
		float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		float lp = v2, bp = v1, hp = x - k * v1 - v2;
		switch (mode) {
			case FM_BP: return bp * k;  // unity at its peak
			case FM_HP: return hp;
			case FM_NOTCH: return lp + hp;
			default: return lp;
		}
	}
};

/// One side of FILTER+: only the model chosen runs.
struct PlusCell {
	int model = -1, mode = FM_LP;
	float sr = 48000.f;
	ModelFilter house;
	racine::BodyFilter body;
	CleanSvf clean[2];
	float gHz = -1.f, g = 0.f;
	void setSampleRate(float rate) {
		sr = rate;
		house.setSampleRate(rate);
		body.setSampleRate(rate);
		gHz = -1.f;
		reset();
	}
	void reset() {
		house.reset();
		body.reset();
		clean[0].reset();
		clean[1].reset();
	}
	void choose(int m, int md) {
		m = m < 0 ? 0 : (m >= kModelsPlus ? kModelsPlus - 1 : m);
		md = plusModePlayed(m, md);
		if (m == model && md == mode)
			return;
		model = m;
		mode = md;
		if (m <= P_WASP) {
			house.mode = md;
			house.model = m;
			house.reset();
		}
		else if (plusBody(m)) {
			body.choose(plusRacineType(m));
			body.reset();
		}
		clean[0].reset();
		clean[1].reset();
	}
	float process(float x, float hz, float reso) {
		if (model <= P_WASP)
			return house.process(x, hz, reso);
		if (plusBody(model))
			return body.process(x, hz, reso);
		x = std::isfinite(x) ? clampf(x, -30.f, 30.f) : 0.f;
		float f = clampf(hz, 10.f, 0.45f * sr);
		if (f != gHz) {
			gHz = f;
			g = std::tan(kPi * f / sr);
		}
		float r = clampf(reso, 0.f, 1.f);
		float y;
		if (plusClean12(model))
			y = clean[0].process(x, g, 1.4142136f - 1.38f * r, mode);
		else  // Butterworth 4 poles at RESO 0 (k 1.848 and 0.765), the resonance on the second
			y = clean[1].process(clean[0].process(x, g, 1.847759f, mode), g, 0.765367f - 0.745f * r, mode);
		if (!std::isfinite(y)) {
			reset();
			y = 0.f;
		}
		return y;
	}
};

/// FILTER+: as FILTER (house/Filters.hpp FilterBox), its cutoff moved by the
/// level of what comes in (ENV) and by a sine on the tempo (RATE, DEPTH).
/// (corr2 console, A4) Two pairs of cells: a MODEL or a MODE changed while it plays,
/// the pair that played goes on 15 ms while the other (the new model, from rest)
/// comes in, crossfaded (each at its level); then only one pair runs (no cost at
/// rest). A change asked during the crossfade waits for its end (an encoder
/// turned fast: one model every 15 ms).
struct FilterPlus {
	PlusCell f[2];
	PlusCell g[2];   // (corr2 console, A4) the pair that leaves (or the one that comes)
	int xf = 0, xfLen = 720;
	bool gIn = false;  // the new pair is g (true) or f (false): the one that plays when xf ends
	Follower env;
	SyncLfo lfo;
	float sr = 48000.f;
	// (fusion) RACINE's bodies whistle on their own from mid RESO (an instrument's VCA
	// closes them; an insert has none): after 2 s of nothing in, their ring fades in
	// 50 ms and the cells are emptied (FILTER+ at the top rang 40 s, test_sons4_effets).
	// A sound in opens them again (2 ms). The house models: Insert's fbguard, as in FILTER.
	int silent = 0;
	float open = 1.f;
	void setSampleRate(float rate) {
		sr = rate;
		f[0].setSampleRate(rate);
		f[1].setSampleRate(rate);
		g[0].setSampleRate(rate);
		g[1].setSampleRate(rate);
		xfLen = static_cast<int>(0.015f * rate);
		xf = 0;
		gIn = false;
		env.set(0.003f, 0.12f, rate);
	}
	/// The pair that plays (or comes in).
	PlusCell* live() { return gIn ? g : f; }
	PlusCell* gone() { return gIn ? f : g; }
	/// (corr2 console, A5) The model whose delay the dry side waits for (the new one).
	int modelPlayed() const { return (gIn ? g : f)[0].model; }
	void reset() {
		f[0].reset();
		f[1].reset();
		g[0].reset();
		g[1].reset();
		xf = 0;
		env.reset();
		lfo.reset();
		silent = 0;
		open = 1.f;
	}
	/// q: CUTOFF, RESO, MODEL, MODE, ENV, RATE, DEPTH, DRIVE.
	void process(float& l, float& r, const float* q, const TempoClock& clock, bool mono) {
		int m = pos(q[2], kModelsPlus), md = pos(q[3], kFModes);
		{  // (corr2 console, A4) a change while it plays: crossfaded
			PlusCell* c = live();
			const int mm = m < 0 ? 0 : (m >= kModelsPlus ? kModelsPlus - 1 : m);
			if (xf == 0 && (c[0].model != mm || c[0].mode != plusModePlayed(mm, md))) {
				if (c[0].model < 0) {  // the first sample: nothing to leave
					c[0].choose(m, md);
					c[1].choose(m, md);
				}
				else {
					gIn = !gIn;
					PlusCell* n = live();
					n[0].choose(m, md);
					n[1].choose(m, md);
					n[0].reset();
					n[1].reset();
					xf = xfLen > 1 ? xfLen : 1;
				}
			}
		}
		PlusCell* const cn = live();
		PlusCell* const co = gone();
		m = cn[0].model;
		float e = std::min(1.f, env.process(0.5f * (std::fabs(l) + std::fabs(r))) / 5.f);
		float wave = q[6] > 0.f ? lfo.value(clock.phase(kSyncBeats[pos(q[5], kSyncCount)]), W_SINE) : 0.f;
		float oct = 10.f * q[0] + 6.f * bipolar(q[4]) * e + 3.f * q[6] * wave;
		float hz = 20.f * std::exp2(clampf(oct, -1.f, 10.2f));
		float drive = 1.f + 3.f * q[7] * q[7];
		float back = 1.f / (1.f + 0.5f * q[7]);
		const bool body = plusBody(m) || (xf > 0 && plusBody(co[0].model));
		if (body) {  // (fusion)
			if (std::fabs(l) + std::fabs(r) > 1e-4f) {
				silent = 0;
				open = open + 1.f / (0.002f * sr) < 1.f ? open + 1.f / (0.002f * sr) : 1.f;  // 2 ms back
			}
			else if (silent < static_cast<int>(2.f * sr))
				silent++;
			else if (open > 0.f) {
				open -= 1.f / (0.05f * sr);
				if (open <= 0.f) {
					open = 0.f;
					f[0].reset();
					f[1].reset();
					g[0].reset();
					g[1].reset();
				}
			}
		}
		const float xl = l * drive, xr = r * drive;
		auto run = [&](PlusCell* c, float& ol, float& orr) {
			const int cm = c[0].model;
			const float rs = plusBody(cm) ? q[1] * plusBodyReso(cm) : q[1];  // (corr2 console, A6)
			const float lv = gainOf(cm, c[0].mode);
			ol = lv * back * c[0].process(xl, hz, rs);
			orr = mono ? ol : lv * back * c[1].process(xr, hz, rs);
		};
		run(cn, l, r);
		if (xf > 0) {  // (corr2 console, A4) the pair that leaves, faded out
			float ol, orr;
			run(co, ol, orr);
			const float t = static_cast<float>(xf) / static_cast<float>(xfLen > 1 ? xfLen : 1);  // 1 -> 0
			l += t * (ol - l);
			r += t * (orr - r);
			if (--xf == 0) {
				co[0].reset();
				co[1].reset();
			}
		}
		if (body && open < 1.f) {
			l *= open;
			r *= open;
		}
	}
	/// (corr2 console, A6) The level of model `m` in mode `md` (linear, its sign:
	/// WASP's cell turns the sound over, a MIX under 100 % hollowed it).
	static float gainOf(int m, int md) {
		return m < 0 || m >= kModelsPlus || md < 0 || md >= kFModes ? 1.f : kPlusGain[m][md];
	}
};

}  // namespace housefx
