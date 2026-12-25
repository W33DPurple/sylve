// Batumi: the engine of the Xaoc Devices quadruple LFO.
//
// Ported from the open-source Batumi firmware, Copyright 2015 Matthias Puech
// (based on code by Olivier Gillet), MIT licence: lfo.cc, processor.cc, ui.cc
// and the tables of resources.cc, kept in ref/batumi_firmware. What each
// function ports is named above it.
//
// FROM THE FIRMWARE (ref/batumi_firmware):
//   - the four modes and what the sliders, CV and reset inputs do in each;
//   - the slider law: lut_scale_freq, a quadratic spline through 0.01, 0.05,
//     0.5, 2.5, 15 and 100 Hz at the six marks of the panel;
//   - CV: 5 octaves for the full scale of the converter; zoom: +/- half an
//     octave; phase and level through lut_scale_phase; dividers 32, 16, 8,
//     4, 3, 2 (lut_scale_divide), zoom adds or removes up to 2;
//   - quadrature offsets (4 - i) * 90 degrees, the divided phase, the 0.3 %
//     phase lead, the sync (period between two pulses, phase aligned on the
//     pulse, released when the pitch moves by more than 1638/128 semitone);
//   - reset 2 holds, reset 3 reverses, reset 4 steps the waveform;
//   - the shapes and their band-limited tables above 0.75 Hz;
//   - the 3.9 ms smoothing of the CV, the thresholds of the reset input in
//     converter units.
// FROM THE MANUAL (ref/batumi_manual.pdf):
//   - outputs -5 V to +5 V; CV 1 V/octave, -5 V to +5 V expected; 500 Hz at
//     most; the SQUARE output exists.
// ESTIMATED (no source found):
//   - the position of the slider between two marks (the firmware only has the
//     converter value measured at each mark: straight lines in between);
//   - the reset input uses the scale of the CV input (+/-5 V for the full
//     scale), which puts its thresholds at 1.53 V and 3.05 V;
//   - the polarity of the outputs: the numbers the firmware sends to its
//     converter are taken as the voltage, without inversion;
//   - SQUARE: not in the firmware (made by the hardware). Here: +5 V while
//     the sine of the channel is positive, at full level whatever the level;
//   - the LED of each slider follows the positive half of the sine.
// NOT REPRODUCED, on purpose:
//   - the quantisation of the potentiometers (10 bits) and of the phase
//     increment: the frequencies here are exact, in double precision;
//   - the 16-bit cycle counter of the dividers, which wraps after 65536
//     cycles of the master (a jump of the divided phase for /3);
//   - the first sample of the reset step, which the firmware reads one entry
//     past the end of its table, and the 90-count offset of the naive ramp.
#pragma once
#include "BatumiTables.hpp"
#include "Common.hpp"

