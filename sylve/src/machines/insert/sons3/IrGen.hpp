#pragma once
// (2026-11-17, lot SONS3, agent effets) The impulse responses of the
// convolution reverb, GENERATED here (no file of anybody's, nothing
// protected): fourteen spaces, each from its own recipe, then the player's
// own WAV / AIFF files from <Documents>\PushRack\IR (the folder is made when
// USER is first asked for, so that he finds where to put them).
//
//   ROOM, CHAMBER, HALL, CHURCH   a shoebox of that size: its early
//            reflections from the image sources (order 2-3, two ears), then a
//            late tail whose echoes grow denser (velvet pulses that become a
//            noise) and decay in three bands, each its own time (the lows
//            longer in a hall, the highs shorter in a church);
//   PLATE    no early reflection, dense at once, bright, the lows shorter;
//   SPRING   two springs a side simulated offline: a delay line with a chain
//            of all-passes in its loop (the dispersion: the "boing");
//   CORRIDOR long and narrow: the flutter between its walls, the far end;
//   GARAGE   low concrete: its ceiling's flutter, bright and long;
//   CAVE     rock faces: strong late echoes at random, a long dark tail;
//   and the impossible ones: BLOOM (the tail swells before it decays),
//   REVERSE (it rises and stops), GATED (dense and flat, then cut), INFINITE
//   (10 to 30 s, as long as the capacity allows), CRYSTAL (the decaying
//   partials of a bell-like body over a quiet tail).
// SIZE scales the space (its walls, its times), DAMP shortens the highs and
// darkens, VARIANT draws another space of the same kind (another seed: the
// walls' proportions, the listener's place, the noise): the generation, not a
// list of presets. Every response is normalized to the same energy (a white
// sound comes out as loud as it went in) and ends with a short fade.
// Allocates, takes tens of milliseconds: never on the audio thread (the
// builder of ConvReverb.hpp runs it on a thread of its own). Pure C++17.
#include "../../../instruments/SampleIO.hpp"  // grain::parseAudio: WAV, AIFF

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace sons3 {

enum Space : uint8_t {
	SP_ROOM, SP_CHAMBER, SP_HALL, SP_CHURCH, SP_PLATE, SP_SPRING, SP_CORRIDOR, SP_GARAGE, SP_CAVE,
	SP_BLOOM, SP_REVERSE, SP_GATED, SP_INFINITE, SP_CRYSTAL, SP_USER, kSpaces
};
constexpr const char* kLabelsSpace[kSpaces] = {"ROOM",   "CHAMBER", "HALL",  "CHURCH",   "PLATE",
                                               "SPRING", "CORRIDOR", "GARAGE", "CAVE",    "BLOOM",
                                               "REVERSE", "GATED",   "INFINITE", "CRYSTAL", "USER"};
constexpr int kVariants = 16;
constexpr const char* kLabelsVariant[kVariants] = {"1", "2", "3", "4", "5", "6", "7", "8",
                                                   "9", "10", "11", "12", "13", "14", "15", "16"};
constexpr float kIrPi = 3.14159265358979f;

/// A 0..1 setting kept in 200 steps: the builder makes a new response only
/// when one of them moved (not on a float's noise).
inline int irQuant(float v) {
	if (!std::isfinite(v))
		v = 0.f;
	v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
	return static_cast<int>(std::lround(v * 200.f));
}

/// What a response is made from.
struct IrSpec {
	int space = SP_HALL;
	int sizeQ = 100, dampQ = 80;  // 0..200
	int variant = 0;
	float sr = 48000.f;
	int cap = 1 << 19;     // samples at most
	std::string userDir;   // "" = <Documents>\PushRack\IR
	float size() const { return sizeQ / 200.f; }
	float damp() const { return dampQ / 200.f; }
	bool operator==(const IrSpec& o) const {
		return space == o.space && sizeQ == o.sizeQ && dampQ == o.dampQ && variant == o.variant && sr == o.sr && cap == o.cap &&
		       userDir == o.userDir;
	}
	bool operator!=(const IrSpec& o) const { return !(*this == o); }
};

struct IrOut {
	std::vector<float> l, r;
	std::string name;
	int length() const { return static_cast<int>(l.size()); }
};

struct IrRng {
	uint32_t s = 1;
	explicit IrRng(uint32_t seed) : s(seed ? seed : 0x1234567u) {}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }  // [0, 1)
	float bi() { return 2.f * uni() - 1.f; }
	float tri() { return uni() + uni() - 1.f; }  // variance 1/6
};

