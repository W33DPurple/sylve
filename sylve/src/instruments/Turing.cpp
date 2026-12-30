// Turing — a Turing machine: a looping shift register of random bits that
// slowly mutates. Chance = 0 locks the loop, chance = 1 is pure random.
// No sound: V/oct (quantized to the mood), gate, velocity, 8 pulse outputs
// and the raw CV.
//
// Pads: rows 6-7 = the 16 bits (tap to flip). Rows 0-5, columns 0-3 = the
// Chance fader (tap a row), columns 4-7 = the Range fader (octaves).
// Scene buttons = loop length. Lower row = 8 saved loops (tap = recall,
// hold 1 s = save). New = randomize, Delete = clear, Undo = last loop.
//
// (2026-12-10, random gates) Three inputs, as on a Eurorack Turing Machine:
// CHANCE (CV added to the Chance setting, 10 V = +100 %, kept in 0..100 %),
// CLOCK (patched: the loop steps on its rising edges instead of Core's
// clock), RESET (the loop back to its first step, at the next step).
//
// (lot1512 liste) Shift + scene 1-7 = loops of 7, 9, 10, 11, 13, 14, 15 (the
// encoder walks every length 2..16): polymeters. The guest's pace, apart from
// the melody: Shift + encoder 5 = MOD Hold (a value every 1..32 steps), Shift +
// encoder 8 = MOD Slew (0..2 s glide); the menu has both. Absent in a patch of
// before: each step, no glide, as before.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/InstrumentPanel.hpp"
#include "../facades/ParamSheet.hpp"  // (app) its page
#include "../core/cernes/GuestGeom.hpp"  // (CERNES) its width, its identity
#include "GuestSide.hpp"  // (réanalyse 4) guest of the machine next door
#include "HomeGrammar.hpp"
#include "RandomGates.hpp"
#include "Voice.hpp"

#include <cstdio>

using namespace push;

namespace {

constexpr int kBits = 16;
constexpr int kSlots = 8;
constexpr int kLengths[8] = {2, 3, 4, 5, 6, 8, 12, 16};
constexpr int kLengthsShift[8] = {7, 9, 10, 11, 13, 14, 15, 0};  // (lot1512 liste) Shift + scene; 8: none
constexpr int kDivTicks[4] = {6, 12, 3, 24};
constexpr const char* kDivNames[4] = {"1/16", "1/8", "1/32", "1/4"};
constexpr const char* kEncoderLabels[8] = {"Chance", "Length", "Range", "Octave", "Div", "Gate", "Slew", "Transp"};

}  // namespace

struct Turing : Instrument
#ifdef PUSHRACK_APP
	, appcore::Small
