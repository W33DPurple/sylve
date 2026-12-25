#pragma once
// (lot 2512, effets) TARECHO: a black echo out of one cheap chip; after Strega
// (Make Noise) and the PT2399 it is said to be built on. DUB is a clean tape on
// the tempo with a filter in its loop. Here the memory has a fixed number of
// cells: a longer TIME is a slower clock, so it darkens, folds over, hisses, and
// turning it bends the pitch; three taps that agree with nothing; and what comes
// out moves the clock (GROWL). No tempo.
//
// Reviews (ref/moteurs/strega/SOURCES.md): a "karaoke" chip, three unsynced
// taps, a mono, noisy output, long times "at the expense of fidelity", the clock
// heard, DECAY from a handful of turns to no end. (est.): 12000 cells, the taps'
// places, GROWL's law, the shapes.
#include "WearLoop.hpp"

namespace ins26 {

struct TarEchoFx {
	static constexpr int kCells = 12000;
	static constexpr float kTap[3] = {1.f, 0.6217f, 0.2831f};
	std::vector<float> cell;
	Rng rng;
	float sr = 48000.f, lagC = 0.f, time = -1.f, ph = 0.f, sum = 0.f, late[3] = {}, was[3] = {}, ic[2] = {}, fb = 0.f, dc = 0.f, grow = 0.f, env = 0.f, lpIn = 0.f, level = 0.f, g = 0.3f, k = 1.f, a1 = 1.f, post[2] = {}, postC = 1.f, side = 0.f, grit = 0.f, taps = 0.f, growl = 0.f, decay = 0.f, want = 0.f;
	int w = 0, held = 0, count = 0;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		cell.assign(static_cast<size_t>(kCells + 4), 0.f);
		lagC = 1.f / (0.02f * sr);
		reset();
	}
	void reset() {
		std::fill(cell.begin(), cell.end(), 0.f);
		time = -1.f;
		ph = sum = fb = dc = grow = env = lpIn = level = side = 0.f;
		ic[0] = ic[1] = post[0] = post[1] = 0.f;
		for (int i = 0; i < 3; i++)
			late[i] = was[i] = 0.f;
		w = held = count = 0;
	}
	static float seconds(float v) { return 0.03f * std::exp2(5.8f * clamp01(v)); }  // 30 ms .. 1.67 s
	float at(float cells) const {
		const int i = static_cast<int>(cells);
		const float f = cells - static_cast<float>(i);
		int a = w - 1 - i;
		while (a < 0)
			a += kCells;
		const int b = a == 0 ? kCells - 1 : a - 1;
		return cell[static_cast<size_t>(a)] + f * (cell[static_cast<size_t>(b)] - cell[static_cast<size_t>(a)]);
	}
	/// q: TIME, DECAY, TAPS, GROWL, GRIT, FILTER, RESO, LEVEL.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		if ((count++ & 15) == 0) {
			want = seconds(q[0]);
			if (time < 0.f)
				time = want;
			g = std::tan(sons4::kPi * std::min(90.f * std::exp2(7.f * clamp01(q[5])), 0.4f * sr) / sr);
			k = 1.6f - 1.45f * clamp01(q[6]);
			a1 = 1.f / (1.f + g * (g + k));
		}
		time += (want - time) * (1.f / (0.08f * sr));
		grit += (clamp01(q[4]) - grit) * lagC;
		taps += (clamp01(q[2]) - taps) * lagC;
		growl += (clamp01(q[3]) - growl) * lagC;
		decay += (clamp01(q[1]) - decay) * lagC;
		// The clock: the cells over TIME, pulled by the echo itself.
		const float pull = std::exp2(1.6f * growl * clampf(grow, -1.f, 1.f));
		const float free = static_cast<float>(kCells - 8) / (time * sr);  // cells a sample
		const float span = std::min(free, 1.f) * time * sr;                // the cells TIME takes at that clock
		const float clock = std::min(std::min(free, 1.f) * pull, 1.f);
		postC = 1.f - std::exp(-6.2831853f * std::min(0.42f * clock, 0.4f));
		// In: struck by the preamp, summed over the cell (a chip that does not filter enough).
		const float drive = 1.f + 5.f * grit * grit;
		const float in = 0.5f * (l + r), push = 1.1f * (1.f + 0.6f * grit) / std::sqrt(drive);
		env += (std::fabs(in) - env) * (std::fabs(in) > env ? 0.01f : 1.f / (0.15f * sr));
		const float x = 0.2f * (in + fb / (push * drive)) * drive;  // (GRIT strikes what comes in; the loop's own gain stays DECAY's)
		const float bent = (x + 0.18f * grit * x * x) / (1.f + std::fabs(x));  // the second harmonic with it
		sum += 5.f * bent * push;
		held++;
		ph += clock;
		if (ph >= 1.f) {
			ph -= 1.f;
			// Its hiss: the slower the clock, the louder; only while there is something in it.
			const float hiss = 0.02f * (0.3f + grit) * std::min(1.f, 2.f * time) * std::min(1.f, env + 0.3f * std::fabs(late[0]));
			const float mean = sum / static_cast<float>(held);
			// (one bit: the cell's step is about a hundredth of what it holds)
			cell[static_cast<size_t>(w)] = clampf(mean, -9.f, 9.f) + hiss * rng.bi();
			w = w + 1 >= kCells ? 0 : w + 1;
			sum = 0.f;
			held = 0;
			for (int i = 0; i < 3; i++) {
				was[i] = late[i];
				late[i] = at(std::max(0.f, span * kTap[i] - 1.f));
			}
		}
		float y[3];
		for (int i = 0; i < 3; i++)
			y[i] = was[i] + ph * (late[i] - was[i]);
		const float far = y[0] + 0.8f * taps * (y[1] + 0.8f * y[2]), norm = 1.f / (1.f + 1.44f * taps);
		// The filter in the loop, leaning on its own resonance.
		float v = far * norm;
		post[0] += postC * (v - post[0]);
		const float hp = (post[0] - (k + g) * ic[0] - ic[1]) * a1, bp = g * hp + ic[0], lp = g * bp + ic[1];
		ic[0] = 5.f * ins24::holdLoop(0.2f * (g * hp + bp));
		ic[1] = g * bp + lp;
		// The peak never lifts the loop over DECAY; what is heard keeps half of it.
		const float more = 0.35f * (1.6f - k), trim = 1.f / std::max(1.f, (1.f + more) / k);
		v = (lp + more * bp) * std::sqrt(trim);
		dc += (6.2831853f * 30.f / sr) * (v - dc);
		v -= dc;
		grow += (0.25f * v - grow) * (6.2831853f * 60.f / sr);
		const float d = decay;
		fb = 5.f * ins24::holdLoop(0.2f * 1.05f * d * (2.f - d) * std::sqrt(trim) * v);
		level += (1.5f * clamp01(q[7]) - level) * lagC;
		// One chip, one voice: the two sides hear its taps apart.
		side += (0.3f * taps * (y[1] - y[2]) * norm - side) * postC;
		l += level * (v + side);
		r += level * (v - side);
	}
};

}  // namespace ins26
