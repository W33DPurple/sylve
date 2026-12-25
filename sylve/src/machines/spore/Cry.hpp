#pragma once
// SPORE (v2-spore, 23/11): THE CRY, THE DIRT AND THE SPACE, the stages that
// make the lead scream. Pure C++17, no Rack header (tests/test_spore.cpp).
//
// The voice of SPORE is four stages: the SOURCE (a family of Bodies.hpp: the
// body, its filter and its envelopes), then the CRY mixed into it, then the
// DIRT, then the SPACE (Engine.hpp calls them in that order). Every control
// is a param of the sound (Params.hpp S_CRY..S_DIRTTYPE, A and B in between by
// the morph) or of the machine (M_CRYRATE, M_CRUSH, M_SPACE).
//
// THE CRY
//   LARSEN   a feedback loop tuned to the note: a delay of one period of the
//            note, a band-pass in the loop on a harmonic that climbs as it
//            screams (the 2nd, the 3rd, the 4th), the loop's own saturation
//            (tanh): over a gain of 1 it runs away and holds a howl at the
//            harmonic, as a microphone in front of its speaker. Let go (the
//            gate falls), the loop loses 0.85 of its gain: it dies in a few
//            tens of milliseconds, never a drone left behind.
//   SIREN    the pitch up and down on Core's tempo (CRY RATE: 1 bar .. 1/32),
//            up to an octave over the note (rising first, as a siren).
//   FORMANT  three band-passes in parallel on the formants of a vowel (U O A
//            E I, a singer's: Peterson & Barney's means, raised a little for a
//            scream), the vowel opening with SCREAM and the pressure and
//            swinging at CRY RATE, the peaks narrower as it screams.
//   METAL    four resonators tuned to the note at the ratios of a free bar
//            (1, 2.756, 5.404, 8.933: Rayleigh), struck by the voice, ringing
//            longer as METAL rises (BIA METAL's idea, on the note).
//   DIVE     the pitch falls after each attack, deeper and slower as DIVE
//            rises (up to three octaves): the dive bomb.
//   CRY chooses the one SCREAM pushes; FEEDBACK (the larsen), METAL and DIVE
//   are each a cry of their own on top, whatever CRY is. The pressure of the
//   pad pushes the larsen and the cry that SCREAM drives.
// THE GESTURES (the top row of pads in Note, held: on while held, back when
// let go; Shift + pad = it stays): SCREECH (the scream at its top: SCREAM and
// the larsen up, the dirt with them), DIVE (the pitch dives two octaves over
// a beat), SIREN (the siren at its depth, on CRY RATE), OCT+ (an octave up),
// FEEDBACK (the larsen runs away), STUTTER (the voice cut on CRY RATE twice
// as fast), METAL (the resonators struck), CHOKE (the voice cut at once; the
// echo and the space ring on). Each comes and goes over 12 ms (no click).
// THE DIRT
//   DIRT and DIRT TYPE: a second drive after the body's own (core/Drive.hpp,
//   the types of the lot drives: HARD by default, RECTIFY, DIGITAL, FUZZ,
//   FOLD, STACK...), level-compensated by core::drive; CRUSH (the machine's):
//   the word cut short (12 bits down to 3) and the rate held (up to 1/25).
// THE LEVEL: the cries and the dirt change the colour, not the loudness. What
// comes out of them is held at most 2 dB over what went in (the energy of
// each over 150 ms, the gain smoothed): SCREAM, METAL, the larsen and the dirt
// at the top are as loud as the voice alone, a little more; a larsen left
// ringing after the note dies with the note (ORAGE's auto-gain idea).
// THE SPACE (the machine's SPACE): SPORE's own reverb, a feedback delay
// network of four lines (Householder, Jot), its decay and its damping on the
// knob, after the echo; 0 = nothing runs.
#include "Params.hpp"
#include "Sources.hpp"  // srcs::Svf
#include "../../core/Drive.hpp"

#include <cmath>
#include <cstdint>
#include <vector>