#endif
{
	enum ParamId { CHANCE_PARAM, LENGTH_PARAM, RANGE_PARAM, OCTAVE_PARAM, DIV_PARAM, GATE_PARAM, SLEW_PARAM, TRANSP_PARAM, NUM_PARAMS };
	enum InputId { CHANCE_INPUT, CLOCK_INPUT, RESET_INPUT, NUM_INPUTS };  // (2026-12-10) after nothing: old cables stay
	enum OutputId { VOCT_OUTPUT, GATE_OUTPUT, VEL_OUTPUT, CV_OUTPUT, POLY_PULSE_OUTPUT, STEP_OUTPUT, VOCT2_OUTPUT, GATE2_OUTPUT, NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };

	uint16_t reg_ = 0xB5A3;
	uint16_t undo_ = 0;
	bool hasUndo_ = false;
	uint16_t slots_[kSlots] = {};
	bool slotUsed_[kSlots] = {};
	voice::Rng rng_;
	float energy_ = 0.5f;
	double padDownTime_[kSlots] = {};
	double now_ = 0.0;
	int64_t frame_ = 0;
	float gateLeft_ = 0.f;
	float targetVolts_ = 0.f, volts_ = 0.f;
	float volts2_ = 0.f;
	float gate2Left_ = 0.f;
	float vel_ = 0.f;
	float rawCv_ = 0.f;
	uint16_t pulses_ = 0;
	float pulseLeft_ = 0.f;
	dsp::PulseGenerator step_;
	int flashSlot_ = -1;
	double flashUntil_ = 0.0;
	// (réanalyse 4) Guest of the machine next door (core/Guests.hpp): its four
	// MOD jacks with no cable get 1 = the raw CV, 2 = the high byte, 3 = the
	// velocity (each +/-5 V), 4 = the gate (0 / +5 V) (core/GuestFeed.hpp).
	float rawCv2_ = 0.f;
	GuestSide guest_;
#ifdef PUSHRACK_APP
	int guestMode(int, int set) override { return guest_.noteMode(set); }
#endif
	bool stepped_ = false;  // no step yet: the feed gives 0 V (not -5 V)
	// (2026-12-10, random gates) CLOCK and RESET (core-free: RandomGates.hpp).
	randomgates::Edge clockEdge_, resetEdge_;
	randomgates::LoopClock loop_;
	randomgates::ClockPeriod period_;
	// (lot1512 liste) The guest's pace (RandomGates.hpp GuestPace): MOD 1-3 held and glided.
	randomgates::GuestPace pace_;
	void paceTurn(bool hold, int delta) {
		if (hold) {
			pace_.hold = randomgates::clampGuestHold(pace_.hold + (delta > 0 ? 1 : -1));
			flash("MOD HOLD: a value every %d steps", randomgates::kGuestHold[pace_.hold]);
		}
		else {
			pace_.slew = randomgates::clampGuestSlew(pace_.slew + 0.02f * delta);
			flash("MOD SLEW: %d ms", static_cast<int>(std::lround(pace_.slew * 1000.f)));
		}
	}

	Turing() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(CHANCE_PARAM, 0.f, 1.f, 0.15f, "Chance of change", "%", 0.f, 100.f);
		// (lot1512 liste) 8-14 after the eight of before (their indices stay): 7, 9, 10, 11, 13, 14, 15
		configSwitch(LENGTH_PARAM, 0.f, randomgates::kLoopLengths - 1.f, 7.f, "Loop length",
		             {"2", "3", "4", "5", "6", "8", "12", "16", "7", "9", "10", "11", "13", "14", "15"});
		configParam(RANGE_PARAM, 1.f, 6.f, 2.f, "Range", " oct");
		configParam(OCTAVE_PARAM, -3.f, 3.f, 0.f, "Octave");
		configSwitch(DIV_PARAM, 0.f, 3.f, 0.f, "Clock division", {"1/16", "1/8", "1/32", "1/4"});
		configParam(GATE_PARAM, 0.05f, 1.f, 0.5f, "Gate length", "%", 0.f, 100.f);
		configParam(SLEW_PARAM, 0.f, 0.5f, 0.f, "Slew", " s");
		configParam(TRANSP_PARAM, -7.f, 7.f, 0.f, "Transpose (degrees)");
		for (int p : {RANGE_PARAM, OCTAVE_PARAM, TRANSP_PARAM})
			paramQuantities[p]->snapEnabled = true;
		configOutput(VOCT_OUTPUT, "V/oct (quantized to the mood)");
		configOutput(GATE_OUTPUT, "Gate");
		configOutput(VEL_OUTPUT, "Velocity");
		configOutput(CV_OUTPUT, "Raw CV (0..10 V)");
		configOutput(POLY_PULSE_OUTPUT, "Pulses (8 ch, one per bit)");
		configOutput(STEP_OUTPUT, "Step trigger");
		configOutput(VOCT2_OUTPUT, "V/oct 2 (high byte)");
		configOutput(GATE2_OUTPUT, "Gate 2 (bit 8)");
		configInput(CHANCE_INPUT, "Chance CV (added to the Chance setting: 10 V = +100 %, -10 V = -100 %, kept in 0..100 %)");
		configInput(CLOCK_INPUT, "Clock (patched: the loop steps on its rising edges, Div and Core's clock ignored)");
		configInput(RESET_INPUT, "Reset (rising edge: back to the loop's first step at the next step)");
		rng_.seed(1968);
#ifdef PUSHRACK_APP
		openSeq();
#endif
	}

	const char* pushName() const override { return "TURING"; }
	// Step 2c, the common grammar.
	const char* undoWhat_ = "";
	uint32_t undoSerial_ = 0;
	uint16_t slotUndo_ = 0;  // the memory a long press replaced
	int slotKept_ = -1;
	bool slotNewest_ = false, slotUndone_ = false;
	bool slotUndoUsed_ = true;  // that memory held a loop
	int lastSlot_ = -1;      // the memory the loop came from
	/// Before the loop is replaced: Undo brings it back.
	void keepReg(const char* what) {
		undo_ = reg_;
		hasUndo_ = true;
		undoWhat_ = what;
		slotNewest_ = false;
		undoSerial_++;
	}
	void recall(int s) {
		keepReg("loop recalled");
		reg_ = slots_[s];
		lastSlot_ = s;
		loop_.anchorAt(reg_);
	}
	/// The loop into memory `s`.
	void keepSlot(int s) {
		if (slotUsed_[s] && slots_[s] != reg_)  // a memory is replaced: Undo brings it back
			keepMemory(s);
		lastSlot_ = s;
		slots_[s] = reg_;
		slotUsed_[s] = true;
		flashSlot_ = s;
		flashUntil_ = now_ + 0.6;
	}
	void keepMemory(int s) {
		slotUndo_ = slots_[s];
		slotUndoUsed_ = slotUsed_[s];
		slotKept_ = s;
		slotNewest_ = true;
		slotUndone_ = false;
		undoSerial_++;
	}
	void newLoop() {
		keepReg("random loop");
		reg_ = static_cast<uint16_t>(rng_.next() & 0xFFFF);
		lastSlot_ = -1;
		loop_.anchorAt(reg_);
	}
	void clearLoop() {
		keepReg("loop cleared");
		reg_ = 0;
		lastSlot_ = -1;
		loop_.anchorAt(reg_);
	}
	void undoPress() {
		if (slotKept_ >= 0 && slotNewest_) {
			// A memory a long press replaced: it comes back (again: redo).
			uint16_t t = slots_[slotKept_];
			slots_[slotKept_] = slotUndo_;
			slotUndo_ = t;
			std::swap(slotUsed_[slotKept_], slotUndoUsed_);
			slotUndone_ = !slotUndone_;
			flash("%s: loop %d overwritten", slotUndone_ ? "UNDO" : "REDO", slotKept_ + 1);
		}
		else
			loopBefore();
	}
	void loopBefore() {
		if (!hasUndo_)
			return;
		flash("UNDO: %s", undoWhat_);
		uint16_t t = reg_;
		reg_ = undo_;
		undo_ = t;
		loop_.anchorAt(reg_);
	}
	uint32_t undoStamp() const override { return undoSerial_; }
	// Automation: the eight encoders are Rack params.
	int autoTarget(int encoder) const override { return encoder >= 0 && encoder < NUM_PARAMS ? encoder : -1; }
	// Record stays dark: with Chance at 0 the loop is fixed already, and a long
	// press on the lower row keeps it.
	// The Session page: the eight memories are the patterns (recalled at once).
	int patternCount() const override { return kSlots < 8 ? kSlots : 8; }
	int currentPattern() const override { return lastSlot_; }
	uint32_t usedPatterns() const override {
		uint32_t mask = 0;
		for (int s = 0; s < kSlots && s < 8; s++)
			mask |= slotUsed_[s] ? 1u << s : 0u;
		return mask;
	}
	void selectPattern(int p) override {
		if (p >= 0 && p < kSlots && slotUsed_[p] && p != lastSlot_)
			recall(p);
	}
	void legend(core::Legend& l, bool shiftLayer) const override {
		homelegend::turingLoops(l, shiftLayer, usedPatterns(), lastSlot_, kLengths, kLengthsShift, length());
	}
	PushColor pushColor() const override { return PushColor::Magenta; }
	ButtonColor slotColor() const override { return ButtonColor::Red; }

	int lengthIndex() const { return randomgates::clampLoopIndex(std::lround(params[LENGTH_PARAM].value)); }
	int length() const { return randomgates::loopLength(lengthIndex()); }
	/// The chance a step plays with: the setting, plus the CHANCE CV when patched.
	float chanceNow() {
		float knob = params[CHANCE_PARAM].getValue();
		return inputs[CHANCE_INPUT].isConnected() ? randomgates::addCv(knob, inputs[CHANCE_INPUT].getVoltage()) : knob;
	}
	bool externalClock() { return inputs[CLOCK_INPUT].isConnected(); }

	void advance(float stepSeconds) {
		int len = length();
		// (2026-12-10) A reset waiting: the loop's first step again.
		reg_ = loop_.beforeStep(reg_, len);
		// The bit leaving the loop comes back in, maybe flipped.
		bool bit = (reg_ >> (len - 1)) & 1;
		float chance = chanceNow();
		bool flip;
		if (chance >= 0.999f)
			flip = rng_.chance(0.5f) != bit;
		else
			flip = rng_.chance(chance * (0.5f + energy_));
		reg_ = randomgates::shift(reg_, len, flip);
		loop_.afterStep(len);
		// Note from the low 8 bits.
		int value = reg_ & 0xFF;
		int range = static_cast<int>(std::lround(params[RANGE_PARAM].getValue()));
		int degrees = range * scale().size;
		int degree = value * degrees / 256 + static_cast<int>(std::lround(params[TRANSP_PARAM].getValue()));
		int pitch = theory::degreePitch(scale(), root(), degree, static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())));
		targetVolts_ = voice::semitoneToVolts(pitch);
		rawCv_ = value / 255.f * 10.f;
		vel_ = 0.3f + 0.7f * (((reg_ >> 8) & 0x0F) / 15.f);
		if (reg_ & 1) {
			gateLeft_ = std::max(0.003f, stepSeconds * params[GATE_PARAM].getValue());
		}
		// Second voice from the high byte: a related but different line.
		int value2 = (reg_ >> 8) & 0xFF;
		rawCv2_ = value2 / 255.f * 10.f;
		stepped_ = true;
		int degree2 = value2 * degrees / 256 + static_cast<int>(std::lround(params[TRANSP_PARAM].getValue()));
		volts2_ = voice::semitoneToVolts(theory::degreePitch(scale(), root(), degree2, static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())) + 1));
		if ((reg_ >> 8) & 1)
			gate2Left_ = std::max(0.003f, stepSeconds * params[GATE_PARAM].getValue());
		pulses_ = static_cast<uint16_t>(reg_ & 0xFF);
		pulseLeft_ = std::max(0.003f, stepSeconds * 0.5f);
		step_.trigger(1e-3f);
		const float paceIn[randomgates::GuestPace::kHeld] = {rawCv_, rawCv2_, vel_};  // (lot1512 liste)
		pace_.step(paceIn);
	}

	void onPushEvent(const PushEvent& e) override {
		switch (e.type) {
			case PushEvent::Type::PadDown:
				if (e.row >= 6) {
					int bit = (7 - e.row) * 8 + e.col;
					reg_ ^= static_cast<uint16_t>(1u << bit);
				}
				else if (e.col < 4)
					params[CHANCE_PARAM].setValue(e.row / 5.f);
				else
					params[RANGE_PARAM].setValue(static_cast<float>(e.row + 1));
				break;
			case PushEvent::Type::SceneButton:
				if (e.down && shiftHeld()) {  // (lot1512 liste) Shift + scene 1-7: 7, 9, 10, 11, 13, 14, 15
					if (e.index < randomgates::kLoopLengths - randomgates::kLoopButtons) {
						params[LENGTH_PARAM].setValue(static_cast<float>(randomgates::kLoopButtons + e.index));
						flash("LOOP %d STEPS", length());
					}
				}
				else if (e.down)
					params[LENGTH_PARAM].setValue(static_cast<float>(e.index));
				break;
			case PushEvent::Type::LowerButton:
				if (e.down)
					padDownTime_[e.index] = now_;
				else {
					// Short press = recall (a long hold already saved and cleared the timer).
					bool shortPress = padDownTime_[e.index] > 0.0;
					padDownTime_[e.index] = 0.0;
					if (shortPress && slotUsed_[e.index]) {
						recall(e.index);
					}
				}
				break;
			case PushEvent::Type::Encoder: {
				int idx = static_cast<int>(e.encoder);
				if (idx >= NUM_PARAMS)
					break;
				// (lot1512 liste) Shift + encoder 5 / 8: the guest's pace (MOD Hold, MOD Slew)
				if (shiftHeld() && (idx == DIV_PARAM || idx == TRANSP_PARAM)) {
					paceTurn(idx == DIV_PARAM, e.delta);
					break;
				}
				// (lot1512 liste) Length walks every length 2..16 (its index is not in their order)
				if (idx == LENGTH_PARAM) {
					params[LENGTH_PARAM].setValue(static_cast<float>(randomgates::loopIndexStep(lengthIndex(), e.delta)));
					break;
				}
				ParamQuantity* q = paramQuantities[idx];
				bool stepwise = q->snapEnabled || idx == LENGTH_PARAM || idx == DIV_PARAM;
				float step = stepwise ? (e.delta > 0 ? 1.f : -1.f)
				                      : (q->maxValue - q->minValue) * 0.02f * e.delta * (shiftHeld() ? 0.1f : 1.f);
				params[idx].setValue(math::clamp(params[idx].getValue() + step, q->minValue, q->maxValue));
				break;
			}
			case PushEvent::Type::Button:
				if (!e.down)
					break;
				if (e.button == push::Button::New)
					newLoop();
				else if (e.button == push::Button::Delete)
					clearLoop();
				else if (e.button == push::Button::Undo)
					undoPress();
				break;
			case PushEvent::Type::Strip:
				energy_ = e.strip;
				break;
			default:
				break;
		}
	}

	void onTick(int64_t tick) override {
		if (externalClock())
			return;  // (2026-12-10) CLOCK patched: its edges step the loop
#ifdef PUSHRACK_APP
		if (!seqOn)
			return;
#endif
		int div = kDivTicks[static_cast<int>(std::lround(params[DIV_PARAM].getValue()))];
		if (tick % div != 0)
			return;
		float bpm = std::max(transport().bpm.load(std::memory_order_relaxed), 20.f);
		advance(div / static_cast<float>(core::kPPQN) * 60.f / bpm);
	}

