// CONFLUENCE, the parts of a piece: from the shares of the network to the sound, and the file.
//
// The piece goes through 512 frames of Fourier at a time (12 s), a quarter of them shared with the
// 512 that follow. In each bin the network says how strong each part is; a part is given its share of
// what is there. Then, once, what Nugraha, Liutkus and Vincent call the multichannel Wiener filter:
// from these first parts, where each one stands between left and right in each band, and from that
// better shares (Spleeter does the same with the library norbert; the formula is theirs, the code ours).
#include "Stems.hpp"
#include "Bytes.hpp"
#include "Fourier.hpp"
#include "Share.hpp"
#include "../../../app/engine/SoundFile.hpp"
#include <cstring>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <pthread.h>
#else
#include <unistd.h>
#endif

namespace confluence {
namespace stems {

void quietly() {  // after the sound, after the window, before the rest of the machine
#ifdef _WIN32
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
#elif defined(__APPLE__)
	pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);
#else
	if (nice(10) == -1) {}
#endif
}

namespace {

constexpr int kBins = kWindow / 2 + 1, kKept = 3;

// ---------------------------------------------------------------- the bits of a file

struct Bits {
	std::vector<uint8_t> out;
	uint64_t have = 0;
	int n = 0;
	void put(uint32_t v, int bits) {  // 32 at most
		if (!bits) return;
		have = (have << bits) | (bits < 32 ? v & ((1u << bits) - 1u) : v), n += bits;
		while (n >= 8) n -= 8, out.push_back(uint8_t(have >> n));
	}
	void end() { if (n) put(0, 8 - n); }
};
struct Reads {
	const uint8_t *p, *end;
	uint64_t have = 0;  // its first bits at the top
	int n = 0;
	bool over = false;
	void fill() {
		while (n <= 56) {
			if (p < end) have |= uint64_t(*p++) << (56 - n);
			else if (n < 1) over = true;
			n += 8;
			if (over) return;
		}
	}
	uint32_t get(int bits) {
		if (!bits) return 0;
		if (n < bits) fill();
		const uint32_t v = uint32_t(have >> (64 - bits));
		have <<= bits, n -= bits;
		return v;
	}
	int zeros(int most) {  // before the next 1, that is taken too; `most`: no 1 follows them
		if (n < 32) fill();
		const int z = std::min(most, have ? __builtin_clzll(have) : most), gone = z < most ? z + 1 : most;
		have <<= gone, n -= gone;
		return z;
	}
};
constexpr int kBlock = 1024, kLong = 24, kRaw = 24;  // of an error: 24 zeros say that it follows whole, on 24 bits

int32_t guess(int order, const int32_t* h) {
	return order == 0 ? 0 : order == 1 ? h[0] : order == 2 ? 2 * h[0] - h[1] : 3 * h[0] - 3 * h[1] + h[2];
}
uint32_t folded(int32_t v) { return (uint32_t(v) << 1) ^ uint32_t(v >> 31); }

/// `x`: left and right, `n` frames.
std::vector<uint8_t> pack(const int16_t* x, int n) {
	Bits b;
	int32_t past[2][3] = {};
	std::vector<int32_t> v(size_t(kBlock) + 3);
	std::vector<uint32_t> e[4];
	for (auto& a : e) a.resize(size_t(kBlock));
	for (int at = 0; at < n; at += kBlock) {
		const int m = std::min(kBlock, n - at);
		const int16_t* p = x + 2 * at;
		double sum = 0.0;
		for (int i = 0; i < 2 * m; i++) sum += double(p[i]) * p[i];
		// what rounding adds stays 66 dB under the block
		const double least = std::sqrt(sum / (2 * m) * 12.0) * 5e-4;
		int cut = 0;
		while (cut < 6 && double(2 << cut) <= least) cut++;
		b.put(uint32_t(cut), 3);
		const int32_t mid = cut ? 1 << (cut - 1) : 0;
		for (int side = 0; side < 2; side++) {
			int32_t* h = past[side];
			v[0] = h[2], v[1] = h[1], v[2] = h[0];
			uint64_t cost[4] = {};
			for (int i = 0; i < m; i++) {
				const int32_t l = (p[2 * i] + mid) >> cut, r = (p[2 * i + 1] + mid) >> cut, now = side ? l - r : (l + r) >> 1;
				const int32_t t[3] = {v[size_t(i) + 2], v[size_t(i) + 1], v[size_t(i)]};
				for (int o = 0; o < 4; o++) cost[o] += e[o][size_t(i)] = folded(now - (guess(o, t) >> cut));
				v[size_t(i) + 3] = now * (1 << cut);
			}
			const int o = int(std::min_element(cost, cost + 4) - cost);
			h[0] = v[size_t(m) + 2], h[1] = v[size_t(m) + 1], h[2] = v[size_t(m)];
			if (!cost[o]) { b.put(31, 5), b.put(uint32_t(o), 2); continue; }
			auto size = [&](int k) { uint64_t s = 0; for (int i = 0; i < m; i++) s += std::min<uint32_t>(kLong + kRaw, (e[o][size_t(i)] >> k) + 1u + uint32_t(k)); return s; };
			int k = 0;
			while (k < 20 && (cost[o] >> (k + 1)) > uint64_t(m)) k++;
			uint64_t best = size(k);
			for (int j : {k - 1, k + 1})
				if (j >= 0 && j < 22) if (const uint64_t s = size(j); s < best) best = s, k = j;
			b.put(uint32_t(k), 5), b.put(uint32_t(o), 2);
			for (int i = 0; i < m; i++) {
				const uint32_t a = e[o][size_t(i)], q = a >> k;
				if (q >= uint32_t(kLong)) b.put(0, kLong), b.put(a, kRaw);
				else b.put(1, int(q) + 1), b.put(a, k);
			}
		}
	}
	b.end();
	return std::move(b.out);
}
bool unpack(const uint8_t* from, size_t size, int16_t* x, int n) {
	Reads b{from, from + size};
	int32_t past[2][3] = {};
	std::vector<int32_t> v[2];
	for (auto& a : v) a.resize(size_t(kBlock));
	for (int at = 0; at < n; at += kBlock) {
		const int m = std::min(kBlock, n - at), cut = int(b.get(3));
		for (int side = 0; side < 2; side++) {
			const int k = int(b.get(5)), o = int(b.get(2));
			int32_t* h = past[side];
			if (k > 22 && k != 31) return false;
			for (int i = 0; i < m; i++) {
				uint32_t a = 0;
				if (k != 31) {
					const int q = b.zeros(kLong);
					a = q == kLong ? b.get(kRaw) : (uint32_t(q) << k) | b.get(k);
				}
				const int32_t now = (guess(o, h) >> cut) + (int32_t(a >> 1) ^ -int32_t(a & 1u));
				v[side][size_t(i)] = now;
				h[2] = h[1], h[1] = h[0], h[0] = int32_t(uint32_t(now) << cut);
			}
			if (b.over) return false;
		}
		for (int i = 0; i < m; i++) {
			const int32_t d = v[1][size_t(i)], s = v[0][size_t(i)] * 2 + (d & 1), l = (s + d) >> 1, r = (s - d) >> 1;
			x[2 * (at + i)] = int16_t(std::max(-32768, std::min(32767, l * (1 << cut)))), x[2 * (at + i) + 1] = int16_t(std::max(-32768, std::min(32767, r * (1 << cut))));
		}
	}
	return true;
}

// ---------------------------------------------------------------- the file

constexpr char kSign[8] = {'S', 'Y', 'L', 'V', 'P', 'R', 'T', '1'};
constexpr int kHead = 64, kPiece = 32;
void le(uint8_t* p, uint64_t v, int n) { for (int i = 0; i < n; i++) p[i] = uint8_t(v >> (8 * i)); }
uint32_t sumOf(const std::vector<uint8_t>& b) {
	uint32_t h = 2166136261u;
	for (uint8_t c : b) h = (h ^ c) * 16777619u;
	return h;
}

// ---------------------------------------------------------------- the sound and its bins

struct Wheel {  // a Fourier of 4096 and its Hann window
	Fourier f{kWindow};
	std::vector<float> w;
	Wheel() : w(size_t(kWindow)) { for (int i = 0; i < kWindow; i++) w[size_t(i)] = float(0.5 - 0.5 * std::cos(2.0 * 3.14159265358979323846 * i / kWindow)); }
};

/// A window of the piece: kT frames, of each: left re, left im, right re, right im, kBins each.
typedef std::vector<float> Bins;
size_t binAt(int t, int part) { return size_t(t * 4 + part) * size_t(kBins); }

/// Frame `n` of the piece, that starts 4096 samples before its first.
void forward(const Wheel& g, const Track& t, int64_t n, float* to) {
	float re[kWindow], im[kWindow];
	const int64_t from = n * kHop - kWindow;
	for (int i = 0; i < kWindow; i++) {
		const int64_t k = from + i;
		const float w = k >= 0 && k < t.frames ? g.w[size_t(i)] * t.scale : 0.f;
		re[i] = w != 0.f ? w * t.pcm[size_t(2 * k)] : 0.f, im[i] = w != 0.f ? w * t.pcm[size_t(2 * k + 1)] : 0.f;
	}
	g.f.run(re, im);
	float *lr = to, *li = to + kBins, *rr = li + kBins, *ri = rr + kBins;
	for (int k = 0; k < kBins; k++) {
		const int j = (kWindow - k) & (kWindow - 1);
		lr[k] = 0.5f * (re[k] + re[j]), li[k] = 0.5f * (im[k] - im[j]);
		rr[k] = 0.5f * (im[k] + im[j]), ri[k] = 0.5f * (re[j] - re[k]);
	}
}
/// Added to `to` (two channels), where the frame starts.
void backward(const Wheel& g, const float* from, float* to) {
	float re[kWindow], im[kWindow];
	const float *lr = from, *li = from + kBins, *rr = li + kBins, *ri = rr + kBins;
	for (int k = 1; k < kBins - 1; k++) {
		const int j = kWindow - k;
		re[k] = lr[k] - ri[k], im[k] = li[k] + rr[k];
		re[j] = lr[k] + ri[k], im[j] = rr[k] - li[k];
	}
	for (int k : {0, kBins - 1}) re[k] = lr[k], im[k] = rr[k];
	g.f.run(im, re);
	const float s = 2.f / 3.f / kWindow;  // four windows, squared, one on the other: 1.5
	for (int i = 0; i < kWindow; i++) to[2 * i] += s * g.w[size_t(i)] * re[i], to[2 * i + 1] += s * g.w[size_t(i)] * im[i];
}

}  // namespace

bool readHead(const std::string& path, Head& h) {
	bytes::In f(path);
	uint8_t b[kHead];
	if (!f || f.at(0, b, kHead) != size_t(kHead) || std::memcmp(b, kSign, 8)) return false;
	h.frames = int64_t(bytes::le64(b + 8)), h.size = int64_t(bytes::le64(b + 16)), h.modified = int64_t(bytes::le64(b + 24)), h.model = bytes::le32(b + 32);
	return h.frames > 0;
}

bool separate(const Track& t, const Weights& w, const std::string& to, Head head, const Work& work, const Gate& gate, std::atomic<float>* done, std::string& why) {
	const std::string part = to + ".part";
	FILE* f = nullptr;
	auto away = [&] { std::error_code e; if (f) std::fclose(f), f = nullptr; std::filesystem::remove(std::filesystem::u8path(part), e); };
	auto no = [&](const char* text) { why = text, away(); return false; };
	if (t.frames <= 0 || std::lround(t.rate) != kRate) return no("no sound in it");
	try {
		if (!(f = bytes::openWrite(part))) return no("cannot write in the folder of the stems");
		uint8_t b[kHead] = {};
		std::memcpy(b, kSign, 8), le(b + 8, uint64_t(t.frames), 8), le(b + 16, uint64_t(head.size), 8), le(b + 24, uint64_t(head.modified), 8), le(b + 32, head.model, 4);
		bool ok = std::fwrite(b, 1, kHead, f) == size_t(kHead);

		const int threads = std::max(1, work.threads), over = std::max(0, std::min(kT / 2, work.overlap)), hop = kT - over;
		const int64_t frames = (t.frames + kWindow + kHop - 1) / kHop, windows = 1 + std::max<int64_t>(0, (frames - kT + hop - 1) / hop);
		const Wheel wheel;
		Bins mix(binAt(kT, 0)), est[kKept], tail[kKept];
		std::vector<float> sizes(size_t(kT) * kF * 2), above(size_t(kT) * 2 * kParts);
		std::vector<float> sound[kKept];
		std::vector<int16_t> pcm[kKept];
		for (Bins& e : est) e.resize(mix.size());
		for (Bins& e : tail) e.resize(binAt(over, 0));
		for (auto& s : sound) s.assign(size_t(kT * kHop + kWindow) * 2, 0.f);
		std::unique_ptr<Runner> run[kParts];
		for (auto& r : run) r = std::make_unique<Runner>();

		for (int64_t n = 0; n < windows && ok; n++) {
			const int64_t first = n * hop;
			const bool last = n + 1 == windows;
			share(kT / 16, threads, [&](int c) {
				for (int i = 16 * c; i < 16 * (c + 1); i++) {
					float* m = &mix[binAt(i, 0)];
					if (first + i < frames) forward(wheel, t, first + i, m);
					else std::fill(m, m + 4 * kBins, 0.f);
					float* s = &sizes[size_t(i) * kF * 2];
					for (int k = 0; k < kF; k++) {
						s[2 * k] = std::sqrt(m[k] * m[k] + m[kBins + k] * m[kBins + k]);
						s[2 * k + 1] = std::sqrt(m[2 * kBins + k] * m[2 * kBins + k] + m[3 * kBins + k] * m[3 * kBins + k]);
					}
				}
			});
			share(kParts, threads, [&](int k) { run[k]->run(w.net(k), sizes.data(), gate); });
			if (!gate.pass()) return no("given up");
			// over 11 kHz
			for (int i = 0; i < kT; i++)
				for (int c = 0; c < 2; c++) {
					double e[kParts] = {}, all = 0.0;
					const int from = work.above == 2 ? kF * 3 / 4 : 0;
					for (int k = from; k < kF; k++) {
						const size_t at = (size_t(i) * kF + size_t(k)) * 2 + size_t(c);
						float o[kParts], sum = 1e-10f;
						for (int q = 0; q < kParts; q++) o[q] = run[q]->out()[at] * sizes[at], o[q] *= o[q], sum += o[q];
						for (int q = 0; q < kParts; q++) e[q] += work.above == 2 ? o[q] : (o[q] + 0.25e-10f) / sum;
					}
					for (double q : e) all += q;
					for (int q = 0; q < kParts; q++) above[size_t(i * 2 + c) * kParts + size_t(q)] = work.above == 0 || all < 1e-9 ? (q == REST ? 1.f : 0.f) : float(e[q] / all);
				}
			constexpr int kBand = 128;
			share((kBins + kBand - 1) / kBand, threads, [&](int part) {
				const int a = part * kBand, m = std::min(kBand, kBins - a);
				// the first shares, on the strength (1) when the filter makes them finer, on its square otherwise
				std::vector<float> s(size_t(kT) * kParts * 2 * size_t(kBand));
				auto shareAt = [&](int i, int q, int c) { return &s[size_t(((i * kParts + q) * 2 + c) * kBand)]; };
				for (int i = 0; i < kT; i++)
					for (int c = 0; c < 2; c++)
						for (int k = 0; k < m; k++) {
							float o[kParts], sum = 1e-10f;
							if (a + k >= kF) {
								for (int q = 0; q < kParts; q++) shareAt(i, q, c)[k] = above[size_t(i * 2 + c) * kParts + size_t(q)];
								continue;
							}
							const size_t at = (size_t(i) * kF + size_t(a + k)) * 2 + size_t(c);
							for (int q = 0; q < kParts; q++) o[q] = run[q]->out()[at] * sizes[at], o[q] = work.wiener ? o[q] : o[q] * o[q], sum += o[q];
							for (int q = 0; q < kParts; q++) shareAt(i, q, c)[k] = (o[q] + 0.25e-10f) / sum;
						}
				if (!work.wiener) {
					for (int i = 0; i < kT; i++)
						for (int q = 0; q < kKept; q++)
							for (int r = 0; r < 4; r++) {
								const float *x = &mix[binAt(i, r) + size_t(a)], *g = shareAt(i, q, r / 2);
								float* o = &est[q][binAt(i, r) + size_t(a)];
								for (int k = 0; k < m; k++) o[k] = x[k] * g[k];
							}
					return;
				}
				// where each part stands: the mean of its left and right multiplied together
				float ll[kParts][kBand] = {}, rr[kParts][kBand] = {}, xr[kParts][kBand] = {}, xi[kParts][kBand] = {}, all[kParts][kBand] = {};
				for (int i = 0; i < kT; i++) {
					const float *lr = &mix[binAt(i, 0) + size_t(a)], *li = &mix[binAt(i, 1) + size_t(a)], *r1 = &mix[binAt(i, 2) + size_t(a)], *r2 = &mix[binAt(i, 3) + size_t(a)];
					for (int q = 0; q < kParts; q++) {
						const float *gl = shareAt(i, q, 0), *gr = shareAt(i, q, 1);
						for (int k = 0; k < m; k++) {
							const float pl = gl[k] * gl[k] * (lr[k] * lr[k] + li[k] * li[k]), pr = gr[k] * gr[k] * (r1[k] * r1[k] + r2[k] * r2[k]), g = gl[k] * gr[k];
							ll[q][k] += pl, rr[q][k] += pr, all[q][k] += 0.5f * (pl + pr);
							xr[q][k] += g * (lr[k] * r1[k] + li[k] * r2[k]), xi[q][k] += g * (li[k] * r1[k] - lr[k] * r2[k]);
						}
					}
				}
				for (int q = 0; q < kParts; q++)
					for (int k = 0; k < m; k++) {
						const float g = 1.f / (all[q][k] + 1e-9f);
						ll[q][k] *= g, rr[q][k] *= g, xr[q][k] *= g, xi[q][k] *= g;
					}
				for (int i = 0; i < kT; i++) {
					const float *lr = &mix[binAt(i, 0) + size_t(a)], *li = &mix[binAt(i, 1) + size_t(a)], *r1 = &mix[binAt(i, 2) + size_t(a)], *r2 = &mix[binAt(i, 3) + size_t(a)];
					float v[kParts][kBand], ur[kBand], ui[kBand], wr[kBand], wi[kBand];
					float cl[kBand] = {}, cr[kBand] = {}, cx[kBand] = {}, cy[kBand] = {};
					for (int q = 0; q < kParts; q++) {
						const float *gl = shareAt(i, q, 0), *gr = shareAt(i, q, 1);
						for (int k = 0; k < m; k++) {
							const float p = 0.5f * (gl[k] * gl[k] * (lr[k] * lr[k] + li[k] * li[k]) + gr[k] * gr[k] * (r1[k] * r1[k] + r2[k] * r2[k]));
							v[q][k] = p, cl[k] += p * ll[q][k], cr[k] += p * rr[q][k], cx[k] += p * xr[q][k], cy[k] += p * xi[q][k];
						}
					}
					for (int k = 0; k < m; k++) {  // what the four together would be, undone: (u, w) = C^-1 x
						const float reg = 1e-9f + 1e-5f * (cl[k] + cr[k]), p = cl[k] + reg, q = cr[k] + reg;
						const float det = p * q - cx[k] * cx[k] - cy[k] * cy[k], d = 1.f / std::max(det, 1e-20f);
						ur[k] = d * (q * lr[k] - (cx[k] * r1[k] - cy[k] * r2[k])), ui[k] = d * (q * li[k] - (cx[k] * r2[k] + cy[k] * r1[k]));
						wr[k] = d * (p * r1[k] - (cx[k] * lr[k] + cy[k] * li[k])), wi[k] = d * (p * r2[k] - (cx[k] * li[k] - cy[k] * lr[k]));
					}
					for (int q = 0; q < kKept; q++) {
						float *o0 = &est[q][binAt(i, 0) + size_t(a)], *o1 = &est[q][binAt(i, 1) + size_t(a)], *o2 = &est[q][binAt(i, 2) + size_t(a)], *o3 = &est[q][binAt(i, 3) + size_t(a)];
						for (int k = 0; k < m; k++) {
							o0[k] = v[q][k] * (ll[q][k] * ur[k] + xr[q][k] * wr[k] - xi[q][k] * wi[k]), o1[k] = v[q][k] * (ll[q][k] * ui[k] + xr[q][k] * wi[k] + xi[q][k] * wr[k]);
							o2[k] = v[q][k] * (rr[q][k] * wr[k] + xr[q][k] * ur[k] + xi[q][k] * ui[k]), o3[k] = v[q][k] * (rr[q][k] * wi[k] + xr[q][k] * ui[k] - xi[q][k] * ur[k]);
						}
					}
				}
			});
			const int count = last ? int(frames - first) : hop;
			const int64_t at = first * kHop - kWindow, from = std::max<int64_t>(0, at), to_ = std::min(t.frames, last ? t.frames : at + int64_t(count) * kHop);
			std::vector<uint8_t> packed[kKept];
			share(kKept, threads, [&](int q) {
				for (int i = 0; i < over && n; i++) {
					const float g = (float(i) + 0.5f) / float(over);
					float *e = &est[q][binAt(i, 0)], *o = &tail[q][binAt(i, 0)];
					for (int k = 0; k < 4 * kBins; k++) e[k] = e[k] * g + o[k] * (1.f - g);
				}
				if (!last && over) std::memcpy(tail[q].data(), &est[q][binAt(hop, 0)], tail[q].size() * sizeof(float));
				std::vector<float>& s = sound[q];
				for (int i = 0; i < count; i++) backward(wheel, &est[q][binAt(i, 0)], &s[size_t(i) * kHop * 2]);
				const int m = int(to_ - from);
				pcm[q].resize(size_t(std::max(0, m)) * 2);
				const float* x = &s[size_t(from - at) * 2];
				for (int i = 0; i < 2 * m; i++) pcm[q][size_t(i)] = int16_t(std::lrintf(std::max(-32768.f, std::min(32767.f, x[i] * (1.f / Stems::kScale)))));
				packed[q] = pack(pcm[q].data(), m);
				const size_t gone = size_t(count) * kHop * 2;  // what the frames to come add to
				std::memmove(s.data(), &s[gone], (s.size() - gone) * sizeof(float));
				std::fill(s.end() - std::ptrdiff_t(gone), s.end(), 0.f);
			});
			uint8_t p[kPiece] = {};
			le(p, 0x4B4E4843u, 4), le(p + 4, uint64_t(to_ - from), 4);
			for (int q = 0; q < kKept; q++) le(p + 8 + 4 * q, packed[q].size(), 4), le(p + 20 + 4 * q, sumOf(packed[q]), 4);
			ok = std::fwrite(p, 1, kPiece, f) == size_t(kPiece);
			for (auto& q : packed) ok = ok && std::fwrite(q.data(), 1, q.size(), f) == q.size();
			if (done) done->store(float(n + 1) / float(windows), std::memory_order_relaxed);
			if (!gate.pass()) return no("given up");
		}
		ok = std::fclose(f) == 0 && ok, f = nullptr;
		if (!ok) return no("no room left on the disk");
		std::error_code e;
		std::filesystem::rename(std::filesystem::u8path(part), std::filesystem::u8path(to), e);
		if (e) return no("cannot write in the folder of the stems");
	}
	catch (std::bad_alloc&) { return no("too big for the memory left"); }
	catch (std::exception&) { return no("cannot write in the folder of the stems"); }
	why.clear();
	return true;
}

Fit fits(const std::string& parts, const std::string& music, std::string& why) {
	bytes::In f(parts);
	uint8_t b[kHead];
	why = "its stems cannot be read now";
	if (!f || (f.size >= kHead && f.at(0, b, kHead) != size_t(kHead))) return Fit::LATER;
	why = "its stems are damaged, they can be made again";
	if (f.size < kHead || std::memcmp(b, kSign, 8)) return Fit::CHANGED;
	const int64_t size = int64_t(bytes::le64(b + 16)), modified = int64_t(bytes::le64(b + 24));
	int64_t s = 0, m = 0;
	if (size && bytes::stamp(music, s, m)) {
		const int64_t gap = std::llabs(m - modified);
		why = "the file has changed since it was taken apart";
		if (s != size || (gap > 2 && std::llabs(gap - 3600) > 2)) return Fit::CHANGED;  // some disks count by two seconds, or move with summer time
	}
	return why.clear(), Fit::GOOD;
}

bool read(const std::string& path, const Track& like, Stems& out, std::string& why, const std::atomic<bool>* stop, bool* damaged) {
	auto no = [&](const char* w) { why = w; for (auto& p : out.part) std::vector<int16_t>().swap(p); return false; };
	auto wrong = [&] { if (damaged) *damaged = true; return no("its stems are damaged, they can be made again"); };
	static const char* const kLater = "its stems cannot be read now";
	if (damaged) *damaged = false;
	try {
		struct Piece { int64_t at; int64_t frame; int n; uint32_t size[kKept], sum[kKept]; };
		std::vector<Piece> piece;
		int64_t frames = 0;
		{
			bytes::In f(path);
			uint8_t b[kHead];
			if (!f || (f.size >= kHead && f.at(0, b, kHead) != size_t(kHead))) return no(kLater);
			if (f.size < kHead || std::memcmp(b, kSign, 8) || (frames = int64_t(bytes::le64(b + 8))) <= 0) return wrong();
			int64_t at = kHead, frame = 0;
			while (frame < frames) {
				if (at + kPiece > f.size) return wrong();
				if (f.at(at, b, kPiece) != size_t(kPiece)) return no(kLater);
				Piece p{at + kPiece, frame, int(bytes::le32(b + 4)), {}, {}};
				if (bytes::le32(b) != 0x4B4E4843u || p.n <= 0 || p.n > kT * kHop + kWindow) return wrong();
				at += kPiece;
				for (int q = 0; q < kKept; q++) p.size[q] = bytes::le32(b + 8 + 4 * q), p.sum[q] = bytes::le32(b + 20 + 4 * q), at += p.size[q];
				frame += p.n, piece.push_back(p);
			}
			if (frame != frames || at > f.size) return wrong();
		}
		std::atomic<bool> bad{false}, later{false};
		const int64_t rate = std::llround(like.rate);
		std::unique_ptr<appeng::sound::Rate> to;  // the same as decodeFile(): the two stay together
		if (rate != kRate) to = std::make_unique<appeng::sound::Rate>(kRate, rate);
		share(kKept, kKept, [&](int q) {
			bytes::In f(path);
			std::vector<int16_t>& o = out.part[q];
			o.assign(size_t(like.frames) * 2, 0);
			std::vector<int16_t> x;  // what is opened and not all used yet: twelve seconds, not the piece
			int64_t base = 0, i = 0;  // its first frame; the next one to be written
			for (const Piece& p : piece) {
				if (bad || later || (stop && *stop)) return;
				int64_t from = p.at;
				for (int k = 0; k < q; k++) from += p.size[k];
				const std::vector<uint8_t> b = f.part(from, p.size[q]);
				if (b.size() != p.size[q]) return void(later = true);
				x.resize(size_t(p.frame - base + p.n) * 2);
				if (sumOf(b) != p.sum[q] || !unpack(b.data(), b.size(), &x[size_t(p.frame - base) * 2], p.n)) return void(bad = true);
				const int64_t have = p.frame + p.n;
				if (!to) {
					if (base < like.frames) std::copy_n(x.data(), size_t(std::min(have, like.frames) - base) * 2, &o[size_t(base) * 2]);
					x.clear(), base = have;
					continue;
				}
				const appeng::sound::Rate& r = *to;
				const int taps = 2 * r.side;
				int64_t next = have;
				for (; i < like.frames; i++) {
					const int64_t m = i * r.down, at = m / r.up - r.side + 1;
					if (at + taps > have && have < frames) { next = std::max(base, std::min(at, have)); break; }
					if (at + taps <= 0 || at >= frames) continue;
					const float* w = &r.table[size_t((m % r.up) * r.phases / r.up) * size_t(taps)];
					const int a = int(std::max<int64_t>(0, -at)), z = int(std::min<int64_t>(taps, frames - at));
					const int16_t* s = x.data() + 2 * (at - base);
					float left = 0.f, right = 0.f;
					for (int k = a; k < z; k++) left += w[k] * s[2 * k], right += w[k] * s[2 * k + 1];
					o[size_t(2 * i)] = int16_t(std::lrintf(std::max(-32768.f, std::min(32767.f, left)))), o[size_t(2 * i + 1)] = int16_t(std::lrintf(std::max(-32768.f, std::min(32767.f, right))));
				}
				x.erase(x.begin(), x.begin() + std::ptrdiff_t(next - base) * 2), base = next;
			}
		});
		if (stop && *stop) return no("given up");
		if (bad) return wrong();
		if (later) return no(kLater);
	}
	catch (std::exception&) { return no("too big for the memory left"); }
	why.clear();
	return true;
}

}  // namespace stems
}  // namespace confluence
