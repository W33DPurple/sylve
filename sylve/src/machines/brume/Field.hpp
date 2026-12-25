#pragma once
// BRUME: the harmonic field. Pure C++17.
//
// A column of pads is a layer, a row is what the pad adds to the layer's drone,
// counted from the layer's root (Core's key, in the layer's octave):
//
//   scale mode (equal temperament, in Core's key and mood), bottom to top:
//     root, fifth, octave, tenth (the third an octave up), twelfth (the
//     fifth an octave up), fourteenth (the seventh an octave up), two
//     octaves, the ninth two octaves up. In a seven-note mood they are the
//     degrees 0, 4, 7, 9, 11, 13, 14, 15; in the pentatonic one the degrees
//     that come nearest: 0, 3, 5, 7, 8, 9, 10, 11 (root, fifth, octave,
//     tenth, twelfth, thirteenth, two octaves, two octaves and a second).
//     Rows 0-2 are the same in every mood: root, fifth, octave.
//   partials mode (just intonation): row n is partial n + 1 of the harmonic
//     series on the root (1 to 8), or 9 to 16 with the layer's PARTIALS set
//     to 9-16. The ratios are exact: partial 7 is 31 cents under the minor
//     seventh of equal temperament, 11 half way between F and F#.
#include "../../core/ChordFollow.hpp"
#include "../../theory/Theory.hpp"
#include "Params.hpp"

#include <cmath>
#include <cstdio>

