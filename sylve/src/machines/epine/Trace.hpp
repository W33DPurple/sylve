#pragma once
// ÉPINE (lot 16): what each pad last sounded like, for the panel: its wave (the lowest and the
// highest of each column) and its note. Written as the voices play, on the audio thread; the
// surface hands the panel a copy of the pad chosen. Nothing here goes back into the sound.
#include "Params.hpp"

#include <cmath>
#include <cstdint>

namespace epine {

constexpr int kTraceCols = 96;
struct Trace {
	int8_t lo[kTraceCols] = {}, hi[kTraceCols] = {};  // 127 = 8 V
	int8_t note[kTraceCols] = {};                     // semitones over 20 Hz; -1: no note
	uint8_t n = 0;          // columns written
	uint8_t now = 0;        // the one being written (0: silent)
	float column = 0.f;     // seconds
	float body = 0.f;       // seconds of LENGTH: what the lines are drawn along
	float seconds() const { return column * static_cast<float>(n); }
};

/// One voice's pen.
struct Tracer {
	Trace* to = nullptr;
	uint32_t order = 0;
	int left = 0, step = 1, col = 0;
	float lo = 0.f, hi = 0.f;
	void start(Trace& t, uint32_t ord, int total, float sr) {
		to = &t;
		order = ord;
		// The pad struck again before its end: the wave of before stays under the pen.
		const int per = total / 72 + 1;
		const float column = static_cast<float>(per) / sr;
		if (std::fabs(column - t.column) > 0.02f * column || t.n > kTraceCols)
			t.n = 0;
		t.column = column;
		t.body = static_cast<float>(total) / sr;
		step = left = per;
		col = 0;
		t.now = 0;
		lo = hi = 0.f;
	}
	void feed(float x, float hz) {
		if (!to)
			return;
		lo = x < lo ? x : lo;
		hi = x > hi ? x : hi;
		if (--left > 0)
			return;
		Trace& t = *to;
		if (col >= kTraceCols) {  // a tail longer than the picture: twice as wide a column
			for (int i = 0; i < kTraceCols / 2; i++) {
				t.lo[i] = t.lo[2 * i] < t.lo[2 * i + 1] ? t.lo[2 * i] : t.lo[2 * i + 1];
				t.hi[i] = t.hi[2 * i] > t.hi[2 * i + 1] ? t.hi[2 * i] : t.hi[2 * i + 1];
				t.note[i] = t.note[2 * i];
			}
			col = kTraceCols / 2;
			t.n = static_cast<uint8_t>(col);
			step *= 2;
			t.column *= 2.f;
		}
		auto v8 = [](float v) { const float q = v * (127.f / 8.f); return static_cast<int8_t>(q < -127.f ? -127.f : (q > 127.f ? 127.f : q)); };
		t.lo[col] = v8(lo);
		t.hi[col] = v8(hi);
		t.note[col] = static_cast<int8_t>(hz > 20.f ? std::fmin(126.f, 17.3123405f * std::log(hz / 20.f)) : -1.f);
		col++;
		if (col > t.n)
			t.n = static_cast<uint8_t>(col);
		t.now = static_cast<uint8_t>(col);
		left = step;
		lo = hi = x;
	}
	/// The voice is over, or another sound takes it.
	void stop(bool whole) {
		if (!to)
			return;
		if (whole)
			to->n = static_cast<uint8_t>(col);
		to->now = 0;
		to = nullptr;
	}
};

}  // namespace epine
