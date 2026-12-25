// The factory presets of the module: twelve voices written for it (none is a
// Yamaha voice, none is transcribed from one). tools/make_presets.cpp writes
// them as Rack presets in presets/Fm7, tools/render.cpp plays some of them,
// and the tests check them.
//
// Reminders for whoever edits them:
//   - an output level of 99 on a modulator is a modulation index of 4 pi;
//     8 less halves it (91: 6.3, 83: 3.1, 75: 1.6, 67: 0.8);
//   - a decay rate of 50 is 72 dB/s, and 15 more is 8 times faster
//     (65: 360 dB/s, 80: 2000 dB/s);
//   - a level of 90 is 6 dB down, 80 is 13.5 dB, 70 is 21 dB, 50 is 36 dB.
#pragma once
#include "dsp/Params.hpp"

#include <vector>

namespace fm7 {

struct Preset {
	const char* file;  // name in Rack's preset menu
	Patch patch;
};

struct OpSpec {
	int coarse, fine, detune;  // detune -7..+7
	int level;
	int r1, r2, r3, r4, l1, l2, l3, l4;
};

inline void setOp(Patch& p, int number, const OpSpec& s) {
	OpPatch& o = p.op[number - 1];
	o.coarse = (uint8_t) s.coarse;
	o.fine = (uint8_t) s.fine;
	o.detune = (uint8_t) (s.detune + 7);
	o.outputLevel = (uint8_t) s.level;
	const int rates[4] = {s.r1, s.r2, s.r3, s.r4}, levels[4] = {s.l1, s.l2, s.l3, s.l4};
	for (int i = 0; i < 4; i++) {
		o.rate[i] = (uint8_t) rates[i];
		o.level[i] = (uint8_t) levels[i];
	}
}

inline Patch named(const char* name, int algorithm, int feedback) {
	Patch p;
	std::snprintf(p.name, sizeof(p.name), "%-10.10s", name);
	p.algorithm = (uint8_t) (algorithm - 1);
	p.feedback = (uint8_t) feedback;
	p.op[0].outputLevel = 0;
	return p;
}

/** Tight, every note the same: the oscillators restart with each note (key
sync), no velocity, no LFO. Algorithm 1: operator 1 is the body, opened for
30 ms by operator 2; operator 3 is the mid-range under a chain of three
modulators, the last two a click of a few milliseconds. */
inline Patch rollingBass1() {
	Patch p = named("ROLL BASS1", 1, 4);
	setOp(p, 1, {1, 0, 0, 95, 99, 62, 40, 82, 99, 88, 0, 0});
	setOp(p, 2, {1, 0, 0, 80, 99, 72, 55, 80, 99, 70, 40, 0});
	setOp(p, 3, {1, 0, 0, 88, 99, 68, 45, 82, 99, 80, 0, 0});
	setOp(p, 4, {2, 0, 0, 74, 99, 78, 60, 80, 99, 60, 0, 0});
	setOp(p, 5, {3, 0, 0, 70, 99, 86, 99, 90, 99, 0, 0, 0});
	setOp(p, 6, {5, 0, 0, 62, 99, 84, 99, 90, 99, 0, 0, 0});
	return p;
}

/** Darker and rounder: two chains of three operators (algorithm 3), less
modulation, a longer body. */
inline Patch rollingBass2() {
	Patch p = named("ROLL BASS2", 3, 3);
	setOp(p, 1, {1, 0, 0, 95, 99, 58, 38, 84, 99, 90, 0, 0});
	setOp(p, 2, {1, 0, 0, 78, 99, 70, 50, 80, 99, 72, 50, 0});
	setOp(p, 3, {2, 0, 0, 66, 99, 76, 60, 80, 99, 55, 0, 0});
	setOp(p, 4, {1, 0, 0, 90, 99, 60, 38, 84, 99, 86, 0, 0});
	setOp(p, 5, {1, 0, 0, 72, 99, 66, 50, 80, 99, 60, 30, 0});
	setOp(p, 6, {3, 0, 0, 60, 99, 80, 60, 80, 99, 40, 0, 0});
	return p;
}

/** One carrier at full level with three modulators (algorithm 18), one of
them fed back on itself: a growl that closes within the note. */
inline Patch rollingBass3() {
	Patch p = named("ROLL BASS3", 18, 5);
	setOp(p, 1, {1, 0, 0, 94, 99, 60, 36, 84, 99, 90, 0, 0});
	setOp(p, 2, {1, 0, 0, 76, 99, 74, 55, 80, 99, 68, 45, 0});
	setOp(p, 3, {2, 0, 0, 68, 99, 78, 60, 80, 99, 50, 0, 0});
	setOp(p, 4, {3, 0, 0, 60, 99, 82, 60, 80, 99, 0, 0, 0});
	return p;
}

/** A long, soft bass for slow music: a modulation that blooms and fades, two
carriers a few cents apart, a vibrato that comes in late. */
inline Patch deepLongBass() {
	Patch p = named("DEEP LONG", 5, 2);
	setOp(p, 1, {1, 0, 0, 99, 62, 30, 25, 48, 99, 95, 90, 0});
	setOp(p, 2, {1, 0, 0, 70, 50, 28, 20, 45, 99, 80, 70, 0});
	setOp(p, 3, {1, 0, 2, 92, 62, 30, 25, 48, 99, 95, 90, 0});
	setOp(p, 4, {2, 0, -1, 58, 45, 25, 20, 45, 99, 75, 60, 0});
	setOp(p, 5, {2, 0, -2, 78, 55, 35, 25, 48, 99, 80, 70, 0});
	setOp(p, 6, {1, 0, 0, 62, 50, 30, 20, 45, 99, 80, 60, 0});
	p.oscSync = 0;
	p.lfoSpeed = 20;
	p.lfoDelay = 40;
	p.lfoPitchDepth = 6;
	p.pitchModSens = 2;
	return p;
}

/** A sine and nothing else (algorithm 16 has one carrier; its modulators are
at 0). */
inline Patch subSine() {
	Patch p = named("SUB SINE", 16, 0);
	setOp(p, 1, {1, 0, 0, 93, 80, 40, 30, 60, 99, 95, 90, 0});
	return p;
}

/** A croak: carriers modulated hard by operators at a fixed 38 and 55 Hz, so
the sidebands are that far apart whatever the key; the pitch drops a little
at the start. */
inline Patch forestFrog() {
	Patch p = named("FROG", 3, 5);
	setOp(p, 1, {3, 0, 0, 97, 85, 55, 60, 70, 99, 80, 0, 0});
	setOp(p, 2, {1, 58, 0, 92, 90, 60, 50, 70, 99, 85, 70, 0});
	setOp(p, 3, {1, 0, 0, 70, 90, 60, 50, 70, 99, 80, 60, 0});
	setOp(p, 4, {1, 0, 0, 86, 85, 55, 60, 70, 99, 80, 0, 0});
	setOp(p, 5, {1, 74, 0, 88, 90, 60, 50, 70, 99, 85, 70, 0});
	setOp(p, 6, {7, 0, 0, 50, 90, 70, 60, 70, 99, 50, 0, 0});
	p.op[1].fixed = 1;
	p.op[4].fixed = 1;
	p.pitchRate[0] = 99;
	p.pitchRate[1] = 60;
	p.pitchLevel[0] = 54;
	p.pitchLevel[3] = 54;
	return p;
}

/** Struck wood: inharmonic modulators (3.51, 5.20, 1.41) that last a few
milliseconds, a body that lasts a tenth of a second, shorter for high keys. */
inline Patch hollowLog() {
	Patch p = named("HOLLOW LOG", 5, 0);
	setOp(p, 1, {1, 0, 0, 99, 99, 62, 55, 62, 99, 70, 0, 0});
	setOp(p, 2, {3, 17, 0, 82, 99, 82, 70, 70, 99, 40, 0, 0});
	setOp(p, 3, {2, 0, 0, 80, 99, 70, 60, 65, 99, 50, 0, 0});
	setOp(p, 4, {5, 4, 0, 70, 99, 85, 80, 80, 99, 0, 0, 0});
	setOp(p, 5, {0, 0, 0, 70, 99, 58, 50, 60, 99, 75, 0, 0});
	setOp(p, 6, {1, 41, 0, 60, 99, 80, 70, 70, 99, 0, 0, 0});
	for (int i = 0; i < kOps; i++) {
		p.op[i].rateScaling = 3;
		p.op[i].velocitySens = (i % 2 == 0) ? 3 : 2;
	}
	return p;
}

/** A bell that rings for ten seconds: modulators at 3.5 times the carriers,
which are a few cents apart, and a higher partial that dies sooner. */
inline Patch mossBell() {
	Patch p = named("MOSS BELL", 5, 0);
	setOp(p, 1, {1, 0, 0, 99, 95, 30, 25, 35, 99, 80, 0, 0});
	setOp(p, 2, {3, 17, 0, 80, 98, 40, 30, 40, 99, 75, 0, 0});
	setOp(p, 3, {1, 0, 3, 92, 95, 30, 25, 35, 99, 80, 0, 0});
	setOp(p, 4, {3, 17, -2, 76, 98, 40, 30, 40, 99, 75, 0, 0});
	setOp(p, 5, {2, 38, 0, 80, 99, 50, 40, 45, 99, 60, 0, 0});
	setOp(p, 6, {7, 1, 0, 72, 99, 60, 50, 50, 99, 0, 0, 0});
	for (int i = 0; i < kOps; i++) {
		p.op[i].velocitySens = 2;
		p.op[i].rateScaling = 2;
	}
	return p;
}

/** An insect at night: high partials cut into a trill by the square LFO at
ten times a second, which starts with each note. */
inline Patch nightCricket() {
	Patch p = named("CRICKET", 5, 0);
	setOp(p, 1, {9, 0, 0, 99, 80, 30, 30, 60, 99, 99, 99, 0});
	setOp(p, 2, {14, 0, 0, 62, 80, 30, 30, 60, 99, 99, 99, 0});
	setOp(p, 3, {9, 0, 7, 94, 80, 30, 30, 60, 99, 99, 99, 0});
	setOp(p, 4, {13, 0, 0, 55, 80, 30, 30, 60, 99, 99, 99, 0});
	p.op[0].ampModSens = 3;
	p.op[2].ampModSens = 3;
	p.lfoWave = 3;
	p.lfoSpeed = 62;
	p.lfoAmpDepth = 99;
	return p;
}

/** A slow pad: half a second to come in, carriers and modulators spread by a
few cents, a little vibrato. */
inline Patch dawnPad() {
	Patch p = named("DAWN PAD", 5, 3);
	setOp(p, 1, {1, 0, -3, 94, 38, 30, 20, 40, 99, 92, 88, 0});
	setOp(p, 2, {1, 0, 2, 62, 30, 25, 20, 40, 99, 85, 75, 0});
	setOp(p, 3, {1, 0, 3, 94, 38, 30, 20, 40, 99, 92, 88, 0});
	setOp(p, 4, {2, 0, -1, 56, 30, 25, 20, 40, 99, 85, 75, 0});
	setOp(p, 5, {2, 0, 0, 80, 34, 30, 20, 40, 99, 85, 80, 0});
	setOp(p, 6, {3, 0, 0, 50, 30, 25, 20, 40, 99, 80, 70, 0});
	p.oscSync = 0;
	p.lfoSpeed = 28;
	p.lfoDelay = 50;
	p.lfoPitchDepth = 5;
	p.pitchModSens = 2;
	return p;
}

/** The pitch envelope starts two and a half octaves up (level 95) and falls
to the key in a third of a second. */
inline Patch laserZap() {
	Patch p = named("LASER ZAP", 18, 6);
	setOp(p, 1, {1, 0, 0, 93, 99, 50, 40, 60, 99, 80, 0, 0});
	setOp(p, 2, {2, 0, 0, 80, 99, 60, 50, 60, 99, 60, 0, 0});
	setOp(p, 3, {1, 0, 0, 70, 99, 60, 50, 60, 99, 70, 0, 0});
	p.pitchRate[0] = 90;
	p.pitchRate[3] = 70;
	p.pitchLevel[3] = 95;
	return p;
}

/** A lead with an edge: the carrier of algorithm 17 modulated by an operator
fed back on itself (a sawtooth), with a delayed vibrato. */
inline Patch sawLead() {
	Patch p = named("SAW LEAD", 17, 6);
	setOp(p, 1, {1, 0, 0, 92, 80, 40, 30, 55, 99, 95, 90, 0});
	setOp(p, 2, {1, 0, 0, 84, 75, 35, 30, 55, 99, 85, 80, 0});
	setOp(p, 3, {2, 0, 0, 60, 70, 40, 30, 55, 99, 70, 60, 0});
	setOp(p, 4, {1, 0, 2, 50, 70, 40, 30, 55, 99, 70, 60, 0});
	p.op[0].velocitySens = 2;
	p.op[1].velocitySens = 3;
	p.lfoSpeed = 34;
	p.lfoDelay = 45;
	p.lfoPitchDepth = 9;
	return p;
}

inline std::vector<Preset> factoryPresets() {
	return {
		{"Rolling bass 1", rollingBass1()},
		{"Rolling bass 2 dark", rollingBass2()},
		{"Rolling bass 3 growl", rollingBass3()},
		{"Deep long bass", deepLongBass()},
		{"Sub sine", subSine()},
		{"Forest frog", forestFrog()},
		{"Hollow log", hollowLog()},
		{"Moss bell", mossBell()},
		{"Night cricket", nightCricket()},
		{"Dawn pad", dawnPad()},
		{"Laser zap", laserZap()},
		{"Saw lead", sawLead()},
	};
}

}  // namespace fm7