namespace spore {

// --- the gestures of the top row ---------------------------------------------------------
enum SporeGesture : int { SPG_SCREECH, SPG_DIVE, SPG_SIREN, SPG_OCT, SPG_FEEDBACK, SPG_STUTTER, SPG_METAL, SPG_CHOKE, SPG_COUNT };
constexpr const char* kSporeGestureNames[SPG_COUNT] = {"SCREECH", "DIVE", "SIREN", "OCT+", "FEEDBK", "STUTTER", "METAL", "CHOKE"};

/// The controls of the cry as they play (A and B in between), and what the
/// machine knows at this sample.
struct CrySet {
	int cry = CRY_NONE;
	float scream = 0.f, feedback = 0.f, metal = 0.f, dive = 0.f, dirt = 0.f;
	int dirtType = core::drive::DT_HARD;
	int rate = 3;
	float crush = 0.f, space = 0.f;
	float pressure = 0.f;
	uint8_t gestures = 0;  // bit g = SporeGesture g held
	float bpm = 120.f;
	double beat = -1.0;    // Core's clock in quarter notes (< 0: stopped)
};

/// The vowels of FORMANT (Hz): U O A E I.
constexpr float kVowelF[5][3] = {{320.f, 870.f, 2300.f}, {500.f, 1000.f, 2600.f}, {800.f, 1300.f, 2800.f},
                                 {600.f, 2000.f, 2900.f}, {330.f, 2500.f, 3300.f}};
constexpr float kVowelGain[3] = {1.f, 0.7f, 0.45f};
constexpr float kMetalRatio[4] = {1.f, 2.756f, 5.404f, 8.933f};
constexpr float kMetalGain[4] = {1.f, 0.55f, 0.35f, 0.2f};

struct Cry {
	float sr = 48000.f, dt = 1.f / 48000.f;
	float g[SPG_COUNT] = {};  // each gesture's ramp, 0..1
	// pitch
	float diveT = 10.f;   // seconds since the attack
	float diveHeld = 0.f; // the DIVE gesture's fall, 0..1
	float sirenPh = 0.f, stutPh = 0.f, formPh = 0.f;
	// larsen
	std::vector<float> line;
	int mask = 0, w = 0;
	srcs::Svf loopBp;
	float loopHz = -1.f, loopGain = 0.f, larsenEnv = 0.f;
	// formant
	srcs::Svf form[3];
	int formCount = 0;
	float formAmt = 0.f;
	// metal
	srcs::Svf metalR[4];
	float metalHz = -1.f, metalQ = -1.f, metalAmt = 0.f;
	// choke, stutter
	float choke = 1.f, stut = 1.f;
	// dirt
	core::drive::Set dirtSet;
	core::drive::Stage dirtStage;
	bool dirtOn = false;
	// the level
	float eIn = 0.f, eOut = 0.f, agc = 1.f;
	float lpIn = 0.f, lpOut = 0.f, kwCoef = 0.2f;  // the detectors' brightness (BS.1770's shelf, roughly)
	// crush
	int crushHold = 0;
	float crushHeld = 0.f;
	// space
	static constexpr int kLines = 4;
	std::vector<float> rv[kLines];
	int rvLen[kLines] = {}, rvMask = 0, rvW = 0;
	float rvLp[kLines] = {};
	float spaceAmt = 0.f;
	int spaceTail = 0;

	/// Allocates (the lines): from the constructor of the module and its
	/// onSampleRateChange, never from the audio loop.
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dt = 1.f / sr;
		// the larsen: a period of the lowest note (20 Hz) at the rate
		int need = static_cast<int>(sr / 20.f) + 4, n = 1;
		while (n < need)
			n <<= 1;
		line.assign(static_cast<size_t>(n), 0.f);
		mask = n - 1;
		kwCoef = 1.f - std::exp(-2.f * 3.14159265f * 1700.f / sr);
		// the space: four lines of 29.7 .. 43.7 ms (x1.6 at the top of SPACE)
		static const float kMs[kLines] = {29.7f, 37.1f, 41.1f, 43.7f};
		int rneed = static_cast<int>(sr * 0.0437f * 1.7f) + 4, rn = 1;
		while (rn < rneed)
			rn <<= 1;
		for (int i = 0; i < kLines; i++) {
			rv[i].assign(static_cast<size_t>(rn), 0.f);
			rvLen[i] = static_cast<int>(sr * kMs[i] * 0.001f);
		}
		rvMask = rn - 1;
		loopHz = metalHz = -1.f;
		reset();
	}
	void reset() {
		for (float& v : line)
			v = 0.f;
		w = 0;
		for (int i = 0; i < kLines; i++) {
			for (float& v : rv[i])
				v = 0.f;
			rvLp[i] = 0.f;
		}
		rvW = 0;
		loopBp.reset();
		for (auto& f : form)
			f.reset();
		for (auto& m : metalR)
			m.reset();
		for (float& v : g)
			v = 0.f;
		diveT = 10.f;
		diveHeld = 0.f;
		loopGain = larsenEnv = 0.f;
		formAmt = metalAmt = 0.f;
		choke = stut = 1.f;
		dirtStage.reset();
		dirtOn = false;
		eIn = eOut = 0.f;
		lpIn = lpOut = 0.f;
		agc = 1.f;
		crushHold = 0;
		crushHeld = 0.f;
		spaceTail = 0;
	}