namespace batumi {

constexpr int kChannels = 4;
/** SAMPLE_RATE of the firmware's Makefile: only used to turn its time
constants into seconds. */
constexpr double kFirmwareRate = 16384.0;
/** Full scale of the outputs (manual: -5 V to +5 V). */
constexpr float kOutVolts = 5.f;
/** Volts for the full scale of the CV converter: 5 octaves at 1 V/octave. */
constexpr double kCvVolts = 5.0;
/** kOctave of lfo.h: a pitch is in 1/128 of a semitone. */
constexpr double kOctave = 12.0 * 128.0;
/** Manual p.2: "up to 500Hz". */
constexpr double kMaxHz = 500.0;

enum Mode { FREE, QUAD, PHASE, DIVIDE, NUM_MODES };
/** The order of lfo.h. */
enum Shape { SINE, TRAPEZOID, RAMP, SAW, TRIANGLE, NUM_SHAPES };

/** The converter value of the slider at `p` (0 bottom, 1 top). The firmware
(lookup_tables.py) gives the value "taken at each mark on the panel", once
for the six marks of the frequency scale and once for the five marks of the
phase scale: nine points of one slider. Straight lines in between: ESTIMATE. */
inline double faderAdc(double p) {
	static const double pos[9] = {0.0, 0.2, 0.25, 0.4, 0.5, 0.6, 0.75, 0.8, 1.0};
	static const double adc[9] = {0.0, 6637.0, 9972.0, 23378.0, 31880.0, 40134.0, 52396.0, 57125.0, 65520.0};
	p = dt::clampd(p, 0.0, 1.0);
	for (int i = 1; i < 9; i++) {
		if (p <= pos[i])
			return adc[i - 1] + (adc[i] - adc[i - 1]) * (p - pos[i - 1]) / (pos[i] - pos[i - 1]);
	}
	return adc[8];
}

/** Interpolate88 of stmlib: a 257-point table read with an 8.8 index. */
inline double interp88(const uint16_t* table, double x) {
	x = dt::clampd(x, 0.0, 65535.0);
	int i = (int) (x / 256.0);
	if (i > 255)
		i = 255;
	double f = x / 256.0 - i;
	return table[i] + (table[i + 1] - (double) table[i]) * f;
}

/** Interpolate1022 of stmlib: a 1025-point cycle read at `phase` in [0, 1). */
inline double interp1022(const int16_t* table, double phase) {
	double x = phase * 1024.0;
	int i = (int) x;
	if (i > 1023)
		i = 1023;
	double f = x - i;
	return (table[i] + (table[i + 1] - (double) table[i]) * f) / 32768.0;
}

/** AdcValuesToPitch of processor.cc. `coarse` 0..65535, `fine` and `cv`
-32768..32767. */
inline double adcToPitch(double coarse, double fine, double cv) {
	double c = interp88(tables::lut_scale_freq, coarse) - 32768.0;
	double f = kOctave * fine / 65536.0;
	double v = cv * 5.0 * kOctave / 32768.0;
	return c + f + v;
}

/** The table of increments of the firmware is this formula (A4 = 440 Hz,
note 69). */
inline double pitchToHz(double pitch) {
	return 440.0 * std::exp2((pitch / 128.0 - 69.0) / 12.0);
}

/** AdcValuesToDivider of processor.cc. */
inline int adcToDivider(double pot, double fine, double cv) {
	double ctrl = dt::clampd(pot + cv, 0.0, 65535.0);
	int f = (int) std::floor(5.0 * (fine + 6553.0) / 65536.0);   // INT16_MAX / 5, in integers
	int div = tables::lut_scale_divide[(int) ctrl >> 8] - f;
	return dt::clampi(div, 1, 64);
}

/** AdcValuesToPhase: a phase in cycles. The sum wraps, as in the firmware. */
inline double adcToPhase(double pot, double fine, double cv) {
	double ctrl = pot + cv + fine / 8.0;
	ctrl -= 65536.0 * std::floor(ctrl / 65536.0);
	return interp88(tables::lut_scale_phase, ctrl) / 65536.0;
}

/** AdcValuesToLevel: 0..1. */
inline double adcToLevel(double pot, double fine, double cv) {
	double ctrl = dt::clampd(pot + cv + fine / 8.0 - 65535.0 / 16.0, 0.0, 65535.0);
	return interp88(tables::lut_scale_phase, ctrl) / 65536.0;
}

/** One oscillator: lfo.cc. The phase is kept in cycles, in double precision,
with the count of whole cycles for the dividers. */
struct Lfo {
	double phase = 0.0;
	long long cycles = 0;
	double freq = 0.0;          // Hz
	int divider = 1;
	double level = 1.0;
	double initialPhase = 0.0;  // cycles
	double alignPhase = 0.0;    // cycles
	bool direction = true;
	bool hold = false;
	double divided = 0.0;
	int modDivider = 0, cycleMod = 0;
	long long modCycles = 0;
	// The reset step
	double stepTime = -1.0;
	double stepBegin[NUM_SHAPES] = {};

	/** Lfo::Init. */
	void init() {
		phase = 0.0;
		cycles = 0;
		divided = 0.0;
		initialPhase = 0.0;
		alignPhase = 0.0;
		freq = kFirmwareRate / 256.0;
		divider = 1;
		level = 1.0;
		direction = true;
		hold = false;
		stepTime = -1.0;
	}

	/** Lfo::Step. Returns +1 or -1 when a cycle was completed. */
	int step(double sampleTime) {
		int wrapped = 0;
		if (!hold) {
			double inc = freq * sampleTime;
			if (inc > 0.5)
				inc = 0.5;
			phase += direction ? inc : -inc;
			if (phase >= 1.0) {
				phase -= 1.0;
				wrapped = 1;
			}
			else if (phase < 0.0) {
				phase += 1.0;
				wrapped = -1;
			}
			cycles += wrapped;
		}
		updateDivided();
		if (stepTime >= 0.0)
			stepTime += sampleTime;
		return wrapped;
	}

