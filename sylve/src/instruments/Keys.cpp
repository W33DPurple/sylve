// Keys — a scale-locked keyboard on the pads, no sound of its own. Plays any
// VCV voice through polyphonic V/oct, gate, velocity and pressure outputs.
//
// Layout like the Push "Note" mode: pad (row, col) = scale degree
// col + row * rowOffset (default 3 = "fourths"), so the same shape gives the
// same interval anywhere. Root notes are lit in the instrument colour.
// Lower row: 1 = latch (sustain), 2 = mono/legato. Scene buttons = row offset
// (1..8 degrees), or the repeat rate while Repeat is held.
// Octave -/+ shift the grid. Strip = Energy (velocity scaling + CV out).
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/InstrumentPanel.hpp"
#include "../facades/ParamSheet.hpp"  // (app) its page
#include "../core/cernes/GuestGeom.hpp"  // (CERNES) its width, its identity
#include "GuestSide.hpp"  // (réanalyse 4) guest of the machine next door
#include "HomeGrammar.hpp"
#include "Voice.hpp"

#include <cstdio>

using namespace push;

namespace {

constexpr int kVoices = 8;
constexpr const char* kEncoderLabels[8] = {"Octave", "Rows", "Glide", "VelCurve", "Press", "Transp", "", ""};

struct Voice {
	bool active = false;     // pad held (or latched)
	bool gate = false;
	int row = -1, col = -1;
	int pitch = 0;           // semitones
	float target = 0.f;      // volts
	float volts = 0.f;       // after glide
	float velocity = 0.f;    // 0..1
	float pressure = 0.f;    // 0..1
	int64_t order = 0;       // allocation order
	int retrig = 0;          // samples of forced low gate after a steal
};

}  // namespace

struct Keys : Instrument
#ifdef PUSHRACK_APP
	, appcore::Small
