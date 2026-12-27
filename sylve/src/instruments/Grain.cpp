// Grain — a sampler that records the world (a microphone through Rack's
// Audio module, or anything in the rack) or loads WAV files into 8 slots,
// then slices, pitches and mangles it from the pads. Built-in voice.
//
// Pads (row 0 = bottom):
//   rows 7-4  32 slices of the selected slot (brightness = loudness, white =
//             playhead). Tap = play from there; hold = keep playing; Shift +
//             tap = set the end of the region.
//   rows 3-2  16 pitches of the mood (2 octaves), root notes lit; tap = the
//             pitch of the next hits (held notes follow).
//   row 1     grain size: whole | 500 250 120 60 30 15 8 ms.
//   row 0     deformations, each a toggle: REV STUT FREEZ CRUSH RING COMB WOW HALF.
// Lower row = slot. New = record into the selected slot (up to 8 s; New again
// stops). Accent = monitor the input. Delete + slot = clear, Duplicate + slot
// = copy, Undo = the slot before the last recording. Scene 1 = latch, scene 2
// = quantize hits to 1/16, scenes 3-8 = stutter rate. Octave +/- = octave.
// Strip = Energy = depth of the deformations.
// Encoders: Start, Length, Pitch, Grain, Density, Spray, Tone, Space.
// Inputs: IN L/R (to record and monitor), V/oct + Gate (play the region from
// Keys, Steps...), Rec trigger. Outputs: L/R, position, gate, input envelope.
// Samples are saved next to the patch (patch storage) and can be imported or
// exported as WAV from the context menu.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/SavedAudio.hpp"
#include "../core/InstrumentPanel.hpp"
#include "../core/cernes/GuestGeom.hpp"  // (CERNES) its width, its identity
#include "HomeGrammar.hpp"
#include "GuestSide.hpp"  // (réanalyse 4) guest of the machine next door
#include "../core/VoiceBus.hpp"
#include "../core/RackMod.hpp"
#include "SampleIO.hpp"
#include "Voice.hpp"

#include <osdialog.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

using namespace push;

namespace {

constexpr int kSlots = 8;
using grain::Sample;
using grain::WavIO;
using grain::kSlices;
using grain::kMaxSeconds;
constexpr int kVoices = 6;
constexpr int kGrainsPerVoice = 6;
constexpr int kGrainSizes = 8;
constexpr float kGrainMs[kGrainSizes] = {0.f, 500.f, 250.f, 120.f, 60.f, 30.f, 15.f, 8.f};
constexpr const char* kGrainNames[kGrainSizes] = {"whole", "500ms", "250ms", "120ms", "60ms", "30ms", "15ms", "8ms"};
constexpr int kCombSize = 4096;
constexpr int kPitchPads = 16;

enum Deform { DRev = 0, DStut, DFreeze, DCrush, DRing, DComb, DWow, DHalf, DeformCount };
constexpr const char* kDeformNames[DeformCount] = {"Rev", "Stut", "Freez", "Crush", "Ring", "Comb", "Wow", "Half"};
const PushColor kDeformColors[DeformCount] = {
	PushColor::Red, PushColor::Amber, PushColor::Cyan, PushColor::Yellow,
	PushColor::Orchid, PushColor::Green, PushColor::Blue, PushColor::Lime,
};
constexpr const char* kEncoderLabels[8] = {"Start", "Length", "Pitch", "Grain", "Density", "Spray", "Tone", "Space"};
const PushColor kHue = PushColor::Pink;

struct Grain_ {
	bool on = false;
	double pos = 0.0;
	double rate = 1.0;
	float len = 1.f;   // in output samples
	float age = 0.f;
	float pan = 0.f;   // -1..1
};

struct Voice {
	bool active = false;
	bool gate = false;
	bool pending = false;   // waiting for the 1/16 boundary
	int slot = 0;
	int source = -1;        // pad slice 0..31, 100 = CV gate input
	int64_t order = 0;
	double head = 0.0;      // position in source frames
	double start = 0.0, end = 0.0;
	int dir = 1;
	int pitchSemi = 0;
	float amp = 1.f;
	float vel = 1.f;
	float spawn = 0.f;
	Grain_ grains[kGrainsPerVoice];
};

}  // namespace

struct Grain : Instrument {
	enum ParamId {
		START_PARAM, LENGTH_PARAM, PITCH_PARAM, GRAIN_PARAM, DENSITY_PARAM, SPRAY_PARAM, TONE_PARAM, SPACE_PARAM,
		ENUMS(DEFORM_PARAM, DeformCount),
		NUM_PARAMS
	};
	enum InputId { IN_L_INPUT, IN_R_INPUT, VOCT_INPUT, GATE_INPUT, REC_INPUT, NUM_INPUTS };
	enum OutputId { LEFT_OUTPUT, RIGHT_OUTPUT, POS_OUTPUT, GATE_OUTPUT, ENV_OUTPUT, NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };

	Sample slots_[kSlots];
	Sample undo_;
	int undoSlot_ = -1;
	std::atomic<Sample*> pending_[kSlots];  // UI thread -> engine: a loaded sample to swap in
	std::atomic<Sample*> trash_{nullptr};   // engine -> UI thread: a buffer to free
	int selected_ = 0;
	int recording_ = -1;
	bool monitor_ = false;
	bool latch_ = false;
	bool quant_ = false;
	int stutterIdx_ = 4;  // scene index -> core::kRepeatRateTicks
	int pitchDegree_ = 0;
	int octave_ = 0;
	float energy_ = 0.5f;
	bool deleteHeld_ = false, dupHeld_ = false;
	int64_t tick_ = 0;
	int64_t counter_ = 0;
	Voice voices_[kVoices];
	voice::Rng rng_;
	// post effects
	float crushHold_[2] = {}, crushCount_ = 0.f;
	float ringPhase_ = 0.f;
	float comb_[2][kCombSize] = {};
	int combPos_ = 0;
	voice::Svf tone_[2];
	float wowPhase_ = 0.f;
	float envIn_ = 0.f;
	float lastPos_ = 0.f;
	dsp::SchmittTrigger recTrig_, gateTrig_;
	bool cvGate_ = false;

