#pragma once
// (v1 cohérence, 2026-11-23) AN ELEMENT'S OWN JACK, CABLED OR NOT: it leaves
// the machine's mix (and its sends) over 4 ms, and comes back over 4 ms, instead
// of at once (a click at each cable put in or pulled out). Every machine with
// jacks of its elements: FORET (the tracks), RACINE (SUB, BODY), CANOPEE (the
// layers), BRUME (the layers), ROSEE (the voices), RECOLTE (the tracks).
// Once there, the weight is exactly 1 or 0: a mix with no cable moved is the
// sound of before, to the sample. Pure C++17, nothing allocated.

namespace core {

constexpr float kSepFadeSeconds = 0.004f;

struct SepFade {
	float g = 1.f;  // the element's weight in the mix: 1 = all of it (no cable)
	bool primed = false;  // the first sample takes the cable as it is (a patch opened with it: no fade)
	/// One sample: toward 0 when its own jack is cabled (`own`), else toward 1,
	/// a straight ramp over kSepFadeSeconds.
	float step(bool own, float sampleRate) {
		const float target = own ? 0.f : 1.f;
		if (!primed) {
			primed = true;
			g = target;
		}
		else if (g != target) {
			const float k = 1.f / (kSepFadeSeconds * (sampleRate > 1000.f ? sampleRate : 48000.f));
			g = g < target ? (g + k > target ? target : g + k) : (g - k < target ? target : g - k);
		}
		return g;
	}
};

}  // namespace core
