#pragma once
// CANOPÉE — the hosts of its own two synthesizers (2026-11-17, lot SONS3,
// synthes): CHIPTUNE and HOOVER (Synths.hpp) among the engines of the
// replicas, the same way: a Host (Hosts.hpp) with its params (the store:
// ids that never move, saved by id as the others' Rack params are), its
// first page and its Device pages, its row above the pads, a few factory
// sounds (tagged in Library.hpp, drawn by GEN, varied by MUTATE as the
// others: their continuous settings are on their pages), its common
// controls (Common.hpp), its wheel (the MOD tab) and what the pressure moves.
//
// Included by Hosts.hpp after the replicas' hosts (it uses Host, Context and
// the helpers there), before makeHost(). No instrument of their own: a
// sound exported from them (.vcvm) goes back into CANOPEE only.
//
// (For the merge: SynthHostBase is the same idea as the KeysHostBase of the
// keyboards of lot SONS2, written apart because the two lots ran side by
// side; the two can become one.)
#include "Synths.hpp"

namespace canopee {

/// A param of one of CANOPEE's own synthesizers.
struct SynthParam {
	const char* name;   // the display, <= 8 characters
	float min, max, def;
	uint8_t kind;       // core::DeviceKind
	const char* steps;  // DEV_SWITCH
	bool stepped;
};

/// A factory sound: every param.
template <int N>
struct SynthSound {
	const char* name;
	float v[N];
};

/// The row above the pads: a switch each (its param, its name).
struct SynthButton {
	int param;
	const char* name;
};

/// What the two hosts share: the params in `extra`, the first page and the
/// pages from a table, the encoders and the row above the pads.
struct SynthHostBase : Host {
	const SynthParam* defs = nullptr;
	const char* title = "";
	core::DeviceControl first[push::kEncoders] = {};
	core::DeviceMap map;
	const SynthButton* buttons = nullptr;
	int buttonCount = 0;
	int ctl = 0;  // samples to the next copy of the params into the engine

	struct Params : core::DeviceParams {
		SynthHostBase& h;
		explicit Params(SynthHostBase& host) : h(host) {}
		float deviceMin(int id) const override { return h.lo[id < 0 ? 0 : id]; }
		float deviceMax(int id) const override { return h.hi[id < 0 ? 0 : id]; }
		float deviceGet(int id) const override { return h.get(id); }
		void deviceSet(int id, float v) override { h.set(id, v); }
	};

