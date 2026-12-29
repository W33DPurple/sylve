// Keybed — a multi-sampled instrument player. Loads what Foundation-1 (RC
// Stable Audio Tools) exports for its generated keybeds — an SFZ, a
// DecentSampler .dspreset, or a folder of WAVs named by note — and plays
// it from the pads (a scale-locked keyboard, like Keys) or from any
// sequencer through the polyphonic V/oct + gate inputs. Built-in voice:
// this module IS the sound.
//
// Pads: a note of the mood per pad, each row a few degrees higher (scene
// buttons = row offset), root notes lit. Lower row = 8 instrument slots
// (load from the context menu). Octave +/- shifts the grid. Delete = all
// notes off. Encoders: Attack, Release, Tone, Octave, Rows, Vel, Transpose,
// Space. Up to 8 voices; the CV inputs add up to 8 more channels.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/InstrumentPanel.hpp"
#include "../facades/ParamSheet.hpp"  // (app) its page
#include "../core/cernes/GuestGeom.hpp"  // (CERNES) its width, its identity
#include "HomeGrammar.hpp"
#include "GuestSide.hpp"  // (réanalyse 4) guest of the machine next door
#include "../facades/FindSound.hpp"
#include "Multisample.hpp"
#include "Voice.hpp"

#include <osdialog.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

using namespace push;

namespace {

constexpr int kSlots = 8;
constexpr int kVoices = 8;
constexpr int kCvChannels = 8;
constexpr const char* kEncoderLabels[8] = {"Attack", "Release", "Tone", "Octave", "Rows", "Vel", "Transp", "Space"};
const PushColor kHue = PushColor::Orange;

struct Voice {
	ms::ZoneVoice zv;
	voice::Adsr env;
	voice::Svf filter;
	bool active = false;
	int note = 60;
	int row = -1, col = -1;
	int source = -1;  // pad = row * 8 + col, CV channel = 100 + ch
	int slot = 0;
	float velocity = 1.f;
	float pan = 0.f;
	int64_t order = 0;
};

}  // namespace

struct Keybed : Instrument
#ifdef PUSHRACK_APP
	, appcore::Small
