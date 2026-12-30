// Wave 2.2: the wave memory. Free of <rack.hpp>.
//
// Sources, quoted in the comments by their short name (the documents are in
// ref/, listed in ref/SOURCES.md):
//   [OM]  PPG, "Wave 2.2 Bedienungsanleitung" (owner's manual, V3 with the V6
//         appendices; ref/wave22getxt.pdf, text in ref/wave22getxt.txt; the
//         page numbers are the printed ones).
//   [SM22] PPG, "Wave 2.2 Service Manual" (ref/wave22_service_manual.pdf; PDF
//         pages counted from 1).
//   [SM23] PPG, "Wave 2.3 Service Manual" (ref/w23_serv.pdf; PDF pages counted
//         from 1): the only place where the oscillator board is drawn (PROZ 83,
//         sheets dated 27.01.84).
//   [Seib] H. Seib, "PPG Wave ROM Waveforms and Wavetables", 2005, introduction
//         (ref/seib_PPGWTbl_intro.txt), and his page "Transient Sounds", 2023
//         (ref/seib_blog_p308.txt).
//   [Maddox] P. Maddox, "Wave 2.2" (ref/synthnet_wave22.txt).
//   [GS]  Gearspace, "PPG Wave doesn't interpolate between single-cycles?"
//         (ref/gearspace_interp.txt): second-hand, used only where it agrees
//         with the others.
// Whatever comes from no document is marked "(est.)".
//
// What the machine holds [OM p.6, p.18-19; Seib]:
//   - a wave is 128 words of 8 bits, one period;
//   - a wavetable is 64 waves. Positions 0 to 59 are a course through chosen
//     waveforms; positions 60 to 63 are the same in every table: triangle,
//     pulse, square, sawtooth;
//   - the working memory holds the table that was called and, above it, the
//     "upper wavetable", 64 more waves that stay whatever table is called:
//     128 waves, 16 K bytes.
// What the ROM holds [Seib; Maddox; GS]: about 250 waveforms, stored as half
// periods, and for each table which of them sit at which positions; "most of
// the wavetables' contents are interpolated between 2 of the waveforms" when
// the table is loaded, and two tables (pulse width, sync) are "entirely
// calculated". That interpolation is done once, into the memory: what is
// played is one of the 64 waves, never a mixture.
//
// THE TABLES BELOW ARE NOT THOSE OF THE PPG. Its waveforms are ROM content and
// are not in this repository. These sixteen tables and the upper table were
// written for this module, in the same format and made the same way: a few
// key waves per table, each a half period of 64 bytes computed here from a
// list of harmonics, and the positions between two key waves filled by
// interpolation. The owner of a machine can load a table of their own
// (loadRaw, loadWav below).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace wave22 {

static constexpr double kPi = 3.14159265358979323846;
static constexpr int kWaveLength = 128;  // [OM p.6]
static constexpr int kHalfLength = 64;   // [Maddox]: half cycles in the ROM
static constexpr int kTableWaves = 64;   // [OM p.18]
static constexpr int kSweepWaves = 60;   // positions 0..59 [OM p.19]
static constexpr int kRamWaves = 128;    // the table and the upper table
static constexpr int kOwnTables = 16;
static constexpr int kUserTable = kOwnTables;  // WAVETABLE 16: the owner's file
static constexpr int kTables = kOwnTables + 1;

typedef uint8_t Wave[kWaveLength];
typedef Wave Table[kTableWaves];

/** A half period becomes a period: the second half is the first one read
backwards and turned upside down. [Maddox] and [GS] say "half-cycle" and
"mirrored" without giving the rule; this one is that of the Waldorf MicroWave,
which took the format over (est.). With bytes, upside down is 255 - x, so
every wave has the same mean and changing wave moves no DC. A wave made this
way is odd about its middle: any set of harmonic levels fits, their phases are
fixed. */
inline void mirror(const uint8_t* half, uint8_t* wave) {
	for (int n = 0; n < kHalfLength; n++) {
		wave[n] = half[n];
		wave[kWaveLength - 1 - n] = (uint8_t) (255 - half[n]);
	}
}

