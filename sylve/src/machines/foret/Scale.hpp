#pragma once
// FORÊT — TUNE in Core's key (27/10/2026: "can I tune my kick to the scale?").
// Pure C++17, nothing allocated.
//
// Each track has a switch SCALE (Device > MACHINE 3/3, the eight tracks; the
// panel's editor MACHINE:SCALE). OFF (the default, every factory kit, every
// patch of before): TUNE turns freely, as it always did. ON: the track's TUNE
// (its knob, its locks - the NOTE of a held step -, its alternate sound) is a
// degree of Core's key (root + mood, acoustic::Key): the value v holds degree
// d = round((v - 0.5) * kDegrees), 0 = the root. The engine plays the note of
// that degree; the display shows the note ("A1"), an encoder steps degree by
// degree. Core's key changes: the track keeps its degree (the root stays the
// root), so a kick line with two pitches stays in key. The pitch envelope,
// the LFO on TUNE, the pressure on TUNE and a MOD jack on TUNE still bend
// freely on top (as on HANG, BOWL, KALIMBA).
//
// THE NOTE IS THE PITCH THE DRUM SETTLES AT: the tail of a kick, after its
// sweep, the frequency its body rings at once the pitch envelope of the
// circuit (the 808's 4 ms of Q43, the 909's ENV5, a tom's bend, a skin's
// tension glide) has gone. That is what clashes with a bass. pitchOf() gives
// it as a function of TUNE for every voice that has one, read from the code
// of lib/Voices.hpp, lib/Instruments.hpp and Acoustic.hpp, and measured on
// renders (tests/test_foret_scale.cpp: the zero crossings of the steady part
// of the tail, interpolated, over a few hundred milliseconds):
//   law EXP  hz = a * 2^((TUNE - 0.5) * 2b / 12)   (+/- b semitones)
//     808 BD 49.5 Hz +/-6 (the bridged-T at rest, R165 + R166)
//     808 CLAVES 2526 Hz +/-6
//     909 BD 54.0 Hz +/-6 (1.5 V into 36 Hz/V; P.TIME, its CTRL 1, only
//            lengthens the sweep: a short DECAY ends the note a few cents
//            sharp, before it settles)
//     78 BD 62.5, 78 HI BONGO 600, 78 LOW BONGO 400, 78 LOW CONGA 208,
//            78 CLAVES 2630 Hz, +/-6
//     606 BD 60, 606 LOW TOM 131.8, 606 HI TOM 205.6 Hz, +/-6
//     FM DRUM 155.6 Hz +/-30 (27.5 Hz .. 880 Hz: the carrier; RATIO and
//            INDEX add partials, the note stays the carrier's)
//     DRUMSYNT 113.1 Hz +/-30 (20 .. 640 Hz; BEND only sweeps the attack)
//     UDU 105 Hz +/-12 (BEND, its CTRL 1 and the pressure, lowers it while
//            held: that one breaks the tuning), ACOUSTIC CLAVES 2450 Hz +/-12
//   law LIN  hz = a + (b - a) * TUNE (the 808 toms and congas, their tune pot
//     in series; the 909 toms, a voltage): 808 LT 80..100, MT 120..160, HT
//     and LC 165..220, MC 250..310, HC 370..455 Hz; 909 LT 39.3..78.5, MT
//     47.9..95.8, HT 58.8..117.4 Hz (VCO-2, the fundamental). BEND (the 909
//     toms' CTRL 2) keeps a 909 tom sharp for half a second: at 0 it is in
//     tune; the 808's BEND only bends the attack.
//   law ROOT TABLA NA: already on Core's root, TUNE in semitones (+/-12); ON,
//     the degrees of the key around it.
//   law GE   TABLA GE: 80 Hz +/-12, raised by GLIDE (its CTRL 2: 5 semitones
//     at 1, reached in 0.15 s): the note counts it; BEND (CTRL 1, the
//     pressure) raises it while held.
//   law KEYED HANG, BOWL, KALIMBA: already in the key (NOTE): the switch
//     changes nothing.
//   law NONE the voices with no definite pitch: the snares, the hats, the
//     cymbals, the claps, the noises, the rims (a clipped chord of three
//     short rings), the cowbells (two oscillators a tritone apart), the
//     skins of the ACOUSTIC family whose partials are not harmonic (darbuka,
//     djembe, bendir, riqq, cajón), the wood block (its slot's air under
//     the bar): the switch does nothing there, the display says "--".
// The range stays what TUNE does today: a degree whose note is out of the
// voice's travel is not offered (the encoder stops, a value out of it plays
// the nearest degree in it). The root is the one nearest the middle of the
// voice's travel (TUNE 0.5).
#include "Pattern.hpp"
#include "../../core/Tuning.hpp"  // (2026-11-17, SONS3 jeu) TUNING