	Grain() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(START_PARAM, 0.f, 1.f, 0.f, "Start", "%", 0.f, 100.f);
		configParam(LENGTH_PARAM, 0.01f, 1.f, 1.f, "Length", "%", 0.f, 100.f);
		configParam(PITCH_PARAM, -24.f, 24.f, 0.f, "Pitch", " st");
		configSwitch(GRAIN_PARAM, 0.f, kGrainSizes - 1, 0.f, "Grain size",
		             {"Whole", "500 ms", "250 ms", "120 ms", "60 ms", "30 ms", "15 ms", "8 ms"});
		configParam(DENSITY_PARAM, 1.f, 8.f, 3.f, "Grain density (overlap)");
		configParam(SPRAY_PARAM, 0.f, 1.f, 0.f, "Spray (random grain position)", "%", 0.f, 100.f);
		configParam(TONE_PARAM, 0.f, 1.f, 1.f, "Tone (lowpass)");
		configParam(SPACE_PARAM, 0.f, 1.f, 0.2f, "Space (send A)");
		for (int d = 0; d < DeformCount; d++)
			configSwitch(DEFORM_PARAM + d, 0.f, 1.f, 0.f, std::string("Deform: ") + kDeformNames[d], {"Off", "On"});
		paramQuantities[PITCH_PARAM]->snapEnabled = true;
		configInput(IN_L_INPUT, "Audio in L (record / monitor)");
		configInput(IN_R_INPUT, "Audio in R");
		configInput(VOCT_INPUT, "V/oct (plays the region)");
		configInput(GATE_INPUT, "Gate (plays the region)");
		configInput(REC_INPUT, "Record toggle (trigger)");
		configOutput(LEFT_OUTPUT, "Left");
		configOutput(RIGHT_OUTPUT, "Right");
		configOutput(POS_OUTPUT, "Playhead position (0..10 V)");
		configOutput(GATE_OUTPUT, "Playing (gate)");
		configOutput(ENV_OUTPUT, "Input envelope (0..10 V)");
		for (auto& p : pending_)
			p.store(nullptr);
		for (auto& a : autoSliceWant_)
			a.store(-1);
		rng_.seed(0xC0FFEE);
		reserveBuffers(48000.f);
	}

	~Grain() override {
		for (auto& p : pending_)
			delete p.exchange(nullptr);
		delete trash_.exchange(nullptr);
	}

	/// All slot buffers are allocated up front (here and on sample-rate
	/// changes, never from process()), so recording and undo only swap.
	void reserveBuffers(float sampleRate) {
		int frames = static_cast<int>(kMaxSeconds * sampleRate) + 1;
		for (auto& s : slots_)
			s.ensureCapacity(frames);
		undo_.ensureCapacity(frames);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Module::onSampleRateChange(e);
		reserveBuffers(e.sampleRate);
	}

	const char* pushName() const override { return "GRAIN"; }
	PushColor pushColor() const override { return kHue; }
	ButtonColor slotColor() const override { return ButtonColor::Red; }

	// --- helpers ------------------------------------------------------------------
	bool deform(int d) { return params[DEFORM_PARAM + d].getValue() > 0.5f; }
	int grainIdx() { return static_cast<int>(std::lround(params[GRAIN_PARAM].getValue())); }
	float depth() const { return energy_; }
	int pitchOfDegree(int degree) const {
		return theory::degreePitch(scale(), root(), degree, octave_);
	}
	int semisNow() { return pitchOfDegree(pitchDegree_) + static_cast<int>(std::lround(params[PITCH_PARAM].getValue())); }

	Voice* alloc(int source) {
		for (auto& v : voices_)
			if (v.active && v.source == source)
				return &v;
		Voice* best = nullptr;
		for (auto& v : voices_)
			if (!v.active && (!best || v.order < best->order))
				best = &v;
		if (!best)
			for (auto& v : voices_)
				if (!best || v.order < best->order)
					best = &v;
		return best;
	}

	void regionOf(const Sample& s, double& start, double& end) {
		double st = params[START_PARAM].getValue();
		double len = params[LENGTH_PARAM].getValue();
		start = st * s.frames;
		end = std::min(1.0, st + len) * s.frames;
		if (end <= start + 1.0)
			end = std::min(static_cast<double>(s.frames), start + 1.0);
	}

	void noteOn(int source, int semis, float vel) {
		const Sample& s = slots_[selected_];
		if (s.empty())
			return;
		Voice* v = alloc(source);
		*v = Voice{};
		v->active = true;
		v->gate = true;
		v->slot = selected_;
		v->source = source;
		v->order = ++counter_;
		regionOf(s, v->start, v->end);
		v->dir = deform(DRev) ? -1 : 1;
		v->head = v->dir > 0 ? v->start : v->end - 1.0;
		v->pitchSemi = semis;
		v->vel = vel;
		v->pending = quant_ && running();
	}

	void noteOff(int source) {
		for (auto& v : voices_)
			if (v.active && v.source == source)
				v.gate = false;
	}

	void allOff() {
		for (auto& v : voices_)
			v.active = false;
	}

	void toggleRecord() {
		if (recording_ >= 0) {
			int rec = recording_;
			recording_ = -1;
			slots_[rec].analyse();
			return;
		}
		Sample& s = slots_[selected_];
		for (auto& v : voices_)
			if (v.slot == selected_)
				v.active = false;
		undo_.swapWith(s);  // the old sound goes to undo, its buffer comes back
		undoSlot_ = selected_;
		undoSerial_++;
		s.clear();
		s.rate = sampleRate_;
		recording_ = selected_;
	}
	float sampleRate_ = 48000.f;

	// Step 2c, the common grammar.
	uint32_t undoSerial_ = 0;
	uint32_t undoStamp() const override { return undoSerial_; }
	// Automation: the eight encoders are the first eight Rack params.
	int autoTarget(int encoder) const override { return encoder >= 0 && encoder < 8 ? encoder : -1; }
	// Record is the New button of this instrument (and New still is): the
	// selected slot records the audio input.
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	// Pedal 1: the latch (scene 1), while the foot is down.
	int latchState() const override { return latch_ ? 1 : 0; }
	void latchToggle() override { onPushEvent(PushEvent::sceneButton(0, true)); }
	void legend(core::Legend& l, bool shiftLayer) const override {
		uint32_t holds = 0;
		for (int i = 0; i < kSlots && i < 8; i++)
			holds |= slots_[i].frames > 0 ? 1u << i : 0u;
		homelegend::grain(l, shiftLayer, selected_, holds, recording_, latch_, quant_, stutterIdx_);
	}

	// --- Push events -------------------------------------------------------------------
	void onPushEvent(const PushEvent& e) override {
		switch (e.type) {
			case PushEvent::Type::PadDown: {
				int row = e.row, col = e.col;
				if (row >= 4) {
					int slice = (7 - row) * 8 + col;
					const Sample& s = slots_[selected_];
					if (s.empty() || s.sliceStart[slice] < 0)
						break;
					float st = params[START_PARAM].getValue();
					float sliceA = s.sliceStart[slice] / static_cast<float>(s.frames);
					float sliceB = s.sliceEnd(slice) / static_cast<float>(s.frames);
					if (shiftHeld()) {
						// End of the region (never before the start).
						params[LENGTH_PARAM].setValue(math::clamp(sliceB - st, 0.01f, 1.f));
						break;
					}
					// Tap = that slice alone (its bounds come from the transients or the 32 parts).
					params[START_PARAM].setValue(sliceA);
					params[LENGTH_PARAM].setValue(math::clamp(sliceB - sliceA, 0.01f, 1.f));
					noteOn(slice, semisNow(), e.value / 127.f);
				}
				else if (row >= 2) {
					pitchDegree_ = (row - 2) * 8 + col;
					int semis = semisNow();
					for (auto& v : voices_)
						if (v.active && v.gate && v.source < 100)
							v.pitchSemi = semis;
				}
				else if (row == 1) {
					params[GRAIN_PARAM].setValue(static_cast<float>(col));
				}
				else {
					params[DEFORM_PARAM + col].setValue(deform(col) ? 0.f : 1.f);
					if (col == DRev)
						for (auto& v : voices_)
							if (v.active)
								v.dir = deform(DRev) ? -1 : 1;
				}
				break;
			}
			case PushEvent::Type::PadUp:
				if (e.row >= 4 && !latch_)
					noteOff((7 - e.row) * 8 + e.col);
				break;
			case PushEvent::Type::LowerButton:
				if (!e.down)
					break;
				if (deleteHeld_) {
					if (recording_ == e.index)
						recording_ = -1;
					for (auto& v : voices_)
						if (v.slot == e.index)
							v.active = false;
					undo_.swapWith(slots_[e.index]);
					undoSlot_ = e.index;
					undoSerial_++;
					slots_[e.index].clear();
					flash("SLOT %d: cleared (Undo)", e.index + 1);
				}
				else if (dupHeld_) {
					if (e.index != selected_) {
						if (recording_ == e.index)
							recording_ = -1;
						for (auto& v : voices_)
							if (v.slot == e.index)
								v.active = false;
						slots_[e.index].copyFrom(slots_[selected_]);
					}
				}
				else
					selected_ = e.index;
				break;
			case PushEvent::Type::SceneButton:
				if (!e.down)
					break;
				if (e.index == 0) {
					latch_ = !latch_;
					if (!latch_)
						for (auto& v : voices_)
							if (v.source < 100)
								v.gate = false;
				}
				else if (e.index == 1)
					quant_ = !quant_;
				else
					stutterIdx_ = e.index;
				break;
			case PushEvent::Type::Encoder: {
				int idx = static_cast<int>(e.encoder);
				if (idx >= 8)
					break;
				ParamQuantity* q = paramQuantities[idx];
				bool stepwise = q->snapEnabled || idx == GRAIN_PARAM;
				float step = stepwise ? (e.delta > 0 ? 1.f : -1.f)
				                      : (q->maxValue - q->minValue) * 0.02f * e.delta * (shiftHeld() ? 0.1f : 1.f);
				params[idx].setValue(math::clamp(params[idx].getValue() + step, q->minValue, q->maxValue));
				break;
			}
			case PushEvent::Type::Strip:
				energy_ = e.strip;
				break;
			case PushEvent::Type::Button:
				if (e.button == push::Button::Delete)
					deleteHeld_ = e.down;
				else if (e.button == push::Button::Duplicate)
					dupHeld_ = e.down;
				else if (!e.down)
					break;
				else if (e.button == push::Button::New || e.button == push::Button::Record)
					toggleRecord();  // Record is "write what I play" everywhere: the same as New here
				else if (e.button == push::Button::Accent)
					monitor_ = !monitor_;
				else if (e.button == push::Button::Undo && undoSlot_ >= 0) {
					if (recording_ == undoSlot_)
						recording_ = -1;
					for (auto& v : voices_)
						if (v.slot == undoSlot_)
							v.active = false;
					slots_[undoSlot_].swapWith(undo_);  // press again = redo
				}
				else if (e.button == push::Button::OctaveUp)
					octave_ = std::min(2, octave_ + 1);
				else if (e.button == push::Button::OctaveDown)
					octave_ = std::max(-2, octave_ - 1);
				break;
			default:
				break;
		}
	}

	void onFocusChanged(bool focused) override {
		if (!focused)
			for (auto& v : voices_)
				if (v.source < 100 && !latch_)
					v.gate = false;
	}

	// --- clock ---------------------------------------------------------------------------
	void onTransportReset() override { tick_ = 0; }

	void onTick(int64_t tick) override {
		tick_ = tick;
		if (tick % 6 == 0)
			for (auto& v : voices_)
				v.pending = false;
		if (deform(DStut) && depth() > 0.02f) {
			int rate = core::kRepeatRateTicks[stutterIdx_];
			if (tick % rate == 0)
				for (auto& v : voices_)
					if (v.active && v.gate) {
						v.head = v.dir > 0 ? v.start : v.end - 1.0;
						v.spawn = 0.f;
					}
		}
	}

	// --- audio -------------------------------------------------------------------------------
	void processAudio(const ProcessArgs& args) override {
		sampleRate_ = args.sampleRate;
		for (int i = 0; i < kSlots; i++) {
			int want = autoSliceWant_[i].exchange(-1, std::memory_order_acq_rel);
			if (want >= 0 && recording_ != i) {
				slots_[i].autoSlice = want != 0;
				slots_[i].analyse();
			}
		}
		// Samples loaded on the UI thread: swap buffers, hand the old one back
		// to the UI thread to free.
		for (int i = 0; i < kSlots; i++)
			if (Sample* s = pending_[i].exchange(nullptr, std::memory_order_acq_rel)) {
				for (auto& v : voices_)
					if (v.slot == i)
						v.active = false;
				if (recording_ == i)
					recording_ = -1;
				slots_[i].swapWith(*s);
				if (Sample* old = trash_.exchange(s, std::memory_order_acq_rel))
					delete old;  // two loads before the UI freed one: rare
			}

		float inL = inputs[IN_L_INPUT].getVoltage();
		float inR = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltage() : inL;
		// (réanalyse 4) Guest of a machine, IN L/R empty: its sound, with no
		// cable (the voice bus, core/VoiceBus.hpp), is what New records.
		fromHost_ = false;
		if (!inputs[IN_L_INPUT].isConnected() && !inputs[IN_R_INPUT].isConnected()) {
			Instrument* h = guest_.host(*this, "Grain");
			if (h && guest_.on.load(std::memory_order_relaxed)) {
				if (h->id != hostCellOf_) {
					hostCellOf_ = h->id;
					hostCell_ = core::rackMachineSlot(h->pushName());
				}
				float l = 0.f, r = 0.f;
				if (hostCell_ >= 0 && core::VoiceBus::get().read(hostCell_, l, r, busSeen_, busSame_)) {
					inL = l;
					inR = r;
					fromHost_ = true;
				}
			}
		}
		float inPeak = std::max(std::fabs(inL), std::fabs(inR)) / 5.f;
		envIn_ = inPeak > envIn_ ? inPeak : envIn_ * (1.f - 8.f * args.sampleTime);

		if (recTrig_.process(inputs[REC_INPUT].getVoltage(), 0.1f, 1.f))
			toggleRecord();
		if (recording_ >= 0) {
			Sample& s = slots_[recording_];
			if (s.frames < s.capacityFrames()) {
				s.data[static_cast<size_t>(s.frames) * 2] = inL / 5.f;
				s.data[static_cast<size_t>(s.frames) * 2 + 1] = inR / 5.f;
				s.frames++;
				if (s.frames % 4096 == 0)
					s.analyse();
			}
			else
				toggleRecord();  // full
		}

		// CV gate: play the region at the V/oct pitch.
		bool g = inputs[GATE_INPUT].getVoltage() >= 1.f;
		if (g && !cvGate_) {
			int semis = static_cast<int>(std::lround(inputs[VOCT_INPUT].getVoltage() * 12.f))
			          + static_cast<int>(std::lround(params[PITCH_PARAM].getValue()));
			noteOn(100, semis, 0.9f);
		}
		else if (!g && cvGate_)
			noteOff(100);
		cvGate_ = g;

		float d = depth();
		float mixL = 0.f, mixR = 0.f;
		bool anyPlaying = false;
		if (voiceOn()) {
			wowPhase_ += args.sampleTime * 0.7f;
			if (wowPhase_ >= 1.f)
				wowPhase_ -= 1.f;
			float wow = deform(DWow) ? 1.f + 0.12f * d * std::sin(2.f * voice::kPi * wowPhase_) * (1.f + 0.5f * std::sin(2.f * voice::kPi * wowPhase_ * 3.3f)) : 1.f;
			float halfK = deform(DHalf) ? (1.f - 0.5f * d) : 1.f;
			float freezeK = deform(DFreeze) ? (1.f - d) : 1.f;
			int gi = grainIdx();
			float grainFrames = kGrainMs[gi] * 1e-3f * args.sampleRate;  // grain length in output samples
			float density = params[DENSITY_PARAM].getValue();
			float spray = params[SPRAY_PARAM].getValue();

			for (auto& v : voices_) {
				if (!v.active)
					continue;
				const Sample& s = slots_[v.slot];
				if (s.empty()) {
					v.active = false;
					continue;
				}
				if (v.pending) {
					anyPlaying = true;
					continue;
				}
				if (!v.gate) {
					v.amp -= args.sampleTime / 0.02f;
					if (v.amp <= 0.f) {
						v.active = false;
						continue;
					}
				}
				double rateRatio = s.rate / args.sampleRate;
				double pitchRatio = std::pow(2.0, v.pitchSemi / 12.0) * halfK * wow;
				float l = 0.f, r = 0.f;
				if (gi == 0) {
					// Whole: plain (re)pitched playback of the region.
					s.read(v.head, l, r);
					v.head += v.dir * pitchRatio * rateRatio * freezeK;
					if (v.head < v.start || v.head >= v.end) {
						// End of the region: stay on its edge and release.
						v.head = v.dir > 0 ? v.end - 1.0 : v.start;
						v.gate = false;
					}
				}
				else {
					// Granular: the head moves at source speed (time-stretch),
					// grains read it at the pitch ratio.
					v.head += v.dir * rateRatio * freezeK;
					if (v.head < v.start || v.head >= v.end) {
						if (v.dir > 0)
							v.head = v.end - 1.0;
						else
							v.head = v.start;
						v.gate = false;
					}
					v.spawn -= 1.f;
					if (v.spawn <= 0.f && v.gate) {
						v.spawn = std::max(1.f, grainFrames / density);
						for (auto& gr : v.grains)
							if (!gr.on) {
								gr.on = true;
								double regionLen = v.end - v.start;
								gr.pos = v.head + (rng_.uniform() - 0.5f) * spray * regionLen * 0.5;
								gr.pos = std::max(v.start, std::min(v.end - 1.0, gr.pos));
								gr.rate = v.dir * pitchRatio * rateRatio;
								gr.len = grainFrames;
								gr.age = 0.f;
								gr.pan = (rng_.uniform() - 0.5f) * spray;
								break;
							}
					}
					for (auto& gr : v.grains) {
						if (!gr.on)
							continue;
						float t = gr.age / gr.len;
						float win = 0.5f - 0.5f * std::cos(2.f * voice::kPi * t);
						float gl, grr;
						s.read(gr.pos, gl, grr);
						float pl, pr;
						voice::panGains(gr.pan, pl, pr);
						l += gl * win * pl * 1.4f;
						r += grr * win * pr * 1.4f;
						gr.pos += gr.rate;
						gr.age += 1.f;
						if (gr.age >= gr.len || gr.pos < 0.0 || gr.pos >= s.frames)
							gr.on = false;
					}
					l /= std::sqrt(density);
					r /= std::sqrt(density);
				}
				float a = v.amp * (0.4f + 0.6f * v.vel);
				mixL += l * a;
				mixR += r * a;
				anyPlaying = true;
				lastPos_ = s.frames > 0 ? static_cast<float>(v.head / s.frames) : 0.f;
			}

			// Post: crush, ring, comb, tone.
			if (deform(DCrush) && d > 0.01f) {
				float hold = 1.f + d * 30.f;
				crushCount_ += 1.f;
				if (crushCount_ >= hold) {
					crushCount_ = 0.f;
					float levels = std::pow(2.f, 14.f - 11.f * d);
					crushHold_[0] = std::round(mixL * levels) / levels;
					crushHold_[1] = std::round(mixR * levels) / levels;
				}
				mixL = crushHold_[0];
				mixR = crushHold_[1];
			}
			if (deform(DRing) && d > 0.01f) {
				float hz = voice::voltsToFreq(voice::semitoneToVolts(root() + 12 * octave_));
				ringPhase_ += hz * args.sampleTime;
				if (ringPhase_ >= 1.f)
					ringPhase_ -= 1.f;
				float m = std::sin(2.f * voice::kPi * ringPhase_);
				mixL = mixL * (1.f - d) + mixL * m * d;
				mixR = mixR * (1.f - d) + mixR * m * d;
			}
			if (deform(DComb) && d > 0.01f) {
				float hz = voice::voltsToFreq(voice::semitoneToVolts(semisNow()));
				int delay = math::clamp(static_cast<int>(args.sampleRate / std::max(hz, 30.f)), 2, kCombSize - 1);
				int rp = (combPos_ - delay + kCombSize) % kCombSize;
				float fb = 0.3f + 0.65f * d;
				float dl = comb_[0][rp], dr = comb_[1][rp];
				comb_[0][combPos_] = voice::softClip(mixL + dl * fb);
				comb_[1][combPos_] = voice::softClip(mixR + dr * fb);
				combPos_ = (combPos_ + 1) % kCombSize;
				mixL = mixL * (1.f - 0.5f * d) + dl * 0.7f * d;
				mixR = mixR * (1.f - 0.5f * d) + dr * 0.7f * d;
			}
			else {
				comb_[0][combPos_] = mixL;
				comb_[1][combPos_] = mixR;
				combPos_ = (combPos_ + 1) % kCombSize;
			}
			float tone = params[TONE_PARAM].getValue();
			float cutoff = 200.f * std::pow(90.f, tone);
			tone_[0].set(cutoff, 0.1f, args.sampleRate);
			tone_[1].set(cutoff, 0.1f, args.sampleRate);
			tone_[0].process(mixL);
			tone_[1].process(mixR);
			mixL = tone_[0].low;
			mixR = tone_[1].low;
		}
		else {
			for (auto& v : voices_)
				if (v.active)
					anyPlaying = true;
		}

		if (monitor_) {
			mixL += inL / 5.f;
			mixR += inR / 5.f;
		}
		const float outL = voice::softClip(mixL) * 5.f, outR = voice::softClip(mixR) * 5.f;
		outputs[LEFT_OUTPUT].setVoltage(outL);
		outputs[RIGHT_OUTPUT].setVoltage(outR);
		if (voiceOn() || audioLink.used())  // (corr3) no cable: Core mixes it
			shareAudio(args, outL, outR, outputs[LEFT_OUTPUT].isConnected() || outputs[RIGHT_OUTPUT].isConnected());
		outputs[POS_OUTPUT].setVoltage(math::clamp(lastPos_, 0.f, 1.f) * 10.f);
		outputs[GATE_OUTPUT].setVoltage(anyPlaying ? 10.f : 0.f);
		outputs[ENV_OUTPUT].setVoltage(math::clamp(envIn_, 0.f, 1.f) * 10.f);
		spaceSend.store(params[SPACE_PARAM].getValue(), std::memory_order_relaxed);
	}

	// --- Push view ------------------------------------------------------------------------------
	void render(core::Canvas& c) override {
		const Sample& s = slots_[selected_];
		double start = 0.0, end = 0.0;
		if (!s.empty())
			regionOf(s, start, end);
		int headSlice = -1;
		for (auto& v : voices_)
			if (v.active && v.slot == selected_ && !v.pending && s.frames > 0)
				headSlice = s.sliceAt(v.head);
		for (int slice = 0; slice < kSlices; slice++) {
			int row = 7 - slice / 8, col = slice % 8;
			PushColor pc;
			if (s.empty() || s.sliceStart[slice] < 0)
				pc = PushColor::Off;
			else if (recording_ == selected_ && s.sliceStart[slice] > s.frames)
				pc = PushColor::Off;
			else {
				float e = s.energy[slice];
				bool inRegion = s.sliceStart[slice] < end && s.sliceEnd(slice) > start;
				pc = e < 0.08f ? PushColor::DarkGrey : e < 0.3f ? dark(kHue) : e < 0.65f ? dim(kHue) : kHue;
				if (!inRegion)
					pc = e < 0.08f ? PushColor::Off : PushColor::DarkGrey;
				if (recording_ == selected_)
					pc = PushColor::Red;
			}
			if (slice == headSlice)
				pc = PushColor::White;
			c.setPad(row, col, pc);
		}
		// Pitch ladder.
		const theory::Scale& sc = scale();
		for (int i = 0; i < kPitchPads; i++) {
			int row = 2 + i / 8, col = i % 8;
			bool isRoot = theory::floorMod(i, sc.size) == 0;
			PushColor pc = i == pitchDegree_ ? PushColor::White : isRoot ? PushColor::Cyan : PushColor::DarkGrey;
			c.setPad(row, col, pc);
		}
		// Grain sizes and deformations.
		int gi = grainIdx();
		for (int col = 0; col < 8; col++) {
			c.setPad(1, col, col == gi ? PushColor::Amber : dark(PushColor::Amber));
			c.setPad(0, col, deform(col) ? kDeformColors[col] : PushColor::DarkGrey);
		}
		for (int i = 0; i < kSlots; i++)
			c.setLower(i, i == selected_ ? ButtonColor::Green : (slots_[i].empty() ? ButtonColor::Off : ButtonColor::Amber),
			           i == selected_ ? Led::Full : Led::Dim);
		c.setScene(0, latch_ ? ButtonColor::Green : ButtonColor::Amber, latch_ ? Led::Full : Led::Dim);
		c.setScene(1, quant_ ? ButtonColor::Green : ButtonColor::Amber, quant_ ? Led::Full : Led::Dim);
		for (int i = 2; i < 8; i++)
			c.setScene(i, i == stutterIdx_ ? ButtonColor::Yellow : ButtonColor::Amber, i == stutterIdx_ ? Led::Full : Led::Dim);
		c.setButton(push::Button::New, recording_ >= 0 ? Led::Blink : Led::Dim);
		c.setButton(push::Button::Record, recording_ >= 0 ? Led::Blink : Led::Dim);
		c.setButton(push::Button::Accent, monitor_ ? Led::Full : Led::Dim);
		c.setButton(push::Button::Delete, deleteHeld_ ? Led::Full : Led::Dim);
		c.setButton(push::Button::Duplicate, dupHeld_ ? Led::Full : Led::Dim);
		c.setButton(push::Button::Undo, undoSlot_ >= 0 ? Led::Dim : Led::Off);
		c.setButton(push::Button::Shift, shiftHeld() ? Led::Full : Led::Dim);
		c.setButton(push::Button::OctaveUp, octave_ > 0 ? Led::Full : Led::Dim);
		c.setButton(push::Button::OctaveDown, octave_ < 0 ? Led::Full : Led::Dim);

		char buf[24];
		c.setBlock(0, 0, "GRAIN");
		if (s.empty())
			std::snprintf(buf, sizeof(buf), "slot %d  empty", selected_ + 1);
		else
			std::snprintf(buf, sizeof(buf), "slot %d  %.1fs", selected_ + 1, s.seconds());
		c.setBlock(0, 1, buf);
		if (recording_ >= 0)
			std::snprintf(buf, sizeof(buf), "REC %.1fs", slots_[recording_].seconds());
		else if (fromHost_ && guest_.hostNow())
			std::snprintf(buf, sizeof(buf), "< %.8s %3d%%", guest_.hostNow(), static_cast<int>(envIn_ * 100.f));
		else if (!inputs[IN_L_INPUT].isConnected())
			std::snprintf(buf, sizeof(buf), "patch IN L/R");
		else
			std::snprintf(buf, sizeof(buf), "in %3d%%%s", static_cast<int>(envIn_ * 100.f), monitor_ ? " mon" : "");
		c.setBlock(0, 2, buf);
		std::snprintf(buf, sizeof(buf), "New=rec  oct %+d", octave_);
		c.setBlock(0, 3, buf);
		for (int i = 0; i < 8; i++)
			c.setColumn(1, i, kEncoderLabels[i]);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[START_PARAM].getValue() * 100.f));
		c.setColumn(2, 0, buf);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[LENGTH_PARAM].getValue() * 100.f));
		c.setColumn(2, 1, buf);
		std::snprintf(buf, sizeof(buf), "%+d st", static_cast<int>(std::lround(params[PITCH_PARAM].getValue())));
		c.setColumn(2, 2, buf);
		c.setColumn(2, 3, kGrainNames[gi]);
		std::snprintf(buf, sizeof(buf), "%.1f", params[DENSITY_PARAM].getValue());
		c.setColumn(2, 4, buf);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[SPRAY_PARAM].getValue() * 100.f));
		c.setColumn(2, 5, buf);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[TONE_PARAM].getValue() * 100.f));
		c.setColumn(2, 6, buf);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[SPACE_PARAM].getValue() * 100.f));
		c.setColumn(2, 7, buf);

		if (recording_ >= 0)
			setStatus("slot %d  REC %.1fs", recording_ + 1, slots_[recording_].seconds());
		else if (s.empty())
			setStatus("slot %d  empty", selected_ + 1);
		else
			setStatus("slot %d  %.1fs  %s", selected_ + 1, s.seconds(), kGrainNames[gi]);
	}

	// (réanalyse 4) Guest of the machine next door (GuestSide.hpp): its cell of
	// the voice bus; `on` = record it when IN L/R are empty.
	GuestSide guest_;
	int hostCell_ = -1;
	int64_t hostCellOf_ = -1;
	int64_t busSeen_ = -1;
	int busSame_ = 0;
	bool fromHost_ = false;

	// --- persistence ------------------------------------------------------------------------------
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "voice", voiceToJson());
		json_object_set_new(rootJ, "selected", json_integer(selected_));
		json_object_set_new(rootJ, "latch", json_boolean(latch_));
		json_object_set_new(rootJ, "quant", json_boolean(quant_));
		json_object_set_new(rootJ, "stutter", json_integer(stutterIdx_));
		json_object_set_new(rootJ, "pitchDegree", json_integer(pitchDegree_));
		json_object_set_new(rootJ, "octave", json_integer(octave_));
		json_object_set_new(rootJ, "monitor", json_boolean(monitor_));
		json_object_set_new(rootJ, "energy", json_real(energy_));
		json_t* as = json_array();
		for (int i = 0; i < kSlots; i++)
			json_array_append_new(as, json_boolean(slots_[i].autoSlice));
		json_object_set_new(rootJ, "autoSlice", as);
		guest_.toJson(rootJ);
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		voiceFromJson(rootJ);
		guest_.fromJson(rootJ);  // absent (old patch): on
		if (json_t* v = json_object_get(rootJ, "selected"))
			selected_ = math::clamp(static_cast<int>(json_integer_value(v)), 0, kSlots - 1);
		if (json_t* v = json_object_get(rootJ, "latch"))
			latch_ = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "quant"))
			quant_ = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "stutter"))
			stutterIdx_ = math::clamp(static_cast<int>(json_integer_value(v)), 2, 7);
		if (json_t* v = json_object_get(rootJ, "pitchDegree"))
			pitchDegree_ = math::clamp(static_cast<int>(json_integer_value(v)), 0, kPitchPads - 1);
		if (json_t* v = json_object_get(rootJ, "octave"))
			octave_ = math::clamp(static_cast<int>(json_integer_value(v)), -2, 2);
		if (json_t* v = json_object_get(rootJ, "monitor"))
			monitor_ = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "energy"))
			energy_ = voice::clamp01(static_cast<float>(json_real_value(v)));
		if (json_t* as = json_object_get(rootJ, "autoSlice"))
			for (int i = 0; i < kSlots && i < static_cast<int>(json_array_size(as)); i++)
				autoSliceWant_[i].store(json_boolean_value(json_array_get(as, i)) ? 1 : 0);
	}

	static std::string slotFile(const std::string& dir, int i) {
		return system::join(dir, string::f("slot%d.wav", i + 1));
	}

	/// Samples live next to the patch (patch storage), one WAV per slot.
	core::SavedAudio saved_[kSlots];  // (corrlis) a file that holds the same sound stays as it is
	void onSave(const SaveEvent& e) override {
		Module::onSave(e);
		std::string dir = createPatchStorageDirectory();
		for (int i = 0; i < kSlots; i++) {
			if (recording_ == i)
				continue;  // still being written by the engine: keep the last file
			std::string path = slotFile(dir, i);
			if (slots_[i].empty())
				system::remove(path);
			else {
				const auto& a = slots_[i];
				const uint64_t key = core::soundKeyWith(core::soundKey(a.data.data(), std::min(a.data.size(), static_cast<size_t>(a.frames) * 2) * sizeof(float)), a.rate);
				if (!saved_[i].holds(path, key))
					saved_[i].wrote(path, key, WavIO::write(path, a));
			}
		}
	}

	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		std::string dir = getPatchStorageDirectory();
		if (dir.empty())
			return;
		for (int i = 0; i < kSlots; i++) {
			std::string path = slotFile(dir, i);
			if (!system::isFile(path))
				continue;
			auto* s = new Sample;
			if (WavIO::read(path, *s))
				delete pending_[i].exchange(s, std::memory_order_acq_rel);
			else
				delete s;
		}
	}

	// --- UI thread helpers (context menu) ------------------------------------------------------------
	bool loadInto(int slot, const std::string& path) {
		auto* s = new Sample;
		if (!WavIO::read(path, *s)) {
			delete s;
			return false;
		}
		delete pending_[slot].exchange(s, std::memory_order_acq_rel);
		return true;
	}
	bool saveSlot(int slot, const std::string& path) {
		return recording_ != slot && !slots_[slot].empty() && WavIO::write(path, slots_[slot]);
	}
	/// UI thread: free what the engine swapped out.
	void collectTrash() { delete trash_.exchange(nullptr, std::memory_order_acq_rel); }
	/// UI thread: the engine re-analyses the slot on its next frame.
	void setAutoSlice(int slot, bool on) {
		autoSliceWant_[slot].store(on ? 1 : 0, std::memory_order_release);
	}
	/// UI thread: writes 01.wav .. 32.wav (used slices only) into `dir`.
	int exportSlices(int slot, const std::string& dir) {
		const Sample& s = slots_[slot];
		if (s.empty() || recording_ == slot)
			return 0;
		int n = 0;
		for (int k = 0; k < kSlices; k++) {
			if (s.sliceStart[k] < 0)
				continue;
			Sample piece;
			s.extractSlice(k, piece);
			if (piece.empty())
				continue;
			if (WavIO::write(system::join(dir, string::f("%02d.wav", k + 1)), piece))
				n++;
		}
		return n;
	}
	std::atomic<int> autoSliceWant_[kSlots];
	void clearSlot(int slot) { delete pending_[slot].exchange(new Sample, std::memory_order_acq_rel); }
};