	static float beatSeconds(float bpm) { return 60.f / (bpm > 20.f ? bpm : 120.f); }
	/// The phase (0..1) of a cycle of `beats` quarter notes: on Core's clock while
	/// it runs, free otherwise (`ph` advanced).
	float cyclePhase(float& ph, float beats, const CrySet& s) const {
		if (s.beat >= 0.0) {
			double c = s.beat / static_cast<double>(beats);
			ph = static_cast<float>(c - std::floor(c));
			return ph;
		}
		ph += dt / (beats * beatSeconds(s.bpm));
		ph -= std::floor(ph);
		return ph;
	}

	/// The gestures move (once a sample, before pitchOffset).
	void gestures(uint8_t held) {
		const float k = dt / 0.012f;
		for (int i = 0; i < SPG_COUNT; i++) {
			float to = (held >> i) & 1u ? 1.f : 0.f;
			g[i] += to > g[i] ? std::min(k, to - g[i]) : std::max(-k, to - g[i]);
		}
	}

	/// What the cries add to the pitch at this sample (volts): DIVE after the
	/// attack, the DIVE gesture, the SIREN, OCT+.
	float pitchOffset(const CrySet& s, bool attack) {
		if (attack)
			diveT = 0.f;
		else if (diveT < 10.f)
			diveT += dt;
		float semis = 0.f;
		float d = clampf(s.dive + (s.cry == CRY_DIVE ? s.scream : 0.f), 0.f, 1.f);
		if (d > 0.001f) {
			float tau = 0.06f + 0.5f * d;
			float fall = 1.f - std::exp(-diveT / tau);
			semis -= 36.f * d * std::sqrt(d) * fall;
		}
		// the DIVE gesture: two octaves over a beat while held, back in 30 ms
		if ((s.gestures >> SPG_DIVE) & 1u)
			diveHeld = std::min(1.f, diveHeld + dt / beatSeconds(s.bpm));
		else
			diveHeld = std::max(0.f, diveHeld - dt / 0.03f);
		semis -= 24.f * diveHeld * diveHeld;
		float sd = clampf((s.cry == CRY_SIREN ? s.scream : 0.f) + 0.8f * g[SPG_SIREN], 0.f, 1.f);
		if (sd > 0.001f) {
			float ph = cyclePhase(sirenPh, kCryRateBeats[clampi(s.rate, 0, kCryRates - 1)], s);
			semis += 12.f * sd * (0.5f - 0.5f * std::cos(srcs::kTwoPi * ph));
		}
		semis += 12.f * g[SPG_OCT];
		return semis / 12.f;
	}