// --- the pieces ------------------------------------------------------------------------------
inline float irOnePoleA(float hz, float sr) {
	float f = std::min(std::max(hz, 1.f), 0.45f * sr);
	return 1.f - std::exp(-2.f * kIrPi * f / sr);
}
inline void irLowpass(std::vector<float>& v, float hz, float sr) {
	if (hz >= 0.45f * sr)
		return;
	float a = irOnePoleA(hz, sr), z = 0.f;
	for (float& x : v)
		x = z += a * (x - z);
}
inline void irHighpass(std::vector<float>& v, float hz, float sr) {
	float a = irOnePoleA(hz, sr), z = 0.f;
	for (float& x : v) {
		z += a * (x - z);
		x -= z;
	}
}
inline void irImpulse(std::vector<float>& v, double at, float g) {
	if (at < 0.0)
		return;
	size_t i = static_cast<size_t>(at);
	float f = static_cast<float>(at - static_cast<double>(i));
	if (i < v.size())
		v[i] += g * (1.f - f);
	if (i + 1 < v.size())
		v[i + 1] += g * f;
}
inline double irEnergy(const std::vector<float>& v) {
	double e = 0.0;
	for (float x : v)
		e += static_cast<double>(x) * x;
	return e;
}
inline void irScale(std::vector<float>& v, float g) {
	for (float& x : v)
		x *= g;
}

/// The late tail: echoes growing denser over `tmix` s, three bands (under 250
/// Hz, 250-2500, over) decaying in their own times, an envelope on top.
enum TailEnv { ENV_DECAY, ENV_BLOOM, ENV_REVERSE, ENV_GATED };
struct Tail {
	float rtLow = 1.f, rtMid = 1.f, rtHigh = 1.f;
	float tmix = 0.05f;
	float start = 0.f;  // s
	int env = ENV_DECAY;
	float envA = 0.f;   // BLOOM: the swell's time; REVERSE: its length; GATED: the gate
};
inline void irTail(std::vector<float>& out, const Tail& t, float sr, IrRng& rng) {
	const float aLow = irOnePoleA(250.f, sr), aHigh = irOnePoleA(2500.f, sr);
	float l1 = 0.f, l2 = 0.f, h1 = 0.f, h2 = 0.f;
	float dL = std::exp(-6.9078f / (std::max(t.rtLow, 0.02f) * sr));
	float dM = std::exp(-6.9078f / (std::max(t.rtMid, 0.02f) * sr));
	float dH = std::exp(-6.9078f / (std::max(t.rtHigh, 0.02f) * sr));
	float gL = 1.f, gM = 1.f, gH = 1.f;
	const size_t n0 = static_cast<size_t>(std::max(0.f, t.start) * sr);
	const float sq6 = std::sqrt(6.f);
	for (size_t n = n0; n < out.size(); n++) {
		float tt = static_cast<float>(n - n0) / sr;
		float p = 1.f;
		if (t.tmix > 0.f && tt < t.tmix) {
			float u = tt / t.tmix;
			p = std::max(0.01f, u * u);
		}
		float v = 0.f;
		if (p >= 1.f || rng.uni() < p)
			v = rng.tri() * sq6 / std::sqrt(p);
		l1 += aLow * (v - l1);
		l2 += aLow * (l1 - l2);
		float low = l2, rest = v - low;
		h1 += aHigh * (rest - h1);
		h2 += aHigh * (h1 - h2);
		float mid = h2, high = rest - mid;
		float y = low * gL + mid * gM + high * gH;
		gL *= dL;
		gM *= dM;
		gH *= dH;
		float e = 1.f;
		switch (t.env) {
			case ENV_BLOOM: {
				float s = 1.f - std::exp(-tt / std::max(t.envA, 0.01f));
				e = s * s;
				break;
			}
			case ENV_REVERSE: {
				float u = tt / std::max(t.envA, 0.01f);
				e = u < 1.f ? u * u * std::sqrt(u) : 0.f;
				break;
			}
			case ENV_GATED: e = tt < t.envA ? 1.f : std::exp(-(tt - t.envA) / 0.012f); break;
			default: break;
		}
		out[n] += y * e;
	}
}

