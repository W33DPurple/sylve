#pragma once
// CANOPÉE — the hosts of its own keyboards (2026-11-17, lot SONS2, claviers):
// TINE EP, REED EP and TONEWHEEL ORGAN (Keys.hpp) among the engines of the
// replicas, the same way: a Host (Hosts.hpp) with its params (the store: ids
// that never move, saved by id as the others' Rack params are), its first
// page and its Device pages, its row above the pads, its factory sounds
// (tagged in Library.hpp, drawn by GEN, varied by MUTATE as the others: their
// continuous settings are on their pages), its common controls (Common.hpp),
// its wheel (the MOD tab) and what the pressure moves.
//
// Included by Hosts.hpp after the replicas' hosts (it uses Host, Context and
// the helpers there), before makeHost(). No instrument of their own: a
// sound exported from them (.vcvm) goes back into CANOPEE only.
#include "Keys.hpp"

namespace canopee {

// The locks and the MOD targets of a layer number a param engine * kMaxParams +
// param under 5000 (Canopee::nativeLock): the organ, the last engine, fits only
// because it has few params. A seventeenth engine would need another numbering.
static_assert(E_ORGAN * kMaxParams + keys::OGP_COUNT <= 5000, "the native locks of a layer");
static_assert(E_REED * kMaxParams + keys::EPP_COUNT <= E_ORGAN * kMaxParams, "the reed's params");

/// A param of one of the keyboards.
struct KeyParam {
	const char* name;   // the display, <= 8 characters
	float min, max, def;
	uint8_t kind;       // core::DeviceKind
	const char* steps;  // DEV_SWITCH
	bool stepped;
};

/// A factory sound: every param.
template <int N>
struct KeySound {
	const char* name;
	float v[N];
};

/// The row above the pads: a switch each (its param, its name).
struct KeyButton {
	int param;
	const char* name;
};

/// What the three keyboard hosts share: the params in `extra`, the first page
/// and the pages from a table, the encoders and the row above the pads.
struct KeysHostBase : Host {
	const KeyParam* defs = nullptr;
	const char* title = "";
	core::DeviceControl first[push::kEncoders] = {};
	core::DeviceMap map;
	const KeyButton* buttons = nullptr;
	int buttonCount = 0;
	int ctl = 0;  // samples to the next copy of the params into the engine

	struct Params : core::DeviceParams {
		KeysHostBase& h;
		explicit Params(KeysHostBase& host) : h(host) {}
		float deviceMin(int id) const override { return h.lo[id < 0 ? 0 : id]; }
		float deviceMax(int id) const override { return h.hi[id < 0 ? 0 : id]; }
		float deviceGet(int id) const override { return h.get(id); }
		void deviceSet(int id, float v) override { h.set(id, v); }
	};

	void setup(int id, const KeyParam* d, int n, const int* firstIds, const core::DevicePage* pages, int pageCount, const char* name) {
		engine = id;
		count = n;
		knobCount = 0;
		knob = nullptr;
		defs = d;
		title = name;
		for (int i = 0; i < n; i++) {
			range(i, d[i].min, d[i].max, static_cast<uint8_t>(PF_SOUND | (d[i].stepped ? PF_STEPPED : 0)));
			extra[i] = d[i].def;
		}
		for (int e = 0; e < push::kEncoders; e++) {
			int p = firstIds[e];
			first[e] = p >= 0 && p < n ? core::DeviceControl{p, d[p].name, d[p].kind, d[p].steps} : core::kDeviceNone;
		}
		map.pages = pages;
		map.count = pageCount;
	}

	const core::DeviceMap& pages() const override { return map; }
	int firstParam(int e) const override { return e >= 0 && e < push::kEncoders ? first[e].param : -1; }