#include <cmath>
#include <cstdio>

namespace foret {
namespace scale {

/// How TUNE gives the pitch a voice settles at.
enum Law : uint8_t { LAW_NONE, LAW_EXP, LAW_LIN, LAW_ROOT, LAW_GE, LAW_KEYED };
struct Pitch {
	uint8_t law = LAW_NONE;
	float a = 0.f, b = 0.f;  // EXP: Hz at 0.5, +/- semitones; LIN: Hz at 0 and at 1
	bool bells = false;  // (relecture) AGOGO: CTRL 2 past its middle is the bell a fourth over
	bool readsC2() const { return law == LAW_GE || bells; }
	bool pitched() const { return law != LAW_NONE && law != LAW_KEYED; }
};

/// The TUNE of a track ON: degree d is the value 0.5 + d / kDegrees (+/-20
/// degrees: five octaves of a pentatonic mood, the FM DRUM's travel).
constexpr float kDegrees = 40.f;
constexpr int kDegreeMax = 20;

inline float midiOf(float hz) { return 69.f + 12.f * std::log2(hz / 440.f); }
inline float hzOf(float midi) { return 440.f * std::exp2((midi - 69.f) / 12.f); }

/// What TUNE does to an instrument (lib::Instrument, or acousticInstrument()).
inline Pitch pitchOf(int instrument) {
	Pitch p;
	auto exp = [&](float hz, float semis) {
		p.law = LAW_EXP;
		p.a = hz;
		p.b = semis;
	};
	auto lin = [&](float lo, float hi) {
		p.law = LAW_LIN;
		p.a = lo;
		p.b = hi;
	};
	// (2026-11-03) A voice of Variants.hpp with a pitch (kicks, basses, toms,
	// wood): its circuit's law through what the variant does to TUNE (its
	// value at the knob's middle, its span, its octave); the others none.
	// (2026-11-04) SAMPLE: TUNE is +-24 semitones around the file as recorded,
	// taken as a C (SampleVoice.hpp).
	if (isSample(instrument)) {
		exp(261.6256f, 24.f);
		return p;
	}
	if (isPerc(instrument)) {  // (SONS4) the PERCUSSION block: its toms, drums and bells around their pitch; TIMPANI and CHIMES in the key already
		perc::PitchLaw l = perc::pitchLaw(percKind(instrument));
		if (l.law == 1)
			exp(l.hz, l.semis);
		else if (l.law == 2)
			p.law = LAW_KEYED;
		p.bells = percKind(instrument) == perc::AGOGO;
		return p;
	}
	if (isBia(instrument)) {  // (ultime) the Basimilus: +-2 octaves around C2 (BASS) or C4 (ALTO)
		exp(biaDef(instrument).range == bia::BASS ? 65.40639f : 261.6256f, 24.f);
		return p;
	}
	if (isVariant(instrument)) {
		const variant::Def& d = variantDef(instrument);
		Pitch b = pitchOf(d.base);
		if (!variant::pitchedSound(d) || (b.law != LAW_EXP && b.law != LAW_LIN))
			return p;
		float s = variant::tuneSpanOf(d), t0 = d.set[0], o = std::exp2(d.octave);
		p.law = b.law;
		if (b.law == LAW_EXP) {
			p.a = b.a * o * std::exp2((t0 - 0.5f) * b.b / 6.f);
			p.b = b.b * s;
		}
		else {
			p.a = o * (b.a + (b.b - b.a) * (t0 - 0.5f * s));
			p.b = o * (b.a + (b.b - b.a) * (t0 + 0.5f * s));
		}
		return p;
	}
	if (isAcoustic(instrument)) {
		switch (instrument - kAcousticFirst) {
			case acoustic::TABLA_NA: p.law = LAW_ROOT; p.a = 60.f; p.b = 12.f; break;
			case acoustic::TABLA_GE: p.law = LAW_GE; p.a = 80.f; p.b = 12.f; break;
			case acoustic::HANG:
			case acoustic::BOWL:
			case acoustic::KALIMBA: p.law = LAW_KEYED; break;
			case acoustic::UDU: exp(105.f, 12.f); break;
			case acoustic::CLAVES: exp(2450.f, 12.f); break;
			default: break;
		}
		return p;
	}
	// The 909's oscillators: Hz per volt of the bass drum (its integrator 47k
	// 33 nF, thresholds 47k / 147k of Vsat) and of the toms' VCO-2.
	const float bd909 = 1.f / (4.f * lib::kSat909 * (47.f / 147.f) * 47e3f * 33e-9f);
	switch (instrument) {
		case lib::I808_BD: exp(49.5f, 6.f); break;
		case lib::I808_LT: lin(80.f, 100.f); break;
		case lib::I808_MT: lin(120.f, 160.f); break;
		case lib::I808_HT:
		case lib::I808_LC: lin(165.f, 220.f); break;
		case lib::I808_MC: lin(250.f, 310.f); break;
		case lib::I808_HC: lin(370.f, 455.f); break;
		case lib::I808_CL: exp(2526.f, 6.f); break;
		case lib::I909_BD: exp(1.5f * bd909, 6.f); break;
		case lib::I909_LT: lin(1.705f * lib::vcoGain909(33e-9f), 3.409f * lib::vcoGain909(33e-9f)); break;
		case lib::I909_MT: lin(1.705f * lib::vcoGain909(27e-9f), 3.409f * lib::vcoGain909(27e-9f)); break;
		case lib::I909_HT: lin(1.705f * lib::vcoGain909(22e-9f), 3.409f * lib::vcoGain909(22e-9f)); break;
		case lib::I78_BD: exp(62.5f, 6.f); break;
		case lib::I78_HB: exp(600.f, 6.f); break;
		case lib::I78_LB: exp(400.f, 6.f); break;
		case lib::I78_LC: exp(208.f, 6.f); break;
		case lib::I78_CL: exp(2630.f, 6.f); break;
		case lib::I606_BD: exp(60.f, 6.f); break;
		case lib::I606_LT: exp(131.8f, 6.f); break;
		case lib::I606_HT: exp(205.6f, 6.f); break;
		case lib::ISYN_FM: exp(27.5f * std::exp2(2.5f), 30.f); break;
		case lib::ISYN_DRUM: exp(20.f * std::exp2(2.5f), 30.f); break;
		default: break;
	}
	return p;
}
inline Pitch pitchOfVoice(int voice) { return pitchOf(voiceInstrument(voice)); }

/// The Hz a voice settles at for a free TUNE `tune` (c2: its CTRL 2, which
/// TABLA GE's GLIDE adds), in Core's key `k` (TABLA NA's root).
inline float hzAt(const Pitch& p, float tune, const acoustic::Key& k, float c2) {
	tune = clampF(tune, 0.f, 1.f);
	switch (p.law) {
		case LAW_EXP: return p.a * std::exp2((tune - 0.5f) * 2.f * p.b / 12.f);
		case LAW_LIN: return p.a + (p.b - p.a) * tune;
		case LAW_ROOT: return acoustic::noteHz(p.a + static_cast<float>(k.root) + static_cast<float>(std::lround((tune - 0.5f) * 2.f * p.b)));
		case LAW_GE: return p.a * std::exp2((tune - 0.5f) * 2.f * p.b / 12.f + 5.f * clampF(c2, 0.f, 1.f) / 12.f);
		default: return 0.f;
	}
}
/// And back: the free TUNE that settles at `hz` (0..1).
inline float tuneAt(const Pitch& p, float hz, const acoustic::Key& k, float c2) {
	if (!(hz > 0.f))
		return 0.5f;
	float t = 0.5f;
	switch (p.law) {
		case LAW_EXP: t = 0.5f + 12.f * std::log2(hz / p.a) / (2.f * p.b); break;
		case LAW_LIN: t = (hz - p.a) / (p.b - p.a); break;
		case LAW_ROOT: t = 0.5f + (std::round(midiOf(hz)) - p.a - static_cast<float>(k.root)) / (2.f * p.b); break;
		case LAW_GE: t = 0.5f + (std::log2(hz / p.a) - 5.f * clampF(c2, 0.f, 1.f) / 12.f) * 12.f / (2.f * p.b); break;
		default: break;
	}
	return clampF(t, 0.f, 1.f);
}

/// A degree of the key as a MIDI note, `rootMidi` its degree 0 (as keyNote).
inline int degreeNote(const acoustic::Key& k, int rootMidi, int d) {
	int size = k.size < 1 || k.size > acoustic::Key::kMax ? 7 : k.size;
	int oct = d >= 0 ? d / size : -((-d + size - 1) / size);
	int i = d - oct * size;
	return rootMidi + 12 * oct + k.semis[i];
}
inline int degreeOf(float v) { return static_cast<int>(std::lround((v - 0.5f) * kDegrees)); }
inline float degreeValue(int d) { return clampF(0.5f + static_cast<float>(d) / kDegrees, 0.f, 1.f); }

/// The degrees a voice reaches in a key: its root (MIDI), the lowest and
/// the highest degree whose note is in the travel of TUNE.
struct Range {
	int root = 60, lo = 0, hi = 0;
	bool any = false;
	int clamp(int d) const { return d < lo ? lo : (d > hi ? hi : d); }
};
inline Range rangeOf(const Pitch& p, const acoustic::Key& k, float c2) {
	Range r;
	if (!p.pitched())
		return r;
	float m0 = midiOf(hzAt(p, 0.5f, k, c2));
	float mLo = midiOf(hzAt(p, 0.f, k, c2)) - 0.02f, mHi = midiOf(hzAt(p, 1.f, k, c2)) + 0.02f;
	int root = ((k.root % 12) + 12) % 12;
	r.root = root + 12 * static_cast<int>(std::lround((m0 - static_cast<float>(root)) / 12.f));
	for (int d = -kDegreeMax; d <= kDegreeMax; d++) {
		float m = static_cast<float>(degreeNote(k, r.root, d));
		if (m < mLo || m > mHi)
			continue;
		if (!r.any || d < r.lo)
			r.lo = d;
		if (!r.any || d > r.hi)
			r.hi = d;
		r.any = true;
	}
	return r;
}
/// (relecture) The high bell of the AGOGO: the note of the key nearest a fourth over the low one's.
inline int highBell(const acoustic::Key& k, int low) {
	const int size = k.size < 1 || k.size > acoustic::Key::kMax ? 7 : k.size, root = ((k.root % 12) + 12) % 12;
	int best = 0, far = 99;
	for (int i = 0; i < size; i++) {
		const int e = ((k.semis[i] + root - low - 5) % 12 + 18) % 12 - 6;  // -6 .. 5
		if ((e < 0 ? -e : e) < far) {
			far = e < 0 ? -e : e;
			best = e;
		}
	}
	return low + 5 + best;
}
/// The free TUNE of degree value `v` (a track ON): the note of its degree,
/// kept in the voice's travel. A voice with no pitch: `v` as it is.
inline float freeTune(const Pitch& p, float v, const acoustic::Key& k, float c2) {
	Range r = rangeOf(p, k, c2);
	if (!r.any)
		return v;
	const bool high = p.bells && c2 >= 0.5f;
	const int note = degreeNote(k, r.root, r.clamp(degreeOf(v)));
	float m = static_cast<float>(high ? highBell(k, note) : note);
	m = 60.f + core::tuning::semis(m - 60.f, ((k.root % 12) + 12) % 12);  // (2026-11-17, SONS3 jeu) Core's tuning
	return tuneAt(p, hzOf(high ? m - 5.f : m), k, c2);  // (TUNE is the low bell's)
}
/// The MIDI note a degree value plays (-1: no pitch).
inline int degreeMidi(const Pitch& p, float v, const acoustic::Key& k, float c2) {
	Range r = rangeOf(p, k, c2);
	if (!r.any)
		return -1;
	const int note = degreeNote(k, r.root, r.clamp(degreeOf(v)));
	return p.bells && c2 >= 0.5f ? highBell(k, note) : note;
}
/// The degree whose note is nearest `hz`, in the voice's travel.
inline int nearestDegree(const Pitch& p, float hz, const acoustic::Key& k, float c2) {
	Range r = rangeOf(p, k, c2);
	if (!r.any || !(hz > 0.f))
		return 0;
	float m = midiOf(hz);
	int best = r.lo;
	float far = 1e9f;
	for (int d = r.lo; d <= r.hi; d++) {
		float e = std::fabs(static_cast<float>(degreeNote(k, r.root, d)) - m);
		if (e < far - 1e-4f) {
			far = e;
			best = d;
		}
	}
	return best;
}
/// A free TUNE into the degree value of its nearest note (a track turned ON).
inline float toDegree(const Pitch& p, float tune, const acoustic::Key& k, float c2) {
	if (!p.pitched())
		return tune;
	return degreeValue(nearestDegree(p, hzAt(p, tune, k, c2), k, c2));
}
/// One degree up or down from degree value `v`, within the travel.
inline float stepDegree(const Pitch& p, float v, int delta, const acoustic::Key& k, float c2) {
	Range r = rangeOf(p, k, c2);
	if (!r.any)
		return v;
	return degreeValue(r.clamp(r.clamp(degreeOf(v)) + (delta > 0 ? 1 : -1)));
}

/// "A1", "C#2" (MIDI 69 = A4).
inline void noteName(int midi, char* out, size_t size) {
	static const char* const kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
	int n = ((midi % 12) + 12) % 12;
	int oct = (midi - n) / 12 - 1;
	std::snprintf(out, size, "%s%d", kNames[n], oct);
}

/// Two keys the same (root, mood).
inline bool sameKey(const acoustic::Key& a, const acoustic::Key& b) {
	if (a.root != b.root || a.size != b.size)
		return false;
	for (int i = 0; i < a.size && i < acoustic::Key::kMax; i++)
		if (a.semis[i] != b.semis[i])
			return false;
	return true;
}

}  // namespace scale
}  // namespace foret