/// The early reflections of a shoebox `dims` (m): its image sources up to
/// `order`, `refl` a wall's reflection, two ears 18 cm apart.
inline void irEarly(IrOut& o, const float dims[3], float refl, int order, float sr, IrRng& rng) {
	float src[3], lis[3];
	for (int a = 0; a < 3; a++) {
		src[a] = dims[a] * (0.25f + 0.15f * rng.uni());
		lis[a] = dims[a] * (0.6f + 0.15f * rng.uni());
	}
	for (int i = -order; i <= order; i++)
		for (int j = -order; j <= order; j++)
			for (int k = -order; k <= order; k++) {
				int m = std::abs(i) + std::abs(j) + std::abs(k);
				if (m == 0 || m > order)
					continue;
				const int idx[3] = {i, j, k};
				float img[3];
				for (int a = 0; a < 3; a++) {
					int q = idx[a];
					img[a] = q % 2 == 0 ? q * dims[a] + src[a] : (q + 1) * dims[a] - src[a];
				}
				float g = std::pow(refl, static_cast<float>(m)) * (0.8f + 0.4f * rng.uni());
				for (int ear = 0; ear < 2; ear++) {
					float ex = lis[0] + (ear ? 0.09f : -0.09f);
					float dx = img[0] - ex, dy = img[1] - lis[1], dz = img[2] - lis[2];
					float d = std::sqrt(dx * dx + dy * dy + dz * dz);
					irImpulse(ear ? o.r : o.l, static_cast<double>(d / 343.f * sr), g / std::max(d, 1.f));
				}
			}
}

/// A flutter echo between two walls `gap` m apart (the corridor, the garage).
inline void irFlutter(IrOut& o, float gap, float refl, float start, float sr, IrRng& rng) {
	float period = 2.f * gap / 343.f;
	float g = 1.f;
	for (int n = 1; n < 400 && g > 1e-3f; n++) {
		double at = (start + n * period) * sr;
		irImpulse(o.l, at + rng.bi() * 0.3, g);
		irImpulse(o.r, at + 0.00025 * sr + rng.bi() * 0.3, g * (0.9f + 0.1f * rng.uni()));
		g *= refl;
	}
}

/// `a` (unit energy) and `b` (unit energy) in the proportion `fa` of energy.
inline void irBlend(IrOut& a, IrOut& b, float fa) {
	double ea = irEnergy(a.l) + irEnergy(a.r), eb = irEnergy(b.l) + irEnergy(b.r);
	float ga = ea > 0.0 ? static_cast<float>(std::sqrt(fa / ea)) : 0.f;
	float gb = eb > 0.0 ? static_cast<float>(std::sqrt((1.f - fa) / eb)) : 0.f;
	for (size_t n = 0; n < a.l.size(); n++) {
		a.l[n] = a.l[n] * ga + b.l[n] * gb;
		a.r[n] = a.r[n] * ga + b.r[n] * gb;
	}
}
/// Unit energy (a white sound as loud out as in), a fade over the end.
inline void irFinish(IrOut& o, float fadeFrac) {
	size_t len = o.l.size();
	size_t f = static_cast<size_t>(fadeFrac * static_cast<float>(len));
	for (size_t n = 0; n < f; n++) {
		float g = 0.5f + 0.5f * std::cos(kIrPi * static_cast<float>(n + 1) / static_cast<float>(f + 1));
		o.l[len - f + n] *= g;
		o.r[len - f + n] *= g;
	}
	double e = 0.5 * (irEnergy(o.l) + irEnergy(o.r));
	if (e > 1e-20) {
		float g = static_cast<float>(1.0 / std::sqrt(e));
		irScale(o.l, g);
		irScale(o.r, g);
	}
}