#endif
{
	enum ParamId { ATTACK_PARAM, RELEASE_PARAM, TONE_PARAM, OCTAVE_PARAM, ROWS_PARAM, VEL_PARAM, TRANSPOSE_PARAM, SPACE_PARAM, NUM_PARAMS };
	enum InputId { VOCT_INPUT, GATE_INPUT, VEL_INPUT, NUM_INPUTS };
	enum OutputId { LEFT_OUTPUT, RIGHT_OUTPUT, GATE_OUTPUT, NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };

	// Loaded instruments live behind pointers so a load (UI thread) is a
	// pointer swap on the engine thread and the old one is freed by the UI.
	ms::Instrument* slots_[kSlots] = {};
	std::atomic<ms::Instrument*> pending_[kSlots];
	std::atomic<ms::Instrument*> trash_{nullptr};
	std::string slotPath_[kSlots];  // what was loaded, saved with the patch
	std::string slotError_[kSlots];
	int selected_ = 0;
	int octaveShift_ = 0;
	float energy_ = 0.7f;
	Voice voices_[kVoices];
	int64_t counter_ = 0;
	bool cvGate_[kCvChannels] = {};
	float sampleRate_ = 48000.f;
	int lastNote_ = 60;
	uint32_t loads_ = 0;  // the instruments swapped in so far

	Keybed() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(ATTACK_PARAM, 0.f, 1.f, 0.05f, "Attack");
		configParam(RELEASE_PARAM, 0.f, 1.f, 0.35f, "Release");
		configParam(TONE_PARAM, 0.f, 1.f, 1.f, "Tone (lowpass)");
		configParam(OCTAVE_PARAM, -3.f, 3.f, 0.f, "Octave");
		configParam(ROWS_PARAM, 1.f, 8.f, 3.f, "Row offset (scale degrees)");
		configParam(VEL_PARAM, 0.f, 1.f, 0.6f, "Velocity sensitivity");
		configParam(TRANSPOSE_PARAM, -7.f, 7.f, 0.f, "Transpose (degrees)");
		configParam(SPACE_PARAM, 0.f, 1.f, 0.2f, "Space (send A)");
		for (int p : {OCTAVE_PARAM, ROWS_PARAM, TRANSPOSE_PARAM})
			paramQuantities[p]->snapEnabled = true;
		configInput(VOCT_INPUT, "V/oct (poly)");
		configInput(GATE_INPUT, "Gate (poly)");
		configInput(VEL_INPUT, "Velocity (poly, optional)");
		configOutput(LEFT_OUTPUT, "Left");
		configOutput(RIGHT_OUTPUT, "Right");
		configOutput(GATE_OUTPUT, "Any voice playing (gate)");
		for (auto& p : pending_)
			p.store(nullptr);
	}

	~Keybed() override {
		for (auto& p : pending_)
			delete p.exchange(nullptr);
		delete trash_.exchange(nullptr);
		for (auto* s : slots_)
			delete s;
	}

	const char* pushName() const override { return "KEYBED"; }
	// A Push Chords next door plays it with no cable (core/NoteLink.hpp).
	int linkVoices() const override { return kCvChannels; }
	const char* linkTag() const override { return "KBED"; }
	// Step 2c, the common grammar. Automation: the eight encoders are Rack params.
	int autoTarget(int encoder) const override { return encoder >= 0 && encoder < NUM_PARAMS ? encoder : -1; }
	// Record: the shared note loop records the pads and plays them back as
	// pads. The scene buttons stay the row offset: the eight loops are Record
	// held + a scene button. No latch here: pedal 1 does nothing.
	core::RecordMode recordMode() const override { return core::RecordMode::Loop; }
	// The Browse button (core/Browse.hpp): the eight slots, by the name of the
	// instrument loaded in each. Choosing one is its button of the lower row.
	int browseCount() const override { return kSlots; }
	int browseCurrent() const override { return selected_; }
	const char* browseWhat() const override { return "INSTRUMT"; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const override {
		std::snprintf(id, idSize, "%d", index + 1);
		const ms::Instrument* inst = index >= 0 && index < kSlots ? slots_[index] : nullptr;
		if (!inst) {
			std::snprintf(name, nameSize, "empty");
			return;
		}
		// The display of the Push is ASCII: the bytes of an accent are dropped.
		size_t n = 0;
		for (const char* p = inst->name.c_str(); *p && n + 1 < nameSize && n < 8; p++)
			if (static_cast<unsigned char>(*p) < 128)
				name[n++] = static_cast<unsigned char>(*p) < 32 ? ' ' : *p;
		if (nameSize)
			name[n] = 0;
	}
	void browsePageName(int, char* out, size_t size) const override { std::snprintf(out, size, "slots 1-8"); }
	void browseLoad(int index) override {
		if (index >= 0 && index < kSlots)
			selected_ = index;
	}
	void legend(core::Legend& l, bool shiftLayer) const override {
		homelegend::keybed(l, shiftLayer, selected_, loadedMask(), static_cast<int>(std::lround(params[ROWS_PARAM].value)));
	}
	uint32_t loadedMask() const {
		uint32_t mask = 0;
		for (int i = 0; i < kSlots && i < 8; i++)
			mask |= slots_[i] ? 1u << i : 0u;
		return mask;
	}
	PushColor pushColor() const override { return kHue; }
	ButtonColor slotColor() const override { return ButtonColor::Amber; }

	// --- helpers ---------------------------------------------------------------------
	static float attackOf(float v) { return 0.002f + 2.f * std::pow(v, 2.f); }
	static float releaseOf(float v) { return 0.02f + 6.f * std::pow(v, 2.f); }
	float attackSeconds() { return attackOf(params[ATTACK_PARAM].getValue()); }
	float releaseSeconds() { return releaseOf(params[RELEASE_PARAM].getValue()); }
	int rows() { return static_cast<int>(std::lround(params[ROWS_PARAM].getValue())); }
	int degreeAt(int row, int col) {
		return col + row * rows() + static_cast<int>(std::lround(params[TRANSPOSE_PARAM].getValue()));
	}
	int pitchAt(int row, int col) {
		int oct = static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())) + octaveShift_;
		return theory::degreePitch(scale(), root(), degreeAt(row, col), oct - 1);
	}
	const ms::Instrument* current() const { return slots_[selected_]; }

	Voice* find(int source) {
		for (auto& v : voices_)
			if (v.active && v.source == source)
				return &v;
		return nullptr;
	}
	Voice* alloc() {
		Voice* best = nullptr;
		for (auto& v : voices_)
			if (!v.active && (!best || v.order < best->order))
				best = &v;
		if (best)
			return best;
		for (auto& v : voices_)  // steal the oldest released voice first, then the oldest
			if (!v.env.gate && (!best || v.order < best->order))
				best = &v;
		if (!best)
			for (auto& v : voices_)
				if (!best || v.order < best->order)
					best = &v;
		return best;
	}

	void noteOn(int source, int semis, float vel, int row = -1, int col = -1) {
		const ms::Instrument* inst = current();
		if (!inst || inst->empty())
			return;
		int note = math::clamp(semis + 60, 0, 127);
		const ms::Zone* z = inst->find(note, static_cast<int>(vel * 127.f));
		if (!z)
			return;
		Voice* v = find(source);
		if (!v)
			v = alloc();
		v->active = true;
		v->source = source;
		v->slot = selected_;
		v->row = row;
		v->col = col;
		v->note = note;
		v->velocity = voice::clamp01(vel);
		v->pan = math::clamp((note - 60) / 36.f, -1.f, 1.f) * 0.35f;
		v->order = ++counter_;
		v->env = voice::Adsr();
		v->env.setGate(true);
		v->filter.reset();
		v->zv.start(*z, note, sampleRate_, 1.f);
		lastNote_ = note;
	}

	void noteOff(int source) {
		for (auto& v : voices_)
			if (v.active && v.source == source)
				v.env.setGate(false);
	}

	void allOff() {
		for (auto& v : voices_)
			v.env.setGate(false);
	}

	void onHush() override { allOff(); }  // (lot36)
	void padOn(int row, int col, int value) {
		float vel = voice::lerp(0.8f, value / 127.f, params[VEL_PARAM].getValue());
		noteOn(row * 8 + col, pitchAt(row, col), vel * (0.5f + energy_), row, col);
	}