#ifdef PUSHRACK_APP
	// (app) What its page sets and shows (core/AppSmall.hpp): its loop, its eight memories.
	enum Own { OW_ENERGY, OW_HOLD, OW_MSLEW, OW_SEEN };
	enum PageAsk { PG_NEW, PG_CLEAR, PG_TURN, PG_BEFORE, PG_BEAD, PG_KEEP, PG_COPY };  // `b` of PG_BEAD: the bit
	static constexpr const char* kHoldWords[randomgates::kGuestHolds] = {"1 step", "2 steps", "4 steps", "8 steps", "16 steps", "32 steps"};
	std::atomic<uint32_t> loopSaid{0};                // the register, then its place in the loop (5 bits), 1 there is one before, 1 it plays
	std::atomic<int32_t> slotSaid[kSlots] = {};       // each memory, + 1; 0: empty
	std::atomic<int> lastSaid{-1};
	const appcore::SmallParam* smallParams(int& n) const override {
		static const appcore::SmallParam k[] = {
			{"CHANCE", CHANCE_PARAM, 1, "%.0f%%", 100.f},
			{"LENGTH", LENGTH_PARAM},
			{"RANGE", RANGE_PARAM, 1, "%.0f oct"},
			{"OCTAVE", OCTAVE_PARAM, 1, "%+.0f"},
			{"DIV", DIV_PARAM},
			{"GATE", GATE_PARAM, 1, "%.0f%%", 100.f},
			{"SLEW", SLEW_PARAM, 1, "%.0f ms", 1000.f},
			{"TRANSP", TRANSP_PARAM, 1, "%+.0f notes"},
		};
		return appcore::allOf(k, n);
	}
	const appcore::SmallOwn* smallOwns(int& n) const override {  // in the order of Own
		static const appcore::SmallOwn k[] = {
			{"ENERGY", "Energy", 0.f, 1.f, 0.5f},
			{"MODHOLD", "A new value every", 0.f, 5.f, 0.f, kHoldWords},
			{"MODSLEW", "Curve slew", 0.f, 2.f, 0.f, nullptr, "%.2f s", 1.f},
			{"SEEN", "Seen", 0.f, 1048575.f, 0.f, nullptr, "%.0f", 1.f, 1, true},
		};
		return appcore::allOf(k, n);
	}
	uint32_t loopNow() const {
		return reg_ | static_cast<uint32_t>(loop_.pos & 31) << 16 | (hasUndo_ ? 1u << 21 : 0u) | (stepped_ && seqOn && running() ? 1u << 22 : 0u);
	}
	float ownGet(int n, int) const override {
		switch (n) {
			case OW_ENERGY: return energy_;
			case OW_HOLD: return static_cast<float>(randomgates::clampGuestHold(pace_.hold));
			case OW_MSLEW: return pace_.slew;
			case OW_SEEN: {  // changes with the loop, its place and the memories: the page reads them again
				uint32_t h = loopNow() * 2654435761u ^ static_cast<uint32_t>(lastSlot_ + 1);
				for (int s = 0; s < kSlots; s++)
					h = (h ^ (slotUsed_[s] ? slots_[s] + 1u : 0u)) * 16777619u;
				return static_cast<float>((h ^ (h >> 20)) & 0xFFFFF);
			}
			default: return 0.f;
		}
	}
	void ownSet(int n, int, float v) override {
		switch (n) {
			case OW_ENERGY: energy_ = v; break;
			case OW_HOLD: pace_.hold = randomgates::clampGuestHold(static_cast<int>(v)); break;
			case OW_MSLEW: pace_.slew = randomgates::clampGuestSlew(v); break;
			default: break;
		}
	}
	void rackCopySceneFrom(int from, int to) override { editor.act(PG_COPY, from * kSlots + to); }  // (window) a memory pasted on another
	void smallAsk(const core::EditAsk& a) override {
		if (a.op == core::EA_SCENE && a.b >= 0 && a.b < kSlots) {  // a memory
			if (a.a == core::SC_GO || a.a == core::SC_NOW) {
				if (slotUsed_[a.b])
					recall(a.b);
			}
			else if (a.a == core::SC_CLEAR) {
				if (slotUsed_[a.b])
					keepMemory(a.b);
				slotUsed_[a.b] = false;
				if (lastSlot_ == a.b)
					lastSlot_ = -1;
			}
			else if (a.a != core::SC_CHAIN)
				keepSlot(a.b);
			return;
		}
		if (a.op != core::EA_ACTION)
			return;
		switch (a.a) {
			case PG_NEW: newLoop(); break;
			case PG_CLEAR: clearLoop(); break;
			case PG_BEFORE: loopBefore(); break;
			case PG_TURN:
				keepReg("beads turned");
				reg_ = static_cast<uint16_t>(reg_ ^ 0xFFFF);
				loop_.anchor = static_cast<uint16_t>(loop_.anchor ^ 0xFFFF);
				break;
			case PG_BEAD:
				if (a.b >= 0 && a.b < kBits) {  // as its pad
					keepReg("bead");
					reg_ = static_cast<uint16_t>(reg_ ^ (1u << a.b));
				}
				break;
			case PG_COPY: {
				const int from = a.b / kSlots, to = a.b % kSlots;
				if (a.b < 0 || from >= kSlots || from == to || !slotUsed_[from])
					break;
				keepMemory(to);
				slots_[to] = slots_[from], slotUsed_[to] = true;
				break;
			}
			case PG_KEEP:
				for (int s = 0; s < kSlots; s++)
					if (!slotUsed_[s]) {
						keepSlot(s);
						break;
					}
				break;
			default: break;
		}
	}
	void smallShow() override {
		loopSaid.store(loopNow(), std::memory_order_relaxed);
		lastSaid.store(lastSlot_, std::memory_order_relaxed);
		for (int s = 0; s < kSlots; s++)
			slotSaid[s].store(slotUsed_[s] ? slots_[s] + 1 : 0, std::memory_order_relaxed);
	}