	void setup(int id, const SynthParam* d, int n, const int* firstIds, const core::DevicePage* pages, int pageCount, const char* name) {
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

	/// A switch of the row: the next position (round), a dial: low / high.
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
		Params hp(const_cast<SynthHostBase&>(*this));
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
		Params hp(const_cast<SynthHostBase&>(*this));
		for (int i = 0; i < buttonCount; i++) {
			char v[16] = "";
			core::DeviceControl dc{buttons[i].param, buttons[i].name, defs[buttons[i].param].kind, defs[buttons[i].param].steps};
			core::deviceValue(dc, hp, v, sizeof(v));
			l.setLower(i, buttons[i].name, v);
		}
		l.setHint("row above the pads = its switches  Device = its pages");
	}
	template <int N>
	void loadSound(const SynthSound<N>& s) {
		for (int i = 0; i < N && i < count; i++)
			set(i, s.v[i]);
	}
	static float velocity01(int v) { return static_cast<float>(v < 1 ? 1 : (v > 127 ? 127 : v)) / 127.f; }
};

#define SP_DIAL(name, def) {name, 0.f, 1.f, def, core::DEV_DIAL, nullptr, false}
#define SP_BI(name, def) {name, 0.f, 1.f, def, core::DEV_BIPOLAR, nullptr, false}
#define SP_SW(name, max, def, steps) {name, 0.f, max, def, core::DEV_SWITCH, steps, true}

// --- CHIPTUNE ----------------------------------------------------------------------
namespace sc = synths::chip;
constexpr SynthParam kChipParams[sc::CP_COUNT] = {
	SP_SW("Wave", 3.f, 0.f, "PULSE|TRI|NOISE|PLS+TRI"),
	SP_SW("Duty", 3.f, 2.f, "12.5%|25%|50%|75%"),
	SP_DIAL("Duty Mod", 0.f),
	SP_SW("Noise", 1.f, 0.f, "LONG|SHORT"),
	SP_SW("Arp", 7.f, 0.f, "OFF|CHORD|MAJ|MIN|OCT|5TH|DIM|SUS"),
	{"Arp Spd", 1.f, 8.f, 1.f, core::DEV_NUMBER, nullptr, true},
	SP_SW("Frame", 1.f, 1.f, "50 HZ|60 HZ"),
	SP_DIAL("Vib Dep", 0.25f),
	SP_DIAL("Vib Rt", 0.4f),
	SP_DIAL("Vib Dly", 0.3f),
	SP_BI("Sweep", 0.5f),
	SP_DIAL("Swp Time", 0.3f),
	SP_DIAL("Attack", 0.f),
	SP_DIAL("Decay", 0.3f),
	SP_DIAL("Sustain", 0.7f),
	SP_DIAL("Release", 0.3f),
	SP_DIAL("Crush", 0.f),
	SP_DIAL("Rate", 0.f),
	SP_DIAL("Tone", 0.8f),
	SP_SW("Mono", 1.f, 0.f, "POLY|MONO"),
	SP_DIAL("Glide", 0.f),
	SP_BI("Tune", 0.5f),
	SP_DIAL("Vel Sens", 0.3f),
	{"Volume", 0.f, 2.f, 1.f, core::DEV_DIAL, nullptr, false},
};
constexpr int kChipFirst[push::kEncoders] = {sc::CP_WAVE, sc::CP_DUTY, sc::CP_ARP, sc::CP_SWEEP, sc::CP_VIBDEPTH, sc::CP_BITS, sc::CP_RATE, sc::CP_TONE};
#define CHC(id) core::DeviceControl{sc::id, kChipParams[sc::id].name, kChipParams[sc::id].kind, kChipParams[sc::id].steps}
// Four pages, one per tab of the house: SOURCE (the channel), MOD (the
// driver's effects), AMPLI (the volume by the frame), FX (the converter).
constexpr core::DevicePage kChipPages[4] = {
	{"CHANNEL", {CHC(CP_WAVE), CHC(CP_DUTY), CHC(CP_DUTYMOD), CHC(CP_NOISE), CHC(CP_MONO), CHC(CP_GLIDE), CHC(CP_TUNE), core::kDeviceNone}},
	{"ARP+VIB", {CHC(CP_ARP), CHC(CP_ARPSPEED), CHC(CP_FRAME), CHC(CP_VIBDEPTH), CHC(CP_VIBRATE), CHC(CP_VIBDELAY), CHC(CP_SWEEP), CHC(CP_SWEEPTIME)}},
	{"VOLUME", {CHC(CP_ATTACK), CHC(CP_DECAY), CHC(CP_SUSTAIN), CHC(CP_RELEASE), CHC(CP_VELOCITY), CHC(CP_LEVEL), core::kDeviceNone, core::kDeviceNone}},
	{"CONVERTER", {CHC(CP_BITS), CHC(CP_RATE), CHC(CP_TONE), core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone}},
};
#undef CHC
constexpr SynthButton kChipButtons[5] = {{sc::CP_WAVE, "WAVE"}, {sc::CP_DUTY, "DUTY"}, {sc::CP_ARP, "ARP"}, {sc::CP_MONO, "MONO"}, {sc::CP_FRAME, "FRAME"}};

// The sounds: Wave Duty DutyMod Noise Arp ArpSpd Frame / VibDep VibRt VibDly Sweep SwpTime /
// A D S R / Crush Rate Tone / Mono Glide Tune Vel Volume.
using ChipSound = SynthSound<sc::CP_COUNT>;
constexpr ChipSound kChipSounds[] = {
	{"Square Lead", {0, 2, 0, 0, 0, 1, 1, 0.30f, 0.45f, 0.35f, 0.5f, 0.3f, 0.f, 0.3f, 0.70f, 0.3f, 0.f, 0.f, 0.8f, 1, 0.10f, 0.5f, 0.3f, 1.f}},
	{"Thin Lead", {0, 0, 0, 0, 0, 1, 1, 0.40f, 0.55f, 0.25f, 0.5f, 0.3f, 0.f, 0.2f, 0.60f, 0.3f, 0.f, 0.f, 0.8f, 1, 0.05f, 0.5f, 0.3f, 1.f}},
	{"Tri Bass", {1, 2, 0, 0, 0, 1, 1, 0.00f, 0.40f, 0.30f, 0.5f, 0.3f, 0.f, 0.0f, 1.00f, 0.1f, 0.f, 0.f, 0.9f, 1, 0.05f, 0.5f, 0.2f, 1.f}},
	{"Pulse Bass", {3, 1, 0, 0, 0, 1, 1, 0.00f, 0.40f, 0.30f, 0.5f, 0.3f, 0.f, 0.4f, 0.60f, 0.1f, 0.f, 0.f, 0.7f, 1, 0.00f, 0.5f, 0.3f, 1.f}},
	{"Arp Chord", {0, 1, 0, 0, 1, 1, 0, 0.00f, 0.40f, 0.30f, 0.5f, 0.3f, 0.f, 0.2f, 0.80f, 0.2f, 0.f, 0.f, 0.8f, 0, 0.00f, 0.5f, 0.3f, 1.f}},
	{"Coin Pluck", {0, 2, 0, 0, 4, 2, 1, 0.00f, 0.40f, 0.30f, 0.5f, 0.3f, 0.f, 0.5f, 0.00f, 0.2f, 0.f, 0.f, 0.8f, 0, 0.00f, 0.5f, 0.3f, 1.f}},
	{"Laser Zap", {0, 0, 0.5f, 0, 0, 1, 1, 0.00f, 0.40f, 0.30f, 1.0f, 0.25f, 0.f, 0.6f, 0.00f, 0.3f, 0.f, 0.f, 0.8f, 0, 0.00f, 0.5f, 0.3f, 1.f}},
	{"Lo-Fi Pad", {0, 2, 0.6f, 0, 0, 1, 1, 0.20f, 0.30f, 0.50f, 0.5f, 0.3f, 0.6f, 0.5f, 0.90f, 0.7f, 0.55f, 0.35f, 0.5f, 0, 0.00f, 0.5f, 0.2f, 1.f}},
};
constexpr int kChipSoundCount = static_cast<int>(sizeof(kChipSounds) / sizeof(kChipSounds[0]));

struct ChipHost : SynthHostBase {
	sc::Engine eng;
	ChipHost() {
		setup(E_CHIP, kChipParams, sc::CP_COUNT, kChipFirst, kChipPages, 4, "Chiptune");
		buttons = kChipButtons;
		buttonCount = 5;
		copyParams();
	}
	void copyParams() {
		for (int i = 0; i < sc::CP_COUNT; i++)
			eng.p[i] = extra[i];
	}
	void noteOn(int note, int velocity) override {
		copyParams();
		eng.vm.noteKey = note;  // (parnote)
		eng.noteOn(note, velocity01(velocity));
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
			eng.vm.run(8.f / sampleRate);  // (parnote)
		}
		eng.vm.nv.press = p.note;
		eng.pressure = p.most;
		eng.process(l, r);
	}
	int presets() const override { return kChipSoundCount; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", i >= 0 && i < kChipSoundCount ? kChipSounds[i].name : ""); }
	void loadPreset(int i) override {
		if (i >= 0 && i < kChipSoundCount)
			loadSound(kChipSounds[i]);
	}
	/// Fine and a link's bend: -1..1 of two semitones, as the replicas' benders.
	void bendSet(float amount) override { eng.bend = 2.f * (amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount)); }
	bool glides() const override { return true; }  // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend (up to two octaves)
	const char* pressureWhat() const override { return "vibrato depth, all"; }
	const char* wheelName() const override { return "Vib Dep"; }
	float wheelGet() const override { return norm(sc::CP_VIBDEPTH); }
	void wheelSet(float v) override { setNorm(sc::CP_VIBDEPTH, v); }
};

