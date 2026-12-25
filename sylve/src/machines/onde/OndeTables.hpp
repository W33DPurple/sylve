#pragma once
// (lot 1412) ONDE — the factory wavetables and how a frame is read. Pure C++17,
// no Rack header, nothing allocated after the bank is built (Bank::get(), on
// the thread that builds the first engine: the UI's).
//
// A table: 32 frames, each band-limited in seven octaves (a mip-map: 128
// harmonics in 1024 samples, then half the harmonics in half the samples, at
// least 32: kBankHarm0), laid out as NEURO's (machines/neurotable/UserTable.hpp): so a
// table of the player read by NEURO's reader plays here unchanged (the WAV
// 'clm ' files of Serum, the exports of Vital). The frames are crossfaded
// while the position moves (no step, no click) and so are the octaves (the
// highest harmonic stays under 0.45 of the rate at every pitch: no aliasing).
//
// The sixteen tables are drawn here from formulas (the house's, est.): the
// method is the one of NEURO's eight (racine/Neuro.hpp), the spectra new.
#include "../neurotable/UserTable.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace onde {

constexpr int kTables = 16;
constexpr int kFrames = 32;
constexpr int kLevels = neurotable::kLevels;  // 7
constexpr int kHarm0 = neurotable::kHarm0;    // 256
constexpr int kLen0 = neurotable::kLen0;      // 1024
constexpr int kFrameSize = neurotable::kFrameSize;
constexpr int levelLen(int l) { return neurotable::levelLen(l); }
constexpr int levelOffset(int l) { return neurotable::levelOffset(l); }
constexpr int levelHarm(int l) { return kHarm0 >> l; }
/// The house's tables put half as many harmonics in each octave as NEURO's
/// layout holds (128 in 1024 samples, 4 in the last 32): eight samples for
/// each harmonic, so the four-point read makes no image that folds back
/// (four samples a harmonic, NEURO's, left them at -25 dB on the flat
/// spectra at C7: measured, tests/test_lot1412_onde_tables.cpp).
constexpr int kBankHarm0 = kHarm0 / 2;
constexpr int bankHarm(int l) { return kBankHarm0 >> l; }
/// The house's octaves are never shorter than 128 samples (NEURO's: 32): the
/// last ones hold 16, 32, 64 samples a harmonic (a strong harmonic at the top
/// of an octave, SYNC's 8th, made an image at -44 dB in 64 samples).
constexpr int houseLen(int l) { return (kLen0 >> l) < 128 ? 128 : (kLen0 >> l); }
constexpr int houseOffset(int l) { return l <= 0 ? 0 : houseOffset(l - 1) + houseLen(l - 1); }
constexpr int kHouseFrame = houseOffset(kLevels);
/// Where the octaves of a frame sit: the house's or NEURO's (the player's tables).
struct Layout {
	int len[kLevels];
	int off[kLevels];
	int frame;
};
inline const Layout& houseLayout() {
	static const Layout L = [] {
		Layout x{};
		for (int l = 0; l < kLevels; l++) {
			x.len[l] = houseLen(l);
			x.off[l] = houseOffset(l);
		}
		x.frame = kHouseFrame;
		return x;
	}();
	return L;
}
inline const Layout& neuroLayout() {
	static const Layout L = [] {
		Layout x{};
		for (int l = 0; l < kLevels; l++) {
			x.len[l] = levelLen(l);
			x.off[l] = levelOffset(l);
		}
		x.frame = kFrameSize;
		return x;
	}();
	return L;
}
/// The player's tables a machine may hold (USER 1..8 after the factory's).
constexpr int kUserSlots = neurotable::kSlots;
static_assert(kUserSlots == 8, "the names of the Table switch: USER 1-8");
// (lot1512 atelier) Sixteen house tables more, in the bank after the sixteen of
// before (tables 16-31) but chosen after USER 1-8 (the Table switch: 24-39, so
// the choices of before keep their numbers), then GEN 1-2 (40, 41): the two
// tables the machine makes (OndeGenTable.hpp), ANALOG where it has none.
constexpr int kTablesMore = 16;
constexpr int kTablesAll = kTables + kTablesMore;
constexpr int kTableMoreAt = kTables + kUserSlots;
constexpr int kGenTables = 2;
constexpr int kTableGenAt = kTableMoreAt + kTablesMore;
// (lot2012 atelier3) Then DRAWN (42): the table ATELIER's player draws on the pads
// (Engine::drawnTable); ANALOG where there is none (every host but ATELIER).
constexpr int kTableDrawnAt = kTableGenAt + kGenTables;
constexpr int kTableChoices = kTableDrawnAt + 1;
/// The bank's table of a choice of the Table switch (-1: a USER or a GEN table).
constexpr int bankTableOf(int choice) {
	return choice < kTables ? (choice < 0 ? 0 : choice) : (choice >= kTableMoreAt && choice < kTableGenAt ? kTables + (choice - kTableMoreAt) : -1);
}