#endif

	void processAudio(const ProcessArgs& args) override {
#ifdef PUSHRACK_APP
		smallTick();
#endif
		frame_++;
		now_ = frame_ * static_cast<double>(args.sampleTime);
		// (2026-12-10) RESET first (a reset and a clock on the same edge: the
		// first step), then CLOCK.
		if (resetEdge_.process(inputs[RESET_INPUT].getVoltage()))
			loop_.resetPending = true;
		period_.advance(args.sampleTime);
		if (externalClock()) {
			if (clockEdge_.process(inputs[CLOCK_INPUT].getVoltage())) {
				period_.edge();
				float bpm = std::max(transport().bpm.load(std::memory_order_relaxed), 20.f);
#ifdef PUSHRACK_APP
				if (seqOn)
#endif
					advance(period_.seconds(15.f / bpm));  // before two edges: a 16th of Core's tempo
			}
		}
		else
			clockEdge_.high = false;
		for (int s = 0; s < kSlots; s++)
			if (padDownTime_[s] > 0.0 && now_ - padDownTime_[s] > 1.0) {
				keepSlot(s);
				padDownTime_[s] = 0.0;
			}
		if (now_ > flashUntil_)
			flashSlot_ = -1;
		float slew = params[SLEW_PARAM].getValue();
		if (slew > 0.f)
			volts_ += (targetVolts_ - volts_) * std::min(1.f, args.sampleTime / slew);
		else
			volts_ = targetVolts_;
		bool gate = gateLeft_ > 0.f;
		if (gate)
			gateLeft_ -= args.sampleTime;
		bool gate2 = gate2Left_ > 0.f;
		if (gate2)
			gate2Left_ -= args.sampleTime;
		outputs[VOCT2_OUTPUT].setVoltage(volts2_);
		outputs[GATE2_OUTPUT].setVoltage(gate2 ? 10.f : 0.f);
		bool pulse = pulseLeft_ > 0.f;
		if (pulse)
			pulseLeft_ -= args.sampleTime;
		outputs[VOCT_OUTPUT].setVoltage(volts_);
		outputs[GATE_OUTPUT].setVoltage(gate ? 10.f : 0.f);
		outputs[VEL_OUTPUT].setVoltage(vel_ * 10.f);
		outputs[CV_OUTPUT].setVoltage(rawCv_);
		outputs[POLY_PULSE_OUTPUT].setChannels(8);
		for (int b = 0; b < 8; b++)
			outputs[POLY_PULSE_OUTPUT].setVoltage(pulse && ((pulses_ >> b) & 1) ? 10.f : 0.f, b);
		outputs[STEP_OUTPUT].setVoltage(step_.process(args.sampleTime) ? 10.f : 0.f);
		feedHost(gate, args.sampleTime);
		core::NoteFrame note;
		note.channels = 1;
		note.pitch[0] = volts_;
		note.gate[0] = gate ? 10.f : 0.f;
		note.vel[0] = vel_;
		guest_.notes(*this, "Turing", args.frame, note, "TURING");
	}

	/// (réanalyse 4) Every sample: the machine next door, and its MOD jacks.
	void feedHost(bool gate, float dt) {
		float v[core::GuestFeed::kVolts] = {0.f, 0.f, 0.f, 0.f};
		if (stepped_) {
			float p[randomgates::GuestPace::kHeld] = {rawCv_, rawCv2_, vel_};
			if (!pace_.plain())  // (lot1512 liste) the guest's pace; plain = as before, to the bit
				pace_.tick(dt, p);
			v[0] = p[0] - 5.f;
			v[1] = p[1] - 5.f;
			v[2] = p[2] * 10.f - 5.f;
			v[3] = gate ? 5.f : 0.f;
		}
		guest_.feed(*this, "Turing", v, 0x0F, "TURING");
	}
	/// The display: who it feeds.
	const char* fedName() const { return guest_.fed(); }

	void render(core::Canvas& c) override {
		int len = length();
		for (int b = 0; b < kBits; b++) {
			int row = 7 - b / 8, col = b % 8;
			bool on = (reg_ >> b) & 1;
			bool inLoop = b < len;
			PushColor pc = !inLoop ? (on ? PushColor::MagentaDark : PushColor::Off)
			             : on ? (b == 0 ? PushColor::White : PushColor::Magenta) : PushColor::DarkGrey;
			c.setPad(row, col, pc);
		}
		int chanceRow = static_cast<int>(std::lround(params[CHANCE_PARAM].getValue() * 5.f));
		int rangeRow = static_cast<int>(std::lround(params[RANGE_PARAM].getValue())) - 1;
		for (int row = 0; row < 6; row++)
			for (int col = 0; col < 8; col++) {
				bool left = col < 4;
				int level = left ? chanceRow : rangeRow;
				PushColor hue = left ? PushColor::Pink : PushColor::Sky;
				c.setPad(row, col, row == level ? hue : row < level ? dim(hue) : PushColor::DarkGrey);
			}
		int lenIdx = lengthIndex();
		const int base = shiftHeld() ? randomgates::kLoopButtons : 0;  // (lot1512 liste) Shift: 7, 9, 10, 11, 13, 14, 15
		for (int i = 0; i < 8; i++) {
			const bool here = base + i < randomgates::kLoopLengths;
			c.setScene(i, base + i == lenIdx ? ButtonColor::Green : ButtonColor::Amber, !here ? Led::Off : base + i == lenIdx ? Led::Full : Led::Dim);
		}
		for (int i = 0; i < kSlots; i++)
			c.setLower(i, flashSlot_ == i ? ButtonColor::Green : ButtonColor::Amber,
			           flashSlot_ == i ? Led::Full : (slotUsed_[i] ? Led::Dim : Led::Off));
		c.setButton(push::Button::New, Led::Dim);
		c.setButton(push::Button::Delete, Led::Dim);
		c.setButton(push::Button::Undo, hasUndo_ || slotKept_ >= 0 ? Led::Dim : Led::Off);
		c.setButton(push::Button::Shift, shiftHeld() ? Led::Full : Led::Dim);

		char buf[24];
		c.setBlock(0, 0, "TURING");
		const bool cv = inputs[CHANCE_INPUT].isConnected();
		const int chancePct = static_cast<int>(chanceNow() * 100.f + 0.5f);
		const char* divName = externalClock() ? "EXT" : kDivNames[static_cast<int>(std::lround(params[DIV_PARAM].getValue()))];
		std::snprintf(buf, sizeof(buf), cv ? "chance %d%% cv" : "chance %d%%", cv ? chancePct : static_cast<int>(params[CHANCE_PARAM].getValue() * 100.f));
		c.setBlock(0, 1, buf);
		std::snprintf(buf, sizeof(buf), "loop %d  %s", len, divName);
		c.setBlock(0, 2, buf);
		std::snprintf(buf, sizeof(buf), "left: chance right: range");
		c.setBlock(0, 3, buf);
		for (int i = 0; i < 8; i++)
			c.setColumn(1, i, kEncoderLabels[i]);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[CHANCE_PARAM].getValue() * 100.f));
		c.setColumn(2, 0, buf);
		std::snprintf(buf, sizeof(buf), "%d", len);
		c.setColumn(2, 1, buf);
		std::snprintf(buf, sizeof(buf), "%d oct", static_cast<int>(std::lround(params[RANGE_PARAM].getValue())));
		c.setColumn(2, 2, buf);
		std::snprintf(buf, sizeof(buf), "%+d", static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())));
		c.setColumn(2, 3, buf);
		c.setColumn(2, 4, divName);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[GATE_PARAM].getValue() * 100.f));
		c.setColumn(2, 5, buf);
		std::snprintf(buf, sizeof(buf), "%dms", static_cast<int>(params[SLEW_PARAM].getValue() * 1000.f));
		c.setColumn(2, 6, buf);
		std::snprintf(buf, sizeof(buf), "%+d", static_cast<int>(std::lround(params[TRANSP_PARAM].getValue())));
		c.setColumn(2, 7, buf);
		if (shiftHeld()) {  // (lot1512 liste) the guest's pace on Shift + encoders 5 and 8
			c.setColumn(1, 4, "ModHold");
			c.setColumn(2, 4, randomgates::kGuestHoldNames[randomgates::clampGuestHold(pace_.hold)]);
			c.setColumn(1, 7, "ModSlew");
			std::snprintf(buf, sizeof(buf), "%dms", static_cast<int>(std::lround(pace_.slew * 1000.f)));
			c.setColumn(2, 7, buf);
		}
		if (const char* fed = fedName())
			setStatus("loop %d  chance %d%%  > %s MOD 1-4", len, chancePct, fed);
		else
			setStatus("loop %d  chance %d%%", len, chancePct);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "energy", json_real(energy_));
		json_object_set_new(rootJ, "reg", json_integer(reg_));
		json_t* slots = json_array();
		for (int s = 0; s < kSlots; s++)
			json_array_append_new(slots, slotUsed_[s] ? json_integer(slots_[s]) : json_null());
		json_object_set_new(rootJ, "slots", slots);
		guest_.toJson(rootJ);
		if (!pace_.plain()) {  // (lot1512 liste) absent = each step, no glide
			json_object_set_new(rootJ, "guestHold", json_integer(pace_.hold));
			json_object_set_new(rootJ, "guestSlew", json_real(pace_.slew));
		}
