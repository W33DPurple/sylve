#pragma once
// (lot 2412, moteurs) GENLOSS: a cassette copied too many times and played by a
// machine that is giving up; after Generation Loss MKII of Chase Bliss and
// Cooper FX. TAPE (sons4/Tape.hpp) is a good deck: drive, bump, wow, flutter,
// hiss, bias; VINYL a record. What is here and not there: the MODEL that played
// it, the FAILURE (holes, snags, crinkles), the flutter of the level, the two
// sides that fail apart, the STOP. Pure, nothing allocated in process().
//
// The order of the manual (ref/moteurs/generation_loss/SOURCES.md): SATURATION,
// WOW and FLUTTER, MODEL, DROPS, and the noise of the machine. (est.): every
// corner and level, the curve that lags behind the sound (hysteresis).
#include "Parts.hpp"

namespace ins25 {

constexpr int kDecks = 13;
constexpr const char* kLabelsDeck[kDecks] = {"OFF", "VHS 1", "VHS 2", "VHS 3", "PORTA", "HALF SPD", "CAMERA", "DICTA 1", "DICTA 2", "TOY", "WALKMAN", "ANSWER", "REEL"};
constexpr const char* kLabelsStop[] = {"PLAY", "STOP"};
struct Deck {
	float lo, hi, bump, bumpDb, hiQ, hum, bits;  // Hz, Hz, Hz, dB, Q of the top, the share of hum, loss of samples (0 none)
};
constexpr Deck kDeck[kDecks] = {
	{12.f, 20000.f, 1000.f, 0.f, 0.7f, 0.2f, 0.f},   // OFF
	{45.f, 9500.f, 120.f, 2.f, 0.8f, 0.6f, 0.f},     // VHS, first copy
	{80.f, 6200.f, 160.f, 3.f, 0.9f, 0.7f, 0.f},     // the copy of the copy
	{130.f, 3600.f, 220.f, 4.f, 1.1f, 0.8f, 0.f},    // the third
	{40.f, 12500.f, 90.f, 3.5f, 0.7f, 0.2f, 0.f},    // a four-track
	{30.f, 5200.f, 60.f, 5.f, 0.8f, 0.3f, 0.f},      // the same at half speed
	{170.f, 7000.f, 1500.f, 4.f, 1.2f, 0.7f, 0.f},   // a camera with its cassette
	{320.f, 3400.f, 1300.f, 7.f, 1.5f, 0.3f, 0.f},   // a dictating machine, its loudspeaker
	{230.f, 4400.f, 900.f, 4.f, 1.f, 0.4f, 0.f},     // the same, its plug
	{480.f, 4800.f, 2100.f, 8.f, 1.8f, 0.2f, 0.35f}, // a toy
	{55.f, 11000.f, 3000.f, 2.5f, 0.9f, 0.1f, 0.f},  // a walkman
	{380.f, 2900.f, 1700.f, 6.f, 1.4f, 0.6f, 0.5f},  // an answering machine
	{28.f, 16000.f, 75.f, 2.f, 0.6f, 0.4f, 0.f},     // a reel
};

struct GenLossFx {
	static constexpr float kBase = 0.005f, kStopTime = 0.6f;  // the head's own delay, s
	Ring ring;
	sons4::Biquad hp[2][2], lp[2][2], bell[2], hiss[2];
	Rng rng;
	float sr = 48000.f, mag[2] = {}, dc[2] = {}, wow[2] = {}, wowV[2] = {}, flu[2] = {}, fluV[2] = {}, snag[2] = {}, snagTo[2] = {}, hole[2] = {1.f, 1.f}, holeTo[2] = {1.f, 1.f}, crink[2] = {}, amp[2] = {1.f, 1.f}, held[2] = {}, holdPh = 0.f, fluPh = 0.f, hum = 0.f, speed = 1.f, lagC = 0.f, noise = 0.f, share = 0.f, sat = 0.f, dip = 1.f, pops[2] = {}, loud = 0.f, awake = 1.f;
	double behind = 0.0;  // the tape's own lateness (STOP), frames
	int holeLeft[2] = {}, snagLeft[2] = {}, crLeft[2] = {}, count = 0, deck = -1, still = 0;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		ring.prepare(1.2f, sr);
		lagC = 1.f / (0.02f * sr);
		for (auto& h : hiss)
			h.set(sons4::Biquad::BP, 5200.f, 0.5f, sr);
		reset();
	}
	void reset() {
		ring.clear();
		for (int c = 0; c < 2; c++) {
			for (int i = 0; i < 2; i++) {
				hp[c][i].reset();
				lp[c][i].reset();
			}
			bell[c].reset();
			hiss[c].reset();
			mag[c] = dc[c] = wow[c] = wowV[c] = flu[c] = fluV[c] = snag[c] = snagTo[c] = crink[c] = held[c] = pops[c] = 0.f;
			hole[c] = holeTo[c] = amp[c] = 1.f;
			holeLeft[c] = snagLeft[c] = crLeft[c] = 0;
		}
		holdPh = fluPh = hum = noise = sat = share = 0.f;
		speed = dip = awake = 1.f;
		loud = 0.f;
		behind = 0.0;
		count = still = 0;
		deck = -1;
	}
	int latency() const { return static_cast<int>(kBase * sr); }
	/// q: MODEL, WOW, FLUTTER, SATUR, FAILURE, NOISE, SPREAD, STOP.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		const int want = sons4::pos(q[0], kDecks);
		if (deck < 0)
			setDeck(want);
		if (deck != want) {  // another machine: shut for 6 ms
			dip -= 1.f / (0.006f * sr);
			if (dip <= 0.f) {
				dip = 0.f;
				setDeck(want);
			}
		}
		else if (dip < 1.f)
			dip = std::min(1.f, dip + 1.f / (0.006f * sr));
		if ((count++ & 15) == 0)
			control(q);
		sat += (clamp01(q[3]) - sat) * lagC;
		noise += (clamp01(q[5]) - noise) * lagC;
		// (1.6) Its noises go with the music: a crinkle is as loud as what is on the tape (in the silence after
		// a note it cracked at 2 V, three times that behind the gain of a GEN), and the hiss and the hum go
		// out in half a second once nothing has been on it for a second and a half: a tail that ends.
		const float now = std::max(std::fabs(l), std::fabs(r));
		loud = now > loud ? now : loud * (1.f - 2.f / sr);
		still = now > 0.002f ? 0 : std::min(still + 1, 1 << 28);
		awake += ((static_cast<float>(still) < 1.5f * sr ? 1.f : 0.f) - awake) * (1.f / (0.15f * sr));
		const float own = awake > 1e-4f ? awake : 0.f;
		// SATURATE: the tape keeps a part of what it was (the lag of its magnetism).
		float x[2] = {l, r};
		const float drive = 1.f + 5.f * sat * sat, back = 1.f / (1.f + 2.4f * sat * sat);
		for (int c = 0; c < 2; c++) {
			const float h = 0.2f * drive * x[c];
			const float b = std::tanh(h + 0.55f * sat * mag[c]);
			mag[c] += (b - mag[c]) * std::min(1.f, 0.35f * 48000.f / sr);
			dc[c] += (b - dc[c]) * (1.f / (0.05f * sr));
			const float y = 5.f * back * (b - 0.35f * sat * mag[c]);
			const float in = std::min(1.f, sat * 20.f);
			x[c] += in * (y - x[c]);
		}
		ring.put(x[0], x[1]);
		// STOP: the reels slow down; back to PLAY the head finds the music again.
		const bool stop = q[7] > 0.5f;
		if (stop)
			speed = std::max(0.f, speed - 1.f / (kStopTime * sr));
		else if (speed < 1.f)
			speed = std::min(1.f, speed + 1.f / (0.18f * sr));
		behind += 1.0 - static_cast<double>(speed);
		if (behind > 0.0 && !stop && speed >= 1.f)
			behind = 0.0;  // hidden: `run` is still shut there
		behind = std::min(behind, 1.0 * sr);
		const float runTo = stop ? std::min(1.f, 4.f * speed) : (speed < 1.f ? 0.f : 1.f);
		run += (runTo - run) * (1.f / (0.004f * sr));
		if (run < 0.0005f && behind > 0.0 && !stop) {
			behind = 0.0;
			speed = 1.f;
		}
		const float spread = clamp01(q[6]);
		// FLUTTER: fast, on the pitch and on the level.
		fluPh += 9.3f / sr;
		if (fluPh >= 1.f)
			fluPh -= 1.f;
		for (int c = 0; c < 2; c++) {
			const int k = c;
			wow[k] += wowV[k];
			flu[k] += fluV[k];
			snag[k] += (snagTo[k] - snag[k]) * (1.f / (0.012f * sr));
			hole[k] += (holeTo[k] - hole[k]) * (1.f / (0.004f * sr));
		}
		const float f = clamp01(q[2]);
		float y[2];
		for (int c = 0; c < 2; c++) {
			const float w = wow[0] + spread * c * (wow[1] - wow[0]), fl = flu[0] + spread * c * (flu[1] - flu[0]), sn = snag[0] + spread * c * (snag[1] - snag[0]);
			const float late = clampf(kBase + 0.0085f * (w + 0.55f) * wowG + 0.00042f * fl * fluG + 0.003f * sn, 0.0003f, 0.024f);
			y[c] = ring.cubic(static_cast<double>(ring.w) - 1.0 - static_cast<double>(late * sr) - behind, c);
			const float am = 1.f - 0.35f * f * f * (0.5f + 0.5f * fl);
			y[c] *= am;
		}
		// The noise of the machine: hiss, and its hum.
		hum += 50.f / sr;
		if (hum >= 1.f)
			hum -= 1.f;
		const float n2 = own * noise * noise, hm = n2 * 0.16f * kDeck[deck].hum * (std::sin(6.2831853f * hum) + 0.5f * std::sin(18.849556f * hum));
		for (int c = 0; c < 2; c++) {
			y[c] += n2 * 1.1f * hiss[c].process(rng.bi()) + hm;
			y[c] += crink[c] * std::min(1.f, 0.25f * loud);
			// MODEL.
			y[c] = hp[c][0].process(hp[c][1].process(y[c]));
			y[c] = bell[c].process(lp[c][0].process(lp[c][1].process(y[c])));
		}
		if (kDeck[deck].bits > 0.f) {  // a machine that remembers in digits: few samples
			holdPh += 11000.f / sr;
			if (holdPh >= 1.f) {
				holdPh -= std::floor(holdPh);
				held[0] = y[0];
				held[1] = y[1];
			}
			for (int c = 0; c < 2; c++)
				y[c] += kDeck[deck].bits * (held[c] - y[c]);
		}
		// DROPS.
		const float g = run * dip;
		l = g * y[0] * hole[0];
		r = g * y[1] * (hole[0] + spread * (hole[1] - hole[0]));
	}

