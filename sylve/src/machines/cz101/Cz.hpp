// The CZ-101 around its chip: what the processor of the machine does (it
// turns a tone and the keys into what it writes to the chip: the steps of the
// envelopes one after the other, the pitches with detune, bend, vibrato and
// portamento, the key follow), then the output: converter, expander, sample
// and hold, low-pass filter. Header-only, free of <rack.hpp>.
//
// The program of the processor is not documented and its ROM is not used
// here. What it sends to the chip for a rate or a level is known (the tables
// of Casio's MIDI specification, Tone.hpp), and what the chip does with it
// too (Upd933.hpp); the rest follows the owner's manual where it gives a law
// and is an estimate, marked (est.), where it gives only words: the key
// follow, the speed and depth units of the vibrato, the portamento time.
//
// Sources:
//   [Manual]  ref/CZ101_owners_manual.pdf
//   [Service] ref/CZ101_CZ1000_service_notes.pdf, ref/CZ1_service_manual.pdf
//   [SysEx]   ref/youngmonkey_casio_cz_sysex.txt
//   [MAME]    ref/mame/upd933.cpp, ref/mame/cz101.cpp
#pragma once
#include "Tone.hpp"

namespace cz101 {

/** Notes that can sound at once: eight on one line, four on two [Manual,
p. 35 and specifications: "8 (using 1 DCO) or 4 (using 2 DCOs)"]. */
constexpr int kSlots = 8;

/** The pitches are computed again every 20 samples of the chip, 2000 times a
second (est.: how often the machine does it is not known; at this pace no
step is heard). */
constexpr int kControlPeriod = 20;
constexpr double kControlRate = kChipRate / kControlPeriod;

/** The unit of the vibrato delay and of the portamento time, and the clock of
the vibrato rate (est.). With 10 ms a delay of 99 is 6.4 s, and a rate value
added to a 16-bit phase every 10 ms goes from 0.05 Hz (rate 0) to 33 Hz (rate
99), 5.8 Hz at 60. */
constexpr double kTickSeconds = 0.010;

/** The lowest C of the keyboard with OCTAVE at 0 is C2, MIDI 36; the highest
is C6 [MAME cz101.cpp, the key matrix "C2" to "C6"]. */
constexpr int kLowestKey = 36;
constexpr int kKeys = 49;

/** The EFFECT section and what Rack adds: not part of a tone. */
struct Settings {
	int bendRange = 2;        // semitones, 0 to 12 [Manual, p. 37]
	int portamentoTime = 0;   // 0 to 99
	bool portamentoOn = false;
	bool vibratoOn = true;
	bool solo = false;
	int transpose = 0;        // -5 (G) to +6 (F#) [Manual, p. 39]
	/** 1/64 semitone, -64 to +63: the +/-100 cents of the MASTER TUNE keys
	[Manual, specifications], in the 128 steps of its MIDI message [SysEx].
	0 is A4 = 440 Hz, the pitch of Rack; +5 is the 442 Hz of the machine. */
	int masterTune = 0;
	/** Added for Rack: how much a soft note loses in volume and in wave depth.
	The CZ-101 has no velocity: at 0 it plays as the machine. */
	float velocityAmp = 0.f, velocityWave = 0.f;
};

/** Portamento: the glide lasts the same time whatever the interval [Manual,
p. 37, fig. 1]. The time itself is not given: the value that Casio's format
attaches to a delay, in units of 5 ms, 0 to 3.2 s (est.). */
inline double portamentoSeconds(int time) {
	return vibratoDelayValue(time) * 0.005;
}

struct Core {
	Upd933 chip;
	Tone tone;
	Settings fx;
	float bend = 0.f;    // -1 to +1
	float wheel = 1.f;   // depth of the vibrato, 0 to 1

	struct EnvRun {
		int8_t step = 0;
		bool released = false, done = true;
	};