#ifdef PUSHRACK_APP
		if (!seqOn)
			json_object_set_new(rootJ, "seqOff", json_true());
#endif
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
#ifdef PUSHRACK_APP
		seqOn = !json_is_true(json_object_get(rootJ, "seqOff"));
#endif
		if (json_t* v = json_object_get(rootJ, "energy"))
			energy_ = math::clamp(static_cast<float>(json_real_value(v)), 0.f, 1.f);
		if (json_t* v = json_object_get(rootJ, "reg"))
			reg_ = static_cast<uint16_t>(json_integer_value(v) & 0xFFFF);
		guest_.fromJson(rootJ);  // absent (old patch): on
		json_t* gh = json_object_get(rootJ, "guestHold");  // (lot1512 liste) absent: each step, no glide
		json_t* gs = json_object_get(rootJ, "guestSlew");
		pace_.hold = gh ? randomgates::clampGuestHold(json_integer_value(gh)) : 0;
		pace_.slew = gs ? randomgates::clampGuestSlew(static_cast<float>(json_number_value(gs))) : 0.f;
		json_t* slots = json_object_get(rootJ, "slots");
		if (slots)
			for (int s = 0; s < kSlots && s < static_cast<int>(json_array_size(slots)); s++) {
				json_t* v = json_array_get(slots, s);
				slotUsed_[s] = v && json_is_integer(v);
				if (slotUsed_[s])
					slots_[s] = static_cast<uint16_t>(json_integer_value(v) & 0xFFFF);
			}
	}
};