	void toggle(int param) {
		if (param < 0 || param >= count)
			return;
		if (stepped(param))
			set(param, get(param) + 1.f > hi[param] ? lo[param] : get(param) + 1.f);
		else
			set(param, norm(param) < 0.5f ? hi[param] : lo[param]);
	}
	void event(const push::PushEvent& e, const Context& c) override {
		using T = push::PushEvent::Type;
		if (e.type == T::Encoder) {
			int i = static_cast<int>(e.encoder);
			if (i >= 0 && i < push::kEncoders && first[i].param >= 0) {
				Params hp(*this);
				core::deviceNudge(first[i], hp, e.delta, c.shift);
			}
		}
		else if (e.type == T::LowerButton && e.down) {
			int i = static_cast<int>(e.index);
			if (i >= 0 && i < buttonCount)
				toggle(buttons[i].param);
		}
		else if (e.type == T::Strip)  // (corr3) Shift + strip = the bender (it did nothing)
			bendSet(0.5f * canopee::stripBendSemis(e.strip));
	}
	bool lit(int param) const {
		if (param < 0 || param >= count)
			return false;
		return stepped(param) ? get(param) > lo[param] : norm(param) >= 0.5f;
	}
	void render(core::Canvas& cv, const Context&) const override {
		cv.setBlock(0, 0, title);
		Params hp(const_cast<KeysHostBase&>(*this));
		char buf[24];
		for (int e = 0; e < push::kEncoders; e++) {
			cv.setColumn(1, e, first[e].param >= 0 ? first[e].name : "");
			buf[0] = 0;
			if (first[e].param >= 0)
				core::deviceValue(first[e], hp, buf, push::kDisplayColumnWidth + 1);
			cv.setColumn(2, e, buf);
		}
		for (int i = 0; i < push::kPadCols; i++) {
			if (i < buttonCount)
				cv.setLower(i, lit(buttons[i].param) ? push::ButtonColor::Yellow : push::ButtonColor::Amber, lit(buttons[i].param) ? push::Led::Full : push::Led::Dim);
			else
				cv.setLower(i, push::ButtonColor::Off, push::Led::Off);
		}
	}
	void legend(core::Legend& l, bool shift, const Context&) const override {
		if (shift) {
			l.setHint("SHIFT + encoder = fine");
			return;
		}
		Params hp(const_cast<KeysHostBase&>(*this));
		for (int i = 0; i < buttonCount; i++) {
			char v[16] = "";
			core::DeviceControl dc{buttons[i].param, buttons[i].name, defs[buttons[i].param].kind, defs[buttons[i].param].steps};
			core::deviceValue(dc, hp, v, sizeof(v));
			l.setLower(i, buttons[i].name, v);
		}
		l.setHint("row above the pads = its switches  Device = its pages");
	}
	void setSampleRate(float sr) override { sampleRate = sr; }
	template <int N>
	void loadSound(const KeySound<N>& s) {
		for (int i = 0; i < N && i < count; i++)
			set(i, s.v[i]);
	}
};

// --- the electric pianos ---------------------------------------------------------
// Their params (keys::EpParam): the names differ on the reed.
#define EP_TABLE(BARKNAME, BELLNAME, D_DECAY, D_BARK, D_BELL, D_TREMDEPTH, D_TREMMODE)                                     \
	{                                                                                                                      \
		{"Decay", 0.f, 1.f, D_DECAY, core::DEV_DIAL, nullptr, false}, {BARKNAME, 0.f, 1.f, D_BARK, core::DEV_DIAL, nullptr, false}, \
		    {BELLNAME, 0.f, 1.f, D_BELL, core::DEV_DIAL, nullptr, false}, {"Hammer", 0.f, 1.f, 0.55f, core::DEV_DIAL, nullptr, false}, \
		    {"Pickup", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, false}, {"Vel Sens", 0.f, 1.f, 0.8f, core::DEV_DIAL, nullptr, false}, \
		    {"Release", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, false}, {"Tune", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR, nullptr, false}, \
		    {"Tone", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, false}, {"Bass", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR, nullptr, false}, \
		    {"Drive", 0.f, 1.f, 0.1f, core::DEV_DIAL, nullptr, false}, {"Trem Rt", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, false}, \
		    {"Trem Dp", 0.f, 1.f, D_TREMDEPTH, core::DEV_DIAL, nullptr, false},                                         \
		    {"Trem", 0.f, 1.f, D_TREMMODE, core::DEV_SWITCH, "PAN|AMP", true}, {"Volume", 0.f, 2.f, 1.f, core::DEV_DIAL, nullptr, false}, \
	}
constexpr KeyParam kTineParams[keys::EPP_TYPE] = EP_TABLE("Bark", "Bell", 0.5f, 0.45f, 0.5f, 0.35f, 0.f);
constexpr KeyParam kReedBase[keys::EPP_TYPE] = EP_TABLE("Growl", "Reed", 0.45f, 0.5f, 0.5f, 0.f, 1.f);
/// (2026-12-25) the reed's table and its TYPE after it (TINE has none).
struct ReedTable {
	KeyParam p[keys::EPP_COUNT] = {};
	constexpr ReedTable() {
		for (int i = 0; i < keys::EPP_TYPE; i++)
			p[i] = kReedBase[i];
		p[keys::EPP_TYPE] = {"Type", 0.f, 2.f, 0.f, core::DEV_SWITCH, "WURLI|PIANET|GUITARET", true};
	}
	constexpr const KeyParam& operator[](int i) const { return p[i]; }
};
constexpr ReedTable kReedParams;
#undef EP_TABLE

constexpr int kEpFirst[push::kEncoders] = {keys::EPP_DECAY, keys::EPP_BARK, keys::EPP_HAMMER, keys::EPP_PICKUP,
                                           keys::EPP_TONE, keys::EPP_TREMRATE, keys::EPP_TREMDEPTH, keys::EPP_DRIVE};
#define EPC(id, table) core::DeviceControl{keys::id, table[keys::id].name, table[keys::id].kind, table[keys::id].steps}
// Four pages, one per tab of the house: SOURCE (the tine / reed and its pickup),
// AMPLI (the hammer and the damper), FX (the amp), MOD (the tremolo).
constexpr core::DevicePage kTinePages[4] = {
	{"TINE+PICK",
	 {EPC(EPP_BARK, kTineParams), EPC(EPP_BELL, kTineParams), EPC(EPP_PICKUP, kTineParams), EPC(EPP_TUNE, kTineParams), core::kDeviceNone, core::kDeviceNone,
	  core::kDeviceNone, core::kDeviceNone}},
	{"HAMMER+DMP",
	 {EPC(EPP_HAMMER, kTineParams), EPC(EPP_VELOCITY, kTineParams), EPC(EPP_DECAY, kTineParams), EPC(EPP_RELEASE, kTineParams), core::kDeviceNone, core::kDeviceNone,
	  core::kDeviceNone, core::kDeviceNone}},
	{"AMP",
	 {EPC(EPP_TONE, kTineParams), EPC(EPP_BASS, kTineParams), EPC(EPP_DRIVE, kTineParams), EPC(EPP_LEVEL, kTineParams), core::kDeviceNone, core::kDeviceNone,
	  core::kDeviceNone, core::kDeviceNone}},
	{"TREMOLO",
	 {EPC(EPP_TREMRATE, kTineParams), EPC(EPP_TREMDEPTH, kTineParams), EPC(EPP_TREMMODE, kTineParams), core::kDeviceNone, core::kDeviceNone, core::kDeviceNone,
	  core::kDeviceNone, core::kDeviceNone}},
};
constexpr core::DevicePage kReedPages[4] = {
	{"REED+PICK",
	 {EPC(EPP_BARK, kReedParams), EPC(EPP_BELL, kReedParams), EPC(EPP_PICKUP, kReedParams), EPC(EPP_TUNE, kReedParams), EPC(EPP_TYPE, kReedParams), core::kDeviceNone,
	  core::kDeviceNone, core::kDeviceNone}},
	{"HAMMER+DMP",
	 {EPC(EPP_HAMMER, kReedParams), EPC(EPP_VELOCITY, kReedParams), EPC(EPP_DECAY, kReedParams), EPC(EPP_RELEASE, kReedParams), core::kDeviceNone, core::kDeviceNone,
	  core::kDeviceNone, core::kDeviceNone}},
	{"AMP",
	 {EPC(EPP_TONE, kReedParams), EPC(EPP_BASS, kReedParams), EPC(EPP_DRIVE, kReedParams), EPC(EPP_LEVEL, kReedParams), core::kDeviceNone, core::kDeviceNone,
	  core::kDeviceNone, core::kDeviceNone}},
	{"TREMOLO",
	 {EPC(EPP_TREMRATE, kReedParams), EPC(EPP_TREMDEPTH, kReedParams), EPC(EPP_TREMMODE, kReedParams), core::kDeviceNone, core::kDeviceNone, core::kDeviceNone,
	  core::kDeviceNone, core::kDeviceNone}},
};
#undef EPC
constexpr KeyButton kEpButtons[1] = {{keys::EPP_TREMMODE, "TREM"}};

// The factory sounds (Library.hpp tags them): Decay Bark Bell Hammer Pickup Vel Release Tune / Tone Bass Drive TrRate TrDepth TrMode Volume.
using EpSound = KeySound<keys::EPP_COUNT>;
constexpr EpSound kTineSounds[] = {
	{"Classic Tine", {0.50f, 0.45f, 0.50f, 0.55f, 0.50f, 0.80f, 0.30f, 0.5f, 0.60f, 0.50f, 0.08f, 0.45f, 0.35f, 0.f, 1.f}},
	{"Suitcase Trem", {0.55f, 0.40f, 0.45f, 0.50f, 0.50f, 0.80f, 0.35f, 0.5f, 0.55f, 0.55f, 0.10f, 0.55f, 0.75f, 0.f, 1.f}},
	{"Bark Stage", {0.45f, 0.80f, 0.55f, 0.80f, 0.80f, 0.90f, 0.25f, 0.5f, 0.70f, 0.50f, 0.30f, 0.45f, 0.00f, 1.f, 1.f}},
	{"Mellow Ballad", {0.60f, 0.20f, 0.30f, 0.30f, 0.40f, 0.70f, 0.40f, 0.5f, 0.40f, 0.55f, 0.05f, 0.40f, 0.25f, 0.f, 1.f}},
	{"Deep House EP", {0.60f, 0.40f, 0.35f, 0.45f, 0.50f, 0.75f, 0.35f, 0.5f, 0.50f, 0.65f, 0.12f, 0.35f, 0.50f, 0.f, 1.f}},
	{"Bell Tine", {0.55f, 0.35f, 0.90f, 0.80f, 0.45f, 0.80f, 0.35f, 0.5f, 0.75f, 0.45f, 0.05f, 0.50f, 0.30f, 0.f, 1.f}},
	{"Dub Skank", {0.25f, 0.60f, 0.45f, 0.65f, 0.60f, 0.85f, 0.10f, 0.5f, 0.55f, 0.50f, 0.20f, 0.45f, 0.00f, 1.f, 1.f}},
	{"Lo-Fi Driven", {0.50f, 0.70f, 0.40f, 0.60f, 0.65f, 0.80f, 0.30f, 0.5f, 0.35f, 0.60f, 0.70f, 0.40f, 0.30f, 0.f, 1.f}},
};
constexpr EpSound kReedSounds[] = {
	{"Classic Reed", {0.45f, 0.50f, 0.50f, 0.55f, 0.50f, 0.80f, 0.30f, 0.5f, 0.60f, 0.50f, 0.10f, 0.45f, 0.00f, 1.f, 1.f}},
	{"Reed Trem", {0.45f, 0.45f, 0.45f, 0.50f, 0.50f, 0.80f, 0.30f, 0.5f, 0.55f, 0.50f, 0.10f, 0.55f, 0.55f, 1.f, 1.f}},
	{"Growl Stage", {0.40f, 0.85f, 0.55f, 0.75f, 0.85f, 0.90f, 0.25f, 0.5f, 0.65f, 0.50f, 0.35f, 0.45f, 0.00f, 1.f, 1.f}},
	{"Soft Reed", {0.55f, 0.20f, 0.35f, 0.30f, 0.40f, 0.70f, 0.35f, 0.5f, 0.45f, 0.55f, 0.05f, 0.45f, 0.20f, 1.f, 1.f}},
	{"Reed Pluck", {0.20f, 0.55f, 0.60f, 0.70f, 0.60f, 0.85f, 0.05f, 0.5f, 0.60f, 0.45f, 0.15f, 0.45f, 0.00f, 1.f, 1.f}},
	{"Fuzz Reed", {0.50f, 0.70f, 0.45f, 0.60f, 0.70f, 0.80f, 0.30f, 0.5f, 0.45f, 0.55f, 0.80f, 0.45f, 0.00f, 1.f, 1.f}},
	// (2026-12-25) TYPE: the plucked reeds
	{"Sticky Reed", {0.50f, 0.55f, 0.50f, 0.55f, 0.55f, 0.35f, 0.15f, 0.5f, 0.60f, 0.50f, 0.12f, 0.45f, 0.00f, 1.f, 1.f, 1.f}},
	{"Thumb Tines", {0.50f, 0.40f, 0.55f, 0.60f, 0.50f, 0.70f, 0.55f, 0.5f, 0.65f, 0.55f, 0.08f, 0.50f, 0.15f, 1.f, 1.f, 2.f}},
};
constexpr int kTineSoundCount = static_cast<int>(sizeof(kTineSounds) / sizeof(kTineSounds[0]));
constexpr int kReedSoundCount = static_cast<int>(sizeof(kReedSounds) / sizeof(kReedSounds[0]));

/// TINE EP and REED EP (the same engine, its model apart).
struct EpHost : KeysHostBase {
	keys::EpEngine eng;
	const EpSound* sounds = nullptr;
	int soundCount = 0;
	explicit EpHost(int id) {
		const bool tine = id == E_TINE;
		eng.model = tine ? keys::EP_TINE : keys::EP_REED;
		setup(id, tine ? kTineParams : kReedParams.p, tine ? keys::EPP_TYPE : keys::EPP_COUNT, kEpFirst, tine ? kTinePages : kReedPages, 4,
		      tine ? "Tine EP" : "Wurli EP");  // (v1 cohérence) once "Reed EP": REED is ROSEE's free reed
		buttons = kEpButtons;
		buttonCount = 1;
		sounds = tine ? kTineSounds : kReedSounds;
		soundCount = tine ? kTineSoundCount : kReedSoundCount;
		copyParams();
	}
	void copyParams() {
		const int n = eng.model == keys::EP_TINE ? keys::EPP_TYPE : keys::EPP_COUNT;  // its own (lot 19: count has the added envelope)
		for (int i = 0; i < n; i++)
			eng.p[i] = extra[i];
	}
	/// (lot 19) The added Attack and Sustain; the time to Sustain is DECAY's. next() at the inner rate.
	void envRun(int samples) { envHand(eng.own, extra[keys::EPP_DECAY], eng.osr, 2 * samples); }
	void noteOn(int note, int velocity) override {
		copyParams();
		envRun(0);
		eng.vm.noteKey = note;  // (parnote)
		eng.noteOn(note, static_cast<float>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity)) / 127.f);
	}
	// (parnote) the sources per note
	ownpoly::VoiceMod* noteVoices() override { return &eng.vm; }
	bool noteParam(int id) const override { return id == ownpoly::VP_PITCH || id == ownpoly::VP_GAIN; }
	void noteOff(int note) override {
		eng.noteOff(note);
		eng.vm.nv.offKey(note);
	}
	void releaseNotes() override {
		eng.allOff();
		eng.vm.nv.allOff();
	}
	int gated() const override { return eng.gated(); }
	void setSampleRate(float sr) override {
		sampleRate = sr;
		eng.setSampleRate(sr);
	}
	void process(const Context&, const Pressure& p, float& l, float& r) override {
		if (--ctl <= 0) {
			ctl = 8;
			copyParams();
			envRun(8);
			eng.vm.run(8.f / sampleRate);  // (parnote)
		}
		eng.vm.nv.press = p.note;
		eng.pressure = p.most;
		eng.process(l, r);
	}
	int presets() const override { return soundCount; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", i >= 0 && i < soundCount ? sounds[i].name : ""); }
	void loadPreset(int i) override {
		if (i >= 0 && i < soundCount)
			loadSound(sounds[i]);
	}
	/// Fine and a link's bend: -1..1 of two semitones, as the replicas' benders.
	void bendSet(float amount) override { eng.setBend(2.f * (amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount))); }
	bool glides() const override { return true; }  // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend (up to two octaves)
	const char* pressureWhat() const override { return "tremolo depth, all"; }
	const char* wheelName() const override { return "Trem Dp"; }
	float wheelGet() const override { return norm(keys::EPP_TREMDEPTH); }
	void wheelSet(float v) override { setNorm(keys::EPP_TREMDEPTH, v); }
};

