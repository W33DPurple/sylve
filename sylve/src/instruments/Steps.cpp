// Steps — a neutral 8-lane step sequencer with pitch in the mood scale.
// No sound of its own: gate + V/oct per lane, plus polyphonic outputs.
//
// Pads (row 0 = bottom):
//   rows 4-7  the 32 steps of the selected lane (tap = on/off; the white
//             pad is the playhead). Hold a step and tap the ladder to pitch
//             it; hold a step and turn encoders 1-4 to edit it.
//   rows 0-3  pitch ladder: 32 scale degrees, bottom-left = lowest. Tap
//             alone = sets the "pen" pitch used for the next steps you add,
//             and previews it on the lane's output.
// Lower row = select lane. Scene buttons = lane length presets.
// Delete + step = clear step, Delete + lane button = clear lane,
// Duplicate + lane button = copy the selected lane there.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/InstrumentPanel.hpp"
#include "../facades/ParamSheet.hpp"  // (app) its page
#include "../core/cernes/GuestGeom.hpp"  // (CERNES) its width, its identity
#include "HomeGrammar.hpp"
#include "GuestSide.hpp"  // (réanalyse 4) guest of the machine next door
#include "Voice.hpp"

#include <cstdio>
#include <cstring>

using namespace push;

namespace {

constexpr int kLanes = 8;
constexpr int kSteps = 32;
constexpr int kLengths[8] = {4, 6, 8, 12, 16, 24, 32, 5};
constexpr int kDivTicks[4] = {6, 12, 3, 24};  // 1/16, 1/8, 1/32, 1/4
constexpr const char* kDivNames[4] = {"1/16", "1/8", "1/32", "1/4"};
constexpr const char* kEncoderLabels[8] = {"Pitch", "Vel", "Prob", "Gate", "Octave", "Div", "Swing", "Transp"};
const PushColor kLaneColors[kLanes] = {
	PushColor::Red, PushColor::Amber, PushColor::Yellow, PushColor::Green,
	PushColor::Cyan, PushColor::Blue, PushColor::Orchid, PushColor::Pink,
};

struct Step {
	bool on = false;
	int8_t degree = 0;    // scale degree 0..31 (ladder position)
	uint8_t vel = 100;    // 1..127
	uint8_t prob = 100;   // 0..100
	uint8_t gate = 50;    // % of the step
};

struct Lane {
	Step steps[kSteps];
	int length = 16;
	void clear() {
		for (auto& s : steps)
			s = Step();
		length = 16;
	}
};

}  // namespace

struct Steps : Instrument
#ifdef PUSHRACK_APP
	, appcore::Small
#endif
{
	enum ParamId { ENUMS(OCTAVE_PARAM, kLanes), ENUMS(DIV_PARAM, kLanes), ENUMS(SWING_PARAM, kLanes), ENUMS(TRANSP_PARAM, kLanes), NUM_PARAMS };
	enum InputId { NUM_INPUTS };
	enum OutputId { ENUMS(GATE_OUTPUT, kLanes), ENUMS(VOCT_OUTPUT, kLanes), POLY_GATE_OUTPUT, POLY_VOCT_OUTPUT, POLY_VEL_OUTPUT, END_OUTPUT, POLY_END_OUTPUT, NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };

	Lane lanes_[kLanes];
	voice::Rng rng_;
	int selected_ = 0;
	bool mute_[kLanes] = {};
	int heldStep_ = -1;
	int heldLane_ = -1;  // lane of heldStep_ (the selection may change meanwhile)
	int pen_ = 7;            // ladder degree for new steps
	int lastEdited_ = -1;    // step shown on the encoders
	bool deleteHeld_ = false, dupHeld_ = false;
	float energy_ = 0.5f;
	int pos_[kLanes] = {};
	float gateLeft_[kLanes] = {};
#ifdef PUSHRACK_APP
	uint16_t serial_[kLanes] = {}, nextNote_ = 0;
	int lead_ = 0;
	bool clocked_ = false;
	void onPanic() override {
		for (float& left : gateLeft_) left = 0.f;
	}
#endif
	// (réanalyse 4) Guest of the machine next door (core/Guests.hpp): its four
	// MOD jacks with no cable get the pitch CV of lanes 1-4 (core/GuestFeed.hpp),
	// a step sequence of modulation.
	GuestSide guest_;
#ifdef PUSHRACK_APP
	int guestMode(int, int set) override { return guest_.noteMode(set); }
#endif
	float volts_[kLanes] = {};
	float vel_[kLanes] = {};
	float sampleRate_ = 48000.f;
	dsp::PulseGenerator end_[kLanes];

	Steps() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int t = 0; t < kLanes; t++) {
			std::string n = string::f("Lane %d ", t + 1);
			configParam(OCTAVE_PARAM + t, -3.f, 3.f, 0.f, n + "octave");
			configSwitch(DIV_PARAM + t, 0.f, 3.f, 0.f, n + "division", {"1/16", "1/8", "1/32", "1/4"});
			configParam(SWING_PARAM + t, 0.f, 1.f, 0.f, n + "swing");
			configParam(TRANSP_PARAM + t, -7.f, 7.f, 0.f, n + "transpose (degrees)");
			paramQuantities[OCTAVE_PARAM + t]->snapEnabled = true;
			paramQuantities[TRANSP_PARAM + t]->snapEnabled = true;
			configOutput(GATE_OUTPUT + t, n + "gate");
			configOutput(VOCT_OUTPUT + t, n + "V/oct");
		}
		configOutput(POLY_GATE_OUTPUT, "Gates (8 ch)");
		configOutput(POLY_VOCT_OUTPUT, "V/oct (8 ch)");
		configOutput(POLY_VEL_OUTPUT, "Velocities (8 ch)");
		configOutput(END_OUTPUT, "End of lane 1 (trigger)");
		configOutput(POLY_END_OUTPUT, "End of each lane (8 ch)");
		rng_.seed(2024);
