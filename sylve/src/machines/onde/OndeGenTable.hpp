#pragma once
// ONDE (lot1512 atelier): GEN 1-2, the two tables a machine makes (the Table
// switch: kTableGenAt, kTableGenAt + 1). Five kinds, each drawn from its seed
// and two knobs A and B (P_GENT):
//   ADDITIV   partials of chance: the frames go from one spectrum to another
//             (A the brightness, B odd against even)
//   FORMANT   a saw through three peaks of a voice, the vowel moving along the
//             frames (A how far it moves, B the width of the peaks)
//   FM        frozen FM, two operators (the ratio from the seed): the index
//             grows along the frames (A the top index, B the feedback)
//   HARMONIC  a window of harmonics walking up along the frames (A its width,
//             B the comb: which harmonics are left out)
//   SOUND     the machine's own sound, frozen: 32 cycles of a render at a
//             period of 512 samples (Engine render by the machine), else ADDITIV
//   SAMPLE    (lot1512 atelier, part C) a sample imported: 32 cycles of it at
//             its own pitch (found by the machine), from A (where along the
//             sample) over B (how much of it); no sample = ADDITIV
// Pure C++17, no Rack header. build() allocates and computes (about 10 ms):
// the UI thread's or a worker's, never the audio thread's. The tables are
// double-buffered: the audio thread reads `live(g)` (an atomic pointer) once a
// block and hands it to Engine::genTable[g]; a new build fills the other buffer
// and swaps.
#include "OndeTables.hpp"

#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace onde {

enum GenKind { GK_ADDITIVE, GK_FORMANT, GK_FM, GK_HARMONIC, GK_SOUND, GK_SAMPLE, GK_COUNT };
constexpr int kGenSoundPeriod = 512;  // the render the SOUND kind reads: one cycle in 512 samples

struct GenTables {
	std::vector<float> buf[kGenTables][2];
	std::atomic<const float*> pub[kGenTables];
	int side[kGenTables] = {};
	float rmsOf[kGenTables][kFrames] = {};

	GenTables() {
		for (int g = 0; g < kGenTables; g++) {
			pub[g].store(nullptr);
			for (auto& b : buf[g])
				b.assign(static_cast<size_t>(kFrames) * kHouseFrame, 0.f);
		}
	}
	const float* live(int g) const { return pub[g].load(std::memory_order_acquire); }

	/// Draws table `g`. `sound`: kFrames x kGenSoundPeriod samples (SOUND), or nullptr.
	void build(int g, int kind, uint32_t seed, float a, float b, const float* sound = nullptr) {
		if (g < 0 || g >= kGenTables)
			return;
		const int s = 1 - side[g];
		float* out = buf[g][s].data();
		draw(kind, seed, a, b, sound, out, rmsOf[g]);
		side[g] = s;
		pub[g].store(out, std::memory_order_release);
	}
	/// (lot2012 rosee5) A GEN table into `out` (kFrames x kHouseFrame) and the RMS of each
	/// frame into `rms` (kFrames): what build() draws, for a host that holds its own buffers
	/// (ROSEE's voices). Not the audio thread.
	static void draw(int kind, uint32_t seed, float a, float b, const float* sound, float* out, float* rms) {
		std::vector<std::complex<double>> spec(static_cast<size_t>(kHarm0 + 1)), work;
		Draw d(kind, seed, a, b);
		for (int f = 0; f < kFrames; f++) {
			const double x = static_cast<double>(f) / (kFrames - 1);
			if ((kind == GK_SOUND || kind == GK_SAMPLE) && sound)
				fromCycle(sound + static_cast<size_t>(f) * kGenSoundPeriod, spec, work);
			else
				d.spectrum(kind >= GK_SOUND ? GK_ADDITIVE : kind, x, spec, work);
			rms[f] = frame(out + static_cast<size_t>(f) * kHouseFrame, spec, work);
		}
	}

	/// One cycle of 512 samples: its harmonics (up to the house's 128).
	static void fromCycle(const float* c, std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
		work.assign(static_cast<size_t>(kGenSoundPeriod), 0.0);
		for (int i = 0; i < kGenSoundPeriod; i++)
			work[static_cast<size_t>(i)] = std::isfinite(c[i]) ? c[i] : 0.f;
		Bank::fft(work, false);
		spec.assign(static_cast<size_t>(kHarm0 + 1), 0.0);
		for (int h = 1; h <= kHarm0 && h < kGenSoundPeriod / 2; h++)
			spec[static_cast<size_t>(h)] = work[static_cast<size_t>(h)] / static_cast<double>(kGenSoundPeriod);
	}