// --- the tonewheel organ -----------------------------------------------------------
constexpr KeyParam kOrganParams[keys::OGP_COUNT] = {
	{"16'", 0.f, 8.f, 8.f, core::DEV_NUMBER, nullptr, false},
	{"5 1/3'", 0.f, 8.f, 8.f, core::DEV_NUMBER, nullptr, false},
	{"8'", 0.f, 8.f, 8.f, core::DEV_NUMBER, nullptr, false},
	{"4'", 0.f, 8.f, 0.f, core::DEV_NUMBER, nullptr, false},
	{"2 2/3'", 0.f, 8.f, 0.f, core::DEV_NUMBER, nullptr, false},
	{"2'", 0.f, 8.f, 0.f, core::DEV_NUMBER, nullptr, false},
	{"1 3/5'", 0.f, 8.f, 0.f, core::DEV_NUMBER, nullptr, false},
	{"1 1/3'", 0.f, 8.f, 0.f, core::DEV_NUMBER, nullptr, false},
	{"1'", 0.f, 8.f, 0.f, core::DEV_NUMBER, nullptr, false},
	{"Perc", 0.f, 1.f, 1.f, core::DEV_SWITCH, "OFF|ON", true},
	{"Harm", 0.f, 1.f, 1.f, core::DEV_SWITCH, "2ND|3RD", true},
	{"P.Decay", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, false},
	{"P.Vol", 0.f, 1.f, 0.f, core::DEV_SWITCH, "NORM|SOFT", true},
	{"Click", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, false},
	{"Vib/Ch", 0.f, 6.f, 6.f, core::DEV_SWITCH, "OFF|V1|V2|V3|C1|C2|C3", true},
	{"Drive", 0.f, 1.f, 0.15f, core::DEV_DIAL, nullptr, false},
	{"Leak", 0.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, false},
	{"Swell", 0.f, 1.f, 0.8f, core::DEV_DIAL, nullptr, false},
	{"Tone", 0.f, 1.f, 0.7f, core::DEV_DIAL, nullptr, false},
	{"Vel Sens", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, false},
	{"Tune", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR, nullptr, false},
	{"Scan Rt", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, false},
	{"Volume", 0.f, 2.f, 1.f, core::DEV_DIAL, nullptr, false},
};
constexpr int kOrganFirst[push::kEncoders] = {0, 1, 2, 3, 4, 5, 6, 7};
#define OGC(id) core::DeviceControl{id, kOrganParams[id].name, kOrganParams[id].kind, kOrganParams[id].steps}
// DRAWBARS repeats the first page: GEN's natives and the MOD's targets walk the pages.
constexpr core::DevicePage kOrganPages[3] = {
	{"DRAWBARS",
	 {OGC(keys::OGP_DRAW0 + 0), OGC(keys::OGP_DRAW0 + 1), OGC(keys::OGP_DRAW0 + 2), OGC(keys::OGP_DRAW0 + 3),
	  OGC(keys::OGP_DRAW0 + 4), OGC(keys::OGP_DRAW0 + 5), OGC(keys::OGP_DRAW0 + 6), OGC(keys::OGP_DRAW0 + 7)}},
	{"PERC+VIB",
	 {OGC(keys::OGP_DRAW0 + 8), OGC(keys::OGP_PERC), OGC(keys::OGP_PERCHARM), OGC(keys::OGP_PERCDECAY), OGC(keys::OGP_PERCSOFT),
	  OGC(keys::OGP_CLICK), OGC(keys::OGP_VIBMODE), OGC(keys::OGP_SCAN)}},
	{"PREAMP",
	 {OGC(keys::OGP_DRIVE), OGC(keys::OGP_SWELL), OGC(keys::OGP_TONE), OGC(keys::OGP_LEAK), OGC(keys::OGP_VELOCITY),
	  OGC(keys::OGP_TUNE), OGC(keys::OGP_LEVEL), core::kDeviceNone}},
};
#undef OGC
constexpr KeyButton kOrganButtons[5] = {
	{keys::OGP_PERC, "PERC"}, {keys::OGP_PERCHARM, "HARM"}, {keys::OGP_PERCDECAY, "DECAY"}, {keys::OGP_PERCSOFT, "P.VOL"}, {keys::OGP_VIBMODE, "VIB/CH"}};