	/// The voice through the cry and the dirt. `noteVolts`: the pitch the body
	/// plays (1 V/oct, 0 V = C4, the cry's offset in it), `gate`: a note held.
	float process(float x, float noteVolts, bool gate, const CrySet& s) {
		const float screech = g[SPG_SCREECH];
		const float scream = clampf(s.scream + 0.6f * screech, 0.f, 1.f);
		const float hz = clampf(261.6256f * std::exp2(clampf(noteVolts, -6.f, 6.f)), 15.f, 0.4f * sr);
		float y = x;

		// CHOKE: the voice out in 3 ms, back in 3 ms.
		{
			float to = 1.f - g[SPG_CHOKE];
			choke += (to - choke) * std::min(1.f, dt / 0.003f);
			y *= choke;
		}

		const float dry = y;  // the voice before the cries: the level they are held to
		// LARSEN
		{
			float want = clampf(s.feedback + (s.cry == CRY_LARSEN ? scream : 0.f) + 0.5f * s.pressure * (s.feedback > 0.f || s.cry == CRY_LARSEN ? 1.f : 0.f)
			                        + 0.85f * g[SPG_FEEDBACK] + 0.5f * screech,
			                    0.f, 1.2f);
			// over 1 from 0.62: the larsen runs away (its band-pass is 1 at its peak)
			float gain = 1.6f * want * (gate ? 1.f : 0.15f);
			loopGain += (gain - loopGain) * std::min(1.f, dt / 0.01f);
			if (loopGain > 1e-4f || larsenEnv > 1e-5f) {
				// a harmonic of the note (the comb of one period rings on them all): the
				// 2nd, the 3rd past half, the 4th at the top or under SCREECH
				float harm = want < 0.5f ? 2.f : (want < 0.85f && screech < 0.5f ? 3.f : 4.f);
				float bpHz = clampf(hz * harm, 40.f, 0.42f * sr);
				if (std::fabs(bpHz - loopHz) > 0.5f) {
					loopHz = bpHz;
					loopBp.set(bpHz, 3.f + 6.f * want, sr);
				}
				float period = clampf(sr / hz, 2.f, static_cast<float>(mask - 2));
				float rd = static_cast<float>(w) - period;
				int i0 = static_cast<int>(std::floor(rd));
				float fr = rd - static_cast<float>(i0);
				float a = line[static_cast<size_t>(i0 & mask)], b = line[static_cast<size_t>((i0 + 1) & mask)];
				float back = a + (b - a) * fr;
				float fb = 5.f * loopGain * std::tanh(1.5f * loopBp.bp(0.2f * back)) / 1.5f;
				float yl = y + fb;
				line[static_cast<size_t>(w)] = yl;
				w = (w + 1) & mask;
				larsenEnv += (std::fabs(fb) - larsenEnv) * 0.001f;
				y = yl;
			}
			else {
				line[static_cast<size_t>(w)] = y;
				w = (w + 1) & mask;
			}
		}

		// FORMANT
		{
			float want = s.cry == CRY_FORMANT ? clampf(scream + 0.4f * s.pressure, 0.f, 1.f) : 0.f;
			formAmt += (want - formAmt) * std::min(1.f, dt / 0.01f);
			if (formAmt > 1e-4f) {
				if (--formCount <= 0) {
					formCount = 32;
					float ph = cyclePhase(formPh, kCryRateBeats[clampi(s.rate, 0, kCryRates - 1)], s);
					float v = clampf(0.15f + 0.7f * formAmt + 0.25f * std::sin(srcs::kTwoPi * ph) + 0.3f * screech, 0.f, 1.f) * 4.f;
					int i = clampi(static_cast<int>(v), 0, 3);
					float f = v - static_cast<float>(i);
					float q = 6.f + 10.f * formAmt;
					for (int k = 0; k < 3; k++)
						form[k].set(kVowelF[i][k] + (kVowelF[i + 1][k] - kVowelF[i][k]) * f, q * (1.f + 0.3f * k), sr);
				}
				float wet = 0.f;
				for (int k = 0; k < 3; k++)
					wet += kVowelGain[k] * form[k].bp(y);
				y = y * (1.f - 0.75f * formAmt) + 2.6f * formAmt * wet;
			}
		}

		// METAL
		{
			float want = clampf(s.metal + (s.cry == CRY_METAL ? scream : 0.f) + 0.8f * g[SPG_METAL], 0.f, 1.f);
			metalAmt += (want - metalAmt) * std::min(1.f, dt / 0.01f);
			if (metalAmt > 1e-4f) {
				float q = 40.f + 260.f * metalAmt;
				if (std::fabs(hz - metalHz) > 0.5f || std::fabs(q - metalQ) > 2.f) {
					metalHz = hz;
					metalQ = q;
					for (int k = 0; k < 4; k++)
						metalR[k].set(std::min(hz * kMetalRatio[k], 0.44f * sr), q, sr);
				}
				float wet = 0.f;
				for (int k = 0; k < 4; k++)
					if (hz * kMetalRatio[k] < 0.44f * sr)
						wet += metalR[k].bp(y) * kMetalGain[k];
				y += 0.45f * std::sqrt(q) * metalAmt * wet;  // the ring builds with its Q (the band-passes are 1 at their peak)
			}
		}

		// STUTTER: the voice cut on CRY RATE twice as fast
		if (g[SPG_STUTTER] > 1e-4f) {
			float ph = cyclePhase(stutPh, 0.5f * kCryRateBeats[clampi(s.rate, 0, kCryRates - 1)], s);
			float to = ph < 0.5f ? 1.f : 0.f;
			stut += (to - stut) * std::min(1.f, dt / 0.002f);
			y *= 1.f - g[SPG_STUTTER] * (1.f - stut);
		}
		else
			stut = 1.f;

		// THE DIRT
		float dirt = clampf(s.dirt + 0.35f * screech, 0.f, 1.f);
		if (dirt > 0.001f) {
			if (!dirtOn) {
				dirtStage.reset();
				dirtOn = true;
			}
			dirtSet.set(s.dirtType, dirt, sr);
			y = 5.f * dirtStage.process(0.2f * y, dirtSet);
		}
		else
			dirtOn = false;
		// THE LEVEL: at most +2 dB over the voice, whatever the cries add.
		{
			// what is over 1.7 kHz counts 4 dB more, as the ear (and LUFS) count it
			const float ce = std::min(1.f, dt / 0.15f);
			lpIn += (dry - lpIn) * kwCoef;
			lpOut += (y - lpOut) * kwCoef;
			float kIn = dry + 0.6f * (dry - lpIn), kOut = y + 0.6f * (y - lpOut);
			eIn += (kIn * kIn - eIn) * ce;
			eOut += (kOut * kOut - eOut) * ce;
			float want = 1.f;
			if (eOut > 1e-6f && eIn > 1e-9f)
				want = std::min(1.f, 1.26f * std::sqrt(eIn / eOut));
			else if (eOut > 1e-6f)
				want = 0.f;  // the voice is gone, the cries ring on: they go with it
			want = std::max(want, 0.05f);
			agc += (want - agc) * std::min(1.f, dt / 0.03f);
			y *= agc;
		}
		if (s.crush > 0.001f) {
			float c = clampf(s.crush, 0.f, 1.f);
			int hold = 1 + static_cast<int>(c * c * 24.f);
			if (--crushHold <= 0) {
				crushHold = hold;
				float q = std::exp2(11.f - 8.5f * c);
				crushHeld = std::round(clampf(y * 0.1f, -1.f, 1.f) * q) / q * 10.f;
			}
			y = crushHeld;
		}
		if (!std::isfinite(y)) {
			reset();
			y = 0.f;
		}
		return y;
	}

