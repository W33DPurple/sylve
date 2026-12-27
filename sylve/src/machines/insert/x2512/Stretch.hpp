#pragma once
// (lot 2512, effets) STRETCH: the sound of now, slowed without going down. At
// each EVERY of the clock the head starts from what is playing and walks slower
// than the music: a beat fills the bar; FREEZE stops the writing and the head: a
// drone. RECOLTE stretches a take to the tempo, SPECTRAL freezes one spectrum;
// neither slows what is being played, up to 64 times, at a pitch of its own.
//
// GRAIN after the stretch mode of Mutable Instruments Clouds (two windows, each
// placed where it looks like the one before: ref/moteurs/clouds_stretch/SOURCES.md;
// nothing of its code here). SMEAR: a long window whose phases are drawn again,
// what Nebulae's phase vocoder gives when it hardly moves; SIZE blurs its levels.
// QUALITY, the four recordings of Beads (its quick start): 48 kHz 16 bits, 32 kHz
// 12 bits, 24 kHz 12 bits, 24 kHz mu-law with wow and flutter.
// (est.): EVERY, the lengths, the wow, the filters.
#include "../sons3/Fft.hpp"
#include "../x2412b/Parts.hpp"

namespace ins26 {
using ins25::Ring;
using ins25::Rng;
using sons4::clamp01;
using sons4::clampf;

constexpr int kEverySteps = 6;
constexpr const char* kLabelsEvery[kEverySteps] = {"1/4", "1/2", "1 BAR", "2 BARS", "3/8", "3/4"};
constexpr float kEveryBeats[kEverySteps] = {1.f, 2.f, 4.f, 8.f, 1.5f, 3.f};
constexpr const char* kLabelsStretch[] = {"GRAIN", "SMEAR"};
constexpr int kQualities = 4;
constexpr const char* kLabelsQuality[kQualities] = {"BRIGHT", "COLD", "SUNNY", "SCORCHED"};
constexpr const char* kLabelsStill[] = {"LIVE", "FROZEN"};

struct StretchFx {
	static constexpr float kMemory = 10.5f, kLevel = 1.f;
	Ring ring;
	Rng rng;
	float sr = 48000.f, lagC = 0.f, live = 1.f, smear = 0.f;
	double head = 0.0;
	int64_t cell = 0;
	bool started = false;
	// GRAIN
	struct Grain {
		bool fresh = true;
	} g[2];
	double gAt[2] = {};
	float gDir[2] = {1.f, 1.f};
	float gPh = 0.f, gLen = 4800.f;
	// QUALITY
	float qPh = 1.f, held[2] = {}, lp[2][2] = {}, wow = 0.f, flut = 0.f, drift = 0.f;
	int cutOf = -1;  // the QUALITY its filter was worked out for
	float cutC = 1.f;
	// SMEAR: one frame of kN, made a piece at a time (never more than a stage a sample)
	int kN = 8192, job = 0, wait = 0, hopAt = 0;
	sons3::Fft fft;
	std::vector<sons3::Cpx> z;
	std::vector<float> win, mag[2], out[2];
	double frameAt[2] = {};
	float frameRate = 1.f, blur = 1.f, wide = 0.f;
	bool blurFresh = true;
	int count = 0;
	float rate = 1.f, speed = 0.25f;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		ring.prepare(kMemory, sr);
		lagC = 1.f / (0.02f * sr);
		cutOf = -1;
		kN = sr > 60000.f ? 16384 : 8192;  // (6 Hz a bin: a bass note keeps its place)
		fft.init(kN);
		z.assign(static_cast<size_t>(kN), sons3::Cpx());
		win.resize(static_cast<size_t>(kN));
		for (int i = 0; i < kN; i++)
			win[static_cast<size_t>(i)] = std::sin(sons4::kPi * (static_cast<float>(i) + 0.5f) / static_cast<float>(kN));
		for (int c = 0; c < 2; c++) {
			mag[c].assign(static_cast<size_t>(kN / 2 + 1), 0.f);
			out[c].assign(static_cast<size_t>(kN), 0.f);
		}
		reset();
	}
	sons4::Fed fed;
	void reset() {
		ring.clear();
		fed.reset();
		live = 1.f;
		smear = 0.f;
		head = 0.0;
		started = false;
		gPh = 0.f;
		g[0] = g[1] = Grain();
		gAt[0] = gAt[1] = 0.0;
		gDir[0] = gDir[1] = 1.f;
		gLen = 0.1f * sr;
		qPh = 1.f;
		wow = flut = drift = 0.f;
		for (int c = 0; c < 2; c++) {
			held[c] = lp[c][0] = lp[c][1] = 0.f;
			std::fill(out[c].begin(), out[c].end(), 0.f);
			std::fill(mag[c].begin(), mag[c].end(), 0.f);
		}
		job = wait = hopAt = count = 0;
		blurFresh = true;
	}
	/// SPEED 0..1: stopped, then 1/64 .. 1.
	static float speedOf(float v) { return v < 0.02f ? 0.f : std::exp2(-6.f * (1.f - clamp01(v))); }
	static float semis(float v) { return std::round(480.f * clamp01(v)) * 0.1f - 24.f; }
	/// The recording: what QUALITY leaves of the sound.
	void record(float l, float r, int q) {
		if (q == 0) {
			ring.put(l, r);
			return;
		}
		const float hz = q == 1 ? 32000.f : 24000.f;
		// COLD: a hold, its images left in; the tapes: filtered before and after.
		if (q != cutOf) {
			cutOf = q;
			cutC = 1.f - std::exp(-6.2831853f * (q == 1 ? 13000.f : q == 2 ? 9000.f : 5500.f) / sr);
		}
		const float a = cutC;
		float x[2] = {l, r};
		for (int c = 0; c < 2; c++) {
			lp[c][0] += a * (x[c] - lp[c][0]);
			x[c] = lp[c][0];
		}
		qPh += hz / sr;
		if (qPh >= 1.f) {
			qPh -= std::floor(qPh);
			for (int c = 0; c < 2; c++) {
				float v = clampf(x[c] * 0.1f, -1.f, 1.f);  // 10 V = full scale
				if (q == 3) {  // mu-law, 8 bits
					const float m = std::round(127.f * std::log1p(255.f * std::fabs(v)) / 5.545177f) / 127.f;
					v = std::copysign(std::expm1(5.545177f * m) / 255.f, v);
				}
				else
					v = std::round(v * 2048.f) / 2048.f;
				held[c] = 10.f * v;
			}
		}
		if (q == 1)
			ring.put(held[0], held[1]);
		else {
			for (int c = 0; c < 2; c++)
				lp[c][1] += a * (held[c] - lp[c][1]);
			ring.put(lp[0][1], lp[1][1]);
		}
	}
	/// The last place a piece of `len` frames read at `rt` may start.
	double latest(float len, float rt) const {
		const double ahead = live > 0.5f ? static_cast<double>(len) * std::max(0.f, rt - 1.f) : static_cast<double>(len) * rt;
		return static_cast<double>(ring.w) - 5.0 - ahead;
	}
	double earliest() const { return static_cast<double>(ring.w - ring.size()) + 0.3 * sr; }
	/// The start near `at` where the music looks most like what is read at `with`.
	double match(double at, double with, double top) const {
		constexpr int kPoints = 48;
		float want[kPoints], level = 0.f;
		const int gap = std::max(1, static_cast<int>(0.02f * sr) / kPoints);
		auto mono = [&](int64_t p) {
			const size_t i = 2u * (static_cast<uint32_t>(p) & ring.mask);
			return ring.d[i] + ring.d[i + 1];
		};
		const int64_t w0 = std::min(static_cast<int64_t>(with), ring.w - 1 - kPoints * gap);
		const double shift = static_cast<double>(w0) - with;
		for (int i = 0; i < kPoints; i++) {
			want[i] = mono(w0 + i * gap);
			level += want[i] * want[i];
		}
		if (level < 1e-3f)
			return at;
		const int reach = static_cast<int>(std::min(0.012f * sr, 0.2f * gLen));
		const int64_t a0 = static_cast<int64_t>(at + shift);
		auto score = [&](int o) {
			if (a0 + o + kPoints * gap >= ring.w)
				return -1e30f;
			float c = 0.f, e = 1e-3f;
			for (int i = 0; i < kPoints; i++) {
				const float x = mono(a0 + o + i * gap);
				c += x * want[i];
				e += x * x;
			}
			return c * std::fabs(c) / e;
		};
		int best = 0;
		float up = score(0);
		const int by = std::max(2, static_cast<int>(sr / 10000.f));
		for (int o = -reach; o <= reach; o += by)
			if (const float s = score(o); s > up)
				up = s, best = o;
		const int mid = best;
		for (int o = mid - by + 1; o < mid + by; o++)
			if (const float s = score(o); s > up)
				up = s, best = o;
		// (the fraction of `with` kept: in phase to less than a sample)
		return std::min(static_cast<double>(a0 + best) - shift, top);
	}
	void frame(int step) {
		const int logn = fft.logn;
		if (step < 8) {  // the window, an eighth at a time
			const int a = step * kN / 8, b = a + kN / 8;
			for (int i = a; i < b; i++) {
				float l, r, x;
				ring.read(frameAt[0] + static_cast<double>(i) * frameRate, l, x);
				ring.read(frameAt[1] + static_cast<double>(i) * frameRate, x, r);
				z[static_cast<size_t>(i)] = {l * win[static_cast<size_t>(i)] * win[static_cast<size_t>(i)], r * win[static_cast<size_t>(i)] * win[static_cast<size_t>(i)]};
			}
			return;
		}
		step -= 8;
		if (step <= logn) {
			fft.stage(z.data(), step, false);
			return;
		}
		step -= logn + 1;
		if (step < 8) {  // the levels kept, the phases drawn again
			const int half = kN / 2;
			for (int k = step * half / 8; k < (step + 1) * half / 8; k++) {
				if (k == 0) {
					z[0] = z[static_cast<size_t>(half)] = {};
					continue;
				}
				sons3::Cpx &p = z[static_cast<size_t>(k)], &n = z[static_cast<size_t>(kN - k)];
				const float lr = 0.5f * (p.re + n.re), li = 0.5f * (p.im - n.im), rr = 0.5f * (p.im + n.im), ri = 0.5f * (n.re - p.re);
				float ml = std::sqrt(lr * lr + li * li), mr = std::sqrt(rr * rr + ri * ri);
				const float a = blurFresh ? 1.f : blur;
				ml = mag[0][static_cast<size_t>(k)] += a * (ml - mag[0][static_cast<size_t>(k)]);
				mr = mag[1][static_cast<size_t>(k)] += a * (mr - mag[1][static_cast<size_t>(k)]);
				const float ph = sons4::kPi * rng.bi(), pr = ph + wide * sons4::kPi * rng.bi();
				const float al = ml * std::cos(ph), bl = ml * std::sin(ph), ar = mr * std::cos(pr), br = mr * std::sin(pr);
				p = {al - br, bl + ar};
				n = {al + br, ar - bl};
			}
			if (step == 7)
				blurFresh = false;
			return;
		}
		step -= 8;
		if (step <= logn)
			fft.stage(z.data(), step, true);
	}
	int frameSteps() const { return 8 + 2 * (fft.logn + 1) + 8; }
	/// q: SPEED, EVERY, PITCH, SIZE, MODE, QUALITY, SPREAD, FREEZE.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx& c) {
		const bool waited = !fed.full;
		const bool frozen = fed.ok(l, r, static_cast<int>(0.3f * sr), sr) && q[7] > 0.5f;
		const int quality = sons4::pos(q[5], kQualities);
		if ((count++ & 15) == 0) {
			rate = std::exp2(semis(q[2]) / 12.f);
			speed = speedOf(q[0]);
			wide = clamp01(q[6]);
			blur = std::exp2(-5.f * clamp01(q[3]));
		}
		live += ((frozen ? 0.f : 1.f) - live) * lagC * 4.f;
		if (!frozen || live > 0.01f)
			record(l * live, r * live, quality);
		const float beats = kEveryBeats[sons4::pos(q[1], kEverySteps)];
		const int64_t now = static_cast<int64_t>(std::floor(c.beats / static_cast<double>(beats) + 1e-6));
		if (!started || (now != cell && !frozen)) {
			head = static_cast<double>(ring.w);
			started = true;
		}
		cell = now;
		if (!frozen)
			head += speed;
		else if (waited)  // FREEZE was on before any sound (a session opened, a Stop): on the loudest heard, not where the head walked in silence
			head = static_cast<double>(ring.w) - static_cast<double>(fed.since) - 0.05 * sr;
		// The tape under SCORCHED: wow and flutter on what is read.
		float bend = 0.f;
		if (quality == 3) {
			wow += 0.7f / sr;
			wow -= std::floor(wow);
			flut += 6.3f / sr;
			flut -= std::floor(flut);
			bend = 0.0035f * std::sin(6.2831853f * wow) + 0.0012f * std::sin(6.2831853f * flut);
		}
		const float to = sons4::pos(q[4], 2) ? 1.f : 0.f;
		smear += clampf(to - smear, -lagC, lagC);
		float x = 0.f, y = 0.f;
		if (smear < 1.f) {
			// Two windows, half a length apart, a Hann each.
			const float step = 1.f / gLen;
			auto start = [&](int i) {
				const double top = latest(gLen, rate);
				double at = std::min(head, top);
				if (!g[1 - i].fresh)
					at = match(at, gAt[1 - i], top);
				gAt[i] = std::max(at, earliest());
				g[i].fresh = false;
				gDir[i] = 1.f;
			};
			if (gPh == 0.f && g[0].fresh)
				start(0);
			const float was = gPh;
			gPh += step;
			if (was < 0.5f && gPh >= 0.5f)
				start(1);
			if (gPh >= 1.f) {
				const float want = (0.03f * std::exp2(3.3f * clamp01(q[3]))) * sr;  // 30 .. 300 ms
				gPh = 0.f;
				gLen = want;
				start(0);
			}
			const float side = 0.025f * sr * wide;
			for (int i = 0; i < 2; i++) {
				if (g[i].fresh)
					continue;
				float p = gPh + (i ? 0.5f : 0.f);
				p -= std::floor(p);
				const float s = std::sin(sons4::kPi * p), e = s * s;
				float a, b, u;
				ring.read(gAt[i], a, u);
				ring.read(std::max(gAt[i] - side, earliest() - 0.05 * sr), u, b);
				x += e * a;
				y += e * b;
				gAt[i] += static_cast<double>(gDir[i] * rate * (1.f + bend));
				if (gAt[i] > static_cast<double>(ring.w) - 3.0) {  // the writing stopped under it: back again
					gAt[i] = static_cast<double>(ring.w) - 3.0;
					gDir[i] = -1.f;
				}
			}
		}
		if (smear > 0.f) {
			const int hop = kN / 2;
			const int each = std::max(1, hop / (frameSteps() + 2));
			if (job < frameSteps() && --wait <= 0) {
				if (job == 0) {
					frameRate = rate * (1.f + 2.f * bend);
					const float span = static_cast<float>(kN) * frameRate;
					// A frame is long: what plays now is at its end.
					const double top = static_cast<double>(ring.w) - 5.0 - span;
					frameAt[0] = std::max(std::min(head - 0.5 * span, top), earliest());
					frameAt[1] = std::max(frameAt[0] - 0.025 * sr * wide, earliest());
				}
				frame(job++);
				wait = each;
			}
			x += smear * (out[0][static_cast<size_t>(hopAt)] - x);
			y += smear * (out[1][static_cast<size_t>(hopAt)] - y);
			if (++hopAt >= hop) {
				hopAt = 0;
				// The second half of the frame before is under the first of this one.
				const float k = 1.633f / static_cast<float>(kN);
				const bool done = job >= frameSteps();
				for (int i = 0; i < hop; i++) {
					const size_t a = static_cast<size_t>(i), b = static_cast<size_t>(i + hop);
					out[0][a] = out[0][b] + (done ? k * win[a] * z[a].re : 0.f);
					out[1][a] = out[1][b] + (done ? k * win[a] * z[a].im : 0.f);
					out[0][b] = done ? k * win[b] * z[b].re : 0.f;
					out[1][b] = done ? k * win[b] * z[b].im : 0.f;
				}
				job = wait = 0;
			}
		}
		else if (job || hopAt || !blurFresh) {  // SMEAR left: nothing of it when it comes back
			job = wait = hopAt = 0;
			blurFresh = true;
			for (auto& o : out)
				std::fill(o.begin(), o.end(), 0.f);
		}
		l = kLevel * x;
		r = kLevel * y;
	}
};

}  // namespace ins26
