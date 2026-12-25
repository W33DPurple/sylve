#pragma once
// The eight progressions of Push Chords, and the names of its buttons. Pure
// C++17, no Rack dependency, so that tests/test_surfaces.cpp drives it.
//
// A progression is recorded by holding its button of the lower row and playing
// chords: the first chord replaces what the progression held. What it held is
// kept, and Undo brings it back.
//
// AS PLAYED. Each chord keeps how hard its pad was hit and how far pressure
// grew it. While the clock runs it also keeps its place: the chords start on
// the beat nearest to where they were played (a beat apart at least), a chord
// lasts until the next one, the last one until the button comes up, and the
// whole is a round number of bars. With the latch off, the moment the hand let
// go is kept too. With the clock stopped there is no time to keep: one bar a
// chord, as ever.
#include "../core/Guide.hpp"
#include "../core/Undo.hpp"

#include <cstdint>

namespace chordsbank {

constexpr int kProgressions = 8;
constexpr int kProgressionMax = 16;

/// One chord of a progression. A chord recorded by hand is a degree and a
/// flavour that last one bar; the rest is what the generative player
/// (ChordsGen.hpp) adds when a path is captured.
struct Step {
	int8_t degree;  // 0..7 (the pad column); -1 = a rest
	int8_t flavor;  // theory::ChordFlavor (the pad row)
	int16_t ticks = core::kTicksPer16Steps;  // until the next step
	/// 0 = it rings until the next step. > 0: let go after that many ticks
	/// when the latch is off (a pad the hand released). < 0: let go after
	/// -gate ticks whatever the latch (Density cut it short).
	int16_t gate = 0;
	int8_t oct = 0;   // octaves up or down
	int8_t inv = 0;   // > 0: that many of the lowest voices an octave up; < 0: the highest ones down
	int8_t wide = 0;  // theory::spread() on top
	uint8_t vel = 0;  // 1..127 as played; 0 = from the strip (Energy)
	int8_t tens = 0;  // tension notes the pressure of the hand added (0..2)
	bool rest() const { return degree < 0; }
};
struct Progression {
	Step step[kProgressionMax] = {};
	int len = 0;
};

struct Bank {
	Progression prog[kProgressions];
	core::UndoSlot<Progression> undo;
	int recording = -1;  // the button held
	int recorded = 0;    // chords played while it is held
	bool timed = false;  // the clock ran at the first chord: the places are kept
	int64_t firstTick = 0;
	int lastOnset = 0;   // ticks from the first chord to the last one, on the beat

	static constexpr int kBeat = core::kPPQN;
	/// (lot2012 mesure) The beat a timed chord lands on: the rack's (a dotted
	/// quarter in 6/8 and 12/8), a quarter otherwise; kBeat in 4/4.
	static int beatGrid() {
		const int b = core::meter::beatTicks();
		return b % kBeat == 0 ? kBeat : b;
	}
	static constexpr int kStepMaxTicks = 16 * core::kTicksPer16Steps;