constexpr const char* kTableNames[kTables] = {"ANALOG", "PWM", "VOWELS", "CHOIR", "GROWL", "METAL", "FM", "FM 3:1",
                                              "STRINGS", "BELLS", "SYNC", "FOLD", "DIGITAL", "ORGAN", "COMB", "GRIT"};

// (lot2012 onde) ANALOG again, its frames laid so that its five classic shapes
// fall on frames (0, 8, 16, 24, 31: SINE TRI SAW SQUARE PULSE), pure; read by a
// sound of today (P_SHAPES) at the place pureShapePos() gives (Pos 0 / 25 / 50
// / 75 / 100 % on those frames). A bank table after all the others.
constexpr int kAnalogPure = kTablesAll;
constexpr int kBankTables = kTablesAll + 1;
/// The place of ANALOG's frame `f` of kAnalogPure (0..1, as the Pos of table 0).
inline double pureShapeX(int f) { return f < 24 ? 0.25 * (f / 8) + (f % 8) / 32.0 : 0.75 + (f - 24) / 28.0; }
/// Pos (0..1) as the place to read in kAnalogPure (0..1 over its 32 frames).
inline float pureShapePos(float pos) {
	pos = pos < 0.f ? 0.f : (pos > 1.f ? 1.f : pos);
	const float fp = pos < 0.75f ? 32.f * pos : 24.f + 28.f * (pos - 0.75f);
	return fp / static_cast<float>(kFrames - 1);
}

struct Bank {
	std::vector<float> data;  // [table][frame][levels]
	float rms[kBankTables][kFrames] = {};

	static const Bank& get() {
		static const Bank b;
		return b;
	}
	const float* table(int t) const { return data.data() + static_cast<size_t>(t) * kFrames * kHouseFrame; }

	Bank() {
		data.assign(static_cast<size_t>(kBankTables) * kFrames * kHouseFrame, 0.f);
		std::vector<std::complex<double>> spec(static_cast<size_t>(kHarm0 + 1)), work;
		for (int t = 0; t < kBankTables; t++)
			for (int f = 0; f < kFrames; f++) {
				if (t == kAnalogPure)
					spectrum(0, pureShapeX(f), spec, work);  // (lot2012 onde)
				else
					spectrum(t, static_cast<double>(f) / (kFrames - 1), spec, work);
				build(t, f, spec, work);
			}
	}

	static void fft(std::vector<std::complex<double>>& a, bool inverse) { neurotable::fft(a, inverse); }
	template <class F>
	static void fromTime(F&& wave, std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
		const int n = 4096;
		work.assign(static_cast<size_t>(n), 0.0);
		for (int i = 0; i < n; i++)
			work[static_cast<size_t>(i)] = wave(static_cast<double>(i) / n);
		fft(work, false);
		for (int h = 0; h <= kHarm0; h++)
			spec[static_cast<size_t>(h)] = work[static_cast<size_t>(h)] / static_cast<double>(n);
	}
	/// Amplitudes with sine phases (a saw's), or a phase per harmonic.
	template <class A>
	static void fromAmps(A&& amp, std::vector<std::complex<double>>& spec, double phaseSeed = -1.0) {
		spec[0] = 0.0;
		uint32_t s = static_cast<uint32_t>(static_cast<int64_t>(phaseSeed * 1000.0)) * 2654435761u + 12345u;
		for (int h = 1; h <= kHarm0; h++) {
			double a = amp(h);
			if (phaseSeed < 0.0)
				spec[static_cast<size_t>(h)] = std::complex<double>(0.0, -0.5 * a);
			else {
				s ^= s << 13;
				s ^= s >> 17;
				s ^= s << 5;
				double ph = 6.283185307179586 * static_cast<double>(s >> 8) / 16777216.0;
				spec[static_cast<size_t>(h)] = std::polar(0.5 * a, ph);
			}
		}
	}
	static double formants(double hz, const double* fq, const double* bw, const double* gain, int n) {
		double g = 0.0;
		for (int k = 0; k < n; k++) {
			double d = (hz - fq[k]) / bw[k];
			g += gain[k] / (1.0 + d * d);
		}
		return g;
	}
	static double lerp(double a, double b, double x) { return a + (b - a) * x; }