	/// THE SPACE: the mono sound in, its reverb out on two sides (added after the
	/// echo). Nothing runs at 0 once the tail is gone.
	void space(float in, float amount, float& l, float& r) {
		l = r = 0.f;
		amount = clampf(amount, 0.f, 1.f);
		spaceAmt += (amount - spaceAmt) * std::min(1.f, dt / 0.02f);
		if (spaceAmt < 1e-4f && spaceTail <= 0)
			return;
		spaceTail = spaceAmt > 1e-4f ? static_cast<int>(sr * 6.f) : spaceTail - 1;
		float size = 0.8f + 0.8f * spaceAmt;
		float fbk = 0.72f + 0.2f * spaceAmt;
		float damp = 0.35f - 0.15f * spaceAmt;
		float o[kLines];
		for (int i = 0; i < kLines; i++) {
			int len = static_cast<int>(static_cast<float>(rvLen[i]) * size);
			o[i] = rv[i][static_cast<size_t>((rvW - len) & rvMask)];
			rvLp[i] += (o[i] - rvLp[i]) * (1.f - damp);
			o[i] = rvLp[i];
		}
		// Householder: x - (2/N) sum
		float sum = 0.5f * (o[0] + o[1] + o[2] + o[3]);
		float feed = 0.25f * in * spaceAmt;
		for (int i = 0; i < kLines; i++)
			rv[i][static_cast<size_t>(rvW)] = fbk * (o[i] - sum) + feed;
		rvW = (rvW + 1) & rvMask;
		l = 1.2f * (o[0] + o[2]) * std::sqrt(spaceAmt);
		r = 1.2f * (o[1] + o[3]) * std::sqrt(spaceAmt);
	}
};

}  // namespace spore