#endif
{
	enum ParamId { OCTAVE_PARAM, ROWS_PARAM, GLIDE_PARAM, VELCURVE_PARAM, PRESS_PARAM, TRANSPOSE_PARAM, NUM_PARAMS };
	enum InputId { NUM_INPUTS };
	enum OutputId {
		POLY_VOCT_OUTPUT, POLY_GATE_OUTPUT, POLY_VEL_OUTPUT, POLY_PRESS_OUTPUT,
		MONO_VOCT_OUTPUT, MONO_GATE_OUTPUT, ENERGY_OUTPUT, NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	Voice voices_[kVoices];
	int64_t counter_ = 0;
	bool latch_ = false;
	bool mono_ = false;
	bool chord_ = false;
	int arpMode_ = 0;  // 0 off, 1 up, 2 down, 3 up/down, 4 random
	int arpPos_ = 0, arpDir_ = 1;
	int arpVoice_ = -1;
	bool repeatHeld_ = false;
	int repeatRate_ = 4;
	int octaveShift_ = 0;
	float energy_ = 0.7f;
	int lastPitch_ = 0;
	bool lastGate_ = false;
	int64_t lastRepeatTick_ = -1;

	Keys() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(OCTAVE_PARAM, -3.f, 3.f, 0.f, "Octave");
		configParam(ROWS_PARAM, 1.f, 8.f, 3.f, "Row offset (scale degrees)");
		configParam(GLIDE_PARAM, 0.f, 0.5f, 0.f, "Glide", " s");
		configParam(VELCURVE_PARAM, 0.f, 1.f, 0.5f, "Velocity curve (0 = fixed)");
		configParam(PRESS_PARAM, 0.f, 1.f, 1.f, "Pressure depth");
		configParam(TRANSPOSE_PARAM, -7.f, 7.f, 0.f, "Transpose (degrees)");
		for (int p : {OCTAVE_PARAM, ROWS_PARAM, TRANSPOSE_PARAM})
			paramQuantities[p]->snapEnabled = true;
		configOutput(POLY_VOCT_OUTPUT, "V/oct (8 ch)");
		configOutput(POLY_GATE_OUTPUT, "Gate (8 ch)");
		configOutput(POLY_VEL_OUTPUT, "Velocity (8 ch)");
		configOutput(POLY_PRESS_OUTPUT, "Pressure (8 ch)");
		configOutput(MONO_VOCT_OUTPUT, "Last note V/oct");
		configOutput(MONO_GATE_OUTPUT, "Last note gate");
		configOutput(ENERGY_OUTPUT, "Energy (0..10 V)");
	}

	const char* pushName() const override { return "KEYS"; }
	// Step 2c, the common grammar. Automation: the six encoders are Rack params.
	int autoTarget(int encoder) const override { return encoder >= 0 && encoder < NUM_PARAMS ? encoder : -1; }
	// Record: the shared note loop records the pads and plays them back as
	// pads (latch, mono, chord mode and the arpeggio act on a loop as on the
	// hands). The scene buttons stay the row offset: the eight loops are Record
	// held + a scene button.
	core::RecordMode recordMode() const override { return core::RecordMode::Loop; }
	// Pedal 1: the latch (button 1), while the foot is down.
	int latchState() const override { return latch_ ? 1 : 0; }
	void latchToggle() override { onPushEvent(PushEvent::lowerButton(0, true)); }
	void legend(core::Legend& l, bool shiftLayer) const override {
		homelegend::keys(l, shiftLayer, latch_, mono_, chord_, arpMode_, static_cast<int>(std::lround(params[ROWS_PARAM].value)), repeatHeld_, repeatRate_);
	}
	PushColor pushColor() const override { return PushColor::Cyan; }
	ButtonColor slotColor() const override { return ButtonColor::Green; }

	int rows() { return static_cast<int>(std::lround(params[ROWS_PARAM].getValue())); }
	int degreeAt(int row, int col) {
		return col + row * rows() + static_cast<int>(std::lround(params[TRANSPOSE_PARAM].getValue()));
	}
	int pitchAt(int row, int col) {
		int oct = static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())) + octaveShift_;
		return theory::degreePitch(scale(), root(), degreeAt(row, col), oct - 1);
	}

	Voice* findVoice(int row, int col) {
		for (auto& v : voices_)
			if (v.active && v.row == row && v.col == col)
				return &v;
		return nullptr;
	}

	Voice* allocVoice() {
		Voice* best = nullptr;
		for (auto& v : voices_)
			if (!v.active && (!best || v.order < best->order))
				best = &v;
		if (best)
			return best;
		for (auto& v : voices_)  // steal the oldest
			if (!best || v.order < best->order)
				best = &v;
		best->retrig = 48;  // a short low gate so the next voice re-attacks
		return best;
	}

	float velocityOf(int raw) {
		float curve = params[VELCURVE_PARAM].getValue();
		float v = raw / 127.f;
		v = voice::lerp(0.8f, v, curve);  // 0 = fixed velocity
		return voice::clamp01(v * (0.5f + energy_));
	}

	void noteOn(int row, int col, int rawVel) {
		if (chord_) {
			// Triad of the mood on this pad: degree, +2, +4.
			for (int k = 0; k < 3; k++)
				noteOnDegree(row, col, degreeAt(row, col) + 2 * k, rawVel, k == 0);
			return;
		}
		noteOnDegree(row, col, degreeAt(row, col), rawVel, true);
	}

	int pitchOfDegree(int degree) {
		int oct = static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())) + octaveShift_;
		return theory::degreePitch(scale(), root(), degree, oct - 1);
	}

	void noteOnDegree(int row, int col, int degree, int rawVel, bool first) {
		// Mono: a note was already sounding -> glide from it (legato).
		bool legato = false;
		Voice* v = first ? findVoice(row, col) : nullptr;
		if (mono_ && first) {
			for (auto& w : voices_)
				if (w.active && !(w.row == row && w.col == col)) {
					legato = true;
					if (!v)
						v = &w;  // keep the sounding voice: continuous pitch
					w.gate = false;
					w.active = false;
				}
		}
		if (!v)
			v = allocVoice();
		legato = legato || (mono_ && v->gate);
		v->active = true;
		v->gate = arpMode_ == 0;
		v->row = row;
		v->col = col;
		v->pitch = pitchOfDegree(degree);
		v->target = voice::semitoneToVolts(v->pitch);
		if (!legato || params[GLIDE_PARAM].getValue() <= 0.f)
			v->volts = v->target;
		v->velocity = velocityOf(rawVel);
		v->pressure = 0.f;
		v->order = ++counter_;
		lastPitch_ = v->pitch;
		lastGate_ = true;
	}

	void noteOff(int row, int col) {
		if (latch_)
			return;  // keeps sounding until latch is released
		for (auto& v : voices_)
			if (v.active && v.row == row && v.col == col) {
				v.gate = false;
				v.active = false;
				v.pressure = 0.f;
			}
		lastGate_ = anyGate();
	}

	void setLatch(bool on) {
		latch_ = on;
		if (!latch_)
			releaseAll();
	}
	void setMono(bool on) {
		mono_ = on;
		if (mono_)
			releaseAll();
	}
	void setChord(bool on) {
		chord_ = on;
		releaseAll();
	}
	void setArp(int mode) {
		arpMode_ = mode;
		arpVoice_ = -1;
		for (auto& v : voices_)
			if (v.active)
				v.gate = mode == 0;
	}

	bool anyGate() {
		for (auto& v : voices_)
			if (v.gate)
				return true;
		return false;
	}

	void releaseAll() {
		for (auto& v : voices_) {
			v.gate = false;
			v.active = false;
			v.pressure = 0.f;
		}
		lastGate_ = false;
	}

	// --- Push events ------------------------------------------------------------
	void onPushEvent(const PushEvent& e) override {
		switch (e.type) {
			case PushEvent::Type::PadDown:
				noteOn(e.row, e.col, e.value);
				break;
			case PushEvent::Type::PadUp:
				noteOff(e.row, e.col);
				break;
			case PushEvent::Type::PadPressure:
				if (Voice* v = findVoice(e.row, e.col))
					v->pressure = e.value / 127.f;
				break;
			case PushEvent::Type::ChannelPressure:
				for (auto& v : voices_)
					if (v.active)
						v.pressure = e.value / 127.f;
				break;
			case PushEvent::Type::LowerButton:
				if (!e.down)
					break;
				if (e.index == 0)
					setLatch(!latch_);
				else if (e.index == 1)
					setMono(!mono_);
				else if (e.index == 2)
					setChord(!chord_);
				else if (e.index == 3)
					setArp((arpMode_ + 1) % 5);
				break;
			case PushEvent::Type::SceneButton:
				if (!e.down)
					break;
				if (repeatHeld_)
					repeatRate_ = e.index;
				else
					params[ROWS_PARAM].setValue(static_cast<float>(e.index + 1));
				break;
			case PushEvent::Type::Encoder: {
				int idx = static_cast<int>(e.encoder);
				if (idx >= NUM_PARAMS)
					break;
				ParamQuantity* q = paramQuantities[idx];
				float step = q->snapEnabled ? (e.delta > 0 ? 1.f : -1.f)
				                            : (q->maxValue - q->minValue) * 0.02f * e.delta * (shiftHeld() ? 0.1f : 1.f);
				params[idx].setValue(math::clamp(params[idx].getValue() + step, q->minValue, q->maxValue));
				break;
			}
			case PushEvent::Type::Button:
				if (e.button == push::Button::Repeat) {
					bool was = repeatHeld_;
					repeatHeld_ = e.down;
					if (was && !e.down)  // released in the repeat gap: gates back on
						for (auto& v : voices_)
							if (v.active)
								v.gate = arpMode_ == 0;
				}
				else if (!e.down)
					break;
				else if (e.button == push::Button::OctaveUp)
					octaveShift_ = std::min(octaveShift_ + 1, 4);
				else if (e.button == push::Button::OctaveDown)
					octaveShift_ = std::max(octaveShift_ - 1, -4);
				else if (e.button == push::Button::Delete)
					releaseAll();
				break;
			case PushEvent::Type::Strip:
				energy_ = e.strip;
				break;
			default:
				break;
		}
	}

	void onHush() override {  // (lot36)
		latch_ = false;
		releaseAll();
	}
	void onFocusChanged(bool focused) override {
		if (!focused && !latch_)
			releaseAll();
	}

	void onTick(int64_t tick) override {
		int rate = core::kRepeatRateTicks[repeatRate_];
		if (arpMode_ != 0 && !repeatHeld_) {
			arpTick(tick, rate);
			return;
		}
		if (!repeatHeld_)
			return;
		int phase = static_cast<int>(tick % rate);
		// Short gap before each repeat so the gate re-triggers.
		for (auto& v : voices_) {
			if (!v.active)
				continue;
			if (phase == rate - 1)
				v.gate = false;
			else if (phase == 0) {
				v.gate = true;
				v.velocity = voice::clamp01(0.4f + 0.6f * std::max(v.pressure, 0.3f) * (0.5f + energy_));
			}
		}
	}

	void arpTick(int64_t tick, int rate) {
		int phase = static_cast<int>(tick % rate);
#ifdef PUSHRACK_APP
		const int shut = arpGate_ >= 1.f ? rate - 1 : math::clamp(static_cast<int>(std::lround(rate * arpGate_)), 1, std::max(1, rate - 1));
#else
		const int shut = rate - 1;
#endif
		if (phase == shut) {
			if (arpVoice_ >= 0)
				voices_[arpVoice_].gate = false;
			return;
		}
		if (phase != 0)
			return;
		// Active voices sorted by pitch.
		int idx[kVoices];
		int n = 0;
		for (int i = 0; i < kVoices; i++)
			if (voices_[i].active)
				idx[n++] = i;
		if (n == 0) {
			arpVoice_ = -1;
			return;
		}
		for (int i = 1; i < n; i++)
			for (int j = i; j > 0 && voices_[idx[j - 1]].pitch > voices_[idx[j]].pitch; j--)
				std::swap(idx[j - 1], idx[j]);
		arpPos_ = std::min(arpPos_, n - 1);
		switch (arpMode_) {
			case 1: arpPos_ = (arpPos_ + 1) % n; break;
			case 2: arpPos_ = (arpPos_ + n - 1) % n; break;
			case 3:
				if (n > 1) {
					if (arpPos_ + arpDir_ < 0 || arpPos_ + arpDir_ >= n)
						arpDir_ = -arpDir_;
					arpPos_ += arpDir_;
				}
				break;
			default: arpPos_ = static_cast<int>((tick / rate) * 2654435761u % n); break;
		}
		arpPos_ = std::min(arpPos_, n - 1);
		for (int i = 0; i < n; i++)
			voices_[idx[i]].gate = false;
		arpVoice_ = idx[arpPos_];
		Voice& v = voices_[arpVoice_];
		v.gate = true;
		v.velocity = voice::clamp01(0.4f + 0.6f * std::max(v.pressure, 0.5f) * (0.5f + energy_));
		lastPitch_ = v.pitch;
		lastGate_ = true;
	}

	// --- outputs -----------------------------------------------------------------
	// (réanalyse 4) Guest of the machine next door (core/Guests.hpp): its pads
	// play that machine with no cable when it takes notes (CANOPEE, RACINE,
	// BRUME: core/NoteLink.hpp), as a Push Chords would.
	GuestSide guest_;