struct TuringWidget : SmallPanel {
	TuringWidget(Turing* module)
		: SmallPanel(module, cernes::guestGeom::kHpTuring, PanelSpec{
			"TURING", 0xFF00FF,
			"Random bits that mutate · 2 voices",
			false,
			"V/OCT + GATE → a voice · PULSE ×8 → drums, envelopes",
			{
				"A loop of random bits. Left half of the lower pads = Chance (bottom = locked loop, "
				"top = pure random), right half = Range in octaves.",
				"Top two rows = the 16 bits, tap to flip. Scene buttons = loop length (Shift: 7, 9, 10, "
				"11, 13, 14, 15), lower row = 8 saved loops.",
				"Encoders: Chance, Length, Range, Octave, Div, Gate, Slew, Transpose. "
				"Voice 2 reads the high byte, one octave up: two related lines from one machine. "
				"Shift + encoder 5 / 8 = the guest's MOD Hold / Slew.",
				"IN: CHANCE adds its CV to Chance (10 V = +100 %), CLOCK steps the loop on its edges "
				"(instead of Core), RESET = the loop's first step at the next step.",
			},
			{
				{"IN", {
					{Turing::CHANCE_INPUT, "CHANCE", JackKind::Cv, true}, {Turing::CLOCK_INPUT, "CLOCK", JackKind::Cv, true},
					{Turing::RESET_INPUT, "RESET", JackKind::Cv, true},
				}},
				{"VOICE 1", {
					{Turing::VOCT_OUTPUT, "V/OCT"}, {Turing::GATE_OUTPUT, "GATE"},
					{Turing::VEL_OUTPUT, "VEL"}, {Turing::CV_OUTPUT, "RAW CV"},
				}},
				{"PULSES", {
					{Turing::POLY_PULSE_OUTPUT, "×8 BITS", JackKind::Poly}, {Turing::STEP_OUTPUT, "STEP"},
				}},
				{"VOICE 2", {
					{Turing::VOCT2_OUTPUT, "V/OCT"}, {Turing::GATE2_OUTPUT, "GATE"},
				}},
			}, cernes::kIdTuring, "loop 16  chance 12%"}) {}

