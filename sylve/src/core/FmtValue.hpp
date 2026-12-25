#pragma once
// (corr surface, B4 / T9, 14/12) One way to write a value under its encoder, on
// every home machine: the unit when the engine knows it (ms, s, Hz, kHz, dB, st),
// a percent for the rest (no more bars "####...", gauges "==  70" or dials 0-10).
// Eight characters at most (push::kDisplayColumnWidth), nothing allocated, no Rack.
// The models: the old Push modules ("0.75s", "+0 st"), FORET ("152ms", "80%").
#include <cmath>
#include <cstddef>
#include <cstdio>

namespace core {

enum FmtKind : unsigned char {
	FMT_PCT,  // 0..1           -> "0%" .. "100%"
	FMT_BIP,  // -1..1          -> "-100%" .. "+100%"
	FMT_MS,   // milliseconds   -> "0.5ms", "152ms", "1.20s", "12.5s"
	FMT_S,    // seconds        -> the same
	FMT_HZ,   // hertz          -> "0.25Hz", "440Hz", "4.7kHz"
	FMT_DB,   // decibels       -> "-6.0dB", "+1.5dB"
	FMT_ST,   // semitones      -> "+7st", "-12st"
};

/// `v` written in `kind`, 8 characters at most.
inline void fmtValue(FmtKind kind, float v, char* out, size_t size) {
	if (!size)
		return;
	if (!std::isfinite(v))
		v = 0.f;
	switch (kind) {
		case FMT_PCT: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case FMT_BIP:  // under 1 % from the centre: "+0%" (a range of 0-127 has no exact centre)
			std::snprintf(out, size, "%+d%%", std::fabs(v) < 0.01f ? 0 : static_cast<int>(std::lround(v * 100.f)));
			break;
		case FMT_S: v *= 1000.f;  // fall through: in ms
		/* fallthrough */
		case FMT_MS:
			if (v < 0.05f)  // nothing: "0ms", as FORET writes it
				std::snprintf(out, size, "0ms");
			else if (v < 9.95f)
				std::snprintf(out, size, "%.1fms", static_cast<double>(v));
			else if (v < 999.5f)
				std::snprintf(out, size, "%.0fms", static_cast<double>(v));
			else if (v < 9995.f)
				std::snprintf(out, size, "%.2fs", static_cast<double>(v / 1000.f));
			else
				std::snprintf(out, size, "%.1fs", static_cast<double>(v / 1000.f));
			break;
		case FMT_HZ:
			if (v < 9.995f)
				std::snprintf(out, size, "%.2fHz", static_cast<double>(v));
			else if (v < 999.5f)
				std::snprintf(out, size, "%.0fHz", static_cast<double>(v));
			else
				std::snprintf(out, size, "%.1fkHz", static_cast<double>(v / 1000.f));
			break;
		case FMT_DB: std::snprintf(out, size, "%+.1fdB", static_cast<double>(v)); break;
		case FMT_ST: std::snprintf(out, size, "%+dst", static_cast<int>(std::lround(v))); break;
	}
	if (size > 9)
		out[8] = 0;
}

}  // namespace core