// --- the spring ---------------------------------------------------------------------------------
inline void irSpring(IrOut& o, float size, float damp, float sr, IrRng& rng) {
	float rt = 1.2f * std::pow(4.f, size);
	for (int side = 0; side < 2; side++) {
		std::vector<float>& out = side ? o.r : o.l;
		for (int sp = 0; sp < 2; sp++) {
			float dsec = (sp ? 0.043f : 0.031f) * (0.7f + 0.6f * size) * (0.92f + 0.16f * rng.uni());
			int d = std::max(8, static_cast<int>(dsec * sr));
			std::vector<float> line(static_cast<size_t>(d), 0.f);
			constexpr int kAp = 24;
			float apS[kAp] = {};
			float a = 0.55f + 0.1f * rng.uni();
			float g = std::pow(10.f, -3.f * dsec / rt);
			float lpA = irOnePoleA(4500.f * (1.f - 0.65f * damp), sr), lpZ = 0.f;
			int w = 0;
			float last = 0.f;
			for (size_t n = 0; n < out.size(); n++) {
				lpZ += lpA * (last - lpZ);
				float x = (n == 0 ? 1.f : 0.f) + g * lpZ;
				for (int k = 0; k < kAp; k++) {
					float y = a * x + apS[k];
					apS[k] = x - a * y;
					x = y;
				}
				float y = line[static_cast<size_t>(w)];
				line[static_cast<size_t>(w)] = x;
				w = w + 1 >= d ? 0 : w + 1;
				last = y;
				out[n] += y * (sp ? 0.8f : 1.f);
			}
		}
	}
	irHighpass(o.l, 120.f, sr);
	irHighpass(o.r, 120.f, sr);
}

// --- the bell-like body ---------------------------------------------------------------------------
inline void irCrystal(IrOut& o, float size, float damp, float sr, IrRng& rng) {
	constexpr float kRatios[10] = {1.f, 2.f, 2.76f, 3.f, 4.07f, 5.4f, 6.27f, 8.2f, 9.9f, 11.8f};
	float f0 = 180.f * std::pow(2.f, 2.f * rng.uni());
	float tau0 = 0.5f + 4.5f * size;
	for (int m = 0; m < 40; m++) {
		float f = f0 * kRatios[m % 10] * (1.f + 0.04f * rng.bi()) * (m >= 10 ? (1.f + 0.5f * static_cast<float>(m / 10)) : 1.f);
		if (f > 0.4f * sr)
			continue;
		float amp = (0.3f + 0.7f * rng.uni()) / std::sqrt(1.f + m);
		float tau = tau0 * (0.4f + 0.6f * rng.uni()) / (1.f + damp * f / 2000.f);
		for (int side = 0; side < 2; side++) {
			std::vector<float>& out = side ? o.r : o.l;
			float fs = f * (1.f + 0.002f * rng.bi());
			float w = 2.f * kIrPi * fs / sr, ph = 2.f * kIrPi * rng.uni();
			float cr = std::cos(w), ci = std::sin(w);
			float zr = std::cos(ph), zi = std::sin(ph);
			float dec = std::exp(-1.f / (tau * sr)), g = amp;
			size_t att = static_cast<size_t>(0.002f * sr);
			for (size_t n = 0; n < out.size() && g > 1e-5f; n++) {
				float e = n < att ? static_cast<float>(n) / static_cast<float>(att) : 1.f;
				out[n] += g * e * zi;
				float nr = zr * cr - zi * ci;
				zi = zr * ci + zi * cr;
				zr = nr;
				g *= dec;
				if ((n & 4095) == 4095) {  // keep the rotation on the unit circle
					float k = 1.f / std::sqrt(zr * zr + zi * zi);
					zr *= k;
					zi *= k;
				}
			}
		}
	}
}