// --- HOOVER ------------------------------------------------------------------------
namespace sh = synths::hoover;
constexpr SynthParam kHooverParams[sh::HP_COUNT] = {
	SP_DIAL("Detune", 0.45f),
	{"Stack", 1.f, 7.f, 5.f, core::DEV_NUMBER, nullptr, true},
	SP_DIAL("PWM", 0.6f),
	SP_DIAL("PWM Rate", 0.35f),
	SP_DIAL("Oct Down", 0.5f),
	SP_SW("Chorus", 3.f, 2.f, "OFF|I|II|I+II"),
	SP_BI("Dive", 0.646f),  // +7 semitones, down to the note
	SP_DIAL("Dive Tm", 0.35f),
	SP_DIAL("Glide", 0.15f),
	SP_SW("Mono", 1.f, 0.f, "POLY|MONO"),
	SP_DIAL("Cutoff", 0.7f),
	SP_DIAL("Reso", 0.15f),
	SP_DIAL("Env Amt", 0.2f),
	SP_DIAL("Attack", 0.02f),
	SP_DIAL("Decay", 0.4f),
	SP_DIAL("Sustain", 0.85f),
	SP_DIAL("Release", 0.3f),
	SP_DIAL("Drive", 0.2f),
	SP_BI("Tune", 0.5f),
	SP_DIAL("Vel Sens", 0.3f),
	{"Volume", 0.f, 2.f, 1.f, core::DEV_DIAL, nullptr, false},
};
constexpr int kHooverFirst[push::kEncoders] = {sh::HP_DETUNE, sh::HP_PWM, sh::HP_PWMRATE, sh::HP_OCTDOWN, sh::HP_DIVE, sh::HP_DIVETIME, sh::HP_GLIDE, sh::HP_CUTOFF};
#define HVC(id) core::DeviceControl{sh::id, kHooverParams[sh::id].name, kHooverParams[sh::id].kind, kHooverParams[sh::id].steps}
constexpr core::DevicePage kHooverPages[5] = {
	{"SAWS", {HVC(HP_DETUNE), HVC(HP_STACK), HVC(HP_PWM), HVC(HP_PWMRATE), HVC(HP_OCTDOWN), HVC(HP_TUNE), core::kDeviceNone, core::kDeviceNone}},
	{"FILTER", {HVC(HP_CUTOFF), HVC(HP_RESO), HVC(HP_ENVAMT), HVC(HP_DRIVE), core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone}},
	{"ENVELOPE", {HVC(HP_ATTACK), HVC(HP_DECAY), HVC(HP_SUSTAIN), HVC(HP_RELEASE), HVC(HP_VELOCITY), HVC(HP_LEVEL), core::kDeviceNone, core::kDeviceNone}},
	{"DIVE+GLIDE", {HVC(HP_DIVE), HVC(HP_DIVETIME), HVC(HP_GLIDE), HVC(HP_MONO), core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone}},
	{"CHORUS", {HVC(HP_CHORUS), core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone}},
};
#undef HVC
constexpr SynthButton kHooverButtons[2] = {{sh::HP_CHORUS, "CHORUS"}, {sh::HP_MONO, "MONO"}};