	/// A button of the lower row goes down.
	void hold(int i) {
		recording = i;
		recorded = 0;
		timed = false;
	}
	/// The step before `onset` (ticks from the first chord) ends there.
	void closeLast(Progression& p, int onset) {
		Step& last = p.step[recorded - 1];
		int ticks = onset - lastOnset;
		last.ticks = static_cast<int16_t>(ticks > kStepMaxTicks ? kStepMaxTicks : ticks);
		if (last.gate >= last.ticks)
			last.gate = 0;  // held to the next chord: it rings until then
		lastOnset = onset;
	}
	/// A chord played while a button is held. False when it was not recorded.
	/// `vel`: how the pad was hit (0 = not known). `running`: the clock runs,
	/// `tick` says when. A rest is degree -1 (Delete while the button is held).
	bool record(int degree, int flavor, int vel = 0, int64_t tick = 0, bool running = false) {
		if (recording < 0 || recording >= kProgressions || recorded >= kProgressionMax)
			return false;
		Progression& p = prog[recording];
		if (recorded == 0) {
			if (degree < 0)
				return false;  // a rest is never first
			if (p.len > 0)
				undo.keep(recording, p, "progression %d replaced", recording + 1);
			p.len = 0;
			timed = running;
			firstTick = tick;
			lastOnset = 0;
		}
		else if (timed) {
			// (lot2012 mesure) on the beat of the rack's meter (a dotted quarter
			// in 6/8 and 12/8; a quarter in 4/4, as before)
			const int beat = beatGrid();
			int onset = static_cast<int>(((tick - firstTick) + beat / 2) / beat) * beat;
			if (onset < lastOnset + beat)
				onset = lastOnset + beat;
			closeLast(p, onset);
		}
		else if (degree < 0)
			return false;  // no time kept: a rest has no length
		Step st = {static_cast<int8_t>(degree), static_cast<int8_t>(flavor)};
		st.ticks = static_cast<int16_t>(core::meter::ticksPerBar());  // one bar of the rack's meter (lot2012 mesure)
		st.vel = static_cast<uint8_t>(vel < 0 ? 0 : (vel > 127 ? 127 : vel));
		p.step[recorded] = st;
		p.len = ++recorded;
		return true;
	}
	/// The hand let go of the chord recorded last while the latch is off: the
	/// silence that follows is part of what was played.
	void released(int64_t tick) {
		if (recording < 0 || recorded == 0 || !timed)
			return;
		Step& last = prog[recording].step[recorded - 1];
		int held = static_cast<int>(tick - firstTick) - lastOnset;
		if (!last.rest())
			last.gate = static_cast<int16_t>(held < 1 ? 1 : (held > kStepMaxTicks ? kStepMaxTicks : held));
	}
	/// Pressure grew the chord recorded last by `boost` tension notes.
	void grown(int boost) {
		if (recording < 0 || recorded == 0)
			return;
		Step& last = prog[recording].step[recorded - 1];
		if (boost > last.tens)
			last.tens = static_cast<int8_t>(boost > 2 ? 2 : boost);
	}
	/// The button comes up. True when it was a tap (nothing was recorded):
	/// play or stop the progression. `tick`: when (the last chord ends here,
	/// the whole rounded to the bar).
	bool release(int i, int64_t tick = 0) {
		if (recording != i)
			return false;
		if (recorded > 0 && timed) {
			int bar = core::meter::ticksPerBar();  // the rack's bar (lot2012 mesure)
			int end = static_cast<int>(tick - firstTick);
			int total = ((end + bar / 2) / bar) * bar;
			if (total < bar)
				total = bar;
			while (total < lastOnset + beatGrid())
				total += bar;
			closeLast(prog[i], total);
		}
		recording = -1;
		return recorded == 0;
	}
	/// Delete + a button: the progression is emptied (Undo brings it back).
	/// False when it held nothing.
	bool clear(int i) {
		if (i < 0 || i >= kProgressions || prog[i].len == 0)
			return false;
		undo.keep(i, prog[i], "progression %d cleared", i + 1);
		prog[i] = Progression();
		return true;
	}
	int firstUsed() const {
		for (int i = 0; i < kProgressions; i++)
			if (prog[i].len > 0)
				return i;
		return -1;
	}
	int firstFree() const {
		for (int i = 0; i < kProgressions; i++)
			if (prog[i].len == 0)
				return i;
		return -1;
	}
	/// The Undo button. False when there is nothing to take back.
	bool undoPress() { return undo.armed && undo.swap(prog[undo.index]); }
};

enum ArpMode { ArpOff = 0, ArpUp, ArpDown, ArpUpDown, ArpRandom };
constexpr const char* kArpRateNames[3] = {"1/8", "1/16", "1/32"};

/// The names of the buttons of the plain layer (Select held: core/Guide.hpp).
/// The Shift layer is the generative player's (ChordsGen.hpp). `gen`: the
/// progression that plays is the material of the generative player.
inline void legend(core::Legend& l, bool shiftLayer, const Bank& b, int playing, bool latch, int arpMode, int arpRate, bool gen = false) {
	if (shiftLayer)
		return;
	char name[9];
	for (int i = 0; i < kProgressions; i++) {
		std::snprintf(name, sizeof(name), "PROG %d", i + 1);
		if (b.recording == i)
			l.setLower(i, name, "REC");
		else if (playing == i)
			l.setLower(i, name, gen ? "gen" : "play");
		else if (b.prog[i].len > 0)
			l.setLowerF(i, name, "%d ch", b.prog[i].len);
		else
			l.setLower(i, name, "empty");
	}
	static const char* const kArp[5] = {"", "ARP UP", "ARP DOWN", "ARP U/D", "ARP RND"};
	l.setScene(0, "LATCH", latch ? "on" : "off");
	for (int m = ArpUp; m <= ArpRandom; m++)
		l.setScene(m, kArp[m], arpMode == m ? "on" : "");
	for (int r = 0; r < 3; r++) {
		std::snprintf(name, sizeof(name), "ARP %s", kArpRateNames[r]);
		l.setScene(5 + r, name, arpRate == r ? "on" : "");
	}
	l.setHint("row: tap = play / stop, hold + chords = record (Undo brings back)");
	l.setHint2("Delete + row = clear it   Shift + row 1-3 = GEN, RE-ROLL, CAPTURE");
}

}  // namespace chordsbank