#ifdef PUSHRACK_APP
		openSeq(kAppLines, kLanes, kAppWords, AW_COUNT);
#endif
		// A small starter line on lane 1 so it is audible right away.
		int starter[8] = {0, 4, 7, 4, 9, 7, 4, 2};
		for (int i = 0; i < 8; i++) {
			lanes_[0].steps[i * 2].on = true;
			lanes_[0].steps[i * 2].degree = static_cast<int8_t>(7 + starter[i]);
		}
	}

	const char* pushName() const override { return "STEPS"; }
	// Step 2c, the common grammar.
	core::UndoSlot<Lane> undo_;
	bool fixedHeld_ = false;
#ifdef PUSHRACK_APP
	void keepLane(int lane, const char* what) { pageNewest_ = false, undo_.keep(lane, lanes_[lane], "lane %d %s", lane + 1, what); }
	uint32_t undoStamp() const override { return undo_.serial + pageSerial_; }

	// (app) What its page sets and shows (core/AppSmall.hpp, core/AppSteps.hpp): the settings, the eight lanes. A gesture of
	// the page is one entry of Undo: the lanes and the mutes as they were before it.
	enum Own { OW_ENERGY, OW_LEN };
	enum AppWord { AW_ON, AW_S, AW_VEL, AW_PROB, AW_GATE, AW_COUNT };
	enum PageAsk { PG_COPY, PG_PASTE, PG_DOUBLE, PG_TURN, PG_CLEAR, PG_CLEAR_ALL, PG_GEN, PG_MUTATE };  // `b`: the lane
	static constexpr const char* kAppLines[kLanes] = {"T0", "T1", "T2", "T3", "T4", "T5", "T6", "T7"};
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"s", 1.f}, {"v", 1.f}, {"p", 1.f}, {"g", 0.01f}};
	struct Page {
		Lane lanes[kLanes];
		bool mute[kLanes] = {};
	};
	Page was_;                 // before the last gesture of the page
	bool pageNewest_ = false;  // that gesture is the last change: Undo takes it back
	bool pageUndone_ = false;
	unsigned pageSerial_ = 0;
	int pageGesture_ = -1;
	const char* pageWhat_ = "";
	Lane clip_;
	std::atomic<bool> clipOn_{false};
	void keepPage(const char* what) {
		for (int t = 0; t < kLanes; t++)
			was_.lanes[t] = lanes_[t], was_.mute[t] = mute_[t];
		pageWhat_ = what, pageNewest_ = true, pageUndone_ = false, pageSerial_++;
	}
	void swapPage() {
		for (int t = 0; t < kLanes; t++)
			std::swap(was_.lanes[t], lanes_[t]), std::swap(was_.mute[t], mute_[t]);
		pageUndone_ = !pageUndone_;
		flash("%s: %s", pageUndone_ ? "UNDO" : "REDO", pageWhat_);
	}
	const appcore::SmallParam* smallParams(int& n) const override {
		static const appcore::SmallParam k[] = {
			{"OCTAVE#", OCTAVE_PARAM, kLanes, "%+.0f"},
			{"DIV#", DIV_PARAM, kLanes},
			{"SWING#", SWING_PARAM, kLanes, "%.0f%%", 100.f},
			{"TRANSP#", TRANSP_PARAM, kLanes, "%+.0f notes"},
		};
		return appcore::allOf(k, n);
	}
	const appcore::SmallOwn* smallOwns(int& n) const override {  // in the order of Own
		static const appcore::SmallOwn k[] = {
			{"ENERGY", "Energy", 0.f, 1.f, 0.5f},
			{"LEN#", "Length", 1.f, 32.f, 16.f, nullptr, "%.0f steps", 1.f, kLanes, true},
		};
		return appcore::allOf(k, n);
	}
	float ownGet(int n, int t) const override { return n == OW_ENERGY ? energy_ : static_cast<float>(lanes_[t].length); }
	void ownSet(int n, int t, float v) override {
		if (n == OW_ENERGY)
			energy_ = v;
		else if (n == OW_LEN)
			lanes_[t].length = math::clamp(static_cast<int>(v), 1, kSteps);
	}
	/// The page counts a note in semitones over the root under the ladder: the "0" of a lane is that root, its octave with it.
	int ladderFloor() const { return 12 * theory::floorDiv(-7, scale().size); }
	int semisOf(int degree) const { return theory::degreePitch(scale(), 0, degree - 7, 0) - ladderFloor(); }
	int degreeOf(int semis) const {
		int best = 0;
		for (int d = 1; d < kSteps; d++)
			if (std::abs(semisOf(d) - semis) < std::abs(semisOf(best) - semis))
				best = d;
		return best;
	}
	void appStep(const core::EditAsk& a) {
		const int t = a.element, i = a.b, v = static_cast<int>(std::lround(std::isfinite(a.v) ? a.v : 0.f));
		if (t < 0 || t >= kLanes || i < 0 || i >= kSteps || a.a == appcore::kLineSolo)
			return;
		if (a.gesture != pageGesture_ || !pageNewest_ || pageUndone_)
			keepPage("steps");
		pageGesture_ = a.gesture;
		Lane& L = lanes_[t];
		Step& s = L.steps[i];
		switch (a.a) {
			case appcore::kStepClear: s = Step(); break;
			case appcore::kStepCopy:  // from lane * 128 + step, as the lanes were
				if (v >= 0 && v / 128 < kLanes && v % 128 < kSteps)
					s = was_.lanes[v / 128].steps[v % 128];
				break;
			case appcore::kStepEnd: L.length = i + 1; break;
			case appcore::kLineMute: mute_[t] = v != 0; break;
			case AW_ON: s.on = v != 0; break;
			case AW_S:
				s.degree = static_cast<int8_t>(degreeOf(v));
				pen_ = s.degree;
				if (!running())  // as the ladder: it is heard
					trigger(t, s, 0.25f);
				break;
			case AW_VEL: s.vel = static_cast<uint8_t>(math::clamp(v, 1, 127)); break;
			case AW_PROB: s.prob = static_cast<uint8_t>(math::clamp(v, 0, 100)); break;
			case AW_GATE: s.gate = static_cast<uint8_t>(math::clamp(v, 5, 100)); break;
			default: break;
		}
	}
	/// Another line on the notes of the scale; `near`: a third of its steps only.
	void newLine(Lane& L, bool nearly) {
		static constexpr int kDegrees[8] = {0, 0, 2, 4, 4, 6, 7, 9};
		for (int i = 0; i < L.length; i++) {
			if (nearly && !rng_.chance(0.3f))
				continue;
			L.steps[i] = Step();
			if (!rng_.chance(i % 4 ? 0.4f : 0.8f))
				continue;
			L.steps[i].on = true;
			L.steps[i].degree = static_cast<int8_t>(7 + kDegrees[rng_.below(8)]);
			L.steps[i].vel = static_cast<uint8_t>(70 + rng_.below(50));
		}
	}
	void smallAsk(const core::EditAsk& a) override {
		if (a.op == core::EA_STEP)
			appStep(a);
		if (a.op != core::EA_ACTION || a.b < 0 || a.b >= kLanes)
			return;
		Lane& L = lanes_[a.b];
		switch (a.a) {
			case PG_COPY: clip_ = L, clipOn_.store(true, std::memory_order_relaxed); break;
			case PG_PASTE:
				if (clipOn_.load(std::memory_order_relaxed))
					keepPage("lane pasted"), L = clip_;
				break;
			case PG_DOUBLE:
				if (2 * L.length <= kSteps)
					keepPage("lane doubled"), homeloop::doubleSteps(L.steps, L.length, kSteps);
				break;
			case PG_TURN:
				keepPage("lane turned");
				std::rotate(L.steps, L.steps + L.length - 1, L.steps + L.length);
				break;
			case PG_CLEAR: {
				keepPage("lane cleared");
				const int length = L.length;
				L.clear(), L.length = length;
				break;
			}
			case PG_CLEAR_ALL:
				keepPage("every lane cleared");
				for (Lane& l : lanes_) {
					const int length = l.length;
					l.clear(), l.length = length;
				}
				break;
			case PG_GEN: keepPage("another line"), newLine(L, false); break;
			case PG_MUTATE: keepPage("line changed"), newLine(L, true); break;
			default: break;
		}
	}
	void smallShow() override {
		appcore::StepsBoard& b = editor.steps;
		if (!b.asked())
			return;
		for (int t = 0; t < kLanes; t++) {
			for (int i = 0; i < kSteps; i++) {
				const Step& s = lanes_[t].steps[i];
				b.put(t, i, AW_ON, s.on), b.put(t, i, AW_S, semisOf(s.degree)), b.put(t, i, AW_VEL, s.vel), b.put(t, i, AW_PROB, s.prob), b.put(t, i, AW_GATE, s.gate);
			}
			b.lineIs(t, lanes_[t].length, running() && seqOn ? pos_[t] : -1, math::clamp(60 + root() + ladderFloor() + 12 * ip(OCTAVE_PARAM, t), 0, 127));
			b.lineSays(t, nullptr, mute_[t], false);
		}
		b.shown();
	}