// The registrations: the nine drawbars, Perc Harm P.Decay P.Vol Click Vib/Ch, Drive Leak Swell Tone Vel Tune Scan Volume.
using OrganSound = KeySound<keys::OGP_COUNT>;
constexpr OrganSound kOrganSounds[] = {
	{"Jazz 888", {8, 8, 8, 0, 0, 0, 0, 0, 0, 1, 1, 0.20f, 0, 0.45f, 6, 0.10f, 0.25f, 0.80f, 0.70f, 0, 0.5f, 0.5f, 1.f}},
	{"Gospel Full", {8, 8, 8, 8, 8, 8, 8, 8, 8, 0, 1, 0.20f, 0, 0.50f, 6, 0.35f, 0.30f, 0.85f, 0.75f, 0, 0.5f, 0.5f, 1.f}},
	{"Ballad 838", {8, 3, 8, 0, 0, 0, 0, 0, 0, 0, 1, 0.20f, 0, 0.30f, 3, 0.05f, 0.20f, 0.70f, 0.60f, 0, 0.5f, 0.5f, 1.f}},
	{"House Organ", {0, 0, 8, 8, 0, 6, 0, 0, 8, 1, 0, 0.10f, 0, 0.75f, 0, 0.20f, 0.15f, 0.85f, 0.80f, 0.4f, 0.5f, 0.5f, 1.f}},
	{"Dub Bubble", {8, 6, 8, 0, 0, 0, 0, 0, 0, 1, 1, 0.05f, 0, 0.40f, 0, 0.15f, 0.20f, 0.80f, 0.60f, 0, 0.5f, 0.5f, 1.f}},
	{"Soft Flute", {0, 0, 8, 4, 0, 0, 0, 0, 0, 0, 1, 0.20f, 0, 0.15f, 2, 0.00f, 0.15f, 0.70f, 0.55f, 0, 0.5f, 0.5f, 1.f}},
	{"Rock Drive", {8, 8, 8, 6, 0, 0, 0, 0, 0, 0, 1, 0.20f, 0, 0.60f, 6, 0.70f, 0.30f, 0.90f, 0.70f, 0, 0.5f, 0.5f, 1.f}},
	{"Full Swell", {8, 8, 6, 6, 6, 6, 4, 4, 4, 0, 1, 0.20f, 0, 0.20f, 5, 0.10f, 0.35f, 0.60f, 0.60f, 0, 0.5f, 0.45f, 1.f}},
};
constexpr int kOrganSoundCount = static_cast<int>(sizeof(kOrganSounds) / sizeof(kOrganSounds[0]));