	struct Slot {
		bool active = false;   // its amplitude envelopes have not ended: it sounds
		bool running = false;  // one of its envelopes has not ended
		bool gate = false;
		int lines = 1;
		int voice[2] = {0, 0};     // voices of the chip
		int data[2] = {0, 0};      // the line of the tone each one plays
		float target = 60.f;       // the key, in semitones (MIDI scale)
		float pitch = 60.f;        // where the glide is
		float glideStep = 0.f;
		int glideTicks = 0;
		float velocity = 1.f;
		float keyPosition = 0.f;   // 0 at C2, 1 at C6
		double lfoPhase = 0.0, age = 0.0;
		EnvRun env[2][3];
	};
	Slot slot[kSlots];
	float lastTarget = 60.f;
	bool played = false;
	int controlCount = 0;

	Core() {
		applyTone();
	}

	bool dual() const {
		return tone.lineSelect >= LINE_1_2;
	}
	int slots() const {
		return dual() ? kSlots / 2 : kSlots;
	}

	void setTone(const Tone& t) {
		bool lines = t.lineSelect != tone.lineSelect;
		tone = t;
		if (lines)
			silence();
		applyTone();
	}

	void silence() {
		chip.reset();
		for (Slot& n : slot)
			n = Slot();
		applyTone();
	}

	/** Which voices of the chip a slot uses. On two lines, the odd voice is
	line 1 and the even voice computed after it line 1' or 2' [MAME]. */
	void wire(Slot& n, int s) const {
		if (dual()) {
			n.lines = 2;
			n.voice[0] = Upd933::order(2 * s);
			n.voice[1] = Upd933::order(2 * s + 1);
			n.data[0] = 0;
			n.data[1] = tone.lineSelect == LINE_1_1 ? 0 : 1;
		}
		else {
			n.lines = 1;
			n.voice[0] = n.voice[1] = Upd933::order(s);
			n.data[0] = n.data[1] = tone.lineSelect == LINE_2 ? 1 : 0;
		}
	}

	/** The waveforms and the modulation go to the chip as soon as they change,
	so an edit is heard on a held note. */
	void applyTone() {
		for (int s = 0; s < kSlots; s++) {
			Slot& n = slot[s];
			if (s >= slots()) {
				n.active = n.running = n.gate = false;
				continue;
			}
			wire(n, s);
			for (int j = 0; j < n.lines; j++) {
				const LineData& d = tone.line[n.data[j]];
				WaveBits b = waveBits(d.first, d.second);
				chip.setWaveform(n.voice[j], b.first, b.second, b.window);
				// RING and NOISE act on line 1' or 2' only, and only when two
				// lines sound [Manual, p. 35].
				bool second = dual() && j == 1;
				chip.setModulation(n.voice[j], second && tone.ring, second && tone.noise ? 3 : 0, false);
			}
		}
	}

	// --- Envelopes ---------------------------------------------------------------

	/** DCA key follow: "the higher the pitch, the shorter the duration of the
	envelope" [Manual, p. 33]. Only the value behind each range is documented
	[SysEx]; here a quarter of it is added to the rates at the top of the
	keyboard, in proportion below (est.): range 9 makes the top C eight times
	faster than the bottom one. */
	int dcaFollowRate(const Slot& n, int line) const {
		int value = dcaFollowValue(tone.line[n.data[line]].dcaFollow);
		return (int) std::lround(value * 0.25f * clampf(n.keyPosition, 0.f, 1.5f));
	}

	/** DCW key follow: "the higher the pitch, the lower the level of the
	envelope and the closer to a sine" [Manual, p. 33]. The curves of the
	manual's fig. 8 bend downwards: here the value behind the range, as a
	fraction of 255, taken off at the top C, and the square of the key position
	below it (est.). Range 9 gives a sine at the top C. */
	float dcwFollowScale(const Slot& n, int line) const {
		float k = clampf(n.keyPosition, 0.f, 1.5f);
		float cut = dcwFollowValue(tone.line[n.data[line]].dcwFollow) / 255.f * k * k;
		return clampf(1.f - cut, 0.f, 1.f);
	}