#ifdef PUSHRACK_APP
	// (app) What its page sets and shows (core/AppSmall.hpp), and its pads clicked there.
	enum Own { OW_ENERGY, OW_SEEN };
	enum PageAsk { PG_OFF, PG_PAD, PG_SLOT };  // `b` of PG_PAD: row * 8 + col
	int clicked_ = -1;  // the pad clicked, let go by itself
	float clickLeft_ = 0.f;
	std::atomic<uint64_t> heldPads{0}, heldNotes{0};  // a bit a pad; the notes that sound, a byte each, + 1 (those of a cable too)
	const appcore::SmallParam* smallParams(int& n) const override {
		static const appcore::SmallParam k[] = {
			{"ATTACK", ATTACK_PARAM, 1, "%.2f s", 1.f, attackOf},
			{"RELEASE", RELEASE_PARAM, 1, "%.2f s", 1.f, releaseOf},
			{"TONE", TONE_PARAM, 1, "%.0f%%", 100.f},
			{"OCTAVE", OCTAVE_PARAM, 1, "%+.0f"},
			{"ROWS", ROWS_PARAM, 1, "+%.0f notes"},
			{"VEL", VEL_PARAM, 1, "%.0f%%", 100.f},
			{"TRANSP", TRANSPOSE_PARAM, 1, "%+.0f notes"},
			{"SPACE", SPACE_PARAM, 1, "%.0f%%", 100.f},
		};
		return appcore::allOf(k, n);
	}
	const appcore::SmallOwn* smallOwns(int& n) const override {  // in the order of Own
		static const appcore::SmallOwn k[] = {
			{"ENERGY", "Energy", 0.f, 1.f, 0.7f},
			{"SEEN", "Seen", 0.f, 1048575.f, 0.f, nullptr, "%.0f", 1.f, 1, true},
		};
		return appcore::allOf(k, n);
	}
	void heldNow(uint64_t& pads, uint64_t& notes) const {
		pads = notes = 0;
		int n = 0;
		for (const Voice& v : voices_) {
			if (!v.active || !v.env.gate)
				continue;
			if (v.row >= 0 && v.row < 8 && v.col >= 0 && v.col < 8)
				pads |= uint64_t(1) << (v.row * 8 + v.col);
			if (n < 8)
				notes |= uint64_t(math::clamp(v.note, 0, 127) + 1) << (8 * n++);
		}
	}
	float ownGet(int n, int) const override {
		if (n == OW_ENERGY)
			return energy_;
		uint64_t p, h;  // changes with what sounds, the slot, the instruments: the page reads them again
		heldNow(p, h);
		h ^= p * 0x9E3779B97F4A7C15ull ^ (uint64_t(loadedMask()) << 9) ^ (uint64_t(selected_) << 3) ^ (uint64_t(loads_) << 20);
		return static_cast<float>((h ^ (h >> 20) ^ (h >> 40)) & 0xFFFFF);
	}
	void ownSet(int n, int, float v) override {
		if (n == OW_ENERGY)
			energy_ = v;
	}
	void smallAsk(const core::EditAsk& a) override {
		if (a.op != core::EA_ACTION)
			return;
		if (a.a == PG_SLOT)
			selected_ = math::clamp(static_cast<int>(a.b), 0, kSlots - 1);
		if (a.a == PG_OFF) {
			clicked_ = -1;
			allOff();
		}
		if (a.a == PG_PAD && a.b >= 0 && a.b < 64) {
			if (clicked_ >= 0)
				noteOff(clicked_);
			padOn(a.b / 8, a.b % 8, 96);
			clicked_ = a.b, clickLeft_ = 0.35f;
		}
	}
	void smallShow() override {
		uint64_t p, h;
		heldNow(p, h);
		heldPads.store(p, std::memory_order_relaxed), heldNotes.store(h, std::memory_order_relaxed);
	}
	void pageTick(float dt) {
		smallTick();
		if (clicked_ >= 0 && (clickLeft_ -= dt) <= 0.f) {
			noteOff(clicked_);
			clicked_ = -1;
		}
	}
	/// UI thread: its eight slots, as its menu reads them: {"on":slot,"slots":[[name, kind, keys, layers], null...]}.
	std::string slotsSaid() const {
		std::string said = string::f("{\"on\":%d,\"slots\":[", selected_);
		for (int i = 0; i < kSlots; i++)
			said += (i ? "," : "") + (slotCard_[i].empty() ? std::string("null") : slotCard_[i]);
		return said + "]}";
	}
	/// What the page says of each slot, made in the window's thread when its file is read: the engine may let go of the
	/// instrument at any time. Empty: nothing there.
	std::string slotCard_[kSlots];
	static std::string cardOf(const ms::Instrument& in, const std::string& path) {
		if (in.empty())
			return "";
		bool root[128] = {};
		int keys = 0;
		for (const ms::Zone& z : in.zones)
			if (z.root >= 0 && z.root < 128 && !root[z.root])
				root[z.root] = true, keys++;
		const std::string ext = string::lowercase(system::getExtension(path));
		json_t* s = json_array();
		json_t* name = json_string(in.name.c_str());
		json_array_append_new(s, name ? name : json_string("?"));
		json_array_append_new(s, json_string(ext == ".sfz" ? "SFZ" : ext == ".dspreset" ? "DecentSampler" : ext == ".wav" ? "WAV" : "folder of WAV"));
		json_array_append_new(s, json_integer(std::max(1, keys)));
		json_array_append_new(s, json_integer(std::max<int>(1, static_cast<int>(in.zones.size()) / std::max(1, keys))));
		json_array_append_new(s, json_integer(static_cast<int>(in.zones.size())));
		json_array_append_new(s, json_integer(in.lowest)), json_array_append_new(s, json_integer(in.highest));
		char* t = json_dumps(s, JSON_COMPACT);
		const std::string said = t ? t : "";
		std::free(t);
		json_decref(s);
		return said;
	}
