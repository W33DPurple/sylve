// CONFLUENCE, the notes of a piece.
#include "Notes.hpp"
#include "Bytes.hpp"
#include "Fourier.hpp"
#include "Library.hpp"
#include "NotesNet.hpp"
#include "Share.hpp"
#include <cstdio>

namespace confluence {
namespace notes {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr int kHop = 256;  // of the drums and of the bass: 5.8 ms

/// The sound with nothing over 0.45 of its new rate, one sample in `by`. Empty: given up.
std::vector<float> thin(const std::vector<float>& x, int by, const Gate& gate) {
	const int side = 24 * by;
	std::vector<float> w(size_t(2 * side + 1));
	double sum = 0.0;
	for (int k = -side; k <= side; k++) {
		const double u = 0.9 * k / by, s = k ? std::sin(kPi * u) / (kPi * u) : 1.0, r = double(k) / (side + 1);
		sum += w[size_t(k + side)] = float(s * (0.42 + 0.5 * std::cos(kPi * r) + 0.08 * std::cos(2 * kPi * r)));
	}
	for (float& v : w) v = float(v / sum);
	std::vector<float> y(x.size() / size_t(by) + 1);
	const int64_t n = int64_t(x.size());
	for (size_t i = 0; i < y.size(); i++) {
		if (!(i & 0xFFFF) && !gate.pass()) return {};
		const int64_t c = int64_t(i) * by, a = std::max<int64_t>(-side, -c), z = std::min<int64_t>(side, n - 1 - c);
		const float *p = x.data() + c, *q = w.data() + side;
		float s = 0.f;
		for (int64_t k = a; k <= z; k++) s += p[k] * q[k];
		y[i] = s;
	}
	return y;
}
/// The value under which `share` of them are.
float at(std::vector<float> v, double share) {
	if (v.empty()) return 0.f;
	const size_t k = std::min(v.size() - 1, size_t(share * double(v.size())));
	std::nth_element(v.begin(), v.begin() + std::ptrdiff_t(k), v.end());
	return v[k];
}

}  // namespace

// ---------------------------------------------------------------- the drums
//
// The picture of the sound (32 bands) is the sum of three things that come and go: a kick, a snare, a
// hat. Their colours start from what such drums sound like and move towards those of this piece
// (non-negative factorisation with templates that adapt: Dittmar and Gärtner, DAFx 2014; the code is ours).

namespace {
constexpr int kBands = 32, kKinds = 3;  // kick, snare, hat
/// Where something starts near `c` (samples): the block of 64 that gains the most on what it comes from.
/// `sharp`: heard through its highs, the long low end of a kick kept out of it.
double attack(const std::vector<float>& x, double c, double before, double after, bool sharp = false) {
	constexpr int kBlock = 64;
	const int64_t a = std::max<int64_t>(0, int64_t((c - before * kRate) / kBlock)), z = std::min<int64_t>(int64_t(x.size()) / kBlock, int64_t((c + after * kRate) / kBlock) + 1);
	float e[96], most = 0.f, top = 0.f;
	int n = 0;
	int64_t best = std::max<int64_t>(0, int64_t(c / kBlock));
	for (int64_t b = a; b < z && n < 96; b++, n++) {
		float s = 0.f;
		for (int k = 0; k < kBlock; k++) {
			const size_t i = size_t(b * kBlock + k);
			const float d = !sharp ? x[i] : i > 1 ? x[i] - 2.f * x[i - 1] + x[i - 2] : 0.f;
			s += d * d;
		}
		most = std::max(most, e[n] = std::sqrt(s));
	}
	for (int k = 1; k < n; k++) {
		const float before = std::max(e[k - 1], e[std::max(0, k - 3)]), after = std::max(e[k], e[std::min(n - 1, k + 1)]), up = (after - before) / (before + 0.15f * most);
		if (up > top) top = up, best = a + k;
	}
	return double(best * kBlock);
}
}  // namespace

std::vector<Note> drums(const std::vector<float>& x, const Gate& gate) {
	constexpr int kSize = 1024;
	std::vector<Note> out;
	const int frames = int(x.size() / kHop) + 1;
	if (int(x.size()) < kSize) return out;
	Fourier fft(kSize);
	int edge[kBands + 1];
	double middle[kBands];
	for (int b = 0; b <= kBands; b++) edge[b] = std::max(b ? edge[b - 1] + 1 : 1, int(std::lround(40.0 * std::exp2(b * std::log2(17000.0 / 40.0) / kBands) * kSize / kRate)));
	for (int b = 0; b < kBands; b++) middle[b] = std::sqrt(double(edge[b]) * edge[b + 1]) * kRate / kSize;
	std::vector<float> v(size_t(frames) * kBands), window(kSize), re(kSize), im(kSize);
	for (int k = 0; k < kSize; k++) window[size_t(k)] = float(0.5 - 0.5 * std::cos(2 * kPi * k / kSize));
	double all = 0.0;
	for (int t = 0; t < frames; t += 2) {  // two frames a transform
		if (!(t & 4095) && !gate.pass()) return out;
		for (int k = 0; k < kSize; k++) {
			const int64_t a = int64_t(t) * kHop + k - kSize / 2, b = a + kHop;
			re[size_t(k)] = a >= 0 && a < int64_t(x.size()) ? x[size_t(a)] * window[size_t(k)] : 0.f;
			im[size_t(k)] = b >= 0 && b < int64_t(x.size()) ? x[size_t(b)] * window[size_t(k)] : 0.f;
		}
		fft.run(re.data(), im.data());
		for (int b = 0; b < kBands; b++) {
			float s0 = 0.f, s1 = 0.f;
			for (int k = edge[b]; k < edge[b + 1]; k++) { float p, q; fft.split(re.data(), im.data(), k, p, q); s0 += p * p, s1 += q * q; }
			v[size_t(t * kBands + b)] = std::sqrt(s0), all += v[size_t(t * kBands + b)];
			if (t + 1 < frames) v[size_t((t + 1) * kBands + b)] = std::sqrt(s1), all += v[size_t((t + 1) * kBands + b)];
		}
	}
	if (all < 1e-3 * frames) return out;  // nothing there
	// the colours
	float w0[kKinds][kBands], w[kKinds][kBands];
	for (int b = 0; b < kBands; b++) {
		const double f = middle[b], o = std::log2(f / 200.0);
		w0[0][b] = float(std::exp(-f * f / (2 * 95.0 * 95.0)) + 0.01);
		w0[1][b] = float(0.8 * std::exp(-o * o / 0.5) + (f > 500.0 ? 0.35 : 0.02));
		w0[2][b] = float(f > 5000.0 ? 1.0 : f > 2500.0 ? 0.12 : 0.004);
	}
	for (auto& c : w0) { float s = 0.f; for (float g : c) s += g; for (float& g : c) g /= s; }
	std::copy(&w0[0][0], &w0[0][0] + kKinds * kBands, &w[0][0]);
	std::vector<float> h(size_t(frames) * kKinds, float(all / frames / kKinds));
	constexpr int kTurns = 30;
	for (int turn = 0; turn < kTurns; turn++) {
		if (!gate.pass()) return out;
		double up[kKinds][kBands] = {}, down[kKinds] = {};
		for (int t = 0; t < frames; t++) {
			const float* a = &v[size_t(t * kBands)];
			float* g = &h[size_t(t * kKinds)];
			float r[kBands], n[kKinds] = {};
			for (int b = 0; b < kBands; b++) r[b] = a[b] / (g[0] * w[0][b] + g[1] * w[1][b] + g[2] * w[2][b] + 1e-9f);
			for (int k = 0; k < kKinds; k++) {
				for (int b = 0; b < kBands; b++) n[k] += r[b] * w[k][b];
				g[k] *= n[k];
				if (turn >= 8) { down[k] += g[k]; for (int b = 0; b < kBands; b++) up[k][b] += g[k] * r[b]; }
			}
		}
		if (turn < 8) continue;
		const double stay = std::max(0.35, 1.0 - double(turn - 8) / (kTurns - 8));  // what they keep of where they started
		for (int k = 0; k < kKinds; k++) {
			double s = 0.0;
			for (int b = 0; b < kBands; b++) s += up[k][b] *= w[k][b];
			if (s > 0.0) for (int b = 0; b < kBands; b++) w[k][b] = float(stay * w0[k][b] + (1.0 - stay) * up[k][b] / s);
		}
	}
	// the strokes
	auto H = [&](int t, int k) { return t >= 0 && t < frames ? h[size_t(t * kKinds + k)] : 0.f; };
	auto rise = [&](int t, int k) { return std::max(0.f, H(t, k) - H(t - 2, k)); };
	struct Hit { int t; float f; };
	std::vector<Hit> hit[kKinds];
	float big[kKinds] = {};
	for (int k = 0; k < kKinds; k++) {
		std::vector<float> tops;
		for (int t = 0; t < frames + 2; t++) {
			const float f = rise(t, k);
			bool top = f > 0.f;
			for (int d = 1; d <= 7 && top; d++) top = f > rise(t - d, k) && f >= rise(t + d, k);
			if (!top) continue;
			// a snare goes on after its stroke; the click of a kick does not
			float g = f;
			if (k == 1) {
				g = std::min(f, 0.4f * (H(t + 3, 1) + H(t + 4, 1) + H(t + 5, 1) + H(t + 6, 1)));
				float noise = 0.f, share = 1e-9f;  // nor does a kick hiss
				for (int b = 0; b < kBands; b++)
					if (middle[b] > 1000.0 && middle[b] < 4500.0) { share += w[1][b]; for (int d = 3; d <= 6; d++) noise += t + d < frames ? v[size_t((t + d) * kBands + b)] : 0.f; }
				g = std::min(g, 0.4f * noise / share);
			}
			hit[k].push_back({t, g}), tops.push_back(g);
		}
		const float most = at(tops, 0.999);
		tops.erase(std::remove_if(tops.begin(), tops.end(), [&](float f) { return f < 0.2f * most; }), tops.end());
		big[k] = at(tops, 0.8);
	}
	constexpr float least[kKinds] = {0.25f, 0.25f, 0.13f};  // of a usual one; a closed hat under the tail of an open one hardly shows
	const float loudest = std::max(big[0], std::max(big[1], big[2]));
	for (int k = 0; k < kKinds; k++) {
		if (big[k] < 0.03f * loudest) continue;  // the piece has none
		for (size_t n = 0; n < hit[k].size(); n++) {
			const Hit& q = hit[k][n];
			if (q.f < least[k] * big[k]) continue;
			Note o;
			o.at = attack(x, (q.t - 1) * double(kHop), k ? 0.02 : 0.05, 0.015, k > 0) / kRate, o.len = 0.06;  // the low end of a kick comes late
			o.force = std::min(1.f, 0.85f * std::sqrt(q.f / big[k]));
			o.key = k == 0 ? 36 : k == 1 ? 38 : 42;
			if (k == 2) {  // open: still there 70 ms later (or just before the next one)
				int late = q.t + int(0.07 * kRate / kHop);
				for (size_t m = n + 1; m < hit[k].size() && hit[k][m].t < late + 3; m++) if (hit[k][m].f > least[k] * big[k]) { late = std::max(q.t + 5, hit[k][m].t - 3); break; }
				float top = 0.f;
				for (int t = q.t - 1; t <= q.t + 3; t++) top = std::max(top, H(t, 2));
				bool snare = false;  // its own tail is up there too (and its stroke: one with much hiss is given a closed hat with it)
				for (const Hit& s : hit[1]) snare = snare || (std::abs(s.t - q.t) <= 4 && s.f > least[1] * big[1]);
				const float before = H(q.t - 4, 2), tail = (H(late, 2) - 0.75f * before) / std::max(1e-9f, top - before);
				if (tail > (snare ? 0.75f : 0.28f)) o.key = 46;
			}
			out.push_back(o);
		}
	}
	std::sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.at != b.at ? a.at < b.at : a.key < b.key; });
	return out;
}

