#pragma once
// The MindMeld console (MixMaster 16 or Jr + AuxExpander) behind Push Core's
// fader wall: when one is in the rack, Volume shows it instead of Core's own
// 8-channel mixer. Every controlled parameter is a ParamHandle, bound once
// on the UI thread and only when the mixer changes: Rack shows the mapping,
// and a removed mixer never leaves a dangling pointer.
//
// Parameter ids were read on the device with the previous plugin (MixMaster
// 16 verified parameter by parameter).
//
// (2026-11-19, MIX) An OPTION, off by default: Push Core is the console. A
// MindMeld in the rack is left alone (no handle bound, not on the wall, not
// reached by Mute / Solo) unless Core's menu "Pilot a MindMeld console" is
// on (patch key "consoleMindMeld"; absent = off, a patch of before too).
// The owner sums Core into one MixMaster track for its aux effects: the
// wall had opened on the MixMaster's empty tracks, with Mute + pad on them.
#include "../plugin.hpp"
#include "Wall.hpp"

#include <atomic>
#include <cstdio>
#include <string>
#include <vector>

namespace console {

constexpr int kMaxTracks = 16;
constexpr int kAux = 4;
constexpr int kGroups = 4;
constexpr int kCols = 8;
constexpr int kTextLen = 8;

struct Profile {
	const char* mixSlug;
	const char* auxSlug;
	const char* name;
	int tracks, groups;
	int fader, pan, mute, solo;  // per track: base + track
	int master, masterMute;
	int grpLevel;                // base + group
	int retLevel, retMute;       // on the AuxExpander: base + aux
	// AuxExpander sends: 4 * track + aux
};
constexpr Profile kProfiles[2] = {
	{"MixMaster", "AuxExpander", "MixMaster 16", 16, 4, 0, 20, 40, 60, 83, 80, 16, 120, 100},
	{"MixMasterJr", "AuxExpanderJr", "MixMaster Jr", 8, 2, 0, 10, 20, 30, 43, 40, 8, 70, 50},
};

// Pad rows -> fader position: wall::consoleRowLevel() (row 6 = the fader's own
// 0 dB, the top row = the end of its travel), see rowLevel() below.
constexpr const char* kEncoderLabels[8] = {"Level", "Pan", "Send A", "Send B", "Send C", "Send D", "Master", "Ret A"};

struct MindMeldConsole {
	ParamHandle fader[kMaxTracks], pan[kMaxTracks], mute[kMaxTracks], solo[kMaxTracks];
	ParamHandle send[kMaxTracks * kAux];
	ParamHandle grpLevel[kGroups], retLevel[kAux], retMute[kAux];
	ParamHandle master, masterMute;

	std::atomic<int64_t> mixerId{-1}, auxId{-1};
	std::atomic<int> profileIdx{-1};
	int64_t wantMixer = -1, wantAux = -1;
	int wantProfile = -1;
	std::atomic<bool> restorePending{false};
	// (2026-11-19, MIX) Off: nothing of the MindMeld is bound, bound() is false
	// everywhere (the wall, routeOf, the track names), Core is the console.
	std::atomic<bool> enabled{false};
	int bank = 0;  // 0 tracks 1-8, 1 tracks 9-16, 2 buses (groups + returns); banks() = Push Core's own
	               // channels, a bank the wall adds after the console's (core/Wall.hpp)
	int sel = 0;   // selected track
	char valueBuf[2][8][kTextLen + 1] = {};
	std::atomic<int> textFront{0};
	float textTimer = 0.f, scanTimer = 1.f;

	// --- lifetime (module ctor / dtor) ---------------------------------------
	void registerHandles() {
		auto reg = [](ParamHandle& h, const std::string& text) {
			h.color = nvgRGB(0x2f, 0xdc, 0xd6);
			h.text = "Push Core console: " + text;
			APP->engine->addParamHandle(&h);
		};
		for (int t = 0; t < kMaxTracks; t++) {
			reg(fader[t], string::f("track %d level", t + 1));
			reg(pan[t], string::f("track %d pan", t + 1));
			reg(mute[t], string::f("track %d mute", t + 1));
			reg(solo[t], string::f("track %d solo", t + 1));
			for (int a = 0; a < kAux; a++)
				reg(send[t * kAux + a], string::f("track %d send %c", t + 1, 'A' + a));
		}
		for (int g = 0; g < kGroups; g++)
			reg(grpLevel[g], string::f("group %d level", g + 1));
		for (int a = 0; a < kAux; a++) {
			reg(retLevel[a], string::f("return %c level", 'A' + a));
			reg(retMute[a], string::f("return %c mute", 'A' + a));
		}
		reg(master, "master level");
		reg(masterMute, "master mute");
	}
	void unregisterHandles() {
		auto unreg = [](ParamHandle& h) { APP->engine->removeParamHandle(&h); };
		for (int t = 0; t < kMaxTracks; t++) {
			unreg(fader[t]);
			unreg(pan[t]);
			unreg(mute[t]);
			unreg(solo[t]);
			for (int a = 0; a < kAux; a++)
				unreg(send[t * kAux + a]);
		}
		for (auto& h : grpLevel)
			unreg(h);
		for (auto& h : retLevel)
			unreg(h);
		for (auto& h : retMute)
			unreg(h);
		unreg(master);
		unreg(masterMute);
	}