/** Positions 60 to 63 of every table [OM p.19]. The width of the pulse is not
printed: a quarter (est.). Its low level is set so that its mean is that of
the other waves: going to it and from it moves no DC (est.). */
inline void standardWaves(Table table) {
	for (int n = 0; n < kWaveLength; n++) {
		float phase = (n + 0.5f) / kWaveLength;
		float tri = phase < 0.25f ? 4.f * phase : (phase < 0.75f ? 2.f - 4.f * phase : 4.f * phase - 4.f);
		table[60][n] = (uint8_t) std::floor(128.f + 127.f * tri);
		table[61][n] = n < 32 ? 255 : 86;
		table[62][n] = n < 64 ? 255 : 0;
		table[63][n] = (uint8_t) (2 * n);
	}
}

/** The machine's way of filling a table: the key waves at their positions,
and between two of them a straight line, byte by byte ([Seib]: "interpolated
between 2 of the waveforms"; the rounding is not documented: truncation, est.).
Before the first key wave and after the last one, that wave is repeated.
`positions` rise and are below 60. */
inline void fillTable(Table table, const std::vector<int>& positions, const std::vector<std::vector<uint8_t>>& waves) {
	int keys = (int) positions.size();
	for (int p = 0; p < kSweepWaves; p++) {
		int k = 0;
		while (k + 1 < keys && positions[k + 1] <= p)
			k++;
		const uint8_t* a = waves[k].data();
		if (p <= positions[k] || k + 1 >= keys) {
			std::memcpy(table[p], a, kWaveLength);
			continue;
		}
		const uint8_t* b = waves[k + 1].data();
		int num = p - positions[k], den = positions[k + 1] - positions[k];
		for (int n = 0; n < kWaveLength; n++)
			table[p][n] = (uint8_t) (a[n] + ((int) b[n] - (int) a[n]) * num / den);
	}
	standardWaves(table);
}

// ---------------------------------------------------------------------------
// The tables written for this module
// ---------------------------------------------------------------------------

/** A half period from the levels of harmonics 1 to 63 (a[0] is not used),
scaled to the whole eight bits, as bytes. */
inline std::vector<uint8_t> waveFromHarmonics(const float* a) {
	double h[kHalfLength];
	double peak = 1e-9;
	for (int n = 0; n < kHalfLength; n++) {
		double x = 0.0, t = 2.0 * kPi * (n + 0.5) / kWaveLength;
		for (int k = 1; k < kHalfLength; k++)
			if (a[k] != 0.f)
				x += a[k] * std::sin(k * t);
		h[n] = x;
		peak = std::max(peak, std::fabs(x));
	}
	uint8_t half[kHalfLength];
	for (int n = 0; n < kHalfLength; n++)
		half[n] = (uint8_t) std::min(255.0, std::max(0.0, std::floor(128.0 + 127.0 * h[n] / peak)));
	std::vector<uint8_t> wave(kWaveLength);
	mirror(half, wave.data());
	return wave;
}

inline float bump(float k, float centre, float width) {
	float d = (k - centre) / width;
	return std::exp(-d * d);
}

static const char* const kTableNames[kTables] = {
	"Reso Sweep", "Sine to Saw", "Drawbars", "Vowels", "Choir", "Bell", "Glass", "Pulse Width",
	"Sync", "Hollow", "Phaser Strings", "Alternator", "Sub Bass", "Grit", "Ladder", "Wild", "User file",
};