	static void spectrum(int t, double x, std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
		const double kTwoPi = 6.283185307179586;
		switch (t) {
			case 0: {  // ANALOG: sine > triangle > saw > square > pulse 12 %
				double seg = x * 4.0;
				int i = seg >= 4.0 ? 3 : static_cast<int>(seg);
				double fr = seg - i;
				auto wave = [](int w, double p) {
					switch (w) {
						case 0: return std::sin(6.283185307179586 * p);
						case 1: return p < 0.25 ? 4.0 * p : (p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0);
						case 2: return p < 0.5 ? 2.0 * p : 2.0 * p - 2.0;
						case 3: return p < 0.5 ? 1.0 : -1.0;
						default: return p < 0.125 ? 1.0 : -0.142857;
					}
				};
				fromTime([&](double p) { return (1.0 - fr) * wave(i, p) + fr * wave(i + 1, p); }, spec, work);
				break;
			}
			case 1: {  // PWM: a pulse from 50 % to 3 %
				double w = 0.5 - 0.47 * x;
				fromTime([&](double p) { return p < w ? 1.0 - w : -w; }, spec, work);
				break;
			}
			case 2: {  // VOWELS: A E I O U over a saw at 110 Hz
				static const double kF[5][3] = {{800, 1150, 2900}, {400, 1600, 2700}, {300, 2300, 3000}, {450, 800, 2830}, {325, 700, 2530}};
				static const double kB[3] = {80, 100, 150}, kG[3] = {1.0, 0.6, 0.25};
				double seg = x * 4.0;
				int i = seg >= 4.0 ? 3 : static_cast<int>(seg);
				double fr = seg - i, fq[3];
				for (int k = 0; k < 3; k++)
					fq[k] = lerp(kF[i][k], kF[i + 1][k], fr);
				fromAmps([&](int h) { return (0.06 + formants(110.0 * h, fq, kB, kG, 3)) / std::sqrt(static_cast<double>(h)); }, spec);
				break;
			}
			case 3: {  // CHOIR: soft "oo" to "ah", wide formants, the phases scattered (breath)
				static const double kF[2][4] = {{300, 870, 2240, 3000}, {700, 1220, 2600, 3300}};
				static const double kB[4] = {120, 160, 220, 300}, kG[4] = {1.0, 0.5, 0.2, 0.08};
				double fq[4];
				for (int k = 0; k < 4; k++)
					fq[k] = lerp(kF[0][k], kF[1][k], x);
				fromAmps([&](int h) { return formants(130.0 * h, fq, kB, kG, 4) / (0.6 + 0.4 * h); }, spec, 0.37);
				break;
			}
			case 4: {  // GROWL: a resonant peak swept up the harmonics of a saw
				double c = 2.0 * std::pow(24.0, x), w = 0.6 + 0.12 * c;
				fromAmps([&](int h) {
					double d = (h - c) / w;
					return (0.25 + 3.5 / (1.0 + d * d)) / h;
				}, spec);
				break;
			}
			case 5: {  // METAL: clusters of harmonics near the partials of a bar, beating
				static const double kP[6] = {1.0, 2.76, 5.40, 8.93, 13.34, 18.64};
				double stretch = 1.0 + 1.5 * x;
				fromAmps([&](int h) {
					double a = 0.0;
					for (int k = 0; k < 6; k++) {
						double c = kP[k] * stretch * 2.0, d = (h - c) / 0.7;
						a += std::pow(0.7, k) / (1.0 + d * d);
					}
					return a;
				}, spec, 0.91);
				break;
			}
			case 6: {  // FM: index 0 to 8, the modulator at twice the note
				double index = 8.0 * x;
				fromTime([&](double p) { return std::sin(kTwoPi * p + index * std::sin(2.0 * kTwoPi * p)); }, spec, work);
				break;
			}
			case 7: {  // FM 3:1: index 0 to 6, the modulator three times the note (hollow, bell-ish)
				double index = 6.0 * x;
				fromTime([&](double p) { return std::sin(kTwoPi * p + index * std::sin(3.0 * kTwoPi * p) + 0.3 * index * std::sin(kTwoPi * p)); }, spec, work);
				break;
			}
			case 8: {  // STRINGS: a bowed saw through a body whose resonances move
				static const double kR[4] = {280, 460, 1100, 2700};
				double fq[4], bw[4] = {60, 90, 250, 600}, g[4] = {1.0, 0.8, 0.6, 0.35};
				for (int k = 0; k < 4; k++)
					fq[k] = kR[k] * (0.8 + 0.5 * x);
				fromAmps([&](int h) { return (0.3 + formants(98.0 * h, fq, bw, g, 4)) / std::pow(static_cast<double>(h), 0.9); }, spec);
				break;
			}
			case 9: {  // BELLS: odd partials bright to dark, the 5th and the 9th shining
				fromAmps([&](int h) {
					double base = (h % 2 == 1 ? 1.0 : 0.15 * x) / std::pow(static_cast<double>(h), 0.6 + 0.9 * x);
					if (h == 5 || h == 9 || h == 14)
						base *= 3.0 * (1.0 - 0.6 * x);
					return h > 40 ? base * 0.2 : base;
				}, spec, 0.13);
				break;
			}
			case 10: {  // SYNC: a saw reset by the cycle, at 1x to 8x, its edge softened
				double r = 1.0 + 7.0 * x;
				fromTime([&](double p) {
					double q = r * p;
					q -= std::floor(q);
					return (2.0 * q - 1.0) * (1.0 - 0.5 * p);
				}, spec, work);
				break;
			}
			case 11: {  // FOLD: a sine folded on itself
				double g = 1.0 + 7.0 * x * x;
				fromTime([&](double p) { return std::sin(1.5707963 * g * std::sin(kTwoPi * p)); }, spec, work);
				break;
			}
			case 12: {  // DIGITAL: a saw cut into fewer and fewer steps (the old samplers)
				double steps = std::floor(64.0 * std::pow(0.06, x)) + 3.0;
				fromTime([&](double p) {
					double s = std::floor(p * steps) / steps;
					return 2.0 * s - 1.0 + 0.3 * std::sin(kTwoPi * 3.0 * s);
				}, spec, work);
				break;
			}
			case 13: {  // ORGAN: drawbars pulled one after the other (16', 8', 5 1/3', 4'...)
				static const int kH[9] = {1, 2, 3, 4, 6, 8, 10, 12, 16};
				double pulled = 1.0 + 8.0 * x;
				fromAmps([&](int h) {
					for (int k = 0; k < 9; k++)
						if (kH[k] == h) {
							double on = pulled - k;
							return on >= 1.0 ? 1.0 / (1.0 + 0.2 * k) : (on > 0.0 ? on / (1.0 + 0.2 * k) : 0.0);
						}
					return 0.0;
				}, spec, 0.55);
				break;
			}
			case 14: {  // COMB: a saw through a comb whose teeth sweep
				double spacing = 3.0 + 13.0 * x;
				fromAmps([&](int h) { return (0.15 + 0.85 * (0.5 + 0.5 * std::cos(kTwoPi * h / spacing))) / std::pow(static_cast<double>(h), 0.8); }, spec);
				break;
			}
			case 15: {  // GRIT: a spectrum of chance, rougher as it goes (the digital dirt)
				fromAmps([&](int h) {
					uint32_t s = static_cast<uint32_t>(h) * 2246822519u + 3266489917u;
					s ^= s >> 15;
					s *= 2654435761u;
					double r = static_cast<double>(s >> 8) / 16777216.0;
					double tilt = std::pow(static_cast<double>(h), -1.3 + 0.9 * x);
					return tilt * (0.3 + r * (0.4 + 1.6 * x));
				}, spec, 0.77 + 0.2 * x);
				break;
			}
			default: more(t, x, spec, work); break;  // (lot1512 atelier)
		}
		spec[0] = 0.0;
	}
	// (lot1512 atelier) The sixteen of ATELIER, by family: basses (SUB REESE
	// HOOVER ACID), pads (WARMPAD GLASS AIR), a lead (SAW+OCT), voices (VOX AH
	// VOX OO), metals (FM BELL BARS GONG), noises (NOISE DIGI NZ) and a string
	// struck (PLUCK). Drawn as the sixteen of before (harmonic spectra: a
	// single cycle holds only whole harmonics).
	static void more(int t, double x, std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
		const double kTwoPi = 6.283185307179586;
		auto hash = [](int h, uint32_t salt) {
			uint32_t s = static_cast<uint32_t>(h) * 2246822519u + salt;
			s ^= s >> 15;
			s *= 2654435761u;
			s ^= s >> 13;
			return static_cast<double>(s >> 8) / 16777216.0;
		};
		switch (t - kTables) {
			case 0:  // SUB: a sine, then its 2nd and 3rd come in (a warm sub, a growing body)
				fromAmps([&](int h) { return h == 1 ? 1.0 : (h == 2 ? 0.45 * x : (h == 3 ? 0.25 * x * x : (h <= 6 ? 0.06 * x * x * x / h : 0.0))); }, spec);
				break;
			case 1: {  // REESE: a saw beside itself shifted by a part of the cycle (a notch comb that moves)
				double d = 0.02 + 0.46 * x;
				fromTime([&](double p) {
					double a = p < 0.5 ? 2.0 * p : 2.0 * p - 2.0;
					double q = p + d;
					q -= std::floor(q);
					double b = q < 0.5 ? 2.0 * q : 2.0 * q - 2.0;
					return 0.5 * (a + b);
				}, spec, work);
				break;
			}
			case 2: {  // HOOVER: a saw into a narrowing pulse, mixed (the rave's)
				double w = 0.5 - 0.4 * x;
				fromTime([&](double p) {
					double saw = p < 0.5 ? 2.0 * p : 2.0 * p - 2.0;
					double pul = p < w ? 1.0 - w : -w;
					return 0.6 * saw + 0.8 * pul;
				}, spec, work);
				break;
			}
			case 3: {  // ACID: a square-ish saw, a resonant peak swept up (the squelch)
				double c = 2.0 * std::pow(20.0, x), w = 0.5 + 0.08 * c;
				fromAmps([&](int h) {
					double d = (h - c) / w;
					return ((h % 2 ? 1.0 : 0.55) + 4.0 / (1.0 + d * d)) / h;
				}, spec);
				break;
			}
			case 4: {  // WARMPAD: soft harmonics, a broad hump that walks up
				double c = 2.0 + 10.0 * x;
				fromAmps([&](int h) {
					double d = (h - c) / (3.0 + 2.0 * x);
					return (0.4 + 1.0 / (1.0 + d * d)) / std::pow(static_cast<double>(h), 1.4);
				}, spec, 0.21);
				break;
			}
			case 5: {  // GLASS: a few partials (2 3 5 8 13 21 ...) brighter as it goes
				static const int kP[8] = {1, 2, 3, 5, 8, 13, 21, 34};
				fromAmps([&](int h) {
					for (int k = 0; k < 8; k++)
						if (kP[k] == h)
							return std::pow(0.55 + 0.4 * x, k) * (k == 0 ? 1.0 : 0.8);
					return 0.0;
				}, spec, 0.43);
				break;
			}
			case 6:  // AIR: a breath, the harmonics of chance under a tilt that lifts
				fromAmps([&](int h) { return std::pow(static_cast<double>(h), -1.6 + 1.1 * x) * (0.2 + hash(h, 911u)); }, spec, 0.61 + 0.3 * x);
				break;
			case 7: {  // SAW+OCT: a saw with its octave and its fifth coming in
				fromAmps([&](int h) {
					double a = 1.0 / h;
					if (h % 2 == 0)
						a += 0.7 * x / h;
					if (h % 3 == 0)
						a += 0.35 * x * x / h;
					return a;
				}, spec);
				break;
			}
			case 8:  // VOX AH: a man's "ah" to "eh" (the vowels of a lower voice)
			case 9: {  // VOX OO: a woman's "oo" to "ee"
				static const double kF[4][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {370, 950, 2670}, {310, 2790, 3310}};
				static const double kB[3] = {90, 110, 160}, kG[3] = {1.0, 0.5, 0.22};
				const int a = t - kTables == 8 ? 0 : 2;
				double fq[3];
				for (int k = 0; k < 3; k++)
					fq[k] = lerp(kF[a][k], kF[a + 1][k], x);
				const double f0 = t - kTables == 8 ? 98.0 : 196.0;
				fromAmps([&](int h) { return (0.04 + formants(f0 * h, fq, kB, kG, 3)) / std::sqrt(static_cast<double>(h)); }, spec);
				break;
			}
			case 10: {  // FM BELL: a carrier at 1, a modulator at 7, index 0 to 5
				double index = 5.0 * x;
				fromTime([&](double p) { return std::sin(kTwoPi * p + index * std::sin(7.0 * kTwoPi * p)) * (0.7 + 0.3 * std::sin(kTwoPi * 2.0 * p)); }, spec, work);
				break;
			}
			case 11: {  // BARS: the partials of a free bar (1, 2.76, 5.40 ...) on whole harmonics, stretched
				static const double kP[5] = {1.0, 2.76, 5.40, 8.93, 13.34};
				double base = 3.0;
				fromAmps([&](int h) {
					double a = 0.0;
					for (int k = 0; k < 5; k++) {
						double c = base * kP[k] * (1.0 + 0.6 * x), d = (h - c) / 0.5;
						a += std::pow(0.6, k) / (1.0 + d * d);
					}
					return a;
				}, spec, 0.27);
				break;
			}
			case 12:  // GONG: clusters of chance, denser as it goes
				fromAmps([&](int h) {
					double r = hash(h, 4243u);
					double keep = r < 0.15 + 0.6 * x ? 1.0 : 0.05;
					return keep * std::pow(static_cast<double>(h), -0.9) * (0.3 + hash(h, 77u));
				}, spec, 0.33 + 0.4 * x);
				break;
			case 13:  // NOISE: every harmonic, of chance, from dark to bright
				fromAmps([&](int h) { return std::pow(static_cast<double>(h), -1.2 + 1.0 * x) * (0.5 + hash(h, 1301u)); }, spec, 0.11 + 0.7 * x);
				break;
			case 14: {  // DIGI NZ: a spectrum of chance cut in combs (the old digital boxes)
				double teeth = 2.0 + 10.0 * x;
				fromAmps([&](int h) {
					double comb = 0.5 + 0.5 * std::cos(kTwoPi * h / teeth);
					return (0.1 + comb) * std::pow(static_cast<double>(h), -0.7) * (0.3 + hash(h, 5003u));
				}, spec, 0.57 + 0.3 * x);
				break;
			}
			default: {  // PLUCK: a string struck, its highs dying as it goes (bright to dull)
				double damp = 0.02 + 0.5 * x;
				fromAmps([&](int h) { return std::exp(-damp * (h - 1)) * std::fabs(std::sin(3.14159265 * h * 0.13)) / std::sqrt(static_cast<double>(h)); }, spec);
				break;
			}
		}
	}