// The sounds: Detune Stack PWM PWMRate OctDown Chorus Dive DiveTm Glide Mono /
// Cutoff Reso EnvAmt / A D S R / Drive Tune Vel Volume.
using HooverSound = SynthSound<sh::HP_COUNT>;
constexpr HooverSound kHooverSounds[] = {
	{"Hoover", {0.45f, 5, 0.60f, 0.35f, 0.50f, 2, 0.646f, 0.35f, 0.15f, 0, 0.70f, 0.15f, 0.20f, 0.02f, 0.4f, 0.85f, 0.30f, 0.20f, 0.5f, 0.3f, 1.f}},
	{"Hoover Lead", {0.50f, 7, 0.70f, 0.40f, 0.60f, 2, 0.750f, 0.40f, 0.35f, 1, 0.75f, 0.15f, 0.20f, 0.01f, 0.4f, 0.90f, 0.25f, 0.30f, 0.5f, 0.3f, 1.f}},
	{"Hoover Stab", {0.40f, 5, 0.55f, 0.30f, 0.50f, 2, 0.600f, 0.20f, 0.05f, 0, 0.65f, 0.20f, 0.45f, 0.00f, 0.3f, 0.30f, 0.20f, 0.30f, 0.5f, 0.4f, 1.f}},
	{"Dark Hoover", {0.55f, 6, 0.65f, 0.25f, 1.00f, 3, 0.700f, 0.45f, 0.20f, 0, 0.45f, 0.25f, 0.25f, 0.02f, 0.4f, 0.85f, 0.35f, 0.45f, 0.5f, 0.3f, 0.75f}},
	{"Hoover Pad", {0.40f, 7, 0.50f, 0.20f, 0.40f, 1, 0.560f, 0.50f, 0.20f, 0, 0.60f, 0.10f, 0.15f, 0.40f, 0.6f, 0.90f, 0.60f, 0.10f, 0.5f, 0.2f, 1.f}},
	{"Rave Bass", {0.30f, 3, 0.50f, 0.30f, 1.00f, 2, 0.600f, 0.20f, 0.10f, 1, 0.50f, 0.20f, 0.35f, 0.00f, 0.35f, 0.70f, 0.15f, 0.40f, 0.5f, 0.3f, 1.f}},
};
constexpr int kHooverSoundCount = static_cast<int>(sizeof(kHooverSounds) / sizeof(kHooverSounds[0]));