#endif

	// --- Push events ----------------------------------------------------------------
	void onPushEvent(const PushEvent& e) override {
		switch (e.type) {
			case PushEvent::Type::PadDown:
				padOn(e.row, e.col, e.value);
				break;
			case PushEvent::Type::PadUp:
				noteOff(e.row * 8 + e.col);
				break;
			case PushEvent::Type::LowerButton:
				if (e.down)
					selected_ = e.index;
				break;
			case PushEvent::Type::SceneButton:
				if (e.down)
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
			case PushEvent::Type::Strip:
				energy_ = e.strip;
				break;
			case PushEvent::Type::Button:
				if (!e.down)
					break;
				if (e.button == push::Button::OctaveUp)
					octaveShift_ = std::min(octaveShift_ + 1, 4);
				else if (e.button == push::Button::OctaveDown)
					octaveShift_ = std::max(octaveShift_ - 1, -4);
				else if (e.button == push::Button::Delete)
					allOff();
				break;
			default:
				break;
		}
	}

	void onFocusChanged(bool focused) override {
		if (!focused)
			for (auto& v : voices_)
				if (v.active && v.source < 100)
					v.env.setGate(false);
	}

	// --- audio ------------------------------------------------------------------------
	// (réanalyse 4) Guest of the machine next door (core/Guests.hpp). Against
	// CANOPEE, "Play as a layer of CANOPEE" (on by default): CANOPEE writes the
	// notes it sounds into this one's note link (Canopee.cpp keybedLayer).
	GuestSide guest_;
	std::atomic<int64_t> layerHost_{-1};
	int64_t layerHost() const override { return layerHost_.load(std::memory_order_relaxed); }

	void processAudio(const ProcessArgs& args) override {
#ifdef PUSHRACK_APP
		pageTick(args.sampleTime);
#endif
		{
			Instrument* h = guest_.host(*this, "Keybed");
			bool canopee = h && h->model && h->model->slug == "Canopee";
			layerHost_.store(canopee && guest_.notesOn.load(std::memory_order_relaxed) ? h->id : -1, std::memory_order_relaxed);
		}
		sampleRate_ = args.sampleRate;
		// Instruments loaded on the UI thread.
		for (int i = 0; i < kSlots; i++)
			if (ms::Instrument* in = pending_[i].exchange(nullptr, std::memory_order_acq_rel)) {
				for (auto& v : voices_)
					if (v.slot == i)
						v.active = false;
				ms::Instrument* old = slots_[i];
				slots_[i] = in->empty() ? nullptr : in;
				loads_++;
				if (in->empty())
					delete in;  // an empty marker means "clear"
				if (old && (old = trash_.exchange(old, std::memory_order_acq_rel)))
					delete old;
			}

		// CV inputs: up to 8 channels of V/oct + gate (+ velocity).
		int n = std::min(kCvChannels, std::max(inputs[GATE_INPUT].getChannels(), inputs[GATE_INPUT].isConnected() ? 1 : 0));
		bool velIn = inputs[VEL_INPUT].isConnected();
		// A Chords next door, where no cable is in GATE: its notes and its
		// velocities take the place of the three jacks.
		core::NoteFrame nf;
		bool driven = takeNotes(args, inputs[GATE_INPUT].isConnected(), false, nf);
		if (driven)
			n = std::min(kCvChannels, nf.channels);
		for (int ch = 0; ch < n; ch++) {
			bool g = (driven ? nf.gate[ch] : inputs[GATE_INPUT].getVoltage(ch)) >= 1.f;
			if (g && !cvGate_[ch]) {
				int semis = static_cast<int>(std::lround((driven ? nf.pitch[ch] : inputs[VOCT_INPUT].getVoltage(ch)) * 12.f));
				float vel = driven ? voice::clamp01(nf.vel[ch]) : velIn ? voice::clamp01(inputs[VEL_INPUT].getVoltage(ch) / 10.f) : 0.8f;
				noteOn(100 + ch, semis, voice::lerp(0.8f, vel, params[VEL_PARAM].getValue()));
			}
			else if (!g && cvGate_[ch])
				noteOff(100 + ch);
			cvGate_[ch] = g;
		}
		for (int ch = n; ch < kCvChannels; ch++)
			if (cvGate_[ch]) {
				cvGate_[ch] = false;
				noteOff(100 + ch);
			}

		float l = 0.f, r = 0.f;
		bool any = false;
		float attack = attackSeconds(), release = releaseSeconds();
		float tone = params[TONE_PARAM].getValue();
		float cutoff = 250.f * std::pow(80.f, tone);
		bool on = voiceOn();
		for (auto& v : voices_) {
			if (!v.active)
				continue;
			float env = v.env.process(args.sampleTime, attack, 0.1f, 1.f, release);
			if (env <= 0.f) {
				v.active = false;
				continue;
			}
			any = true;
			if (!on)
				continue;
			float vl, vr;
			bool alive = v.zv.process(vl, vr);
			if (!alive && !v.env.gate) {
				v.active = false;
				continue;
			}
			if (!alive) {
				v.active = false;  // one shot over while the key is still held
				continue;
			}
			float g = env * (0.35f + 0.65f * v.velocity);
			if (tone < 0.99f) {
				v.filter.set(cutoff, 0.05f, args.sampleRate);
				v.filter.process((vl + vr) * 0.5f);
				float mono = v.filter.low;
				vl = mono;
				vr = mono;
			}
			float pl, pr;
			voice::panGains(v.pan, pl, pr);
			l += vl * g * pl * 1.4f;
			r += vr * g * pr * 1.4f;
		}
		const float outL = voice::softClip(l * 0.8f) * 5.f, outR = voice::softClip(r * 0.8f) * 5.f;
		outputs[LEFT_OUTPUT].setVoltage(outL);
		outputs[RIGHT_OUTPUT].setVoltage(outR);
		if (on || audioLink.used())  // (corr3) no cable: Core mixes it
			shareAudio(args, outL, outR, outputs[LEFT_OUTPUT].isConnected() || outputs[RIGHT_OUTPUT].isConnected());
		outputs[GATE_OUTPUT].setVoltage(any ? 10.f : 0.f);
		spaceSend.store(params[SPACE_PARAM].getValue(), std::memory_order_relaxed);
	}

	// --- Push view ------------------------------------------------------------------------
	void render(core::Canvas& c) override {
		const theory::Scale& s = scale();
		const ms::Instrument* inst = current();
		for (int row = 0; row < 8; row++)
			for (int col = 0; col < 8; col++) {
				int deg = theory::floorMod(degreeAt(row, col), s.size);
				PushColor pc = deg == 0 ? kHue : theory::isThirdOrFifth(s, deg) ? dim(kHue) : PushColor::DarkGrey;
				if (!inst)
					pc = deg == 0 ? PushColor::DarkGrey : PushColor::Off;
				else {
					int note = pitchAt(row, col) + 60;
					if (note < inst->lowest || note > inst->highest)
						pc = dark(pc);  // outside the sampled range: nearest zone, stretched
				}
				if (Voice* v = find(row * 8 + col))
					pc = v->env.gate ? PushColor::White : PushColor::Grey;
				c.setPad(row, col, pc);
			}
		for (int i = 0; i < kSlots; i++)
			c.setLower(i, i == selected_ ? ButtonColor::Green : (slots_[i] ? ButtonColor::Amber : ButtonColor::Off),
			           i == selected_ ? Led::Full : Led::Dim);
		for (int i = 0; i < 8; i++)
			c.setScene(i, i + 1 == rows() ? ButtonColor::Green : ButtonColor::Amber, i + 1 == rows() ? Led::Full : Led::Dim);
		c.setButton(push::Button::OctaveUp, octaveShift_ > 0 ? Led::Full : Led::Dim);
		c.setButton(push::Button::OctaveDown, octaveShift_ < 0 ? Led::Full : Led::Dim);
		c.setButton(push::Button::Delete, Led::Dim);
		c.setButton(push::Button::Shift, shiftHeld() ? Led::Full : Led::Dim);

		char buf[24];
		c.setBlock(0, 0, "KEYBED");
		if (inst)
			std::snprintf(buf, sizeof(buf), "%d: %.14s", selected_ + 1, inst->name.c_str());
		else
			std::snprintf(buf, sizeof(buf), "%d: empty (menu)", selected_ + 1);
		c.setBlock(0, 1, buf);
		if (inst)
			std::snprintf(buf, sizeof(buf), "%d notes %s%d-%s%d", static_cast<int>(inst->zones.size()),
			              theory::noteName(inst->lowest - 60), inst->lowest / 12 - 1,
			              theory::noteName(inst->highest - 60), inst->highest / 12 - 1);
		else
			std::snprintf(buf, sizeof(buf), "%s %s", s.name, theory::noteName(root()));
		c.setBlock(0, 2, buf);
		std::snprintf(buf, sizeof(buf), "last %s%d  oct %+d", theory::noteName(lastNote_ - 60), lastNote_ / 12 - 1,
		              static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())) + octaveShift_);
		c.setBlock(0, 3, buf);
		for (int i = 0; i < 8; i++)
			c.setColumn(1, i, kEncoderLabels[i]);
		std::snprintf(buf, sizeof(buf), "%.2fs", attackSeconds());
		c.setColumn(2, 0, buf);
		std::snprintf(buf, sizeof(buf), "%.2fs", releaseSeconds());
		c.setColumn(2, 1, buf);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[TONE_PARAM].getValue() * 100.f));
		c.setColumn(2, 2, buf);
		std::snprintf(buf, sizeof(buf), "%+d", static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())));
		c.setColumn(2, 3, buf);
		std::snprintf(buf, sizeof(buf), "%d", rows());
		c.setColumn(2, 4, buf);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[VEL_PARAM].getValue() * 100.f));
		c.setColumn(2, 5, buf);
		std::snprintf(buf, sizeof(buf), "%+d", static_cast<int>(std::lround(params[TRANSPOSE_PARAM].getValue())));
		c.setColumn(2, 6, buf);
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[SPACE_PARAM].getValue() * 100.f));
		c.setColumn(2, 7, buf);

		if (inst)
			setStatus("%d: %.16s  %d notes", selected_ + 1, inst->name.c_str(), static_cast<int>(inst->zones.size()));
		else if (!slotError_[selected_].empty())
			setStatus("%d: %.30s", selected_ + 1, slotError_[selected_].c_str());
		else
			setStatus("slot %d empty: right-click to load", selected_ + 1);
	}

	// --- persistence ------------------------------------------------------------------------
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "voice", voiceToJson());
		json_object_set_new(rootJ, "selected", json_integer(selected_));
		json_object_set_new(rootJ, "octaveShift", json_integer(octaveShift_));
		json_object_set_new(rootJ, "energy", json_real(energy_));
		json_t* paths = json_array();
		for (int i = 0; i < kSlots; i++)
			json_array_append_new(paths, json_string(slotPath_[i].c_str()));
		json_object_set_new(rootJ, "paths", paths);
		guest_.toJson(rootJ);
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		guest_.fromJson(rootJ);  // absent (old patch): on
		voiceFromJson(rootJ);
		if (json_t* v = json_object_get(rootJ, "selected"))
			selected_ = math::clamp(static_cast<int>(json_integer_value(v)), 0, kSlots - 1);
		if (json_t* v = json_object_get(rootJ, "octaveShift"))
			octaveShift_ = math::clamp(static_cast<int>(json_integer_value(v)), -4, 4);
		if (json_t* v = json_object_get(rootJ, "energy"))
			energy_ = math::clamp(static_cast<float>(json_real_value(v)), 0.f, 1.f);
		json_t* paths = json_object_get(rootJ, "paths");
		if (paths)
			for (int i = 0; i < kSlots && i < static_cast<int>(json_array_size(paths)); i++) {
				const char* p = json_string_value(json_array_get(paths, i));
				if (p && *p)
					loadInto(i, p);  // UI thread: reads the files now
			}
	}

	// --- UI thread ------------------------------------------------------------------------------
	/// Loads an SFZ / .dspreset / WAV / folder into a slot (UI thread; the
	/// engine swaps it in on its next frame).
	bool loadInto(int slot, const std::string& path) {
		auto* in = new ms::Instrument;
		std::string err;
		if (!ms::load(path, *in, err)) {
			delete in;
			slotError_[slot] = err;
			slotPath_[slot].clear();
			return false;
		}
		slotError_[slot].clear();
		slotPath_[slot] = path;
#ifdef PUSHRACK_APP
		slotCard_[slot] = cardOf(*in, path);
#endif
		delete pending_[slot].exchange(in, std::memory_order_acq_rel);
		return true;
	}
