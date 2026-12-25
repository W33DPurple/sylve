#pragma once
// The house effects of the insert (2026-11-02), as core::Insert holds them:
// Small, made with the insert (every engine of a few kB, the tempo clock), and
// Big, the three that need long lines (REPEAT's slice, VINYL's brake, the
// springs: about 1.5 MB at 48 kHz), made on the UI thread the first time one
// of them is wanted, as the Space Echo is. Free of <rack.hpp>.
#include "Color.hpp"
#include "Filters.hpp"
#include "Rhythm.hpp"
#include "Space.hpp"
#include "Dekel.hpp"  // (2026-11-17) BOUNCE, REVERSE, GROWL
#include "Clip.hpp"   // (2026-11-23, v1 drives) CLIP

namespace housefx {

struct Small {
	TempoClock clock;
	FilterBox filter;
	DjFilter dj;
	AutoWah wah;
	Vowel vowel;
	Comb comb;
	Gate gate;
	Pump pump;
	Crush crush;
	Fold fold;
	RingMod ring;
	Shifter shifter;
	JunoChorus juno;
	Ensemble ensemble;
	Growl growl;  // (2026-11-17, Dekel) BOUNCE and REVERSE are made apart (core::InsertLazy)
	Clip clip;    // (2026-11-23, v1 drives)

	void setSampleRate(float sr) {
		filter.setSampleRate(sr);
		dj.setSampleRate(sr);
		wah.setSampleRate(sr);
		vowel.setSampleRate(sr);
		comb.setSampleRate(sr);
		gate.setSampleRate(sr);
		pump.setSampleRate(sr);
		crush.setSampleRate(sr);
		fold.setSampleRate(sr);
		ring.setSampleRate(sr);
		shifter.setSampleRate(sr);
		juno.setSampleRate(sr);
		ensemble.setSampleRate(sr);
		growl.setSampleRate(sr);
		clip.setSampleRate(sr);
	}
};

struct Big {
	Repeat repeat;
	Vinyl vinyl;
	Spring spring;
	/// Allocates: never on the audio thread.
	void setSampleRate(float sr) {
		repeat.setSampleRate(sr);
		vinyl.setSampleRate(sr);
		spring.setSampleRate(sr);
	}
};

}  // namespace housefx