	void updateDivided() {
		// The remainder is only taken again when a cycle ends or the divider
		// changes.
		if (divider != modDivider || cycles != modCycles) {
			modDivider = divider;
			modCycles = cycles;
			cycleMod = (int) dt::pmod(cycles, divider);
		}
		divided = divider == 1 ? phase : (phase + cycleMod) / divider;
	}

	/** Lfo::phase(): what the shapes read. UINT32_MAX / 1000 * 3 is 0.3 % of
	a cycle. */
	double visiblePhase() const {
		return dt::wrap01(divided + initialPhase + alignPhase / divider + 0.003);
	}

	/** Lfo::align: the phase read becomes 0 now. */
	void align() {
		alignPhase = -phase;
	}

	/** Lfo::Reset: back to the start of the cycle, through a band-limited
	step from the present value of each shape. */
	void reset() {
		for (int s = 0; s < NUM_SHAPES; s++)
			stepBegin[s] = raw((Shape) s, visiblePhase());
		phase = 0.0;
		cycles = 0;
		updateDivided();
		stepTime = 0.0;
	}

	/** phase_increment_ / divider_ >> 16 of the firmware, as a real number:
	4 for 1 Hz. The thresholds kPI1Hz, kPI10Hz and kPI100Hz are 3, 30, 300. */
	double pi() const {
		return 4.0 * freq / divider;
	}

	/** Crossfades the naive shape and its two band-limited tables as
	ComputeSampleTriangle and its sisters do. */
	double blend(double naive, const int16_t* t10, const int16_t* t100, double ph) const {
		double p = pi();
		if (p > 300.0)
			return interp1022(t100, ph);
		if (p > 30.0) {
			double b = (p - 30.0) / 270.0;
			double a = interp1022(t10, ph);
			return a + (interp1022(t100, ph) - a) * b;
		}
		if (p > 3.0) {
			double b = (p - 3.0) / 27.0;
			return naive + (interp1022(t10, ph) - naive) * b;
		}
		return naive;
	}

	/** ComputeSampleSine, Triangle, Trapezoid, Ramp, Saw: -1..1, with the
	level of the channel. */
	double raw(Shape s, double ph) const {
		double x = 0.0;
		switch (s) {
			case SINE:
				x = -dt::sin2pi(ph);
				break;
			case TRIANGLE: {
				double tri = ph < 0.5 ? -1.0 + 4.0 * ph : 3.0 - 4.0 * ph;
				x = blend(tri, tables::wav_tri10, tables::wav_tri100, ph);
				break;
			}
			case TRAPEZOID: {
				double tri = ph < 0.5 ? -1.0 + 4.0 * ph : 3.0 - 4.0 * ph;
				x = blend(dt::clampd(2.0 * tri, -1.0, 1.0), tables::wav_trap10, tables::wav_trap100, ph);
				break;
			}
			case RAMP:
				x = blend(-1.0 + 2.0 * ph, tables::wav_saw10, tables::wav_saw100, ph);
				break;
			case SAW:
				x = -blend(-1.0 + 2.0 * ph, tables::wav_saw10, tables::wav_saw100, ph);
				break;
			default:
				break;
		}
		return x * level;
	}

	/** ComputeSampleShape: the shape, or the reset step towards it. The step
	lasts the eight samples of wav_bl_step0 at the rate of the firmware. */
	double sample(Shape s) const {
		return sampleAt(s, visiblePhase());
	}

	double sampleAt(Shape s, double ph) const {
		double live = raw(s, ph);
		if (stepTime < 0.0)
			return live;
		double x = stepTime * kFirmwareRate;
		int i = (int) x;
		if (i >= tables::WAV_BL_STEP0_SIZE - 1)
			return live;
		double f = x - i;
		double a = tables::wav_bl_step0[7 - i] / 30000.0;
		double b = tables::wav_bl_step0[6 - i] / 30000.0;
		double g = a + (b - a) * f;
		// CONSTRAIN(step, INT16_MIN, INT16_MAX): the step overshoots.
		return dt::clampd(stepBegin[s] + (live - stepBegin[s]) * g, -1.0, 1.0);
	}
};

struct Controls {
	float slider[kChannels] = {0.5f, 0.5f, 0.5f, 0.5f};  // 0 bottom, 1 top
	float cv[kChannels] = {};                             // volts
	float reset[kChannels] = {};                          // volts
	bool button = false;                                  // the mode button
	bool sync = true;         // the SYNC jumper (Poti: RESET / SYNC)
	int shapeBits = 1;        // the two ASGN jumpers: Ui::shape()
};

struct Outputs {
	float sine[kChannels] = {};
	float asgn[kChannels] = {};
	float square[kChannels] = {};
	float modeLed[kChannels] = {};
	float sliderLed[kChannels] = {};
};

/** processor.cc and ui.cc. */
struct Engine {
	Lfo lfo[kChannels];
	double sampleTime = 1.0 / 48000.0;