#ifdef PUSHRACK_APP
	int guestMode(int, int set) override { return guest_.noteMode(set); }
#endif

#ifdef PUSHRACK_APP
	// (app) What its page sets and shows (core/AppSmall.hpp), and its pads clicked there.
	enum Own { OW_ENERGY, OW_LATCH, OW_MONO, OW_CHORD, OW_ARP, OW_REPEAT, OW_ARPGATE, OW_HELD };
	enum PageAsk { PG_OFF, PG_PAD };  // `b` of PG_PAD: row * 8 + col
	static constexpr const char* kArpWords[5] = {"OFF", "UP", "DOWN", "UP + DOWN", "RANDOM"};
	float arpGate_ = 1.f;  // how long a note of the arpeggio lasts; 1: up to the next one, as at the Push
	int clicked_ = -1;     // the pad clicked, let go by itself
	float clickLeft_ = 0.f;
	std::atomic<uint64_t> heldPads{0};  // a bit a pad
	const appcore::SmallParam* smallParams(int& n) const override {
		static const appcore::SmallParam k[] = {
			{"OCTAVE", OCTAVE_PARAM, 1, "%+.0f"},
			{"ROWS", ROWS_PARAM, 1, "+%.0f notes"},
			{"TRANSP", TRANSPOSE_PARAM, 1, "%+.0f notes"},
			{"GLIDE", GLIDE_PARAM, 1, "%.0f ms", 1000.f},
			{"VELCURVE", VELCURVE_PARAM, 1, "%.0f%%", 100.f},
			{"PRESS", PRESS_PARAM, 1, "%.0f%%", 100.f},
		};
		return appcore::allOf(k, n);
	}
	const appcore::SmallOwn* smallOwns(int& n) const override {  // in the order of Own
		static const appcore::SmallOwn k[] = {
			{"ENERGY", "Energy", 0.f, 1.f, 0.7f},
			{"LATCH", "Latch", 0.f, 1.f, 0.f, appcore::kOffOn},
			{"MONO", "One note", 0.f, 1.f, 0.f, appcore::kOffOn},
			{"CHORD", "Chords", 0.f, 1.f, 0.f, appcore::kOffOn},
			{"ARP", "Arpeggio", 0.f, 4.f, 0.f, kArpWords},
			{"REPEAT", "Its speed", 0.f, 7.f, 4.f, core::kRepeatRateNames},
			{"ARPGATE", "Gate", 0.05f, 1.f, 1.f},
			{"HELD", "Held", 0.f, 1048575.f, 0.f, nullptr, "%.0f", 1.f, 1, true},
		};
		return appcore::allOf(k, n);
	}
	float ownGet(int n, int) const override {
		switch (n) {
			case OW_ENERGY: return energy_;
			case OW_LATCH: return latch_ ? 1.f : 0.f;
			case OW_MONO: return mono_ ? 1.f : 0.f;
			case OW_CHORD: return chord_ ? 1.f : 0.f;
			case OW_ARP: return static_cast<float>(arpMode_);
			case OW_REPEAT: return static_cast<float>(repeatRate_);
			case OW_ARPGATE: return arpGate_;
			case OW_HELD: {  // changes with the pads held: the page reads them again
				const uint64_t h = padsHeld();
				return static_cast<float>((h ^ (h >> 20) ^ (h >> 40) ^ (h >> 57)) & 0xFFFFF);
			}
			default: return 0.f;
		}
	}
	void ownSet(int n, int, float v) override {
		const bool on = v > 0.5f;
		switch (n) {
			case OW_ENERGY: energy_ = v; break;
			case OW_LATCH:
				if (on != latch_)
					setLatch(on);
				break;
			case OW_MONO:
				if (on != mono_)
					setMono(on);
				break;
			case OW_CHORD:
				if (on != chord_)
					setChord(on);
				break;
			case OW_ARP: setArp(static_cast<int>(v)); break;
			case OW_REPEAT: repeatRate_ = static_cast<int>(v); break;
			case OW_ARPGATE: arpGate_ = v; break;
			default: break;
		}
	}
	uint64_t padsHeld() const {
		uint64_t h = 0;
		for (const Voice& v : voices_)
			if (v.active && v.row >= 0 && v.row < 8 && v.col >= 0 && v.col < 8)
				h |= uint64_t(1) << (v.row * 8 + v.col);
		return h;
	}
	void smallAsk(const core::EditAsk& a) override {
		if (a.op != core::EA_ACTION)
			return;
		if (a.a == PG_OFF) {
			clicked_ = -1;
			releaseAll();
		}
		else if (a.a == PG_PAD && a.b >= 0 && a.b < 64) {
			const int row = a.b / 8, col = a.b % 8;
			if (clicked_ >= 0)
				noteOff(clicked_ / 8, clicked_ % 8);
			clicked_ = -1;
			if (latch_ && findVoice(row, col)) {  // held: a click stops it
				latch_ = false;
				noteOff(row, col);
				latch_ = true;
				return;
			}
			noteOn(row, col, 96);
			if (!latch_)
				clicked_ = a.b, clickLeft_ = 0.25f;
		}
	}
	void smallShow() override { heldPads.store(padsHeld(), std::memory_order_relaxed); }
	void pageTick(float dt) {
		smallTick();
		if (clicked_ >= 0 && (clickLeft_ -= dt) <= 0.f) {
			noteOff(clicked_ / 8, clicked_ % 8);
			clicked_ = -1;
		}
	}
