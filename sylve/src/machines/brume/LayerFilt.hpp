#pragma once
// (lot2012 filtres) Each layer's own filter past its Tone (core/OwnFilter.hpp):
// MODEL 0 = the Tone as it always was (every patch, atmosphere and bank entry
// of before), 1..19 = the cells of FILTER+ at the Tone's cutoff, with RESO.
// Kept in each atmosphere (it comes half way through a morph, as the pulse),
// in the patch ("lfilt" lines), the Undo, the bank's text. Pure C++17.
#include "../../core/OwnFilter.hpp"
#include "../../core/SoundShape.hpp"  // (29/12)
#include "Params.hpp"

#include <string>

namespace brume {

struct LayerFilt {
	float model[kLayers] = {};  // whole numbers, 0..core::kOwnFilters - 1
	float reso[kLayers] = {core::kOwnFilterReso, core::kOwnFilterReso, core::kOwnFilterReso, core::kOwnFilterReso,
	                       core::kOwnFilterReso, core::kOwnFilterReso, core::kOwnFilterReso, core::kOwnFilterReso};
	// (lot2012 restes3) XFM: the layer's pitch moved by its neighbour's sound (1<>2, 3<>4,
	// 5<>6, 7<>8), 0..1 (0 = as before). Kept with the filter (atmospheres, morph, Undo,
	// bank, patch: "lxfm" lines of their own, after "lfilt").
	float xfm[kLayers] = {};
	// (corrfiltres, M13) ENV: the layer's level moves its MODEL's cutoff, -1..1 (0 = as
	// before; FILTER+'s ENV). Kept as XFM: "lfenv" lines of their own, after "lxfm".
	float env[kLayers] = {};
	// (29/12) What every sound can have (core/SoundShape.hpp): the envelope of its filter (the Tone's
	// too), DECAY and SUSTAIN between its Swell and its Release, a drive, a fold. At rest: as before.
	// Kept as XFM: "lshape" lines of their own, the last.
	core::shape::Set shape[kLayers];
};
/// The settings of core::shape a layer shows (its attack is its Swell, its release its Release).
constexpr int kLayerShape[] = {core::shape::SH_FAMT, core::shape::SH_FATK, core::shape::SH_FDEC, core::shape::SH_FSUS, core::shape::SH_FREL,
                               core::shape::SH_DEC, core::shape::SH_SUS, core::shape::SH_DRIVE, core::shape::SH_DTYPE, core::shape::SH_DPLACE,
                               core::shape::SH_FOLD, core::shape::SH_FSYM, core::shape::SH_FLEVEL, core::shape::SH_FVEL, core::shape::SH_FPLACE, core::shape::SH_FTYPE};
constexpr int kLayerShapes = static_cast<int>(sizeof(kLayerShape) / sizeof(int));
static_assert(kLayers == 8, "one RESO default per layer");
constexpr int kLayerFiltFloats = 2 * kLayers;
/// (lot2012 restes3) Any XFM on (written to the text only then).
inline bool layerXfmUsed(const LayerFilt& f) {
	for (float x : f.xfm)
		if (x != 0.f)
			return true;
	return false;
}
/// (corrfiltres) Any ENV on (written to the text only then).
inline bool layerFenvUsed(const LayerFilt& f) {
	for (float x : f.env)
		if (x != 0.f)
			return true;
	return false;
}
/// (29/12) A layer on the Tone (no MODEL): its ENV, and its RESO past the rest, were not heard before.
/// What a text of before holds of them sleeps (layerToneRest(), once it is read); a text of now says them
/// again after all the rest: "ltone" e1..e8 r1..r8 (only when there is one).
inline bool layerOnTone(const LayerFilt& f, int l) { return core::ownFilterModel(f.model[l]) == 0; }
constexpr int kLayerToneFloats = 2 * kLayers;
inline bool layerToneUsed(const LayerFilt& f) {
	for (int l = 0; l < kLayers; l++)
		if (layerOnTone(f, l) && (f.env[l] != 0.f || f.reso[l] > core::kOwnFilterReso))
			return true;
	return false;
}
inline void layerToneRest(LayerFilt& f) {
	for (int l = 0; l < kLayers; l++)
		if (layerOnTone(f, l)) {
			f.env[l] = 0.f;
			if (f.reso[l] > core::kOwnFilterReso)
				f.reso[l] = core::kOwnFilterReso;
		}
}
inline void layerToneTo(const LayerFilt& f, float* v) {
	for (int l = 0; l < kLayers; l++) {
		v[l] = f.env[l];
		v[kLayers + l] = f.reso[l];
	}
}
inline void layerToneFrom(LayerFilt& f, const float* v) {
	for (int l = 0; l < kLayers; l++)
		if (layerOnTone(f, l)) {
			const float e = v[l], r = v[kLayers + l];
			f.env[l] = std::isfinite(e) ? (e < -1.f ? -1.f : (e > 1.f ? 1.f : e)) : 0.f;
			f.reso[l] = std::isfinite(r) ? (r < 0.f ? 0.f : (r > 1.f ? 1.f : r)) : core::kOwnFilterReso;
		}
}
/// (29/12) Any shape on (written to the text only then).
inline bool layerShapeUsed(const LayerFilt& f) {
	for (const core::shape::Set& s : f.shape)
		if (!s.plain())
			return true;
	return false;
}
constexpr int kShapePlace = 64;  // a place in the text: layer * 64 + core::shape::Ctl
static_assert(core::shape::SH_COUNT <= kShapePlace, "a place a setting");
/// " n place value place value...": the settings not at rest.
inline void layerShapeTo(const LayerFilt& f, std::string& out) {
	std::string all;
	char b[40];
	int n = 0;
	for (int l = 0; l < kLayers; l++)
		for (int i = 0; i < core::shape::SH_COUNT; i++)
			if (f.shape[l].v[i] != core::shape::kDefs[i].def) {
				std::snprintf(b, sizeof(b), " %d %.5g", l * kShapePlace + i, static_cast<double>(f.shape[l].v[i]));
				all += b;
				n++;
			}
	std::snprintf(b, sizeof(b), " %d", n);
	out += b;
	out += all;
}
template <class Num>
inline void layerShapeFrom(LayerFilt& f, Num&& num) {
	for (core::shape::Set& s : f.shape)
		s.rest();
	const int n = static_cast<int>(num());
	for (int k = 0; k < n && k < kLayers * core::shape::SH_COUNT; k++) {
		const int at = static_cast<int>(num());
		const float v = static_cast<float>(num());
		if (at >= 0 && at < kLayers * kShapePlace && at % kShapePlace < core::shape::SH_COUNT)
			f.shape[at / kShapePlace].v[at % kShapePlace] = core::shape::clampCtl(at % kShapePlace, v);
	}
}
inline float clampFenv(float x) { return std::isfinite(x) ? (x < -1.f ? -1.f : (x > 1.f ? 1.f : x)) : 0.f; }
inline float clampXfm(float x) { return std::isfinite(x) ? (x < 0.f ? 0.f : (x > 1.f ? 1.f : x)) : 0.f; }
/// Anything but the Tone of before (written to the text only then).
inline bool layerFiltUsed(const LayerFilt& f) {
	for (int l = 0; l < kLayers; l++)
		if (core::ownFilterModel(f.model[l]) != 0 || f.reso[l] != core::kOwnFilterReso)
			return true;
	return false;
}
inline void layerFiltTo(const LayerFilt& f, float* v) {
	for (int l = 0; l < kLayers; l++) {
		v[2 * l] = f.model[l];
		v[2 * l + 1] = f.reso[l];
	}
}
inline void layerFiltFrom(LayerFilt& f, const float* v) {
	for (int l = 0; l < kLayers; l++) {
		f.model[l] = static_cast<float>(core::ownFilterModel(v[2 * l]));
		float r = v[2 * l + 1];
		f.reso[l] = std::isfinite(r) ? (r < 0.f ? 0.f : (r > 1.f ? 1.f : r)) : core::kOwnFilterReso;
	}
}
/// Where the voyage's locks and the jacks name them: past the doses (kRefDose,
/// BrumeEngine.hpp), the surface's numbers (PushBrume.hpp S_FMODEL0, S_FRESO0).
constexpr int kSurfFiltModel0 = 110, kSurfFiltReso0 = kSurfFiltModel0 + kLayers;
constexpr int kSurfFiltXfm0 = kSurfFiltReso0 + kLayers;  // (lot2012 restes3)
constexpr int kSurfFiltEnv0 = kSurfFiltXfm0 + kLayers;  // (corrfiltres)
// Follow ENV in the same order as the shape cells of the panel.
constexpr int kSurfShape0 = kSurfFiltEnv0 + kLayers;
constexpr int shapeLayer(int n) { return (n - kSurfShape0) / core::shape::SH_COUNT; }
constexpr int shapeIndex(int n) { return (n - kSurfShape0) % core::shape::SH_COUNT; }
constexpr bool isLayerShape(int n) {
	if (n < kSurfShape0 || shapeLayer(n) >= kLayers)
		return false;
	for (int i : kLayerShape)
		if (i == shapeIndex(n))
			return true;
	return false;
}

/// The Tone's cutoff (0..1, 60 Hz .. 21.7 kHz, BrumeEngine::toneCoef) in
/// FilterPlus's octaves over 20 Hz: the same frequency.
inline float layerFiltOct(float cutoff) { return 1.5849625f + 8.5f * cutoff; }

// Keep the PPG fundamental near the passband, even when velocity opens Tone.
inline float waveTone(float tone, float hz, bool band) {
	const float offset = band ? 0.8f * (tone - 0.5f) : 1.6f * tone - 1.5f;
	return std::clamp((std::log2(std::fmax(20.f, hz) / 60.f) + offset) / 8.5f, 0.f, 1.f);
}
inline float waveReso(float r) { return r > 0.3f ? 0.3f + 0.2f * (r - 0.3f) : r; }

}  // namespace brume