	/** Writes the current step of an envelope to the chip; `least`: its rate at
	least (0 = the tone's own). */
	void writeStep(Slot& n, int line, int kind, int least = 0) {
		const LineData& d = tone.line[n.data[line]];
		const EnvData& e = d.env[kind];
		EnvRun& r = n.env[line][kind];
		const int end = clampi(e.end, 1, kSteps) - 1;
		const int k = clampi(r.step, 0, end);
		// The end point has level 0 [Manual, pp. 16 and 18].
		const int level = k == end ? 0 : clampi(e.level[k], 0, 99);
		const int previous = k == 0 ? 0 : clampi(e.level[k - 1], 0, 99);
		// The direction is that of the tone: down when the level is under the
		// one before [SysEx, "add 80 hex if the level will be coming down"]. If
		// the counter is on the other side, the chip jumps [MAME].
		const bool down = level < previous;
		const bool sustain = e.sustain == k + 1 && k != end && !r.released;
		int rate = rateToMachine(kind, std::max<int>(e.rate[k], least));
		int m = levelToMachine(kind, level);
		const int v = n.voice[line];
		if (kind == ENV_DCA) {
			rate = std::min(rate + dcaFollowRate(n, line), 127);
			if (m > 0)
				m = std::max(m - (int) std::lround(fx.velocityAmp * (1.f - n.velocity) * 40.f), 1);
			chip.setDca(v, down, rate, sustain, m);
		}
		else if (kind == ENV_DCW) {
			float scale = dcwFollowScale(n, line) * (1.f - fx.velocityWave * (1.f - n.velocity));
			chip.setDcw(v, down, rate, sustain, (int) std::lround(m * scale));
		}
		else {
			chip.setDco(v, down, rate, sustain, m);
		}
	}

	/** The notes that sound follow an edit of the envelopes: the steps they are
	on, when the rate or the level of that step is not what it was in `was`, go
	to their level from where the counter is. The CZ-101 itself takes an edit at
	the next step (applyTone): only who asks for it calls this (CANOPEE's
	common page, a hand on its pages). */
	void refreshSteps(const Tone& was) {
		for (int s = 0; s < slots(); s++) {
			Slot& n = slot[s];
			if (!n.running)
				continue;
			for (int j = 0; j < n.lines; j++) {
				for (int kind = 0; kind < 3; kind++) {
					const EnvRun& r = n.env[j][kind];
					if (r.done)
						continue;
					const EnvData& e = tone.line[n.data[j]].env[kind];
					const EnvData& o = was.line[n.data[j]].env[kind];
					const int end = clampi(e.end, 1, kSteps) - 1;
					const int k = clampi(r.step, 0, end);
					if (e.rate[k] == o.rate[k] && (k == end || e.level[k] == o.level[k]))
						continue;
					const int v = n.voice[j];
					Upd933::Env& c = kind == ENV_DCA ? chip.dca[v] : kind == ENV_DCW ? chip.dcw[v] : chip.dco[v];
					// Held on the sustain step: its level moves without waiting for a slow rate.
					const bool holds = e.sustain == k + 1 && k != end && !r.released && c.current == c.target;
					writeStep(n, j, kind, holds ? kHeldRate : 0);
					c.direction = c.current > c.target ? 1 : 0;
				}
			}
		}
	}
	static constexpr int kHeldRate = 75;  // about 40 ms over the whole travel

	/** The chip has reached the level of a step: the next one, or the end. */
	void advance(Slot& n, int line, int kind) {
		const EnvData& e = tone.line[n.data[line]].env[kind];
		EnvRun& r = n.env[line][kind];
		const int end = clampi(e.end, 1, kSteps) - 1;
		if (r.step >= end) {
			r.done = true;
			return;
		}
		r.step++;
		writeStep(n, line, kind);
	}

	// --- Notes -------------------------------------------------------------------