/** Levels of the harmonics of table `table` at `t`, 0 at position 0 and 1 at
position 59, or at key wave number `key` for the tables that are a list. */
inline void ownSpectrum(int table, float t, int key, float* a) {
	std::fill(a, a + kHalfLength, 0.f);
	switch (table) {
		case 0: {
			// A sawtooth behind a low-pass filter with a resonance, opened.
			float c = 1.f + 30.f * t;
			for (int k = 1; k < 64; k++)
				a[k] = (1.f + 3.f * bump((float) k, c, 1.2f)) / (k * std::sqrt(1.f + std::pow(k / c, 8.f)));
			break;
		}
		case 1: {
			// From the sine to the sawtooth: the filter without resonance.
			float c = 0.6f + 62.f * std::pow(t, 1.5f);
			for (int k = 1; k < 64; k++)
				a[k] = 1.f / (k * (1.f + std::pow(k / c, 6.f)));
			break;
		}
		case 2: {
			// Nine registrations of nine drawbars.
			static const int bar[9] = {1, 3, 2, 4, 6, 8, 10, 12, 16};
			static const int reg[9][9] = {{8, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 8, 0, 0, 0, 0, 0, 0, 0}, {8, 8, 8, 0, 0, 0, 0, 0, 0},
				{8, 8, 8, 8, 0, 0, 0, 0, 0}, {8, 6, 8, 8, 4, 0, 0, 0, 0}, {6, 4, 8, 8, 6, 5, 0, 0, 0}, {4, 2, 8, 6, 6, 6, 4, 2, 0},
				{2, 0, 6, 6, 6, 8, 6, 6, 4}, {0, 0, 4, 4, 6, 8, 8, 8, 8}};
			for (int i = 0; i < 9; i++)
				a[bar[i]] = reg[key % 9][i] / 8.f;
			break;
		}
		case 3:
		case 4: {
			// Three formants over a buzz: u, o, a, e, i (3), or a softer
			// source with higher formants (4).
			static const float vowel[2][6][3] = {
				{{3.f, 6.4f, 23.f}, {4.1f, 7.3f, 25.7f}, {7.3f, 10.5f, 26.f}, {3.6f, 14.5f, 24.5f}, {2.3f, 16.f, 23.6f}, {2.3f, 19.f, 30.f}},
				{{4.f, 9.f, 28.f}, {5.f, 12.f, 31.f}, {7.f, 15.f, 34.f}, {9.f, 19.f, 38.f}, {6.f, 24.f, 42.f}, {4.f, 30.f, 46.f}}};
			const float* f = vowel[table - 3][key % 6];
			float tilt = table == 3 ? 0.7f : 1.3f;
			for (int k = 1; k < 64; k++)
				a[k] = (0.04f + bump((float) k, f[0], 1.2f) + 0.7f * bump((float) k, f[1], 1.7f) + 0.5f * bump((float) k, f[2], 3.f))
					/ std::pow((float) k, tilt) * ((k & 1) ? 1.f : -1.f);
			break;
		}
		case 5: {
			// The partials of a bell on the nearest harmonics: hum and prime
			// alone at 0, the whole strike at 59.
			static const int partial[10] = {2, 4, 5, 6, 8, 10, 12, 16, 21, 27};
			for (int i = 0; i < 10; i++)
				a[partial[i]] = (i < 2 ? 1.f : std::pow(t, 0.5f + 0.35f * i)) * (i == 1 ? 1.f : 0.8f) * ((i & 1) ? -1.f : 1.f);
			break;
		}
		case 6: {
			// A few far apart harmonics, each one coming forward in turn.
			static const int partial[8] = {1, 7, 11, 15, 19, 25, 31, 41};
			for (int i = 0; i < 8; i++)
				a[partial[i]] = (i == 0 ? 0.5f : 0.1f) + 0.5f + 0.5f * (float) std::cos(2.0 * kPi * (3.0 * t - i / 8.0));
			break;
		}
		case 9: {
			// Odd harmonics only: nearly a sine, a reed, a square.
			float e = 3.f - 2.f * t;
			for (int k = 1; k < 64; k += 2)
				a[k] = (1.f + 2.f * bump((float) k, 5.f + 4.f * t, 1.5f) * (1.f - std::fabs(2.f * t - 1.f))) / std::pow((float) k, e);
			break;
		}
		case 10: {
			// A sawtooth through a comb that moves.
			float theta = (float) kPi * (0.15f + 1.75f * t);
			for (int k = 1; k < 64; k++)
				a[k] = (0.55f + 0.45f * std::cos(k * theta)) / k;
			break;
		}
		case 11: {
			// The fundamental and one harmonic, high then low in turn.
			static const int h[15] = {2, 17, 3, 23, 5, 29, 7, 13, 4, 19, 6, 31, 9, 11, 21};
			a[1] = 0.6f;
			a[h[key % 15]] = 1.f;
			break;
		}
		case 12: {
			// For basses: the sine, then one harmonic after the other.
			for (int k = 1; k <= 8; k++)
				a[k] = std::pow(t, 0.8f * (k - 1)) / k;
			break;
		}
		case 14: {
			// One harmonic over a quiet fundamental, going up.
			static const int h[10] = {1, 2, 3, 4, 5, 6, 8, 10, 12, 16};
			a[1] = 0.3f;
			a[h[key % 10]] += 1.f;
			break;
		}
		default: {
			// Spectra drawn by lot, one per key wave.
			uint32_t seed = 0x9E3779B9u * (uint32_t) (key + 1 + 131 * table);
			for (int k = 1; k <= 40; k++) {
				seed = seed * 1664525u + 1013904223u;
				float r = (seed >> 8) / 16777216.f;
				// Bit zero alternates on every draw, lining up the partials
				// in one peak. Take the sign outside the 24 magnitude bits.
				a[k] = r * r * r / std::sqrt((float) k) * ((seed & 128u) ? 1.f : -1.f);
			}
			a[1] += 0.25f;
			break;
		}
	}
}