#else
	void keepLane(int lane, const char* what) { undo_.keep(lane, lanes_[lane], "lane %d %s", lane + 1, what); }
	uint32_t undoStamp() const override { return undo_.serial; }
#endif
	void onFocusChanged(bool focused) override {
		if (!focused)
			fixedHeld_ = false;
	}
	// Automation: encoders 5-8 are Rack params of the selected lane (octave,
	// division, swing, transpose). Encoders 1-4 edit a step: not automated.
	int autoTarget(int encoder) const override {
		static const int kFirst[4] = {OCTAVE_PARAM, DIV_PARAM, SWING_PARAM, TRANSP_PARAM};
		return encoder >= 4 && encoder < 8 ? kFirst[encoder - 4] + selected_ : -1;
	}
	// Record has nothing to write here (the steps are tapped); the button is
	// forwarded so that Double and Fixed Length + step work as on the machines.
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	void legend(core::Legend& l, bool shiftLayer) const override {
		uint32_t muted = 0;
		for (int i = 0; i < kLanes && i < 8; i++)
			muted |= mute_[i] ? 1u << i : 0u;
		homelegend::tracks(l, shiftLayer, "LANE", selected_, muted, kLengths, lanes_[selected_].length);
	}
	PushColor pushColor() const override { return PushColor::Yellow; }
	ButtonColor slotColor() const override { return ButtonColor::Yellow; }

	static int stepAt(int row, int col) { return (7 - row) * 8 + col; }
	static int ladderAt(int row, int col) { return row * 8 + col; }
	int ip(int param, int lane) { return static_cast<int>(std::lround(params[param + lane].getValue())); }

	int pitchOf(int lane, const Step& s) {
		// Ladder degree 0..31 is centred: degree 7 = root of the base octave.
		int degree = s.degree - 7 + ip(TRANSP_PARAM, lane);
		return theory::degreePitch(scale(), root(), degree, ip(OCTAVE_PARAM, lane));
	}

	void trigger(int lane, const Step& s, float stepSeconds) {
#ifdef PUSHRACK_APP
		if (!++nextNote_) ++nextNote_;  // zero means no retrigger information
		serial_[lane] = nextNote_;
		lead_ = lane;
#endif
		volts_[lane] = voice::semitoneToVolts(pitchOf(lane, s));
		vel_[lane] = s.vel / 127.f;
		gateLeft_[lane] = std::max(0.003f, stepSeconds * s.gate / 100.f);
	}

	// --- Push events ------------------------------------------------------------
	void onPushEvent(const PushEvent& e) override {
		Lane& L = lanes_[selected_];
		switch (e.type) {
			case PushEvent::Type::PadDown:
				if (e.row >= 4) {
					int st = stepAt(e.row, e.col);
					Step& s = L.steps[st];
					if (fixedHeld_) {  // Fixed Length + step = the last step
						L.length = st + 1;
						flash("LAST STEP: %d", st + 1);
						break;
					}
					if (deleteHeld_) {
						if (s.on)
							keepLane(selected_, "step erased");
						s = Step();
						break;
					}
					heldStep_ = st;
					heldLane_ = selected_;
					lastEdited_ = st;
					if (!s.on) {
						s.on = true;
						s.degree = static_cast<int8_t>(pen_);
						s.vel = static_cast<uint8_t>(std::max(30, static_cast<int>(e.value)));
						stepTouchedOn_ = true;
					}
					else
						stepTouchedOn_ = false;
				}
				else {
					int deg = ladderAt(e.row, e.col);
					pen_ = deg;
					if (heldStep_ >= 0) {
						Lane& H = lanes_[heldLane_];
						H.steps[heldStep_].degree = static_cast<int8_t>(deg);
						H.steps[heldStep_].on = true;
						stepTouchedOn_ = true;  // do not toggle off on release
					}
					// Preview on the lane output.
					Step p;
					p.degree = static_cast<int8_t>(deg);
					p.vel = static_cast<uint8_t>(std::max(30, static_cast<int>(e.value)));
					trigger(selected_, p, 0.25f);
				}
				break;
			case PushEvent::Type::PadUp:
				if (e.row >= 4 && stepAt(e.row, e.col) == heldStep_) {
					// A plain tap on an "on" step turns it off; if the ladder or
					// encoders were used while holding, keep it.
					if (!stepTouchedOn_ && !stepEdited_) {
						keepLane(heldLane_, "step off");
						lanes_[heldLane_].steps[heldStep_].on = false;
					}
					heldStep_ = -1;
					heldLane_ = -1;
					stepEdited_ = false;
				}
				break;
			case PushEvent::Type::LowerButton:
				if (!e.down)
					break;
				if (deleteHeld_) {
					keepLane(e.index, "cleared");
					lanes_[e.index].clear();
				}
				else if (dupHeld_) {
					if (e.index != selected_)
						keepLane(e.index, "overwritten");
					lanes_[e.index] = lanes_[selected_];
				}
				else if (shiftHeld())
					mute_[e.index] = !mute_[e.index];
				else
					selected_ = e.index;
				break;
			case PushEvent::Type::SceneButton:
				if (e.down)
					L.length = kLengths[e.index];
				break;
			case PushEvent::Type::Encoder:
				onEncoder(static_cast<int>(e.encoder), e.delta);
				break;
			case PushEvent::Type::Button:
				if (e.button == push::Button::Delete)
					deleteHeld_ = e.down;
				else if (e.button == push::Button::Duplicate)
					dupHeld_ = e.down;
				else if (e.button == push::Button::FixedLength)
					fixedHeld_ = e.down;
				else if (e.button == push::Button::Undo && e.down) {
#ifdef PUSHRACK_APP
					if (pageNewest_) {
						swapPage();
						break;
					}
#endif
					if (undo_.armed && undo_.swap(lanes_[undo_.index]))
						flash("%s: %s", undo_.verb(), undo_.what);
					else
						flash("UNDO: nothing to undo");
				}
				else if (e.button == push::Button::Double && e.down && !shiftHeld()) {
					if (2 * L.length > kSteps)
						flash("DOUBLE: no room (32 steps)");
					else {
						keepLane(selected_, "doubled");
						homeloop::doubleSteps(L.steps, L.length, kSteps);
						flash("DOUBLE: lane %d, %d steps", selected_ + 1, L.length);
					}
				}
				else if (e.button == push::Button::Record && e.down)
					flash("RECORD: nothing to record here");
				break;
			case PushEvent::Type::Strip:
				energy_ = e.strip;
				break;
			default:
				break;
		}
	}
	bool stepTouchedOn_ = false;
	bool stepEdited_ = false;

	void onEncoder(int idx, int delta) {
		Lane& L = heldStep_ >= 0 ? lanes_[heldLane_] : lanes_[selected_];
		int target = heldStep_ >= 0 ? heldStep_ : lastEdited_;
		float fine = shiftHeld() ? 0.1f : 1.f;
		auto nudgeParam = [&](int param) {
			ParamQuantity* q = paramQuantities[param];
			float step = q->snapEnabled ? (delta > 0 ? 1.f : -1.f) : (q->maxValue - q->minValue) * 0.02f * delta * fine;
			params[param].setValue(math::clamp(params[param].getValue() + step, q->minValue, q->maxValue));
		};
		switch (idx) {
			case 0: case 1: case 2: case 3: {
				if (target < 0)
					break;
				Step& s = L.steps[target];
				if (heldStep_ >= 0)
					stepEdited_ = true;
				if (idx == 0)
					s.degree = static_cast<int8_t>(math::clamp(s.degree + (delta > 0 ? 1 : -1), 0, kSteps - 1));
				else if (idx == 1)
					s.vel = static_cast<uint8_t>(math::clamp(s.vel + delta * 4, 1, 127));
				else if (idx == 2)
					s.prob = static_cast<uint8_t>(math::clamp(s.prob + delta * 5, 0, 100));
				else
					s.gate = static_cast<uint8_t>(math::clamp(s.gate + delta * 5, 5, 100));
				break;
			}
			case 4: nudgeParam(OCTAVE_PARAM + selected_); break;
			case 5: nudgeParam(DIV_PARAM + selected_); break;
			case 6: nudgeParam(SWING_PARAM + selected_); break;
			case 7: nudgeParam(TRANSP_PARAM + selected_); break;
			default: break;
		}
	}

	// --- clock --------------------------------------------------------------------
	void onTransportReset() override {
		for (auto& p : pos_)
			p = 0;
	}

	void onTick(int64_t tick) override {
#ifdef PUSHRACK_APP
		if (!seqOn)
			return;
#endif
		float bpm = std::max(transport().bpm.load(std::memory_order_relaxed), 20.f);
		float globalSwing = swing();
		for (int t = 0; t < kLanes; t++) {
			int div = kDivTicks[ip(DIV_PARAM, t)];
			Lane& L = lanes_[t];
			int64_t stepIndex = (tick / div) % L.length;
			int phase = static_cast<int>(tick % div);
			float sw = math::clamp(globalSwing + params[SWING_PARAM + t].getValue(), 0.f, 1.f);
			int delay = stepIndex % 2 == 1 ? static_cast<int>(sw * (div / 2)) : 0;
			if (phase != delay)
				continue;
			pos_[t] = static_cast<int>(stepIndex);
			if (stepIndex == 0 && tick > 0)
				end_[t].trigger(1e-3f);  // the lane just wrapped
			const Step& s = L.steps[stepIndex];
			if (!s.on || mute_[t])
				continue;
			float prob = s.prob / 100.f * (0.5f + energy_);
			if (!rng_.chance(prob))
				continue;
			float stepSeconds = div / static_cast<float>(core::kPPQN) * 60.f / bpm;
			trigger(t, s, stepSeconds);
		}
	}

	// --- outputs ----------------------------------------------------------------------
	void processAudio(const ProcessArgs& args) override {
#ifdef PUSHRACK_APP
		smallTick();
		const bool clocked = running() && seqOn;
		if (clocked_ && !clocked) onPanic();  // let go on Stop, still audition while stopped
		clocked_ = clocked;
#endif
		sampleRate_ = args.sampleRate;
		outputs[POLY_GATE_OUTPUT].setChannels(kLanes);
		outputs[POLY_VOCT_OUTPUT].setChannels(kLanes);
		outputs[POLY_VEL_OUTPUT].setChannels(kLanes);
		outputs[POLY_END_OUTPUT].setChannels(kLanes);
#ifdef PUSHRACK_APP
		static_assert(kLanes <= core::kLinkVoices);
		core::NoteFrame notes, mono;
		notes.channels = kLanes;
#endif
		for (int t = 0; t < kLanes; t++) {
			bool end = end_[t].process(args.sampleTime);
			outputs[POLY_END_OUTPUT].setVoltage(end ? 10.f : 0.f, t);
			if (t == 0)
				outputs[END_OUTPUT].setVoltage(end ? 10.f : 0.f);
			bool gate = gateLeft_[t] > 0.f;
			if (gate)
				gateLeft_[t] -= args.sampleTime;
			outputs[GATE_OUTPUT + t].setVoltage(gate ? 10.f : 0.f);
			outputs[VOCT_OUTPUT + t].setVoltage(volts_[t]);
			outputs[POLY_GATE_OUTPUT].setVoltage(gate ? 10.f : 0.f, t);
			outputs[POLY_VOCT_OUTPUT].setVoltage(volts_[t], t);
			outputs[POLY_VEL_OUTPUT].setVoltage(vel_[t] * 10.f, t);
#ifdef PUSHRACK_APP
			notes.pitch[t] = volts_[t];
			notes.gate[t] = gate && !mute_[t] ? 10.f : 0.f;
			notes.vel[t] = vel_[t];
			notes.serial[t] = serial_[t];
#endif
		}
		float v[core::GuestFeed::kVolts];
		for (int t = 0; t < core::GuestFeed::kVolts; t++)
			v[t] = t < kLanes ? volts_[t] : 0.f;
		guest_.feed(*this, "Steps", v, 0x0F, "STEPS");
#ifdef PUSHRACK_APP
		// The MOD feed carries pitch only. Give a note host the gates too,
		// including their releases and the last active lane for a mono host.
		for (int t = 0; t < kLanes && !notes.gate[lead_]; ++t)
			if (notes.gate[t]) lead_ = t;
		mono.channels = 1;
		mono.pitch[0] = notes.pitch[lead_];
		mono.gate[0] = notes.gate[lead_];
		mono.vel[0] = notes.vel[lead_];
		mono.serial[0] = notes.serial[lead_];
		guest_.notes(*this, "Steps", args.frame, notes, "STEPS", &mono);
#endif
	}

	// --- Push view ---------------------------------------------------------------------
	void render(core::Canvas& c) override {
		Lane& L = lanes_[selected_];
		PushColor hue = kLaneColors[selected_];
		for (int st = 0; st < kSteps; st++) {
			int row = 7 - st / 8, col = st % 8;
			const Step& s = L.steps[st];
			PushColor pc = st >= L.length ? PushColor::Off
			             : s.on ? (s.vel >= 110 ? light(hue) : hue)
			             : (st % 4 == 0 ? PushColor::DarkGrey : dark(hue));
			if (running() && st == pos_[selected_])
				pc = PushColor::White;
			if (st == heldStep_ && heldLane_ == selected_)
				pc = PushColor::Grey;
			c.setPad(row, col, pc);
		}
		// Ladder: root degrees lit, pen and held step's degree highlighted.
		int heldDeg = heldStep_ >= 0 && heldLane_ == selected_ ? L.steps[heldStep_].degree : -1;
		for (int d = 0; d < 32; d++) {
			int rel = theory::floorMod(d - 7, scale().size);
			PushColor pc = rel == 0 ? PushColor::Grey : PushColor::DarkGrey;
			if (d == pen_)
				pc = dim(hue);
			if (d == heldDeg)
				pc = PushColor::White;
			c.setPad(d / 8, d % 8, pc);
		}
		for (int i = 0; i < 8; i++)
			c.setLower(i, mute_[i] ? ButtonColor::Red : i == selected_ ? ButtonColor::Green : ButtonColor::Amber,
			           mute_[i] || i == selected_ ? Led::Full : Led::Dim);
		for (int i = 0; i < 8; i++)
			c.setScene(i, kLengths[i] == L.length ? ButtonColor::Green : ButtonColor::Amber, kLengths[i] == L.length ? Led::Full : Led::Dim);
		c.setButton(push::Button::Delete, deleteHeld_ ? Led::Full : Led::Dim);
		c.setButton(push::Button::Duplicate, dupHeld_ ? Led::Full : Led::Dim);
		c.setButton(push::Button::Undo, undo_.armed ? Led::Dim : Led::Off);
		c.setButton(push::Button::Double, 2 * lanes_[selected_].length <= kSteps ? Led::Dim : Led::Off);
		c.setButton(push::Button::Shift, shiftHeld() ? Led::Full : Led::Dim);

		char buf[24];
		c.setBlock(0, 0, "STEPS");
		std::snprintf(buf, sizeof(buf), "lane %d  len %d", selected_ + 1, L.length);
		c.setBlock(0, 1, buf);
		int shown = heldStep_ >= 0 ? heldStep_ : lastEdited_;
		if (shown >= 0)
			std::snprintf(buf, sizeof(buf), "step %d %s", shown + 1, L.steps[shown].on ? "on" : "off");
		else
			std::snprintf(buf, sizeof(buf), "tap a step");
		c.setBlock(0, 2, buf);
		std::snprintf(buf, sizeof(buf), "pos %d  E%d%%", pos_[selected_] + 1, static_cast<int>(energy_ * 100.f));
		c.setBlock(0, 3, buf);
		for (int i = 0; i < 8; i++)
			c.setColumn(1, i, kEncoderLabels[i]);
		if (shown >= 0) {
			const Step& s = L.steps[shown];
			int pitch = pitchOf(selected_, s);
			std::snprintf(buf, sizeof(buf), "%s%d", theory::noteName(pitch), 4 + theory::floorDiv(pitch, 12));
			c.setColumn(2, 0, buf);
			std::snprintf(buf, sizeof(buf), "%d", s.vel);
			c.setColumn(2, 1, buf);
			std::snprintf(buf, sizeof(buf), "%d%%", s.prob);
			c.setColumn(2, 2, buf);
			std::snprintf(buf, sizeof(buf), "%d%%", s.gate);
			c.setColumn(2, 3, buf);
		}
		else
			for (int i = 0; i < 4; i++)
				c.setColumn(2, i, "-");
		std::snprintf(buf, sizeof(buf), "%+d", ip(OCTAVE_PARAM, selected_));
		c.setColumn(2, 4, buf);
		c.setColumn(2, 5, kDivNames[ip(DIV_PARAM, selected_)]);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[SWING_PARAM + selected_].getValue() * 100.f));
		c.setColumn(2, 6, buf);
		std::snprintf(buf, sizeof(buf), "%+d", ip(TRANSP_PARAM, selected_));
		c.setColumn(2, 7, buf);
		if (const char* fed = guest_.fed())
			setStatus("lane %d  %d/%d  > %s MOD 1-4", selected_ + 1, pos_[selected_] + 1, L.length, fed);
		else
			setStatus("lane %d  %d/%d", selected_ + 1, pos_[selected_] + 1, L.length);
	}

	// --- persistence ----------------------------------------------------------------------
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "energy", json_real(energy_));
		json_t* lanes = json_array();
		for (int t = 0; t < kLanes; t++) {
			json_t* lane = json_object();
			json_object_set_new(lane, "length", json_integer(lanes_[t].length));
			json_t* steps = json_array();
			for (const Step& s : lanes_[t].steps) {
				json_t* st = json_array();
				json_array_append_new(st, json_integer(s.on ? 1 : 0));
				json_array_append_new(st, json_integer(s.degree));
				json_array_append_new(st, json_integer(s.vel));
				json_array_append_new(st, json_integer(s.prob));
				json_array_append_new(st, json_integer(s.gate));
				json_array_append_new(steps, st);
			}
			json_object_set_new(lane, "steps", steps);
			json_array_append_new(lanes, lane);
		}
		json_object_set_new(rootJ, "lanes", lanes);
		json_object_set_new(rootJ, "selected", json_integer(selected_));
		json_object_set_new(rootJ, "pen", json_integer(pen_));
		json_t* mutes = json_array();
		for (bool m : mute_)
			json_array_append_new(mutes, json_boolean(m));
		json_object_set_new(rootJ, "mutes", mutes);
		guest_.toJson(rootJ);