	void glideTo(Slot& n, float semitones) {
		n.target = semitones;
		int ticks = (int) std::lround(portamentoSeconds(fx.portamentoTime) * kControlRate);
		if (ticks > 0) {
			n.glideTicks = ticks;
			n.glideStep = (n.target - n.pitch) / ticks;
		}
		else {
			n.glideTicks = 0;
			n.pitch = n.target;
		}
	}

	/** A key goes down. `semitones` is on the MIDI scale (60 is C4) and may
	have a fraction; `glide` asks for the portamento. */
	void noteOn(int s, float semitones, float velocity, bool glide) {
		if (s < 0 || s >= slots())
			return;
		Slot& n = slot[s];
		wire(n, s);
		n.active = n.running = n.gate = true;
		n.velocity = clampf(velocity, 0.f, 1.f);
		if (glide && fx.portamentoOn && played) {
			n.pitch = lastTarget;
			glideTo(n, semitones);
		}
		else {
			n.target = n.pitch = semitones;
			n.glideTicks = 0;
		}
		lastTarget = semitones;
		played = true;
		n.keyPosition = (semitones + 12.f * tone.octave + fx.transpose - kLowestKey) / 48.f;
		n.lfoPhase = 0.0;
		n.age = 0.0;
		for (int j = 0; j < n.lines; j++) {
			for (int kind = 0; kind < 3; kind++) {
				n.env[j][kind] = EnvRun();
				n.env[j][kind].done = false;
				writeStep(n, j, kind);
			}
			// The machine sets the phase counter to zero when a note starts
			// [MAME]: every note begins at the same point of its wave.
			chip.setPhase(n.voice[j], 0);
		}
		writePitch(n);
	}

	/** The key is released: each envelope goes to the step after its sustain
	point [Manual, p. 14]. One without a sustain point runs to its end by
	itself. */
	void noteOff(int s) {
		if (s < 0 || s >= kSlots)
			return;
		Slot& n = slot[s];
		if (!n.gate)
			return;
		n.gate = false;
		release(n);
	}

	void release(Slot& n) {
		for (int j = 0; j < n.lines; j++) {
			for (int kind = 0; kind < 3; kind++) {
				EnvRun& r = n.env[j][kind];
				const EnvData& e = tone.line[n.data[j]].env[kind];
				const int end = clampi(e.end, 1, kSteps) - 1;
				const int sustain = e.sustain - 1;
				if (r.released)
					continue;
				r.released = true;
				if (r.done || sustain < 0 || sustain >= end || r.step > sustain)
					continue;
				r.step = (int8_t) (sustain + 1);
				writeStep(n, j, kind);
			}
		}
	}

	/** The pitch of a held key moves (a voltage under a held gate). */
	void setNotePitch(int s, float semitones) {
		Slot& n = slot[s];
		if (std::fabs(semitones - n.target) < 1e-4f)
			return;
		lastTarget = semitones;
		if (fx.portamentoOn && std::fabs(semitones - n.target) > 0.05f)
			glideTo(n, semitones);
		else {
			n.target = semitones;
			if (n.glideTicks == 0)
				n.pitch = semitones;
			else
				n.glideStep = (n.target - n.pitch) / n.glideTicks;
		}
	}

	/** The vibrato of a slot, in semitones. One oscillator per note, which
	starts with it after the delay. The value behind the depth is taken in
	1/64 semitone, the unit of the detune and of the master tune: it then
	reads half a semitone at 31, one at 47, two at 63, and an octave at 99
	(est.: the unit is not documented, nor that the swing is to both sides). */
	float vibrato(Slot& n) {
		if (!fx.vibratoOn || tone.vibratoDepth == 0 || wheel <= 0.f)
			return 0.f;
		n.age += 1.0 / kControlRate;
		if (n.age < vibratoDelayValue(tone.vibratoDelay) * kTickSeconds)
			return 0.f;
		double hz = vibratoRateValue(tone.vibratoRate) / 65536.0 / kTickSeconds;
		n.lfoPhase += hz / kControlRate;
		n.lfoPhase -= std::floor(n.lfoPhase);
		float p = (float) n.lfoPhase, x;
		switch (tone.vibratoWave) {
			case 2: x = 2.f * p - 1.f; break;                // saw up
			case 3: x = 1.f - 2.f * p; break;                // saw down
			case 4: x = p < 0.5f ? 1.f : -1.f; break;        // square
			default: x = p < 0.25f ? 4.f * p : (p < 0.75f ? 2.f - 4.f * p : 4.f * p - 4.f); break;  // triangle
		}
		return x * vibratoDepthValue(tone.vibratoDepth) / 64.f * clampf(wheel, 0.f, 1.f);
	}

