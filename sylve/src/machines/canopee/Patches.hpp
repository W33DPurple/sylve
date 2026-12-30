#pragma once
// CANOPÉE's own sounds: what is new in it (two layers, the morph between two
// snapshots, the split, the velocity split, the common effects), for
// psychedelic chillout, ambient and forest psytrance. Each is built from the
// factory sounds of the replicas, loaded by their own recall, then retouched
// through the params their pages show: no engine is edited, and every value
// stays on the engine's own pages. Built once, when the module is created.
#include "Canopee.hpp"

namespace canopee {

constexpr int kOwnCount = 14;

struct OwnBuilder {
	Canopee& c;
	Sound out[kOwnCount];
	int8_t cats[kOwnCount] = {};
	int n = 0;

	explicit OwnBuilder(Canopee& core) : c(core) {}

	void begin() {
		c.loadSound(c.initSound(), "own");
		c.setLayerOn(kLower, false);
		c.editB = false;
		c.morph = c.morphTarget = 0.f;
	}
	void a(int l, int engine, int preset) {
		c.editB = false;
		c.setLayerOn(l, true);
		c.loadFactory(l, engine, preset);
	}
	/// B of a layer: a factory sound (another engine or the same).
	void b(int l, int engine, int preset) {
		c.setEngine(l, 1, engine, false);
		c.editB = true;
		c.loadFactory(l, engine, preset);
		c.editB = false;
	}
	/// B as A, retouched afterwards with common().
	void bFromA(int l) {
		c.copySnap(l, true);
	}
	/// A common control turned (`which` snapshot), `steps` encoder steps.
	void common(int l, int which, int slot, int steps) {
		c.editB = which == 1;
		c.focus = l;
		commonTurn(c.edited(), slot, steps, false, true);
		c.sync(l);
		c.editB = false;
	}
	void end(const char* name, int category, float levelU, float levelL) {
		c.syncAll();
		c.sound.layer[kUpper].level = levelU;
		c.sound.layer[kLower].level = levelL;
		// (crash test, 17/11) Its level among the others (Levels.hpp): the trims
		// the factory sounds it is made of brought are replaced by its own.
		{
			float t = ownTrim(name);
			c.sound.layer[kUpper].trim = c.sound.layer[kLower].trim = t > 0.f ? t : 1.f;
		}
		std::snprintf(c.sound.name, sizeof(c.sound.name), "%s", name);
		c.sound.category = category;
		out[n] = c.sound;
		cats[n] = static_cast<int8_t>(category);
		n++;
	}

