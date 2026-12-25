// The eight ZONEs of the Mimeophon, the RATE law inside a zone, and the
// divisions and multiples of the TEMPO input. Free of <rack.hpp>.
//
// Sources (ref/SOURCES.md):
//   [Manual]  ref/mimeophon-manual-2.pdf (Make Noise, firmware up to mp86)
//   [Erbe]    ref/perfectcircuit-erbe-interview.txt (Tom Erbe, Perfect Circuit)
//
// The firmware is closed: this is a clone of the behaviour the manual
// describes. Each choice the manual does not settle is marked (est.).
#pragma once
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846  // not in strict C++17 on MinGW
#endif

namespace mimeo {

constexpr int kZones = 8;

/** The longest repeat of each zone, in seconds [Manual p.10]:
  Zone 0: 1.3ms to 20.4ms        Zone 4: 326.5ms to 1.306s
  Zone 1: 20.4ms to 81.6ms       Zone 5: 653.1ms to 2.612s
  Zone 2: 81.6ms to 326.5ms      Zone 6: 1.306s to 5.225s
  Zone 3: 163.3ms to 653.1ms     Zone 7: 2.612s to 41.796s
The table is exactly 900 samples at 44.1 kHz (20.408 ms) times 1, 4, 16, 32,
64, 128, 256 and 2048: every printed value is that product, rounded. That the
hardware runs at 44.1 kHz is our inference from it (est.); the module runs at
the sample rate of Rack and keeps the times in seconds. */
inline double zoneMaxSeconds(int z) {
	static const double mult[kZones] = {1, 4, 16, 32, 64, 128, 256, 2048};
	z = std::max(0, std::min(kZones - 1, z));
	return 900.0 / 44100.0 * mult[z];
}

/** "The shortest Rate for each Zone is 1/4 the delay time of the longest Rate,
with the exception of Zones 0 and 7, whose shortest Rates are 1/16 the time"
[Manual p.10]. */
inline double zoneSpan(int z) {
	return (z == 0 || z == kZones - 1) ? 16.0 : 4.0;
}

inline double zoneMinSeconds(int z) {
	return zoneMaxSeconds(z) / zoneSpan(z);
}

/** The geometric centre of a zone's range. */
inline double zoneCentreSeconds(int z) {
	return zoneMaxSeconds(z) / std::sqrt(zoneSpan(z));
}

/** RATE sets the frequency of the repeats [Manual p.8, p.11]: clockwise is a
higher rate, so a shorter repeat (the Karplus patch turns RATE fully clockwise
in Zone 0 for the highest string [Manual p.18]). Between the two ends of the
zone the law is exponential (est.: the manual gives only the two ends; an
exponential law spreads the octaves of Zone 0 evenly over the travel). */
inline double rateSeconds(int z, double rate) {
	rate = std::max(0.0, std::min(1.0, rate));
	return zoneMaxSeconds(z) * std::pow(zoneSpan(z), -rate);
}

/** The thirteen divisions and multiples of the TEMPO, from fully
counter-clockwise to fully clockwise [Manual p.13], as multipliers of the
repeat time: "x2" at the left, "/2" at the right. We read "x2" as twice the
time (half the rate), so that the knob keeps its direction when a clock is
patched (est.: the manual does not say whether x and / apply to the rate or to
the time). */
constexpr int kRatios = 13;
inline double tempoRatio(int i) {
	static const double r[kRatios] = {
		2.0, 1.75, 5.0 / 3.0, 1.5, 4.0 / 3.0, 1.25, 1.0,
		1.0 / 1.25, 1.0 / (4.0 / 3.0), 1.0 / 1.5, 1.0 / (5.0 / 3.0), 1.0 / 1.75, 0.5};
	return r[std::max(0, std::min(kRatios - 1, i))];
}

/** Where 1/1 sits on the RATE travel: "about 12:30" [Manual p.13], 15 degrees
past the centre of a 300 degree knob. */
constexpr double kUnityRate = 0.55;

/** The ratio a RATE value chooses when clocked: the knob is read as an
exponential sweep from x2 (left) through 1/1 (12:30) to /2 (right) and the
nearest ratio of the table, in octaves, is taken (est.: the manual lists the
ratios in order but not where each begins). */
inline int tempoRatioIndex(double rate) {
	rate = std::max(0.0, std::min(1.0, rate));
	double oct = rate < kUnityRate ? 1.0 - rate / kUnityRate : -(rate - kUnityRate) / (1.0 - kUnityRate);
	int best = 0;
	double bestD = 1e9;
	for (int i = 0; i < kRatios; i++) {
		double d = std::fabs(std::log2(tempoRatio(i)) - oct);
		if (d < bestD) {
			bestD = d;
			best = i;
		}
	}
	return best;
}

/** "When a Tempo is read, the 1/1 setting will be found at about 12:30 on the
Rate control on the Zone most appropriate to the Tempo. Other Zones will be
divided or multiplied by powers of 2" [Manual p.13]. The most appropriate zone
is the one whose range is centred nearest the clock period, in octaves (est.);
the others follow the ratios of their ranges, which are powers of 2 [Manual
p.10]. Returns the time of 1/1 in zone `z` for a clock of period `period`. */
inline double tempoUnitySeconds(int z, double period) {
	int best = 0;
	double bestD = 1e9;
	for (int k = 0; k < kZones; k++) {
		double d = std::fabs(std::log2(period / zoneCentreSeconds(k)));
		if (d < bestD) {
			bestD = d;
			best = k;
		}
	}
	return period * zoneCentreSeconds(z) / zoneCentreSeconds(best);
}

/** The TEMPO input "has a usable range of 0.25Hz to 50Hz" [Manual p.13]. */
constexpr double kTempoMinPeriod = 1.0 / 50.0;
constexpr double kTempoMaxPeriod = 4.0;

}  // namespace mimeo