	// --- engine-side access ---------------------------------------------------
	static ParamQuantity* quantity(const ParamHandle& h) {
		Module* m = h.module;
		if (!m || h.paramId < 0 || h.paramId >= static_cast<int>(m->paramQuantities.size()))
			return nullptr;
		return m->paramQuantities[h.paramId];
	}
	static float scaledOf(const ParamHandle& h) {
		ParamQuantity* q = quantity(h);
		return q ? q->getScaledValue() : 0.f;
	}
	static bool isOn(const ParamHandle& h) {
		ParamQuantity* q = quantity(h);
		return q && q->getValue() > 0.5f;
	}
	static void setScaled(const ParamHandle& h, float v) {
		if (ParamQuantity* q = quantity(h))
			q->setScaledValue(math::clamp(v, 0.f, 1.f));
	}
	static void nudge(const ParamHandle& h, float delta) {
		if (ParamQuantity* q = quantity(h))
			q->moveScaledValue(delta);
	}
	static void toggle(const ParamHandle& h) {
		if (ParamQuantity* q = quantity(h))
			q->setValue(q->getValue() > 0.5f ? 0.f : 1.f);
	}
	bool bound() const { return mixerId.load(std::memory_order_relaxed) >= 0; }
	const Profile* profile() const {
		int p = profileIdx.load(std::memory_order_relaxed);
		return p >= 0 ? &kProfiles[p] : nullptr;
	}
	int tracks() const {
		const Profile* p = profile();
		return p ? p->tracks : 0;
	}
	int banks() const { return tracks() > 8 ? 3 : 2; }
	/// The level handle behind a pad column of the current bank.
	const ParamHandle* columnLevel(int col) const {
		const Profile* p = profile();
		if (!p)
			return nullptr;
		if (bank == banks() - 1)  // buses
			return col < 4 ? (col < p->groups ? &grpLevel[col] : nullptr) : &retLevel[col - 4];
		int t = bank * kCols + col;
		return t < p->tracks ? &fader[t] : nullptr;
	}
	int columnTrack(int col) const {
		int t = bank * kCols + col;
		return bank < banks() - 1 && t < tracks() ? t : -1;
	}
	/// Where the 0 dB of a fader is on its travel: its default value.
	static float unityOf(const ParamHandle& h) {
		ParamQuantity* q = quantity(h);
		return q ? q->toScaled(q->getDefaultValue()) : 0.5f;
	}
	/// The fader position pad row `row` sets, and the top lit pad of a column.
	static float rowLevel(const ParamHandle& h, int row) { return wall::consoleRowLevel(row, unityOf(h)); }
	static int levelRow(const ParamHandle& h) { return wall::consoleLitRow(scaledOf(h), unityOf(h)); }
	const ParamHandle* encoderHandle(int i) const {
		if (!bound() || sel >= tracks())
			return nullptr;
		bool aux = auxId.load(std::memory_order_relaxed) >= 0;
		switch (i) {
			case 0: return &fader[sel];
			case 1: return &pan[sel];
			case 2: case 3: case 4: case 5: return aux ? &send[sel * kAux + i - 2] : nullptr;
			case 6: return &master;
			case 7: return aux ? &retLevel[0] : nullptr;
			default: return nullptr;
		}
	}