#endif

	void processAudio(const ProcessArgs& args) override {
#ifdef PUSHRACK_APP
		pageTick(args.sampleTime);
#endif
		float glide = params[GLIDE_PARAM].getValue();
		float press = params[PRESS_PARAM].getValue();
		outputs[POLY_VOCT_OUTPUT].setChannels(kVoices);
		outputs[POLY_GATE_OUTPUT].setChannels(kVoices);
		outputs[POLY_VEL_OUTPUT].setChannels(kVoices);
		outputs[POLY_PRESS_OUTPUT].setChannels(kVoices);
		for (int i = 0; i < kVoices; i++) {
			Voice& v = voices_[i];
			if (glide > 0.f)
				v.volts += (v.target - v.volts) * std::min(1.f, args.sampleTime / glide);
			else
				v.volts = v.target;
			outputs[POLY_VOCT_OUTPUT].setVoltage(v.volts, i);
			if (v.retrig > 0)
				v.retrig--;
			outputs[POLY_GATE_OUTPUT].setVoltage(v.gate && v.retrig == 0 ? 10.f : 0.f, i);
			outputs[POLY_VEL_OUTPUT].setVoltage(v.velocity * 10.f, i);
			outputs[POLY_PRESS_OUTPUT].setVoltage(v.pressure * press * 10.f, i);
		}
		outputs[MONO_VOCT_OUTPUT].setVoltage(voice::semitoneToVolts(lastPitch_));
		outputs[MONO_GATE_OUTPUT].setVoltage(lastGate_ && anyGate() ? 10.f : 0.f);
		outputs[ENERGY_OUTPUT].setVoltage(energy_ * 10.f);
		// The machine next door: the voices as they leave the jacks.
		core::NoteFrame f;
		f.channels = kVoices < core::kLinkVoices ? kVoices : core::kLinkVoices;
		for (int i = 0; i < f.channels; i++) {
			const Voice& v = voices_[i];
			f.pitch[i] = v.volts;
			f.gate[i] = v.gate && v.retrig == 0 ? 10.f : 0.f;
			f.vel[i] = v.velocity;
			f.press[i] = v.pressure * press;
		}
		core::NoteFrame mono;  // a mono machine: the last note, as the mono jacks give it
		mono.channels = 1;
		mono.pitch[0] = voice::semitoneToVolts(lastPitch_);
		mono.gate[0] = lastGate_ && anyGate() ? 10.f : 0.f;
		mono.vel[0] = 0.8f;
		for (int i = 0; i < kVoices; i++)
			if (voices_[i].gate && voices_[i].pitch == lastPitch_) {
				mono.vel[0] = voices_[i].velocity;
				mono.press[0] = voices_[i].pressure * press;
			}
		guest_.notes(*this, "Keys", args.frame, f, "KEYS", &mono);
	}

	// --- Push view ------------------------------------------------------------------
	void render(core::Canvas& c) override {
		const theory::Scale& s = scale();
		for (int row = 0; row < 8; row++)
			for (int col = 0; col < 8; col++) {
				int deg = theory::floorMod(degreeAt(row, col), s.size);
				bool isRoot = deg == 0;
				PushColor pc = isRoot ? PushColor::Cyan : theory::isThirdOrFifth(s, deg) ? PushColor::CyanDim : PushColor::DarkGrey;
				if (Voice* v = findVoice(row, col))
					pc = v->gate ? PushColor::White : PushColor::Grey;
				c.setPad(row, col, pc);
			}
		c.setLower(0, latch_ ? ButtonColor::Green : ButtonColor::Amber, latch_ ? Led::Full : Led::Dim);
		c.setLower(1, mono_ ? ButtonColor::Green : ButtonColor::Amber, mono_ ? Led::Full : Led::Dim);
		c.setLower(2, chord_ ? ButtonColor::Green : ButtonColor::Amber, chord_ ? Led::Full : Led::Dim);
		c.setLower(3, arpMode_ ? ButtonColor::Green : ButtonColor::Amber, arpMode_ ? Led::Full : Led::Dim);
		for (int i = 4; i < 8; i++)
			c.setLower(i, ButtonColor::Off);
		if (repeatHeld_)
			for (int i = 0; i < 8; i++)
				c.setScene(i, i == repeatRate_ ? ButtonColor::Green : ButtonColor::Amber, i == repeatRate_ ? Led::Full : Led::Dim);
		else
			for (int i = 0; i < 8; i++)
				c.setScene(i, i + 1 == rows() ? ButtonColor::Green : ButtonColor::Amber, i + 1 == rows() ? Led::Full : Led::Dim);
		c.setButton(push::Button::Repeat, repeatHeld_ ? Led::Full : Led::Dim);
		c.setButton(push::Button::OctaveUp, octaveShift_ > 0 ? Led::Full : Led::Dim);
		c.setButton(push::Button::OctaveDown, octaveShift_ < 0 ? Led::Full : Led::Dim);
		c.setButton(push::Button::Delete, Led::Dim);
		c.setButton(push::Button::Shift, shiftHeld() ? Led::Full : Led::Dim);

		char buf[24];
		c.setBlock(0, 0, "KEYS");
		std::snprintf(buf, sizeof(buf), "%s %s", s.name, theory::noteName(root()));
		c.setBlock(0, 1, buf);
		static const char* kArpNames[5] = {"", " arp up", " arp dn", " arp ud", " arp rnd"};
		std::snprintf(buf, sizeof(buf), "%s%s%s%s", latch_ ? "latch " : "", mono_ ? "mono" : "poly", chord_ ? " chord" : "", kArpNames[arpMode_]);
		c.setBlock(0, 2, buf);
		if (repeatHeld_)
			std::snprintf(buf, sizeof(buf), "repeat %s", core::kRepeatRateNames[repeatRate_]);
		else
			std::snprintf(buf, sizeof(buf), "last %s%d", theory::noteName(lastPitch_), 4 + theory::floorDiv(lastPitch_, 12));
		c.setBlock(0, 3, buf);
		for (int i = 0; i < 8; i++)
			c.setColumn(1, i, kEncoderLabels[i]);
		int oct = static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())) + octaveShift_;
		std::snprintf(buf, sizeof(buf), "%+d", oct);
		c.setColumn(2, 0, buf);
		std::snprintf(buf, sizeof(buf), "%d", rows());
		c.setColumn(2, 1, buf);
		std::snprintf(buf, sizeof(buf), "%dms", static_cast<int>(params[GLIDE_PARAM].getValue() * 1000.f));
		c.setColumn(2, 2, buf);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[VELCURVE_PARAM].getValue() * 100.f));
		c.setColumn(2, 3, buf);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[PRESS_PARAM].getValue() * 100.f));
		c.setColumn(2, 4, buf);
		std::snprintf(buf, sizeof(buf), "%+d", static_cast<int>(std::lround(params[TRANSPOSE_PARAM].getValue())));
		c.setColumn(2, 5, buf);
		c.setColumn(2, 6, "");
		c.setColumn(2, 7, "");
		if (guest_.playing && guest_.hostNow())
			setStatus("%s %s  oct %+d  > %s", s.name, theory::noteName(root()), oct, guest_.hostNow());
		else
			setStatus("%s %s  oct %+d", s.name, theory::noteName(root()), oct);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "energy", json_real(energy_));
		json_object_set_new(rootJ, "latch", json_boolean(latch_));
		json_object_set_new(rootJ, "mono", json_boolean(mono_));
		json_object_set_new(rootJ, "octaveShift", json_integer(octaveShift_));
		json_object_set_new(rootJ, "repeatRate", json_integer(repeatRate_));
		json_object_set_new(rootJ, "chord", json_boolean(chord_));
		json_object_set_new(rootJ, "arp", json_integer(arpMode_));