#ifdef PUSHRACK_APP
		if (!seqOn)
			json_object_set_new(rootJ, "seqOff", json_true());
#endif
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		guest_.fromJson(rootJ);  // absent (old patch): on
#ifdef PUSHRACK_APP
		seqOn = !json_is_true(json_object_get(rootJ, "seqOff"));
#endif
		if (json_t* v = json_object_get(rootJ, "energy"))
			energy_ = math::clamp(static_cast<float>(json_real_value(v)), 0.f, 1.f);
		json_t* lanes = json_object_get(rootJ, "lanes");
		if (lanes)
			for (int t = 0; t < kLanes && t < static_cast<int>(json_array_size(lanes)); t++) {
				json_t* lane = json_array_get(lanes, t);
				if (json_t* l = json_object_get(lane, "length"))
					lanes_[t].length = math::clamp(static_cast<int>(json_integer_value(l)), 1, kSteps);
				json_t* steps = json_object_get(lane, "steps");
				if (!steps)
					continue;
				for (int i = 0; i < kSteps && i < static_cast<int>(json_array_size(steps)); i++) {
					json_t* st = json_array_get(steps, i);
					if (!st || json_array_size(st) < 5)
						continue;
					Step& s = lanes_[t].steps[i];
					s.on = json_integer_value(json_array_get(st, 0)) != 0;
					s.degree = static_cast<int8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(st, 1))), 0, kSteps - 1));
					s.vel = static_cast<uint8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(st, 2))), 1, 127));
					s.prob = static_cast<uint8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(st, 3))), 0, 100));
					s.gate = static_cast<uint8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(st, 4))), 5, 100));
				}
			}
		if (json_t* v = json_object_get(rootJ, "selected"))
			selected_ = math::clamp(static_cast<int>(json_integer_value(v)), 0, kLanes - 1);
		if (json_t* v = json_object_get(rootJ, "pen"))
			pen_ = math::clamp(static_cast<int>(json_integer_value(v)), 0, kSteps - 1);
		if (json_t* m = json_object_get(rootJ, "mutes"))
			for (int i = 0; i < kLanes && i < static_cast<int>(json_array_size(m)); i++)
				mute_[i] = json_boolean_value(json_array_get(m, i));
	}
};