// --- the player's files ----------------------------------------------------------------------------
/// <Documents>\PushRack\IR (the profile's Documents; a OneDrive Documents
/// when that is where it is), "" when there is no profile.
inline std::filesystem::path irEnvPath(const char* name) {
#ifdef _WIN32
	std::wstring w;
	for (const char* c = name; *c; c++)
		w += static_cast<wchar_t>(*c);
	const wchar_t* v = _wgetenv(w.c_str());
	return v && *v ? std::filesystem::path(std::wstring(v)) : std::filesystem::path();
#else
	const char* v = std::getenv(name);
	return v && *v ? std::filesystem::u8path(v) : std::filesystem::path();
#endif
}
inline std::filesystem::path irUserFolder() {
	namespace fs = std::filesystem;
	std::error_code ec;
	fs::path od = irEnvPath("OneDrive");
	if (!od.empty() && fs::is_directory(od / "Documents" / "PushRack", ec))
		return od / "Documents" / "PushRack" / "IR";
	fs::path home = irEnvPath("USERPROFILE");
	if (home.empty())
		home = irEnvPath("HOME");
	if (home.empty())
		return fs::path();
	return home / "Documents" / "PushRack" / "IR";
}
/// The sound files of `dir`, by name (the folder made if absent).
inline std::vector<std::filesystem::path> irUserFiles(const std::filesystem::path& dir) {
	namespace fs = std::filesystem;
	std::vector<fs::path> files;
	if (dir.empty())
		return files;
	std::error_code ec;
	fs::create_directories(dir, ec);
	for (fs::directory_iterator d(dir, ec), end; !ec && d != end; d.increment(ec)) {
		if (!d->is_regular_file(ec))
			continue;
		std::string e = d->path().extension().u8string();
		for (char& c : e)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		if (e == ".wav" || e == ".aif" || e == ".aiff" || e == ".aifc")
			files.push_back(d->path());
	}
	std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) {
		std::string x = a.filename().u8string(), y = b.filename().u8string();
		for (char& c : x)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		for (char& c : y)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		return x < y;
	});
	return files;
}
/// The file VARIANT (modulo their number), resampled to the rate, stretched
/// by SIZE (0.5x .. 2x, 50 % = as recorded), shortened by DAMP. False: none.
inline bool irFromFile(const IrSpec& spec, IrOut& o) {
	namespace fs = std::filesystem;
	fs::path dir = spec.userDir.empty() ? irUserFolder() : fs::u8path(spec.userDir);
	std::vector<fs::path> files = irUserFiles(dir);
	if (files.empty())
		return false;
	const fs::path& f = files[static_cast<size_t>(spec.variant) % files.size()];
	std::ifstream in(f, std::ios::binary);
	if (!in)
		return false;
	std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	grain::Sample s;
	float stretch = std::pow(2.f, 2.f * (spec.size() - 0.5f));
	float maxSec = static_cast<float>(spec.cap) / spec.sr / stretch + 0.5f;
	if (!grain::parseAudio(bytes, s, maxSec) || s.frames < 2)
		return false;
	double ratio = static_cast<double>(s.rate) / spec.sr / stretch;  // file frames a sample
	int len = static_cast<int>(std::min<double>(spec.cap, (s.frames - 1) / ratio));
	if (len < 16)
		return false;
	o.l.assign(static_cast<size_t>(len), 0.f);
	o.r.assign(static_cast<size_t>(len), 0.f);
	auto at = [&](int i, int c) {
		i = i < 0 ? 0 : (i >= s.frames ? s.frames - 1 : i);
		return s.data[static_cast<size_t>(i) * 2 + c];
	};
	for (int n = 0; n < len; n++) {
		double p = n * ratio;
		int i = static_cast<int>(p);
		float t = static_cast<float>(p - i);
		for (int c = 0; c < 2; c++) {
			float y0 = at(i - 1, c), y1 = at(i, c), y2 = at(i + 1, c), y3 = at(i + 2, c);
			float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
			(c ? o.r : o.l)[static_cast<size_t>(n)] = ((c3 * t + c2) * t + c1) * t + y1;
		}
	}
	float damp = spec.damp();
	if (damp > 0.01f) {
		float tau = 0.3f * std::pow(1.f / damp, 1.5f);
		float d = std::exp(-1.f / (tau * spec.sr)), g = 1.f;
		for (int n = 0; n < len; n++) {
			o.l[static_cast<size_t>(n)] *= g;
			o.r[static_cast<size_t>(n)] *= g;
			g *= d;
		}
		irLowpass(o.l, 18000.f * std::pow(0.25f, damp), spec.sr);
		irLowpass(o.r, 18000.f * std::pow(0.25f, damp), spec.sr);
	}
	o.name = "USER " + f.stem().u8string();
	irFinish(o, 0.03f);
	return true;
}