// ---------------------------------------------------------------- the bass
//
// How much the sound looks like itself, moved by each period (the normalised correlation of Talkin's
// RAPT, 1995, which a note that dies away does not trouble); then the path of keys that costs the least;
// a new note where the key changes or where the sound is struck again.

std::vector<Note> bass(const std::vector<float>& x, int threads, const Gate& gate) {
	constexpr int kBy = 4, kStep = kHop / kBy, kLow = 23, kHigh = 64, kStates = kHigh - kLow + 1, kSpan = 384, kLong = 360;
	std::vector<float> y = thin(x, kBy, gate);
	if (!gate.pass()) return {};
	for (int turn = 0; turn < 2; turn++) {  // without what is over 600 Hz: a filter that sweeps changes it from one period to the next
		float s = 0.f;
		std::vector<float> was(8, 0.f);
		for (size_t k = 0; k < y.size(); k++) s += y[k] - was[k & 7], was[k & 7] = y[k], y[k] = s / 8.f;
	}
	y.erase(y.begin(), y.begin() + std::min<std::ptrdiff_t>(7, std::ptrdiff_t(y.size())));  // its delay
	const int frames = int(x.size() / kHop);
	const double rate = kRate / kBy;
	std::vector<Note> out;
	if (frames < 16) return out;
	// how loud, over 23 ms
	std::vector<float> loud(size_t(frames), 0.f);
	for (int t = 0; t < frames; t++) {
		if (!(t & 4095) && !gate.pass()) return out;
		float s = 0.f;
		const int a = std::max(0, t * kHop - 512), z = std::min(int(x.size()), t * kHop + 512);
		for (int k = a; k < z; k++) s += x[size_t(k)] * x[size_t(k)];
		loud[size_t(t)] = std::sqrt(s / 1024.f);
	}
	const float usual = at(loud, 0.9);
	if (usual < 1e-4f) return out;
	const float still = usual * 0.06f;  // 24 dB under
	std::vector<float> cost(size_t(frames) * kStates, 1.f);
	const int blocks = (frames + 255) / 256;
	std::vector<double> power(y.size() + 1, 0.0);
	for (size_t k = 0; k < y.size(); k++) power[k + 1] = power[k] + double(y[k]) * y[k];
	stems::share(blocks, threads, [&](int block) {
		if (!gate.pass()) return;
		std::vector<float> d(kLong + 2, 1.f);
		for (int t = block * 256; t < std::min(frames, (block + 1) * 256); t++) {
			if (loud[size_t(t)] < still) continue;
			for (int u = 24; u < kLong + 2; u++) {  // the two stretches it compares, around `t`
				const int64_t from = int64_t(t) * kStep - (kSpan + u) / 2;
				if (from < 0 || from + kSpan + u >= int64_t(y.size())) { d[size_t(u)] = 1.f; continue; }
				const float *p = y.data() + from, *q = p + u;
				float s = 0.f;
				for (int k = 0; k < kSpan; k++) s += p[k] * q[k];
				const double a = power[size_t(from + kSpan)] - power[size_t(from)], b = power[size_t(from + u + kSpan)] - power[size_t(from + u)];
				d[size_t(u)] = a > 1e-9 && b > 1e-9 ? float(1.0 - s / std::sqrt(a * b)) : 1.f;
			}
			for (int k = 0; k < kStates; k++) {
				const double period = rate / (440.0 * std::exp2((kLow + k - 69) / 12.0));
				const int a = std::max(1, int(std::floor(period * 0.972))), z = std::min(kLong + 1, int(std::ceil(period * 1.029)));
				int best = a;
				for (int u = a; u <= z; u++) if (d[size_t(u)] < d[size_t(best)]) best = u;
				const bool dip = d[size_t(best)] <= d[size_t(best - 1)] && d[size_t(best)] <= d[size_t(std::min(kLong + 1, best + 1))];  // a slow wave looks like itself at once
				cost[size_t(t * kStates + k)] = d[size_t(best)] + (dip ? 0.f : 0.25f) + 0.003f * float(kStates - k);  // twice a period fits as well: the shorter one wins
			}
		}
	});
	if (!gate.pass()) return out;
	// the path; the last state: no pitch
	constexpr float kNone = 0.32f, kMove = 1.2f, kEnter = 0.5f;
	std::vector<float> sum(kStates + 1, 0.f), next(kStates + 1);
	std::vector<uint8_t> back(size_t(frames) * (kStates + 1));
	for (int t = 0; t < frames; t++) {
		int best = 0;
		for (int k = 1; k < kStates; k++) if (sum[size_t(k)] < sum[size_t(best)]) best = k;
		const float move = sum[size_t(best)] + kMove, enter = sum[kStates] + kEnter;
		for (int k = 0; k < kStates; k++) {
			float c = sum[size_t(k)];
			int b = k;
			if (move < c) c = move, b = best;
			if (enter < c) c = enter, b = kStates;
			next[size_t(k)] = c + cost[size_t(t * kStates + k)], back[size_t(t * (kStates + 1) + k)] = uint8_t(b);
		}
		const float leave = sum[size_t(best)] + kEnter;
		next[kStates] = std::min(sum[kStates], leave) + (loud[size_t(t)] < still ? 0.f : kNone), back[size_t(t * (kStates + 1) + kStates)] = uint8_t(leave < sum[kStates] ? best : kStates);
		sum.swap(next);
	}
	std::vector<int> key(size_t(frames), -1);
	int k = int(std::min_element(sum.begin(), sum.end()) - sum.begin());
	for (int t = frames - 1; t >= 0; t--) key[size_t(t)] = k < kStates ? kLow + k : -1, k = back[size_t(t * (kStates + 1) + k)];
	// struck again: louder by 3 dB than it just was, and rising the fastest there
	auto db = [&](int t) { return 20.f * std::log10(std::max(loud[size_t(std::max(0, std::min(frames - 1, t)))], still * 0.1f)); };
	std::vector<uint8_t> struck(size_t(frames), 0);
	for (int t = 2; t < frames - 6; t++) {
		const float r = db(t + 2) - db(t - 2);
		if (r < 2.f || loud[size_t(t + 3)] < still * 2.f) continue;
		bool top = true;
		for (int d = 1; d <= 6 && top; d++) top = r > db(t - d + 2) - db(t - d - 2) && r >= db(t + d + 2) - db(t + d - 2);
		float low = 1e9f, high = -1e9f, was = -1e9f;
		for (int d = 0; d <= 8; d++) low = std::min(low, db(t - d)), high = std::max(high, db(t + d));
		for (int d = 4; d <= 22; d++) was = std::max(was, db(t - d));
		// a dip that comes back to where it was is a kick that went through, unless it was silence
		struck[size_t(t)] = top && high - low > 3.f && (high > was + 1.5f || high - low > 15.f);
	}
	const int least = int(0.05 * kRate / kHop);
	for (int t = 0; t < frames;) {
		if (key[size_t(t)] < 0) { t++; continue; }
		int from = t, z = t + 1;
		while (z < frames && key[size_t(z)] == key[size_t(t)] && !(struck[size_t(z)] && z - from > least)) z++;
		// its start is the stroke nearby; the pitch is only sure some way into the note
		for (int d = 0; d <= 9 && from - d >= 0; d++) if (struck[size_t(from - d)]) { from -= d; break; }
		else if (from + d < z && d < 6 && struck[size_t(from + d)]) { from += d; break; }
		float top = 0.f;
		for (int u = from; u < z; u++) top = std::max(top, loud[size_t(u)]);
		int end = z;
		while (end > from + 1 && loud[size_t(end - 1)] < 0.1f * top) end--;
		t = z;
		if (end - from < least || top < still * 2.f) continue;
		Note n;
		n.at = struck[size_t(from)] ? attack(x, from * double(kHop), 0.02, 0.015) / kRate : from * kHop / kRate;
		n.len = end * kHop / kRate - n.at, n.key = key[size_t(z - 1)], n.force = std::min(1.f, 0.8f * std::sqrt(top / usual));
		if (!out.empty() && n.at < out.back().at + out.back().len) {
			if (n.at < out.back().at + 0.03) continue;
			out.back().len = n.at - out.back().at;
		}
		out.push_back(n);
	}
	return out;
}