struct StepsWidget : SmallPanel {  // `Steps` is appcore::Steps in here: the machine is ::Steps
	StepsWidget(::Steps* module)
		: SmallPanel(module, cernes::guestGeom::kHpSteps, PanelSpec{
			"STEPS", 0xFFE23C,
			"8 lanes × 32 steps · pitch in the mood · END triggers",
			false,
			"one column = one lane: gate above, V/oct below",
			{
				"Top half = the 32 steps of the selected lane (tap on/off, white = playhead). "
				"Bottom half = a pitch ladder: tap it to set the pitch new steps get, "
				"hold a step + tap the ladder to pitch that step.",
				"Hold a step and turn encoders 1–4: pitch, velocity, probability, gate length. "
				"Encoders 5–8: the lane's octave, division, swing, transpose.",
				"Lower row = lane (Shift + button = mute). Scene buttons = lane length.",
				"END fires when a lane wraps: patch it to reset or re-trigger other modules.",
			},
			{
				{"GATE PER LANE", {
					{::Steps::GATE_OUTPUT + 0, "1"}, {::Steps::GATE_OUTPUT + 1, "2"}, {::Steps::GATE_OUTPUT + 2, "3"},
					{::Steps::GATE_OUTPUT + 3, "4"}, {::Steps::GATE_OUTPUT + 4, "5"}, {::Steps::GATE_OUTPUT + 5, "6"},
					{::Steps::GATE_OUTPUT + 6, "7"}, {::Steps::GATE_OUTPUT + 7, "8"},
				}, 8},
				{"V/OCT PER LANE", {
					{::Steps::VOCT_OUTPUT + 0, "1"}, {::Steps::VOCT_OUTPUT + 1, "2"}, {::Steps::VOCT_OUTPUT + 2, "3"},
					{::Steps::VOCT_OUTPUT + 3, "4"}, {::Steps::VOCT_OUTPUT + 4, "5"}, {::Steps::VOCT_OUTPUT + 5, "6"},
					{::Steps::VOCT_OUTPUT + 6, "7"}, {::Steps::VOCT_OUTPUT + 7, "8"},
				}, 8},
				{"POLY ×8  ·  END", {
					{::Steps::POLY_GATE_OUTPUT, "GATE", JackKind::Poly}, {::Steps::POLY_VOCT_OUTPUT, "V/OCT", JackKind::Poly},
					{::Steps::POLY_VEL_OUTPUT, "VEL", JackKind::Poly},
					{::Steps::END_OUTPUT, "END 1"}, {::Steps::POLY_END_OUTPUT, "END ×8", JackKind::Poly},
				}},
			}, cernes::kIdSteps, "lane 2  5/16"}) {}