#ifdef PUSHRACK_APP
	// (sons) the slot chosen, as its menu does
	bool takesSound() const override { return true; }
	std::string soundPlace() const override { return string::f("slot %d", selected_ + 1); }
	int soundPlaces() const override { return kSlots; }
	void soundPlaceBy(int by) override { selected_ = math::eucMod(selected_ + by, kSlots); }
	bool takeSound(const std::string& path, std::string& why) override { return sendFile(selected_, path, why); }
	/// (1.7) SEND of ATELIER: its slots, a WAV loaded in the one chosen.
	int sendPlaces() const override { return kSlots; }
	void sendPlace(int i, core::SendPlace& p) const override {
		p.file(i, "SLOT", i + 1, "S");
		p.holds(system::getStem(slotPath_[i]).c_str());
	}
	bool sendFile(int place, const std::string& path, std::string& why) override {
		const int slot = math::clamp(place, 0, kSlots - 1);
		if (loadInto(slot, path))
			return true;
		why = slotError_[slot];
		return false;
	}
#endif
	void clearSlot(int slot) {
		slotPath_[slot].clear();
		slotError_[slot].clear();
#ifdef PUSHRACK_APP
		slotCard_[slot].clear();
#endif
		delete pending_[slot].exchange(new ms::Instrument, std::memory_order_acq_rel);  // empty = clear
	}
	void collectTrash() { delete trash_.exchange(nullptr, std::memory_order_acq_rel); }
};