struct GrainWidget : InstrumentPanel {
	GrainWidget(Grain* module)
		: InstrumentPanel(module, cernes::guestGeom::kHpGrain, PanelSpec{
			"GRAIN", 0xFF6FB5,
			"Record or load sounds · slice, pitch and mangle them",
			true,
			"mic / Audio module → IN · L/R → Core IN · GATE + V/OCT: play it from Keys or Steps",
			{
				"Record: patch a microphone (Audio module) or any sound into IN, press New: it records "
				"into the selected slot (up to 8 s), New again stops. Accent = hear the input. "
				"Lower row = 8 slots; Delete + slot clears, Duplicate + slot copies, Undo restores.",
				"Top 4 rows = the slices of the sound, cut on its transients (a voice: one word or syllable "
				"per pad; a loop: one hit per pad), bright = loud, white = playhead. Tap a pad = play that "
				"slice, hold to keep going, Shift + tap = end of the region. Scene 1 = latch, scene 2 = "
				"quantize hits to 1/16. Right-click a slot to switch to 32 equal parts or to export the "
				"slices as WAVs (a kit for Drums).",
				"Rows 3-2 = 16 pitches of the mood (cyan = root). Row 1 = grain size, from whole playback "
				"to 8 ms grains (time-stretch: pitch and speed are independent).",
				"Bottom row = deformations, each a toggle: Reverse, Stutter (scenes 3-8 = rate), Freeze, "
				"Crush, Ring, Comb, Wow, Half. The strip sets how deep they go.",
				"Encoders: Start, Length, Pitch, Grain, Density, Spray, Tone, Space. Right-click to import "
				"or export a slot as WAV; sounds are saved with the patch.",
			},
			{
				// (CERNES) the sound out and in on the first line, then how it is played and its CV
				{"OUT", {
					{Grain::LEFT_OUTPUT, "L", JackKind::Audio}, {Grain::RIGHT_OUTPUT, "R", JackKind::Audio},
				}},
				{"RECORD IN", {
					{Grain::IN_L_INPUT, "L", JackKind::Cv, true}, {Grain::IN_R_INPUT, "R", JackKind::Cv, true},
				}},
				{"PLAY FROM CV", {
					{Grain::VOCT_INPUT, "V/OCT", JackKind::Cv, true}, {Grain::GATE_INPUT, "GATE", JackKind::Cv, true},
					{Grain::REC_INPUT, "REC", JackKind::Cv, true},
				}},
				{"CV OUT", {
					{Grain::POS_OUTPUT, "POS"}, {Grain::GATE_OUTPUT, "GATE"}, {Grain::ENV_OUTPUT, "IN ENV"},
				}},
			}, cernes::kIdGrain, "slot 1  2.4s  whole"}) {}