private:
	float run = 1.f, wowG = 0.f, fluG = 0.f;
	void setDeck(int d) {
		deck = d;
		const Deck& k = kDeck[d];
		for (int c = 0; c < 2; c++) {
			for (int i = 0; i < 2; i++) {
				hp[c][i].set(sons4::Biquad::HP, k.lo, i ? 0.6f : 0.8f, sr);
				lp[c][i].set(sons4::Biquad::LP, std::min(k.hi, 0.43f * sr), i ? 0.6f : k.hiQ, sr);
				hp[c][i].reset();
				lp[c][i].reset();
			}
			bell[c].setGain(sons4::Biquad::PEAK, k.bump, 0.8f, k.bumpDb, sr);
			bell[c].reset();
		}
	}
	void control(const float* q) {
		const float w = clamp01(q[1]), f = clamp01(q[2]), bad = clamp01(q[4]), k = std::min(1.f, 16.f * lagC);
		wowG += (w * w - wowG) * k;
		fluG += (f * f - fluG) * k;
		const float dt = 16.f / sr;
		for (int c = 0; c < 2; c++) {
			// WOW: a weight on a spring pushed by chance, around 0.6 Hz; FLUTTER around 9 Hz.
			auto walk = [&](float& x, float& v, float hz, float push) {
				const float om = 6.2831853f * hz * dt;
				float vel = v * 16.f;
				vel += -om * om * x - 0.5f * om * vel + push * om * std::sqrt(om) * rng.bi();
				const float to = clampf(x + vel, -1.f, 1.f);
				v = (to - x) / 16.f;
			};
			walk(wow[c], wowV[c], 0.6f, 0.75f);
			walk(flu[c], fluV[c], 9.f, 0.75f);
			// FAILURE: from a hole every ten seconds to several things a second.
			const float often = bad <= 0.005f ? 0.f : 0.1f * std::exp2(5.f * bad) * dt;
			if (holeLeft[c] > 0) {
				if (--holeLeft[c] == 0)
					holeTo[c] = 1.f;
			}
			else if (rng.uni() < often) {
				holeTo[c] = rng.chance(0.4f + 0.4f * bad) ? 0.f : 0.35f;
				holeLeft[c] = 1 + static_cast<int>((0.015f + 0.16f * rng.uni() * rng.uni() * (0.5f + bad)) / dt);
			}
			if (snagLeft[c] > 0) {
				if (--snagLeft[c] == 0)
					snagTo[c] = 0.f;
			}
			else if (rng.uni() < 0.8f * often) {
				snagTo[c] = rng.bi() * (0.4f + 0.6f * bad);
				snagLeft[c] = 1 + static_cast<int>((0.02f + 0.12f * rng.uni()) / dt);
			}
			if (crLeft[c] > 0)
				crLeft[c]--;
			else if (rng.uni() < 0.5f * often)
				crLeft[c] = 1 + static_cast<int>((0.05f + 0.3f * rng.uni()) / dt);
			crink[c] = crLeft[c] > 0 && rng.chance(0.18f) ? 2.2f * bad * rng.bi() : 0.f;
		}
	}
};

}  // namespace ins25