struct KeybedWidget : SmallPanel {
	KeybedWidget(Keybed* module)
		: SmallPanel(module, cernes::guestGeom::kHpKeybed, PanelSpec{
			"KEYBED", 0xD9A066,
			"Sampled instruments · SFZ, DecentSampler, WAV folders",
			true,
			"L/R → Core IN · GATE + V/OCT ×8 from Keys, Steps, Life, Turing, Loop",
			{
				"Right-click a slot and load an instrument: an SFZ or a DecentSampler .dspreset "
				"(what Foundation-1 exports for its generated keybeds), a folder of WAVs named by "
				"note (C4, F#3...), or a single WAV. Lower row = the 8 slots.",
				"Pads = a note of the mood per pad, each row a few notes higher (scene buttons set the "
				"row offset), root notes lit. Dimmer pads are outside the sampled range and use the "
				"nearest note, stretched. Octave +/- shifts the grid, Delete stops everything.",
				"Any sequencer plays it: patch V/OCT + GATE (polyphonic) in. Velocity in is optional.",
				"Encoders: Attack, Release, Tone, Octave, Rows, Vel (velocity sensitivity), Transpose, "
				"Space. The strip scales the pad velocities.",
			},
			{
				{"AUDIO", {
					{Keybed::LEFT_OUTPUT, "L", JackKind::Audio}, {Keybed::RIGHT_OUTPUT, "R", JackKind::Audio},
					{Keybed::GATE_OUTPUT, "PLAYING"},
				}},
				{"PLAY FROM CV ×8", {
					{Keybed::VOCT_INPUT, "V/OCT", JackKind::Poly, true}, {Keybed::GATE_INPUT, "GATE", JackKind::Poly, true},
					{Keybed::VEL_INPUT, "VEL", JackKind::Poly, true},
				}},
			}, cernes::kIdKeybed, "1: Felt Piano  88 notes"}) {}