	/// A frame in the house's layout (as Bank::build), its peak at 1; returns its RMS.
	static float frame(float* out, const std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
		double norm = 1.0, rms = 0.0;
		for (int l = 0; l < kLevels; l++) {
			const int len = houseLen(l), harm = bankHarm(l);
			work.assign(static_cast<size_t>(len), 0.0);
			for (int h = 1; h <= harm && h < len / 2; h++) {
				work[static_cast<size_t>(h)] = spec[static_cast<size_t>(h)];
				work[static_cast<size_t>(len - h)] = std::conj(spec[static_cast<size_t>(h)]);
			}
			Bank::fft(work, true);
			if (l == 0) {
				double peak = 1e-9, sum = 0.0;
				for (int i = 0; i < len; i++) {
					peak = std::max(peak, std::fabs(work[static_cast<size_t>(i)].real()));
					sum += work[static_cast<size_t>(i)].real() * work[static_cast<size_t>(i)].real();
				}
				norm = peak > 1e-6 ? 1.0 / peak : 0.0;
				rms = std::sqrt(sum / len) * norm;
			}
			float* dst = out + houseOffset(l);
			for (int i = 0; i < len; i++)
				dst[i] = static_cast<float>(work[static_cast<size_t>(i)].real() * norm);
		}
		return static_cast<float>(rms);
	}

	/// The kinds drawn from formulas.
	struct Draw {
		int kind;
		double a, b;
		double amp0[kHarm0 + 1] = {}, amp1[kHarm0 + 1] = {};
		double fq[2][3] = {}, ratio = 1.0, ratio2 = 2.0;
		int comb = 0;
		uint32_t st;
		double rnd() {
			st ^= st << 13;
			st ^= st >> 17;
			st ^= st << 5;
			return static_cast<double>(st >> 8) / 16777216.0;
		}
		Draw(int k, uint32_t seed, float A, float B) : kind(k), a(A), b(B), st(seed * 2654435761u + 0x9E3779B9u) {
			if (!st)
				st = 1;
			for (int i = 0; i < 8; i++)
				rnd();
			const double tilt = 0.6 + 1.6 * (1.0 - a);  // brighter with A
			for (int h = 1; h <= kHarm0; h++) {
				const double oddEven = (h % 2) ? 1.0 : 2.0 * (1.0 - b);  // B: towards odd only
				amp0[h] = std::pow(static_cast<double>(h), -tilt) * oddEven * (0.25 + 0.75 * rnd());
				amp1[h] = std::pow(static_cast<double>(h), -tilt) * oddEven * (rnd() < 0.35 ? 1.4 * rnd() : 0.2 * rnd());
			}
			static const double kVow[5][3] = {{730, 1090, 2440}, {270, 2290, 3010}, {300, 870, 2240}, {530, 1840, 2480}, {570, 840, 2410}};
			const int v0 = static_cast<int>(rnd() * 5) % 5;
			const int v1 = (v0 + 1 + static_cast<int>(rnd() * 4)) % 5;
			for (int i = 0; i < 3; i++) {
				fq[0][i] = kVow[v0][i];
				fq[1][i] = kVow[v1][i];
			}
			static const double kRatios[8] = {1.0, 2.0, 3.0, 0.5, 1.5, 4.0, 5.0, 7.0};
			ratio = kRatios[static_cast<int>(rnd() * 8) % 8];
			ratio2 = kRatios[static_cast<int>(rnd() * 8) % 8];
			comb = 2 + static_cast<int>(rnd() * 5);
		}
		void spectrum(int k, double x, std::vector<std::complex<double>>& spec, std::vector<std::complex<double>>& work) {
			const double kTwoPi = 6.283185307179586;
			switch (k) {
				case GK_FORMANT: {
					const double m = x * a;
					double f3[3], bw[3], g3[3] = {1.0, 0.6, 0.3};
					for (int i = 0; i < 3; i++) {
						f3[i] = Bank::lerp(fq[0][i], fq[1][i], m) * (1.0 + 0.4 * (x - 0.5) * a);
						bw[i] = (60.0 + 260.0 * b) * (1.0 + i * 0.5);
					}
					// the formants of a voice at 110 Hz on a saw
					Bank::fromAmps([&](int h) { return (1.0 / h) * (0.05 + Bank::formants(110.0 * h, f3, bw, g3, 3)); }, spec);
					break;
				}
				case GK_FM: {
					const double idx = x * (0.5 + 9.5 * a), fb = 1.5 * b;
					Bank::fromTime(
					    [&](double p) {
						    const double m2 = std::sin(kTwoPi * ratio2 * p);
						    const double m = std::sin(kTwoPi * ratio * p + fb * m2);
						    return std::sin(kTwoPi * p + idx * m);
					    },
					    spec, work);
					break;
				}
				case GK_HARMONIC: {
					const double centre = 1.0 + x * 40.0, width = 1.0 + 20.0 * a;
					const int cut = b > 0.05 ? comb : 0;
					Bank::fromAmps(
					    [&](int h) {
						    if (cut && h > 1 && h % cut == 0)
							    return 0.0;
						    const double d = (h - centre) / width;
						    return (h == 1 ? 0.5 : 0.0) + std::exp(-0.5 * d * d) / std::sqrt(static_cast<double>(h));
					    },
					    spec);
					break;
				}
				default: {  // ADDITIV
					Bank::fromAmps([&](int h) { return Bank::lerp(amp0[h], amp1[h], x); }, spec);
					break;
				}
			}
		}
	};
};

}  // namespace onde