#ifdef PUSHRACK_APP
		if (arpGate_ < 1.f)
			json_object_set_new(rootJ, "arpGate", json_real(arpGate_));
#endif
		guest_.toJson(rootJ);
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		guest_.fromJson(rootJ);  // absent (old patch): on
		if (json_t* v = json_object_get(rootJ, "energy"))
			energy_ = math::clamp(static_cast<float>(json_real_value(v)), 0.f, 1.f);
		if (json_t* v = json_object_get(rootJ, "latch"))
			latch_ = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "mono"))
			mono_ = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "octaveShift"))
			octaveShift_ = math::clamp(static_cast<int>(json_integer_value(v)), -4, 4);
		if (json_t* v = json_object_get(rootJ, "repeatRate"))
			repeatRate_ = math::clamp(static_cast<int>(json_integer_value(v)), 0, 7);
		if (json_t* v = json_object_get(rootJ, "chord"))
			chord_ = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "arp"))
			arpMode_ = math::clamp(static_cast<int>(json_integer_value(v)), 0, 4);
#ifdef PUSHRACK_APP
		json_t* gate = json_object_get(rootJ, "arpGate");
		arpGate_ = gate ? math::clamp(static_cast<float>(json_number_value(gate)), 0.05f, 1.f) : 1.f;