	void build(int t, int f, const std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
		float* out = data.data() + (static_cast<size_t>(t) * kFrames + static_cast<size_t>(f)) * kHouseFrame;
		double norm = 1.0;
		for (int l = 0; l < kLevels; l++) {
			const int len = houseLen(l), harm = bankHarm(l);
			work.assign(static_cast<size_t>(len), 0.0);
			for (int h = 1; h <= harm && h < len / 2; h++) {
				work[static_cast<size_t>(h)] = spec[static_cast<size_t>(h)];
				work[static_cast<size_t>(len - h)] = std::conj(spec[static_cast<size_t>(h)]);
			}
			fft(work, true);
			if (l == 0) {
				double peak = 1e-9, sum = 0.0;
				for (int i = 0; i < len; i++) {
					peak = std::max(peak, std::fabs(work[static_cast<size_t>(i)].real()));
					sum += work[static_cast<size_t>(i)].real() * work[static_cast<size_t>(i)].real();
				}
				norm = 1.0 / peak;
				rms[t][f] = static_cast<float>(std::sqrt(sum / len) * norm);
			}
			float* dst = out + houseOffset(l);
			for (int i = 0; i < len; i++)
				dst[i] = static_cast<float>(work[static_cast<size_t>(i)].real() * norm);
		}
	}
};