	void step() override {
		InstrumentPanel::step();
		if (auto* m = dynamic_cast<Grain*>(module))
			m->collectTrash();
	}

	void appendContextMenu(Menu* menu) override {
		InstrumentPanel::appendContextMenu(menu);
		auto* m = dynamic_cast<Grain*>(module);
		if (!m)
			return;
		m->guest_.menu(menu, "Record its sound when IN L/R are empty");
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Samples (saved with the patch)"));
		for (int i = 0; i < kSlots; i++) {
			std::string name = string::f("Slot %d", i + 1);
			const Sample& s = m->slots_[i];
			std::string right = s.empty() ? "empty" : string::f("%.1f s", s.seconds());
			menu->addChild(createSubmenuItem(name, right, [m, i](Menu* sub) {
				sub->addChild(createMenuItem("Import WAV...", "", [m, i]() {
					osdialog_filters* filters = osdialog_filters_parse("WAV:wav");
					char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
					osdialog_filters_free(filters);
					if (!path)
						return;
					if (!m->loadInto(i, path))
						osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, "Could not read this WAV (PCM 8/16/24/32 or float, mono or stereo).");
					std::free(path);
				}));
				sub->addChild(createMenuItem("Export WAV...", "", [m, i]() {
					osdialog_filters* filters = osdialog_filters_parse("WAV:wav");
					char* path = osdialog_file(OSDIALOG_SAVE, nullptr, string::f("grain-slot%d.wav", i + 1).c_str(), filters);
					osdialog_filters_free(filters);
					if (!path)
						return;
					std::string p = path;
					std::free(path);
					if (system::getExtension(p).empty())
						p += ".wav";
					m->saveSlot(i, p);
				}, m->slots_[i].empty() || m->recording_ == i));
				sub->addChild(createBoolMenuItem("Auto-slice on transients (voices, loops)", "",
					[m, i]() { return m->slots_[i].autoSlice; },
					[m, i](bool on) { m->setAutoSlice(i, on); }));
				sub->addChild(createMenuItem("Export the slices as WAVs (a kit)...", "", [m, i]() {
					char* dir = osdialog_file(OSDIALOG_OPEN_DIR, nullptr, nullptr, nullptr);
					if (!dir)
						return;
					int n = m->exportSlices(i, dir);
					std::free(dir);
					if (n <= 0)
						osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, "Nothing exported (empty slot, or it is being recorded).");
				}, m->slots_[i].empty() || m->recording_ == i));
				sub->addChild(createMenuItem("Clear", "", [m, i]() { m->clearSlot(i); }, m->slots_[i].empty()));
			}));
		}
	}
};

Model* modelGrain = createModel<Grain, GrainWidget>("Grain");