// ---------------------------------------------------------------- any number of notes

std::vector<Note> melody(const std::vector<float>& x, int threads, const Gate& gate, std::atomic<float>* done) {
	constexpr int kShared = 30, kKept = kNetFrames - kShared, kNext = kNetIn - kShared * kNetHop, kBefore = kShared / 2 * kNetHop;
	const std::vector<float> y = thin(x, 2, gate);
	if (!gate.pass()) return {};
	const int windows = int(y.size()) / kNext + 1, frames = windows * kKept;
	std::vector<float> note(size_t(frames) * kKeys, 0.f), onset(note.size(), 0.f), level(note.size(), -100.f);
	std::atomic<int> ready{0};
	stems::share(std::max(1, std::min(threads, windows)), threads, [&](int worker) {
		Net net;
		std::vector<float> in(kNetIn), a(size_t(kNetFrames) * kKeys), b(a.size()), c(a.size());
		for (int w = worker; w < windows; w += std::max(1, std::min(threads, windows))) {
			if (!gate.pass()) return;
			float most = 0.f;
			for (int k = 0; k < kNetIn; k++) {
				const int64_t p = int64_t(w) * kNext - kBefore + k;
				in[size_t(k)] = p >= 0 && p < int64_t(y.size()) ? y[size_t(p)] : 0.f, most = std::max(most, std::fabs(in[size_t(k)]));
			}
			if (most > 1e-3f) {  // it stretches what it hears: silence would be full of notes
				net.run(in.data(), a.data(), b.data(), c.data());
				std::copy_n(c.data() + kShared / 2 * kKeys, kKept * kKeys, level.data() + size_t(w) * kKept * kKeys);
				std::copy_n(a.data() + kShared / 2 * kKeys, kKept * kKeys, note.data() + size_t(w) * kKept * kKeys);
				std::copy_n(b.data() + kShared / 2 * kKeys, kKept * kKeys, onset.data() + size_t(w) * kKept * kKeys);
			}
			if (done) *done = float(++ready) / float(windows);
		}
	});
	std::vector<Note> out;
	if (!gate.pass()) return out;
	auto seconds = [&](int t) { return (double(t / kKept) * kNext + (t % kKept) * kNetHop) / kNetRate; };
	auto N = [&](int t, int k) -> float& { return note[size_t(t * kKeys + k)]; };
	// starts seen by the network, and those a note that swells shows (basic_pitch/note_creation.py)
	std::vector<float> start(note.size(), 0.f);
	float most = 0.f, steep = 0.f;
	for (float v : onset) most = std::max(most, v);
	for (int t = 2; t < frames; t++)
		for (int k = 0; k < kKeys && t % kKept > 1; k++) {  // not where two windows meet
			const float d = std::min(N(t, k) - N(t - 1, k), N(t, k) - N(t - 2, k)); 
			start[size_t(t * kKeys + k)] = std::max(0.f, d), steep = std::max(steep, d);
		}
	for (size_t i = 0; i < start.size(); i++) start[i] = std::max(onset[i], steep > 0.f ? start[i] * most / steep : 0.f);
	constexpr float kStart = 0.5f, kSound = 0.3f;
	constexpr int kLeast = 5, kHole = 11;  // frames of 11.6 ms: 58 ms, where they take 128: a sixteenth at 140 is 107
	auto D = [&](int t, int k) { return level[size_t(std::max(0, std::min(frames - 1, t)) * kKeys + k)]; };
	// struck while it sounded: it has to be as loud as it was, at least, or it only goes on under another note
	auto again = [&](int t, int k) {
		bool on = true;
		for (int d = 2; d <= 5; d++) on = on && t >= d && N(t - d, k) > kSound;
		return !on || D(t + 5, k) > D(t - 5, k) - 0.5f;
	};
	std::vector<float> left = note;
	auto L = [&](int t, int k) -> float& { return left[size_t(t * kKeys + k)]; };
	auto clear = [&](int t, int k) { L(t, k) = 0.f; if (k + 1 < kKeys) L(t, k + 1) = 0.f; if (k) L(t, k - 1) = 0.f; };
	auto put = [&](int a, int z, int k) {
		float s = 0.f;
		for (int t = a; t < z; t++) s += N(t, k);
		Note n;
		n.at = std::max(0.0, seconds(a)), n.len = seconds(z) - n.at, n.key = 21 + k, n.force = std::min(1.f, s / float(z - a));
		out.push_back(n);
	};
	for (int t = frames - 2; t > 0; t--)
		for (int k = kKeys - 1; k >= 0; k--) {
			const float s = start[size_t(t * kKeys + k)];
			if (s < kStart || !again(t, k) || s <= start[size_t((t - 1) * kKeys + k)] || s <= start[size_t((t + 1) * kKeys + k)]) continue;
			int i = t + 1, hole = 0;
			while (i < frames - 1 && hole < kHole) hole = L(i, k) < kSound ? hole + 1 : 0, i++;
			i -= hole;
			if (i - t <= kLeast) continue;
			for (int u = t; u < i; u++) clear(u, k);
			put(t, i, k);
		}
	// what still sounds and had no start, the surest first
	std::vector<std::pair<float, int>> rest;
	for (size_t i = 0; i < left.size(); i++) if (left[i] > kSound) rest.push_back({left[i], int(i)});
	std::sort(rest.begin(), rest.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
	for (const auto& r : rest) {
		const int mid = r.second / kKeys, k = r.second % kKeys;
		if (L(mid, k) <= kSound) continue;
		L(mid, k) = 0.f;
		int i = mid + 1, hole = 0;
		while (i < frames - 1 && hole < kHole) hole = L(i, k) < kSound ? hole + 1 : 0, clear(i, k), i++;
		const int z = i - 1 - hole;
		i = mid - 1, hole = 0;
		while (i > 0 && hole < kHole) hole = L(i, k) < kSound ? hole + 1 : 0, clear(i, k), i--;
		const int a = i + 1 + hole;
		if (z - a > 11) put(a, z, k);
	}
	std::sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.at != b.at ? a.at < b.at : a.key < b.key; });
	// what is not a note: nothing at its own pitch (an octave too low), or the harmonic of a surer one that starts with it
	std::vector<Note> kept;
	for (size_t i = 0; i < out.size(); i++) {
		const Note& n = out[i];
		const int k = n.key - 21, t = int(n.at * kNetRate / kNetHop * kKept * kNetHop / kNext) + std::min(8, int(n.len * 40));
		float most = -100.f;
		for (int o = 0; o < kKeys; o++) most = std::max(most, D(t, o));
		bool ghost = D(t, k) < most - 30.f;
		for (int o : {12, 19, 24, 28, 31}) if (k + o < kKeys && !ghost && n.force < 0.5f) ghost = D(t, k) < D(t, k + o) - 15.f;
		for (size_t j = i; j-- > 0 && out[j].at > n.at - 0.06 && !ghost;) for (int o : {12, 19, 24, 28, 31}) ghost = ghost || (out[j].key == n.key - o && n.force < 0.72f * out[j].force);
		for (size_t j = i + 1; j < out.size() && out[j].at < n.at + 0.06 && !ghost; j++) for (int o : {12, 19, 24, 28, 31}) ghost = ghost || (out[j].key == n.key - o && n.force < 0.72f * out[j].force);
		if (!ghost) kept.push_back(n);
	}
	return kept;
}

