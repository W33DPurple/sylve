#pragma once
// (lot1512 liste, 19) The key of a sound (a sample of FORET): a chromagram over three
// octaves and a half (Goertzel at the notes C2..B5, the first seconds), compared to the
// Krumhansl-Kessler profiles of the 24 keys. Pure C++17, off the audio thread (the
// loader). tests/test_lot1512_liste_key.cpp.
#include <cmath>
#include <cstdio>

namespace core {

struct KeyGuess {
	int root = -1;        // 0 = C, -1 = none found (a drum, noise, too short)
	bool minor = false;
	float confidence = 0.f;  // the best key's correlation less the second's
};
constexpr float kKeySure = 0.02f;  // under it: no key said

/// The key of `n` mono samples at `rate` (the first `seconds` of them).
inline KeyGuess detectKey(const float* x, int n, float rate, float seconds = 8.f) {
	KeyGuess g;
	if (!x || n < 2 || rate <= 0.f)
		return g;
	const int len = static_cast<int>(std::fmin(static_cast<float>(n), seconds * rate));
	if (len < static_cast<int>(0.25f * rate))
		return g;
	// Decimated by 4 above 32 kHz (the notes stay under 1 kHz): a quarter of the work.
	const int dec = rate > 32000.f ? 4 : (rate > 16000.f ? 2 : 1);
	const float r = rate / static_cast<float>(dec);
	double chroma[12] = {};
	double total = 0.0;
	for (int midi = 36; midi < 84; midi++) {
		const double hz = 440.0 * std::pow(2.0, (midi - 69) / 12.0);
		const double w = 2.0 * 3.14159265358979 * hz / r, c = 2.0 * std::cos(w);
		// blocks of ~0.1 s, their powers summed (the note's energy wherever it plays)
		const int block = static_cast<int>(0.1f * r);
		double s1 = 0.0, s2 = 0.0, e = 0.0;
		int k = 0;
		for (int i = 0; i < len; i += dec) {
			double v = 0.0;
			for (int j = 0; j < dec && i + j < len; j++)
				v += x[i + j];
			v /= dec;
			const double s0 = v + c * s1 - s2;
			s2 = s1;
			s1 = s0;
			if (++k >= block) {
				e += s1 * s1 + s2 * s2 - c * s1 * s2;
				s1 = s2 = 0.0;
				k = 0;
			}
		}
		chroma[midi % 12] += e;
		total += e;
	}
	if (!(total > 1e-9))
		return g;
	static const double kMaj[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
	static const double kMin[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
	auto corr = [&](const double* prof, int root) {
		double mx = 0.0, my = 0.0;
		for (int i = 0; i < 12; i++) {
			mx += chroma[i];
			my += prof[i];
		}
		mx /= 12.0;
		my /= 12.0;
		double sxy = 0.0, sxx = 0.0, syy = 0.0;
		for (int i = 0; i < 12; i++) {
			const double a = chroma[(i + root) % 12] - mx, b = prof[i] - my;
			sxy += a * b;
			sxx += a * a;
			syy += b * b;
		}
		return sxx > 0.0 && syy > 0.0 ? sxy / std::sqrt(sxx * syy) : 0.0;
	};
	double best = -2.0, second = -2.0;
	for (int m = 0; m < 2; m++)
		for (int root = 0; root < 12; root++) {
			const double v = corr(m ? kMin : kMaj, root);
			if (v > best) {
				second = best;
				best = v;
				g.root = root;
				g.minor = m == 1;
			}
			else if (v > second)
				second = v;
		}
	g.confidence = static_cast<float>(best - second);
	if (best < 0.5 || g.confidence < kKeySure)
		g = KeyGuess();
	return g;
}

/// "Am", "F#" (empty when none).
inline void keyName(const KeyGuess& g, char* out, int size) {
	static const char* const kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
	if (size <= 0)
		return;
	if (g.root < 0)
		out[0] = 0;
	else
		std::snprintf(out, static_cast<size_t>(size), "%s%s", kNames[g.root % 12], g.minor ? "m" : "");
}
/// The semitones (-6..+5) that bring a key of tonic `root` (minor or not) onto a scale of
/// tonic `to` (minor or not): the tonics together, or a minor onto the relative major.
inline int keyShift(int root, bool minor, int to, bool toMinor) {
	int from = root;
	if (minor && !toMinor)
		from = (root + 3) % 12;  // its relative major
	else if (!minor && toMinor)
		from = (root + 9) % 12;  // its relative minor
	return ((to - from) % 12 + 18) % 12 - 6;
}

}  // namespace core