	// --- ui.cc: what the firmware keeps in flash
	int mode = FREE;
	double coarse[kChannels] = {};   // 0..65535
	double fine[kChannels] = {};     // -32768..32767
	bool catchup[kChannels] = {};
	bool zoom = false;
	// --- ui.cc: working state
	bool primed = false;
	bool restored = false;      // set by whoever loads `coarse`, `fine`, `catchup`
	double potFiltered[kChannels] = {};
	double potAtZoom[kChannels] = {};
	bool potMovedInZoom[kChannels] = {};
	bool buttonDown = false;
	bool longPressDone = false;
	double buttonHeld = 0.0;
	double animation = 0.0;          // seconds
	// --- processor.cc
	int previousMode = -1;
	bool armed[kChannels] = {};
	bool triggered[kChannels] = {};
	double sinceReset[kChannels] = {};
	double lastPitch[kChannels] = {};
	bool synced[kChannels] = {};
	double filteredCv[kChannels] = {};
	int waveformOffset = 0;
	double cvCoef = 0.0, potCoef = 0.0;
	int controlDivider = 1, controlCounter = 1;
	double controlTime = 1.0 / 48000.0;
	float modeLed[kChannels] = {};
	double hzPitch[kChannels] = {1e30, 1e30, 1e30, 1e30};
	double hzOfPitch[kChannels] = {};

	Engine() {
		setSampleRate(48000.0);
		reset();
	}

	void setSampleRate(double sr) {
		sampleTime = 1.0 / sr;
		// The controls: as often as possible at or above the 16384 Hz of the
		// firmware.
		controlDivider = std::max(1, (int) std::floor(sr / kFirmwareRate));
		controlTime = sampleTime * controlDivider;
		controlCounter = controlDivider;
		// filtered_cv_ += (cv - filtered_cv_) >> 6, at 16384 Hz: 3.9 ms.
		cvCoef = 1.0 - std::exp(-controlTime * kFirmwareRate / 64.0);
		// Ui::Poll, every millisecond: (31 * filtered + adc) >> 5: 32 ms.
		potCoef = 1.0 - std::exp(-controlTime * 1000.0 / 32.0);
	}

	/** A module just placed in the rack. */
	void reset() {
		mode = FREE;
		zoom = false;
		primed = false;
		restored = false;
		previousMode = -1;
		waveformOffset = 0;
		controlCounter = controlDivider;
		buttonDown = false;
		longPressDone = false;
		buttonHeld = 0.0;
		animation = 0.0;
		for (int i = 0; i < kChannels; i++) {
			lfo[i].init();
			coarse[i] = 0.0;
			fine[i] = 0.0;
			catchup[i] = false;
			armed[i] = false;
			triggered[i] = false;
			sinceReset[i] = 0.0;
			lastPitch[i] = 0.0;
			synced[i] = false;
			filteredCv[i] = 0.0;
		}
	}

	/** The mode chosen directly (menu), as a short press does it. */
	void setMode(int m) {
		mode = dt::clampi(m, 0, NUM_MODES - 1);
		zoom = false;
		for (int i = 0; i < kChannels; i++)
			fine[i] = 0.0;
	}

	void clearZoom() {
		for (int i = 0; i < kChannels; i++) {
			fine[i] = 0.0;
			catchup[i] = false;
		}
	}

	/** Volts to the signed 16 bits of the converter. */
	static double toAdc(float volts) {
		return dt::clampd(dt::sanitize(volts) * (32768.0 / kCvVolts), -32768.0, 32767.0);
	}