	void build() {
		// 1 Canopy: Juno strings over the PPG's slow sweep (2026-11-04, two sounds:
		// the Juno's pad as its B went, ENSEMBLE).
		begin();
		a(kUpper, E_JUNO, 1);
		a(kLower, E_PPG, 0);
		c.sound.layer[kUpper].fx.chorus = 0.5f;
		c.sound.layer[kUpper].fx.reverb = 0.35f;
		c.sound.layer[kLower].fx.reverb = 0.45f;
		end("Canopy", CAT_PAD, 0.45f, 0.49f);
		// 2 Forest Dawn: the DX7's dawn pad morphing into the PPG's glass drift.
		begin();
		a(kUpper, E_DX7, 9);
		b(kUpper, E_PPG, 1);
		c.sound.layer[kUpper].fx.echo = 0.18f;
		c.sound.layer[kUpper].fx.reverb = 0.5f;
		c.sound.layer[kUpper].fx.decay = 8.f;
		end("Forest Dawn", CAT_PAD, 0.72f, 1.f);
		// 3 Mist Choir: the PS-3100's choir and the Solina, stacked (2026-11-04, two
		// sounds: the resonator sweep as its B went, ENSEMBLE).
		begin();
		a(kUpper, E_PS3100, 1);
		c.setEngine(kLower, 0, E_SOLINA, false);
		c.setLayerOn(kLower, true);
		c.sound.layer[kLower].octave = -1;
		c.sound.layer[kUpper].fx.reverb = 0.4f;
		end("Mist Choir", CAT_PAD, 0.45f, 0.54f);
		// 4 Spore Pluck: the Juno's pluck on a dotted-eighth echo; B opens the filter.
		begin();
		a(kUpper, E_JUNO, 5);
		bFromA(kUpper);
		common(kUpper, 1, C_CUTOFF, 12);
		common(kUpper, 1, C_RELEASE, 8);
		c.sound.layer[kUpper].fx.echo = 0.4f;
		c.sound.layer[kUpper].fx.feedback = 0.55f;
		c.sound.layer[kUpper].fx.reverb = 0.2f;
		end("Spore Pluck", CAT_PLUCK, 0.7f, 1.f);
		// 5 Moss Bells: DX7 moss bell over the CZ's glass bell.
		begin();
		a(kUpper, E_DX7, 7);
		a(kLower, E_CZ101, 5);
		c.sound.layer[kLower].octave = -1;
		c.sound.layer[kUpper].fx.reverb = 0.5f;
		c.sound.layer[kLower].fx.reverb = 0.5f;
		end("Moss Bells", CAT_BELL, 0.5f, 0.41f);
		// 6 Psy Lead: the Virus's twin saws morphing into the JP-8000's super saw.
		begin();
		a(kUpper, E_VIRUS, 8);
		b(kUpper, E_JP8000, 0);
		c.sound.layer[kUpper].fx.echo = 0.3f;
		c.sound.layer[kUpper].fx.reverb = 0.15f;
		end("Psy Lead", CAT_LEAD, 0.59f, 1.f);
		// 7 Root and Crown: split at C4, the Mono/Poly's bass below, the Prophet's PWM pad above.
		begin();
		a(kLower, E_MONOPOLY, 0);
		a(kUpper, E_PROPHET5, 4);
		c.sound.mode = LM_SPLIT;
		c.sound.split = 60;
		c.sound.layer[kUpper].fx.reverb = 0.3f;
		end("Root and Crown", CAT_PAD, 0.6f, 0.7f);
		// 8 Velvet Strings: soft = the Polysix's strings, hard = the Jupiter-8's.
		begin();
		a(kLower, E_POLYSIX, 1);
		a(kUpper, E_JUPITER8, 4);
		c.sound.mode = LM_VELOCITY;
		c.sound.velSplit = 90;
		c.sound.layer[kUpper].fx.chorus = 0.3f;
		c.sound.layer[kLower].fx.reverb = 0.3f;
		c.sound.layer[kUpper].fx.reverb = 0.3f;
		end("Velvet Strings", CAT_STRINGS, 0.85f, 1.3f);
		// 9 Glass Drift: the PPG between its glass drift and its slow sweep.
		begin();
		a(kUpper, E_PPG, 1);
		b(kUpper, E_PPG, 0);
		c.sound.layer[kUpper].fx.chorus = 0.4f;
		c.sound.layer[kUpper].fx.reverb = 0.45f;
		end("Glass Drift", CAT_TEXTURE, 0.77f, 1.f);
		// 10 Deep Drone: the PS-3100's drone under the Nord's soft pad, a long space.
		begin();
		a(kLower, E_PS3100, 6);
		a(kUpper, E_NORDLEAD, 7);
		c.sound.layer[kLower].octave = -1;
		c.sound.layer[kUpper].fx.reverb = 0.6f;
		c.sound.layer[kLower].fx.reverb = 0.6f;
		c.sound.layer[kUpper].fx.decay = c.sound.layer[kLower].fx.decay = 12.f;
		end("Deep Drone", CAT_TEXTURE, 0.36f, 0.3f);
		// 11 Hollow to Brass: the Prophet-5 between its hollow pad and its brass.
		begin();
		a(kUpper, E_PROPHET5, 6);
		b(kUpper, E_PROPHET5, 7);
		c.sound.layer[kUpper].fx.reverb = 0.25f;
		end("Hollow to Brass", CAT_BRASS, 0.48f, 1.f);
		// 12 Insect Night: the Prophet's insect choir and the CZ's metal noise, echoes.
		begin();
		a(kUpper, E_PROPHET5, 10);
		a(kLower, E_CZ101, 7);
		c.sound.layer[kUpper].fx.echo = 0.35f;
		c.sound.layer[kLower].fx.echo = 0.3f;
		c.sound.layer[kLower].fx.echoTime = 4;
		c.sound.layer[kUpper].fx.reverb = 0.4f;
		end("Insect Night", CAT_FX, 0.6f, 0.35f);
		// 13 Sync Morph: the Nord's sync lead into the Mono/Poly's.
		begin();
		a(kUpper, E_NORDLEAD, 5);
		b(kUpper, E_MONOPOLY, 5);
		c.sound.layer[kUpper].fx.echo = 0.25f;
		end("Sync Morph", CAT_LEAD, 0.7f, 1.f);
		// 14 Juno Breath: the Juno's pad, B its strings with a slower attack; the
		// pressure opens each voice's filter on its own.
		begin();
		a(kUpper, E_JUNO, 2);
		b(kUpper, E_JUNO, 1);
		common(kUpper, 1, C_ATTACK, 10);
		c.sound.layer[kUpper].fx.chorus = 0.3f;
		c.sound.layer[kUpper].fx.reverb = 0.4f;
		end("Juno Breath", CAT_PAD, 0.52f, 1.f);
		// Insect Night left the idle upper Prophet on a noisy pulse. First selection
		// should find its opening saw, just like the lower Prophet.
		c.hostOf(kUpper, E_PROPHET5).copyFrom(c.opening[E_PROPHET5]);
		c.loadSound(c.initSound(), "init");
		c.undo.clear();
	}
};

}  // namespace canopee