	/** The pitch register of each voice of a slot. The chip counts in 1/512
	semitone from a note 0 that is seven semitones under MIDI 0 (its note 62
	is A4) [MAME]. */
	void writePitch(Slot& n, float vib = 0.f) {
		float semitones = n.pitch + 12.f * tone.octave + fx.transpose + clampf(bend, -1.f, 1.f) * fx.bendRange + vib;
		int p = (int) std::lround((semitones - 7.f) * 512.f) + 8 * (fx.masterTune - 5);
		chip.setPitch(n.voice[0], clampi(p, 0, 0xffff));
		if (n.lines == 2) {
			// DETUNE moves line 1' or 2': octaves, semitones, and 64ths of a
			// semitone for FINE [Manual, p. 34; SysEx].
			int detune = (tone.detuneOctave * 12 + tone.detuneNote) * 512 + detuneFineValue(tone.detuneFine) * 8;
			p += tone.detuneDown ? -detune : detune;
			chip.setPitch(n.voice[1], clampi(p, 0, 0xffff));
		}
	}

	void control() {
		for (int s = 0; s < slots(); s++) {
			Slot& n = slot[s];
			if (!n.active)
				continue;
			if (n.glideTicks > 0) {
				n.pitch += n.glideStep;
				if (--n.glideTicks == 0)
					n.pitch = n.target;
			}
			writePitch(n, vibrato(n));
		}
	}

	/** One sample of the chip at 40 kHz: the 16-bit sum of the voices. */
	int tick() {
		if (controlCount == 0)
			control();
		controlCount = (controlCount + 1) % kControlPeriod;
		int sum = chip.clock();
		// The requests of the envelopes. The real processor answers them some
		// hundreds of microseconds later; here, on the next sample (est.).
		for (int s = 0; s < slots(); s++) {
			Slot& n = slot[s];
			if (!n.running)
				continue;
			bool sounding = false, running = false;
			for (int j = 0; j < n.lines; j++) {
				const int v = n.voice[j];
				Upd933::Env* envs[3] = {&chip.dco[v], &chip.dcw[v], &chip.dca[v]};
				for (int kind = 0; kind < 3; kind++) {
					if (envs[kind]->irq) {
						envs[kind]->irq = 0;
						if (!n.env[j][kind].done)
							advance(n, j, kind);
					}
					running = running || !n.env[j][kind].done;
				}
				sounding = sounding || !n.env[j][ENV_DCA].done;
			}
			// The amplitude envelopes have reached their end: the note is over.
			// The wave and pitch envelopes are let go, so that they run to
			// their end too and the next note finds them at zero (est.).
			if (n.active && !sounding) {
				n.active = n.gate = false;
				release(n);
			}
			n.running = running;
		}
		return sum;
	}
};

// ---------------------------------------------------------------------------
// The output
// ---------------------------------------------------------------------------

/** After the expander the CZ-101 has a sample and hold at 40 kHz, which keeps
the steps and removes the glitches of the converter, and a filter module
marked "LPF 17K" before the output transistor [Service, CZ-101 schematic]. The
module is a sealed part: its name gives 17 kHz, nothing gives its slope. Here
a sixth-order Butterworth at 17 kHz (est.), run at four times the rate of the
chip, where each sample of the chip is held four times, as the sample and hold
does. */
struct OutputFilter {
	static constexpr int kOversample = 4;
	static constexpr double kCutoff = 17000.0;
	double b0[3], b1[3], b2[3], a1[3], a2[3];
	double z1[3] = {}, z2[3] = {};

