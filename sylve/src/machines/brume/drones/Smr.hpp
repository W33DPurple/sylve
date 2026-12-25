// SMR: the engine of the 4ms Spectral Multiband Resonator.
//
// Ported from the open-source firmware of the module, version 5 (FW_VERSION
// 0x05), Copyright (c) 2015 Dan Green, MIT licence: filter.c, rotation.c,
// params.c, envout_pwm.c, led_ring.c and leds.c, kept in ref/smr_firmware
// with their licence. The names of the firmware are kept so that each part
// can be read against its source; what each function ports is named above it.
//
// THE SAMPLE RATE. The firmware runs at 96 kHz and everything in it is
// written for that rate: the tables of filter coefficients, the decay of the
// resonators, the calibration of the second pass, the time constants. The
// engine therefore always runs at 96 kHz, in blocks of 16 samples as the
// hardware does, and the audio is resampled in and out (Resampler.hpp) when
// the host is at another rate. At 96 kHz nothing is resampled.
//
// FROM THE FIRMWARE:
//   - the three filters: two-pass and one-pass resonators (MAXQ) and the
//     biquads (BpRe), their coefficients, the Q curve, the gain compensation,
//     the crossfade between the two passes and its calibration table;
//   - the 19 banks of 11 scales of 20 steps (the 20th bank is the user bank
//     of the hardware, which is not there);
//   - rotation, spread, scale change, scale rotation, locks, and the morph
//     that crossfades each channel between two filters;
//   - the level smoothing and the CV Slew; the envelope followers (fast,
//     slow, trigger) and the 1 V/octave outputs; the Freq Nudge and the Freq
//     inputs; the transposition; the light ring, the channel colours and the
//     16 colour schemes.
// FROM THE MANUAL (ref/SMR-manual-1.1.1.pdf):
//   - the active range of each jack (level CV 0 to 5 V, Freq 0 to 10 V,
//     Rotate CV and Scale CV 0 to 5 V, Morph and Spread CV 0 to 10 V), the
//     2 V threshold of the trigger and lock inputs, the 0 to 8 V of the Env
//     Outs, the normalisation of the jacks, the noise at the input;
//   - the input clips at about +/-9.6 V: with INPUT_LED_CLIP_LEVEL of the
//     firmware (0x58000000, 68.75 % of full scale) that puts the full scale
//     of the input converter at 13.96 V.
// ESTIMATED:
//   - the full scale of the output converter: taken equal to the input's
//     (the module has unity gain), and the output amplifiers clip at 10.5 V;
//   - the RES (Q) CV range, 0 to 5 V for the whole range (the manual gives
//     +5 V as the top);
//   - the level of the noise normalised to the input: 5 V peak;
//   - the rate of the main loop of the firmware, which is not timed: here
//     once per block (6 kHz). It sets the smoothing of the Scale CV (17 ms)
//     and the blinking of a locked channel on the ring (5 Hz here).
// NOT REPRODUCED:
//   - the timers of the firmware run at 20.5 kHz (motion, Freq inputs) and
//     5.6 kHz (envelopes): here once per block (6 kHz) and every 17 samples
//     (5.65 kHz);
//   - the Freq Nudge knobs do not "sleep" until moved after power-up;
//   - the RES (Q) CV is smoothed all the time (the firmware only updates its
//     filter when the converter moves by more than 15 counts, which leaves a
//     steady voltage short of its value);
//   - the user bank, the forbidden notes, the slots, the tracking trims.
// ADDED FOR VCV RACK (not on the hardware):
//   - the TUNE (V/OCT) input: a polyphonic cable that tunes the six
//     resonators from outside, in place of the scale tables. Everything about
//     it is in the section "TUNE" below. With no cable there the engine does
//     what it did before the input existed, sample for sample
//     (tests/test_drones.cpp, testSmrUnpatchedReference).
#pragma once
#include "Common.hpp"
#include "Resampler.hpp"
#include "SmrTables.hpp"

namespace smr {

constexpr int NUM_CHANNELS = 6;
constexpr int NUM_FILTS = 20;
constexpr int NUMSCALES = 11;
constexpr int NUMSCALEBANKS = tables::NUM_BANKS;
constexpr int NUM_COLORSCHEMES = 16;
constexpr int BLOCK = 16;               // MONO_BUFSZ
constexpr double kRate = 96000.0;       // SAMPLERATE
constexpr float kFullScale = 2147483648.f;
/** MANUAL + FIRMWARE: 9.6 V is 68.75 % of the input full scale. */
constexpr float kInVolts = 9.6f / 0.6875f;
/** ESTIMATE: the output converter has the full scale of the input's. */
constexpr float kOutVolts = kInVolts;
/** ESTIMATE: the output amplifiers run from the +/-12 V of the rack and stop
about 1.5 V short of it: the full scale above is never reached. */
constexpr float kRailVolts = 10.5f;
/** ESTIMATE: peak level of the noise normalised to the odds input. */
constexpr float kNoiseVolts = 5.f;
/** FIRMWARE: exp_1voct.h says the Freq jacks reach the converter through a
200k / 100k divider: a volt is 4095 / 3.3 / 3 = 413.6 counts, and the table
doubles every 413.7 counts. (The BASE_TRACKOFFSET of -11 counts, which trims
the offset of the real input, is left out with that offset.) */
constexpr float kFreqCountsPerVolt = 4095.f / 9.9f;
/** MANUAL: Env Out jacks, 0 to 8 V for the 4096 steps of their PWM. */
constexpr float kEnvVolts = 8.f;

// --- TUNE (V/OCT), added for VCV Rack
/** 0 V on the cable is C4, the convention of Rack. */
constexpr double kTuneC4Hz = 261.6256;
/** The cable is folded by octaves into C0 (16.35 Hz) .. C10 (16.7 kHz): the
tables of the firmware go from 13.75 Hz up, and its resonators stop at 20 kHz. */
constexpr float kTuneLowVolts = -4.f;
constexpr float kTuneHighVolts = 6.f;
/** The shortest glide from a pitch to the next, in seconds: Morph at its
default (12 ms a step on the hardware) is just above it. */
constexpr float kTuneMinGlide = 0.010f;
/** "hard limit at 20k" of filter.c: 2 * pi * 20000 / 96000. */
constexpr float kC1Limit = 1.30899581f;
/** A mono cable: the six resonators stack octaves and fifths on its note
(root, fifth, octave, twelfth, two octaves, two octaves and a fifth), in
volts. */
inline const float TUNE_MONO_STACK[6] = {0.f, 7.f / 12.f, 1.f, 19.f / 12.f, 2.f, 31.f / 12.f};

/** The coefficient of a resonator from its frequency, as the firmware makes
its tables (user_scales.c: "coef = 2 * pi * FREQ / SAMPLERATE"). */
inline double coefFromHz(double hz) {
	return 2.0 * dt::kPi * hz / 96000.0;
}

/** The biquad of the BpRe filter from `w0` = coefFromHz(f) and its Q. The
firmware only has the results (filter_bpre_coefs_*_800Q and _2Q); this is the
formula that gives its numbers back, to 4e-5 over its 21 files: a pole of
radius exp(-w0 / (2 Q)), the peak on w0, and a gain of 1 - r^2 at Q = 2 and
20 times that at Q = 800 (sqrt(Q / 2)). In the order of the tables: the gain,
the coefficient of z^-2, that of z^-1. */
inline void bpreFromCoef(double w0, double q, float out[3]) {
	double a2 = std::exp(-w0 / q);
	out[0] = (float) ((1.0 - a2) * std::sqrt(q / 2.0));
	out[1] = (float) a2;
	out[2] = (float) (-(1.0 + a2) * std::cos(w0));
}

/** A pitch in volts, moved by whole octaves into the range of the
resonators. */
inline float tuneFold(float volts) {
	if (!(volts > -1000.f && volts < 1000.f))
		return 0.f;
	if (volts < kTuneLowVolts)
		volts += std::ceil(kTuneLowVolts - volts);
	if (volts >= kTuneHighVolts)
		volts -= std::floor(volts - kTuneHighVolts) + 1.f;
	return volts;
}

/** What the cable asks of slot `slot` (0..5), in volts, before folding. Six
channels or more: channel `slot`. Two to five: the channels in order, then
again an octave higher, and so on. One: TUNE_MONO_STACK on its note. */
inline float tuneSlotVolts(const float* cv, int channels, int slot) {
	if (channels <= 1)
		return cv[0] + TUNE_MONO_STACK[slot];
	if (channels >= 6)
		return cv[slot];
	return cv[slot % channels] + (float) (slot / channels);
}

enum FilterType { MAXQ, BPRE };
enum FilterMode { TWOPASS, ONEPASS };
enum EnvMode { ENV_SLOW, ENV_FAST, ENV_TRIG, ENV_VOLTOCT };
enum EnvSwitch { SWITCH_FAST, SWITCH_TRIG, SWITCH_SLOW };

// CROSSFADE of filter.h
constexpr float CROSSFADE_POINT = 4095.f * 2.f / 3.f;
constexpr float CROSSFADE_WIDTH = 1800.f;
constexpr float CF_MIN = CROSSFADE_POINT - CROSSFADE_WIDTH / 2.f;
constexpr float CF_MAX = CROSSFADE_POINT + CROSSFADE_WIDTH / 2.f;
constexpr float SLIDER_CLIP_LEVEL = (float) 0x50000000;
constexpr float INPUT_LED_CLIP_LEVEL = (float) 0x58000000;
constexpr float CHANNEL_LEVEL_MIN_LPF = 0.75f;
constexpr int SPREAD_ADC_HYSTERESIS = 75;

/** DEFAULT_COLOR_CH of led_ring.c: 16 schemes, 6 channels, red green blue on
a scale of 1023. */
inline const float DEFAULT_COLOR_CH[NUM_COLORSCHEMES][NUM_CHANNELS][3] = {
	{{0, 0, 761}, {0, 770, 766}, {0, 766, 16}, {700, 700, 700}, {763, 154, 0}, {766, 0, 112}},
	{{0, 0, 761}, {0, 780, 766}, {768, 767, 764}, {493, 768, 2}, {763, 154, 0}, {580, 65, 112}},
	{{767, 0, 0}, {767, 28, 386}, {0, 0, 764}, {0, 320, 387}, {767, 768, 1}, {767, 774, 765}},
	{{0, 0, 761}, {106, 0, 508}, {762, 769, 764}, {0, 767, 1}, {706, 697, 1}, {765, 179, 1}},
	{{0, 0, 900}, {200, 200, 816}, {800, 800, 800}, {900, 400, 800}, {900, 500, 202}, {800, 200, 0}},
	{{0, 0, 766}, {766, 150, 0}, {0, 50, 766}, {766, 100, 0}, {0, 150, 766}, {766, 50, 0}},
	{{0, 0, 1000}, {0, 100, 766}, {0, 200, 666}, {0, 300, 500}, {0, 350, 500}, {0, 350, 400}},
	{{895, 663, 1023}, {895, 663, 1023}, {895, 663, 1023}, {895, 663, 1023}, {895, 663, 1023}, {895, 663, 1023}},
	{{1023, 1, 1023}, {1023, 0, 602}, {1021, 0, 217}, {1023, 0, 118}, {1023, 0, 105}, {1023, 4, 65}},
	{{1023, 1, 0}, {1023, 33, 0}, {1023, 139, 0}, {1023, 275, 0}, {1023, 446, 0}, {1023, 698, 0}},
	{{0, 1023, 0}, {0, 1022, 0}, {1, 1020, 4}, {0, 1023, 164}, {1, 1023, 86}, {0, 1023, 94}},
	{{612, 37, 0}, {614, 0, 203}, {126, 0, 898}, {0, 1023, 461}, {894, 1023, 0}, {941, 996, 1000}},
	{{1021, 1, 0}, {1021, 1, 0}, {1021, 1, 0}, {1021, 1, 0}, {1021, 1, 0}, {1021, 1, 0}},
	{{1023, 1023, 0}, {1022, 1021, 1}, {1021, 1022, 32}, {1023, 1023, 110}, {1023, 1023, 164}, {1023, 1023, 222}},
	{{100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}},
	{{100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}},
};

/** SCALE_BANK_COLOR of led_ring.c: the colour of each bank on the ring while
the scale is shown. */
inline const float SCALE_BANK_COLOR[30][3] = {
	{1, 928, 954}, {1, 318, 947}, {1, 94, 950}, {1, 12, 954}, {1, 1, 379}, {1, 1, 186},
	{941, 366, 954}, {935, 116, 928}, {941, 35, 947}, {954, 1, 282}, {904, 1, 126}, {800, 1, 50},
	{502, 309, 43}, {947, 388, 21}, {949, 256, 21}, {954, 176, 21}, {954, 130, 22}, {954, 55, 21},
	{588, 928, 199}, {274, 954, 67}, {83, 949, 1}, {1, 239, 1}, {1, 101, 9}, {1, 25, 4},
	{100, 100, 100}, {200, 200, 200}, {400, 400, 400}, {600, 600, 600}, {800, 800, 800}, {1000, 1000, 1000},
};

/** The group of a bank and its place in it (display_scale). */
inline int bankColorIndex(int bank) {
	if (bank <= 5)
		return bank;
	if (bank <= 8)
		return 6 + bank - 6;
	if (bank <= 12)
		return 12 + bank - 9;
	return 18 + std::min(bank - 13, 5);
}

/** The frequency, in Hz, of a step of a scale of a bank: the table holds
2 * pi * f / 96000. */
inline double stepHz(int bank, int scale, int step) {
	return tables::maxq[bank][scale * 21 + step] * kRate / (2.0 * dt::kPi);
}

struct Controls {
	float inOdds = 0.f, inEvens = 0.f;          // volts
	bool oddsPatched = false, evensPatched = false;
	float slider[NUM_CHANNELS] = {};            // 0..1
	float levelCv[NUM_CHANNELS] = {};           // volts, 0..5
	bool levelCvPatched[NUM_CHANNELS] = {};
	float nudge[2] = {};                        // odds, evens: 0..1
	float freqCv[2] = {};                       // volts, 0..10
	bool mod135 = true;                         // false: channel 1 only
	bool mod246 = true;                         // false: channel 6 only
	bool lockButton[NUM_CHANNELS] = {};
	float lockGate[2] = {};                     // volts
	float q = 0.f, qCv = 0.f;                   // 0..1, volts 0..5
	float morph = 0.f, morphCv = 0.f;           // 0..1, volts 0..10
	float spread = 0.f, spreadCv = 0.f;         // 0..1, volts 0..10
	bool scaleMode = false;                     // the ROTATE knob changes the scale
	float rotTrigCw = 0.f, rotTrigCcw = 0.f;    // volts
	float rotateCv = 0.f, scaleCv = 0.f;        // volts, 0..5
	bool scaleRotation = false;
	bool cvSlew = false;
	int envSwitch = SWITCH_FAST;
	bool envPre = false;
	// TUNE (V/OCT), added for VCV Rack: a polyphonic cable, 1 V/octave.
	bool tunePatched = false;
	int tuneChannels = 0;
	float tuneCv[NUM_CHANNELS] = {};            // volts, 0 V = C4
};

struct Outputs {
	float outOdds = 0.f, outEvens = 0.f;        // volts
	float env[NUM_CHANNELS] = {};               // volts
	float ring[NUM_FILTS][3] = {};              // 0..1
	float envLed[NUM_CHANNELS][3] = {};
	float lockLed[NUM_CHANNELS] = {};
	float sliderLed[NUM_CHANNELS] = {};
	float clipLed = 0.f;
};

struct Engine {
	// --- menu settings (system mode of the hardware)
	int filter_type = MAXQ;
	int filter_mode = TWOPASS;
	int cur_colsch = 0;
	bool voltOct = false;                 // 1 V/octave on the Env Outs
	float coarse_adj[NUM_CHANNELS];       // transposition: a frequency ratio