	void step() override {
		InstrumentPanel::step();
		if (auto* m = dynamic_cast<Keybed*>(module))
			m->collectTrash();
	}

	void appendContextMenu(Menu* menu) override {
		InstrumentPanel::appendContextMenu(menu);
		auto* m = dynamic_cast<Keybed*>(module);
		if (!m)
			return;
		m->guest_.menu(menu, "Play as a layer of CANOPEE (every note it sounds)", false);
		menu->addChild(new MenuSeparator);
		facade::addFindSound(menu, m);
		menu->addChild(createMenuLabel("Instruments (paths saved with the patch)"));
		for (int i = 0; i < kSlots; i++) {
			std::string name = string::f("Slot %d", i + 1);
			const ms::Instrument* inst = m->slots_[i];
			std::string right = inst ? string::f("%s (%d notes, %d MB)", inst->name.c_str(), static_cast<int>(inst->zones.size()),
			                                     static_cast<int>(inst->bytes >> 20))
			                         : (m->slotError_[i].empty() ? "empty" : m->slotError_[i]);
			menu->addChild(createSubmenuItem(name, right, [m, i](Menu* sub) {
				sub->addChild(createMenuItem("Load SFZ / DecentSampler / WAV...", "", [m, i]() {
					osdialog_filters* filters = osdialog_filters_parse("Instruments:sfz,dspreset,wav;SFZ:sfz;DecentSampler:dspreset;WAV:wav");
					char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
					osdialog_filters_free(filters);
					if (!path)
						return;
					if (!m->loadInto(i, path))
						osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, ("Could not load: " + m->slotError_[i]).c_str());
					std::free(path);
				}));
				sub->addChild(createMenuItem("Load a folder of WAVs (named by note)...", "", [m, i]() {
					char* path = osdialog_file(OSDIALOG_OPEN_DIR, nullptr, nullptr, nullptr);
					if (!path)
						return;
					if (!m->loadInto(i, path))
						osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, ("Could not load: " + m->slotError_[i]).c_str());
					std::free(path);
				}));
				sub->addChild(createMenuItem("Clear", "", [m, i]() { m->clearSlot(i); }, !m->slots_[i]));
			}));
		}
	}
