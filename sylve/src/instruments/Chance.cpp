// Chance — humanises any gates: 8 channels of probability, ratchets and
// delay, played from the pads. No sound. Put it between a sequencer and a
// voice (or after Steps / Life / Euclid) to make patterns breathe.
//
// Pads: row = channel, column = probability (0 = never .. 7 = always).
// Shift + pad: column = ratchets (1..4 repeats within the step).
// Lower row = mute per channel. Scene buttons = global density presets.
// Encoders = probability per channel; Shift + encoder = ratchets.
// Strip = Energy = global density. A polyphonic cable into input 1 feeds
// all 8 channels.
//
// (2026-12-10, random gates) A channel with no cable (neither its jack nor
// IN 1's polyphonic cable) makes its own gates on Core's clock, at its
// division (OFF, 1/32, 1/16T, 1/16, 1/8T, 1/8, 1/4, 1/2, 1 bar), with its
// probability, ratchets, the delay and the gate length (a fraction of its
// division). Repeat held + pad: row = channel, column = division (the lit
// one again = OFF); Repeat held + encoder n = division of channel n. A
// channel with a cable plays it exactly as before. DENSITY (CV, 10 V =
// +100 %) is added to every probability. A patch of before: all OFF.
// (lot1512 liste) Delete resets the divisions too (1/16, a new Chance's), Undo
// brings them back with the rest; Select held names Repeat + pad / encoder.
// (lot2012 console2) Marbles' JITTER and DEJA VU, on Shift + encoders 4-6:
//   JITTER   each gate's own delay drawn, 0 .. that fraction of a 16th, on top of DELAY
//   DEJA VU  0 = every coin new (as before); up = the coins of the last LOOP decisions
//            of each channel come back (100 % = the same pattern again, looped)
//   LOOP     1 .. 16 decisions the DEJA VU replays
// All at 0 (every patch of before): the gates as before, to the coin.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/InstrumentPanel.hpp"
#include "../facades/ParamSheet.hpp"  // (app) its page
#include "../core/cernes/GuestGeom.hpp"  // (CERNES) its width, its identity
#include "HomeGrammar.hpp"
#include "RandomGates.hpp"
#include "Voice.hpp"

#include <cstdio>

using namespace push;

namespace {

constexpr int kCh = 8;
constexpr int kPending = 4;
constexpr float kDensityPresets[8] = {0.25f, 0.4f, 0.55f, 0.7f, 0.85f, 1.f, 1.2f, 1.5f};
const PushColor kColors[kCh] = {
	PushColor::Red, PushColor::Amber, PushColor::Yellow, PushColor::Green,
	PushColor::Cyan, PushColor::Blue, PushColor::Orchid, PushColor::Pink,
};

}  // namespace

struct Chance : Instrument
#ifdef PUSHRACK_APP
	, appcore::Small