struct OrganHost : KeysHostBase {
	keys::OrganEngine eng;
	OrganHost() {
		setup(E_ORGAN, kOrganParams, keys::OGP_COUNT, kOrganFirst, kOrganPages, 3, "Tonewheel Organ");
		buttons = kOrganButtons;
		buttonCount = 5;
		copyParams();
	}
	void copyParams() {
		for (int i = 0; i < keys::OGP_COUNT; i++)
			eng.p[i] = extra[i];
	}
	void envRun(int samples) { envHand(eng.own, norm(keys::OGP_PERCDECAY), sampleRate, samples); }  // (lot 19) the added Attack and Release, (29/12) Sustain, reached in the time of Decay
	void noteOn(int note, int velocity) override {
		copyParams();
		envRun(0);
		eng.noteOn(note, static_cast<float>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity)) / 127.f);
	}
	void noteOff(int note) override { eng.noteOff(note); }
	void releaseNotes() override { eng.allOff(); }
	int gated() const override { return eng.gated(); }
	void setSampleRate(float sr) override {
		sampleRate = sr;
		copyParams();
		eng.setSampleRate(sr);
	}
	void process(const Context&, const Pressure& p, float& l, float& r) override {
		if (--ctl <= 0) {
			ctl = 8;
			copyParams();
			envRun(8);
		}
		eng.pressure = p.most;
		eng.process(l, r);
	}
	int presets() const override { return kOrganSoundCount; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", i >= 0 && i < kOrganSoundCount ? kOrganSounds[i].name : ""); }
	void loadPreset(int i) override {
		if (i >= 0 && i < kOrganSoundCount)
			loadSound(kOrganSounds[i]);
	}
	/// The row: DECAY switches between FAST and SLOW.
	void event(const push::PushEvent& e, const Context& c) override {
		if (e.type == push::PushEvent::Type::LowerButton && e.down && e.index == 2) {
			set(keys::OGP_PERCDECAY, get(keys::OGP_PERCDECAY) < 0.5f ? 0.8f : 0.2f);
			return;
		}
		KeysHostBase::event(e, c);
	}
	void bendSet(float amount) override { eng.bendSemis = 2.f * (amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount)); }
	bool glides() const override { return true; }  // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend (up to two octaves)
	const char* pressureWhat() const override { return "swell pedal, all keys"; }
	const char* wheelName() const override { return "Swell"; }
	float wheelGet() const override { return norm(keys::OGP_SWELL); }
	void wheelSet(float v) override { setNorm(keys::OGP_SWELL, v); }
};

}  // namespace canopee