/** The three tables that are computed sample by sample, like the pulse width
and sync tables of the machine [Seib; GS]. They are whole periods, not mirrored
halves. */
inline void computedWave(int table, int position, uint8_t* wave) {
	float t = position / (float) (kSweepWaves - 1);
	for (int n = 0; n < kWaveLength; n++) {
		float phase = (n + 0.5f) / kWaveLength;
		float x;
		if (table == 7) {
			// From the square to a thin pulse. The low level rises as the
			// pulse narrows, so that the mean does not move.
			float duty = 0.5f - 0.47f * t;
			x = phase < duty ? 1.f : -duty / (1.f - duty);
		}
		else if (table == 8) {
			// A sawtooth restarted by a slower one, less its mean.
			float ratio = 1.f + 7.f * t;
			float slave = phase * ratio, last = ratio - std::floor(ratio);
			float mean = (std::floor(ratio) + last * last) / ratio - 1.f;
			x = (2.f * (slave - std::floor(slave)) - 1.f - mean) / (1.f + std::fabs(mean));
		}
		else {
			// A sine with fewer and fewer levels, held longer and longer.
			int hold = 1 + position / 9;
			float held = ((n / hold) * hold + 0.5f * hold) / kWaveLength;
			float levels = std::pow(2.f, 6.f - 5.f * t);
			x = std::floor(std::sin(2.f * (float) kPi * held) * levels + 0.5f) / levels;
		}
		wave[n] = (uint8_t) std::min(255.f, std::max(0.f, std::floor(128.f + 127.f * x)));
	}
}

inline bool isComputed(int table) {
	return table == 7 || table == 8 || table == 13;
}

/** Positions of the key waves of an own table. */
inline std::vector<int> ownPositions(int table) {
	switch (table) {
		case 2: return {0, 7, 14, 22, 29, 37, 44, 52, 59};
		case 3:
		case 4: return {0, 12, 24, 36, 48, 59};
		case 11: return {0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 44, 48, 52, 59};
		case 14: return {0, 6, 13, 19, 26, 32, 39, 45, 52, 59};
		case 15: return {0, 5, 10, 16, 21, 26, 32, 37, 42, 48, 53, 59};
		default: return {0, 8, 16, 24, 32, 40, 48, 56, 59};
	}
}

inline void buildOwnTable(int table, Table out) {
	if (isComputed(table)) {
		for (int p = 0; p < kSweepWaves; p++)
			computedWave(table, p, out[p]);
		standardWaves(out);
		return;
	}
	std::vector<int> positions = ownPositions(table);
	std::vector<std::vector<uint8_t>> waves;
	float a[kHalfLength];
	for (size_t k = 0; k < positions.size(); k++) {
		ownSpectrum(table, positions[k] / (float) (kSweepWaves - 1), (int) k, a);
		waves.push_back(waveFromHarmonics(a));
	}
	fillTable(out, positions, waves);
}

/** The upper table of this module: sixty waves that do not follow one
another, as [OM p.21] says of the machine's ("statische Wellen ... für
Wellendurchläufe nur bedingt geeignet"). Each one is a key wave of one of the
tables above. */
inline void buildUpperTable(Table out) {
	static const int source[10] = {2, 14, 3, 5, 9, 4, 6, 11, 12, 15};
	float a[kHalfLength];
	for (int p = 0; p < kSweepWaves; p++) {
		int table = source[p / 6], key = p % 6;
		ownSpectrum(table, key / 5.f, key + (p / 6 == 1 ? 4 : 0), a);
		std::vector<uint8_t> wave = waveFromHarmonics(a);
		std::memcpy(out[p], wave.data(), kWaveLength);
	}
	standardWaves(out);
}