#endif
{
	enum ParamId { ENUMS(PROB_PARAM, kCh), ENUMS(RATCHET_PARAM, kCh), ENUMS(MUTE_PARAM, kCh), DENSITY_PARAM, DELAY_PARAM, GATE_PARAM,
	               JITTER_PARAM, DEJAVU_PARAM, LOOP_PARAM,  // (lot2012 console2) at the end
	               NUM_PARAMS };
	enum InputId { ENUMS(GATE_INPUT, kCh), DENSITY_INPUT, NUM_INPUTS };  // (2026-12-10) DENSITY last: old cables stay
	enum OutputId { ENUMS(GATE_OUTPUT, kCh), POLY_OUTPUT, NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };

	dsp::SchmittTrigger trig_[kCh];
	float pending_[kCh][kPending] = {};  // seconds until the trigger fires (<= 0 = none)
	float gateLeft_[kCh] = {};
	float flash_[kCh] = {};
	voice::Rng rng_;
	float energy_ = 0.5f;
	int density_ = 5;
	// (2026-12-10, random gates) Each channel's own gates (randomgates::kDivNames).
	int div_[kCh];
	bool fed_[kCh] = {};          // a cable feeds it (last sample)
	bool own_[kCh] = {};          // its gates pending are its own (their step is ownStep_)
	float ownStep_[kCh] = {};
	float densityCv_ = 0.f;
	bool repeatHeld_ = false;
	// (lot2012 console2) DEJA VU: each channel's last coins (0..1), a ring LOOP long.
	static constexpr int kLoopMax = 16;
	float coins_[kCh][kLoopMax] = {};
	int coinAt_[kCh] = {};
	int coinsKept_[kCh] = {};

	Chance() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int c = 0; c < kCh; c++) {
			std::string n = string::f("Ch %d ", c + 1);
			configParam(PROB_PARAM + c, 0.f, 1.f, 1.f, n + "probability", "%", 0.f, 100.f);
			configParam(RATCHET_PARAM + c, 1.f, 4.f, 1.f, n + "ratchets");
			paramQuantities[RATCHET_PARAM + c]->snapEnabled = true;
			configSwitch(MUTE_PARAM + c, 0.f, 1.f, 0.f, n + "mute", {"On", "Muted"});
			configInput(GATE_INPUT + c, n + "gate in");
			configOutput(GATE_OUTPUT + c, n + "gate out");
		}
		configParam(DENSITY_PARAM, 0.f, 1.5f, 1.f, "Global density");
		configParam(DELAY_PARAM, 0.f, 0.5f, 0.f, "Delay (fraction of a 16th)");
		configParam(GATE_PARAM, 0.05f, 1.f, 0.4f, "Gate length (fraction of a 16th)");
		configParam(JITTER_PARAM, 0.f, 0.5f, 0.f, "Jitter (each gate's delay drawn, fraction of a 16th)", "%", 0.f, 100.f);  // (lot2012 console2)
		configParam(DEJAVU_PARAM, 0.f, 1.f, 0.f, "Deja vu (the last coins come back)", "%", 0.f, 100.f);
		configParam(LOOP_PARAM, 1.f, 16.f, 8.f, "Deja vu loop (decisions)");
		paramQuantities[LOOP_PARAM]->snapEnabled = true;
		configOutput(POLY_OUTPUT, "Gates (8 ch)");
		configInput(DENSITY_INPUT, "Density CV (added to every probability: 10 V = +100 %, -10 V = -100 %)");
		for (int c = 0; c < kCh; c++)
			div_[c] = randomgates::kDivDefault;
		rng_.seed(4711);
		for (auto& row : pending_)
			for (auto& p : row)
				p = -1.f;
	}

	const char* pushName() const override { return "CHANCE"; }
	// Step 2c, the common grammar.
	/// Chance, ratchets and mute of the eight channels, for Undo (Delete resets them).
	/// (lot1512 liste) and their divisions (Delete resets them too).
	struct Kept {
		float value[3 * kCh] = {};
		int div[kCh] = {};
	};
	core::UndoSlot<Kept> undo_;
	Kept settingsNow() {
		Kept k;
		for (int i = 0; i < 3 * kCh; i++)
			k.value[i] = params[PROB_PARAM + i].getValue();
		for (int c = 0; c < kCh; c++)
			k.div[c] = div_[c];
		return k;
	}
	uint32_t undoStamp() const override { return undo_.serial; }
	// Automation: an encoder writes the chance of its channel; with Shift held
	// encoders 1-3 are Density, Delay and Gate.
	int autoTarget(int encoder) const override {
		if (encoder < 0 || encoder >= kCh)
			return -1;
		if (shiftHeld())
			return shiftParam(encoder);
		return PROB_PARAM + encoder;
	}
	// Record stays dark: gates come in from a cable, nothing is played here.
	void legend(core::Legend& l, bool shiftLayer) const override {
		uint32_t muted = 0;
		for (int i = 0; i < kCh && i < 8; i++)
			muted |= params[MUTE_PARAM + i].value > 0.5f ? 1u << i : 0u;
		homelegend::chance(l, shiftLayer, muted, kDensityPresets, density_);
	}
	PushColor pushColor() const override { return PushColor::Pink; }
	ButtonColor slotColor() const override { return ButtonColor::Red; }

	int ratchets(int c) { return static_cast<int>(std::lround(params[RATCHET_PARAM + c].getValue())); }
	/// Shift + encoder n: Density, Delay, Gate, (lot2012 console2) Jitter, Deja vu, Loop.
	static int shiftParam(int encoder) {
		static constexpr int kShift[6] = {DENSITY_PARAM, DELAY_PARAM, GATE_PARAM, JITTER_PARAM, DEJAVU_PARAM, LOOP_PARAM};
		return encoder >= 0 && encoder < 6 ? kShift[encoder] : -1;
	}
	/// (lot2012 console2) A channel's coin: new (DEJA VU 0: rng_ as before), or one of
	/// its last LOOP coins come back, DEJA VU of the time.
	float coin(int c) {
		const float dv = params[DEJAVU_PARAM].getValue();
		const int loop = math::clamp(static_cast<int>(std::lround(params[LOOP_PARAM].getValue())), 1, kLoopMax);
		if (dv <= 0.f)
			return rng_.uniform();
		coinAt_[c] = (coinAt_[c] + 1) % loop;
		float& slot = coins_[c][coinAt_[c]];
		const bool kept = coinsKept_[c] >= loop;  // a full loop heard: it can come back
		if (!(kept && rng_.uniform() < dv)) {
			slot = rng_.uniform();
			if (coinsKept_[c] < kLoopMax)
				coinsKept_[c]++;
		}
		return slot;
	}

	void resetChannels() {
		undo_.keep(0, settingsNow(), "channels reset");
		for (int c = 0; c < kCh; c++) {
			params[PROB_PARAM + c].setValue(1.f);
			params[RATCHET_PARAM + c].setValue(1.f);
			params[MUTE_PARAM + c].setValue(0.f);
		}
		randomgates::resetDivs(div_);  // (lot1512 liste) the divisions too (1/16, a new Chance's)
	}