#endif
	}
};

struct KeysWidget : SmallPanel {
	KeysWidget(Keys* module)
		: SmallPanel(module, cernes::guestGeom::kHpKeys, PanelSpec{
			"KEYS", 0x2FDCD6,
			"Scale-locked keyboard · 8 voices",
			false,
			"V/OCT + GATE → any voice, or into Push Loop",
			{
				"Every pad is a note of the mood, root notes lit. Each row starts a few notes higher "
				"(scene buttons set the row offset).",
				"Lower row: 1 = latch, 2 = mono/legato, 3 = chord mode (a triad per pad), "
				"4 = arpeggio (press again: up, down, up-down, random, off). Hold Repeat for rolls.",
				"Encoders: Octave, Rows, Glide, VelCurve, Press, Transpose. Octave ± shifts the grid.",
			},
			{
				{"POLY ×8", {
					{Keys::POLY_VOCT_OUTPUT, "V/OCT", JackKind::Poly}, {Keys::POLY_GATE_OUTPUT, "GATE", JackKind::Poly},
					{Keys::POLY_VEL_OUTPUT, "VEL", JackKind::Poly}, {Keys::POLY_PRESS_OUTPUT, "PRESS", JackKind::Poly},
				}},
				{"LAST NOTE", {
					{Keys::MONO_VOCT_OUTPUT, "V/OCT"}, {Keys::MONO_GATE_OUTPUT, "GATE"}, {Keys::ENERGY_OUTPUT, "ENERGY"},
				}},
			}, cernes::kIdKeys, "Dorian D  oct +0"}) {}

	void appendContextMenu(Menu* menu) override {
		InstrumentPanel::appendContextMenu(menu);
		if (auto* m = dynamic_cast<Keys*>(module))
			m->guest_.menu(menu, "Play it (CANOPEE, RACINE, BRUME...)", false);
	}
#ifdef PUSHRACK_APP
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		(void) word;
		auto* m = dynamic_cast<Keys*>(module);
		if (!m)
			return false;
		if (!std::strcmp(verb, "off"))
			return smallDo(Keys::PG_OFF);
		if (!std::strcmp(verb, "pad"))
			return smallDo(Keys::PG_PAD, n);
		if (!std::strcmp(verb, "held")) {  // "12,40": row * 8 + col of each pad held
			const uint64_t h = m->heldPads.load(std::memory_order_relaxed);
			for (int i = 0; i < 64; i++)
				if ((h >> i) & 1)
					said += (said.empty() ? "" : ",") + std::to_string(i);
			return true;
		}
		return false;
	}
#endif
};

Model* modelKeys = createModel<Keys, KeysWidget>("Keys");
