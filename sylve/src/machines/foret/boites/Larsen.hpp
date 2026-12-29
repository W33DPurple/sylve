// FORÊT — LARSEN: drums made of feedback (lot 2612). Read INSIDE boites::Voice (Boites.hpp).
// A hit wakes a loop: a tuned delay, a low-pass, a high-pass, a gain, a saturation that holds it. Sources [LARSEN]
// (ref/moteurs/evolver/SOURCES.md): the tuned feedback of the DSI Evolver, a delay line in semitones that "as the level goes
// up will eventually oscillate at the set frequency", its Grunge ("nasty feedback at higher levels"), its use as a plucked
// string with a noise, and its warning that the filter pulls the pitch: here the loop's own delays are taken off its length,
// it stays in tune. A larsen is the same loop through the air: a microphone, a loudspeaker, and the mode the
// filters favour wins. (est.): every range, the hopping of SQUEAL.
//   FEED    the gain of the loop, from under 1 (it dies) to over it (it howls);
//   GRUNGE  the saturation folds instead of holding;   TAP 2  a second head, before the end of the loop;
//   MODE    which harmonic the air favours;            BUILD  how long the larsen takes to come.
#define BOITE_LARSEN(X) \
	X(LRS_KICK, "LS KICK", V_KICK, 48.9994f, 18.f, 1.f, ("TUNE", "DECAY", "FEED", "PUNCH", "GRUNGE", "TONE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.55f, 0.5f, 0.25f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "LARSEN KICK (a kick whose loop takes over; press = FEED)") \
	X(LRS_SNAR, "LS SNARE", V_SNARE, 196.f, 24.f, 1.f, ("TUNE", "DECAY", "FEED", "NOISE", "GRUNGE", "TONE", "TAP 2", "", "", ""), \
	  (0.5f, 0.45f, 0.55f, 0.5f, 0.35f, 0.6f, 0.35f, 0.5f, 0.5f, 0.5f), "LARSEN SNARE (a noise in a tuned loop; press = FEED)") \
	X(LRS_TOM, "LS TOM", V_TOM, 110.f, 24.f, 1.f, ("TUNE", "DECAY", "FEED", "BEND", "GRUNGE", "TONE", "TAP 2", "", "", ""), \
	  (0.5f, 0.5f, 0.5f, 0.4f, 0.1f, 0.45f, 0.25f, 0.5f, 0.5f, 0.5f), "LARSEN TOM (press = FEED)") \
	X(LRS_TICK, "LS TICK", V_RIM, 880.f, 30.f, 1.f, ("TUNE", "DECAY", "FEED", "SLIDE", "GRUNGE", "TONE", "", "", "", ""), \
	  (0.5f, 0.35f, 0.5f, 0.35f, 0.3f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f), "LARSEN TICK (one pulse in a very short loop; press = FEED)") \
	X(LRS_HOWL, "LS HOWL", V_TONAL, 311.127f, 24.f, 1.f, ("TUNE", "DECAY", "FEED", "MODE", "BUILD", "SWAY", "GRUNGE", "", "", ""), \
	  (0.5f, 0.6f, 0.5f, 0.2f, 0.35f, 0.25f, 0.1f, 0.5f, 0.5f, 0.5f), "LARSEN HOWL (a microphone before its loudspeaker; press = FEED)") \
	X(LRS_SQUL, "LS SQUEL", V_FX, 185.f, 24.f, 1.f, ("TUNE", "DECAY", "FEED", "SWEEP", "TIME", "FOCUS", "GRUNGE", "", "", ""), \
	  (0.5f, 0.55f, 0.6f, 0.65f, 0.5f, 0.5f, 0.2f, 0.5f, 0.5f, 0.5f), "LARSEN SQUEAL (it hops from one harmonic to the next; press = FEED)") \
	X(LRS_BUZZ, "LS BUZZ", V_BASS, 55.f, 24.f, 1.f, ("TUNE", "DECAY", "FEED", "CUTOFF", "GRUNGE", "ENV", "RESO", "", "", ""), \
	  (0.5f, 0.55f, 0.6f, 0.35f, 0.5f, 0.4f, 0.4f, 0.5f, 0.5f, 0.5f), "LARSEN BUZZ (a bass whose filter is in the loop; press = FEED)")
#ifdef BOITES_CORPS
	void startLarsen() {
		hush();
		e[0] = e[1] = 1.f;
		e[2] = 0.f;
		if (!again_)
			s[0] = s[1] = 0.f;
		hits = 0;
	}
	/// The length of a loop that rings at `hertz`, `cycles` of it going round at once: what its one-pole low-pass (`a`) and its
	/// high-pass (`c`) delay is taken off.
	float loopLength(float hertz, float a, float c, bool turned, float later = 0.f, float cycles = 1.f) const {
		const float o = kTau * hertz * dt, si = sine(hertz * dt), co = sine(hertz * dt + 0.25f);
		const float slow = std::atan2(a * si, 1.f - a * co), fast = 1.5707963f - 0.5f * o - std::atan2((1.f - c) * si, 1.f - (1.f - c) * co);
		return (turned ? 0.5f : cycles) / (hertz * dt) - (slow - fast + later) / o;
	}
	/// What limits the loop: a tanh, or a fold that throws it back (GRUNGE). `x` already carries the gain.
	float limit(float x, float dirt) const {
		const float t = tanhF(x);
		return dirt > 0.f ? mix(t, sine(0.25f * x * (1.f + 1.4f * dirt) + 0.03f * dirt), dirt) : t;
	}
	void tickLarsen() {
		const int v = kind - LRS_KICK;
		static const float shortest[7] = {0.12f, 0.05f, 0.1f, 0.03f, 0.25f, 0.2f, 0.12f}, longest[7] = {2.4f, 1.6f, 2.4f, 0.8f, 7.f, 6.f, 3.5f};
		k[0] = fall(expo(shortest[v], longest[v], p[1]));
		w[3] = 1.f - std::exp(-kTau * 22.f * dt);  // the high-pass: no loop holds a DC
		float at = hz;
		switch (kind) {
			case LRS_KICK:
				k[1] = fall(0.09f);
				w[1] = 0.7f + 1.5f * p[2];
				w[2] = std::exp(-kTau * expo(250.f, 9000.f, p[5]) * dt);
				at = hz * fexp2(4.f * p[3] * e[1]);
				w[0] = loopLength(at, w[2], w[3], true);
				break;
			case LRS_SNAR:
				k[1] = fall(0.05f);
				w[1] = 0.8f + 1.3f * p[2];
				w[2] = std::exp(-kTau * expo(900.f, 14000.f, p[5]) * dt);
				w[0] = loopLength(at, w[2], w[3], false);
				f[0].set(1800.f, 0.7f, sr);
				break;
			case LRS_TOM:
				k[1] = fall(0.16f);
				w[1] = 0.86f + 0.9f * p[2];
				w[2] = std::exp(-kTau * expo(350.f, 9000.f, p[5]) * dt);
				at = hz * fexp2(1.6f * p[3] * e[1]);
				w[0] = loopLength(at, w[2], w[3], false);
				break;
			case LRS_TICK:
				k[1] = fall(0.04f);
				w[1] = 0.8f + 0.55f * p[2] + 1.6f * p[2] * p[2] * p[2];
				w[2] = std::exp(-kTau * expo(1300.f, 14000.f, p[5]) * dt);
				at = hz * fexp2(2.5f * p[3] * e[1]);
				w[0] = loopLength(at < 0.12f * sr ? at : 0.12f * sr, w[2], w[3], false);
				break;
			case LRS_HOWL:
				k[1] = 0.f;  // (relecture) not the one of the sound before: it never came to rest
				w[1] = 1.02f + 1.3f * p[2] * p[2];
				w[2] = std::exp(-kTau * 9000.f * dt);
				w[4] = 0.9f + 6.f * p[5];
				at = hz * fexp2(0.09f * p[5] * p[5] * s[2]);
				f[1].set(hz * fexp2(4.f * p[3]), 1.6f, sr);
				w[6] = std::floor(fexp2(4.f * p[3]) + 0.5f);  // the harmonic that wins is the one in tune
				w[0] = loopLength(at * w[6], w[2], w[3], false, 0.f, w[6]);
				w[5] = expo(0.5f, 0.0004f, p[4]);  // what the larsen starts from: BUILD
				break;
			case LRS_SQUL: {
				k[1] = fall(expo(0.12f, 4.f, p[4]));
				w[1] = 1.02f + 1.8f * p[2] * p[2];
				w[2] = std::exp(-kTau * 12000.f * dt);
				// The favoured harmonic climbs, then comes back: the loop holds one, lets go, takes the next.
				const float up = 4.4f * p[3] * (e[1] > 0.5f ? 2.f * (1.f - e[1]) : 1.f);
				f[1].set(hz * fexp2(up), expo(0.9f, 9.f, p[5]), sr);
				w[0] = loopLength(at, w[2], w[3], false);
				break;
			}
			default: {
				k[1] = fall(0.3f);
				w[1] = 0.8f + 1.9f * p[2];
				w[2] = std::exp(-kTau * 9000.f * dt);
				const float q = expo(0.6f, 7.f, p[6]);
				const float to = expo(1.4f, 60.f, p[3]) * hz * fexp2(4.f * p[5] * e[1]);
				f[1].set(to < 0.3f * sr ? to : 0.3f * sr, q, sr);
				// The filter's own delay at the pitch, taken off too.
				const float x = 0.5f * kTau * hz * dt, r = x * (1.f + x * x * 0.3333f) / f[1].g;
				w[0] = loopLength(at, w[2], w[3], true, std::atan2(f[1].k * r, 1.f - r * r));
			}
		}
		while (w[0] > 4090.f)  // lower than the line holds: its octave, still in tune
			w[0] *= 0.5f;
		w[0] = w[0] < 2.f ? 2.f : w[0];
	}
	float runLarsen() {
		const float hit = 0.35f + 0.65f * vel;
		float y = 0.f, x = tap(w[0]), in = 0.f;
		if ((kind == LRS_SNAR || kind == LRS_TOM) && p[6] > 0.f)
			x = mix(x, tap(0.618f * w[0]), 0.55f * p[6]);
		// Low-pass and high-pass of the loop.
		s[0] = x + w[2] * (s[0] - x);
		s[1] += w[3] * (s[0] - s[1]);
		x = s[0] - s[1];
		const float n = white();
		switch (kind) {
			case LRS_KICK: {
				turn(0, hz * fexp2(4.f * p[3] * e[1]));
				in = sine(ph[0]) * e[0] * hit;
				x = limit(-w[1] * x + 0.8f * in, p[4]);
				put(x);
				y = (0.9f * in * (1.f - 0.6f * p[2]) + 0.9f * x) * (e[0] < 0.05f ? 20.f * e[0] : 1.f);
				break;
			}
			case LRS_SNAR:
				f[0].run(n);
				in = hit * (1.3f * n * e[1] + 0.25f * p[3] * n * e[0]) + hit * peak(0.0025f);
				x = limit(w[1] * x + in, p[4]);
				put(x);
				y = e[0] * (x + 0.9f * p[3] * hit * f[0].hp);
				break;
			case LRS_TOM:
				in = hit * (peak(0.45f / hz) + 0.35f * n * e[1] * e[1]);
				x = limit(w[1] * x + in, p[4]);
				put(x);
				y = e[0] * x;
				break;
			case LRS_TICK:
				in = 1.5f * hit * peak(0.35f / hz);
				x = limit(w[1] * x + in, p[4]);
				put(x);
				y = e[0] * x;
				break;
			case LRS_HOWL:
				turn(2, w[4]);
				s[2] = sine(ph[2]);
				f[1].run(x);
				in = hit * w[5] * (peak(0.5f / hz) + 0.02f * n * e[0]);
				x = limit(w[1] * f[1].bp * f[1].k + in, p[6]);
				put(x);
				y = e[0] * x * hit;  // (lot 25) the loop always ends at its limit: a soft hit was 2 dB over a hard one
				break;
			case LRS_SQUL:
				f[1].run(x);
				in = hit * (0.6f * peak(0.5f / hz) + 0.05f * n * e[0]);
				x = limit(w[1] * f[1].bp * f[1].k + in, p[6]);
				put(x);
				y = e[0] * x;
				break;
			default:
				turn(0, hz);
				f[1].run(-x);
				in = 0.5f * hit * sine(ph[0]) * e[0];
				x = limit(w[1] * f[1].lp + in, 0.8f * p[4]);
				put(x);
				y = e[0] * x;
		}
		e[0] *= k[0];
		e[1] *= k[1];
		return y;
	}
#endif