#ifdef PUSHRACK_APP
	// (app) What its page sets and shows (core/AppSmall.hpp): the settings, and the last two bars of each gate.
	enum Own { OW_ENERGY, OW_DIV, OW_SEEN };
	enum PageAsk { PG_SAME, PG_ALWAYS, PG_DICE, PG_RESET };  // `b` of PG_SAME: the gate the others take from
	struct Bars {  // a bit a 16th, 32 of them
		uint32_t in[kCh] = {}, out[kCh] = {}, heard = 0;
		int at = -1;
	} bars_;
	std::atomic<uint32_t> inSaid[kCh] = {}, outSaid[kCh] = {}, heardSaid{0};
	std::atomic<int> atSaid{-1}, fedSaid{0};
	void barsAt(int64_t tick) {
		if (tick < 0 || tick % 6 != 0)
			return;
		bars_.at = static_cast<int>((tick / 6) % 32);
		const uint32_t bit = 1u << bars_.at;
		for (int c = 0; c < kCh; c++)
			bars_.in[c] &= ~bit, bars_.out[c] &= ~bit;
		bars_.heard |= bit;
	}
	void barsHit(int c, bool through) {
		if (bars_.at < 0)
			return;
		(through ? bars_.out[c] : bars_.in[c]) |= 1u << bars_.at;
	}
	const appcore::SmallParam* smallParams(int& n) const override {
		static const appcore::SmallParam k[] = {
			{"PROB#", PROB_PARAM, kCh, "%.0f%%", 100.f},
			{"RATCHET#", RATCHET_PARAM, kCh, "x%.0f"},
			{"MUTE#", MUTE_PARAM, kCh},
			{"DENSITY", DENSITY_PARAM, 1, "%.0f%%", 100.f},
			{"DELAY", DELAY_PARAM, 1, "%.0f%%", 100.f},
			{"GATE", GATE_PARAM, 1, "%.0f%%", 100.f},
			{"JITTER", JITTER_PARAM, 1, "%.0f%%", 100.f},
			{"DEJAVU", DEJAVU_PARAM, 1, "%.0f%%", 100.f},
			{"LOOP", LOOP_PARAM, 1, "%.0f hits"},
		};
		return appcore::allOf(k, n);
	}
	const appcore::SmallOwn* smallOwns(int& n) const override {  // in the order of Own
		static const appcore::SmallOwn k[] = {
			{"ENERGY", "Energy", 0.f, 1.f, 0.5f},
			{"DIV#", "Its own speed", 0.f, 8.f, 3.f, randomgates::kDivNames, "%.0f", 1.f, kCh},
			{"SEEN", "Seen", 0.f, 1048575.f, 0.f, nullptr, "%.0f", 1.f, 1, true},
		};
		return appcore::allOf(k, n);
	}
	float ownGet(int n, int c) const override {
		if (n == OW_ENERGY)
			return energy_;
		if (n == OW_DIV)
			return static_cast<float>(div_[c]);
		uint32_t h = static_cast<uint32_t>(bars_.at + 1);  // changes with what is heard: the page reads it again
		for (int k = 0; k < kCh; k++)
			h = ((h ^ bars_.in[k]) * 16777619u ^ bars_.out[k]) * 16777619u ^ (fed_[k] ? 1u : 0u);
		return static_cast<float>((h ^ (h >> 20)) & 0xFFFFF);
	}
	void ownSet(int n, int c, float v) override {
		if (n == OW_ENERGY)
			energy_ = v;
		else if (n == OW_DIV)
			div_[c] = randomgates::clampDiv(static_cast<int>(v));
	}
	void smallAsk(const core::EditAsk& a) override {
		if (a.op != core::EA_ACTION)
			return;
		if (a.a == PG_SAME && a.b >= 0 && a.b < kCh) {
			undo_.keep(0, settingsNow(), "all the same");
			for (int c = 0; c < kCh; c++) {
				params[PROB_PARAM + c].setValue(params[PROB_PARAM + a.b].getValue());
				params[RATCHET_PARAM + c].setValue(params[RATCHET_PARAM + a.b].getValue());
			}
		}
		else if (a.a == PG_ALWAYS) {
			undo_.keep(0, settingsNow(), "all always");
			for (int c = 0; c < kCh; c++)
				params[PROB_PARAM + c].setValue(1.f);
		}
		else if (a.a == PG_DICE)
			for (int& kept : coinsKept_)  // DEJA VU brings back new coins from here
				kept = 0;
		else if (a.a == PG_RESET)
			resetChannels();
	}
	void smallShow() override {
		int fed = 0;
		for (int c = 0; c < kCh; c++) {
			inSaid[c].store(bars_.in[c], std::memory_order_relaxed), outSaid[c].store(bars_.out[c], std::memory_order_relaxed);
			fed |= fed_[c] ? 1 << c : 0;
		}
		heardSaid.store(bars_.heard, std::memory_order_relaxed), fedSaid.store(fed, std::memory_order_relaxed);
		atSaid.store(running() ? bars_.at : -1, std::memory_order_relaxed);
	}