	void appendContextMenu(Menu* menu) override {
		InstrumentPanel::appendContextMenu(menu);
		auto* m = dynamic_cast<Turing*>(module);
		if (!m)
			return;
		m->guest_.menu(menu, "Play its notes", false);
		m->guest_.menu(menu, "Feed its MOD 1-4 (raw CV, byte 2, velocity, gate)");
		// (lot1512 liste) the guest's pace (Shift + encoders 5 / 8 on the Push)
		menu->addChild(createIndexSubmenuItem("MOD hold (a value every n steps)",
			{"1 step", "2 steps", "4 steps", "8 steps", "16 steps", "32 steps"},
			[m]() { return static_cast<size_t>(m->pace_.hold); },
			[m](size_t i) { m->pace_.hold = randomgates::clampGuestHold(static_cast<long long>(i)); }));
		menu->addChild(createIndexSubmenuItem("MOD slew (glide)", {"off", "50 ms", "200 ms", "500 ms", "1 s", "2 s"},
			[m]() {
				static const float k[6] = {0.f, 0.05f, 0.2f, 0.5f, 1.f, 2.f};
				size_t best = 0;
				for (size_t i = 1; i < 6; i++)
					if (std::fabs(k[i] - m->pace_.slew) < std::fabs(k[best] - m->pace_.slew))
						best = i;
				return best;
			},
			[m](size_t i) {
				static const float k[6] = {0.f, 0.05f, 0.2f, 0.5f, 1.f, 2.f};
				m->pace_.slew = k[i < 6 ? i : 0];
			}));
	}
#ifdef PUSHRACK_APP
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		(void) word;
		auto* m = dynamic_cast<Turing*>(module);
		if (!m)
			return false;
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		const int ask = is("new") ? Turing::PG_NEW : is("clear") ? Turing::PG_CLEAR : is("turn") ? Turing::PG_TURN : is("before") ? Turing::PG_BEFORE : is("bead") ? Turing::PG_BEAD : -1;
		if (ask >= 0)
			return smallDo(ask, n);
		if (is("keep")) {
			for (const auto& s : m->slotSaid)
				if (!s.load(std::memory_order_relaxed))
					return said = "Kept", smallDo(Turing::PG_KEEP);
			return said = "The eight places are full", false;
		}
		if (is("loop")) {  // "register,place,one before,it plays,the memory it came from,the eight memories" (-1: empty)
			const uint32_t l = m->loopSaid.load(std::memory_order_relaxed);
			said = string::f("%d,%d,%d,%d,%d", static_cast<int>(l & 0xFFFF), static_cast<int>((l >> 16) & 31), static_cast<int>((l >> 21) & 1), static_cast<int>((l >> 22) & 1), m->lastSaid.load(std::memory_order_relaxed));
			for (const auto& s : m->slotSaid)
				said += "," + std::to_string(s.load(std::memory_order_relaxed) - 1);
			return true;
		}
		return false;
	}
#endif
};

Model* modelTuring = createModel<Turing, TuringWidget>("Turing");
