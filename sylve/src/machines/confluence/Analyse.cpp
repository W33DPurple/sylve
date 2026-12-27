// CONFLUENCE: what the ear would say of a piece. Its tempo and its first bar, its key, how loud
// it is (ITU-R BS.1770-4), how hard it plays, where its sound starts, and its picture.
//
// The tempo, in four steps, each one finer:
//   1. the attacks, 190 a second, in three bands; what they look like one, two, four, eight beats later;
//   2. sixteen beats at a time, where the attacks fall in the beat (four harmonics of it): the tempo
//      at which all those parts agree from one end of the piece to the other;
//   3. the attack itself, to the millisecond, folded on the beat, part by part: the last hundredths;
//   4. a whole number of BPM when the measure allows it: music is made on a grid.
// A piece whose parts do not agree has no such tempo: little confidence, or none given at all.
#include "Fourier.hpp"
#include "Library.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#ifdef CONFLUENCE_SAY
#include <cstdio>
#endif

namespace confluence {
namespace {

constexpr double kTurn = 6.283185307179586;
typedef std::vector<float> Row;
struct Stopped {};

struct Bench {
	const Track& t;
	const std::atomic<bool>* stop;
	double rate, seconds;
	Row mono;      // about 24 kHz
	double mRate;
	void ask() const { if (stop && stop->load(std::memory_order_relaxed)) throw Stopped(); }
	Bench(const Track& track, const std::atomic<bool>* s) : t(track), stop(s), rate(track.rate), seconds(track.seconds()), mRate(track.rate) {}
};

/// Every `by`-th frame of what comes by pieces, what could not be heard so slowly taken off first.
struct Thinner {
	int by, side;
	Row h, held;
	size_t at = 0;
	int64_t came = 0;
	explicit Thinner(int every) : by(std::max(1, every)), side(by > 1 ? 8 * by : 0), h(size_t(2 * side + 1), 1.f), held(size_t(side), 0.f) {
		double sum = 0.0;
		for (int k = -side; k <= side && side; k++) {
			const double c = 0.9 / by, v = k ? std::sin(3.14159265358979 * c * k) / (3.14159265358979 * k) : c, w = 0.5 + 0.5 * std::cos(3.14159265358979 * k / (side + 1.0));
			h[size_t(k + side)] = float(v * w), sum += v * w;
		}
		for (float& v : h)
			if (side) v = float(v / sum);
	}
	void add(const float* x, size_t n, Row& out) {
		held.insert(held.end(), x, x + n), came += int64_t(n);
		const int taps = 2 * side + 1;
		for (; at + size_t(taps) <= held.size(); at += size_t(by)) {
			const float* p = &held[at];
			float s[8] = {}, a = 0.f;
			int k = 0;
			for (; k + 8 <= taps; k += 8)
				for (int j = 0; j < 8; j++) s[j] += p[k + j] * h[size_t(k + j)];
			for (; k < taps; k++) a += p[k] * h[size_t(k)];
			for (float v : s) a += v;
			out.push_back(a);
		}
		if (at > 65536) held.erase(held.begin(), held.begin() + std::ptrdiff_t(at)), at = 0;
	}
	void finish(Row& out) {
		const Row none(size_t(side), 0.f);
		const int64_t n = came / by;
		if (side) add(none.data(), none.size(), out);
		if (int64_t(out.size()) > n) out.resize(size_t(n));
	}
};

// ---------------------------------------------------------------- the picture, the loudness: one pass

struct Biquad {
	double b0, b1, b2, a1, a2, z1 = 0.0, z2 = 0.0;
	double step(double x) {
		const double y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2, z2 = b2 * x - a2 * y;
		return y;
	}
};
/// The two filters of BS.1770, at any rate.
Biquad shelf(double rate) {
	const double k = std::tan(3.14159265358979323846 * 1681.974450955533 / rate), q = 0.7071752369554196, h = std::pow(10.0, 3.999843853973347 / 20.0), b = std::pow(h, 0.4996667741545416);
	const double a = 1.0 + k / q + k * k;
	return {(h + b * k / q + k * k) / a, 2.0 * (k * k - h) / a, (h - b * k / q + k * k) / a, 2.0 * (k * k - 1.0) / a, (1.0 - k / q + k * k) / a};
}
Biquad deep(double rate) {
	const double k = std::tan(3.14159265358979323846 * 38.13547087602444 / rate), q = 0.5003270373238773, a = 1.0 + k / q + k * k;
	return {1.0, -2.0, 1.0, 2.0 * (k * k - 1.0) / a, (1.0 - k / q + k * k) / a};
}

struct Looks {
	std::vector<WaveColumn> wave;
	Row low, mid, high;  // the level of each band in each column
	float peak = 0.f, loudness = -70.f, range = 0.f;
	double firstSound = 0.0;
};

/// `kAll` false: the picture alone.
template <bool kAll>
void look(Bench& b, Looks& l) {
	const Track& t = b.t;
	const int64_t n = t.frames;
	const int columns = int(std::ceil(b.seconds * kWaveRate));
	l.wave.assign(size_t(columns), WaveColumn());
	l.low.assign(size_t(columns), 0.f), l.mid = l.high = l.low;
	Row top(size_t(columns), 0.f);
	const float kl = 1.f - std::exp(float(-kTurn * 200.0 / b.rate)), kh = 1.f - std::exp(float(-kTurn * 2500.0 / b.rate));
	float l1 = 0.f, l2 = 0.f, h1 = 0.f, h2 = 0.f;
	Biquad s[2] = {shelf(b.rate), shelf(b.rate)}, d[2] = {deep(b.rate), deep(b.rate)};
	std::vector<double> tenth;  // the energy of each tenth of a second, heard as an ear does
	double part = 0.0;
	int64_t tenthEnd = std::llround(0.1 * b.rate);
	const int by = std::max(1, int(b.rate / 22000.0));
	Thinner thin(by);
	Row mono;
	b.mono.clear(), b.mRate = b.rate / by;
	if (kAll) b.mono.reserve(size_t(n / by) + 64);
	const float g = t.scale;
	for (int c = 0; c < columns; c++) {
		if ((c & 255) == 0) b.ask();
		const int64_t from = std::llround(c * b.rate / kWaveRate), to = std::min<int64_t>(n, std::llround((c + 1) * b.rate / kWaveRate));
		double el = 0.0, em = 0.0, eh = 0.0;
		float p = 0.f;
		for (int64_t i = from; i < to; i++) {
			const float x = t.pcm[size_t(2 * i)] * g, y = t.pcm[size_t(2 * i + 1)] * g, m = 0.5f * (x + y);
			if (kAll) mono.push_back(m);
			p = std::max(p, std::max(std::fabs(x), std::fabs(y)));
			l1 += kl * (m - l1), l2 += kl * (l1 - l2);
			h1 += kh * (m - h1);
			const float u = m - h1;
			h2 += kh * (u - h2);
			const float hi = u - h2, md = m - l2 - hi;
			el += l2 * l2, em += md * md, eh += hi * hi;
			if (!kAll) continue;
			const double kx = d[0].step(s[0].step(x + 1e-20)), ky = d[1].step(s[1].step(y + 1e-20));
			part += kx * kx + ky * ky;
			if (i + 1 == tenthEnd) tenth.push_back(part), part = 0.0, tenthEnd = std::llround((double(tenth.size()) + 1.0) * 0.1 * b.rate);
		}
		if (kAll && mono.size() > 8192) thin.add(mono.data(), mono.size(), b.mono), mono.clear();
		const double k = 1.0 / double(std::max<int64_t>(1, to - from));
		top[size_t(c)] = p, l.peak = std::max(l.peak, p);
		l.low[size_t(c)] = float(std::sqrt(el * k)), l.mid[size_t(c)] = float(std::sqrt(em * k)), l.high[size_t(c)] = float(std::sqrt(eh * k));
	}
	if (kAll) thin.add(mono.data(), mono.size(), b.mono), thin.finish(b.mono);
	for (int c = 0; c < columns; c++) {
		WaveColumn& w = l.wave[size_t(c)];
		w.peak = uint8_t(std::lround(255.f * top[size_t(c)] / std::max(1e-9f, l.peak)));
		// music has less and less of what is higher: weighed, or the picture would be all lows
		const float x = l.low[size_t(c)], y = 1.4f * l.mid[size_t(c)], z = 2.4f * l.high[size_t(c)], sum = x + y + z;
		if (sum > 1e-7f) w.low = uint8_t(std::lround(255.f * x / sum)), w.mid = uint8_t(std::lround(255.f * y / sum)), w.high = uint8_t(std::lround(255.f * z / sum));
	}
	if (!kAll) return;
	// BS.1770: 400 ms every 100 ms, what is under -70 out, then what is 10 under the mean of the rest
	std::vector<double> block;
	for (size_t i = 0; i + 4 <= tenth.size(); i++) block.push_back((tenth[i] + tenth[i + 1] + tenth[i + 2] + tenth[i + 3]) / (0.4 * b.rate));
	if (block.empty() && n > 0) block.push_back((part + (tenth.empty() ? 0.0 : tenth[0])) / double(n));  // under half a second
	auto level = [](double e) { return -0.691 + 10.0 * std::log10(std::max(e, 1e-12)); };
	auto mean = [&](double over) {
		double sum = 0.0;
		int c = 0;
		for (double e : block)
			if (level(e) > over) sum += e, c++;
		return c ? sum / c : 0.0;
	};
	const double first = mean(-70.0);
	if (first > 0.0) l.loudness = float(level(mean(std::max(-70.0, level(first) - 10.0))));
	// the first sound: 45 dB under the peak, held for a while; back to where it rises from
	const float gate = l.peak * 0.0056f;
	int c = 0;
	while (c < columns && !(top[size_t(c)] > gate && (c + 3 >= columns || top[size_t(c + 1)] > gate || top[size_t(c + 2)] > gate))) c++;
	if (c < columns) {
		const int64_t from = std::llround(std::max(0, c - 1) * b.rate / kWaveRate), to = std::min<int64_t>(n, std::llround((c + 1) * b.rate / kWaveRate));
		int64_t i = from;
		while (i < to && std::max(std::abs(t.pcm[size_t(2 * i)]), std::abs(t.pcm[size_t(2 * i + 1)])) * g <= gate) i++;
		l.firstSound = double(i) / b.rate;
	}
	b.ask();
}

// ---------------------------------------------------------------- the attacks

struct Attacks {
	double hps = 0.0;  // hops a second
	Row low, mid, high, all;
	size_t size() const { return all.size(); }
};

void attacks(Bench& b, Attacks& a) {
	constexpr int kSize = 512, kHop = 128, kBins = kSize / 2;
	const Row& x = b.mono;
	const int n = int(int64_t(x.size()) / kHop);
	a.hps = b.mRate / kHop;
	a.low.assign(size_t(n), 0.f), a.mid = a.high = a.all = a.low;
	if (n < 8) return;
	const Fourier f(kSize);
	Row w(kSize), re(kSize), im(kSize);
	for (int i = 0; i < kSize; i++) w[size_t(i)] = float(0.5 - 0.5 * std::cos(kTurn * i / kSize));
	double loud = 0.0;
	for (float v : x) loud += double(v) * v;
	const float c = float(1.0 / (std::sqrt(loud / double(x.size())) * std::sqrt(double(kSize)) * 0.3 + 1e-9));  // log(1 + c size): the same for a quiet piece
	const int one = std::max(2, int(std::lround(170.0 * kSize / b.mRate))), two = int(std::lround(2500.0 * kSize / b.mRate)), end = std::min(kBins - 1, int(std::lround(10500.0 * kSize / b.mRate)));
	std::array<Row, 4> was;  // the two hops before, and these two
	for (Row& r : was) r.assign(size_t(kBins), 0.f);
	for (int h = 0; h < n; h += 2) {
		if ((h & 4095) == 0) b.ask();
		for (int i = 0; i < kSize; i++) {
			const int64_t p = int64_t(h) * kHop + i - kSize / 2, q = p + kHop;
			re[size_t(i)] = p >= 0 && p < int64_t(x.size()) ? x[size_t(p)] * w[size_t(i)] : 0.f;
			im[size_t(i)] = q >= 0 && q < int64_t(x.size()) ? x[size_t(q)] * w[size_t(i)] : 0.f;
		}
		f.run(re.data(), im.data());
		std::swap(was[0], was[2]), std::swap(was[1], was[3]);
		for (int k = 1; k < end; k++) {
			float p, q;
			f.split(re.data(), im.data(), k, p, q);
			was[2][size_t(k)] = std::log1p(c * p), was[3][size_t(k)] = std::log1p(c * q);
		}
		for (int j = 0; j < 2 && h + j < n; j++) {
			const Row &now = was[size_t(2 + j)], &before = was[size_t(j)];
			float s[3] = {};
			for (int k = 1; k < end; k++) s[k < one ? 0 : k < two ? 1 : 2] += std::max(0.f, now[size_t(k)] - before[size_t(k)]);
			a.low[size_t(h + j)] = s[0], a.mid[size_t(h + j)] = s[1], a.high[size_t(h + j)] = s[2];
		}
	}
	for (int h = 0; h < std::min(n, 4); h++) a.low[size_t(h)] = a.mid[size_t(h)] = a.high[size_t(h)] = 0.f;  // the file starts: no attack
	auto even = [](Row& r) {  // each band at the same strength
		double m = 0.0;
		for (float v : r) m += v;
		m /= double(r.size());
		if (m > 1e-9)
			for (float& v : r) v = float(std::min(12.0, v / m));
	};
	even(a.low), even(a.mid), even(a.high);
	for (int h = 0; h < n; h++) a.all[size_t(h)] = a.low[size_t(h)] + a.mid[size_t(h)] + 0.7f * a.high[size_t(h)];
}

/// `x` less its mean over a second, what is under it at nothing.
Row above(const Row& x, double hps) {
	const int n = int(x.size()), side = std::max(1, int(0.5 * hps));
	Row out(x.size());
	double sum = 0.0;
	int from = 0, to = 0;
	for (int i = 0; i < n; i++) {
		while (to < std::min(n, i + side + 1)) sum += x[size_t(to++)];
		while (from < i - side) sum -= x[size_t(from++)];
		out[size_t(i)] = std::max(0.f, x[size_t(i)] - float(sum / (to - from)));
	}
	return out;
}

/// How much `x` looks like itself later, for each lag up to `most`, 1 at none.
Row likeness(const Row& x, int from, int to, int most) {
	int size = 1;
	while (size < (to - from) + most + 2) size *= 2;
	const Fourier f(size);
	Row re(size_t(size), 0.f), im(size_t(size), 0.f);
	double mean = 0.0;
	for (int i = from; i < to; i++) mean += x[size_t(i)];
	mean /= std::max(1, to - from);
	for (int i = from; i < to; i++) re[size_t(i - from)] = float(x[size_t(i)] - mean);
	f.run(re.data(), im.data());
	for (int i = 0; i < size; i++) re[size_t(i)] = re[size_t(i)] * re[size_t(i)] + im[size_t(i)] * im[size_t(i)], im[size_t(i)] = 0.f;
	f.run(re.data(), im.data());
	Row out(size_t(most + 1), 0.f);
	if (re[0] <= 0.f) return out;
	for (int k = 0; k <= most; k++) out[size_t(k)] = re[size_t(k)] / re[0] * float(double(to - from) / std::max(1, to - from - k));
	return out;
}
float between(const Row& r, double at) {
	const int i = int(at);
	if (i < 0 || i + 1 >= int(r.size())) return 0.f;
	const float f = float(at - i);
	return r[size_t(i)] * (1.f - f) + r[size_t(i + 1)] * f;
}

// ---------------------------------------------------------------- the tempo

/// What is danced to: from 95 to 185; slower and faster ones must earn it.
double likely(double bpm) {
	if (bpm < 98.0) return std::max(0.45, 1.0 - 0.021 * (98.0 - bpm));
	if (bpm > 182.0) return std::max(0.5, 1.0 - 0.02 * (bpm - 182.0));
	return 1.0 - 0.0006 * std::fabs(bpm - 135.0);
}

struct Beat {
	double period = 0.0;  // seconds
	double at = 0.0;      // seconds: a beat
	double steady = 0.0, clear = 0.0;
	double span = 0.0;    // seconds from the first part with a beat to the last
};

double roughly(const Attacks& a, const Row& o, double hint, double& clear) {
	const int most = std::min(int(o.size()) / 2, int(8.3 * a.hps * 60.0 / 60.0));
	const Row r = likeness(o, 0, int(o.size()), most);
	auto near = [&](double lag, double away) {  // the best within a hop or so: a lag is not a whole number of hops
		float m = 0.f;
		for (double d = -away; d <= away; d += 0.5) m = std::max(m, between(r, lag + d));
		return double(m);
	};
	double best = 0.0, bpm = 0.0;
	clear = 0.0;
	for (double b = 62.0; b < 205.0; b *= 1.001) {
		const double lag = a.hps * 60.0 / b;
		const double raw = 0.25 * (near(lag, 1.0) + near(2.0 * lag, 1.0) + 1.2 * near(4.0 * lag, 1.5) + 0.8 * near(8.0 * lag, 2.0));
		double s = raw * likely(b);
		if (hint > 0.0 && (std::fabs(b / hint - 1.0) < 0.03)) s *= 1.25;  // what is written in the file: its octave, above all
		if (s > best) best = s, bpm = b, clear = raw;
	}
	if (bpm > 0.0 && bpm < 100.0 && !(hint > 0.0 && std::fabs(bpm / hint - 1.0) < 0.03)) {  // a kick in the middle of each beat: twice as fast
		const Row k = likeness(a.low, 0, int(a.low.size()), std::min(int(a.low.size()) / 2, int(2.5 * a.hps * 60.0 / bpm)));
		const double lag = a.hps * 60.0 / bpm;
		auto top = [&](double at) {
			float m = 0.f;
			for (double d = -1.5; d <= 1.5; d += 0.5) m = std::max(m, between(k, at + d));
			return double(m);
		};
#ifdef CONFLUENCE_SAY
		std::printf("  slow %.2f: half %.3f %.3f, whole %.3f %.3f\n", bpm, top(0.5 * lag), top(1.5 * lag), top(lag), top(2.0 * lag));
#endif
		if (bpm < 95.0 && top(0.5 * lag) + top(1.5 * lag) > 0.6 * (top(lag) + top(2.0 * lag))) bpm *= 2.0;
	}
	return bpm;
}

typedef std::complex<double> Turn;
constexpr int kHarmonics[4] = {1, 2, 4, 3};
constexpr int kHarmonicCount = 3;

struct Part {
	double at = 0.0;       // hops, its middle
	Turn x[kHarmonicCount];  // where the attacks fall, each harmonic of the beat
	double weight = 0.0;
	double off = 0.0;      // beats: how far it is from the others
};

/// Sixteen beats at a time.
std::vector<Part> parts(const Bench& b, const Row& o, double period, int beats) {
	std::vector<Part> v;
	const double span = beats * period;
	for (int w = 0; (w + 1) * span <= double(o.size()); w++) {
		if ((w & 15) == 0) b.ask();
		Part p;
		const int from = int(w * span), to = int((w + 1) * span);
		p.at = (w + 0.5) * span;
		double all = 0.0;
		for (int h = from; h < to; h++) all += o[size_t(h)];
		for (int m = 0; m < kHarmonicCount; m++) {
			// by turning, a thousand times faster than a cosine each
			const Turn step = std::polar(1.0, -kTurn * kHarmonics[m] / period);
			Turn at = std::polar(1.0, -kTurn * kHarmonics[m] * std::fmod(from / period, 1.0)), sum = 0.0;
			for (int h = from; h < to; h++) sum += at * double(o[size_t(h)]), at *= step;
			p.x[m] = all > 1e-6 ? sum / all : 0.0;
		}
		p.weight = all / (to - from);
		v.push_back(p);
	}
	double mean = 0.0;
	for (const Part& p : v) mean += p.weight / double(v.size());
	for (Part& p : v) p.weight = mean > 0.0 ? std::min(1.5, p.weight / mean) : 0.0;
	return v;
}

/// The tempo at which the parts agree from one end to the other, near `period` (hops).
double agreed(const std::vector<Part>& v, double period, double away) {
	if (v.size() < 2) return period;
	const double whole = v.back().at - v.front().at;
	double best = -1.0, at = 0.0;
	auto score = [&](double e, int group) {  // e: the period, longer by this share
		double s = 0.0;
		for (int m = 0; m < kHarmonicCount; m++)
			for (size_t i = 0; i < v.size(); i += size_t(group)) {
				Turn sum = 0.0;
				for (size_t j = i; j < std::min(v.size(), i + size_t(group)); j++)
					sum += v[j].weight * v[j].x[m] * std::polar(1.0, kTurn * kHarmonics[m] * (v[j].at - v[0].at) / period * e);
				s += std::abs(sum);
			}
		return s;
	};
	// by groups of eight parts first: a break, a cut do not hide the lobe
	const double fine = 0.12 * period / std::max(1.0, 8.0 * (v[1].at - v[0].at)) / 2.0;
	for (double e = -away; e <= away; e += fine) {
		const double s = score(e, 8);
		if (s > best) best = s, at = e;
	}
	const double lobe = std::min(away, 3.0 * fine), finer = std::max(1e-7, 0.1 * period / std::max(1.0, whole) / 4.0), centre = at;
	best = -1.0;
	for (double e = centre - lobe; e <= centre + lobe; e += finer) {
		const double s = score(e, int(v.size()));
		if (s > best) best = s, at = e;
	}
	return period * (1.0 + at);
}

/// How far each part is from the whole, and the share of them that hold together. Sixteenths do not
/// count: a part with nothing but a hat between the beats is as steady as the others.
double together(std::vector<Part>& v, const Turn* mean, double within) {
	double in = 0.0, all = 0.0;
	for (Part& p : v) {
		double best = -1.0;
		for (int k = -32; k < 32; k++) {
			double s = 0.0;
			for (int m = 0; m < kHarmonicCount; m++) s += (std::conj(mean[m]) * p.x[m] * std::polar(1.0, kTurn * kHarmonics[m] * k / 64.0)).real();
			if (s > best) best = s, p.off = k / 64.0;
		}
		double size = 0.0;
		for (int m = 0; m < kHarmonicCount; m++) size += std::norm(p.x[m]);
		const double w = p.weight * std::sqrt(size);
		all += w;
		const double off = p.off * 4.0 - std::round(p.off * 4.0);
		if (std::fabs(off) <= 4.0 * within) in += w;
	}
	return all > 0.0 ? in / all : 0.0;
}

/// Is it the same tempo everywhere? The spread of what each twenty seconds would say, as a share.
double spread(const Attacks& a, const Row& o, double period) {
	std::vector<double> found;
	const int span = int(20.0 * a.hps);
	for (int from = 0; from + span <= int(o.size()); from += span) {
		const Row r = likeness(o, from, from + span, int(4.6 * period) + 4);
		double best = 0.0, at = 0.0;
		for (double e = -0.10; e <= 0.10; e += 0.002) {
			const double s = between(r, 4.0 * period * (1.0 + e)) + 0.5 * between(r, 2.0 * period * (1.0 + e));
			if (s > best) best = s, at = e;
		}
		if (best > 0.25) found.push_back(at);
	}
	if (found.size() < 3) return 0.0;
	std::sort(found.begin(), found.end());
	return found[found.size() * 9 / 10] - found[found.size() / 10];
}

/// The level of each millisecond.
Row milliseconds(const Bench& b) {
	const Track& t = b.t;
	const int n = int(b.seconds * 1000.0);
	Row e(size_t(std::max(0, n)));
	for (int k = 0; k < n; k++) {
		const int64_t from = int64_t(k * b.rate / 1000.0), to = std::min(t.frames, int64_t((k + 1) * b.rate / 1000.0));
		int64_t s = 0;
		for (int64_t i = from; i < to; i++) s += std::abs(int(t.pcm[size_t(2 * i)]) + int(t.pcm[size_t(2 * i + 1)]));
		e[size_t(k)] = float(s) / float(std::max<int64_t>(1, to - from));
	}
	return e;
}

constexpr int kBack = 60, kFold = 2 * kBack + 1;
/// The milliseconds around the beats of [from, to[ (seconds), all of them together: how fast the level rises.
std::array<double, kFold> folded(const Row& ms, double at, double period, double from, double to, std::array<double, kFold>* level = nullptr) {
	std::array<double, kFold> f{}, r{};
	int beats = 0;
	for (double t = at + std::ceil((from - at) / period) * period; t < to; t += period) {
		const int c = int(std::floor(t * 1000.0));
		if (c < kBack || c + kBack + 4 >= int(ms.size())) continue;
		for (int k = 0; k < kFold; k++) f[size_t(k)] += ms[size_t(c + k - kBack)];
		beats++;
	}
	for (int k = 0; k + 3 < kFold; k++) r[size_t(k)] = std::max(0.0, f[size_t(k + 3)] - f[size_t(k)]) / std::max(1, beats);
	if (level) *level = f;
	return r;
}

/// The attack to the millisecond, and the last hundredths of the tempo.
void sharpen(const Bench& b, const Row& ms, Beat& beat) {
	for (int round = 0; round < 3; round++) {
		b.ask();
		std::array<double, kFold> level{};
		const std::array<double, kFold> whole = folded(ms, beat.at, beat.period, 0.0, b.seconds, &level);
		double best = 0.0;
		int top = -1;
		const double reach = round ? 12.0 : 30.0;  // milliseconds
		for (int k = 0; k + 3 < kFold; k++) {
			const double away = (k + 1 - kBack) / reach, s = whole[size_t(k)] * std::exp(-0.5 * away * away);
			if (s > best) best = s, top = k;
		}
		if (top < 0) return;
		// where it starts to rise: a fifth of the way up
		double floor = level[size_t(top)], roof = level[size_t(top + 3)];
		for (int k = std::max(0, top - 4); k < top; k++) floor = std::min(floor, level[size_t(k)]);
		int i = top + 3;
		while (i > 0 && i > top - 5 && level[size_t(i - 1)] > floor + 0.2 * (roof - floor)) i--;
		const double x = level[size_t(i)] - level[size_t(std::max(0, i - 1))];
		const double at = i - 1 + (x > 0.0 ? std::min(1.0, std::max(0.0, (floor + 0.2 * (roof - floor) - level[size_t(std::max(0, i - 1))]) / x)) : 1.0);
		// folded() cut the times down to a millisecond: half of one is lost, half a bin is its middle
		beat.at += (at - kBack) * 0.001;
		if (round == 2) return;
		// each stretch of the piece against the whole: a drift is an error of the tempo
		const std::array<double, kFold> all = folded(ms, beat.at, beat.period, 0.0, b.seconds);
		const double span = std::max(12.0, std::min(30.0, b.seconds / 8.0));
		double sw = 0.0, sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0, own = 0.0;
		for (double v : all) own += v * v;
		double firstAt = -1.0, lastAt = 0.0;
		std::vector<std::array<double, 3>> points;
		for (double from = 0.0; from + 0.5 * span < b.seconds; from += span) {
			const std::array<double, kFold> part = folded(ms, beat.at, beat.period, from, std::min(b.seconds, from + span));
			double size = 0.0, m = 0.0, c[41] = {};
			for (double v : part) size += v * v;
			if (size <= 0.0 || own <= 0.0) continue;
			int where = 0;
			for (int d = -20; d <= 20; d++) {
				double s = 0.0;
				for (int k = std::max(0, -d); k < std::min(kFold, kFold - d); k++) s += all[size_t(k)] * part[size_t(k + d)];
				c[d + 20] = s;
				if (s > m) m = s, where = d;
			}
			const double alike = m / std::sqrt(size * own);
			if (alike < 0.6 || std::abs(where) >= 20 || size < 0.02 * own) continue;  // no kick there
			const double y0 = c[where + 19], y1 = c[where + 20], y2 = c[where + 21], d = y0 - 2.0 * y1 + y2;
			points.push_back({from + 0.5 * span, (where + (d < 0.0 ? 0.5 * (y0 - y2) / d : 0.0)) * 0.001, alike});
		}
		for (const std::array<double, 3>& p : points) sw += p[2], sx += p[2] * p[0], sy += p[2] * p[1], sxx += p[2] * p[0] * p[0], sxy += p[2] * p[0] * p[1];
		if (!points.empty()) firstAt = points.front()[0], lastAt = points.back()[0];
		const double den = sw * sxx - sx * sx;
		if (points.size() >= 3 && den > 0.0) {
			const double slope = (sw * sxy - sx * sy) / den, middle = (sy - slope * sx) / sw;  // late, in seconds: middle + slope t
			if (std::fabs(slope) < 0.002) {
				beat.period *= 1.0 + slope, beat.at += middle + slope * beat.at;  // each beat moved by what was measured there
			}
			beat.span = lastAt - firstAt + span;
		}
	}
}

/// The numbers a piece is made on, when the measure cannot tell them from what it found.
void round(Beat& beat, double seconds) {
	const double bpm = 60.0 / beat.period, span = beat.span > 0.0 ? beat.span : seconds;
	struct Step { double by, slack; };
	for (const Step s : {Step{1.0, 0.012}, Step{2.0, 0.006}, Step{10.0, 0.003}, Step{100.0, 0.002}}) {
		const double r = std::round(bpm * s.by) / s.by;
		if (std::fabs(r / bpm - 1.0) * span <= s.slack) {
			const double c = 0.5 * seconds, k = std::round((c - beat.at) / beat.period);  // turned around its middle
			beat.at = beat.at + k * beat.period - k * 60.0 / r, beat.period = 60.0 / r;
			return;
		}
	}
}

// ---------------------------------------------------------------- the first beat of the bar

/// Where a bar starts (seconds, within a few milliseconds), the tempo known. The beat and the bar
/// are looked for together, sixteenth by sixteenth: a broken beat has more kicks off the beat than on it.
/// `turns`: where it changes (seconds), for the key.
double barAt(const Attacks& a, const Looks& l, double period, double seconds, std::vector<double>& turns) {
	// the strongest attack is on the grid of the sixteenths, whichever it is
	constexpr int kBins = 64;
	const double beat = period * a.hps;  // hops
	double f[kBins] = {};
	double lows = 1e-9, alls = 1e-9;
	for (float v : a.low) lows += v;
	for (float v : a.all) alls += v;
	for (size_t h = 0; h < a.size(); h++) {
		const double p = double(h) / beat;
		f[int((p - std::floor(p)) * kBins) & (kBins - 1)] += a.low[h] / lows + a.all[h] / alls;
	}
	int top = 0;
	double best = -1.0;
	for (int k = 0; k < kBins; k++) {
		double v = 0.0;
		for (int j = -2; j <= 2; j++) v += (1.0 - 0.25 * std::abs(j)) * f[(k + j + kBins) & (kBins - 1)];
		if (v > best) best = v, top = k;
	}
	const double origin = (top + 0.5) / kBins * period, step = 0.25 * period;
	// the attacks of each sixteenth of the bar
	double low[16] = {}, high[16] = {};
	for (size_t h = 0; h < a.size(); h++) {
		const double p = (double(h) / a.hps - origin) / step, r = std::round(p);
		if (std::fabs(p - r) > 0.3) continue;
		const int k = int(int64_t(r) & 15);
		low[k] += a.low[h], high[k] += a.mid[h] + a.high[h];
	}
	auto flat = [](double* v) {
		double m = 0.0, q = 0.0;
		for (int k = 0; k < 16; k++) m += v[k] / 16.0;
		for (int k = 0; k < 16; k++) v[k] -= m, q += v[k] * v[k];
		q = std::sqrt(q);
		for (int k = 0; k < 16; k++) v[k] = q > 1e-9 ? v[k] / q : 0.0;
	};
	flat(low), flat(high);
	// a piece changes on its bar lines: the bar before against the bar after
	const int columns = int(l.low.size()), slots = int((seconds - origin) / step);
	std::vector<double> sum[3];
	const Row* const band[3] = {&l.low, &l.mid, &l.high};
	double loud[3] = {};
	for (int k = 0; k < 3; k++) {
		sum[k].assign(size_t(columns + 1), 0.0);
		for (int c = 0; c < columns; c++) sum[k][size_t(c + 1)] = sum[k][size_t(c)] + double((*band[k])[size_t(c)]) * (*band[k])[size_t(c)];
		loud[k] = sum[k][size_t(columns)] / std::max(1, columns);
	}
	std::vector<double> change(size_t(std::max(0, slots)), 0.0);
	auto level = [&](int k, double from, double to) {
		const int x = std::min(columns, std::max(0, int(from * kWaveRate + 0.5))), y = std::min(columns, std::max(0, int(to * kWaveRate + 0.5)));
		const double e = (sum[k][size_t(y)] - sum[k][size_t(x)]) / std::max(1.0, (to - from) * kWaveRate);
		return 10.0 * std::log10(e / std::max(1e-12, loud[k]) + 1e-3);
	};
	for (int i = 0; i < slots; i++) {
		const double x = origin + i * step;
		double d = 0.0;
		for (int k = 0; k < 3; k++) {
			const double v = level(k, x, x + 16.0 * step) - level(k, x - 16.0 * step, x);
			d += v * v;
		}
		change[size_t(i)] = std::sqrt(d);
	}
	double turn[16] = {}, total = 0.0;
	for (int i = 0; i < slots; i++) {
		double m = 0.0;
		for (int j = std::max(0, i - 10); j <= std::min(slots - 1, i + 10); j++) m = std::max(m, change[size_t(j)]);
		if (change[size_t(i)] < 2.0 || change[size_t(i)] < 0.97 * m || (i && change[size_t(i - 1)] >= 0.97 * m)) continue;  // the first of the highest
		turn[i & 15] += std::min(20.0, change[size_t(i)]), total += std::min(20.0, change[size_t(i)]);
		if (change[size_t(i)] > 5.0) turns.push_back(origin + i * step);
	}
	if (total > 0.0)
		for (double& v : turn) v /= total;
	const double first = (l.firstSound - origin) / step;
	// where drums fall: a kick on one, and rather on three; claps on two and four, or on three
	static const double kicks[16] = {1.0, -0.4, -0.2, -0.1, 0.25, -0.4, 0.0, -0.1, 0.45, -0.3, 0.1, -0.2, 0.25, -0.35, -0.1, -0.2};
	static const double claps[16] = {0.0, -0.3, 0.0, -0.3, 1.0, -0.3, 0.0, -0.3, 0.25, -0.3, 0.0, -0.3, 1.0, -0.3, 0.0, -0.3};
	double k2 = 0.0, c2 = 0.0;
	for (int k = 0; k < 16; k++) k2 += kicks[k] * kicks[k], c2 += claps[k] * claps[k];
	best = -9.0;
	int at = 0;
	for (int b = 0; b < 16; b++) {
		double s = 0.0;
		for (int k = 0; k < 16; k++) s += low[(b + k) & 15] * kicks[k] / std::sqrt(k2) + 0.8 * high[(b + k) & 15] * claps[k] / std::sqrt(c2);
		s += 1.4 * (turn[b] + 0.8 * turn[(b + 15) & 15] + 0.25 * (turn[(b + 4) & 15] + turn[(b + 8) & 15] + turn[(b + 12) & 15]));
		if (std::fabs(first - std::round(first)) < 0.25 && (int64_t(std::llround(first)) & 15) == b) s += 0.3;
#ifdef CONFLUENCE_SAY
		std::printf("    %2d: low %+.2f high %+.2f turn %.2f first %.2f = %.2f\n", b, low[b], high[b], turn[b], first, s);
#endif
		if (s > best) best = s, at = b;
	}
	return origin + at * step;
}

// ---------------------------------------------------------------- the key

/// `turns`: a new part starts on its own chord, more often than not. `bar`: seconds.
int keyIn(Bench& b, std::vector<double> turns, double bar) {
	const int by = std::max(1, int(b.mRate / 5400.0));
	Row x;
	Thinner thin(by);
	thin.add(b.mono.data(), b.mono.size(), x), thin.finish(x);
	const double rate = b.mRate / by;
	constexpr int kSize = 4096, kHop = 2048;
	if (int(x.size()) < 2 * kSize) return -1;
	const Fourier f(kSize);
	Row w(kSize), re(kSize), im(kSize), size(kSize / 2);
	for (int i = 0; i < kSize; i++) w[size_t(i)] = float(0.5 - 0.5 * std::cos(kTurn * i / kSize));
	struct Peak { float note, size; int frame; float weight; };
	std::vector<Peak> peaks;
	const int from = int(62.0 * kSize / rate), to = std::min(kSize / 2 - 2, int(2100.0 * kSize / rate));
	const int frames = int((int64_t(x.size()) - kSize) / kHop);
	double re1 = 0.0, im1 = 0.0;  // how far the piece is from A = 440
	std::vector<float> frameSum(size_t(frames + 2), 0.f);
	for (int h = 0; h < frames; h += 2) {
		if ((h & 127) == 0) b.ask();
		for (int i = 0; i < kSize; i++) {
			const size_t p = size_t(h) * kHop + size_t(i);
			re[size_t(i)] = x[p] * w[size_t(i)], im[size_t(i)] = p + kHop < x.size() ? x[p + kHop] * w[size_t(i)] : 0.f;
		}
		f.run(re.data(), im.data());
		for (int j = 0; j < 2; j++) {
			for (int k = from - 1; k <= to + 1; k++) {
				float p, q;
				f.split(re.data(), im.data(), k, p, q);
				size[size_t(k)] = j ? q : p;
			}
			for (int k = from; k <= to; k++) {
				const float a = size[size_t(k - 1)], c = size[size_t(k)], d = size[size_t(k + 1)];
				if (!(c > a && c >= d)) continue;
				float around = 0.f;  // a drum has no peak: it is as strong all around
				int n = 0;
				for (int m = std::max(from - 1, k - 14); m <= std::min(to + 1, k + 14); m++) around += size[size_t(m)], n++;
				if (c * float(n) < 2.6f * around) continue;
				const double place = k + 0.5 * (a - d) / (a - 2.f * c + d), note = 69.0 + 12.0 * std::log2(place * rate / kSize / 440.0);
				const float s = std::sqrt(c);
				peaks.push_back({float(note), s, h + j, 1.f}), frameSum[size_t(h + j)] += s;
				re1 += s * std::cos(kTurn * note), im1 += s * std::sin(kTurn * note);
			}
		}
	}
	if (peaks.size() < 50) return -1;
	const double off = std::atan2(im1, re1) / kTurn;
	turns.push_back(0.0);
	std::vector<char> starts(size_t(frames + 2), 0);
	for (double t : turns)
		for (int h = std::max(0, int((t + 0.25) * rate / kHop - 1.0)); h <= frames && (h + 1.0) * kHop / rate < t + std::max(1.6, bar); h++) starts[size_t(h)] = 1;
	double chroma[12] = {}, bass[12] = {}, start[12] = {};
	// a note brings its fifth and its third over it (harmonics 3, 5, 6, 7): they are not notes
	for (size_t i = 0, from2 = 0; i < peaks.size(); i++) {
		if (peaks[i].frame != peaks[from2].frame) from2 = i;
		for (const float up : {19.02f, 27.863f, 31.02f, 33.688f}) {
			size_t lo = from2, hi = i;
			while (lo < hi) {
				const size_t mid = (lo + hi) / 2;
				if (peaks[mid].note < peaks[i].note - up - 0.3f) lo = mid + 1;
				else hi = mid;
			}
			if (lo < i && std::fabs(peaks[lo].note - peaks[i].note + up) <= 0.3f && peaks[lo].size > 0.5f * peaks[i].size) { peaks[i].weight = 0.3f; break; }
		}
	}
	for (const Peak& p : peaks) {
		const double n = p.note - off, near = std::round(n), away = std::fabs(n - near);
		const int k = ((int(near) % 12) + 12) % 12;
		const double s = p.weight * p.size / (0.2 * p.size + frameSum[size_t(p.frame)]) * std::max(0.0, 1.0 - 1.6 * away);
		chroma[k] += s * (n > 84.0 ? 0.5 : 1.0);
		if (n < 55.0) bass[k] += s;
		if (starts[size_t(p.frame)]) start[k] += s;
	}
	// what a key sounds like: the weight of its notes, and of the harmonics each one brings
	static const double major[12] = {6.4, 1.8, 3.4, 1.9, 4.6, 3.9, 2.0, 5.4, 2.0, 3.6, 2.2, 3.0};
	static const double minor[12] = {6.6, 2.3, 3.4, 4.9, 1.9, 3.7, 2.1, 5.0, 3.6, 2.2, 3.6, 2.2};
	static const int harmonic[6] = {0, 0, 7, 0, 4, 7};
	double wide[2][12] = {};
	for (int m = 0; m < 2; m++)
		for (int k = 0; k < 12; k++)
			for (int h = 0; h < 6; h++) wide[m][(k + harmonic[h]) % 12] += (m ? minor : major)[k] * std::pow(0.35, h);
	auto flat = [](double* v) {
		double mean = 0.0, sq = 0.0;
		for (int k = 0; k < 12; k++) mean += v[k] / 12.0;
		for (int k = 0; k < 12; k++) v[k] -= mean, sq += v[k] * v[k];
		sq = std::sqrt(sq);
		for (int k = 0; k < 12 && sq > 0.0; k++) v[k] /= sq;
	};
	flat(chroma), flat(bass), flat(start), flat(wide[0]), flat(wide[1]);
	constexpr double kStart = 0.3;
	double best = -9.0;
	int key = -1;
	for (int k = 0; k < 24; k++) {
		double s = k >= 12 ? 0.02 : 0.0;
		for (int i = 0; i < 12; i++) s += chroma[(i + k) % 12] * wide[k / 12][i];
		s += 0.18 * bass[k % 12] + 0.05 * bass[(k + 7) % 12];
		s += kStart * (start[k % 12] + 0.6 * start[(k + (k < 12 ? 4 : 3)) % 12] + 0.7 * start[(k + 7) % 12]) / 1.36;
		if (s > best) best = s, key = k;
	}
	return best > 0.42 ? key : -1;
}

// ---------------------------------------------------------------- how hard it plays

float energyOf(const Attacks& a, const Looks& l, const Grid& g) {
	auto part = [](double v, double lo, double hi) { return std::min(1.0, std::max(0.0, (v - lo) / (hi - lo))); };
	// the loud half of the piece: a long intro does not make it soft
	std::vector<float> level, bright;
	for (size_t c = 0; c + kWaveRate <= l.low.size(); c += kWaveRate) {
		double e = 0.0, h = 0.0;
		for (size_t i = c; i < c + kWaveRate; i++) e += double(l.low[i]) * l.low[i] + double(l.mid[i]) * l.mid[i] + double(l.high[i]) * l.high[i], h += double(l.high[i]) * l.high[i];
		level.push_back(float(e)), bright.push_back(float(h / std::max(1e-12, e)));
	}
	int strong = 0;
	for (size_t h = 1; h + 1 < a.size(); h++) strong += a.all[h] > 6.f && a.all[h] >= a.all[h - 1] && a.all[h] > a.all[h + 1];
	double high = 0.0, held = 0.0;
	if (!level.empty()) {
		for (float v : bright) high += v / double(bright.size());
		const float top = *std::max_element(level.begin(), level.end());
		for (float v : level) held += (v > 0.25f * top) / double(level.size());
	}
	const double hits = strong / std::max(1.0, double(a.size()) / std::max(1.0, a.hps));
	const double s = 0.34 * part(l.loudness, -20.0, -6.5) + 0.22 * (g.ok() ? part(g.bpm, 85.0, 175.0) : 0.3) + 0.2 * part(hits, 1.0, 9.0) + 0.12 * part(std::sqrt(high), 0.03, 0.35) + 0.12 * held;
	return float(std::round((1.0 + 9.0 * s) * 10.0) / 10.0);
}

}  // namespace

void picture(Track& t, const std::atomic<bool>* stop) {
	if (t.frames <= 0 || int64_t(t.pcm.size()) < 2 * t.frames || t.rate < 4000.f) return;
	try {
		Bench b(t, stop);
		Looks l;
		look<false>(b, l);
		t.wave.swap(l.wave);
	}
	catch (Stopped&) {}
	catch (std::bad_alloc&) {}
}

void analyse(Track& t, const std::atomic<bool>* stop) {
	if (t.frames <= 0 || int64_t(t.pcm.size()) < 2 * t.frames || t.rate < 4000.f) return;
	Facts f = t.facts;
	try {
		Bench b(t, stop);
		Looks l;
		look<true>(b, l);
		f.loudness = l.loudness, f.peak = l.peak;
		Attacks a;
		attacks(b, a);
		std::vector<double> turns;
		if (!f.grid.byHand) {
			const double hint = f.grid.bpm;
			Grid g;
			const Row all = above(a.all, a.hps);
			double clear = 0.0;
			const double bpm = b.seconds >= 8.0 && l.peak > 1e-4f ? roughly(a, all, hint, clear) : 0.0;
			if (bpm > 0.0 && clear > 0.05) {
				const double was = a.hps * 60.0 / bpm;
				std::vector<Part> v = parts(b, all, was, 16);
				double period = v.size() >= 3 ? agreed(v, was, 0.004) : was;
				v = parts(b, all, period, 16);
				if (v.size() >= 3) period = agreed(v, period, 0.0006), v = parts(b, all, period, 16);
				Turn mean[kHarmonicCount] = {};
				for (const Part& p : v)
					for (int m = 0; m < kHarmonicCount; m++) mean[m] += p.weight * p.x[m];
				const double steady = v.size() >= 3 ? together(v, mean, 0.04) : 0.7;
				double sharp = 0.0, weights = 0.0;
				for (const Part& p : v) weights += p.weight;
				for (int m = 0; m < kHarmonicCount; m++) sharp = std::max(sharp, std::abs(mean[m]) / std::max(1e-9, weights));
				const double moves = spread(a, all, period);
				Beat beat;
				beat.period = period / a.hps, beat.steady = steady, beat.clear = clear;
				beat.at = barAt(a, l, beat.period, b.seconds, turns);
				const Row ms = milliseconds(b);
				sharpen(b, ms, beat);
				round(beat, b.seconds);
				const double bar = 4.0 * beat.period;
				double first = beat.at - std::floor((beat.at + 0.02) / bar) * bar;  // the first bar line of the file
				if (first >= bar - 0.02) first -= bar;
				const double sure = std::min(1.0, std::max(0.0, (steady - 0.45) / 0.4)) * std::min(1.0, std::max(0.0, (sharp - 0.03) / 0.2));
				g.bpm = 60.0 / beat.period, g.first = first, g.confidence = float(std::min(0.99, sure));
#ifdef CONFLUENCE_SAY
				std::printf("  bpm %.3f clear %.3f steady %.3f sharp %.3f moves %.4f sure %.3f parts %zu\n", 60.0 / beat.period, clear, steady, sharp, moves, sure, v.size());
#endif
				if (steady < 0.85 && moves > 0.012) g.confidence = std::min(g.confidence, 0.25f);
				if ((steady < 0.85 && moves > 0.05) || g.confidence < 0.04f) g = Grid();  // no one tempo: none is said
			}
			f.grid = g;
		}
		if (f.key < 0) f.key = keyIn(b, turns, f.grid.ok() ? 4.0 * f.grid.beat() : 2.0);
		f.energy = energyOf(a, l, f.grid);
		if (f.mainCue <= 0.0) {
			f.mainCue = l.firstSound;
			if (f.grid.ok() && f.grid.confidence > 0.3f) {  // on the beat when it is one
				const double s = f.grid.snap(f.mainCue);
				if (s >= 0.0 && std::fabs(s - f.mainCue) < 0.02) f.mainCue = s;
			}
		}
		f.analysed = true;
		t.wave.swap(l.wave);
		t.facts = f;
	}
	catch (Stopped&) {}
	catch (std::bad_alloc&) {}
}

}  // namespace confluence
