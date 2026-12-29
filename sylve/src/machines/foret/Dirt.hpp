#pragma once
// FORÊT: the place of a track's DRIVE and the FOLD of a track (29/12), as every other machine has them
// (core/SoundShape.hpp: the names, the ranges, the words). The values live in the track's insert state
// (core::InsertState::dirt): they go wherever the track's insert goes (Undo, scenes, kits, the bank, a
// sound saved), as the TYPE of the drive and the layers. At rest (the drive before the filter, no fold)
// the track is what it was, to the sample. Pure C++17, nothing allocated.
#include "../../core/MeloFold.hpp"
#include "../../core/SoundShape.hpp"

#include <cmath>
#include <cstddef>

namespace foret {

enum DirtVal { DI_DPLACE, DI_FOLD, DI_SYM, DI_LEVEL, DI_VEL, DI_PLACE, DI_TYPE, DI_COUNT };
/// Each one's name, range and words in core/SoundShape.hpp.
constexpr int kDirtShape[DI_COUNT] = {core::shape::SH_DPLACE, core::shape::SH_FOLD,   core::shape::SH_FSYM, core::shape::SH_FLEVEL,
                                      core::shape::SH_FVEL,   core::shape::SH_FPLACE, core::shape::SH_FTYPE};
constexpr const char* kDirtKeys[DI_COUNT] = {"drvpos", "fold", "foldsym", "foldenv", "foldvel", "foldpos", "foldtype"};
constexpr const core::shape::Def& dirtDef(int k) { return core::shape::kDefs[kDirtShape[k < 0 ? 0 : (k >= DI_COUNT ? DI_COUNT - 1 : k)]]; }
inline float dirtClamp(int k, float v) { return core::shape::clampCtl(kDirtShape[k < 0 ? 0 : (k >= DI_COUNT ? DI_COUNT - 1 : k)], v); }
inline void dirtText(int k, float v, char* out, size_t size) { core::shape::text(kDirtShape[k < 0 ? 0 : (k >= DI_COUNT ? DI_COUNT - 1 : k)], v, out, size); }
/// The fold is heard (whatever its type).
inline bool dirtFolds(const float* d) { return d[DI_FOLD] > 0.f || d[DI_LEVEL] != 0.f || d[DI_VEL] > 0.f; }

/// The fold of one track, before or after its filter (one side, full scale 1).
struct TrackFold {
	core::drive::MeloFold at[2];  // before, after the filter
	float amount = 0.f, symmetry = 0.f, level = 0.f;
	int type = 0, place = 1;
	/// At each control block: the values, the strength of the hit that sounds.
	void set(const float* d, float vel) { set(d, vel, d[DI_FOLD]); }
	void set(const float* d, float vel, float fold) {
		amount = level = 0.f;
		if (fold <= 0.f && d[DI_LEVEL] == 0.f && d[DI_VEL] <= 0.f)
			return;
		amount = core::drive::clamp01(fold + d[DI_VEL] * vel);
		level = dirtClamp(DI_LEVEL, d[DI_LEVEL]);
		symmetry = dirtClamp(DI_SYM, d[DI_SYM]);
		type = core::drive::foldTypeOf(d[DI_TYPE]);
		place = d[DI_PLACE] >= 0.5f ? 1 : 0;
	}
	/// One sample at place `p`; nothing asked and nothing fading: `y` as it came.
	float process(int p, float y, float rate) {
		const bool here = p == place;
		const float a = here ? amount : 0.f, v = here ? level : 0.f;
		core::drive::MeloFold& f = at[p];
		if (!f.active(a, v))
			return y;
		if (!std::isfinite(y)) {
			f.reset();
			return 0.f;
		}
		f.setType(type);
		f.quick = true;
		float r = y;
		f.process(y, r, a, symmetry, v, rate, 1.f);
		return y;
	}
};

}  // namespace foret