	void appendContextMenu(Menu* menu) override {
		InstrumentPanel::appendContextMenu(menu);
		if (auto* m = dynamic_cast<::Steps*>(module)) {
#ifdef PUSHRACK_APP
			m->guest_.menu(menu, "Play its notes", false);
#endif
			m->guest_.menu(menu, "Feed its MOD 1-4 (the pitch CV of lanes 1-4)");
		}
	}
#ifdef PUSHRACK_APP
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		(void) word;
		auto* m = dynamic_cast<::Steps*>(module);
		if (!m || n < 0 || n >= kLanes)
			return false;
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		if (is("paste") && !m->clipOn_.load(std::memory_order_relaxed))
			return said = "Nothing copied", false;
		if (is("double") && 2 * m->editor.steps.length[n].load(std::memory_order_relaxed) > kSteps)
			return said = "No room: 32 steps at most", false;
		const int ask = is("copy") ? ::Steps::PG_COPY : is("paste") ? ::Steps::PG_PASTE : is("double") ? ::Steps::PG_DOUBLE : is("turn") ? ::Steps::PG_TURN
		              : is("clear") ? ::Steps::PG_CLEAR : is("clearall") ? ::Steps::PG_CLEAR_ALL : is("gen") ? ::Steps::PG_GEN : is("mutate") ? ::Steps::PG_MUTATE : -1;
		return ask >= 0 && smallDo(ask, n);
	}
#endif
};

Model* modelSteps = createModel<Steps, StepsWidget>("Steps");