	OutputFilter() {
		const double q[3] = {0.5176380902, 0.7071067812, 1.9318516526};
		const double w = 2.0 * kPi * kCutoff / (kChipRate * kOversample);
		for (int i = 0; i < 3; i++) {
			double alpha = std::sin(w) / (2.0 * q[i]), c = std::cos(w), a0 = 1.0 + alpha;
			b0[i] = (1.0 - c) / 2.0 / a0;
			b1[i] = (1.0 - c) / a0;
			b2[i] = b0[i];
			a1[i] = -2.0 * c / a0;
			a2[i] = (1.0 - alpha) / a0;
		}
	}
	double process(double x) {
		for (int i = 0; i < 3; i++) {
			double y = b0[i] * x + z1[i];
			z1[i] = b1[i] * x - a1[i] * y + z2[i];
			z2[i] = b2[i] * x - a2[i] * y;
			x = y;
		}
		return x;
	}
	void reset() {
		for (int i = 0; i < 3; i++)
			z1[i] = z2[i] = 0.0;
	}
};

/** From four times the rate of the chip to the rate of the host: 160 taps of
a sinc under a Kaiser window, 64 positions between two samples and a straight
line between two positions. Taken from DX7/src/dsp/Fm7.hpp of this
repository. */
struct Resampler {
	static constexpr int kTaps = 160, kPhases = 64;
	std::vector<float> kernel;  // (kPhases + 1) rows of kTaps
	float history[kTaps * 2] = {};
	int head = 0;

	static double bessel(double x) {
		double sum = 1.0, term = 1.0;
		for (int k = 1; k < 30; k++) {
			term *= (x / (2.0 * k)) * (x / (2.0 * k));
			sum += term;
		}
		return sum;
	}

	/** `cutoff` is in cycles per input sample. */
	void design(double cutoff) {
		kernel.assign((size_t) (kPhases + 1) * kTaps, 0.f);
		const double beta = 8.0, half = kTaps / 2;
		for (int p = 0; p <= kPhases; p++) {
			double sum = 0.0, row[kTaps];
			for (int j = 0; j < kTaps; j++) {
				double t = j - half + (double) p / kPhases;
				double x = 2.0 * cutoff * t;
				double sinc = std::fabs(x) < 1e-9 ? 1.0 : std::sin(kPi * x) / (kPi * x);
				double u = t / half;
				double window = std::fabs(u) >= 1.0 ? 0.0 : bessel(beta * std::sqrt(1.0 - u * u)) / bessel(beta);
				row[j] = sinc * window;
				sum += row[j];
			}
			for (int j = 0; j < kTaps; j++)
				kernel[(size_t) p * kTaps + j] = (float) (row[j] / sum);
		}
	}
	void push(float x) {
		head = (head + kTaps - 1) % kTaps;
		history[head] = history[head + kTaps] = x;
	}
	/** The signal `position` (0..1) of a sample after the centre of the
	window. */
	float read(double position) const {
		double f = position * kPhases;
		int p = std::min((int) f, kPhases - 1);
		float mix = (float) (f - p);
		const float* a = &kernel[(size_t) p * kTaps];
		const float* b = a + kTaps;
		const float* h = history + head;
		float sum = 0.f;
		for (int j = 0; j < kTaps; j++)
			sum += h[j] * (a[j] + (b[j] - a[j]) * mix);
		return sum;
	}
};

// ---------------------------------------------------------------------------
// The instrument seen from the host
// ---------------------------------------------------------------------------

/** One voice of the chip at full volume spans +/-3884 [MAME]: here 5 V, with
the VOLUME slider at its position of origin. Two lines, or several notes,
add up. The law of the slider is a square (est.). */
static constexpr float kVolumeDefault = 0.8f;
static constexpr float kVoltsPerUnit = 5.f / 3884.f;

struct Controls {
	float volume = kVolumeDefault;
	float bend = 0.f;    // -1 to +1: the wheel and its cable
	float wheel = 1.f;   // depth of the vibrato, 0 to 1 (1 without a cable)
};

/** The pitch, gate and velocity cables: channel n plays note n. */
struct CvIn {
	int channels = 0;
	float pitch[kSlots] = {};     // 1 V/oct, 0 V = C4 (key 60)
	float gate[kSlots] = {};
	float velocity[kSlots] = {};  // 0-10 V
	bool velocityOn = false;
};

struct Engine {
	Core core;
	OutputFilter filter;
	Resampler resampler;
	double ratio = 1.0, position = 0.0;
	int held = 0, phase = 0;
	// Cables: 0 low, 1 the gate has just risen (the note starts on the next
	// sample, when the pitch has had time to settle), 2 high.
	uint8_t cvState[kSlots] = {};
	// SOLO: the channels held, the last one played on top.
	int soloStack[kSlots] = {};
	int soloCount = 0;
	bool wasSolo = false;
	// The keys of the panel: the slot each one took, -1 if none.
	int8_t keySlot[128];
	bool keyOwned[kSlots] = {};
	int nextSlot = 0;
	int panelStack[kSlots] = {};
	int panelCount = 0;