/// (lot1512 atelier) The textures of NOISE (VINYL RAIN WIND BREATH): loops drawn
/// once by formula (the house's: crackles, drops, gusts, a breath), 2^16
/// samples each (1.4 s at 48 kHz), read by the voices from a place of chance.
struct Textures {
	static constexpr int kCount = 4;
	static constexpr int kLen = 1 << 16;
	std::vector<float> data;  // [texture][kLen]
	static const Textures& get() {
		static const Textures t;
		return t;
	}
	const float* at(int k) const { return data.data() + static_cast<size_t>(k < 0 ? 0 : (k >= kCount ? kCount - 1 : k)) * kLen; }
	Textures() {
		data.assign(static_cast<size_t>(kCount) * kLen, 0.f);
		uint32_t s = 0x1234567u;
		auto rnd = [&s]() {
			s ^= s << 13;
			s ^= s >> 17;
			s ^= s << 5;
			return static_cast<double>(s >> 8) / 8388608.0 - 1.0;
		};
		const double kTwoPi = 6.283185307179586;
		// VINYL: a soft hiss, crackles (clicks of chance, short), a slow rumble
		{
			float* d = data.data();
			double lp = 0.0, hp = 0.0, crack = 0.0;
			for (int i = 0; i < kLen; i++) {
				double w = rnd();
				lp += 0.25 * (w - lp);
				hp = lp - 0.97 * hp;
				if (std::fabs(rnd()) > 0.9993)
					crack = rnd() * 4.0;
				crack *= 0.82;
				d[i] = static_cast<float>(0.18 * hp + crack + 0.05 * std::sin(kTwoPi * 0.5 * i / 48000.0));
			}
		}
		// RAIN: drops (short ringing tones of chance) on a bed of noise
		{
			float* d = data.data() + kLen;
			double bed = 0.0, ring = 0.0, ph = 0.0, inc = 0.0;
			for (int i = 0; i < kLen; i++) {
				bed += 0.08 * (rnd() - bed);
				if (std::fabs(rnd()) > 0.9965) {
					ring = 0.6 + 0.4 * std::fabs(rnd());
					inc = (1500.0 + 2500.0 * std::fabs(rnd())) / 48000.0;
				}
				ring *= 0.9975;
				ph += inc;
				d[i] = static_cast<float>(0.5 * bed + ring * std::sin(kTwoPi * ph) * 0.8);
			}
		}
		// WIND: noise through a resonant band that drifts, gusting
		{
			float* d = data.data() + 2 * kLen;
			double s1 = 0.0, s2 = 0.0;
			for (int i = 0; i < kLen; i++) {
				const double t = static_cast<double>(i) / kLen;
				const double hz = 300.0 + 700.0 * (0.5 + 0.5 * std::sin(kTwoPi * (2.0 * t + 0.3 * std::sin(kTwoPi * 3.0 * t))));
				const double g = std::tan(3.14159265 * hz / 48000.0), k = 0.25;
				const double x = rnd();
				const double hpv = (x - (k + g) * s1 - s2) / (1.0 + g * (k + g));
				const double bp = g * hpv + s1, lpv = g * bp + s2;
				s1 = g * hpv + bp;
				s2 = g * bp + lpv;
				const double gust = 0.5 + 0.5 * std::sin(kTwoPi * (4.0 * t)) * std::sin(kTwoPi * 1.0 * t + 1.0);
				d[i] = static_cast<float>(bp * (0.3 + 0.7 * gust) * 1.6);
			}
		}
		// BREATH: a breath in and out (noise through a voice's band, its swell)
		{
			float* d = data.data() + 3 * kLen;
			double s1 = 0.0, s2 = 0.0;
			const double g = std::tan(3.14159265 * 1800.0 / 48000.0), k = 0.9;
			for (int i = 0; i < kLen; i++) {
				const double t = static_cast<double>(i) / kLen;
				const double x = rnd();
				const double hpv = (x - (k + g) * s1 - s2) / (1.0 + g * (k + g));
				const double bp = g * hpv + s1, lpv = g * bp + s2;
				s1 = g * hpv + bp;
				s2 = g * bp + lpv;
				const double swell = std::pow(std::sin(3.14159265 * std::fmod(2.0 * t, 1.0)), 2.0);
				d[i] = static_cast<float>((0.7 * bp + 0.3 * hpv) * swell * 1.4);
			}
		}
		// each loop's ends crossfaded (no click at its turn), each at the same level
		for (int k = 0; k < kCount; k++) {
			float* d = data.data() + static_cast<size_t>(k) * kLen;
			const int fade = 2048;
			for (int i = 0; i < fade; i++) {
				const float w = static_cast<float>(i) / fade;
				d[i] = d[i] * w + d[kLen - fade + i] * (1.f - w);
			}
			double sum = 0.0;
			for (int i = 0; i < kLen - fade; i++)
				sum += static_cast<double>(d[i]) * d[i];
			const float g = static_cast<float>(0.5 / std::sqrt(sum / (kLen - fade) + 1e-12));
			for (int i = 0; i < kLen; i++)
				d[i] *= g;
		}
	}
};

