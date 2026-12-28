// CONFLUENCE, the network of the stems: Deezer's weights read, and four U-nets computed.
//
// THE NETWORK (spleeter/model/functions/unet.py). Going down, six convolutions 5x5 of stride 2, each
// followed by a batch norm and an ELU; going up, six transposed ones, each followed by an ELU THEN its
// batch norm. What crosses from one side to the other is the convolution itself, before its norm, and
// the bottom is the sixth convolution, raw as well. The last one (4x4, one bin out of two) gives two
// channels through a sigmoid. TensorFlow pads one row before and two after when it goes by two.
//
// THE ARITHMETIC. No copy of the input: a place of the output reads five runs of the input, each
// contiguous (its channels, then those of the next bin). The kernel does six places by sixteen
// filters at once, on runs of 256 at most, so that the weights in use stay in the first cache.
// Vectors are the compilers' own (GCC, clang): AVX2 on a PC, NEON on an ARM Mac.
#include "StemsNet.hpp"
#include "Bytes.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <map>
#include <thread>

namespace confluence {

bool Gate::pass() const {
	while (rest.load(std::memory_order_relaxed)) {
		if (stop.load(std::memory_order_relaxed)) return false;
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}
	return !stop.load(std::memory_order_relaxed);
}

namespace stems {

namespace {

typedef float V8 __attribute__((vector_size(32), aligned(4), may_alias));
typedef int32_t I8 __attribute__((vector_size(32), aligned(4), may_alias));
#define ALWAYS inline __attribute__((always_inline))

constexpr int kFilters[6] = {16, 32, 64, 128, 256, 512};
constexpr float kEpsilon = 1e-3f;  // of the batch norms, as in the model's own graph

// ---------------------------------------------------------------- numbers on 16 bits

uint16_t half(float f) {
	uint32_t x;
	std::memcpy(&x, &f, 4);
	const uint32_t sign = (x >> 16) & 0x8000u, a = x & 0x7FFFFFFFu;
	if (a >= 0x477FF000u) return uint16_t(sign | 0x7C00u);
	if (a < 0x33000001u) return uint16_t(sign);
	uint32_t m = (a & 0x7FFFFFu) | 0x800000u;
	const int e = int(a >> 23) - 127, cut = e < -14 ? -1 - e : 13;  // under 2^-14 its last bits go
	const uint32_t rest = m & ((1u << cut) - 1u), mid = 1u << (cut - 1);
	m >>= cut;
	if (rest > mid || (rest == mid && (m & 1u))) m++;
	return uint16_t(sign | (e < -14 ? m : uint32_t((e + 14) << 10) + m));
}
float whole(uint16_t h) {
	const uint32_t sign = uint32_t(h & 0x8000u) << 16;
	const int e = (h >> 10) & 31, m = h & 1023;
	if (e == 0) return (sign ? -1.f : 1.f) * std::ldexp(float(m), -24);
	const uint32_t x = sign | (uint32_t(e + 112) << 23) | (uint32_t(m) << 13);
	float f;
	std::memcpy(&f, &x, 4);
	return f;
}

// ---------------------------------------------------------------- what the file holds, in its order

struct Tensor {
	std::string name;
	std::vector<int> shape;
	bool small;  // 32 bits; the kernels are kept on 16
	size_t size() const { size_t n = 1; for (int s : shape) n *= size_t(s); return n; }
};
std::string numbered(const char* base, int n) { return n ? std::string(base) + "_" + std::to_string(n) : std::string(base); }

/// The tensors of the network `k`: 6 convolutions, the last one, 6 transposed, 12 norms.
std::vector<Tensor> tensors(int k) {
	std::vector<Tensor> t;
	for (int j = 0; j < 7; j++) {
		const std::string n = numbered("conv2d", 7 * k + j);
		if (j < 6) t.push_back({n + "/kernel", {5, 5, j ? kFilters[j - 1] : 2, kFilters[j]}, false}), t.push_back({n + "/bias", {kFilters[j]}, true});
		else t.push_back({n + "/kernel", {4, 4, 1, 2}, true}), t.push_back({n + "/bias", {2}, true});
	}
	for (int j = 0; j < 6; j++) {
		const std::string n = numbered("conv2d_transpose", 6 * k + j);
		const int out = j < 5 ? kFilters[4 - j] : 1, in = j ? 2 * kFilters[5 - j] : 512;
		t.push_back({n + "/kernel", {5, 5, out, in}, false}), t.push_back({n + "/bias", {out}, true});
	}
	for (int j = 0; j < 12; j++) {
		const std::string n = numbered("batch_normalization", 12 * k + j);
		const int c = j < 6 ? kFilters[j] : j < 11 ? kFilters[10 - j] : 1;
		for (const char* what : {"/gamma", "/beta", "/moving_mean", "/moving_variance"}) t.push_back({n + what, {c}, true});
	}
	return t;
}

constexpr char kMagic[8] = {'S', 'Y', 'L', 'V', 'S', 'T', 'M', '1'};
uint64_t mix(uint64_t h, const uint8_t* p, size_t n) {  // FNV-1a, eight bytes at a time
	for (; n >= 8; p += 8, n -= 8) h = (h ^ bytes::le64(p)) * 0x100000001B3ull;
	for (; n; p++, n--) h = (h ^ *p) * 0x100000001B3ull;
	return h;
}

// ---------------------------------------------------------------- TensorFlow's index: a sorted table (LevelDB's format)

struct Walk {
	const uint8_t *p, *end;
	bool bad = false;
	uint64_t number() {
		uint64_t v = 0;
		for (int s = 0; s < 64; s += 7) {
			if (p >= end) { bad = true; return 0; }
			const uint8_t c = *p++;
			v |= uint64_t(c & 127) << s;
			if (c < 128) return v;
		}
		bad = true;
		return 0;
	}
	Walk part(uint64_t n) {
		if (n > uint64_t(end - p)) { bad = true; return {p, p}; }
		const uint8_t* a = p;
		p += n;
		return {a, a + n};
	}
};
struct Entry { uint64_t type = 0, shard = 0, at = 0, size = 0; std::vector<int> shape; };

/// Calls f(key, value) for each pair of a block. False: damaged.
template <class F> bool block(Slice b, uint64_t at, uint64_t size, F f) {
	if (at > b.n || size > b.n - at || b.n - at - size < 5 || size < 4 || b.p[size_t(at + size)] != 0) return false;  // 0: not compressed
	const uint8_t* p = b.p + at;
	const uint64_t restarts = bytes::le32(p + size - 4);
	if (restarts > size / 4 - 1) return false;
	Walk w{p, p + size - 4 - 4 * restarts};
	std::string key;
	while (w.p < w.end && !w.bad) {
		const uint64_t same = w.number(), more = w.number(), len = w.number();
		const Walk k = w.part(more), v = w.part(len);
		if (w.bad || same > key.size()) return false;
		key.resize(size_t(same)), key.append(reinterpret_cast<const char*>(k.p), size_t(k.end - k.p));
		if (!f(key, v)) return false;
	}
	return !w.bad;
}
/// A field of a protocol buffer: its number, and its number or its bytes.
bool field(Walk& w, uint64_t& id, uint64_t& v, Walk& sub) {
	const uint64_t tag = w.number();
	id = tag >> 3, v = 0, sub = {w.p, w.p};
	switch (tag & 7) {
		case 0: v = w.number(); break;
		case 1: sub = w.part(8); break;
		case 2: sub = w.part(w.number()); break;
		case 5: sub = w.part(4); break;
		default: return false;
	}
	return !w.bad;
}
bool entry(Walk w, Entry& e) {
	uint64_t id, v;
	Walk sub{nullptr, nullptr};
	while (w.p < w.end) {
		if (!field(w, id, v, sub)) return false;
		if (id == 1) e.type = v;
		if (id == 3) e.shard = v;
		if (id == 4) e.at = v;
		if (id == 5) e.size = v;
		if (id != 2) continue;
		while (sub.p < sub.end) {  // the shape: dimensions, each with its size
			Walk dim{nullptr, nullptr};
			if (!field(sub, id, v, dim)) return false;
			if (id != 2) continue;
			int n = 0;
			while (dim.p < dim.end) {
				Walk none{nullptr, nullptr};
				if (!field(dim, id, v, none)) return false;
				if (id == 1) n = int(std::min<uint64_t>(v, 1u << 20));
			}
			e.shape.push_back(n);
		}
	}
	return true;
}

}  // namespace

bool convert(Slice b, Slice data, const std::string& to, std::string& why) {
	auto no = [&](const std::string& w) { why = w; return false; };
	if (b.n < 48 || bytes::le64(b.p + b.n - 8) != 0xDB4775248B80FB57ull) return no("the archive is not what was expected");
	std::map<std::string, Entry> all;
	Walk foot{b.p + b.n - 48, b.p + b.n - 8};
	foot.number(), foot.number();
	const uint64_t at = foot.number(), size = foot.number();
	const bool read = !foot.bad && block(b, at, size, [&](const std::string&, Walk h) {
		const uint64_t a = h.number(), n = h.number();
		return !h.bad && block(b, a, n, [&](const std::string& key, Walk v) { return key.empty() || entry(v, all[key]); });
	});
	if (!read) return no("the index of the model is damaged");
	const std::string part = to + ".part";
	FILE* f = bytes::openWrite(part);
	if (!f) return no("cannot write in its folder");
	struct Close {  // half a model does not stay
		FILE*& f;
		const std::string& part;
		bool whole = false;
		~Close() {
			std::error_code e;
			if (f) std::fclose(f);
			if (!whole) std::filesystem::remove(std::filesystem::u8path(part), e);
		}
	} close{f, part};
	uint64_t h = 0xCBF29CE484222325ull;
	bool ok = std::fwrite(kMagic, 1, 8, f) == 8;
	std::vector<float> x;
	std::vector<uint8_t> o;
	for (int k = 0; k < kParts && ok; k++)
		for (const Tensor& t : tensors(k)) {
			const auto e = all.find(t.name);
			const size_t n = t.size();
			if (e == all.end() || e->second.type != 1 || e->second.shard != 0 || e->second.shape != t.shape || e->second.size != n * 4) return no("the model is not the one expected: " + t.name);
			x.resize(n);
			if (e->second.at > data.n || n * 4 > data.n - e->second.at) return no("the model is cut short");
			std::memcpy(x.data(), data.p + e->second.at, n * 4);
			for (float v : x)
				if (!(std::fabs(v) < 65000.f)) return no("the model is damaged: " + t.name);
			o.resize(n * (t.small ? 4 : 2));
			if (t.small) std::memcpy(o.data(), x.data(), n * 4);  // little-endian here as there: every system of Sylve is
			else
				for (size_t i = 0; i < n; i++) {
					const uint16_t v = half(x[i]);
					o[2 * i] = uint8_t(v), o[2 * i + 1] = uint8_t(v >> 8);
				}
			h = mix(h, o.data(), o.size());
			ok = ok && std::fwrite(o.data(), 1, o.size(), f) == o.size();
		}
	uint8_t end[8];
	for (int i = 0; i < 8; i++) end[i] = uint8_t(h >> (8 * i));
	ok = ok && std::fwrite(end, 1, 8, f) == 8;
	ok = std::fclose(f) == 0 && ok, f = nullptr;
	if (!ok) return no("no room left on the disk");
	std::error_code err;
	std::filesystem::rename(std::filesystem::u8path(part), std::filesystem::u8path(to), err);
	close.whole = !err;
	return err ? no("cannot write in its folder") : (why.clear(), true);
}

// ---------------------------------------------------------------- the weights in memory

struct Weights::Net {
	/// Down: w of each row of the kernel, then of each sixteen filters, then along the run.
	struct Down { int in = 0, out = 0; std::vector<float> w, bias; } down[6];
	/// Up: an output place reads 2 or 3 rows and columns of the input, by its parity [y][x].
	struct Up { int in = 0, out = 0; std::vector<float> w[2][2], bias; } up[6];
	struct Norm { std::vector<float> a, b; } norm[12];  // x * a + b
	float last[4][4][2] = {}, lastBias[2] = {};
};
Weights::Weights() : net_(size_t(kParts)) {}
Weights::~Weights() = default;
const Weights::Net& Weights::net(int part) const { return net_[size_t(part)]; }

bool Weights::load(const std::string& path, std::string& why, bool* damaged) {
	auto no = [&](const char* w) { why = w; return false; };
	auto wrong = [&](const char* w) { if (damaged) *damaged = true; return no(w); };
	if (damaged) *damaged = false;
	bytes::In f(path);
	if (!f) return no("the model cannot be read now");
	char magic[8] = {};
	if (f.at(0, magic, 8) != 8 && f.size >= 8) return no("the model cannot be read now");
	if (std::memcmp(magic, kMagic, 8)) return wrong("the model is not one of ours");
	int64_t at = 8;
	uint64_t h = 0xCBF29CE484222325ull;
	std::vector<uint8_t> raw;
	auto short_ = [&] { return at + int64_t(raw.size()) > f.size ? wrong("the model is cut short") : no("the model cannot be read now"); };
	auto take = [&](const Tensor& t, std::vector<float>& x) {
		const size_t n = t.size(), size = n * (t.small ? 4 : 2);
		raw.resize(size), x.resize(n);
		if (f.at(at, raw.data(), size) != size) return false;
		h = mix(h, raw.data(), size), at += int64_t(size);
		if (t.small) std::memcpy(x.data(), raw.data(), size);
		else for (size_t i = 0; i < n; i++) x[i] = whole(uint16_t(raw[2 * i] | (raw[2 * i + 1] << 8)));
		return true;
	};
	std::vector<float> x[4];
	for (int k = 0; k < kParts; k++) {
		const std::vector<Tensor> t = tensors(k);
		Net& net = net_[size_t(k)];
		size_t i = 0;
		for (int j = 0; j < 7; j++, i += 2) {
			if (!take(t[i], x[0]) || !take(t[i + 1], x[1])) return short_();
			if (j == 6) {
				for (int a = 0; a < 32; a++) net.last[a / 8][a / 2 % 4][a % 2] = x[0][size_t(a)];
				net.lastBias[0] = x[1][0], net.lastBias[1] = x[1][1];
				break;
			}
			Net::Down& d = net.down[j];
			d.in = t[i].shape[2], d.out = t[i].shape[3], d.bias = x[1], d.w.resize(x[0].size());
			float* w = d.w.data();
			for (int r = 0; r < 5; r++)
				for (int p = 0; p < d.out; p += 16)
					for (int c = 0; c < 5 * d.in; c++)
						for (int o = 0; o < 16; o++) *w++ = x[0][size_t((r * 5 * d.in + c) * d.out + p + o)];
		}
		i = 14;
		for (int j = 0; j < 6; j++, i += 2) {
			if (!take(t[i], x[0]) || !take(t[i + 1], x[1])) return short_();
			Net::Up& u = net.up[j];
			u.out = t[i].shape[2], u.in = t[i].shape[3], u.bias = x[1];
			const int wide = std::min(16, u.out);
			for (int py = 0; py < 2; py++)
				for (int px = 0; px < 2; px++) {
					std::vector<float>& v = u.w[py][px];
					v.clear(), v.reserve(size_t((2 + py) * (2 + px) * u.in * u.out));
					for (int r = 0; r < 2 + py; r++)  // the kernel is read backwards: 3 1, or 4 2 0
						for (int p = 0; p < u.out; p += wide)
							for (int c = 0; c < 2 + px; c++)
								for (int in = 0; in < u.in; in++)
									for (int o = 0; o < wide; o++) v.push_back(x[0][size_t((((3 + py - 2 * r) * 5 + 3 + px - 2 * c) * u.out + p + o) * u.in + in)]);
				}
		}
		for (int j = 0; j < 12; j++, i += 4) {
			for (int q = 0; q < 4; q++)
				if (!take(t[i + size_t(q)], x[q])) return short_();
			Net::Norm& m = net.norm[j];
			m.a.resize(x[0].size()), m.b.resize(x[0].size());
			for (size_t c = 0; c < x[0].size(); c++) m.a[c] = x[0][c] / std::sqrt(x[3][c] + kEpsilon), m.b[c] = x[1][c] - x[2][c] * m.a[c];
		}
	}
	uint8_t end[8];
	if (f.at(at, end, 8) != 8 || bytes::le64(end) != h) return wrong("the model is damaged");
	why.clear();
	return true;
}

// ---------------------------------------------------------------- the arithmetic

namespace {

/// A picture of h by w places of c numbers, with a border of zeros the convolutions read.
struct Plane {
	int h = 0, w = 0, c = 0;
	std::vector<float> v;
	void size(int height, int width, int channels) { h = height, w = width, c = channels, v.assign(size_t((h + 6) * (w + 6)) * size_t(c), 0.f); }
	float* at(int y, int x) { return &v[(size_t(y + 3) * size_t(w + 6) + size_t(x + 3)) * size_t(c)]; }
	const float* at(int y, int x) const { return &v[(size_t(y + 3) * size_t(w + 6) + size_t(x + 3)) * size_t(c)]; }
};

/// N places of the output, 16 filters: out[i] += the run of `n` numbers at in + i * is, by the weights.
template <int N> void kernel(const float* in, ptrdiff_t is, const float* w, int n, float* out, ptrdiff_t os) {
	V8 a[N], b[N];
#pragma GCC unroll 8
	for (int i = 0; i < N; i++) a[i] = *reinterpret_cast<const V8*>(out + i * os), b[i] = *reinterpret_cast<const V8*>(out + i * os + 8);
	for (int k = 0; k < n; k++, w += 16) {
		const V8 u = *reinterpret_cast<const V8*>(w), v = *reinterpret_cast<const V8*>(w + 8);
#pragma GCC unroll 8
		for (int i = 0; i < N; i++) {
			const float x = in[i * is + k];
			a[i] += x * u, b[i] += x * v;
		}
	}
#pragma GCC unroll 8
	for (int i = 0; i < N; i++) *reinterpret_cast<V8*>(out + i * os) = a[i], *reinterpret_cast<V8*>(out + i * os + 8) = b[i];
}
/// `count` places in a row.
void run(const float* in, ptrdiff_t is, const float* w, int n, float* out, ptrdiff_t os, int count) {
	constexpr int kRun = 256;
	for (int k = 0; k < n; k += kRun, w += 16 * kRun) {
		const int m = std::min(kRun, n - k);
		const float* p = in + k;
		float* o = out;
		int left = count;
		for (; left >= 6; left -= 6, p += 6 * is, o += 6 * os) kernel<6>(p, is, w, m, o, os);
		switch (left) {
			case 5: kernel<5>(p, is, w, m, o, os); break;
			case 4: kernel<4>(p, is, w, m, o, os); break;
			case 3: kernel<3>(p, is, w, m, o, os); break;
			case 2: kernel<2>(p, is, w, m, o, os); break;
			case 1: kernel<1>(p, is, w, m, o, os); break;
			default: break;
		}
	}
}

/// x = e^x, eight at a time. Right to two units of the last place between -87 and 88.
ALWAYS void exponential(V8& x) {
	const V8 lo = V8{} - 87.f, hi = V8{} + 88.f;
	x = x < lo ? lo : x, x = x > hi ? hi : x;
	const I8 e = __builtin_convertvector(x * 1.44269504088896341f + 127.5f, I8);
	const V8 r = x - (__builtin_convertvector(e, V8) - 127.f) * 0.693147180559945309f;
	const V8 y = 1.f + r * (1.f + r * (0.5f + r * (0.166666667f + r * (0.0416666667f + r * (0.00833333333f + r * (0.00138888889f + r * 0.000198412698f))))));
	const I8 two = e << 23;
	x = y * reinterpret_cast<const V8&>(two);
}
ALWAYS void elu(V8& x) {
	V8 e = x;
	exponential(e);
	x = x > 0.f ? x : e - 1.f;
}

/// ELU, then x * a + b.
void eluNorm(float* x, int n, const float* a, const float* b) {
	for (int i = 0; i + 8 <= n; i += 8) {
		V8& v = *reinterpret_cast<V8*>(x + i);
		V8 t = v;
		elu(t);
		v = t * *reinterpret_cast<const V8*>(a + i) + *reinterpret_cast<const V8*>(b + i);
	}
}
/// to = ELU(from * a + b).
void normElu(const float* from, float* to, int n, const float* a, const float* b) {
	for (int i = 0; i + 8 <= n; i += 8) {
		V8 t = *reinterpret_cast<const V8*>(from + i) * *reinterpret_cast<const V8*>(a + i) + *reinterpret_cast<const V8*>(b + i);
		elu(t);
		*reinterpret_cast<V8*>(to + i) = t;
	}
}

/// Raw in `raw` (its first channels), its norm and its ELU in `rel` (null: the last one, not needed).
bool goDown(const Weights::Net::Down& d, const Weights::Net::Norm& m, const Plane& in, Plane& raw, Plane* rel, const Gate& gate) {
	const int run5 = 5 * d.in;
	for (int y = 0; y < raw.h; y++) {
		if (!gate.pass()) return false;
		for (int x = 0; x < raw.w; x++) std::memcpy(raw.at(y, x), d.bias.data(), size_t(d.out) * 4);
		for (int r = 0; r < 5; r++)
			for (int p = 0; p < d.out; p += 16)
				run(in.at(2 * y + r - 1, -1), 2 * d.in, &d.w[size_t(r * d.out + p) * size_t(run5)], run5, raw.at(y, 0) + p, raw.c, raw.w);
		if (rel) for (int x = 0; x < raw.w; x++) normElu(raw.at(y, x), rel->at(y, x), d.out, m.a.data(), m.b.data());
	}
	return true;
}
/// In the channels of `out` from `first` on.
bool goUp(const Weights::Net::Up& u, const Weights::Net::Norm& m, const Plane& in, Plane& out, int first, const Gate& gate) {
	for (int y = 0; y < out.h; y++) {
		if (!gate.pass()) return false;
		const int py = y & 1;
		for (int x = 0; x < out.w; x++) std::memcpy(out.at(y, x) + first, u.bias.data(), size_t(u.out) * 4);
		for (int r = 0; r < 2 + py; r++)
			for (int px = 0; px < 2; px++) {
				const int n = (2 + px) * u.in;
				for (int p = 0; p < u.out; p += 16)
					run(in.at(y / 2 - 1 + r, -1), u.in, &u.w[py][px][size_t(r * u.out + p) * size_t(n)], n, out.at(y, px) + first + p, 2 * out.c, out.w / 2);
			}
		for (int x = 0; x < out.w; x++) eluNorm(out.at(y, x) + first, u.out, m.a.data(), m.b.data());
	}
	return true;
}
float dot(const float* a, const float* b, int n) {
	V8 s = {}, t = {};
	for (int k = 0; k < n; k += 16) {
		s += *reinterpret_cast<const V8*>(a + k) * *reinterpret_cast<const V8*>(b + k);
		t += *reinterpret_cast<const V8*>(a + k + 8) * *reinterpret_cast<const V8*>(b + k + 8);
	}
	s += t;
	return ((s[0] + s[4]) + (s[1] + s[5])) + ((s[2] + s[6]) + (s[3] + s[7]));
}
/// The last of them: one channel.
bool goUpOne(const Weights::Net::Up& u, const Weights::Net::Norm& m, const Plane& in, Plane& out, const Gate& gate) {
	const V8 a = V8{} + m.a[0], b = V8{} + m.b[0];
	for (int y = 0; y < out.h; y++) {
		if (!gate.pass()) return false;
		const int py = y & 1;
		float* o = out.at(y, 0);
		for (int x = 0; x < out.w; x++) {
			const int px = x & 1, n = (2 + px) * u.in;
			float s = u.bias[0];
			for (int r = 0; r < 2 + py; r++) s += dot(in.at(y / 2 - 1 + r, x / 2 - 1), &u.w[py][px][size_t(r * n)], n);
			o[x] = s;
		}
		for (int x = 0; x < out.w; x += 8) {
			V8& v = *reinterpret_cast<V8*>(o + x);
			V8 t = v;
			elu(t);
			v = t * a + b;
		}
	}
	return true;
}

}  // namespace

struct Runner::Memory {
	Plane in, rel[5], six, merge[5], one;
	std::vector<float> out;
	Memory() {
		in.size(kT, kF, 2);
		for (int j = 0; j < 5; j++) rel[j].size(kT >> (j + 1), kF >> (j + 1), kFilters[j]), merge[j].size(kT >> (j + 1), kF >> (j + 1), 2 * kFilters[j]);
		six.size(kT >> 6, kF >> 6, kFilters[5]), one.size(kT, kF, 1);
		out.resize(size_t(kT) * kF * 2);
	}
};
Runner::Runner() : m_(std::make_unique<Memory>()) {}
Runner::~Runner() = default;
const float* Runner::out() const { return m_->out.data(); }

bool Runner::run(const Weights::Net& net, const float* in, const Gate& gate) {
	Memory& m = *m_;
	for (int y = 0; y < kT; y++) std::memcpy(m.in.at(y, 0), in + size_t(y) * kF * 2, kF * 2 * sizeof(float));
	for (int j = 0; j < 6; j++)
		if (!goDown(net.down[j], net.norm[j], j ? m.rel[j - 1] : m.in, j < 5 ? m.merge[j] : m.six, j < 5 ? &m.rel[j] : nullptr, gate)) return false;
	for (int j = 0; j < 5; j++)
		if (!goUp(net.up[j], net.norm[6 + j], j ? m.merge[5 - j] : m.six, m.merge[4 - j], kFilters[4 - j], gate)) return false;
	if (!goUpOne(net.up[5], net.norm[11], m.merge[0], m.one, gate)) return false;
	float row[2][kF];
	for (int y = 0; y < kT; y++) {
		if (!gate.pass()) return false;
		for (int c = 0; c < 2; c++) {
			float* o = row[c];
			for (int x = 0; x < kF; x++) o[x] = net.lastBias[c];
			for (int i = 0; i < 4; i++)
				for (int j = 0; j < 4; j++) {
					const float w = net.last[i][j][c];
					const float* p = m.one.at(y + 2 * i - 3, 2 * j - 3);
					for (int x = 0; x < kF; x++) o[x] += w * p[x];
				}
			for (int x = 0; x < kF; x += 8) {
				V8& v = *reinterpret_cast<V8*>(o + x);
				V8 t = V8{} - v;
				exponential(t);
				v = 1.f / (1.f + t);
			}
		}
		float* to = &m.out[size_t(y) * kF * 2];
		for (int x = 0; x < kF; x++) to[2 * x] = row[0][x], to[2 * x + 1] = row[1][x];
	}
	return true;
}

}  // namespace stems
}  // namespace confluence