namespace brume {

constexpr float kC4Hz = 261.6256f;
/// The octave of each layer's root when its OCTAVE is 0: the two deep layers
/// (the slow oscillators and the spectral resonator) an octave under the
/// strings and the resonators, the grains and the noise in the middle.
constexpr int kHomeOctave[kLayers] = {-2, -1, -1, -2, 0, -1, 0, -1};

constexpr int kScaleRows7[kRows] = {0, 4, 7, 9, 11, 13, 14, 15};
constexpr int kScaleRows5[kRows] = {0, 3, 5, 7, 8, 9, 10, 11};
/// Semitones (from C4) of the layer's root.
inline float rootSemis(int root, int layer, int octave) {
	return static_cast<float>(root + 12 * (kHomeOctave[layer & 7] + octave));
}

/// The pitch of a pad in scale mode, semitones from C4 (whole).
inline int scaleSemis(const theory::Scale& s, int root, int layer, int octave, int row) {
	// (GAMMES) A scale that is not stacked: its notes that play those parts.
	const int* rows = s.size >= 7 || !s.stacked ? kScaleRows7 : kScaleRows5;
	return root + 12 * (kHomeOctave[layer & 7] + octave) + theory::degreeToSemitone(s, theory::chordStep(s, 0, rows[row & 7]));
}

/// The partial a pad stands for in partials mode.
constexpr int partialOf(int row, int bank) { return (row & 7) + 1 + (bank ? 8 : 0); }

/// The frequency of a pad.
inline float padHz(const theory::Scale& s, int root, int layer, int octave, int row, bool partials, int bank) {
	if (partials) {
		float rootHz = kC4Hz * std::exp2(rootSemis(root, layer, octave) / 12.f);
		return rootHz * static_cast<float>(partialOf(row, bank));
	}
	return kC4Hz * std::exp2(static_cast<float>(scaleSemis(s, root, layer, octave, row)) / 12.f);
}

/// Equal-tempered semitones (from C4) of a frequency, as a real number.
inline float semisOf(float hz) { return 12.f * std::log2(hz / kC4Hz); }

/// Cents that a partial lies away from the nearest equal-tempered note
/// (partial 7: -31.2, 11: -48.7, 13: +40.5 ...).
inline float partialCents(int n) {
	float c = 1200.f * std::log2(static_cast<float>(n));
	return c - 100.f * std::round(c / 100.f);
}

/// (2026-11-30) An interval by its real size in semitones, not by its row: the
/// rows add other intervals in the moods of five or six notes.
inline void intervalName(int semis, char* out, size_t size) {
	static const char* const names[25] = {"root", "min 2nd", "2nd", "min 3rd", "3rd", "4th", "tritone", "5th", "min 6th", "6th",
	                                      "min 7th", "7th", "8ve", "min 9th", "9th", "min 10th", "10th", "11th", "tritone+8", "12th",
	                                      "min 13th", "13th", "min 14th", "14th", "2 oct"};
	if (semis >= 0 && semis <= 24)
		std::snprintf(out, size, "%s", names[semis]);
	else if (semis > 24 && semis <= 36)
		std::snprintf(out, size, "%s+8", names[semis - 12]);
	else
		std::snprintf(out, size, "%+d st", semis);
}

/// A pad that plays the key's root, at any octave.
inline bool isTonicPad(const theory::Scale& s, int row, bool partials, int bank) {
	if (partials) {
		int n = partialOf(row, bank);
		return (n & (n - 1)) == 0;  // 1, 2, 4, 8, 16
	}
	return theory::floorMod(scaleSemis(s, 0, 0, 0, row), 12) == 0;
}

/// What a pad plays: "C5  min 10th", or "G5 -31c  partial 7" in partials mode.
inline void padName(const theory::Scale& s, int root, int layer, int octave, int row, bool partials, int bank, char* out, size_t size) {
	int base = root + 12 * (kHomeOctave[layer & 7] + octave);
	if (partials) {
		int n = partialOf(row, bank);
		int semis = base + static_cast<int>(std::lround(12.f * std::log2(static_cast<float>(n))));
		int cents = static_cast<int>(std::lround(partialCents(n)));
		char off[12] = "";
		if (cents <= -5 || cents >= 5)
			std::snprintf(off, sizeof(off), " %+dc", cents);
		std::snprintf(out, size, "%s%d%s  partial %d", theory::noteName(theory::floorMod(semis, 12)), 4 + theory::floorDiv(semis, 12), off, n);
		return;
	}
	int semis = scaleSemis(s, root, layer, octave, row);
	char what[16];
	intervalName(semis - base, what, sizeof(what));
	std::snprintf(out, size, "%s%d  %s", theory::noteName(theory::floorMod(semis, 12)), 4 + theory::floorDiv(semis, 12), what);
}

// --- (2026-12-01) the KEYS view: a keyboard in key for one layer ------------------
/// A note of a layer chosen on the keyboard is kept as a step of the scale (so
/// it follows the key and the mood), counted from the layer's root: key = step
/// + 1, 0 = the field's own note of that row (every patch of before).
constexpr int kKeyRowSteps = 3;  // a row up = three steps of the scale
// (lot0712) 4 * 12: the CHROMATIC layout reaches step 43 of a scale of twelve
// notes (it was 7 * 3 + 8 = 29, IN KEY's top; a patch of before holds no more).
constexpr int kKeyMax = 4 * 12;
constexpr uint8_t keyOfPad(int row, int col) { return static_cast<uint8_t>(row * kKeyRowSteps + col + 1); }
// (lot0712) The CHROMATIC layout, CHANT's and Keys' (ChantCore padPitch): a pad
// to the right = a semitone, a row up = a fourth (five). The bottom left pad is
// the layer's root, as IN KEY.
constexpr int kChromaRowSemis = 5;
constexpr int chromaOffsetOfPad(int row, int col) { return row * kChromaRowSemis + col; }
/// The key (step + 1) of the note `offset` semitones above the layer's root, 0 = not in the scale.
inline int keyOfOffset(const theory::Scale& s, int offset) {
	const int oct = theory::floorDiv(offset, 12), pc = theory::floorMod(offset, 12);
	for (int i = 0; i < s.size; i++)
		if (s.semis[i] == pc)
			return oct * s.size + i + 1;
	return 0;
}
// --- (lot 0812C, C7) the field on a chord ----------------------------------------
/// Where the field of a layer stands: on degree `degree` of the mood (its
/// chord: root, fifth, octave, tenth... of that degree, in the mood), `semis`
/// further (a chord root out of the mood), its notes snapped onto `snap`
/// (TONES) or only those grinding a half step against it (`pedal`).
struct FieldShift {
	int degree = 0;
	int semis = 0;
	uint16_t snap = 0;
	bool pedal = false;
	bool moves() const { return degree != 0 || semis != 0 || snap != 0; }
};
/// The field of layer `layer`: on its atmosphere's chord (`atmosDegree`, 0 =
/// the key's root, as before), or, a chord heard on the harmony bus
/// (CANOPEE's) and `mode` not OFF, on that chord: ROOT the field moves (the
/// nearest way) so that its root is the chord's; TONES and then each note on
/// the nearest note of the chord; PEDAL the deep layers (L1, L4: their home
/// two octaves down) hold the key's root, only a note that grinds goes onto
/// the chord, the others as ROOT. `mode`: core::ChordFollowMode (STYLE
/// resolved by the machine before).
inline FieldShift fieldShift(const theory::Scale& s, int root, int atmosDegree, int mode, const core::ChordNow& ch, int layer) {
	FieldShift f;
	f.degree = atmosDegree;
	if (mode <= core::CF_OFF || mode >= core::CF_STYLE || !ch.on || !(ch.mask & 0xFFF))
		return f;
	if (mode == core::CF_PEDAL && kHomeOctave[layer & 7] <= -2) {
		f.degree = 0;
		f.snap = ch.mask;
		f.pedal = true;
		return f;
	}
	const int r = theory::floorMod(root, 12);
	const int d = core::chordDegreeOf(s, r, ch.root);
	if (d >= 0) {
		f.degree = s.semis[d] <= 6 ? d : d - s.size;
	}
	else {
		f.degree = 0;
		int off = theory::floorMod(ch.root - r, 12);
		f.semis = off > 6 ? off - 12 : off;
	}
	if (mode == core::CF_TONES)
		f.snap = ch.mask;
	return f;
}
/// A pitch (semitones from C4) of the field moved by `f`: `fieldSemis` is
/// the note on the field's own degree, `keyRoot` the key's root pitch class.
inline int fieldSnap(int semis, const FieldShift& f, int keyRoot) {
	if (!(f.snap & 0xFFF))
		return semis;
	if (!f.pedal)
		return core::chordSnap(semis, f.snap);
	int pc = theory::floorMod(semis, 12);
	if (pc == theory::floorMod(keyRoot, 12) || ((f.snap >> pc) & 1u))
		return semis;
	bool grinds = ((f.snap >> theory::floorMod(pc + 1, 12)) & 1u) || ((f.snap >> theory::floorMod(pc - 1, 12)) & 1u);
	return grinds ? core::chordSnap(semis, f.snap) : semis;
}
/// The pitch of a pad in scale mode on the field moved by `f`.
inline int scaleSemisOn(const theory::Scale& s, int root, int layer, int octave, int row, const FieldShift& f) {
	if (!f.moves())
		return scaleSemis(s, root, layer, octave, row);
	const int* rows = s.size >= 7 || !s.stacked ? kScaleRows7 : kScaleRows5;
	int semis = root + 12 * (kHomeOctave[layer & 7] + octave) + f.semis
	            + theory::degreeToSemitone(s, f.degree + theory::chordStep(s, theory::floorMod(f.degree, s.size), rows[row & 7]));
	return fieldSnap(semis, f, root);
}
/// Semitones from C4 of the note `key` (1 ..) of a layer.
inline int keySemis(const theory::Scale& s, int root, int layer, int octave, int key) {
	return root + 12 * (kHomeOctave[layer & 7] + octave) + theory::degreeToSemitone(s, key - 1);
}
/// "C5  min 10th".
inline void keyName(const theory::Scale& s, int root, int layer, int octave, int key, char* out, size_t size) {
	int semis = keySemis(s, root, layer, octave, key);
	char what[16];
	intervalName(semis - keySemis(s, root, layer, octave, 1), what, sizeof(what));
	std::snprintf(out, size, "%s%d  %s", theory::noteName(theory::floorMod(semis, 12)), 4 + theory::floorDiv(semis, 12), what);
}

}  // namespace brume