	// --- UI thread ---------------------------------------------------------------
	static void bind(ParamHandle& h, int64_t moduleId, int paramId) {
		if (h.moduleId == moduleId && (moduleId < 0 || h.paramId == paramId))
			return;  // identical binding: re-asserting it would drop it
		APP->engine->updateParamHandle(&h, moduleId, paramId, true);
	}
	void bindAll(int64_t mixer, int64_t aux, int prof) {
		const Profile* p = prof >= 0 && mixer >= 0 ? &kProfiles[prof] : nullptr;
		for (int t = 0; t < kMaxTracks; t++) {
			bool on = p && t < p->tracks;
			bind(fader[t], on ? mixer : -1, on ? p->fader + t : 0);
			bind(pan[t], on ? mixer : -1, on ? p->pan + t : 0);
			bind(mute[t], on ? mixer : -1, on ? p->mute + t : 0);
			bind(solo[t], on ? mixer : -1, on ? p->solo + t : 0);
			for (int a = 0; a < kAux; a++) {
				bool sa = on && aux >= 0;
				bind(send[t * kAux + a], sa ? aux : -1, sa ? t * kAux + a : 0);
			}
		}
		for (int g = 0; g < kGroups; g++) {
			bool on = p && g < p->groups;
			bind(grpLevel[g], on ? mixer : -1, on ? p->grpLevel + g : 0);
		}
		for (int a = 0; a < kAux; a++) {
			bool on = p && aux >= 0;
			bind(retLevel[a], on ? aux : -1, on ? p->retLevel + a : 0);
			bind(retMute[a], on ? aux : -1, on ? p->retMute + a : 0);
		}
		bind(master, p ? mixer : -1, p ? p->master : 0);
		bind(masterMute, p ? mixer : -1, p ? p->masterMute : 0);
		mixerId.store(p ? mixer : -1);
		auxId.store(p ? aux : -1);
		profileIdx.store(p ? prof : -1);
	}
	static bool isModel(Module* m, const char* plugin, const char* slug) {
		return m && m->model && m->model->plugin && m->model->plugin->slug == plugin && m->model->slug == slug;
	}
	/// The first MindMeld console in the rack (the current one wins while it exists).
	void scan() {
		int64_t mixer = -1, aux = -1;
		int prof = -1;
		std::vector<int64_t> ids = APP->engine->getModuleIds();
		int64_t current = mixerId.load();
		for (int64_t id : ids) {
			Module* m = APP->engine->getModule(id);
			for (int p = 0; p < 2; p++)
				if (isModel(m, "MindMeldModular", kProfiles[p].mixSlug) && (mixer < 0 || id == current)) {
					mixer = id;
					prof = p;
				}
		}
		if (mixer >= 0)
			for (int64_t id : ids)
				if (isModel(APP->engine->getModule(id), "MindMeldModular", kProfiles[prof].auxSlug)) {
					aux = id;
					break;
				}
		if (mixer != mixerId.load() || aux != auxId.load() || prof != profileIdx.load())
			bindAll(mixer, aux, prof);
	}
	void uiStep(float dt) {
		if (!enabled.load(std::memory_order_relaxed)) {
			// (2026-11-19, MIX) The option off: let go of a MindMeld held
			// (its handles free again); the saved one waits in want* for the
			// option to come back on.
			if (mixerId.load() >= 0 || auxId.load() >= 0 || profileIdx.load() >= 0)
				bindAll(-1, -1, -1);
			scanTimer = 1.f;  // option on again: looked for at once
			return;
		}
		if (restorePending.exchange(false, std::memory_order_acq_rel))
			bindAll(wantMixer, wantAux, wantProfile);
		scanTimer += dt;
		if (scanTimer >= 1.f) {
			scanTimer = 0.f;
			scan();
		}
		textTimer += dt;
		if (textTimer < 0.1f)
			return;
		textTimer = 0.f;
		int back = 1 - textFront.load(std::memory_order_relaxed);
		for (int i = 0; i < 8; i++) {
			const ParamHandle* h = encoderHandle(i);
			ParamQuantity* q = h ? quantity(*h) : nullptr;
			if (!q) {
				valueBuf[back][i][0] = 0;
				continue;
			}
			std::string v = q->getDisplayValueString() + q->getUnit();
			std::snprintf(valueBuf[back][i], kTextLen + 1, "%.*s", kTextLen, v.c_str());
		}
		textFront.store(back, std::memory_order_release);
	}

	// --- persistence ---------------------------------------------------------------
	void toJson(json_t* rootJ) const {
		json_object_set_new(rootJ, "consoleMixer", json_integer(mixerId.load()));
		json_object_set_new(rootJ, "consoleAux", json_integer(auxId.load()));
		json_object_set_new(rootJ, "consoleProfile", json_integer(profileIdx.load()));
		json_object_set_new(rootJ, "consoleBank", json_integer(bank));
		json_object_set_new(rootJ, "consoleSel", json_integer(sel));
		json_object_set_new(rootJ, "consoleMindMeld", json_boolean(enabled.load()));
	}
	void fromJson(json_t* rootJ) {
		// (2026-11-19, MIX) Absent (every patch of before) = off: Core is the console.
		json_t* opt = json_object_get(rootJ, "consoleMindMeld");
		enabled.store(wall::mindMeldOption(opt != nullptr, opt && json_is_true(opt)));
		if (json_t* v = json_object_get(rootJ, "consoleBank"))
			bank = math::clamp(static_cast<int>(json_integer_value(v)), 0, 4);  // (volume2) + Core's 9-16
		if (json_t* v = json_object_get(rootJ, "consoleSel"))
			sel = math::clamp(static_cast<int>(json_integer_value(v)), 0, kMaxTracks - 1);
		json_t* m = json_object_get(rootJ, "consoleMixer");
		json_t* pr = json_object_get(rootJ, "consoleProfile");
		if (m && pr && json_integer_value(m) >= 0) {
			wantMixer = json_integer_value(m);
			json_t* a = json_object_get(rootJ, "consoleAux");
			wantAux = a ? json_integer_value(a) : -1;
			wantProfile = static_cast<int>(json_integer_value(pr));
			restorePending.store(true, std::memory_order_release);
		}
	}
};

}  // namespace console