/// Where an oscillator reads, for a block: two frames, two octaves, the mix of each.
struct Look {
	const float* a0 = nullptr;  // frame f0, octave l0
	const float* b0 = nullptr;  // frame f1, octave l0
	const float* a1 = nullptr;  // frame f0, octave l1
	const float* b1 = nullptr;  // frame f1, octave l1
	int len0 = 32, len1 = 32;
	float ff = 0.f, lf = 0.f;
	bool valid() const { return a0 != nullptr; }
	/// `base` the first frame of a table of `frames`, `pos` 0..1, `lv` the octave (continuous).
	void set(const float* base, int frames, float pos, float lv, const Layout& L = houseLayout()) {
		pos = pos < 0.f ? 0.f : (pos > 1.f ? 1.f : pos);
		float fp = pos * static_cast<float>(frames - 1);
		int f0 = static_cast<int>(fp);
		f0 = f0 < 0 ? 0 : (f0 > frames - 1 ? frames - 1 : f0);
		int f1 = f0 + 1 < frames ? f0 + 1 : f0;
		ff = fp - static_cast<float>(f0);
		lv = lv < 0.f ? 0.f : (lv > static_cast<float>(kLevels - 1) ? static_cast<float>(kLevels - 1) : lv);
		int l0 = static_cast<int>(lv);
		int l1 = l0 + 1 < kLevels ? l0 + 1 : l0;
		lf = l1 == l0 ? 0.f : lv - static_cast<float>(l0);
		len0 = L.len[l0];
		len1 = L.len[l1];
		a0 = base + static_cast<size_t>(f0) * L.frame + L.off[l0];
		b0 = base + static_cast<size_t>(f1) * L.frame + L.off[l0];
		a1 = base + static_cast<size_t>(f0) * L.frame + L.off[l1];
		b1 = base + static_cast<size_t>(f1) * L.frame + L.off[l1];
	}
	/// Four points (a cubic of Hermite): in the short octaves (32 samples for
	/// 4 to 8 harmonics) a straight line between two points makes images of
	/// the highest harmonics that fold back (-20 dB measured); the cubic
	/// keeps them under the harmonics by 45 dB and more.
	static float at(const float* w, int len, float ph) {
		float x = ph * static_cast<float>(len);
		int i = static_cast<int>(x);
		float t = x - static_cast<float>(i);
		const int m = len - 1;
		float y0 = w[(i - 1) & m], y1 = w[i & m], y2 = w[(i + 1) & m], y3 = w[(i + 2) & m];
		float c1 = 0.5f * (y2 - y0);
		float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
		float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
		return ((c3 * t + c2) * t + c1) * t + y1;
	}
	/// The wave at phase `ph` (0..1).
	float read(float ph) const {
		float y0 = at(a0, len0, ph);
		if (ff > 1e-4f)
			y0 += (at(b0, len0, ph) - y0) * ff;
		if (lf <= 1e-4f)
			return y0;
		float y1 = at(a1, len1, ph);
		if (ff > 1e-4f)
			y1 += (at(b1, len1, ph) - y1) * ff;
		return y0 + (y1 - y0) * lf;
	}
};

/// The octave of the mip-map for a note of `hz` read `speed` times faster, in
/// a table of `harm0` harmonics in its first octave (kBankHarm0 the house's,
/// kHarm0 the player's): its highest harmonic at most 0.45 of the rate `sr`
/// (the level below it fades in above 0.225).
inline float levelFor(float hz, float speed, float sr, int harm0 = kBankHarm0) {
	float h = hz * (speed < 1.f ? 1.f : speed) * static_cast<float>(harm0) / (0.45f * sr);
	float lv = std::log2(h > 1e-6f ? h : 1e-6f) + 1.f;
	return lv < 0.f ? 0.f : (lv > static_cast<float>(kLevels - 1) ? static_cast<float>(kLevels - 1) : lv);
}

}  // namespace onde