	Engine() {
		std::fill(keySlot, keySlot + 128, (int8_t) -1);
		setSampleRate(48000.f);
	}

	void setSampleRate(float rate) {
		// Samples of the filter per sample of the host.
		ratio = OutputFilter::kOversample * kChipRate / rate;
		// Just under the lower of the two half rates.
		resampler.design(0.46 * std::min(1.0, 1.0 / ratio));
		filter.reset();
		position = 0.0;
		phase = 0;
	}

	void setTone(const Tone& t) {
		bool lines = t.lineSelect != core.tone.lineSelect;
		core.setTone(t);
		if (lines)
			forget();
	}

	void forget() {
		std::fill(keySlot, keySlot + 128, (int8_t) -1);
		std::fill(keyOwned, keyOwned + kSlots, false);
		std::fill(cvState, cvState + kSlots, (uint8_t) 0);
		soloCount = panelCount = 0;
	}

	/** SOLO switched under held notes. A note is released on the slot its
	mode gave it (its own channel, or slot 0 with SOLO), so a note begun in
	one mode would never be let go in the other: every note is released here,
	and a gate still high starts again as a new note in the new mode (est.:
	what the machine does with keys held across the switch is not known). */
	void soloChanged() {
		for (int i = 0; i < kSlots; i++)
			core.noteOff(i);
		forget();
	}

	static float semitonesOf(float volts) {
		return volts * 12.f + 60.f;
	}

	// --- The keys of the panel -----------------------------------------------------

	void keyDown(int key, int cvChannels) {
		key = clampi(key, 0, 127);
		if (keySlot[key] >= 0)
			return;
		if (core.fx.solo) {
			// One note: the last key played [Manual, p. 38].
			bool legato = panelCount > 0;
			if (panelCount < kSlots)
				panelStack[panelCount++] = key;
			keySlot[key] = 0;
			if (cvChannels == 0)
				core.noteOn(0, (float) key, 1.f, legato);
			return;
		}
		for (int n = 0; n < core.slots(); n++) {
			int i = (nextSlot + n) % core.slots();
			if (i < cvChannels || keyOwned[i])
				continue;
			nextSlot = (i + 1) % core.slots();
			keySlot[key] = (int8_t) i;
			keyOwned[i] = true;
			core.noteOn(i, (float) key, 1.f, true);
			return;
		}
	}
	void keyUp(int key) {
		key = clampi(key, 0, 127);
		int i = keySlot[key];
		if (i < 0)
			return;
		keySlot[key] = -1;
		if (panelCount > 0 || core.fx.solo) {
			// SOLO: back to the key still held, or silence.
			int kept = 0;
			bool top = panelCount > 0 && panelStack[panelCount - 1] == key;
			for (int k = 0; k < panelCount; k++)
				if (panelStack[k] != key)
					panelStack[kept++] = panelStack[k];
			panelCount = kept;
			if (panelCount == 0)
				core.noteOff(0);
			else if (top)
				core.noteOn(0, (float) panelStack[panelCount - 1], 1.f, true);
			return;
		}
		keyOwned[i] = false;
		core.noteOff(i);
	}