	// --- params.c
	uint8_t note[NUM_CHANNELS];
	uint8_t scale[NUM_CHANNELS];
	uint8_t scale_bank[NUM_CHANNELS];
	uint8_t lock[NUM_CHANNELS];
	uint8_t q_locked[NUM_CHANNELS];
	bool lock_pressed[NUM_CHANNELS];
	float freq_nudge[NUM_CHANNELS];
	float freq_shift[NUM_CHANNELS];
	float channel_level[NUM_CHANNELS];
	float CHANNEL_LEVEL_LPF = CHANNEL_LEVEL_MIN_LPF;
	float qval[NUM_CHANNELS];
	float qval_goal[NUM_CHANNELS];
	float prev_qval[NUM_CHANNELS];
	float qvalcv = 0.f, qpot_lpf = 0.f;
	int q_poll_ctr = 0;
	int env_track_mode = ENV_FAST;
	bool env_pre = false;
	float envspeed_attack = 0.9990f, envspeed_decay = 0.9991f;
	bool rotate_to_next_scale = false;
	bool old_cvlag = false;
	bool cvlagPrimed = false;
	// Freq inputs: moving average and bracket (lpf.c)
	static constexpr int kFreqFir = 12;
	float freqFir[2][kFreqFir];
	int freqFirIndex[2];
	float freqLpf[2];
	int freqBracketed[2];
	// Rotate CV and Scale CV
	int old_rotcv_adc = 0;
	int old_rot_offset = 0;
	int t_old_scalecv = 0;
	float scalecv_lpf = 0.f;
	// --- rotation.c
	int8_t motion_fadeto_note[NUM_CHANNELS];
	int8_t motion_fadeto_scale[NUM_CHANNELS];
	int8_t motion_rotate = 0;
	int8_t motion_spread_dest[NUM_CHANNELS];
	int8_t motion_spread_dir[NUM_CHANNELS];
	int motion_notejump = 0;
	int8_t motion_scale_dest[NUM_CHANNELS];
	int8_t motion_scalecv_overage[NUM_CHANNELS];
	float motion_morphpos[NUM_CHANNELS];
	float f_morph = 0.f;
	uint32_t freqblock = 0;
	int spread = 1;
	int old_spread = 1;
	bool spreadPrimed = false;
	// --- filter.c
	float buf_a[NUM_CHANNELS][NUMSCALES][NUM_FILTS][3];
	float buf[NUM_CHANNELS][NUMSCALES][NUM_FILTS][3];
	float filter_out[NUM_CHANNELS * 2][BLOCK];
	uint8_t old_scale_bank[NUM_CHANNELS];
	int old_filter_type = -1;
	int level_poll_ctr[NUM_CHANNELS];
	float prev_level[NUM_CHANNELS];
	float level_goal[NUM_CHANNELS];
	float level_inc[NUM_CHANNELS];
	// --- envout_pwm.c
	float ENVOUT_preload[NUM_CHANNELS];
	float ENVOUT_PWM[NUM_CHANNELS];
	float envelope[NUM_CHANNELS];
	float stored_trigger_level[NUM_CHANNELS];
	int env_trigout[NUM_CHANNELS];
	int env_low_ctr[NUM_CHANNELS];
	int envTick = 0;
	// --- led_ring.c, leds.c
	bool flag_update_LED_ring = true;
	int led_ring_update_ctr = 0;
	int lockFlashCtr = 0;
	bool lockFlash = false;
	int scaleFlash = 0;
	int elacs_ctr[NUMSCALES];
	float sliderClip[NUM_CHANNELS];
	float inputClip = 0.f;
	float ringOut[NUM_FILTS][3];
	float envLedOut[NUM_CHANNELS][3];
	// --- the jacks
	dt::Schmitt rotCw, rotCcw, lockGate[2];
	int pendingSteps = 0;
	bool scaleMode = false;
	uint32_t noiseState = 0x12345678u;
	// --- adc_buffer and potadc_buffer of the firmware, 0..4095
	int adcMorph = 0, adcQ = 0, adcSpread = 0, adcRotCv = 0, adcScale = 0;
	int adcLevel[NUM_CHANNELS];
	int adcSlider[NUM_CHANNELS];
	int adcNudge[2], adcFreq[2];
	int adcQPot = 0;
	// --- the bridge to the rate of the host
	dt::SincResampler upOdds, upEvens, downOdds, downEvens;
	float inL[BLOCK], inR[BLOCK], outL[BLOCK], outR[BLOCK];
	int blockFill = 0;
	static constexpr int kFifo = 1024;
	float fifoOdds[kFifo], fifoEvens[kFifo];
	int fifoRead = 0, fifoCount = 0;
	int fifoPrime = 0;
	bool fifoStarted = false;
	float lastOdds = 0.f, lastEvens = 0.f;
	double hostRate = 48000.0;
	Controls ctl;
	// --- TUNE (V/OCT), added for VCV Rack (see the section "TUNE")
	bool tune_patched = false;            // a cable is there, this block
	bool tune_busy = false;               // the scale tables may not start a morph
	bool tune_on[NUM_CHANNELS];           // the channel is tuned from outside
	bool tune_fresh[NUM_CHANNELS];        // ... since this block: nothing to ramp from
	float tune_cur[NUM_CHANNELS];         // its pitch now, in volts (0 V = C4)
	float tune_from[NUM_CHANNELS];        // the glide: from, to, how far (0..1)
	float tune_to[NUM_CHANNELS];
	float tune_pos[NUM_CHANNELS];
	float tune_cv[NUM_CHANNELS];          // the last sane voltage of each cable channel
	int tune_rotate = 0;                  // ROTATE: resonator n takes slot n + tune_rotate
	int tune_kind[NUM_CHANNELS];          // the filter the ramps below belong to
	float tune_c1[NUM_CHANNELS];          // coefficients at the end of the last block
	float tune_c1w[NUM_CHANNELS];
	float tune_bp[NUM_CHANNELS][3];

	Engine() {
		reset();
		setSampleRate(48000.0);
	}

	// ---------------------------------------------------------------------
	// Set-up
	// ---------------------------------------------------------------------