// ---------------------------------------------------------------- a piece

namespace {
/// A kick takes the bass away with it for a while: a note that starts with it is seen late, and what comes
/// back is not a new note. What is on a line of the grid is believed.
void mend(std::vector<Note>& low, const std::vector<Note>& beat, const Grid& g) {
	if (!g.ok()) return;
	auto off = [&](const Note& n) { return std::fabs(g.snap(n.at, 0.25) - n.at); };
	for (size_t k = 0; k < low.size(); k++)
		for (const Note& d : beat)
			if (d.key == 36 && low[k].at > d.at + 0.015 && low[k].at < d.at + 0.085 && off(low[k]) > 0.012 && off(d) < off(low[k]) && (!k || low[k - 1].at + low[k - 1].len < d.at + 0.03)) {
				low[k].len += low[k].at - d.at, low[k].at = d.at;
				if (k) low[k - 1].len = std::min(low[k - 1].len, low[k].at - low[k - 1].at);
				break;
			}
	for (size_t k = 1; k < low.size();) {
		Note &a = low[k - 1], &b = low[k];
		bool kick = false;
		for (const Note& d : beat) kick = kick || (d.key == 36 && d.at > b.at - 0.2 && d.at < b.at - 0.04);
		if (kick && a.key == b.key && b.at - a.at - a.len < 0.08 && off(b) > 0.018) a.len = b.at + b.len - a.at, low.erase(low.begin() + std::ptrdiff_t(k));
		else k++;
	}
}
}  // namespace