// --- the recipes ----------------------------------------------------------------------------------
struct Recipe {
	float rtLo, rtHi;         // the mid band's time at SIZE 0 and 1 (s)
	float lowMul, highMul;    // the lows', the highs' times against the mid's
	float tmix;               // the echoes' growth (s)
	float dims[3];            // the room at SIZE 0.5 (m); 0 = no early reflections
	float refl;               // a wall
	int order;                // of the image sources
	float erFrac;             // the early reflections' share of the energy
	float hiCut, lowCut;      // over the whole (Hz; 0 = none)
};
//                                rtLo  rtHi  low   high  tmix   dims                  refl  ord  er     hiCut   lowCut
constexpr Recipe kRecipes[kSpaces] = {
	{0.25f, 0.9f, 1.1f, 0.7f, 0.02f, {4.2f, 3.4f, 2.7f}, 0.75f, 3, 0.35f, 0.f, 0.f},          // ROOM
	{0.8f, 2.2f, 1.15f, 0.75f, 0.04f, {7.f, 5.5f, 3.6f}, 0.8f, 2, 0.25f, 0.f, 0.f},           // CHAMBER
	{1.5f, 4.5f, 1.3f, 0.6f, 0.08f, {28.f, 18.f, 12.f}, 0.8f, 2, 0.18f, 0.f, 0.f},            // HALL
	{3.f, 9.f, 1.35f, 0.45f, 0.15f, {45.f, 20.f, 22.f}, 0.85f, 2, 0.15f, 7000.f, 0.f},        // CHURCH
	{1.f, 5.f, 0.65f, 0.9f, 0.004f, {0.f, 0.f, 0.f}, 0.f, 0, 0.f, 0.f, 120.f},                // PLATE
	{1.2f, 4.8f, 1.f, 1.f, 0.f, {0.f, 0.f, 0.f}, 0.f, 0, 0.f, 0.f, 0.f},                      // SPRING (its own)
	{1.f, 3.2f, 1.2f, 0.6f, 0.06f, {30.f, 2.2f, 2.8f}, 0.85f, 3, 0.4f, 0.f, 0.f},             // CORRIDOR
	{1.4f, 3.5f, 1.f, 0.85f, 0.05f, {16.f, 13.f, 2.6f}, 0.9f, 3, 0.3f, 0.f, 0.f},             // GARAGE
	{3.f, 10.f, 1.4f, 0.35f, 0.25f, {0.f, 0.f, 0.f}, 0.f, 0, 0.35f, 5000.f, 0.f},             // CAVE (its echoes)
	{2.5f, 9.f, 1.2f, 0.7f, 0.05f, {0.f, 0.f, 0.f}, 0.f, 0, 0.f, 0.f, 0.f},                   // BLOOM
	{100.f, 100.f, 1.f, 0.6f, 0.01f, {0.f, 0.f, 0.f}, 0.f, 0, 0.f, 0.f, 80.f},                // REVERSE
	{100.f, 100.f, 1.f, 0.8f, 0.008f, {8.f, 6.f, 4.f}, 0.8f, 2, 0.15f, 0.f, 0.f},             // GATED
	{10.f, 30.f, 1.1f, 0.75f, 0.12f, {0.f, 0.f, 0.f}, 0.f, 0, 0.f, 0.f, 40.f},                // INFINITE
	{1.5f, 1.5f, 1.f, 0.6f, 0.03f, {0.f, 0.f, 0.f}, 0.f, 0, 0.75f, 0.f, 0.f},                 // CRYSTAL (its body)
	{1.5f, 4.5f, 1.3f, 0.6f, 0.08f, {28.f, 18.f, 12.f}, 0.8f, 2, 0.18f, 0.f, 0.f},            // USER (without a file: a hall)
};