	/** set_default_param_values of params.c, and the statics of the other
	files at power-up. */
	void reset() {
		filter_type = MAXQ;
		filter_mode = TWOPASS;
		cur_colsch = 0;
		voltOct = false;
		for (int i = 0; i < NUM_CHANNELS; i++) {
			note[i] = i + 5;
			scale[i] = 6;
			motion_fadeto_scale[i] = scale[i];
			motion_scale_dest[i] = scale[i];
			scale_bank[i] = 0;
			motion_spread_dir[i] = 0;
			motion_spread_dest[i] = note[i];
			motion_fadeto_note[i] = note[i];
			motion_morphpos[i] = 0.f;
			freq_shift[i] = 1.f;
			freq_nudge[i] = 1.f;
			motion_scalecv_overage[i] = 0;
			coarse_adj[i] = 1.f;
			lock[i] = 0;
			q_locked[i] = 0;
			lock_pressed[i] = false;
			tune_on[i] = false;
			tune_cur[i] = tune_from[i] = tune_to[i] = 0.f;
			tune_pos[i] = 1.f;
			tune_cv[i] = 0.f;
		}
		tune_rotate = 0;
		tune_patched = false;
		tune_busy = false;
		motion_notejump = 0;
		motion_rotate = 0;
		freqblock = 0;
		spread = 1;
		old_spread = 1;
		spreadPrimed = false;
		old_rotcv_adc = 0;
		old_rot_offset = 0;
		t_old_scalecv = 0;
		scalecv_lpf = 0.f;
		pendingSteps = 0;
		scaleMode = false;
		clearRuntime();
	}

	/** What a power cycle clears and a patch does not keep. */
	void clearRuntime() {
		for (int i = 0; i < NUM_CHANNELS; i++) {
			channel_level[i] = 0.f;
			qval[i] = 0.f;
			qval_goal[i] = 0.f;
			prev_qval[i] = 0.f;
			old_scale_bank[i] = 0xFF;
			level_poll_ctr[i] = 0;
			prev_level[i] = 0.f;
			level_goal[i] = 0.f;
			level_inc[i] = 0.f;
			ENVOUT_preload[i] = 0.f;
			ENVOUT_PWM[i] = 0.f;
			envelope[i] = 0.f;
			stored_trigger_level[i] = 0.f;
			env_trigout[i] = 0;
			env_low_ctr[i] = 0;
			sliderClip[i] = 0.f;
			adcLevel[i] = 4095;
			adcSlider[i] = 0;
			tune_fresh[i] = true;
			tune_kind[i] = -1;
			tune_c1[i] = tune_c1w[i] = 0.f;
			tune_bp[i][0] = tune_bp[i][1] = tune_bp[i][2] = 0.f;
			for (int c = 0; c < 3; c++)
				envLedOut[i][c] = 0.f;
		}
		for (int i = 0; i < NUMSCALES; i++)
			elacs_ctr[i] = 0;
		for (int i = 0; i < NUM_FILTS; i++)
			for (int c = 0; c < 3; c++)
				ringOut[i][c] = 0.f;
		for (int j = 0; j < 2; j++) {
			for (int i = 0; i < kFreqFir; i++)
				freqFir[j][i] = 0.f;
			freqFirIndex[j] = 0;
			freqLpf[j] = 0.f;
			freqBracketed[j] = 0;
			adcNudge[j] = 0;
			adcFreq[j] = 0;
			lockGate[j].reset();
		}
		rotCw.reset();
		rotCcw.reset();
		clearFilters();
		for (int j = 0; j < NUM_CHANNELS * 2; j++)
			for (int i = 0; i < BLOCK; i++)
				filter_out[j][i] = 0.f;
		qvalcv = 0.f;
		qpot_lpf = 0.f;
		q_poll_ctr = 0;
		f_morph = 0.f;
		cvlagPrimed = false;
		old_cvlag = false;
		CHANNEL_LEVEL_LPF = CHANNEL_LEVEL_MIN_LPF;
		old_filter_type = -1;
		envTick = 0;
		flag_update_LED_ring = true;
		led_ring_update_ctr = 0;
		lockFlashCtr = 0;
		lockFlash = false;
		scaleFlash = 0;
		inputClip = 0.f;
		blockFill = 0;
		fifoRead = 0;
		fifoCount = 0;
		fifoStarted = false;
		lastOdds = lastEvens = 0.f;
		for (int i = 0; i < BLOCK; i++)
			inL[i] = inR[i] = outL[i] = outR[i] = 0.f;
		upOdds.clear();
		upEvens.clear();
		downOdds.clear();
		downEvens.clear();
	}

	void clearFilters() {
		for (int c = 0; c < NUM_CHANNELS; c++)
			clearChannel(c);
	}

	void clearChannel(int c) {
		for (int s = 0; s < NUMSCALES; s++)
			for (int f = 0; f < NUM_FILTS; f++)
				for (int k = 0; k < 3; k++) {
					buf[c][s][f][k] = 0.f;
					buf_a[c][s][f][k] = 0.f;
				}
	}

	void setSampleRate(double sr) {
		hostRate = sr;
		upOdds.configure(sr, kRate);
		upEvens.configure(sr, kRate);
		downOdds.configure(kRate, sr);
		downEvens.configure(kRate, sr);
		blockFill = 0;
		fifoRead = 0;
		fifoCount = 0;
		fifoStarted = false;
		// A block of 16 samples at 96 kHz comes out at once: this many host
		// samples must be waiting before the first is taken.
		fifoPrime = (int) std::ceil(BLOCK * sr / kRate) + 2;
	}

	/** Delay of the audio through the engine, in seconds. */
	double latency() const {
		return upOdds.latency() / hostRate + (BLOCK + downOdds.latency()) / kRate + fifoPrime / hostRate;
	}

	/** After `note`, `scale`, `scale_bank` and `lock` were written from a
	patch: nothing is moving. */
	void settle() {
		for (int i = 0; i < NUM_CHANNELS; i++) {
			note[i] = (uint8_t) dt::clampi(note[i], 0, NUM_FILTS - 1);
			scale[i] = (uint8_t) dt::clampi(scale[i], 0, NUMSCALES - 1);
			scale_bank[i] = (uint8_t) dt::clampi(scale_bank[i], 0, NUMSCALEBANKS - 1);
			motion_fadeto_note[i] = note[i];
			motion_spread_dest[i] = note[i];
			motion_fadeto_scale[i] = scale[i];
			motion_scale_dest[i] = scale[i];
			motion_spread_dir[i] = 0;
			motion_morphpos[i] = 0.f;
		}
		motion_rotate = 0;
		motion_notejump = 0;
		flag_update_LED_ring = true;
	}

	/** The bank of every unlocked channel (process_rotary_button: "Set all
	unlocked scale_banks to the same value"). */
	void setBank(int bank) {
		bank = dt::clampi(bank, 0, NUMSCALEBANKS - 1);
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (lock[i] != 1)
				scale_bank[i] = (uint8_t) bank;
		}
		flag_update_LED_ring = true;
	}

