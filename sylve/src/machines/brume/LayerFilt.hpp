#pragma once
// (lot2012 filtres) Each layer's own filter past its Tone (core/OwnFilter.hpp):
// MODEL 0 = the Tone as it always was (every patch, atmosphere and bank entry
// of before), 1..19 = the cells of FILTER+ at the Tone's cutoff, with RESO.
// Kept in each atmosphere (it comes half way through a morph, as the pulse),
// in the patch ("lfilt" lines), the Undo, the bank's text. Pure C++17.
#include "../../core/OwnFilter.hpp"
#include "Params.hpp"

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
};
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
/// The Tone's cutoff (0..1, 60 Hz .. 21.7 kHz, BrumeEngine::toneCoef) in
/// FilterPlus's octaves over 20 Hz: the same frequency.
inline float layerFiltOct(float cutoff) { return 1.5849625f + 8.5f * cutoff; }

}  // namespace brume