std::vector<Line> listen(const Track& t, const Stems* s, What what, double from, double to, int threads, const Gate& gate, std::atomic<float>* done) {
	const int64_t a = std::max<int64_t>(0, int64_t(from * t.rate)), z = to > 0.0 ? std::min(t.frames, int64_t(to * t.rate)) : t.frames;
	std::vector<Line> out;
	if (z <= a) return out;
	constexpr int64_t kQuiet = 4410;  // before it, so that what starts with it has a start
	/// The part `q` (3: what the others leave; 4: the piece).
	auto mono = [&](int q) {
		std::vector<float> x(size_t(z - a + kQuiet));
		for (int64_t i = a; i < z; i++) {
			float v = q >= 3 ? (t.pcm[size_t(2 * i)] + t.pcm[size_t(2 * i + 1)]) * 0.5f * t.scale : 0.f;
			for (int p = 0; p < 3; p++) if (q == 3 || q == p) v += (q == 3 ? -0.5f : 0.5f) * Stems::kScale * float(s->part[p][size_t(2 * i)] + s->part[p][size_t(2 * i + 1)]);
			x[size_t(i - a + kQuiet)] = v;
		}
		return x;
	};
	auto add = [&](const char* name, bool beat, std::vector<Note> n) {
		for (Note& k : n) k.at = std::max(0.0, k.at + double(a - kQuiet) / t.rate);
		out.push_back({name, beat, std::move(n)});
	};
	std::atomic<float> half{0.f};
	switch (what) {
		case PARTS:
			if (!s) return out;
			add("Voice", false, melody(mono(stems::VOICE), threads, gate, done ? done : &half));
			if (!gate.pass()) return {};
			add("Drums", true, drums(mono(stems::DRUMS), gate));
			if (!gate.pass()) return {};
			add("Bass", false, bass(mono(stems::BASS), threads, gate)), mend(out[2].notes, out[1].notes, t.facts.grid);
			if (done) *done = 0.f;
			add("Rest", false, melody(mono(stems::REST), threads, gate, done ? done : &half));
			break;
		case MELODY: add("Notes", false, melody(mono(4), threads, gate, done ? done : &half)); break;
		case BASSLINE: add("Bass", false, bass(mono(4), threads, gate)); break;
		case BEAT: add("Drums", true, drums(mono(4), gate)); break;
	}
	if (!gate.pass()) out.clear();
	return out;
}
void toSixteenths(std::vector<Line>& lines, const Grid& g) {
	if (!g.ok()) return;
	const double step = g.beat() / 4;
	for (Line& l : lines) {
		std::vector<Note> out;
		for (Note n : l.notes) {
			const double a = g.snap(n.at, 0.25);
			n.len = std::max(1.0, std::round((n.at + n.len - a) / step)) * step, n.at = a;
			bool twin = false;
			for (size_t k = out.size(); k-- > 0 && out[k].at > a - step / 2 && !twin;)
				if (out[k].key == n.key) twin = true, out[k].len = std::max(out[k].len, n.len), out[k].force = std::max(out[k].force, n.force);
			if (!twin) out.push_back(n);
		}
		for (size_t k = 0; k < out.size(); k++)  // the same key again: the one before lets go
			for (size_t m = k + 1; m < out.size() && out[m].at < out[k].at + out[k].len - step / 2; m++)
				if (out[m].key == out[k].key || l.name == "Bass") { out[k].len = std::max(step, out[m].at - out[k].at); break; }
		if (l.name == "Bass")  // one at a time: the first of a step stays
			for (size_t k = 1; k < out.size();) out[k].at < out[k - 1].at + step / 2 ? void(out.erase(out.begin() + std::ptrdiff_t(k))) : void(k++);
		l.notes = std::move(out);
	}
}