/** Every table of the module, computed once. */
struct WaveStore {
	Table own[kOwnTables];
	Table upper;

	WaveStore() {
		for (int t = 0; t < kOwnTables; t++)
			buildOwnTable(t, own[t]);
		buildUpperTable(upper);
	}

	static const WaveStore& get() {
		static const WaveStore store;
		return store;
	}
};

// ---------------------------------------------------------------------------
// The owner's file
// ---------------------------------------------------------------------------

/** What a file gave: the table, and the upper table if the file had one. */
struct UserWaves {
	Table lower;
	Table upper;
	bool loaded = false;
	bool hasUpper = false;

	UserWaves() {
		std::memset(lower, 128, sizeof(lower));
		std::memset(upper, 128, sizeof(upper));
	}
};

/** `count` whole periods of 128 bytes become a table: 64 of them are the 64
positions as they are (the last four included: the tables Wolfgang Palm made
in 2008 have no standard waves there, [ref/seib_wavesim.txt]); 60 are positions
0 to 59; fewer are key waves spread evenly from 0 to 59 and joined the
machine's way. */
inline void tableFromWaves(const std::vector<std::vector<uint8_t>>& waves, Table out) {
	int count = (int) waves.size();
	if (count >= kTableWaves) {
		for (int p = 0; p < kTableWaves; p++)
			std::memcpy(out[p], waves[p].data(), kWaveLength);
		return;
	}
	if (count >= kSweepWaves) {
		for (int p = 0; p < kSweepWaves; p++)
			std::memcpy(out[p], waves[p].data(), kWaveLength);
		standardWaves(out);
		return;
	}
	std::vector<int> positions(count);
	for (int k = 0; k < count; k++)
		positions[k] = count > 1 ? k * (kSweepWaves - 1) / (count - 1) : 0;
	fillTable(out, positions, waves);
}

/** A raw file of unsigned bytes, told by its size:
  16384  the working memory of the machine: 64 waves of 128 bytes, then the 64
         of the upper table;
   8192  one table, 64 waves of 128 bytes;
   4096  one table as the ROM keeps waves: 64 half periods of 64 bytes;
   other multiples of 128, up to 8064: that many whole periods, used as key
         waves.
The layout of the table definitions in the machine's wavetable EPROMs is in
none of the documents of ref/, so an EPROM image cannot be read as it is. */
inline bool loadRaw(const uint8_t* data, size_t size, UserWaves& out) {
	if (size == 0 || size > 16384 || size % kWaveLength != 0)
		return false;
	std::vector<std::vector<uint8_t>> waves;
	if (size == 4096) {
		for (int w = 0; w < 64; w++) {
			std::vector<uint8_t> wave(kWaveLength);
			mirror(data + w * kHalfLength, wave.data());
			waves.push_back(wave);
		}
	}
	else {
		size_t count = std::min(size / kWaveLength, (size_t) kTableWaves);
		for (size_t w = 0; w < count; w++)
			waves.emplace_back(data + w * kWaveLength, data + (w + 1) * kWaveLength);
	}
	tableFromWaves(waves, out.lower);
	out.hasUpper = size == 16384;
	if (out.hasUpper)
		std::memcpy(out.upper, data + 8192, 8192);
	out.loaded = true;
	return true;
}