	/** Ui::Poll and Ui::OnSwitchReleased, Ui::OnPotChanged. */
	void processUi(const Controls& c) {
		for (int i = 0; i < kChannels; i++) {
			double adc = faderAdc(c.slider[i]);
			if (!primed) {
				// Ui::Init: "synchronize pots at startup"
				// A patch that is loaded brings its own values back (the
				// flash of the hardware): a slider that is elsewhere has to
				// catch up, as after the zoom.
				potFiltered[i] = adc;
				if (restored && std::fabs(adc - coarse[i]) > 1024.0)
					catchup[i] = true;
				else if (!restored || !catchup[i])
					coarse[i] = adc;
			}
			potFiltered[i] += (adc - potFiltered[i]) * potCoef;
			if (std::fabs(adc - potFiltered[i]) < 0.01)
				potFiltered[i] = adc;
			double v = potFiltered[i];
			if (zoom) {
				// A potentiometer writes the fine value once it has moved
				// (kPotMoveThreshold: 64).
				if (!potMovedInZoom[i] && std::fabs(v - potAtZoom[i]) >= 64.0)
					potMovedInZoom[i] = true;
				if (potMovedInZoom[i])
					fine[i] = v - 32768.0;
			}
			else if (!catchup[i])
				coarse[i] = v;
			else if (std::fabs(v - coarse[i]) < 1024.0) {  // kCatchupThreshold
				coarse[i] = v;
				catchup[i] = false;
			}
		}
		primed = true;
		restored = false;

		// The button: released before 500 ms it steps the mode (or leaves the
		// zoom); held 500 ms it toggles the zoom.
		if (c.button) {
			if (!buttonDown) {
				buttonDown = true;
				longPressDone = false;
				buttonHeld = 0.0;
			}
			buttonHeld += controlTime;
			if (!longPressDone && buttonHeld > 0.5) {
				longPressDone = true;
				if (zoom)
					leaveZoom();
				else
					enterZoom();
			}
		}
		else if (buttonDown) {
			buttonDown = false;
			if (!longPressDone) {
				if (zoom)
					leaveZoom();
				else {
					mode = (mode + 1) % NUM_MODES;
					for (int i = 0; i < kChannels; i++)
						fine[i] = 0.0;
				}
			}
		}
		animation += controlTime;
		if (animation > 1000.0)
			animation -= 1000.0;
	}

	void enterZoom() {
		zoom = true;
		for (int i = 0; i < kChannels; i++) {
			potAtZoom[i] = potFiltered[i];
			potMovedInZoom[i] = false;
		}
	}

	void leaveZoom() {
		zoom = false;
		// "detect if pots have moved during zoom"
		for (int i = 0; i < kChannels; i++) {
			if (std::fabs(potFiltered[i] - coarse[i]) > 1024.0)
				catchup[i] = true;
		}
	}

	/** Processor::SetFrequency, first half: sync or reset. Every sample. */
	void handleTrigger(int i, bool syncMode) {
		if (triggered[i]) {
			if (syncMode) {
				// set_period: one cycle in the time between two pulses.
				if (sinceReset[i] > 0.0)
					lfo[i].freq = std::min(1.0 / sinceReset[i], kMaxHz);
				lfo[i].align();
				synced[i] = true;
			}
			else
				lfo[i].reset();
			armed[i] = false;
			sinceReset[i] = 0.0;
		}
		sinceReset[i] += sampleTime;
	}

	/** Processor::SetFrequency, second half: the pitch. At the control rate. */
	void setPitch(int i) {
		double pitch = adcToPitch(coarse[i], fine[i], filteredCv[i]);
		// kUnsyncPotThreshold = INT16_MAX / 20
		if (!synced[i] || std::fabs(pitch - lastPitch[i]) > 32767.0 / 20.0) {
			// The exponential is only taken again when the pitch has moved.
			if (pitch != hzPitch[i]) {
				hzPitch[i] = pitch;
				hzOfPitch[i] = std::min(pitchToHz(pitch), kMaxHz);
			}
			lfo[i].freq = hzOfPitch[i];
			lastPitch[i] = pitch;
			synced[i] = false;
		}
	}

