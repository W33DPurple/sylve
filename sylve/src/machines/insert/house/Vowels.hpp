#pragma once
// Three formants of a tenor singing A, E, I, O, U (the tables of the Csound
// manual, "Formant values"): frequency, level, bandwidth. Read by VOWEL (house/
// Filters.hpp), FORET's filter VOWEL and the VOWEL of the common list
// (racine/ExtraFilters.hpp).
namespace housefx {

struct Formant {
	float hz[3], amp[3], bw[3];
};
constexpr Formant kVowels[5] = {
	{{650.f, 1080.f, 2650.f}, {1.f, 0.501f, 0.447f}, {80.f, 90.f, 120.f}},   // A
	{{400.f, 1700.f, 2600.f}, {1.f, 0.200f, 0.251f}, {70.f, 80.f, 100.f}},   // E
	{{290.f, 1870.f, 2800.f}, {1.f, 0.178f, 0.126f}, {40.f, 90.f, 100.f}},   // I
	{{400.f, 800.f, 2600.f}, {1.f, 0.316f, 0.251f}, {40.f, 80.f, 100.f}},    // O
	{{350.f, 600.f, 2700.f}, {1.f, 0.100f, 0.141f}, {40.f, 60.f, 100.f}},    // U
};

}  // namespace housefx