/// (SONS3, measured) Each space's level, so that all of them come out as
/// loud as the HALL on a mix of drums and chords (tests/test_sons3_effets.cpp:
/// at unit energy the dark long ones were up to 11 dB louder on a kick, the
/// bright short ones 6 dB softer), the HALL 5.6 dB under unit energy: the
/// insert CONV REV at 100 % as loud as the dry sound.
constexpr float kSpaceTrimDb[kSpaces] = {-6.2f, -5.4f, -5.6f, -8.9f, -0.6f, -2.7f, -4.6f, -4.1f,
                                         -11.6f, -10.2f, 0.1f, -2.6f, -3.5f, 2.f, -5.6f};
inline void irTrim(IrOut& o, int sp) {
	float g = std::pow(10.f, kSpaceTrimDb[sp < 0 || sp >= kSpaces ? SP_HALL : sp] / 20.f);
	irScale(o.l, g);
	irScale(o.r, g);
}

/// The response `spec` asks for, at the level of its space (kSpaceTrimDb). Allocates (a few MB).
inline void irGenerate(const IrSpec& spec, IrOut& o) {
	const float sr = spec.sr > 1000.f ? spec.sr : 48000.f;
	int sp = spec.space < 0 || spec.space >= kSpaces ? SP_HALL : spec.space;
	if (sp == SP_USER) {
		if (irFromFile(spec, o)) {
			irTrim(o, SP_USER);
			return;
		}
		// No file: the hall of the USER recipe, named so.
	}
	const float size = spec.size(), damp = spec.damp();
	IrRng rng(0x9E3779B9u * static_cast<uint32_t>(sp + 1) ^ (static_cast<uint32_t>(spec.variant) + 1u) * 0x85EBCA6Bu);
	for (int i = 0; i < 8; i++)
		rng.next();
	const Recipe& rc = kRecipes[sp];
	float vary = 0.9f + 0.2f * rng.uni();
	float rtMid = rc.rtLo * std::pow(rc.rtHi / rc.rtLo, size) * vary * (1.f - 0.3f * damp);
	Tail t;
	t.rtMid = rtMid;
	t.rtLow = rtMid * rc.lowMul;
	t.rtHigh = rtMid * rc.highMul * (1.f - 0.85f * damp);
	t.tmix = rc.tmix * (0.6f + 0.8f * size);
	float dims[3];
	float scale = 0.6f + 0.8f * size;
	for (int a = 0; a < 3; a++)
		dims[a] = rc.dims[a] * scale * (0.85f + 0.3f * rng.uni());
	float erTime = rc.dims[0] > 0.f ? 2.2f * std::sqrt(dims[0] * dims[0] + dims[1] * dims[1] + dims[2] * dims[2]) / 343.f : 0.f;
	// The length: the longest band down 60 dB, or the envelope's end.
	float seconds = std::max(t.rtLow, std::max(t.rtMid, t.rtHigh)) + erTime + 0.05f;
	if (sp == SP_BLOOM) {
		t.env = ENV_BLOOM;
		t.envA = 0.2f + 1.2f * size;
		seconds = rtMid * 1.1f + t.envA;
	}
	else if (sp == SP_REVERSE) {
		t.env = ENV_REVERSE;
		t.envA = 0.35f + 1.85f * size;
		seconds = t.envA + 0.01f;
	}
	else if (sp == SP_GATED) {
		t.env = ENV_GATED;
		t.envA = 0.12f + 0.48f * size;
		seconds = t.envA + 0.09f;
	}
	else if (sp == SP_SPRING) {
		seconds = 1.2f * std::pow(4.f, size) + 0.1f;
	}
	else if (sp == SP_CRYSTAL) {
		seconds = (0.5f + 4.5f * size) * 1.6f + 0.1f;
	}
	int len = static_cast<int>(std::min<double>(spec.cap, std::max(0.05, static_cast<double>(seconds)) * sr));
	o.l.assign(static_cast<size_t>(len), 0.f);
	o.r.assign(static_cast<size_t>(len), 0.f);
	o.name = kLabelsSpace[sp];
	IrOut late;
	late.l.assign(static_cast<size_t>(len), 0.f);
	late.r.assign(static_cast<size_t>(len), 0.f);

	if (sp == SP_SPRING)
		irSpring(o, size, damp, sr, rng);
	else if (sp == SP_CRYSTAL) {
		irCrystal(o, size, damp, sr, rng);
		Tail q;
		q.rtLow = q.rtMid = 1.5f;
		q.rtHigh = 0.8f * (1.f - 0.7f * damp);
		q.tmix = 0.03f;
		IrRng r2(rng.next() ^ 0x5A5A5A5Au);
		irTail(late.l, q, sr, rng);
		irTail(late.r, q, sr, r2);
		irBlend(o, late, rc.erFrac);
	}
	else {
		// The early part: the walls' reflections, a corridor's or a garage's
		// flutter, a cave's echoes.
		IrOut early;
		early.l.assign(static_cast<size_t>(len), 0.f);
		early.r.assign(static_cast<size_t>(len), 0.f);
		if (rc.dims[0] > 0.f)
			irEarly(early, dims, rc.refl, rc.order, sr, rng);
		if (sp == SP_CORRIDOR)
			irFlutter(early, dims[1], 0.86f, 0.004f, sr, rng);
		if (sp == SP_GARAGE)
			irFlutter(early, dims[2], 0.82f, 0.003f, sr, rng);
		if (sp == SP_CAVE) {
			int count = 14 + static_cast<int>(rng.uni() * 10.f);
			for (int e = 0; e < count; e++) {
				float te = (0.03f + 0.7f * std::pow(rng.uni(), 1.5f)) * scale;
				float g = 0.6f * std::exp(-te / 0.5f) * (0.5f + 0.5f * rng.uni());
				float blen = 0.006f + 0.02f * rng.uni();
				float off = 0.003f * rng.bi();
				for (int side = 0; side < 2; side++) {
					std::vector<float>& v = side ? early.r : early.l;
					size_t a0 = static_cast<size_t>((te + (side ? off : 0.f)) * sr);
					size_t bl = static_cast<size_t>(blen * sr);
					float z = 0.f, za = irOnePoleA(2000.f, sr);
					for (size_t n = 0; n < bl && a0 + n < v.size(); n++) {
						z += za * (rng.bi() - z);
						v[a0 + n] += g * z * std::exp(-static_cast<float>(n) / (0.3f * static_cast<float>(bl)));
					}
				}
			}
		}
		if (rc.erFrac > 0.f) {
			irLowpass(early.l, 9000.f * (1.f - 0.5f * damp), sr);
			irLowpass(early.r, 9000.f * (1.f - 0.5f * damp), sr);
		}
		// The late part, starting with the first reflections.
		t.start = rc.dims[0] > 0.f ? 0.4f * erTime / 2.2f : 0.f;
		IrRng rr(rng.next() ^ 0xA5A5A5A5u);
		irTail(late.l, t, sr, rng);
		irTail(late.r, t, sr, rr);
		if (rc.erFrac > 0.f && irEnergy(early.l) + irEnergy(early.r) > 0.0) {
			irBlend(early, late, rc.erFrac);
			o.l.swap(early.l);
			o.r.swap(early.r);
		}
		else {
			o.l.swap(late.l);
			o.r.swap(late.r);
		}
	}
	float hiCut = rc.hiCut > 0.f ? rc.hiCut : 18000.f;
	hiCut *= std::pow(0.3f, damp);
	irLowpass(o.l, hiCut, sr);
	irLowpass(o.r, hiCut, sr);
	if (rc.lowCut > 0.f) {
		irHighpass(o.l, rc.lowCut, sr);
		irHighpass(o.r, rc.lowCut, sr);
	}
	irFinish(o, sp == SP_REVERSE ? 0.01f : (sp == SP_INFINITE || sp == SP_GATED ? 0.15f : 0.05f));
	irTrim(o, sp);
	// (FIX2, re-analysis: DAMP at its end +4.7 dB, at 0 -2.5 dB, the same on drums
	// and chords: a darker response of the same energy lands where the music is)
	// What DAMP adds taken back (its default 0.4: 0 dB).
	{
		float dampDb = damp < 0.4f ? 2.5f * (0.4f - damp) / 0.4f : -4.8f * (damp - 0.4f) / 0.6f;
		float g = std::pow(10.f, dampDb / 20.f);
		irScale(o.l, g);
		irScale(o.r, g);
	}
	if (spec.space == SP_USER)
		o.name = "USER: NO FILE";
}

}  // namespace sons3