// ---------------------------------------------------------------- the file

namespace {
constexpr int kBeat = 480;
void big(std::string& s, uint32_t v, int bytes) { while (bytes--) s += char(v >> (8 * bytes)); }
void spread(std::string& s, uint32_t v) {  // a time: seven bits a byte
	for (int k = 4; k > 0; k--) if (v >> (7 * k)) s += char(0x80 | ((v >> (7 * k)) & 127));
	s += char(v & 127);
}
void track(std::string& s, const std::string& body) { s += "MTrk", big(s, uint32_t(body.size() + 4), 4), s += body, s += std::string("\0\xFF\x2F\0", 4); }
std::string named(const std::string& name) { std::string b("\0\xFF\x03", 3); spread(b, uint32_t(name.size())); return b + name; }
}  // namespace

std::string midiFile(const std::vector<Line>& lines, const Grid& g) {
	const double bpm = g.ok() ? g.bpm : 120.0, beat = 60.0 / bpm;
	double from = 0.0, first = 1e9;
	for (const Line& l : lines) for (const Note& n : l.notes) first = std::min(first, n.at);
	if (g.ok()) {
		from = g.secondsAt(4.0 * std::ceil((g.beatAt(0.0) - 0.05) / 4.0));  // the first bar line of the file
		if (first < from - beat / 8) from -= 4 * beat;
	}
	std::string s("MThd");
	big(s, 6, 4), big(s, 1, 2), big(s, uint32_t(lines.size() + 1), 2), big(s, kBeat, 2);
	std::string t = named("Sylve");
	t += std::string("\0\xFF\x51\x03", 4), big(t, uint32_t(std::lround(60e6 / bpm)), 3);
	t += std::string("\0\xFF\x58\x04\x04\x02\x18\x08", 8);
	track(s, t);
	int channel = 0;
	for (const Line& l : lines) {
		struct Event { uint32_t at; uint8_t kind, key, force; };  // `kind` 0: let go, before what is struck at the same time
		std::vector<Event> e;
		const int c = l.drums ? 9 : channel++;
		for (const Note& n : l.notes) {
			const uint32_t a = uint32_t(std::max(0L, std::lround((n.at - from) / beat * kBeat))), z = uint32_t(std::max(long(a) + 10, std::lround((n.at + n.len - from) / beat * kBeat)));
			const uint8_t key = uint8_t(std::max(0, std::min(127, n.key)));
			e.push_back({a, 1, key, uint8_t(std::max(1L, std::min(127L, std::lround(n.force * 127.f))))}), e.push_back({z, 0, key, 0});
		}
		std::stable_sort(e.begin(), e.end(), [](const Event& a, const Event& b) { return a.at != b.at ? a.at < b.at : a.kind < b.kind; });
		std::string b = named(l.name);
		uint32_t now = 0;
		for (const Event& k : e) spread(b, k.at - now), now = k.at, b += char((k.kind ? 0x90 : 0x80) | c), b += char(k.key), b += char(k.kind ? k.force : 64);
		track(s, b);
	}
	return s;
}