#endif

	void onPushEvent(const PushEvent& e) override {
		switch (e.type) {
			case PushEvent::Type::PadDown:
				if (repeatHeld_) {
					div_[e.row] = randomgates::padDiv(div_[e.row], e.col);
					sayDiv(e.row);
				}
				else if (shiftHeld())
					params[RATCHET_PARAM + e.row].setValue(static_cast<float>(std::min(4, e.col + 1)));
				else
					params[PROB_PARAM + e.row].setValue(e.col / 7.f);
				break;
			case PushEvent::Type::LowerButton:
				if (e.down)
					params[MUTE_PARAM + e.index].setValue(params[MUTE_PARAM + e.index].getValue() > 0.5f ? 0.f : 1.f);
				break;
			case PushEvent::Type::SceneButton:
				if (e.down) {
					density_ = e.index;
					params[DENSITY_PARAM].setValue(kDensityPresets[e.index]);
				}
				break;
			case PushEvent::Type::Encoder: {
				int c = static_cast<int>(e.encoder);
				if (c >= kCh)
					break;
				if (repeatHeld_) {
					div_[c] = randomgates::clampDiv(div_[c] + (e.delta > 0 ? 1 : -1));
					sayDiv(c);
				}
				else if (shiftHeld()) {
					// Shift + encoders 1-3: the global Density, Delay, Gate length; (lot2012 console2) 4-6 Jitter, Deja vu, Loop.
					int p = shiftParam(c);
					if (p < 0)
						break;
					ParamQuantity* q = paramQuantities[p];
					if (p == LOOP_PARAM)
						params[p].setValue(math::clamp(params[p].getValue() + (e.delta > 0 ? 1.f : -1.f), q->minValue, q->maxValue));
					else
						params[p].setValue(math::clamp(params[p].getValue() + (q->maxValue - q->minValue) * 0.02f * e.delta, q->minValue, q->maxValue));
					if (p == JITTER_PARAM)
						flash("JITTER %d%%", static_cast<int>(params[p].getValue() * 100.f + 0.5f));
					else if (p == DEJAVU_PARAM)
						flash("DEJA VU %d%%", static_cast<int>(params[p].getValue() * 100.f + 0.5f));
					else if (p == LOOP_PARAM)
						flash("LOOP %d", static_cast<int>(std::lround(params[p].getValue())));
				}
				else
					params[PROB_PARAM + c].setValue(math::clamp(params[PROB_PARAM + c].getValue() + e.delta * 0.02f, 0.f, 1.f));
				break;
			}
			case PushEvent::Type::Button:
				if (e.button == push::Button::Repeat)
					repeatHeld_ = e.down;
				if (e.button == push::Button::Undo && e.down) {
					Kept now = settingsNow();
					if (undo_.swap(now)) {
						for (int i = 0; i < 3 * kCh; i++)
							params[PROB_PARAM + i].setValue(now.value[i]);
						for (int c = 0; c < kCh; c++)  // (lot1512 liste)
							div_[c] = randomgates::clampDiv(now.div[c]);
						flash("%s: %s", undo_.verb(), undo_.what);
					}
					else
						flash("UNDO: nothing to undo");
				}
				if (e.button == push::Button::Delete && e.down)
					resetChannels();
				break;
			case PushEvent::Type::Strip:
				energy_ = e.strip;
				break;
			default:
				break;
		}
	}

	void onFocusChanged(bool focused) override {
		(void) focused;
		repeatHeld_ = false;  // a release seen by another machine
	}

	/// (2026-12-10) What a channel's division is now, on the display.
	void sayDiv(int c) {
		const char* name = randomgates::kDivNames[div_[c]];
		if (fed_[c])
			flash("CH %d %s: its cable plays", c + 1, name);
		else
			flash("CH %d: own gates %s", c + 1, name);
	}

	/// (2026-12-10) The channels with no cable, on their divisions of Core's clock.
	void onTick(int64_t tick) override {
#ifdef PUSHRACK_APP
		barsAt(tick);
#endif
		float bpm = std::max(transport().bpm.load(std::memory_order_relaxed), 20.f);
		float sixteenth = 60.f / bpm / 4.f;
		float density = params[DENSITY_PARAM].getValue() * (0.5f + energy_);
		for (int c = 0; c < kCh; c++) {
			if (!randomgates::generates(fed_[c], div_[c]) || !randomgates::onDivision(div_[c], tick))
				continue;
#ifdef PUSHRACK_APP
			barsHit(c, false);
#endif
			if (params[MUTE_PARAM + c].getValue() > 0.5f)
				continue;
			if (coin(c) < randomgates::probability(params[PROB_PARAM + c].getValue(), density, densityCv_)) {  // (lot2012 console2) rng_.chance's draw at DEJA VU 0
				float step = randomgates::divSeconds(div_[c], bpm);
				schedule(c, step, sixteenth);
				own_[c] = true;
				ownStep_[c] = step;
#ifdef PUSHRACK_APP
				barsHit(c, true);
#endif
			}
		}
	}

	void schedule(int c, float stepSeconds) { schedule(c, stepSeconds, stepSeconds); }
	/// Ratchets spread over `stepSeconds`, the delay a fraction of `delayBase`.
	void schedule(int c, float stepSeconds, float delayBase) {
		int n = ratchets(c);
		float delay = params[DELAY_PARAM].getValue() * delayBase;
		// (lot2012 console2) JITTER: this gate's own delay, drawn (0: no draw, as before)
		const float jit = params[JITTER_PARAM].getValue();
		if (jit > 0.f)
			delay += jit * delayBase * rng_.uniform();
		for (int k = 0; k < n && k < kPending; k++)
			pending_[c][k] = delay + k * stepSeconds / n + 1e-5f;
	}

	void processAudio(const ProcessArgs& args) override {
#ifdef PUSHRACK_APP
		smallTick();
#endif
		float bpm = std::max(transport().bpm.load(std::memory_order_relaxed), 20.f);
		float stepSeconds = 60.f / bpm / 4.f;
		float gateLen = std::max(0.002f, params[GATE_PARAM].getValue() * stepSeconds);
		float density = params[DENSITY_PARAM].getValue() * (0.5f + energy_);
		int polyIn = inputs[GATE_INPUT].getChannels();
		densityCv_ = inputs[DENSITY_INPUT].isConnected() ? inputs[DENSITY_INPUT].getVoltage() : 0.f;
		outputs[POLY_OUTPUT].setChannels(kCh);
		for (int c = 0; c < kCh; c++) {
			bool jack = inputs[GATE_INPUT + c].isConnected();
			fed_[c] = jack || c < polyIn;
			float in = jack ? inputs[GATE_INPUT + c].getVoltage()
			         : (c < polyIn ? inputs[GATE_INPUT].getVoltage(c) : 0.f);
			if (trig_[c].process(in, 0.1f, 1.f)) {
#ifdef PUSHRACK_APP
				barsHit(c, false);
#endif
				bool muted = params[MUTE_PARAM + c].getValue() > 0.5f;
				float p = randomgates::probability(params[PROB_PARAM + c].getValue(), density, densityCv_);
				if (!muted && coin(c) < p) {  // (lot2012 console2) rng_.chance(p) at DEJA VU 0
					schedule(c, stepSeconds);
					own_[c] = false;
#ifdef PUSHRACK_APP
					barsHit(c, true);
#endif
				}
			}
			for (int k = 0; k < kPending; k++) {
				if (pending_[c][k] <= 0.f)
					continue;
				pending_[c][k] -= args.sampleTime;
				if (pending_[c][k] <= 0.f) {
					// Its own gates: the gate length a fraction of its division.
					float step = own_[c] ? ownStep_[c] : stepSeconds;
					float len = own_[c] ? std::max(0.002f, params[GATE_PARAM].getValue() * step) : gateLen;
					gateLeft_[c] = std::min(len, step / ratchets(c) * 0.8f);
					flash_[c] = 0.06f;
				}
			}
			bool gate = gateLeft_[c] > 0.f;
			if (gate)
				gateLeft_[c] -= args.sampleTime;
			if (flash_[c] > 0.f)
				flash_[c] -= args.sampleTime;
			outputs[GATE_OUTPUT + c].setVoltage(gate ? 10.f : 0.f);
			outputs[POLY_OUTPUT].setVoltage(gate ? 10.f : 0.f, c);
		}
	}

	void render(core::Canvas& c) override {
		for (int ch = 0; ch < kCh; ch++) {
			PushColor hue = kColors[ch];
			bool muted = params[MUTE_PARAM + ch].getValue() > 0.5f;
			if (repeatHeld_) {
				// (2026-12-10) Its division: the lit column (none = OFF); a channel
				// with a cable is grey (the cable plays).
				for (int col = 0; col < 8; col++) {
					bool on = div_[ch] == col + 1;
					c.setPad(ch, col, fed_[ch] ? (on ? PushColor::Grey : PushColor::DarkGrey)
					                           : on ? (flash_[ch] > 0.f ? PushColor::White : hue) : dark(hue));
				}
				continue;
			}
			if (shiftHeld()) {
				int r = ratchets(ch);
				for (int col = 0; col < 8; col++)
					c.setPad(ch, col, col < 4 ? (col + 1 == r ? PushColor::White : col + 1 < r ? dim(hue) : dark(hue)) : PushColor::Off);
				continue;
			}
			int level = static_cast<int>(std::lround(params[PROB_PARAM + ch].getValue() * 7.f));
			for (int col = 0; col < 8; col++) {
				PushColor pc = col == level ? (flash_[ch] > 0.f ? PushColor::White : hue) : col < level ? dim(hue) : dark(hue);
				if (muted)
					pc = col <= level ? PushColor::DarkGrey : PushColor::Off;
				c.setPad(ch, col, pc);
			}
		}
		for (int ch = 0; ch < kCh; ch++) {
			bool muted = params[MUTE_PARAM + ch].getValue() > 0.5f;
			c.setLower(ch, muted ? ButtonColor::Red : ButtonColor::Green, muted ? Led::Full : Led::Dim);
		}
		for (int i = 0; i < 8; i++)
			c.setScene(i, i == density_ ? ButtonColor::Green : ButtonColor::Amber, i == density_ ? Led::Full : Led::Dim);
		c.setButton(push::Button::Delete, Led::Dim);
		c.setButton(push::Button::Undo, undo_.armed ? Led::Dim : Led::Off);
		c.setButton(push::Button::Shift, shiftHeld() ? Led::Full : Led::Dim);
		c.setButton(push::Button::Repeat, repeatHeld_ ? Led::Full : Led::Dim);

		char buf[24];
		c.setBlock(0, 0, "CHANCE");
		std::snprintf(buf, sizeof(buf), "density %d%%", static_cast<int>(params[DENSITY_PARAM].getValue() * 100.f));
		c.setBlock(0, 1, buf);
		c.setBlock(0, 2, repeatHeld_ ? "pads: division" : shiftHeld() ? "pads: ratchets" : "pads: probability");
		int own = 0;
		for (int ch = 0; ch < kCh; ch++)
			own += randomgates::generates(fed_[ch], div_[ch]) ? 1 : 0;
		std::snprintf(buf, sizeof(buf), "E%d%% own %d", static_cast<int>(energy_ * 100.f), own);
		c.setBlock(0, 3, buf);
		for (int ch = 0; ch < kCh; ch++) {
			std::snprintf(buf, sizeof(buf), "Ch %d", ch + 1);
			c.setColumn(1, ch, buf);
			if (repeatHeld_)
				std::snprintf(buf, sizeof(buf), "%s", fed_[ch] ? "cable" : randomgates::kDivNames[div_[ch]]);
			else if (shiftHeld())
				std::snprintf(buf, sizeof(buf), "x%d", ratchets(ch));
			else
				std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[PROB_PARAM + ch].getValue() * 100.f));
			c.setColumn(2, ch, buf);
		}
		setStatus("density %d%%", static_cast<int>(params[DENSITY_PARAM].getValue() * 100.f));
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "energy", json_real(energy_));
		json_object_set_new(rootJ, "density", json_integer(density_));
		json_t* divs = json_array();  // (2026-12-10) each channel's own gates
		for (int c = 0; c < kCh; c++)
			json_array_append_new(divs, json_integer(div_[c]));
		json_object_set_new(rootJ, "divs", divs);
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		if (json_t* v = json_object_get(rootJ, "energy"))
			energy_ = math::clamp(static_cast<float>(json_real_value(v)), 0.f, 1.f);
		if (json_t* v = json_object_get(rootJ, "density"))
			density_ = math::clamp(static_cast<int>(json_integer_value(v)), 0, 7);
		// (2026-12-10) No "divs" (a patch of before): every channel OFF, as it was.
		json_t* divs = json_object_get(rootJ, "divs");
		long long values[kCh] = {};
		int n = json_is_array(divs) ? static_cast<int>(json_array_size(divs)) : 0;
		for (int c = 0; c < kCh && c < n; c++)
			values[c] = json_integer_value(json_array_get(divs, c));
		randomgates::loadDivs(div_, values, n, json_is_array(divs));
	}
};

