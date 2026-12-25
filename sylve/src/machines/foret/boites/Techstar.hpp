// FORÊT — the Tama Techstar TS-305 (1980s, an analogue drum module for pads). Read INSIDE
// boites::Voice (Boites.hpp).
// Sources [TS305]: a page by an owner and one by a workshop that modifies them (ref/moteurs/techstar/
// SOURCES.md): six channels, five alike (SNARE, TOM 1-3, BASS DRUM): an envelope bends a linear VCO, a noise
// through a low pass (the NOISE knob), a second VCA that is the click (ATTACK), a fixed notch filter
// (EMPHASIS), TONE/NOISE the balance, BEND down to the left, up to the right. The RIM SHOT has separate
// tone and noise knobs and no noise filter. No schematic seen: pitches, times, the notch (est.).
// Linear means the bend counts in Hz: a low drum falls by more octaves than a high one.
#define BOITE_TAMA(X) \
	X(TS_KICK, "TS KICK", V_KICK, 52.f, 18.f, 1.f, ("TUNE", "DECAY", "TON/NOI", "BEND", "NOISE", "EMPHASIS", "ATTACK", "", "", ""), \
	  (0.5f, 0.5f, 0.12f, 0.25f, 0.3f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f), "TECHSTAR BASS DRUM (Tama TS-305; press = noise)") \
	X(TS_SNR, "TS SNR", V_SNARE, 185.f, 18.f, 1.f, ("TUNE", "DECAY", "TON/NOI", "BEND", "NOISE", "EMPHASIS", "ATTACK", "", "", ""), \
	  (0.5f, 0.5f, 0.68f, 0.35f, 0.75f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f), "TECHSTAR SNARE (Tama TS-305; press = noise)") \
	X(TS_RIM, "TS RIM", V_RIM, 420.f, 18.f, 1.f, ("TUNE", "DECAY", "NOISE", "BEND", "TONE", "EMPHASIS", "ATTACK", "", "", ""), \
	  (0.5f, 0.4f, 0.6f, 0.4f, 0.55f, 0.6f, 0.6f, 0.5f, 0.5f, 0.5f), "TECHSTAR RIM SHOT (Tama TS-305: tone and raw noise)") \
	X(TS_TOM, "TS TOM", V_TOM, 105.f, 24.f, 1.f, ("TUNE", "DECAY", "TON/NOI", "BEND", "NOISE", "EMPHASIS", "ATTACK", "", "", ""), \
	  (0.5f, 0.5f, 0.25f, 0.15f, 0.45f, 0.4f, 0.4f, 0.5f, 0.5f, 0.5f), "TECHSTAR TOM (Tama TS-305; press = noise)")
#ifdef BOITES_CORPS
	void startTama() {
		e[0] = e[1] = 1.f;
		ph[0] = 0.f;
	}
	void tickTama() {
		float t = kind == TS_KICK ? 0.5f : kind == TS_SNR ? 0.25f : kind == TS_RIM ? 0.12f : 0.6f;
		k[0] = fall(t * expo(0.15f, 6.f, p[1]));
		k[1] = fall(0.55f * t * expo(0.3f, 3.f, p[1]));
		f[0].set(kind == TS_RIM ? 15000.f : expo(250.f, 15000.f, p[4]), 0.9f, sr);
		f[1].set(700.f, 0.6f, sr);  // the fixed notch
	}
	float runTama() {
		// To the left it starts high and falls, to the right it starts low and rises.
		float b = 1.f - 2.f * p[3], bend = b > 0.f ? 420.f * b * b * (0.3f + 0.7f * vel) : 0.85f * hz * b;
		turn(0, hz + bend * e[1]);
		float tone = tanhF(1.4f * tri(ph[0])) * 1.12f;
		f[0].run(white());
		float n = f[0].lp * (1.f + 1.2f * (kind == TS_RIM ? 0.f : 1.f - p[4]));
		float y = kind == TS_RIM ? p[4] * tone + 0.9f * p[2] * n : (1.f - p[2]) * tone + 1.1f * p[2] * n;
		y *= e[0];
		y += 1.4f * p[6] * vel * peak(0.0008f);
		f[1].run(y);
		// The notch dug, what is around it raised.
		y = mix(y, 1.35f * (y - f[1].bp * f[1].k), p[5]);
		e[0] *= k[0];
		e[1] *= k[1];
		return (0.25f + 0.75f * vel) * y;
	}
#endif