bool hear(const Order& o, std::vector<Line>& lines, const Gate& gate, std::atomic<float>& done, std::string& said) {
	Track t;
	if (!decodeFile(o.path, float(kRate), t, said, &gate.stop)) return false;
	t.facts.grid = o.grid;
	Stems s;
	if (o.what == PARTS && (stems::fits(o.parts, o.path, said) != stems::Fit::GOOD || !stems::read(o.parts, t, s, said, &gate.stop))) return false;
	lines = listen(t, o.what == PARTS ? &s : nullptr, o.what, o.from, o.until, o.threads, gate, &done);
	return gate.pass();
}
bool write(const Order& o, const Gate& gate, std::atomic<float>& done, std::string& said) {
	std::vector<Line> lines;
	if (!hear(o, lines, gate, done, said)) return false;
	size_t n = 0;
	for (const Line& l : lines) n += l.notes.size();
	if (!n) return said = "no note was found", false;
	if (o.sixteenths) toSixteenths(lines, o.grid);
	const std::string b = midiFile(lines, o.grid);
	std::FILE* f = bytes::openWrite(o.to);
	const bool ok = f && std::fwrite(b.data(), 1, b.size(), f) == b.size();
	if ((f && std::fclose(f)) || !ok) return said = "the MIDI file cannot be written there", false;
	said = std::to_string(n) + " notes written";
	return true;
}

}  // namespace notes
}  // namespace confluence