#ifdef PUSHRACK_APP
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		(void) word;
		auto* m = dynamic_cast<Keybed*>(module);
		if (!m)
			return false;
		if (!std::strcmp(verb, "off"))
			return smallDo(Keybed::PG_OFF);
		if (!std::strcmp(verb, "pad"))
			return smallDo(Keybed::PG_PAD, n);
		if (!std::strcmp(verb, "slot"))
			return smallDo(Keybed::PG_SLOT, n);
		if (!std::strcmp(verb, "slots"))
			return said = m->slotsSaid(), true;
		if (!std::strcmp(verb, "held")) {  // "12,40;60,64": row * 8 + col of each pad held, then the MIDI notes that sound
			const uint64_t p = m->heldPads.load(std::memory_order_relaxed);
			std::string notes;
			for (int i = 0; i < 64; i++)
				if ((p >> i) & 1)
					said += (said.empty() ? "" : ",") + std::to_string(i);
			for (uint64_t h = m->heldNotes.load(std::memory_order_relaxed); h; h >>= 8)
				notes += (notes.empty() ? "" : ",") + std::to_string(static_cast<int>(h & 0xFF) - 1);
			said += ";" + notes;
			return true;
		}
		return false;
	}
#endif
};

Model* modelKeybed = createModel<Keybed, KeybedWidget>("Keybed");