	// --- The cables ------------------------------------------------------------------

	void readCables(const CvIn& in) {
		const int count = core.fx.solo ? kSlots : core.slots();
		for (int i = 0; i < kSlots; i++) {
			bool high = i < in.channels && i < count && in.gate[i] >= 1.f;
			if (!high) {
				if (cvState[i] == 2)
					cableOff(i, in);
				cvState[i] = 0;
				continue;
			}
			float semitones = semitonesOf(in.pitch[i]);
			if (cvState[i] == 0) {
				cvState[i] = 1;
			}
			else if (cvState[i] == 1) {
				cvState[i] = 2;
				float velocity = in.velocityOn ? clampf(in.velocity[i] / 10.f, 0.f, 1.f) : 1.f;
				cableOn(i, semitones, velocity);
			}
			else if (!core.fx.solo) {
				// The voltage moves under a held gate: the pitch follows, the
				// envelopes go on.
				core.setNotePitch(i, semitones);
			}
			else if (soloCount > 0 && soloStack[soloCount - 1] == i) {
				core.setNotePitch(0, semitones);
			}
		}
	}

	void cableOn(int i, float semitones, float velocity) {
		if (core.fx.solo) {
			// Every new gate starts the envelopes again (est.); the portamento
			// only acts when the note before is still held [Manual, p. 38].
			bool legato = soloCount > 0;
			if (soloCount < kSlots)
				soloStack[soloCount++] = i;
			core.noteOn(0, semitones, velocity, legato);
			return;
		}
		// A key held on this slot from the panel gives way.
		if (keyOwned[i]) {
			for (int k = 0; k < 128; k++)
				if (keySlot[k] == i)
					keySlot[k] = -1;
			keyOwned[i] = false;
		}
		core.noteOn(i, semitones, velocity, true);
	}

	void cableOff(int i, const CvIn& in) {
		if (!core.fx.solo) {
			core.noteOff(i);
			return;
		}
		bool top = soloCount > 0 && soloStack[soloCount - 1] == i;
		int kept = 0;
		for (int k = 0; k < soloCount; k++)
			if (soloStack[k] != i)
				soloStack[kept++] = soloStack[k];
		soloCount = kept;
		if (soloCount == 0)
			core.noteOff(0);
		else if (top) {
			// Back to the note still held: its pitch, without a new attack.
			int j = soloStack[soloCount - 1];
			core.setNotePitch(0, semitonesOf(in.pitch[j]));
		}
	}

	/** One sample of the host. Returns volts. */
	float process(const Controls& c, const CvIn& in) {
		core.bend = clampf(c.bend, -1.f, 1.f);
		core.wheel = clampf(c.wheel, 0.f, 1.f);
		if (core.fx.solo != wasSolo) {
			wasSolo = core.fx.solo;
			soloChanged();
		}
		readCables(in);
		position += ratio;
		while (position >= 1.0) {
			position -= 1.0;
			if (phase == 0)
				held = expanderOutput(core.tick());
			resampler.push((float) filter.process((double) held));
			phase = (phase + 1) % OutputFilter::kOversample;
		}
		float v = clampf(c.volume, 0.f, 1.f) / kVolumeDefault;
		return resampler.read(position) * kVoltsPerUnit * v * v;
	}
};

}  // namespace cz101