struct HooverHost : SynthHostBase {
	sh::Engine eng;
	HooverHost() {
		setup(E_HOOVER, kHooverParams, sh::HP_COUNT, kHooverFirst, kHooverPages, 5, "Hoover");
		buttons = kHooverButtons;
		buttonCount = 2;
		copyParams();
	}
	void copyParams() {
		for (int i = 0; i < sh::HP_COUNT; i++)
			eng.p[i] = extra[i];
	}
	void noteOn(int note, int velocity) override {
		copyParams();
		eng.vm.noteKey = note;  // (parnote)
		eng.noteOn(note, velocity01(velocity));
	}
	// (parnote) the sources per note
	ownpoly::VoiceMod* noteVoices() override { return &eng.vm; }
	bool noteParam(int id) const override { return id == ownpoly::VP_PITCH || id == ownpoly::VP_GAIN || id == sh::HP_CUTOFF || id == sh::HP_RESO || id == sh::HP_ENVAMT; }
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
			eng.vm.run(8.f / sampleRate);  // (parnote)
		}
		eng.vm.nv.press = p.note;
		eng.pressure = p.most;
		eng.process(l, r);
	}
	int presets() const override { return kHooverSoundCount; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", i >= 0 && i < kHooverSoundCount ? kHooverSounds[i].name : ""); }
	void loadPreset(int i) override {
		if (i >= 0 && i < kHooverSoundCount)
			loadSound(kHooverSounds[i]);
	}
	void bendSet(float amount) override { eng.bend = 2.f * (amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount)); }
	bool glides() const override { return true; }  // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend (up to two octaves)
	const char* pressureWhat() const override { return "filter cutoff, all"; }
	const char* wheelName() const override { return "PWM"; }
	float wheelGet() const override { return norm(sh::HP_PWM); }
	void wheelSet(float v) override { setNorm(sh::HP_PWM, v); }
};

#undef SP_DIAL
#undef SP_BI
#undef SP_SW

}  // namespace canopee