struct ChanceWidget : SmallPanel {
	ChanceWidget(Chance* module)
		: SmallPanel(module, cernes::guestGeom::kHpChance, PanelSpec{
			"CHANCE", 0xFF0054,
			"8 channels of probability, ratchets and delay",
			false,
			"sequencer gates → IN  ·  OUT → the voice",
			{
				"Put it between any sequencer and a voice. Row = channel; tap a column = how often the gate "
				"gets through (left = never, right = always).",
				"Shift + tap = ratchets (1–4). Lower row mutes channels, scene buttons = density presets, "
				"strip scales everything.",
				"Encoders = probability per channel; Shift + encoders 1-6 = Density, Delay, Gate length, Jitter, Deja vu, Loop. "
				"A polyphonic cable into IN 1 feeds all 8 channels.",
				"A channel with no cable makes its own random gates on Core's clock: Repeat + pad = its "
				"division (1/32 .. 1 bar, triplets; the lit pad again = off). DENS adds its CV to every probability.",
			},
			{
				{"GATES IN", {
					{Chance::GATE_INPUT + 0, "1", JackKind::Cv, true}, {Chance::GATE_INPUT + 1, "2", JackKind::Cv, true},
					{Chance::GATE_INPUT + 2, "3", JackKind::Cv, true}, {Chance::GATE_INPUT + 3, "4", JackKind::Cv, true},
					{Chance::GATE_INPUT + 4, "5", JackKind::Cv, true}, {Chance::GATE_INPUT + 5, "6", JackKind::Cv, true},
					{Chance::GATE_INPUT + 6, "7", JackKind::Cv, true}, {Chance::GATE_INPUT + 7, "8", JackKind::Cv, true},
					{Chance::DENSITY_INPUT, "DENS", JackKind::Cv, true},
				}, 8},
				{"GATES OUT", {
					{Chance::GATE_OUTPUT + 0, "1"}, {Chance::GATE_OUTPUT + 1, "2"},
					{Chance::GATE_OUTPUT + 2, "3"}, {Chance::GATE_OUTPUT + 3, "4"},
					{Chance::GATE_OUTPUT + 4, "5"}, {Chance::GATE_OUTPUT + 5, "6"},
					{Chance::GATE_OUTPUT + 6, "7"}, {Chance::GATE_OUTPUT + 7, "8"},
					{Chance::POLY_OUTPUT, "ALL ×8", JackKind::Poly},
				}, 8},
			}, cernes::kIdChance, "density 70%"}) {}
#ifdef PUSHRACK_APP
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		(void) word;
		auto* m = dynamic_cast<Chance*>(module);
		if (!m)
			return false;
		if (!std::strcmp(verb, "same"))
			return smallDo(Chance::PG_SAME, math::clamp(n, 0, kCh - 1));
		if (!std::strcmp(verb, "always"))
			return smallDo(Chance::PG_ALWAYS);
		if (!std::strcmp(verb, "dice"))
			return smallDo(Chance::PG_DICE);
		if (!std::strcmp(verb, "reset"))
			return smallDo(Chance::PG_RESET);
		if (!std::strcmp(verb, "bars")) {  // "the 16th it is at,a bit a 16th heard,a bit a gate a cable feeds" then in, out of each gate
			said = string::f("%d,%u,%d", m->atSaid.load(std::memory_order_relaxed), static_cast<unsigned>(m->heardSaid.load(std::memory_order_relaxed)), m->fedSaid.load(std::memory_order_relaxed));
			for (int c = 0; c < kCh; c++)
				said += string::f(",%u,%u", static_cast<unsigned>(m->inSaid[c].load(std::memory_order_relaxed)), static_cast<unsigned>(m->outSaid[c].load(std::memory_order_relaxed)));
			return true;
		}
		return false;
	}
#endif
};

Model* modelChance = createModel<Chance, ChanceWidget>("Chance");
