#pragma once
// (lot 6, effets) TRIECHO: a note comes back as an arpeggio, in time and in the scale. Three
// echoes, each at its own moment and its own degree of Core's key; SPIRAL sends them round
// through their pitch again. DUOSHIFT has two pitches in semitones on one time, PITCH's
// HARMONY no time at all (tests/moteurs/x2612_voisins.cpp).
//
// After the Hedra of Meris; its manual (ref/moteurs/triecho/SOURCES.md): three voices, an
// interval each, in a key and a scale; a Time Division each, "a fraction of the main tempo";
// Pitch Feedback on, "the repeats are recycled through the pitch shifters", off, "the
// repeats are mixed in after the pitch shifting"; glide; a swell. (est.): eight chords and
// five rhythms chosen here in place of nine knobs, the detector (PITCH's), the splice.
#include "../sons4/Pitch.hpp"
#include "Common.hpp"

namespace ins29 {
constexpr int kTriChords = 8, kTriWalks = 5, kTriTimes = 9;
constexpr const char* kLabelsTriChord[kTriChords] = {"TRIAD", "OPEN", "DOWN", "UNDER", "SUS", "SEVENTH", "OCTAVES", "CLOSE"};
constexpr const char* kLabelsTriWalk[kTriWalks] = {"EVEN", "GALLOP", "3+3+2", "BLOCK", "LATE"};
constexpr const char* kLabelsTriTime[kTriTimes] = {"1/32", "1/16T", "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/4D", "1/2"};

struct TriEchoFx {
	static constexpr int kHeard = 1024;  // the notes heard, one every 6 ms
	Ring m;
	Knobs<8> k;
	Shift voice[3];
	sons4::PeriodDetector det;
	float sr = 48000.f, dip = 1.f, semis[3] = {}, lp[2] = {}, swell = 1.f, env = 0.f, heard[kHeard] = {}, base = 0.f, mixS = 0.f, ratio[3] = {1.f, 1.f, 1.f}, noteOf[3] = {-1.f, -1.f, -1.f}, toOf[3] = {};
	int keyOf[3] = {-1, -1, -1};
	double unit = 0.0, place[4] = {};
	int timeAt = -1, wayAt = -1;
	int hop = 0, head = 0;
	float damp = 1.f;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		m.prepare(5.4f, sr);
		det.setSampleRate(sr);
		damp = poleOf(5200.f, sr);
		reset();
	}
	void reset() {
		m.clear();
		k.reset();
		det.reset();
		for (int i = 0; i < 3; i++) {
			voice[i].reset();
			semis[i] = 0.f;
			ratio[i] = 1.f;
			keyOf[i] = -1;
		}
		std::fill(heard, heard + kHeard, 1e6f);
		lp[0] = lp[1] = env = base = 0.f;
		dip = swell = 1.f;
		unit = 0.0;
		for (double& x : place)
			x = 0.0;
		mixS = 0.f;
		hop = head = 0;
	}
	/// q: TIME, CHORD, WALK, REPEATS, SPIRAL, SWELL, SPREAD, LEVEL.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		constexpr float lens[kTriTimes] = {0.125f, 1.f / 6.f, 0.25f, 1.f / 3.f, 0.5f, 0.75f, 1.f, 1.5f, 2.f};
		constexpr float walks[kTriWalks][4] = {{1.f, 2.f, 3.f, 4.f}, {0.5f, 1.f, 2.f, 3.f}, {1.5f, 3.f, 4.f, 8.f}, {1.f, 1.f, 1.f, 2.f}, {2.f, 3.f, 3.5f, 4.f}};
		constexpr int8_t steps[kTriChords][3] = {{2, 4, 7}, {4, 7, 9}, {7, 4, 2}, {-3, -5, -7}, {3, 4, 7}, {2, 4, 6}, {7, 14, 7}, {1, 2, 4}};
		const float* walk = walks[pos(q[2], kTriWalks)];
		const int8_t* deg = steps[pos(q[1], kTriChords)];
		double want = lens[pos(q[0], kTriTimes)] * 60.0 / clampf(c.bpm, 20.f, 400.f) * sr;
		while (want * walk[3] > 5.2 * sr)
			want *= 0.5;
		// Another time, another walk: the voices go down, then come back at their new places.
		// The tempo that moves (a ramp, a clock followed): the places slide to theirs, 2 % at most.
		const double now = want * walk[3];
		const int time = pos(q[0], kTriTimes), way = pos(q[2], kTriWalks);
		const bool first = place[3] <= 0.0, other = !first && (time != timeAt || way != wayAt || std::fabs(now - unit) > 0.02 * unit);
		dip += ((other ? 0.f : 1.f) - dip) * std::min(1.f, 1.f / (0.004f * sr));
		if (first || (other && dip < 0.01f)) {
			unit = now;
			timeAt = time;
			wayAt = way;
			for (int i = 0; i < 4; i++)
				place[i] = want * walk[i];
			if (!first)
				dip = 0.f;
		}
		else if (!other) {
			unit = now;
			for (int i = 0; i < 4; i++) {
				const double far = want * walk[i] - place[i];
				if (far != 0.0)
					place[i] = std::fabs(far) <= 0.02 ? want * walk[i] : place[i] + (far > 0.0 ? 0.02 : -0.02);
			}
		}
		det.feed(0.5f * (l + r));
		if (++hop >= static_cast<int>(0.006f * sr)) {
			hop = 0;
			head = (head + 1) & (kHeard - 1);
			heard[head] = det.voiced && det.period > 1.f ? sons4::hzToSemis(sr / det.period) : 1e6f;
		}
		// The degree each voice is at: from the note that was played then, or from the root.
		float y[2] = {};
		const float root = static_cast<float>(c.root), pan = 0.9f * k[6];
		for (int i = 0; i < 3; i++) {
			const int ago = static_cast<int>(place[i] / (0.006 * sr));
			const float note = heard[(head - std::min(ago, kHeard - 1)) & (kHeard - 1)];
			const int key = (c.mood * 12 + c.root) * 64 + deg[i] + 32;
			if (note != noteOf[i] || key != keyOf[i]) {
				noteOf[i] = note;
				keyOf[i] = key;
				toOf[i] = static_cast<float>(sons4::scaleInterval(note > 1e5f ? root : note, deg[i], c.root, c.mood));
			}
			const float to = toOf[i];
			if (semis[i] != to) {
				semis[i] += (to - semis[i]) * std::min(1.f, 1.f / (0.004f * sr));
				if (std::fabs(to - semis[i]) < 0.002f)
					semis[i] = to;
				ratio[i] = std::exp2(semis[i] / 12.f);
			}
			float a, b;
			voice[i].read(m, place[i], ratio[i], sr, a, b, semis[i] > 0.f ? 0.045f : 0.06f);
			constexpr float loud[3] = {0.95f, 0.85f, 0.76f}, side[3] = {-1.f, 1.f, 0.f};
			const float p = pan * side[i];
			y[0] += loud[i] * a * std::min(1.f, 1.f - p);
			y[1] += loud[i] * b * std::min(1.f, 1.f + p);
		}
		// SWELL: each note blooms in the echo instead of striking it.
		const float a = std::max(std::fabs(l), std::fabs(r));
		env = a > env ? a : env * (1.f - 1.f / (0.05f * sr));
		if (a >= env && env > 1.6f * base + 0.01f)
			swell = 0.f;
		base += (env - base) * std::min(1.f, 1.f / (0.04f * sr));
		swell = std::min(1.f, swell + 1.f / ((0.002f + 0.5f * k[5]) * sr));
		const float open = 1.f - std::min(1.f, 12.f * k[5]) * (1.f - swell * swell);
		// The way back: through the pitches again, or the notes as they were.
		const bool spiral = q[4] > 0.5f;
		const double w = static_cast<double>(m.w) - 3.0;
		const float fb = 0.86f * k[3];
		mixS += ((spiral ? 1.f : 0.f) - mixS) * std::min(1.f, 1.f / (0.02f * sr));
		float back[2];
		for (int e = 0; e < 2; e++) {
			const float plain = m.cubic(w - place[3], e), turned = 0.72f * y[e];
			lp[e] += damp * (dip * (plain + mixS * (turned - plain)) - lp[e]);
			back[e] = sons4::softLimit(fb * lp[e], 7.f);
		}
		m.put(open * l + back[0], open * r + back[1]);
		const float g = 0.95f * dip * k[7];
		l += g * y[0];
		r += g * y[1];
		if (mono)
			r = l = 0.5f * (l + r);
	}
};
}  // namespace ins29