/** A WAV file of single cycles laid end to end (PCM 8, 16, 24 or 32 bits, or
32-bit float; the first channel is read). The length of a cycle is, in this
order: what a "clm " chunk says (the wavetable editors that write one put
"<!>2048" in it); the length that makes 64 cycles of the file, if it is 128,
256, 512, 1024 or 2048 frames; the largest of those five that divides the
file; the whole file. Each cycle is brought to 128 points (the mean of the
frames each point covers) and to eight bits. */
inline bool loadWav(const uint8_t* data, size_t size, UserWaves& out) {
	auto u16 = [&](size_t i) { return (uint32_t) data[i] | ((uint32_t) data[i + 1] << 8); };
	auto u32 = [&](size_t i) { return u16(i) | (u16(i + 2) << 16); };
	if (size < 44 || std::memcmp(data, "RIFF", 4) != 0 || std::memcmp(data + 8, "WAVE", 4) != 0)
		return false;
	uint32_t format = 0, channels = 0, bits = 0;
	size_t body = 0, bodySize = 0, declared = 0;
	for (size_t i = 12; i + 8 <= size;) {
		size_t length = u32(i + 4);
		if (!std::memcmp(data + i, "fmt ", 4) && length >= 16 && i + 24 <= size) {
			format = u16(i + 8);
			channels = u16(i + 10);
			bits = u16(i + 22);
			if (format == 0xFFFE && length >= 26 && i + 34 <= size)
				format = u16(i + 32);
		}
		else if (!std::memcmp(data + i, "data", 4)) {
			body = i + 8;
			bodySize = std::min(length, size - body);
		}
		else if (!std::memcmp(data + i, "clm ", 4) && length >= 4 && i + 8 + length <= size && !std::memcmp(data + i + 8, "<!>", 3)) {
			for (size_t j = i + 11; j < i + 8 + length && data[j] >= '0' && data[j] <= '9' && declared < 100000; j++)
				declared = declared * 10 + (data[j] - '0');
		}
		i += 8 + length + (length & 1);
	}
	bool pcm = format == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32);
	bool real = format == 3 && bits == 32;
	if (!body || channels < 1 || channels > 64 || !(pcm || real))
		return false;
	size_t frameBytes = channels * bits / 8;
	size_t frames = bodySize / frameBytes;
	if (frames < 16)
		return false;
	std::vector<float> x(frames);
	float peak = 1e-9f;
	for (size_t f = 0; f < frames; f++) {
		const uint8_t* p = data + body + f * frameBytes;
		float v;
		if (real) {
			uint32_t raw = u32(body + f * frameBytes);
			std::memcpy(&v, &raw, 4);
			if (!std::isfinite(v))
				v = 0.f;
		}
		else if (bits == 8)
			v = (p[0] - 128) / 128.f;
		else if (bits == 16)
			v = (int16_t) (p[0] | (p[1] << 8)) / 32768.f;
		else if (bits == 24)
			v = (int32_t) (((uint32_t) p[0] << 8) | ((uint32_t) p[1] << 16) | ((uint32_t) p[2] << 24)) / 2147483648.f;
		else
			v = (int32_t) u32(body + f * frameBytes) / 2147483648.f;
		x[f] = v;
		peak = std::max(peak, std::fabs(v));
	}
	size_t cycle = frames;
	for (size_t length : {(size_t) 2048, (size_t) 1024, (size_t) 512, (size_t) 256, (size_t) 128})
		if (frames % length == 0) {
			cycle = length;
			break;
		}
	for (size_t length : {(size_t) 2048, (size_t) 1024, (size_t) 512, (size_t) 256, (size_t) 128})
		if (frames == 64 * length)
			cycle = length;
	if (declared >= 16 && declared <= frames)
		cycle = declared;
	size_t count = std::min(frames / cycle, (size_t) kRamWaves);
	std::vector<std::vector<uint8_t>> waves;
	for (size_t w = 0; w < count; w++) {
		std::vector<uint8_t> wave(kWaveLength);
		for (int n = 0; n < kWaveLength; n++) {
			size_t a = w * cycle + n * cycle / kWaveLength, b = w * cycle + (n + 1) * cycle / kWaveLength;
			b = std::max(b, a + 1);
			double sum = 0.0;
			for (size_t i = a; i < b; i++)
				sum += x[i];
			wave[n] = (uint8_t) std::min(255.0, std::max(0.0, std::floor(128.0 + 127.0 * sum / (double) (b - a) / peak)));
		}
		waves.push_back(wave);
	}
	// More than 64 cycles: the rest goes to the upper table.
	std::vector<std::vector<uint8_t>> first(waves.begin(), waves.begin() + std::min(waves.size(), (size_t) kTableWaves));
	tableFromWaves(first, out.lower);
	out.hasUpper = waves.size() > (size_t) kTableWaves;
	if (out.hasUpper) {
		std::vector<std::vector<uint8_t>> second(waves.begin() + kTableWaves, waves.end());
		tableFromWaves(second, out.upper);
	}
	out.loaded = true;
	return true;
}

/** A file of the owner, by its content: WAV if it says so, raw otherwise. */
inline bool loadWaveFile(const uint8_t* data, size_t size, UserWaves& out) {
	if (size >= 12 && !std::memcmp(data, "RIFF", 4))
		return loadWav(data, size, out);
	return loadRaw(data, size, out);
}

}  // namespace wave22