	/** The bank of the first unlocked channel: what the menu ticks. */
	int currentBank() const {
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (lock[i] != 1)
				return scale_bank[i];
		}
		return scale_bank[0];
	}

	/** Q-lock of a channel: it keeps the Q it has now (param_read_q, "if lock
	button is being held down, then q_lock the channel"). */
	void setQLock(int i, bool on) {
		q_locked[i] = on ? 1 : 0;
		if (on)
			qval_goal[i] = qval[i];
	}

	// ---------------------------------------------------------------------
	// rotation.c
	// ---------------------------------------------------------------------

	void change_scale_up() {
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (lock[i] != 1 && motion_scale_dest[i] < NUMSCALES - 1)
				motion_scale_dest[i]++;
		}
	}

	void change_scale_down() {
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (lock[i] != 1 && motion_scale_dest[i] > 0)
				motion_scale_dest[i]--;
		}
	}

	void jump_scale_with_cv(int shift_amt) {
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (lock[i] == 1)
				continue;
			int this_shift_amt = shift_amt;
			if (this_shift_amt < 0 && motion_scalecv_overage[i] > 0) {
				if (-this_shift_amt > motion_scalecv_overage[i]) {
					this_shift_amt += motion_scalecv_overage[i];
					motion_scalecv_overage[i] = 0;
				}
				else {
					motion_scalecv_overage[i] += this_shift_amt;
					this_shift_amt = 0;
				}
			}
			int dest = motion_scale_dest[i] + this_shift_amt;
			if (dest < 0)
				dest = 0;
			if (dest > NUMSCALES - 1) {
				motion_scalecv_overage[i] = (int8_t) (dest - (NUMSCALES - 1));
				dest = NUMSCALES - 1;
			}
			motion_scale_dest[i] = (int8_t) dest;
		}
	}

	void rotate_down() {
		// "if we were rotating down, reverse direction. Otherwise add to
		// current direction"
		if (motion_rotate >= 0)
			motion_rotate = -1;
		else if (motion_rotate > -100)
			motion_rotate--;
	}

	void rotate_up() {
		if (motion_rotate <= 0)
			motion_rotate = 1;
		else if (motion_rotate < 100)
			motion_rotate++;
	}

	bool is_morphing() const {
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (motion_morphpos[i] != 0.f)
				return true;
		}
		return false;
	}

	bool blocked(int n) const {
		return (freqblock & (1u << n)) != 0;
	}

	void update_spread(int t_spread) {
		int test_motion[NUM_CHANNELS] = {99, 99, 0, 99, 99, 99};
		int base_note = motion_fadeto_note[2];
		spread = t_spread;
		int spread_out = spread > old_spread ? 1 : -1;
		old_spread = spread;

		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (lock[i] == 1 || i == 2) {
				test_motion[i] = motion_fadeto_note[i];
				continue;
			}
			// "Set spread direction. Note spread_dir[2] remains 0"
			if (i < 2)
				motion_spread_dir[i] = (int8_t) -spread_out;
			if (i > 2)
				motion_spread_dir[i] = (int8_t) spread_out;
			// "Find an open filter channel: our starting point is based on
			// the location of channel 2, and spread outward from there"
			int offset = (i - 2) * spread;
			int test_spot = base_note + offset;
			test_spot -= motion_spread_dir[i];
			bool is_distinct = false;
			int k = 0;
			while (!is_distinct && k < NUM_FILTS + 1) {
				test_spot += motion_spread_dir[i];
				while (test_spot >= NUM_FILTS)
					test_spot -= NUM_FILTS;
				while (test_spot < 0)
					test_spot += NUM_FILTS;
				is_distinct = true;
				for (int j = 0; j < NUM_CHANNELS; j++) {
					if ((i != j && ((test_spot == test_motion[j] && j < i) || (test_spot == motion_fadeto_note[j] && (lock[j] == 1 || j == 2)))) || blocked(test_spot))
						is_distinct = false;
				}
				k++;
			}
			test_motion[i] = test_spot;
		}
		for (int i = 0; i < NUM_CHANNELS; i++)
			motion_spread_dest[i] = (int8_t) test_motion[i];
	}

	/** Once per audio sample. */
	void update_morph() {
		f_morph *= 0.999f;
		f_morph += 0.001f * (tables::exp_4096[adcMorph] / 16.f);
		for (int chan = 0; chan < NUM_CHANNELS; chan++) {
			if (motion_morphpos[chan] > 0.f)
				motion_morphpos[chan] += f_morph;
			if (motion_morphpos[chan] >= 1.f)
				motion_morphpos[chan] = 1.f;
		}
	}

	bool fadetoTaken(int chan) const {
		if (blocked(motion_fadeto_note[chan]))
			return true;
		for (int t = 0; t < NUM_CHANNELS; t++) {
			if (chan != t && motion_fadeto_note[chan] == motion_fadeto_note[t] && (lock[t] == 1 || t < chan))
				return true;
		}
		return false;
	}

	bool spreadDestTaken(int chan) const {
		if (blocked(motion_spread_dest[chan]))
			return true;
		for (int t = 0; t < NUM_CHANNELS; t++) {
			if (chan != t && motion_spread_dest[chan] == motion_spread_dest[t] && (lock[t] == 1 || t < chan || motion_spread_dir[t] == 0))
				return true;
		}
		return false;
	}

	void update_motion(bool initiate = true) {
		for (int chan = 0; chan < NUM_CHANNELS; chan++) {
			// "if morph has reached the end, shift our present position to
			// the (former) fadeto destination"
			if (motion_morphpos[chan] >= 1.f) {
				note[chan] = (uint8_t) motion_fadeto_note[chan];
				scale[chan] = (uint8_t) motion_fadeto_scale[chan];
				if (motion_spread_dest[chan] == note[chan])
					motion_spread_dir[chan] = 0;
				motion_morphpos[chan] = 0.f;
				flag_update_LED_ring = true;
			}
		}

		// TUNE (added): the morphs under way end, none starts.
		if (!initiate)
			return;

		// "Initiate a motion if one is not happening"
		if (!is_morphing()) {
			if (motion_rotate > 0) {
				// Rotation CW
				motion_rotate--;
				for (int chan = 0; chan < NUM_CHANNELS; chan++) {
					if (!lock[chan]) {
						motion_spread_dir[chan] = 1;
						if (motion_spread_dest[chan] >= NUM_FILTS - 1)
							motion_spread_dest[chan] = 0;
						else
							motion_spread_dest[chan]++;
					}
				}
			}
			else if (motion_rotate < 0) {
				// Rotation CCW
				motion_rotate++;
				for (int chan = 0; chan < NUM_CHANNELS; chan++) {
					if (!lock[chan]) {
						motion_spread_dir[chan] = -1;
						if (motion_spread_dest[chan] == 0)
							motion_spread_dest[chan] = NUM_FILTS - 1;
						else
							motion_spread_dest[chan]--;
					}
				}
			}
			else if (motion_notejump != 0) {
				// Rotate CV (jump)
				for (int chan = 0; chan < NUM_CHANNELS; chan++) {
					if (lock[chan])
						continue;
					motion_fadeto_note[chan] = (int8_t) dt::pmod(motion_fadeto_note[chan] + motion_notejump, NUM_FILTS);
					motion_spread_dest[chan] = (int8_t) dt::pmod(motion_spread_dest[chan] + motion_notejump, NUM_FILTS);
					// "Check if the new destination is occupied by a locked
					// channel, a channel we already notejump'ed or a blocked
					// freq"
					int guard = 0;
					while (fadetoTaken(chan) && guard++ < NUM_FILTS) {
						if (motion_notejump > 0)
							motion_fadeto_note[chan] = (int8_t) ((motion_fadeto_note[chan] + 1) % NUM_FILTS);
						else
							motion_fadeto_note[chan] = (int8_t) (motion_fadeto_note[chan] == 0 ? NUM_FILTS - 1 : motion_fadeto_note[chan] - 1);
					}
					// "Start the motion morph"
					motion_morphpos[chan] = f_morph;
					motion_fadeto_scale[chan] = motion_scale_dest[chan];
				}
				motion_notejump = 0;
			}
		}

		for (int chan = 0; chan < NUM_CHANNELS; chan++) {
			if (motion_morphpos[chan] != 0.f)
				continue;
			if (motion_spread_dest[chan] != note[chan]) {
				// Spread. "Check if the spread destination is still available"
				int guard = 0;
				while (spreadDestTaken(chan) && guard++ < NUM_FILTS) {
					if (motion_spread_dir[chan] == 0)
						motion_spread_dir[chan] = 1;
					if (motion_spread_dir[chan] > 0)
						motion_spread_dest[chan] = (int8_t) ((motion_spread_dest[chan] + 1) % NUM_FILTS);
					else
						motion_spread_dest[chan] = (int8_t) (motion_spread_dest[chan] == 0 ? NUM_FILTS - 1 : motion_spread_dest[chan] - 1);
				}
				if (motion_spread_dir[chan] > 0) {
					// Clockwise
					motion_morphpos[chan] = f_morph;
					guard = 0;
					do {
						if (motion_fadeto_note[chan] >= NUM_FILTS - 1) {
							motion_fadeto_note[chan] = 0;
							// "If scale rotation is on, increment the scale,
							// wrapping it around"
							if (rotate_to_next_scale) {
								motion_fadeto_scale[chan] = (int8_t) ((motion_fadeto_scale[chan] + 1) % NUMSCALES);
								motion_scale_dest[chan] = (int8_t) ((motion_scale_dest[chan] + 1) % NUMSCALES);
							}
						}
						else
							motion_fadeto_note[chan]++;
					} while (fadetoTaken(chan) && guard++ < NUM_FILTS);
				}
				else if (motion_spread_dir[chan] < 0) {
					// Counter-clockwise
					motion_morphpos[chan] = f_morph;
					guard = 0;
					do {
						if (motion_fadeto_note[chan] == 0) {
							motion_fadeto_note[chan] = NUM_FILTS - 1;
							if (rotate_to_next_scale) {
								motion_fadeto_scale[chan] = (int8_t) (motion_fadeto_scale[chan] == 0 ? NUMSCALES - 1 : motion_fadeto_scale[chan] - 1);
								motion_scale_dest[chan] = (int8_t) (motion_scale_dest[chan] == 0 ? NUMSCALES - 1 : motion_scale_dest[chan] - 1);
							}
						}
						else
							motion_fadeto_note[chan]--;
					} while (fadetoTaken(chan) && guard++ < NUM_FILTS);
				}
			}
			else if (motion_scale_dest[chan] != motion_fadeto_scale[chan]) {
				// Scale
				motion_morphpos[chan] = f_morph;
				motion_fadeto_scale[chan] = motion_scale_dest[chan];
			}
		}
	}

	// ---------------------------------------------------------------------
	// params.c
	// ---------------------------------------------------------------------

	static int adc12(float x) {
		if (!std::isfinite(x))
			return 0;
		return dt::clampi((int) (x * 4095.f + 0.5f), 0, 4095);
	}

	/** The converters: each jack is clipped to its active range (manual). */
	void readControls() {
		const Controls& c = ctl;
		adcMorph = adc12(c.morph + c.morphCv / 10.f);
		adcSpread = adc12(c.spread + c.spreadCv / 10.f);
		adcQ = adc12(c.qCv / 5.f);
		adcQPot = adc12(c.q);
		adcRotCv = adc12(c.rotateCv / 5.f);
		adcScale = adc12(c.scaleCv / 5.f);
		for (int i = 0; i < NUM_CHANNELS; i++) {
			adcSlider[i] = adc12(c.slider[i]);
			adcLevel[i] = c.levelCvPatched[i] ? adc12(c.levelCv[i] / 5.f) : 4095;
		}
		for (int j = 0; j < 2; j++) {
			adcNudge[j] = adc12(c.nudge[j]);
			adcFreq[j] = dt::clampi((int) (dt::sanitize(c.freqCv[j]) * kFreqCountsPerVolt + 0.5f), 0, 4095);
		}
	}

	void param_read_switches() {
		env_pre = ctl.envPre;
		rotate_to_next_scale = ctl.scaleRotation;
		if (ctl.envSwitch == SWITCH_FAST) {
			env_track_mode = voltOct ? ENV_VOLTOCT : ENV_FAST;
			envspeed_attack = 0.9990f;
			envspeed_decay = 0.9991f;
		}
		else if (ctl.envSwitch == SWITCH_SLOW) {
			env_track_mode = ENV_SLOW;
			envspeed_attack = 0.9995f;
			envspeed_decay = 0.9999f;
		}
		else {
			env_track_mode = ENV_TRIG;
			envspeed_attack = 0.f;
			envspeed_decay = 0.f;
		}
		// "CVLAG switch is flipped on, latch the current Morph adc value and
		// use that to calculate LPF coefficients"
		if (!cvlagPrimed || old_cvlag != ctl.cvSlew) {
			cvlagPrimed = true;
			old_cvlag = ctl.cvSlew;
			if (ctl.cvSlew) {
				int lag_val = std::min(adcMorph / 2 + 137, 4095);
				CHANNEL_LEVEL_LPF = 1.f - tables::exp_4096[lag_val];
			}
			else
				CHANNEL_LEVEL_LPF = CHANNEL_LEVEL_MIN_LPF;
		}
	}

	/** param_read_freq, MAXQ and BpRe branches, without the displays. */
	void param_read_freq() {
		float f_shift[2], f_nudge[2];
		if (filter_type == MAXQ) {
			for (int j = 0; j < 2; j++) {
				// apply_fir_lpf and apply_bracket (2 counts) of lpf.c
				float oldv = freqFir[j][freqFirIndex[j]];
				float newv = (float) adcFreq[j];
				freqFir[j][freqFirIndex[j]] = newv;
				if (++freqFirIndex[j] >= kFreqFir)
					freqFirIndex[j] = 0;
				freqLpf[j] = dt::clampf((freqLpf[j] * kFreqFir - oldv + newv) / kFreqFir, 0.f, 4095.f);
				int diff = (int) freqLpf[j] - freqBracketed[j];
				if (diff > 2)
					freqBracketed[j] = (int) freqLpf[j] - 2;
				else if (diff < -2)
					freqBracketed[j] = (int) freqLpf[j] + 2;
				freqBracketed[j] = dt::clampi(freqBracketed[j], 0, 4095);
				f_shift[j] = tables::exp_1voct[freqBracketed[j]];
				// "goes beyond semitone"
				f_nudge[j] = 1.f + adcNudge[j] / 55000.f;
			}
			static const int first[2] = {0, 5};
			static const int others[2][2] = {{2, 4}, {1, 3}};
			for (int j = 0; j < 2; j++) {
				bool all = j == 0 ? ctl.mod135 : ctl.mod246;
				int a = first[j];
				if (!lock[a])
					freq_nudge[a] = f_nudge[j] * coarse_adj[a];
				freq_shift[a] = f_shift[j];
				for (int k = 0; k < 2; k++) {
					int b = others[j][k];
					if (all) {
						if (!lock[b])
							freq_nudge[b] = f_nudge[j] * coarse_adj[b];
						freq_shift[b] = f_shift[j];
					}
					else {
						if (!lock[b])
							freq_nudge[b] = coarse_adj[b];
						freq_shift[b] = 1.f;
					}
				}
			}
		}
		else {
			// BpRe: the knob and the jack slide between a step and the next.
			static const int first[2] = {0, 5};
			static const int others[2][2] = {{2, 4}, {1, 3}};
			for (int j = 0; j < 2; j++) {
				float t = std::min((adcNudge[j] + adcFreq[j]) / 4096.f, 1.f);
				bpreNudge[j] = bpreNudge[j] * 0.995f + 0.005f * t;
				bool all = j == 0 ? ctl.mod135 : ctl.mod246;
				int a = first[j];
				if (!lock[a])
					freq_nudge[a] = bpreNudge[j];
				freq_shift[a] = 1.f;
				for (int k = 0; k < 2; k++) {
					int b = others[j][k];
					if (!lock[b])
						freq_nudge[b] = all ? bpreNudge[j] : 0.f;
					freq_shift[b] = 1.f;
				}
			}
		}
	}
	float bpreNudge[2] = {0.f, 0.f};

	/** param_read_q: once per block; the goals move every 16 blocks. */
	void param_read_q() {
		if (q_poll_ctr++ > 15) {
			q_poll_ctr = 0;
			qvalcv = qvalcv * 0.95f + 0.05f * adcQ;
			qpot_lpf = qpot_lpf * 0.95f + 0.05f * adcQPot;
			for (int i = 0; i < NUM_CHANNELS; i++) {
				if (!q_locked[i]) {
					prev_qval[i] = qval_goal[i];
					qval_goal[i] = std::min(qvalcv + qpot_lpf, 4095.f);
				}
			}
		}
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (!q_locked[i])
				qval[i] = std::floor(prev_qval[i] + q_poll_ctr * (qval_goal[i] - prev_qval[i]) / 15.f);
			else
				qval[i] = qval_goal[i];
			qval[i] = dt::clampf(qval[i], 0.f, 4095.f);
		}
	}

	/** read_spread: 1 to 16, with hysteresis; -1 when it has not changed. */
	int read_spread() const {
		int test_spread = (adcSpread >> 8) + 1;
		int hys_spread;
		if (test_spread < spread)
			hys_spread = (std::min(adcSpread + SPREAD_ADC_HYSTERESIS, 4095) >> 8) + 1;
		else if (test_spread > spread)
			hys_spread = (std::max(adcSpread - SPREAD_ADC_HYSTERESIS, 0) >> 8) + 1;
		else
			return -1;
		return hys_spread == test_spread ? hys_spread : -1;
	}

	void toggleLock(int i) {
		if (lock[i] == 0) {
			lock[i] = 1;
			motion_spread_dir[i] = 0;
		}
		else {
			lock[i] = 0;
			q_locked[i] = 0;
		}
		flag_update_LED_ring = true;
	}

	/** The body of main(): what the firmware does between two interrupts. */
	void mainLoop() {
		param_read_switches();

		if (!spreadPrimed) {
			// main(): spread=(adc_buffer[SPREAD_ADC] >> 8) + 1;
			spreadPrimed = true;
			if (!spreadRestored)
				spread = (adcSpread >> 8) + 1;
			spreadRestored = false;
		}
		// TUNE (added): Spread waits until the cable is pulled.
		int t_spread = tune_patched ? -1 : read_spread();
		if (t_spread != -1)
			update_spread(t_spread);

		// process_lock_jacks: MANUAL, 2 V threshold.
		static const int group[2][3] = {{0, 2, 4}, {5, 1, 3}};
		for (int j = 0; j < 2; j++) {
			if (lockGate[j].process(dt::sanitize(ctl.lockGate[j]), 1.f, 2.f)) {
				bool all = j == 0 ? ctl.mod135 : ctl.mod246;
				for (int k = 0; k < (all ? 3 : 1); k++) {
					int i = group[j][k];
					lock[i] = 1 - lock[i];
				}
				flag_update_LED_ring = true;
			}
		}
		// process_lock_buttons: the lock changes when the button comes up.
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (!ctl.lockButton[i] && lock_pressed[i])
				toggleLock(i);
			lock_pressed[i] = ctl.lockButton[i];
		}
		// process_rotary_rotation
		if (scaleMode != ctl.scaleMode) {
			scaleMode = ctl.scaleMode;
			flag_update_LED_ring = true;
		}
		while (pendingSteps > 0) {
			pendingSteps--;
			if (scaleMode)
				scale_step(1);
			else
				turn(1);
		}
		while (pendingSteps < 0) {
			pendingSteps++;
			if (scaleMode)
				scale_step(-1);
			else
				turn(-1);
		}
		// The Rotate Trig jacks: MANUAL, 2 V threshold.
		if (rotCw.process(dt::sanitize(ctl.rotTrigCw), 1.f, 2.f))
			turn(1);
		if (rotCcw.process(dt::sanitize(ctl.rotTrigCcw), 1.f, 2.f))
			turn(-1);
		// process_rotateCV
		int t = adcRotCv - old_rotcv_adc;
		if (t < -100 || t > 100) {
			old_rotcv_adc = adcRotCv;
			int rot_offset = adcRotCv / 205;   // 0..19
			if (tune_patched)   // TUNE (added)
				tune_rotate = (int) dt::pmod(tune_rotate + rot_offset - old_rot_offset, NUM_CHANNELS);
			else
				motion_notejump += rot_offset - old_rot_offset;
			old_rot_offset = rot_offset;
		}
		// process_scaleCV
		scalecv_lpf = scalecv_lpf * 0.99f + 0.01f * adcScale;
		int t_scalecv = (int) (scalecv_lpf / 409.f);   // 0..10
		// TUNE (added): the Scale CV waits until the cable is pulled.
		if (t_scalecv != t_old_scalecv && !tune_patched) {
			jump_scale_with_cv(t_scalecv - t_old_scalecv);
			t_old_scalecv = t_scalecv;
		}
		update_LED_ring();
	}
	bool spreadRestored = false;

	/** One click of ROTATE or one pulse at a Rotate Trig jack. TUNE (added):
	with a cable there, it is the cable that turns around the resonators. */
	void turn(int dir) {
		if (tune_patched)
			tune_rotate = (int) dt::pmod(tune_rotate + dir, NUM_CHANNELS);
		else if (dir > 0)
			rotate_up();
		else
			rotate_down();
	}

	/** One click of ROTATE while it changes the scale. TUNE (added): the
	scales are out of play while a cable is there. */
	void scale_step(int dir) {
		if (tune_patched)
			return;
		if (dir > 0)
			change_scale_up();
		else
			change_scale_down();
	}

	// ---------------------------------------------------------------------
	// TUNE (V/OCT): added for VCV Rack, not on the hardware
	// ---------------------------------------------------------------------
	//
	// A polyphonic 1 V/octave cable tunes the resonators in place of the
	// scale tables (0 V = C4).
	//
	// WHICH CHANNEL OF THE CABLE. The cable makes six "slots": with six
	// channels (or more) slot n is channel n; with two to five, the channels
	// in order and then again an octave higher (three channels: 1 2 3, then
	// 1 2 3 an octave up); with one, octaves and fifths on its note
	// (TUNE_MONO_STACK). Resonator n takes slot n, and ROTATE (the knob, the
	// Rotate Trig jacks, the Rotate CV) turns the slots around the
	// resonators: after one step clockwise resonator n has slot n + 1, and
	// the sixth has the first. Each slot is folded by whole octaves into
	// C0..C10; a channel that carries NaN or infinity keeps its last voltage.
	//
	// THE FILTER is the one of the firmware, in the memory it had (that of
	// the step of the scale the channel sits on): only its frequency
	// coefficient comes from the cable, made as the tables are (coefFromHz).
	// Freq Nudge, the transposition and the Freq jacks multiply it as they
	// multiply the table's; Q, the levels and the envelopes do not know the
	// difference. Two things differ from a step of a table, both so that the
	// note asked for is the note heard:
	//   - the coefficient that goes to the resonator is 2 * sin(c1 / 2): the
	//     resonator of the firmware rings at 2 * asin(c1 / 2), a little sharp
	//     of its table (5 cents at 4 kHz, 20 at 8 kHz);
	//   - past the 20 kHz limit of the firmware the frequency comes down by
	//     octaves, where a step of a table stays at 20 kHz.
	// In the BpRe type the biquads are computed (bpreFromCoef); there the
	// Freq Nudge knob and the Freq jack, which slide a table step to the
	// next one, raise the note by up to a semitone.
	//
	// THE GLIDE. A new pitch is reached in a straight line of pitch over the
	// time of Morph (never less than kTuneMinGlide), and the coefficients are
	// interpolated sample by sample inside each block: the resonator keeps
	// ringing and slides, nothing is switched. A pitch that keeps moving is
	// followed with that time as a lag.
	//
	// LOCK. A locked channel keeps the pitch it has: tuned from the cable if
	// it was, on its step of the scale if it was locked before the cable
	// came. Unlocked, it joins the cable (or, with no cable, glides back to
	// its step).
	//
	// THE SCALE TABLES are out of play while a cable is there: Spread and
	// the Scale CV wait (they act again when the cable is pulled), the scale
	// clicks of ROTATE are dropped, a morph under way ends before its
	// channel joins the cable.

	/** The pitch, in volts, of the step a channel sits on. */
	float tuneTablePitch(int ch) const {
		float c1 = coefs(ch)[scale[ch] * 21 + note[ch]];
		return std::log2(std::max(c1, 1e-6f) / (float) coefFromHz(kTuneC4Hz));
	}

	bool tuneAny() const {
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (tune_on[i])
				return true;
		}
		return false;
	}

	/** A channel starts at `volts` with nothing moving: a patch was read. */
	void tuneRestore(int ch, float volts) {
		tune_on[ch] = true;
		tune_fresh[ch] = true;
		tune_cur[ch] = tune_from[ch] = tune_to[ch] = tuneFold(volts);
		tune_pos[ch] = 1.f;
	}

	/** Once per block, when a cable is there or a channel is still tuned. */
	void update_tune() {
		int channels = dt::clampi(ctl.tuneChannels, 1, NUM_CHANNELS);
		if (tune_patched) {
			for (int c = 0; c < channels; c++) {
				if (std::isfinite(ctl.tuneCv[c]))
					tune_cv[c] = dt::clampf(ctl.tuneCv[c], -100.f, 100.f);
			}
		}
		// update_morph: f_morph of the way at each sample.
		float glide = std::min(f_morph, 1.f / (kTuneMinGlide * (float) kRate)) * BLOCK;
		bool busy = tune_patched;
		for (int ch = 0; ch < NUM_CHANNELS; ch++) {
			if (lock[ch]) {
				// It keeps the pitch it has.
				if (tune_on[ch]) {
					tune_from[ch] = tune_to[ch] = tune_cur[ch];
					tune_pos[ch] = 1.f;
				}
				continue;
			}
			if (!tune_on[ch]) {
				// It joins the cable once its morph is over, from the pitch
				// of its step, and leaves nothing pending in the tables.
				if (!tune_patched || motion_morphpos[ch] != 0.f)
					continue;
				tune_on[ch] = true;
				tune_fresh[ch] = true;
				tune_cur[ch] = tune_from[ch] = tune_to[ch] = tuneTablePitch(ch);
				tune_pos[ch] = 1.f;
				motion_fadeto_note[ch] = motion_spread_dest[ch] = (int8_t) note[ch];
				motion_fadeto_scale[ch] = motion_scale_dest[ch] = (int8_t) scale[ch];
				motion_spread_dir[ch] = 0;
			}
			float target = tune_patched ? tuneFold(tuneSlotVolts(tune_cv, channels, (ch + tune_rotate) % NUM_CHANNELS)) : tuneTablePitch(ch);
			if (std::fabs(target - tune_to[ch]) > 1e-6f) {
				tune_from[ch] = tune_cur[ch];
				tune_to[ch] = target;
				tune_pos[ch] = 0.f;
			}
			if (tune_pos[ch] < 1.f) {
				tune_pos[ch] += glide;
				if (tune_pos[ch] >= 1.f) {
					tune_pos[ch] = 1.f;
					tune_cur[ch] = tune_to[ch];
				}
				else
					tune_cur[ch] = tune_from[ch] + (tune_to[ch] - tune_from[ch]) * tune_pos[ch];
			}
			if (!tune_patched) {
				// The cable was pulled: once back on its step, the table
				// takes over.
				if (tune_pos[ch] >= 1.f)
					tune_on[ch] = false;
				else
					busy = true;
			}
		}
		if (tune_patched) {
			motion_rotate = 0;
			motion_notejump = 0;
		}
		tune_busy = busy;
	}

	/** twoPass with the frequency of the cable: the same resonators, their
	coefficients interpolated over the block. */
	void tunedTwoPass(int ch, float c0_a, float c0, float ratio_a, float ratio_b, float c1law, float c1w) {
		const float* in = (ch & 1) ? inR : inL;
		float* a = buf_a[ch][scale[ch]][note[ch]];
		float* b = buf[ch][scale[ch]][note[ch]];
		float* out = filter_out[ch];
		float cl = tune_c1[ch], cw = tune_c1w[ch];
		float dl = (c1law - cl) / BLOCK, dw = (c1w - cw) / BLOCK;
		for (int i = 0; i < BLOCK; i++) {
			cl += dl;
			cw += dw;
			// "AMPLITUDE: Boost high freqs and boost low resonance"
			float c2_a = (0.003f * cl) - (0.1f * c0_a) + 0.102f;
			float c2 = ((0.003f * cl) - (0.1f * c0) + 0.102f) * ratio_b;
			a[2] = (c0_a * a[1] + cw * a[0]) - c2_a * in[i];
			a[0] = a[0] - (cw * a[2]);
			a[1] = a[2];
			float out_a = a[1];
			b[2] = (c0 * b[1] + cw * b[0]) - c2 * out_a;
			b[0] = b[0] - (cw * b[2]);
			b[1] = b[2];
			out[i] = (ratio_a * out_a) - b[1];
		}
		for (int k = 0; k < 3; k++) {
			a[k] = flush(a[k]);
			b[k] = flush(b[k]);
		}
	}

	void tunedOnePass(int ch, float c1law, float c1w) {
		float c0 = 1.f - tables::exp_4096[(int) (qval[ch] / 1.4f) + 200] / 10.f;
		float gain = ((4096.f - qval[ch]) / 1024.f) + 1.04f;
		const float* in = (ch & 1) ? inR : inL;
		float* b = buf[ch][scale[ch]][note[ch]];
		float* out = filter_out[ch];
		float cl = tune_c1[ch], cw = tune_c1w[ch];
		float dl = (c1law - cl) / BLOCK, dw = (c1w - cw) / BLOCK;
		for (int i = 0; i < BLOCK; i++) {
			cl += dl;
			cw += dw;
			float c2 = ((0.003f * cl) - (0.1f * c0) + 0.102f) * gain;
			b[2] = (c0 * b[1] + cw * b[0]) - c2 * in[i];
			b[0] = b[0] - (cw * b[2]);
			b[1] = b[2];
			out[i] = b[1];
		}
		for (int k = 0; k < 3; k++)
			b[k] = flush(b[k]);
	}

	/** bpre with the frequency of the cable. The output of this biquad is
	w[n] - w[n-2]: what its memory is worth at the output goes with the sine
	of the frequency, so the memory is rescaled as the frequency moves and a
	glide neither swells nor fades what is ringing. */
	void tunedBpre(int ch, float w0, bool fresh) {
		float lo[3], hi[3], c[3];
		bpreFromCoef(w0, 2.0, lo);
		bpreFromCoef(w0, 800.0, hi);
		float var_q = qval[ch] > 4065.f ? 1.f : tables::log_4096[(int) qval[ch]];
		for (int k = 0; k < 3; k++)
			c[k] = hi[k] * var_q + lo[k] * (1.f - var_q);
		float* b = buf[ch][scale[ch]][note[ch]];
		if (fresh) {
			for (int k = 0; k < 3; k++)
				tune_bp[ch][k] = c[k];
		}
		else {
			float s = std::sin(tune_c1[ch]) / std::max(std::sin(w0), 1e-6f);
			b[0] *= s;
			b[1] *= s;
		}
		float cc[3], d[3];
		for (int k = 0; k < 3; k++) {
			cc[k] = tune_bp[ch][k];
			d[k] = (c[k] - cc[k]) / BLOCK;
			tune_bp[ch][k] = c[k];
		}
		// As bpre(): the firmware picks the input by the step of the scale.
		const float* in = (note[ch] & 1) ? inL : inR;
		float* out = filter_out[ch];
		for (int i = 0; i < BLOCK; i++) {
			for (int k = 0; k < 3; k++)
				cc[k] += d[k];
			float tmp = b[0];
			b[0] = b[1];
			float iir = in[i] * cc[0];
			iir -= cc[1] * tmp;
			float fir = -tmp;
			iir -= cc[2] * b[0];
			fir += iir;
			b[1] = iir;
			out[i] = fir;
		}
		for (int k = 0; k < 2; k++)
			b[k] = flush(b[k]);
	}

	/** A block of a channel tuned from the cable. */
	void tunedBlock(int ch) {
		int kind = filter_type == BPRE ? 2 : (filter_mode == TWOPASS ? 0 : 1);
		bool fresh = tune_fresh[ch] || tune_kind[ch] != kind;
		tune_fresh[ch] = false;
		tune_kind[ch] = kind;
		float c1 = (float) coefFromHz(kTuneC4Hz) * std::exp2(tune_cur[ch]);
		if (kind == 2) {
			// "Freq nudge vector": here up to a semitone.
			float var_f = freq_nudge[ch];
			if (var_f < 0.002f)
				var_f = 0.f;
			if (var_f > 0.998f)
				var_f = 1.f;
			c1 *= std::exp2(var_f / 12.f);
		}
		else
			c1 *= freq_nudge[ch] * freq_shift[ch];
		// Past the "hard limit at 20k" the note comes down by octaves.
		if (!(c1 > 1e-5f))
			c1 = 1e-5f;
		while (c1 > kC1Limit)
			c1 *= 0.5f;
		lastC1[ch] = c1;
		if (kind == 2) {
			tunedBpre(ch, c1, fresh);
			tune_c1[ch] = c1;
			return;
		}
		// The resonator rings at 2 * asin(c / 2): this puts it on the note.
		float c1w = 2.f * std::sin(0.5f * c1);
		if (fresh) {
			tune_c1[ch] = c1;
			tune_c1w[ch] = c1w;
		}
		if (kind == 0) {
			float c0_a, c0, ratio_a, ratio_b;
			twoPassQ(qval[ch], c0_a, c0, ratio_a, ratio_b);
			tunedTwoPass(ch, c0_a, c0, ratio_a, ratio_b, c1, c1w);
		}
		else
			tunedOnePass(ch, c1, c1w);
		tune_c1[ch] = c1;
		tune_c1w[ch] = c1w;
	}

	/** TUNE (added): the ring as a clock of pitch. One turn is an octave, C
	at the top (light 1), clockwise upwards, 60 cents from a light to the
	next; each resonator shines where it is tuned at this moment (Nudge,
	transposition and Freq included), shared between two lights when it
	falls between them, with the brightness and the blinking it has on the
	ring of the hardware. Channels an octave apart share a light. */
	void display_tune(float ring[NUM_FILTS][3]) const {
		for (int chan = 0; chan < NUM_CHANNELS; chan++) {
			float t_f = channel_level[chan] < 0.05f ? 0.05f : channel_level[chan];
			if (lock[chan] && !lockFlash)
				continue;
			float c1 = lastC1[chan];
			if (!(c1 > 0.f))
				continue;
			float turns = std::log2(c1 / (float) coefFromHz(kTuneC4Hz));
			float place = (turns - std::floor(turns)) * NUM_FILTS;
			int i = (int) place;
			float frac = place - i;
			i %= NUM_FILTS;
			if (frac < 0.999f)
				addRing(ring, i, chan, t_f * (1.f - frac));
			if (frac > 0.001f)
				addRing(ring, (i + 1) % NUM_FILTS, chan, t_f * frac);
		}
	}

	// ---------------------------------------------------------------------
	// filter.c
	// ---------------------------------------------------------------------

	static float flush(float x) {
		return std::fabs(x) < 1e-18f ? 0.f : x;
	}

	const float* coefs(int channel) const {
		return tables::maxq[scale_bank[channel]];
	}

	/** The Q of the two passes and their crossfade, from the Q of a channel. */
	static void twoPassQ(float qc, float& c0_a, float& c0, float& ratio_a, float& ratio_b) {
		// "first filter max Q at noon on Q knob"
		float qval_a = std::min(qc * 2.f, 4095.f);
		// "limit q knob range on second filter"
		float qval_b = qc < 3900.f ? 1000.f : 1000.f + (qc - 3900.f) * 15.f;   // 1000 to 3925
		c0_a = 1.f - tables::exp_4096[(int) (qval_a / 1.4f) + 200] / 10.f;
		c0 = 1.f - tables::exp_4096[(int) (qval_b / 1.4f) + 200] / 10.f;
		// "CROSSFADE between the two filters"
		if (qc < CF_MIN)
			ratio_a = 1.f;
		else if (qc > CF_MAX)
			ratio_a = 0.f;
		else
			ratio_a = 1.f - (qc - CF_MIN) / CROSSFADE_WIDTH;
		ratio_b = 1.f - ratio_a;
		ratio_b *= 43801543.68f / tables::twopass_calibration[(int) (qval_b - 900.f)];
	}

	/** One two-pass resonator over a block: "FIRST PASS (_a)", "SECOND PASS
	(_b)". Writes filter_out[j]. */
	void twoPass(int channel_num, int scale_num, int filter_num, int j, float c0_a, float c0, float ratio_a, float ratio_b) {
		// "FREQ: c1 = 2 * pi * freq / samplerate"
		float c1 = coefs(channel_num)[scale_num * 21 + filter_num];
		c1 *= freq_nudge[channel_num] * freq_shift[channel_num];
		if (c1 > 1.30899581f)
			c1 = 1.30899581f;   // "hard limit at 20k"
		// "AMPLITUDE: Boost high freqs and boost low resonance"
		float c2_a = (0.003f * c1) - (0.1f * c0_a) + 0.102f;
		float c2 = (0.003f * c1) - (0.1f * c0) + 0.102f;
		c2 *= ratio_b;
		lastC1[j] = c1;

		const float* in = (channel_num & 1) ? inR : inL;
		float* a = buf_a[channel_num][scale_num][filter_num];
		float* b = buf[channel_num][scale_num][filter_num];
		float* out = filter_out[j];
		for (int i = 0; i < BLOCK; i++) {
			a[2] = (c0_a * a[1] + c1 * a[0]) - c2_a * in[i];
			a[0] = a[0] - (c1 * a[2]);
			a[1] = a[2];
			float out_a = a[1];
			b[2] = (c0 * b[1] + c1 * b[0]) - c2 * out_a;
			b[0] = b[0] - (c1 * b[2]);
			b[1] = b[2];
			// "output of filter two needs to be inverted to avoid phase
			// cancellation"
			out[i] = (ratio_a * out_a) - b[1];
		}
		for (int k = 0; k < 3; k++) {
			a[k] = flush(a[k]);
			b[k] = flush(b[k]);
		}
	}

	void onePass(int channel_num, int scale_num, int filter_num, int j) {
		// "Q/RESONANCE: c0 = 1 - 2/(decay * samplerate), where decay is
		// around 0.01 to 4.0"
		float c0 = 1.f - tables::exp_4096[(int) (qval[channel_num] / 1.4f) + 200] / 10.f;
		float c1 = coefs(channel_num)[scale_num * 21 + filter_num];
		c1 *= freq_nudge[channel_num];
		c1 *= freq_shift[channel_num];
		if (c1 > 1.30899581f)
			c1 = 1.30899581f;
		float c2 = (0.003f * c1) - (0.1f * c0) + 0.102f;
		c2 *= ((4096.f - qval[channel_num]) / 1024.f) + 1.04f;
		lastC1[j] = c1;

		const float* in = (channel_num & 1) ? inR : inL;
		float* b = buf[channel_num][scale_num][filter_num];
		float* out = filter_out[j];
		for (int i = 0; i < BLOCK; i++) {
			b[2] = (c0 * b[1] + c1 * b[0]) - c2 * in[i];
			b[0] = b[0] - (c1 * b[2]);
			b[1] = b[2];
			out[i] = b[1];
		}
		for (int k = 0; k < 3; k++)
			b[k] = flush(b[k]);
	}

	void bpre(int channel_num, int scale_num, int filter_num, int j) {
		const float* lo = tables::bpre_lo[scale_bank[channel_num]] + scale_num * 63;
		const float* hi = tables::bpre_hi[scale_bank[channel_num]] + scale_num * 63;
		// "Freq nudge vector"
		float var_f = freq_nudge[channel_num];
		if (var_f < 0.002f)
			var_f = 0.f;
		if (var_f > 0.998f)
			var_f = 1.f;
		float inv_var_f = 1.f - var_f;
		int nudge_filter_num = std::min(filter_num + 1, NUM_FILTS);
		float a[3], c[3];
		for (int k = 0; k < 3; k++) {
			a[k] = lo[nudge_filter_num * 3 + k] * var_f + lo[filter_num * 3 + k] * inv_var_f;
			c[k] = hi[nudge_filter_num * 3 + k] * var_f + hi[filter_num * 3 + k] * inv_var_f;
		}
		// "Q vector"
		float var_q = qval[channel_num] > 4065.f ? 1.f : tables::log_4096[(int) qval[channel_num]];
		float inv_var_q = 1.f - var_q;
		float c0 = c[0] * var_q + a[0] * inv_var_q;
		float c1 = c[1] * var_q + a[1] * inv_var_q;
		float c2 = c[2] * var_q + a[2] * inv_var_q;
		lastC1[j] = coefs(channel_num)[scale_num * 21 + filter_num];

		// "Odd input (left) goes to odd filters (1/3/5)": the firmware tests
		// the step of the scale here, not the channel.
		const float* in = (filter_num & 1) ? inL : inR;
		float* b = buf[channel_num][scale_num][filter_num];
		float* out = filter_out[j];
		for (int i = 0; i < BLOCK; i++) {
			float tmp = b[0];
			b[0] = b[1];
			float iir = in[i] * c0;
			iir -= c1 * tmp;
			float fir = -tmp;
			iir -= c2 * b[0];
			fir += iir;
			b[1] = iir;
			out[i] = fir;
		}
		for (int k = 0; k < 2; k++)
			b[k] = flush(b[k]);
	}
	float lastC1[NUM_CHANNELS * 2] = {};

	/** process_audio_block: 16 samples of inL / inR to outL (odds) and outR
	(evens). */
	void process_audio_block() {
		// "clear the buf[] history if we changed scales or banks, so we
		// don't get artifacts"
		bool typeChanged = old_filter_type != filter_type;
		old_filter_type = filter_type;
		for (int i = 0; i < NUM_CHANNELS; i++) {
			if (scale_bank[i] != old_scale_bank[i] || typeChanged) {
				old_scale_bank[i] = scale_bank[i];
				// TUNE (added): a channel tuned from the cable has nothing
				// of the bank in its memory.
				if (typeChanged || !tune_on[i])
					clearChannel(i);
			}
		}
		for (int i = 0; i < BLOCK; i++) {
			if (std::fabs(inL[i]) > INPUT_LED_CLIP_LEVEL || std::fabs(inR[i]) > INPUT_LED_CLIP_LEVEL)
				inputClip = 1.f;
		}

		param_read_q();

		for (int channel_num = 0; channel_num < NUM_CHANNELS; channel_num++) {
			bool morphing = motion_morphpos[channel_num] > 0.f;
			if (tune_on[channel_num]) {
				// TUNE (added)
				morphing = false;
				tunedBlock(channel_num);
			}
			else if (filter_type == MAXQ && filter_mode == TWOPASS) {
				float c0_a, c0, ratio_a, ratio_b;
				twoPassQ(qval[channel_num], c0_a, c0, ratio_a, ratio_b);
				twoPass(channel_num, scale[channel_num], note[channel_num], channel_num, c0_a, c0, ratio_a, ratio_b);
				if (morphing)
					twoPass(channel_num, motion_fadeto_scale[channel_num], motion_fadeto_note[channel_num], channel_num + 6, c0_a, c0, ratio_a, ratio_b);
			}
			else if (filter_type == MAXQ) {
				onePass(channel_num, scale[channel_num], note[channel_num], channel_num);
				if (morphing)
					onePass(channel_num, motion_fadeto_scale[channel_num], motion_fadeto_note[channel_num], channel_num + 6);
			}
			else {
				bpre(channel_num, scale[channel_num], note[channel_num], channel_num);
				if (morphing)
					bpre(channel_num, motion_fadeto_scale[channel_num], motion_fadeto_note[channel_num], channel_num + 6);
			}
			if (!morphing) {
				for (int i = 0; i < BLOCK; i++)
					filter_out[channel_num + 6][i] = 0.f;
				lastC1[channel_num + 6] = lastC1[channel_num];
			}
			// "VOCT output", "VOCT output with glissando"
			if (env_track_mode == ENV_VOLTOCT) {
				ENVOUT_preload[channel_num] = lastC1[channel_num];
				if (morphing && env_pre)
					ENVOUT_preload[channel_num] = lastC1[channel_num] * (1.f - motion_morphpos[channel_num]) + lastC1[channel_num + 6] * motion_morphpos[channel_num];
			}
		}

		// "MORPHING"
		float first[NUM_CHANNELS] = {};
		for (int i = 0; i < BLOCK; i++) {
			float sumOdds = 0.f, sumEvens = 0.f;
			update_morph();
			for (int j = 0; j < NUM_CHANNELS; j++) {
				float f_blended;
				if (motion_morphpos[j] == 0.f)
					f_blended = filter_out[j][i];
				else
					f_blended = filter_out[j][i] * (1.f - motion_morphpos[j]) + filter_out[j + NUM_CHANNELS][i] * motion_morphpos[j];
				if (i == 0)
					first[j] = f_blended;

				if (++level_poll_ctr[j] > 50) {   // "UPDATE RATE"
					level_poll_ctr[j] = 0;
					int t = adcSlider[j];
					t = t < 20 ? 0 : t - 20;
					float level_lpf = (adcLevel[j] / 4096.f) * (t / 4096.f);
					if (level_lpf <= 0.007f)
						level_lpf = 0.f;
					prev_level[j] = level_goal[j];
					level_goal[j] *= CHANNEL_LEVEL_LPF;
					level_goal[j] += (1.f - CHANNEL_LEVEL_LPF) * level_lpf;
					level_goal[j] = flush(level_goal[j]);
					level_inc[j] = (level_goal[j] - prev_level[j]) / 50.f;
					channel_level[j] = prev_level[j];
				}
				else   // "SMOOTH OUT DATA BETWEEN ADC READS"
					channel_level[j] += level_inc[j];

				// "APPLY LEVEL TO AUDIO OUT"
				if (j & 1)
					sumEvens += f_blended * channel_level[j];
				else
					sumOdds += f_blended * channel_level[j];
			}
			// The firmware converts to 32-bit integers: the sum saturates.
			outL[i] = dt::clampf(sumOdds, -kFullScale, kFullScale);
			outR[i] = dt::clampf(sumEvens, -kFullScale, kFullScale);
		}

		for (int j = 0; j < NUM_CHANNELS; j++) {
			if (first[j] * channel_level[j] > SLIDER_CLIP_LEVEL)
				sliderClip[j] = 1.f;
			if (env_track_mode != ENV_VOLTOCT)
				ENVOUT_preload[j] = std::fabs(first[j]);
		}
	}

	// ---------------------------------------------------------------------
	// envout_pwm.c
	// ---------------------------------------------------------------------

	/** FreqCoef_to_PWMval: the table of the firmware has one entry per
	semitone, 512 steps per octave, from A0. */
	static float freqCoefToPwm(float c1) {
		if (c1 <= 0.001799870791119f)
			return 0.f;
		return std::min(512.f * std::log2(c1 / 0.001799870791119f), 4095.f);
	}

	void update_ENVOUT_PWM() {
		if (env_track_mode == ENV_VOLTOCT) {
			for (int j = 0; j < NUM_CHANNELS; j++) {
				float pwm = freqCoefToPwm(ENVOUT_preload[j]);
				// "Adjusts PWM out so C2 = 1V, instead of A1"
				ENVOUT_PWM[j] = pwm < 127.96875f ? 0.f : pwm - 127.96875f;
			}
		}
		else if (env_track_mode == ENV_SLOW || env_track_mode == ENV_FAST) {
			for (int j = 0; j < NUM_CHANNELS; j++) {
				if (envelope[j] < ENVOUT_preload[j]) {
					envelope[j] *= envspeed_attack;
					envelope[j] += (1.f - envspeed_attack) * ENVOUT_preload[j];
				}
				else {
					envelope[j] *= envspeed_decay;
					envelope[j] += (1.f - envspeed_decay) * ENVOUT_preload[j];
				}
				envelope[j] = flush(envelope[j]);
				// "Pre-CV (input) or Post faders (quieter)"
				if (env_pre)
					ENVOUT_PWM[j] = std::floor(envelope[j] / 262144.f);                 // >> 18
				else
					ENVOUT_PWM[j] = std::floor(envelope[j] * channel_level[j] / 65536.f);   // >> 16
			}
		}
		else {
			// "trigger mode"
			for (int j = 0; j < NUM_CHANNELS; j++) {
				if (env_pre) {
					if (stored_trigger_level[j] < 0.002f)
						ENVOUT_preload[j] *= 0.5f;
					else
						ENVOUT_preload[j] *= stored_trigger_level[j];
				}
				else {
					ENVOUT_preload[j] *= channel_level[j];
					stored_trigger_level[j] = channel_level[j];
				}
				if (env_trigout[j]) {
					// "keep the trigger high ..., ignoring the input signal"
					env_trigout[j]--;
				}
				else if (ENVOUT_preload[j] > (float) 0x02000000) {
					// "about 12.5% of max, or 1V envelope output"
					env_low_ctr[j] = 0;
					env_trigout[j] = 285;
					ENVOUT_PWM[j] = 4090.f;
				}
				else if (++env_low_ctr[j] >= 285)
					ENVOUT_PWM[j] = 0.f;
			}
		}
		for (int j = 0; j < NUM_CHANNELS; j++)
			ENVOUT_PWM[j] = dt::clampf(ENVOUT_PWM[j], 0.f, 4095.f);
	}

	// ---------------------------------------------------------------------
	// led_ring.c
	// ---------------------------------------------------------------------

	void addRing(float ring[NUM_FILTS][3], int i, int chan, float amount) const {
		for (int c = 0; c < 3; c++)
			ring[i][c] = std::min(ring[i][c] + std::floor(DEFAULT_COLOR_CH[cur_colsch][chan][c] * amount), 1023.f);
	}

	/** display_filter_rotation. */
	void display_filter_rotation(float ring[NUM_FILTS][3]) const {
		float inv_fade[NUM_CHANNELS], fade[NUM_CHANNELS];
		// "if it's unlocked, then brightness corresponds to the slider+cv
		// level. Keep a minimum of 5% so that it doesn't go totally off; if
		// it's locked, brightness flashes between 100% and 0%."
		for (int chan = 0; chan < NUM_CHANNELS; chan++) {
			float t_f = channel_level[chan] < 0.05f ? 0.05f : channel_level[chan];
			if (lock[chan] == 0) {
				inv_fade[chan] = (1.f - motion_morphpos[chan]) * t_f;
				fade[chan] = motion_morphpos[chan] * t_f;
			}
			else {
				fade[chan] = 0.f;
				inv_fade[chan] = lockFlash ? t_f : 0.f;
			}
		}
		for (int i = 0; i < NUM_FILTS; i++) {
			if (blocked(i)) {
				ring[i][0] = ring[i][1] = ring[i][2] = 75.f;
				continue;
			}
			for (int chan = 0; chan < NUM_CHANNELS; chan++) {
				if (note[chan] != i)
					continue;
				int next_i = motion_fadeto_note[chan];
				if (inv_fade[chan] > 0.f)
					addRing(ring, i, chan, inv_fade[chan]);
				if (fade[chan] > 0.f)
					addRing(ring, next_i, chan, fade[chan]);
				break;   // "chan=6;//break;"
			}
		}
	}

	/** display_scale: the scale of each channel on positions 15 to 5 of the
	ring, its bank on positions 13 down to 8. */
	void display_scale(float ring[NUM_FILTS][3]) {
		int elacs[NUMSCALES][NUM_CHANNELS];
		int elacs_num[NUMSCALES];
		if (scaleFlash++ > 3)
			scaleFlash = 0;
		for (int i = 0; i < NUMSCALES; i++) {
			elacs_num[i] = 0;
			for (int c = 0; c < NUM_CHANNELS; c++)
				elacs[i][c] = 99;
		}
		for (int i = 0; i < NUM_CHANNELS; i++) {
			int s = motion_scale_dest[i];
			elacs[s][elacs_num[s]++] = i;
		}
		for (int i = 0; i < NUMSCALES; i++) {
			int j = (i + (20 - NUMSCALES / 2)) % 20;   // "ring positions 15 16 17 18 19 0 1 2 3 4 5"
			if (scaleFlash == 0) {
				elacs_ctr[i]++;
				if (elacs_ctr[i] >= elacs_num[i])
					elacs_ctr[i] = 0;
			}
			if (elacs[i][0] == 99) {
				ring[j][0] = 15.f;
				ring[j][1] = 15.f;
				ring[j][2] = 5.f;
			}
			else {
				int chan = elacs[i][std::min(elacs_ctr[i], elacs_num[i] - 1)];
				for (int c = 0; c < 3; c++)
					ring[j][c] = DEFAULT_COLOR_CH[cur_colsch][chan][c];
			}
		}
		// "Show the scale bank settings"
		for (int i = 0; i < NUM_CHANNELS; i++) {
			int j = 13 - i;   // 13, 12, 11, 10, 9, 8
			int k = bankColorIndex(scale_bank[i]);
			for (int c = 0; c < 3; c++)
				ring[j][c] = SCALE_BANK_COLOR[k][c];
		}
		// "Blank out three spots to separate scale and bank"
		static const int blank[3] = {NUMSCALES / 2 + 1, 13 - NUM_CHANNELS, 19 - NUMSCALES / 2};
		for (int b = 0; b < 3; b++)
			ring[blank[b]][0] = ring[blank[b]][1] = ring[blank[b]][2] = 0.f;
	}

	/** calculate_envout_leds, play mode and 1 V/octave mode. */
	void calculate_envout_leds() {
		for (int chan = 0; chan < NUM_CHANNELS; chan++) {
			float dimamt = ENVOUT_PWM[chan] / 4096.f;
			if (env_track_mode == ENV_VOLTOCT && dimamt < 0.05f)
				dimamt = 0.05f;
			for (int c = 0; c < 3; c++)
				envLedOut[chan][c] = std::min(DEFAULT_COLOR_CH[cur_colsch][chan][c] * dimamt, 1023.f) / 1023.f;
		}
	}

	/** update_LED_ring. The ring is redrawn every 100 blocks (60 times a
	second) or as soon as a channel arrives on a step. */
	void update_LED_ring() {
		if (++lockFlashCtr >= 600) {
			lockFlashCtr = 0;
			lockFlash = !lockFlash;
		}
		if (led_ring_update_ctr++ > 100 || flag_update_LED_ring) {
			led_ring_update_ctr = 0;
			flag_update_LED_ring = false;
			float ring[NUM_FILTS][3] = {};
			if (scaleMode)
				display_scale(ring);
			else if (tune_patched || tuneAny())
				display_tune(ring);   // TUNE (added)
			else
				display_filter_rotation(ring);
			for (int i = 0; i < NUM_FILTS; i++)
				for (int c = 0; c < 3; c++)
					ringOut[i][c] = ring[i][c] / 1023.f;
			calculate_envout_leds();
		}
	}

	// ---------------------------------------------------------------------
	// From the host to the 96 kHz of the engine and back
	// ---------------------------------------------------------------------

	/** DAC_Ch1_NoiseConfig: the hardware feeds the noise generator of its
	processor to the odds input. Here a 32-bit xorshift. */
	float noise() {
		noiseState ^= noiseState << 13;
		noiseState ^= noiseState >> 17;
		noiseState ^= noiseState << 5;
		return (float) (int32_t) noiseState * (1.f / 2147483648.f);
	}

	void runBlock() {
		readControls();
		// TUNE (added): with no cable and no channel still tuned, nothing
		// below differs from the firmware.
		tune_patched = ctl.tunePatched && ctl.tuneChannels > 0;
		mainLoop();
		param_read_freq();
		if (tune_patched || tuneAny())
			update_tune();
		else
			tune_busy = false;
		update_motion(!tune_busy);
		process_audio_block();
		envTick += BLOCK;
		while (envTick >= 17) {
			envTick -= 17;
			update_ENVOUT_PWM();
		}
		// To the host.
		float tmp[32];
		for (int i = 0; i < BLOCK; i++) {
			float eo[32];
			int n = downOdds.push(outL[i] * (kOutVolts / kFullScale), tmp);
			downEvens.push(outR[i] * (kOutVolts / kFullScale), eo);
			for (int k = 0; k < n && fifoCount < kFifo; k++) {
				int w = (fifoRead + fifoCount) & (kFifo - 1);
				fifoOdds[w] = tmp[k];
				fifoEvens[w] = eo[k];
				fifoCount++;
			}
		}
	}

	/** One sample of the host. `steps` is how far the ROTATE knob was turned
	since the last call. */
	void process(const Controls& c, int steps, Outputs& out) {
		ctl = c;
		pendingSteps = dt::clampi(pendingSteps + steps, -100, 100);

		// MANUAL: noise is normalised to the odds input, and the odds input
		// feeds the six channels unless the evens input is patched.
		float odds = c.oddsPatched ? dt::sanitize(c.inOdds, 24.f) : kNoiseVolts * noise();
		float evens = c.evensPatched ? dt::sanitize(c.inEvens, 24.f) : odds;
		float up[32], upE[32];
		int n = upOdds.push(odds * (kFullScale / kInVolts), up);
		upEvens.push(evens * (kFullScale / kInVolts), upE);
		for (int k = 0; k < n; k++) {
			// The converter clips at its full scale.
			inL[blockFill] = dt::clampf(up[k], -kFullScale, kFullScale);
			inR[blockFill] = dt::clampf(upE[k], -kFullScale, kFullScale);
			if (++blockFill >= BLOCK) {
				blockFill = 0;
				runBlock();
			}
		}

		if (!fifoStarted && fifoCount >= fifoPrime)
			fifoStarted = true;
		if (fifoStarted && fifoCount > 0) {
			lastOdds = fifoOdds[fifoRead];
			lastEvens = fifoEvens[fifoRead];
			fifoRead = (fifoRead + 1) & (kFifo - 1);
			fifoCount--;
		}
		out.outOdds = dt::clampf(lastOdds, -kRailVolts, kRailVolts);
		out.outEvens = dt::clampf(lastEvens, -kRailVolts, kRailVolts);

		float hostTime = (float) (1.0 / hostRate);
		for (int i = 0; i < NUM_CHANNELS; i++) {
			out.env[i] = ENVOUT_PWM[i] * (kEnvVolts / 4096.f);
			out.lockLed[i] = lock[i] ? (q_locked[i] && lockFlash ? 0.25f : 1.f) : (q_locked[i] && lockFlash ? 0.5f : 0.f);
			// update_slider_LEDs: the level, and a flash when the channel
			// clips.
			out.sliderLed[i] = std::max(dt::clampf(channel_level[i], 0.f, 1.f) * 0.6f, sliderClip[i]);
			sliderClip[i] = std::max(0.f, sliderClip[i] - hostTime * 12.f);
			for (int k = 0; k < 3; k++)
				out.envLed[i][k] = envLedOut[i][k];
		}
		for (int i = 0; i < NUM_FILTS; i++)
			for (int k = 0; k < 3; k++)
				out.ring[i][k] = ringOut[i][k];
		out.clipLed = inputClip;
		inputClip = std::max(0.f, inputClip - hostTime * 12.f);
	}
};

}  // namespace smr
