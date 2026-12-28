// CONFLUENCE, the network of the notes. The sound goes through a constant-Q transform (three bins a
// semitone, nine octaves, each on the sound halved once more), then six small convolutions over time
// and pitch. The steps are those of basic_pitch/models.py, layers/nnaudio.py (nnAudio, MIT), signal.py
// and nn.py; the code is ours, held against onnxruntime (tests/moteurs/notes.cpp says how).
#include "NotesNet.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace confluence {
namespace notes {

extern const uint32_t kContour1[7488], kContour1Bias[8], kContour2[200], kContour2Bias[1], kNote1[1568], kNote1Bias[32], kNote2[672], kNote2Bias[1],
	kOnset1[6400], kOnset1Bias[32], kOnset2[297], kOnset2Bias[1], kScale[2];

namespace {

typedef float V8 __attribute__((vector_size(32), aligned(4), may_alias));
constexpr double kHalfTurn = 3.14159265358979323846;
constexpr int kOctave = 36, kOctaves = 9, kBins = 309, kWide = 264, kTaps = 256;  // bins of an octave, of the transform, of the network
constexpr int kT = kNetFrames, kMargin = 24;                                      // on each side of a row: half the widest kernel

inline float number(const uint32_t* p, int i) { float f; std::memcpy(&f, p + i, 4); return f; }

/// Planes of kT rows, with nothing (zeros) all around them.
struct Planes {
	int n = 0, w = 0, row = 0, plane = 0;
	std::vector<float> v;
	void size(int planes, int wide) { n = planes, w = wide, row = wide + 2 * kMargin, plane = row * (kT + 8), v.assign(size_t(n) * size_t(plane), 0.f); }
	float* at(int p, int t) { return v.data() + p * plane + (t + 4) * row + kMargin; }
	const float* at(int p, int t) const { return v.data() + p * plane + (t + 4) * row + kMargin; }
};
struct Tap { std::ptrdiff_t at; float w; };

/// `in` holds `phases` planes a channel: one bin in `phases` each, the step of the kernel on them.
void convolve(const Planes& in, int phases, Planes& out, int high, int wide, const uint32_t* kernel, const uint32_t* bias) {
	const int channels = in.n / phases, left = ((out.w - 1) * phases + wide - out.w * phases) / 2;
	std::vector<Tap> taps(size_t(channels * high * wide));
	for (int o = 0; o < out.n; o++) {
		size_t n = 0;
		for (int c = 0; c < channels; c++)
			for (int y = 0; y < high; y++)
				for (int x = 0; x < wide; x++, kernel++) {
					const int by = x - left + phases * 8, q = by / phases - 8, p = by % phases;
					taps[n++] = {in.at(c * phases + p, y - high / 2) + q - in.v.data(), number(kernel, 0)};
				}
		const float b = number(bias, o);
		for (int t = 0; t < kT; t++) {
			const float* base = in.v.data() + t * in.row;
			float* to = out.at(o, t);
			int f = 0;
			for (; f + 32 <= out.w; f += 32) {
				V8 s0 = V8{} + b, s1 = s0, s2 = s0, s3 = s0;
				for (const Tap& k : taps) {
					const V8* p = reinterpret_cast<const V8*>(base + k.at + f);
					s0 += p[0] * k.w, s1 += p[1] * k.w, s2 += p[2] * k.w, s3 += p[3] * k.w;
				}
				V8* d = reinterpret_cast<V8*>(to + f);
				d[0] = s0, d[1] = s1, d[2] = s2, d[3] = s3;
			}
			for (; f < out.w; f += 8) {
				V8 s = V8{} + b;
				for (const Tap& k : taps) s += *reinterpret_cast<const V8*>(base + k.at + f) * k.w;
				*reinterpret_cast<V8*>(to + f) = s;
			}
		}
	}
}
void positive(Planes& p) {
	for (int o = 0; o < p.n; o++) for (int t = 0; t < kT; t++) { float* x = p.at(o, t); for (int f = 0; f < p.w; f++) x[f] = std::max(0.f, x[f]); }
}
void sure(Planes& p) {
	for (int o = 0; o < p.n; o++) for (int t = 0; t < kT; t++) { float* x = p.at(o, t); for (int f = 0; f < p.w; f++) x[f] = 1.f / (1.f + std::exp(-x[f])); }
}
/// One bin in three, three times.
void deal(const Planes& in, Planes& out) {
	for (int c = 0; c < in.n; c++)
		for (int t = 0; t < kT; t++) {
			const float* x = in.at(c, t);
			for (int p = 0; p < 3; p++) { float* y = out.at(3 * c + p, t); for (int f = 0; f < out.w; f++) y[f] = x[3 * f + p]; }
		}
}

/// What does not depend on the sound: the filter that halves it, the bells of the top octave.
struct Filters {
	float half[kTaps], real[kOctave][kTaps], imag[kOctave][kTaps], size[kBins];
	Filters() {
		// firwin2: straight lines between the gains, back to time, under a Hamming window
		const double pass = 0.5 / 1.001, stop = 0.5 * 1.001;
		for (int n = 0; n < kTaps; n++) {
			double s = 0.0;
			for (int k = 0; k <= kTaps; k++) {
				const double x = k / double(kTaps), g = x <= pass ? 1.0 : x >= stop ? 0.0 : (stop - x) / (stop - pass);
				s += (k == 0 || k == kTaps ? 1.0 : 2.0) * g * std::cos(kHalfTurn * x * (n - (kTaps - 1) / 2.0));
			}
			half[n] = float(s / (2 * kTaps) * (0.54 - 0.46 * std::cos(2 * kHalfTurn * n / (kTaps - 1))));
		}
		std::memset(real, 0, sizeof(real)), std::memset(imag, 0, sizeof(imag));
		const double q = 1.0 / (std::exp2(1.0 / kOctave) - 1.0), low = 27.5 * 256.0 * std::exp2((kBins % kOctave - 1) / double(kOctave)) / std::exp2(1.0 - 1.0 / kOctave);
		for (int k = 0; k < kOctave; k++) {
			const double hz = low * std::exp2(k / double(kOctave));
			const int l = int(std::ceil(q * kNetRate / hz)), from = int(std::ceil(kTaps / 2.0 - l / 2.0)) - l % 2, first = -((l + 1) / 2);
			double sum = 0.0;
			for (int n = 0; n < l; n++) sum += 0.5 - 0.5 * std::cos(2 * kHalfTurn * n / l);
			for (int n = 0; n < l; n++) {
				const double w = (0.5 - 0.5 * std::cos(2 * kHalfTurn * n / l)) / sum, a = 2 * kHalfTurn * hz / kNetRate * (first + n);
				real[k][from + n] = float(w * std::cos(a)), imag[k][from + n] = float(w * std::sin(a));
			}
		}
		for (int k = 0; k < kBins; k++) size[k] = float(std::sqrt(std::ceil(q * kNetRate / (27.5 * std::exp2(k / double(kOctave))))));
	}
	static const Filters& get() { static const Filters f; return f; }
};
/// Up to 8 x 32 numbers multiplied and added.
float dot(const float* a, const float* b) {
	V8 s0 = V8{}, s1 = s0;
	const V8 *p = reinterpret_cast<const V8*>(a), *q = reinterpret_cast<const V8*>(b);
	for (int k = 0; k < kTaps / 8; k += 2) s0 += p[k] * q[k], s1 += p[k + 1] * q[k + 1];
	s0 += s1;
	float s = 0.f;
	for (int k = 0; k < 8; k++) s += s0[k];
	return s;
}

}  // namespace

struct Net::Memory {
	std::vector<float> x, y, edge, power = std::vector<float>(size_t(kT * kBins));
	Planes stack, stack3, c1, contour, contour3, n1, note, o1, both, onset;
	Memory() {
		stack.size(8, kWide), stack3.size(24, kWide / 3), c1.size(8, kWide), contour.size(1, kWide), contour3.size(3, kWide / 3);
		n1.size(32, kKeys), note.size(1, kKeys), o1.size(32, kKeys), both.size(33, kKeys), onset.size(1, kKeys);
	}
	/// The strength of each bin in each frame.
	void transform(const float* in) {
		const Filters& f = Filters::get();
		x.assign(in, in + kNetIn);
		for (int o = kOctaves - 1, hop = kNetHop; o >= 0; o--, hop /= 2) {
			const int n = int(x.size()), side = kTaps / 2;
			edge.resize(size_t(n + kTaps));
			for (int k = 0; k < side; k++) edge[size_t(k)] = x[size_t(side - k)], edge[size_t(side + n + k)] = x[size_t(n - 2 - k)];
			std::copy(x.begin(), x.end(), edge.begin() + side);
			const int first = kBins - (kOctaves - o) * kOctave;
			for (int t = 0; t < kT; t++)
				for (int k = std::max(0, -first); k < kOctave; k++) {
					const float* p = edge.data() + t * hop;
					const float a = dot(p, f.real[k]) * f.size[first + k], b = dot(p, f.imag[k]) * f.size[first + k];
					power[size_t(t * kBins + first + k)] = a * a + b * b;
				}
			if (!o) break;
			const int pad = (kTaps - 1) / 2, m = (n + 2 * pad - kTaps) / 2 + 1;
			edge.assign(size_t(n + 2 * pad), 0.f);
			std::copy(x.begin(), x.end(), edge.begin() + pad);
			y.resize(size_t(m));
			for (int k = 0; k < m; k++) y[size_t(k)] = dot(edge.data() + 2 * k, f.half);
			x.swap(y);
		}
	}
};
Net::Net() : m_(new Memory) {}
Net::~Net() = default;

void Net::run(const float* in, float* note, float* onset, float* level) {
	Memory& m = *m_;
	m.transform(in);
	float low = 1e30f, high = -1e30f;
	for (float& p : m.power) p = 10.f * std::log10(p + 1e-10f), low = std::min(low, p), high = std::max(high, p);
	for (int t = 0; t < kT && level; t++)
		for (int k = 0; k < kKeys; k++) { const float* p = m.power.data() + t * kBins + 3 * k; level[t * kKeys + k] = std::max(p[k ? -1 : 0], std::max(p[0], p[1])); }
	const float gain = number(kScale, 0) * (high > low ? 1.f / (high - low) : 0.f), base = number(kScale, 1);
	static const int shift[8] = {-36, 0, 36, 57, 72, 84, 93, 101};  // the bins of 1/2, 1, 2 ... 7 times the pitch
	for (int h = 0; h < 8; h++)
		for (int t = 0; t < kT; t++) {
			const float* p = m.power.data() + t * kBins;
			float* to = m.stack.at(h, t);
			for (int f = 0; f < kWide; f++) {
				const int k = f + shift[h];
				to[f] = k >= 0 && k < kBins ? (p[k] - low) * gain + base : 0.f;
			}
		}
	convolve(m.stack, 1, m.c1, 3, 39, kContour1, kContour1Bias), positive(m.c1);
	convolve(m.c1, 1, m.contour, 5, 5, kContour2, kContour2Bias), sure(m.contour);
	deal(m.contour, m.contour3);
	convolve(m.contour3, 3, m.n1, 7, 7, kNote1, kNote1Bias), positive(m.n1);
	convolve(m.n1, 1, m.note, 7, 3, kNote2, kNote2Bias), sure(m.note);
	deal(m.stack, m.stack3);
	convolve(m.stack3, 3, m.o1, 5, 5, kOnset1, kOnset1Bias), positive(m.o1);
	for (int t = 0; t < kT; t++) {
		std::memcpy(m.both.at(0, t), m.note.at(0, t), kKeys * sizeof(float));
		for (int c = 0; c < 32; c++) std::memcpy(m.both.at(c + 1, t), m.o1.at(c, t), kKeys * sizeof(float));
	}
	convolve(m.both, 1, m.onset, 3, 3, kOnset2, kOnset2Bias), sure(m.onset);
	for (int t = 0; t < kT; t++) std::memcpy(note + t * kKeys, m.note.at(0, t), kKeys * sizeof(float)), std::memcpy(onset + t * kKeys, m.onset.at(0, t), kKeys * sizeof(float));
}

}  // namespace notes
}  // namespace confluence