	/** Processor::Process: one sample. The firmware reads its controls and
	sets its frequencies 16384 times a second; here that part runs every
	`controlDivider` samples, never less often than the firmware does, and the
	oscillators, the reset inputs and the outputs run at every sample. */
	void process(const Controls& c, Outputs& out) {
		bool tick = ++controlCounter >= controlDivider;
		if (tick) {
			controlCounter = 0;
			processUi(c);
			for (int i = 0; i < kChannels; i++) {
				double cv = toAdc(c.cv[i]);
				filteredCv[i] += (cv - filteredCv[i]) * cvCoef;
				if (std::fabs(cv - filteredCv[i]) < 1e-3)
					filteredCv[i] = cv;
			}
		}

		// "reset the LFOs if mode changed"
		if (mode != previousMode) {
			for (int i = 0; i < kChannels; i++)
				lfo[i].init();
			previousMode = mode;
			waveformOffset = 0;
			tick = true;
		}

		for (int i = 0; i < kChannels; i++) {
			// kResetThresholdLow = 10000, kResetThresholdHigh = 20000
			double r = toAdc(c.reset[i]);
			if (r < 10000.0)
				armed[i] = true;
			triggered[i] = r > 20000.0 && armed[i];
		}

		if (mode == FREE) {
			for (int i = 0; i < kChannels; i++) {
				handleTrigger(i, c.sync);
				if (tick)
					setPitch(i);
			}
		}
		else {
			handleTrigger(0, c.sync);
			if (tick)
				setPitch(0);
			// "reset 2 holds the LFOs", "reset 3 changes direction",
			// "reset 4 changes waveform"
			lfo[0].hold = triggered[1];
			lfo[0].direction = !triggered[2];
			if (triggered[3]) {
				waveformOffset = (waveformOffset + 1) % 4;
				armed[3] = false;
			}
			for (int i = 1; i < kChannels; i++) {
				if (tick) {
					if (mode == QUAD) {
						lfo[i].level = adcToLevel(coarse[i], fine[i], filteredCv[i]);
						lfo[i].initialPhase = (kChannels - i) * 0.25;
					}
					else if (mode == PHASE)
						lfo[i].initialPhase = adcToPhase(coarse[i], fine[i], filteredCv[i]);
					else
						lfo[i].divider = adcToDivider(coarse[i], fine[i], filteredCv[i]);
				}
				// "when 1st channel resets, all other channels reset"
				if (mode == DIVIDE && !c.sync && triggered[0])
					lfo[i].reset();
			}
		}

		// "send to DAC and step". The linked channels take the phase of the
		// first (Lfo::link_to) and count its cycles.
		int s = ((c.shapeBits + waveformOffset) % 4) + 1;
		if (mode == FREE) {
			for (int i = 0; i < kChannels; i++)
				lfo[i].step(sampleTime);
		}
		else {
			int wrapped = lfo[0].step(sampleTime);
			for (int i = 1; i < kChannels; i++) {
				lfo[i].phase = lfo[0].phase;
				lfo[i].direction = lfo[0].direction;
				lfo[i].alignPhase = lfo[0].alignPhase;
				lfo[i].freq = lfo[0].freq;
				lfo[i].cycles += wrapped;
				lfo[i].updateDivided();
				if (lfo[i].stepTime >= 0.0)
					lfo[i].stepTime += sampleTime;
			}
		}
		for (int i = 0; i < kChannels; i++) {
			double ph = lfo[i].visiblePhase();
			double sine = lfo[i].sampleAt(SINE, ph);
			out.sine[i] = (float) (kOutVolts * sine);
			out.asgn[i] = (float) (kOutVolts * lfo[i].sampleAt((Shape) s, ph));
			// ESTIMATE: see the header.
			out.square[i] = ph >= 0.5 ? kOutVolts : -kOutVolts;
			out.sliderLed[i] = (float) std::max(sine, 0.0);
		}

		// Ui::Poll, "paint the interface". The counter of the firmware runs
		// at 1 kHz.
		if (tick) {
			long count = (long) (animation * 1000.0);
			if (zoom) {
				for (int i = 0; i < kChannels; i++)
					modeLed[i] = (i == mode && (count & 128)) ? 1.f : 0.f;
			}
			else {
				bool flash = (count & 64) && (count & 32) && (count & 16);
				for (int i = 0; i < kChannels; i++) {
					bool on = i == mode;
					if (catchup[i])
						on = on ? !flash : flash;
					modeLed[i] = on ? 1.f : 0.f;
				}
			}
		}
		for (int i = 0; i < kChannels; i++)
			out.modeLed[i] = modeLed[i];
	}

	/** The waveform at the ASGN outputs now. */
	Shape currentShape(int shapeBits) const {
		return (Shape) (((shapeBits + waveformOffset) % 4) + 1);
	}
};

}  // namespace batumi
