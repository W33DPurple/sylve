// The page of the links: what moves what, in a machine or from one to another.
// Drawn whole at each frame (a zone a thing to click), read from the machines
// themselves: a link made at the Push is there at once. What is asked goes by
// core::ModIn's queues, on the machine's audio thread, with its Undo.
#include "Shell.hpp"
#include "Kit.hpp"
#include "../host/Host.hpp"
#include "../../src/core/AppSheet.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/SharedFx.hpp"
#include "../../src/core/CoreBuses.hpp"
#include "../../src/facades/Editor.hpp"
#include <algorithm>
#include <cstring>
#include <map>

using namespace rack;
using namespace kit;
using host::Item;

namespace shell {
static host::Host& H() { return host::get(); }
static engine::Module* coreM() { return H().core ? H().core->m : nullptr; }
/// What the ducks of the rack listen to (SC BUS, KEY; the MIXER, KEY).
static std::string dipsOn() {
	const int key = int(std::lround(appcore::stripPlace(coreM(), 0, clairiere::ST_KEY) * (clairiere::kKeyPositions - 1)));
	if (key == 9) return "Dips on the clock";
	for (const Item& i : H().items)
		if (key && i.ch.index >= 0 && clairiere::keyPosition(i.ch.index) == key) return "Dips on " + i.name;
	return key ? string::f("Dips on channel %d", key < 9 ? key : key - 1) : "Dips on the kick";
}

// -------------------------------------------------------------- what there is

struct Dev {  // a machine that has settings to move
	int64_t id = -1;
	Instrument* inst = nullptr;
	core::ModIn* mod = nullptr;
	core::ModRoute routes[core::kModRoutes];
	const core::ModTable* t = nullptr;
	int place = -1;  // on the rack's bus (core::kRackMachineKeys), -1 = its sources stay its own
	std::string name;
	NVGcolor color;
};
/// Lower case, no accents: "foret" finds FORÊT.
static std::string fold(const std::string& s) {
	std::string r;
	for (size_t i = 0; i < s.size(); i++) {
		const uint8_t c = uint8_t(s[i]);
		if (c != 0xC3 || i + 1 >= s.size()) {
			r += char(c >= 'A' && c <= 'Z' ? c + 32 : c);
			continue;
		}
		const uint8_t d = uint8_t(s[++i]) | 0x20;  // À..Þ as à..þ
		r += d <= 0xA6 ? 'a' : d == 0xA7 ? 'c' : d <= 0xAB ? 'e' : d <= 0xAF ? 'i' : d == 0xB1 ? 'n' : d <= 0xB8 ? 'o' : d <= 0xBC ? 'u' : 'y';
	}
	return r;
}
/// Every word of `asked` is in `text`, in any order.
static bool holds(const std::string& text, const std::string& asked) {
	for (size_t a = 0; a < asked.size();) {
		const size_t b = std::min(asked.find(' ', a), asked.size());
		if (b > a && text.find(asked.c_str() + a, 0, b - a) == std::string::npos) return false;
		a = b + 1;
	}
	return true;
}
static std::vector<Dev> devs;
static void look() {
	devs.clear();
	for (Item& i : H().items) {
		Dev d;
		d.inst = dynamic_cast<Instrument*>(i.m);
		d.mod = d.inst ? d.inst->modGesture() : nullptr;
		d.t = d.inst ? d.inst->modTableOf() : nullptr;
		if (!d.mod || !d.t || i.core) continue;
		for (int i = 0; i < core::kModRoutes; i++) {
			auto& r = d.routes[i];
			const int flags = d.mod->shownRouteFlags[i].load(std::memory_order_relaxed);
			r.target = d.mod->shownRouteTarget[i].load(std::memory_order_relaxed);
			r.source = d.mod->shownRouteSource[i].load(std::memory_order_relaxed);
			r.amount = d.mod->shownRouteAmount[i].load(std::memory_order_relaxed);
			r.curve = flags & 255, r.off = flags & 256;
		}
		d.id = i.id, d.name = i.name, d.color = i.color;
		d.place = core::rackMachineSlot(d.inst->rackName());
		devs.push_back(d);
	}
}
static const Dev* dev(int64_t id) {
	for (const Dev& d : devs) if (d.id == id) return &d;
	return nullptr;
}
static const Dev* devAt(int place) {
	for (const Dev& d : devs) if (d.place == place) return &d;
	return nullptr;
}
static const Dev* devOf(const core::ModIn* m) {
	for (const Dev& d : devs) if (d.mod == m) return &d;
	return nullptr;
}
static bool present(const char* slug) {
	for (Item& i : H().items) if (i.m->model->slug == slug) return true;
	return false;
}

/// A source: a machine's own (core::ModSource), a MOD jack (kJack + n), or the
/// rack's (dev = -1).
struct Src {
	int64_t dev = -2;
	int s = -1;
	bool operator==(const Src& b) const { return dev == b.dev && s == b.s; }
	explicit operator bool() const { return s >= 0; }
};
constexpr int kJack = 1000;
/// Its place among the sources of machine `d`, -1 = it stays inside its own.
static int indexFor(const Src& k, const Dev& d) {
	if (!k || k.s >= kJack) return -1;
	if (k.dev == -1 || k.dev == d.id || k.s == core::MSRC_FLOW || k.s == core::MSRC_FLOWGATE) return k.s;
	const Dev* o = dev(k.dev);
	if (!o || o->place < 0 || (k.s != core::MSRC_ENV && k.s != core::MSRC_LFO2)) return -1;
	return core::otherSource(o->place) + (k.s == core::MSRC_LFO2);
}
/// The source route `s` of machine `d` reads. dev -3: a machine that is not there.
static Src srcOf(const Dev& d, int s) {
	using namespace core;
	for (int p = 0; p < kRackMachines; p++)
		if (s == otherSource(p) || s == otherSource(p) + 1) {
			const Dev* o = devAt(p);
			return {o ? o->id : -3, o ? (s == otherSource(p) ? int(MSRC_ENV) : int(MSRC_LFO2)) : s};
		}
	if (s == MSRC_FLOW || s == MSRC_FLOWGATE) {  // CHANT's, wherever it goes
		const Dev* o = devAt(kChantPlace);
		return {o ? o->id : -3, s};
	}
	const bool ofRack = s == MSRC_RACK_LFO || s == MSRC_KICK || (s >= MSRC_MACRO1 && s < MSRC_OTHER1) || seveOf(s) >= 0 || (s >= MSRC_LUC1 && s < MSRC_AMP1);
	return {ofRack ? -1 : d.id, s};
}
/// (parnote) Setting `t` of `d` takes source `s` (one PER NOTE: only where the engine reads it voice by voice).
static bool fits(const Dev& d, int t, int s) { return d.mod->sourceFits(*d.t, t, s); }
static std::string srcName(const Src& k) {
	using namespace core;
	const int s = k.s;
	if (s >= kJack) return string::f("MOD jack %d", s - kJack + 1);
	if (s < 0 || s >= kModSourcesEvery) return "";
	if (k.dev == -1 && s >= MSRC_MACRO1 && s < MSRC_OTHER1) return coreM() ? appcore::macro(coreM(), s - MSRC_MACRO1).name : kModSourceNamesEvery[s];
	if (seveOf(s) >= 0) return string::f("SÈVE %d", seveOf(s) + 1);
	if (s >= MSRC_AMP1 && s < MSRC_MAC1) return string::f("Follower %d", s - MSRC_AMP1 + 1);
	if (s >= MSRC_MAC1 && s < MSRC_PENV) return string::f("Internal macro %d", s - MSRC_MAC1 + 1);
	static const char* const luc[] = {"Light: kick", "Light: snare", "Light: hi-hat", "Light: sub", "Light: low", "Light: mid", "Light: high", "Light: brilliance", "Light: rise", "Light: drop"};
	if (s >= MSRC_LUC1 && s < MSRC_LUC1 + kLucioleValues) return luc[s - MSRC_LUC1];
	switch (s) {
		case MSRC_LFO: return "LFO 1";
		case MSRC_LFO2: return "LFO 2";
		case MSRC_LFO3: return "LFO 3";
		case MSRC_PRESS: return "Pad pressure";
		case MSRC_RACK_LFO: return "Rack LFO";
		case MSRC_KICK: return "FORÊT's kick";
		case MSRC_ENV: return "Envelope";
		case MSRC_VEL: return "Velocity";
		case MSRC_RNDNOTE: return "Random per note";
		case MSRC_RNDSTEP: return "Random per step";
		case MSRC_NOTE: return "Note pitch";
		case MSRC_STRIP: return "Push touch strip";
		case MSRC_PENV: return "Pitch envelope";
		case MSRC_FLOW: return "FLOW's random";
		case MSRC_FLOWGATE: return "FLOW's gate";
		case MSRC_NENV: return "Envelope of each note";
		case MSRC_NLFO: return "LFO of each note";
		case MSRC_NVEL: return "Velocity of each note";
		case MSRC_NKEY: return "Pitch of each note";
		case MSRC_NPRESS: return "Pressure of each note";
		case MSRC_NRND: return "Random of each note";
	}
	return kModSourceNamesEvery[s];
}
static NVGcolor srcColor(const Src& k) {
	using namespace core;
	const int s = k.s;
	if (seveOf(s) >= 0) return seveColor(seveOf(s));
	if (s >= MSRC_MACRO1 && s < MSRC_OTHER1) return nvgHSL(0.05f + 0.012f * (s - MSRC_MACRO1), 0.80f, 0.60f);
	if (s >= MSRC_AMP1 && s < MSRC_MAC1) return nvgHSL(0.47f + 0.02f * (s - MSRC_AMP1), 0.55f, 0.55f);
	if (s >= MSRC_MAC1 && s < MSRC_PENV) return nvgHSL(0.09f + 0.012f * (s - MSRC_MAC1), 0.45f, 0.66f);
	if (s >= MSRC_LUC1 && s < MSRC_AMP1) return nvgHSL(0.15f, 0.75f, 0.68f);
	if (s >= kJack) return hex(0xD9C9A8);
	if (slowSource(s)) return hex(0x7FC4F0);
	if (noteSource(s)) return nvgHSL(0.38f + 0.03f * (s - MSRC_NENV), 0.60f, 0.62f);
	switch (s) {
		case MSRC_LFO: return hex(0x7FC4F0);
		case MSRC_LFO2: return hex(0x5A9BFF);
		case MSRC_LFO3: return hex(0xA68CFF);
		case MSRC_RACK_LFO: return hex(0x6FE0E0);
		case MSRC_ENV: return hex(0x8FCB6B);
		case MSRC_PENV: return hex(0xC4DE6A);
		case MSRC_KICK: return hex(0xFF7A3C);
		case MSRC_VEL: return hex(0xF0C94A);
		case MSRC_RNDNOTE: case MSRC_RNDSTEP: case MSRC_FLOW: case MSRC_FLOWGATE: return hex(0xEE7FB8);
		case MSRC_PRESS: return hex(0xE8574F);
	}
	return hex(kDim);
}
static float srcNow(const Src& k) {
	using namespace core;
	const RackMod& r = RackMod::get();
	const int s = k.s;
	if (k.dev == -1) {
		if (s == MSRC_RACK_LFO) return r.lfo.latest();
		if (s == MSRC_KICK) return r.kick.latest();
		if (s >= MSRC_MACRO1 && s < MSRC_OTHER1) return r.macro[s - MSRC_MACRO1].latest();
		if (seveOf(s) >= 0) return r.seve[seveOf(s)].latest();
		if (s >= MSRC_LUC1 && s < MSRC_AMP1) return r.luciole[s - MSRC_LUC1].latest();
		return 0.f;
	}
	const Dev* d = dev(k.dev);
	if (!d || s < 0) return 0.f;
	if (s >= kJack) return d->mod->shownCv[(s - kJack) & 3].load(std::memory_order_relaxed) / kModVolts;
	return s < kModSourcesEvery ? d->mod->shownNow[s].load(std::memory_order_relaxed) : 0.f;
}
static std::vector<int> sourcesOf(const Dev* d) {
	using namespace core;
	std::vector<int> v;
	auto run = [&](int a, int n) { for (int k = 0; k < n; k++) v.push_back(a + k); };
	if (!d) {
		if (H().seve.m) for (int n = 0; n < kSeveSources; n++) v.push_back(seveSource(n));
		run(MSRC_RACK_LFO, 2), run(MSRC_MACRO1, kRackMacroValues);
		if (present("Luciole")) run(MSRC_LUC1, kLucioleValues);
		return v;
	}
	for (int s : {int(MSRC_LFO), int(MSRC_LFO2), int(MSRC_LFO3), int(MSRC_ENV)}) v.push_back(s);
	if (d->mod->penvHas) v.push_back(MSRC_PENV);
	if (d->place == kChantPlace) run(MSRC_FLOW, 2);
	for (int s : {int(MSRC_VEL), int(MSRC_NOTE), int(MSRC_RNDNOTE), int(MSRC_RNDSTEP)}) v.push_back(s);
	run(MSRC_AMP1, kAmpFollowers);
	v.push_back(MSRC_PRESS), v.push_back(MSRC_STRIP);
	run(MSRC_MAC1, kMachineMacros);
	if (d->mod->noteOf) run(MSRC_NENV, kNoteSources);
	if (d->mod->feed && d->mod->feed->feeder()) run(kJack, 4);
	if (d->mod->slowLayers) run(MSRC_SLOW1, kModSourcesEvery - MSRC_SLOW1);
	return v;
}

static std::string where(const Dev& d, int target) {  // "FILTRE", "3 · FX"
	if (!d.t->valid(target)) return "";
	char tn[16];
	d.t->tabName(d.t->t[target].tab, tn, sizeof(tn));
	const std::string p = d.t->t[target].prefix;
	return p.empty() ? tn : (p == "*" ? "chosen element" : p) + " · " + tn;
}
static std::string label(const Dev& d, int target) {
	char own[32];
	if (d.inst && d.t == d.inst->modTableOf() && d.inst->refShown(target, own, sizeof(own))) return own;
	return d.t->valid(target) ? std::string(d.t->t[target].name) : "?";
}

// ----------------------------------------------------------------- what is asked

static void ask(const Dev& d, int target, int source, float amount, int curve = -1, bool off = false, bool going = false, int replace = -1) {
	core::ModIn::AppRoute r;
	r.target = int16_t(target), r.source = uint8_t(source), r.curve = int8_t(curve), r.amount = amount, r.off = off, r.going = going, r.replace = int16_t(replace);
	if (!d.mod->appRoutes.push(r) && !going) H().notice(d.name + " does not answer: is it switched off?", true);
}
static void set(const Dev& d, int op, int id, float v = 0.f) { d.mod->appSets.push({op, id, v}); }
static int routesOf(const Dev& d) {
	int n = 0;
	for (const auto& r : d.routes) n += r.target >= 0 && r.amount != 0.f;
	return n;
}
static const core::ModRoute* routeOf(const Dev& d, int target, int source) {
	for (const auto& r : d.routes)
		if (r.target == target && r.source == source && r.amount != 0.f) return &r;
	return nullptr;
}

/// The knob of the dose of MOD jack `n`.
static int jackParam(const Dev& d, int n) {
	const std::string want = string::f("MOD %d amount", n + 1);
	for (int k = int(d.inst->params.size()) - 1; k >= 0; k--)
		if (engine::ParamQuantity* q = d.inst->getParamQuantity(k))
			if (q->name == want) return k;
	return -1;
}
static void connect(const Src& k, const Dev& d, int target, float amount) {
	if (k.s >= kJack) {
		if (k.dev == d.id) d.mod->askSet(k.s - kJack, target);
		return;
	}
	const int s = indexFor(k, d);
	if (s < 0) return H().notice(srcName(k) + " stays inside its machine: the envelope and LFO 2 go everywhere", true);
	if (routeOf(d, target, s)) return;
	if (!fits(d, target, s)) return H().notice(label(d, target) + " cannot be set note by note here: take the source of the whole machine", true);
	if (routesOf(d) >= core::kModRoutes) return H().notice(d.name + " already has 32 links", true);
	ask(d, target, s, amount);
	H().notice(srcName(k) + " → " + d.name + " " + label(d, target));
}

// ------------------------------------------------------------------ the armed one

static Src armed;
static bool open_ = false;
static int armedIn(const core::ModIn* m) {
	if (!armed || open_) return -1;
	const Dev* d = devOf(m);
	return d ? indexFor(armed, *d) : -1;
}
static float kept(float a) { return std::fabs(a) < 0.005f ? (a < 0.f ? -0.005f : 0.005f) : a; }  // a drag through 0 does not cut the link

struct Link {
	enum Kind { ROUTE, MACRO, JACK, OWN } kind = ROUTE;
	Src src;
	int64_t dev = -1;  // the machine moved
	int target = -1, source = -1, index = -1;  // `index`: of the macro's target, of its own link
	float amount = 0.f;
	int curve = 0;
	bool off = false;
	std::string from, to, at;  // OWN, MACRO: said by the machine
};

/// The settings of a source of `d`: a cell of its MOD pages (core::modPageCell), its name, its words.
struct SrcSet {
	int page, amp, enc;
	const char* name;
	std::function<std::string(int)> say;
};
static std::vector<SrcSet> setsOf(const Src& k) {
	using namespace core;
	std::vector<SrcSet> v;
	const int s = k.s;
	const auto add = [&](int page, int amp, int enc, const char* name, std::function<std::string(int)> say) { v.push_back({page, amp, enc, name, std::move(say)}); };
	const auto yes = [](int v) { return std::string(v ? "yes" : "no"); };
	if (s == MSRC_LFO2 || s == MSRC_LFO3) {
		const int p = s == MSRC_LFO2 ? MP_LFO2 : MP_LFO3;
		add(p, 0, 0, "Rate", [](int v) { return std::string(ModLfo::kRateNames[math::clamp(v, 0, ModLfo::kRates - 1)]); });
		static const char* const sh[] = {"Sine", "Triangle", "Ramp", "Square", "Random", "Smooth random"};
		add(p, 0, 1, "Shape", [](int v) { return std::string(sh[math::clamp(v, 0, 5)]); });
		add(p, 0, 2, "Synced", yes);
		add(p, 0, 3, "On the note", yes);
		add(p, 0, 4, "Rise", [](int v) { return std::string(ModLfo::kFadeNames[math::clamp(v, 0, ModLfo::kFades - 1)]); });
	}
	else if (s == MSRC_ENV) {
		add(MP_ENV, 0, 0, "Attack", [](int v) { return std::string(ModSources::kTimeNames[0][math::clamp(v, 0, 11)]); });
		add(MP_ENV, 0, 1, "Decay", [](int v) { return std::string(ModSources::kTimeNames[1][math::clamp(v, 0, 11)]); });
	}
	else if (s == MSRC_NENV) {
		add(MP_NOTE, 0, 0, "Attack", [](int v) { return std::string(ModSources::kTimeNames[0][math::clamp(v, 0, 11)]); });
		add(MP_NOTE, 0, 1, "Decay", [](int v) { return std::string(ModSources::kTimeNames[1][math::clamp(v, 0, 11)]); });
		add(MP_NOTE, 0, 2, "Sustain", [](int v) { return string::f("%d %%", v); });
		add(MP_NOTE, 0, 3, "Release", [](int v) { return std::string(ModSources::kTimeNames[1][math::clamp(v, 0, 11)]); });
	}
	else if (s == MSRC_NLFO) {
		static const char* const sh[] = {"Sine", "Triangle", "Ramp", "Square", "Random", "Smooth random"};
		static const char* const ph[] = {"0°", "90°", "180°", "270°", "Random"};
		add(MP_NOTE, 0, 4, "Rate", [](int v) { return std::string(ModLfo::kRateNames[math::clamp(v, 0, ModLfo::kRates - 1)]); });
		add(MP_NOTE, 0, 5, "Shape", [](int v) { return std::string(sh[math::clamp(v, 0, 5)]); });
		add(MP_NOTE, 0, 6, "Rise", [](int v) { return std::string(NoteMod::kFadeNames[math::clamp(v, 0, NoteMod::kFades - 1)]); });
		add(MP_NOTE, 0, 7, "Start", [](int v) { return std::string(ph[math::clamp(v, 0, 4)]); });
	}
	else if (s == MSRC_PENV) {
		add(MP_PITCH, 0, 0, "Amount", [](int v) { return string::f("%+d semitones", v); });
		add(MP_PITCH, 0, 1, "Decay", [](int v) { return std::string(ModSources::kPenvDecayNames[math::clamp(v, 0, 11)]); });
	}
	else if (s >= MSRC_MAC1 && s < MSRC_PENV)
		add(MP_MACRO, 0, s - MSRC_MAC1, "Value", [](int v) { return string::f("%d %%", v); });
	else if (s >= MSRC_AMP1 && s < MSRC_MAC1) {
		const int n = s - MSRC_AMP1;
		add(MP_AMP, n, 2, "Attack", [](int v) { return std::string(AmpFollow::kAttackNames[math::clamp(v, 0, AmpFollow::kAttacks - 1)]); });
		add(MP_AMP, n, 3, "Release", [](int v) { return std::string(AmpFollow::kReleaseNames[math::clamp(v, 0, AmpFollow::kReleases - 1)]); });
		add(MP_AMP, n, 4, "Gain", [](int v) { return string::f("%+d dB", v); });
		static const char* const bands[] = {"All", "Lows", "Mids", "Highs"};
		add(MP_AMP, n, 6, "Band", [](int v) { return std::string(bands[math::clamp(v, 0, 3)]); });
	}
	return v;
}

// -------------------------------------------------------------------- the page

struct LocalSource { int s; const char* name; int note; };
static const LocalSource localSources[] = {
	{core::MSRC_LFO, "LFO 1", core::MSRC_NLFO}, {core::MSRC_LFO2, "LFO 2", -1}, {core::MSRC_LFO3, "LFO 3", -1},
	{core::MSRC_ENV, "ENVELOPE", core::MSRC_NENV}, {core::MSRC_VEL, "VELOCITY", core::MSRC_NVEL},
	{core::MSRC_NOTE, "NOTE", core::MSRC_NKEY}, {core::MSRC_RNDNOTE, "RANDOM", core::MSRC_NRND},
	{core::MSRC_PRESS, "PRESSURE", core::MSRC_NPRESS}
};
static int alternateSource(const Dev& d, int s) {
	if (d.mod->noteOf) for (const auto& p : localSources) {
		if (p.s == s) return p.note;
		if (p.note == s) return p.s;
	}
	return -1;
}
static void swapNote(const Dev& d, int target, int s, int next) {
	const auto* r = routeOf(d, target, s);
	if (!r || next < 0 || !d.t->valid(target)) return;
	if (!fits(d, target, next)) return H().notice("This setting cannot move note by note", true);
	if (routeOf(d, target, next)) return H().notice("Both versions are already linked", true);
	ask(d, target, next, r->amount, r->curve, r->off, false, s);
}

struct Links : widget::OpaqueWidget, appcore::Spots {
	struct Zone {
		Rect r;
		std::string word;  // what is written there
		std::string tip;   // what it does, said while the mouse rests on it
		Fn click, menu;
		std::function<void(float, bool)> drag;  // pixels to the right, the same drag goes on
		Fn twice;
	};
	struct Scroll { float off = 0.f, max = 0.f; Rect r; };
	std::vector<Zone> zones;
	std::map<int, Scroll> scrolls;
	Zone held;
	bool holding = false, going = false;
	Vec mouse{-1, -1};
	double pressAt = 0.0;
	Vec pressPos;
	Rect clip;
	NVGcontext* vg = nullptr;

	int tab = 0;
	int64_t machine = -1;  // >= 0 only for the view inside a machine
	Src published;
	double publishAt = 0.0;
	bool isPanel = false, inspect = false;
	int column = 1;  // when the help takes the room of two columns
	bool narrow() const { return embedded() && box.size.x < 850.f; }
	bool embedded() const { return machine >= 0; }
	Field* search;
	std::string asked;
	Src src;                         // the source chosen
	int64_t from = -1, to = -1;      // the machines looked at (from: -1 = the rack)
	bool followed = false;
	std::string elem;                // the element of `to`
	int tabNo = -1;                  // its tab
	int view = 0;                    // all, inside, between, of the source
	int64_t onlyDev = -1;
	int only = -1;                   // the links of one setting

	Links() {
		search = put(this, new Field, 0, 0, 200, 28);
		search->placeholder = "Find a setting (cutoff…)";
	}

	/// What is written, the leftmost column first; "to FILTER": in the column of where it goes.
	bool spot(const char* word, Rect& out) override {
		for (const Zone& z : zones) if (!z.word.empty() && z.r.size.y > 8.f && same(word, z.word.c_str())) return place(this, z.r, out);
		return false;
	}

	// --- the zones
	std::string side;  // before the words of the column being drawn
	bool over(Rect r) const { return r.contains(mouse) && clip.contains(mouse) && !holding; }
	Zone& zone(Rect r, Fn f) {
		Zone z;
		z.r = r.intersect(clip), z.click = std::move(f);
		if (r.pos.y > clip.pos.y + clip.size.y || r.pos.y + r.size.y < clip.pos.y) z.r = Rect(Vec(-9, -9), Vec());
		zones.push_back(std::move(z));
		return zones.back();
	}
	bool seen(float y, float h) const { return y < clip.pos.y + clip.size.y && y + h > clip.pos.y; }
	Zone& btn(Rect r, const std::string& s, bool lit, Fn f, NVGcolor tint = hex(kAccent), float size = 13.f, bool ok = true) {
		kit::box(vg, r, lit ? tint : hex(over(r) && ok ? kHover : kRaised), 5.f);
		text(vg, r.getCenter().x, r.getCenter().y + 0.5f, s, size, lit ? hex(kGround) : hex(ok ? kText : kFaint), NVG_ALIGN_CENTER, lit, r.size.x - 8.f);
		Zone& z = zone(r, ok ? std::move(f) : Fn());
		return z.word = side + s, z;
	}
	/// Labels one after the other, on as many rows as it takes. The height.
	struct Chip { std::string s; bool lit; NVGcolor tint; Fn f; std::string tip; };
	/// The height chips() takes in `w`.
	float chipsTall(float w, const std::vector<Chip>& v, float h = 24.f, float size = 13.f) {
		float cx = 0.f, tall = h;
		for (const Chip& c : v) {
			const float cw = std::min(w, textW(vg, c.s, size, true) + 18.f);
			if (cx > 0.f && cx + cw > w) cx = 0.f, tall += h + 4.f;
			cx += cw + 4.f;
		}
		return v.empty() ? 0.f : tall;
	}
	float chips(float x, float y, float w, const std::vector<Chip>& v, float h = 24.f, float size = 13.f) {
		float cx = x, cy = y;
		for (const Chip& c : v) {
			const float cw = std::min(w, textW(vg, c.s, size, true) + 18.f);
			if (cx > x && cx + cw > x + w) cx = x, cy += h + 4.f;
			const Rect r(Vec(cx, cy), Vec(cw, h));
			kit::box(vg, r, c.lit ? c.tint : hex(over(r) ? kHover : kRaised), 5.f);
			text(vg, r.getCenter().x, r.getCenter().y + 0.5f, c.s, size, c.lit ? hex(kGround) : c.tint, NVG_ALIGN_CENTER, c.lit, cw - 6.f);
			Zone& z = zone(r, c.f);
			z.word = side + c.s, z.tip = c.tip;
			cx += cw + 4.f;
		}
		return v.empty() ? 0.f : cy + h - y;
	}
	/// In a machine the selectors each get one row, even with all 22 machines present.
	float selector(float x, float y, float w, const std::vector<Chip>& v, float h = 24.f, float size = 13.f) {
		if (!embedded() || v.empty()) return chips(x, y, w, v, h, size);
		int at = 0, n = int(v.size());
		for (int i = 0; i < n; i++) if (v[i].lit) at = i;
		const int count = std::min(n, std::max(1, int((w - 54) / 80)));
		const int first = math::clamp(at - count / 2, 0, n - count);
		if (n > 1) {
			btn(Rect(Vec(x, y), Vec(24, h)), "‹", false, v[(at + n - 1) % n].f);
			btn(Rect(Vec(x + w - 24, y), Vec(24, h)), "›", false, v[(at + 1) % n].f).word = side + "next";
			x += 27, w -= 54;
		}
		const float cw = w / count;
		for (int i = 0; i < count; i++) {
			const auto& q = v[first + i];
			btn(Rect(Vec(x + i * cw, y), Vec(cw - 3, h)), q.s, q.lit, q.f, q.tint, size).tip = q.s;
		}
		return h;
	}
	/// A dose: dragged, a double click = `home`.
	void dose(Rect r, float v, bool centred, NVGcolor c, const std::string& say, std::function<void(float, bool)> f, float home) {
		kit::box(vg, r, hex(kGround), 4.f);
		const float mid = r.pos.x + r.size.x / 2.f, w = centred ? r.size.x / 2.f - 2.f : r.size.x - 4.f, len = std::fabs(math::clamp(v, -1.f, 1.f)) * w;
		kit::box(vg, Rect(Vec(centred ? (v < 0.f ? mid - len : mid) : r.pos.x + 2.f, r.pos.y + 2.f), Vec(len, r.size.y - 4.f)), alpha(c, 0.75f), 3.f);
		if (centred) kit::box(vg, Rect(Vec(mid - 0.5f, r.pos.y), Vec(1, r.size.y)), hex(kLine), 0.f);
		text(vg, mid, r.getCenter().y + 0.5f, say, 12.f, hex(kText), NVG_ALIGN_CENTER, false, r.size.x - 4.f);
		auto at = std::make_shared<float>(v);
		const float lo = centred ? -1.f : 0.f;
		Zone& z = zone(r, nullptr);
		z.drag = [=](float dx, bool going) {
			*at = math::clamp(*at + dx / w * ((APP->window->getMods() & GLFW_MOD_SHIFT) ? 0.2f : 1.f), lo, 1.f);
			f(*at, going);
		};
		z.twice = [=] { f(home, false); };
	}
	/// A choice among a few: a click = the list.
	void pick(Rect r, const std::string& s, int n, int now, std::function<std::string(int)> name, std::function<void(int)> f, bool lit = false) {
		kit::box(vg, r, lit ? hex(kAccent) : hex(over(r) ? kHover : kRaised), 5.f);
		text(vg, r.pos.x + 8.f, r.getCenter().y + 0.5f, s, 12.5f, lit ? hex(kGround) : hex(kText), NVG_ALIGN_LEFT, lit, r.size.x - 24.f);
		const float x = r.pos.x + r.size.x - 10.f, y = r.getCenter().y;
		nvgBeginPath(vg), nvgMoveTo(vg, x - 4.f, y - 2.f), nvgLineTo(vg, x + 4.f, y - 2.f), nvgLineTo(vg, x, y + 3.f), nvgClosePath(vg);
		nvgFillColor(vg, lit ? hex(kGround) : hex(kDim)), nvgFill(vg);
		zone(r, [=] {
			ui::Menu* m = createMenu();
			for (int k = 0; k < n; k++) {
				const std::string t = name(k);
				if (!t.empty()) m->addChild(createMenuItem(t, CHECKMARK(k == now), [=] { f(k); }));
			}
		});
	}
	/// A column that scrolls: begin gives the y of its top, end its height.
	float begin(int id, Rect r) {
		Scroll& s = scrolls[id];
		s.r = r, clip = r;
		nvgSave(vg);
		nvgIntersectScissor(vg, r.pos.x, r.pos.y, r.size.x, r.size.y);
		return r.pos.y - s.off;
	}
	void end(int id, float h) {
		Scroll& s = scrolls[id];
		s.max = std::max(0.f, h - s.r.size.y), s.off = math::clamp(s.off, 0.f, s.max);
		if (s.max > 0.f) {
			const float len = s.r.size.y * s.r.size.y / h;
			kit::box(vg, Rect(Vec(s.r.pos.x + s.r.size.x - 4.f, s.r.pos.y + (s.r.size.y - len) * s.off / s.max), Vec(3.f, len)), hex(kLine), 1.5f);
		}
		nvgRestore(vg);
		clip = box.zeroPos();
	}

	// --- the mouse
	void onHover(const HoverEvent& e) override { mouse = e.pos, OpaqueWidget::onHover(e); }
	void onLeave(const LeaveEvent&) override { mouse = Vec(-1, -1), hush(); }
	// what a chip does, said while the mouse rests on it
	ui::Tooltip* said = nullptr;
	std::string over_;
	double overAt = 0.0;
	~Links() override { hush(); }
	void hush() {
		if (!said) return;
		if (said->parent) said->parent->removeChild(said);
		delete said;
		said = nullptr;
	}
	void tell() {
		std::string t;
		if (!holding) for (const Zone& z : zones) if (!z.tip.empty() && z.r.contains(mouse)) t = z.tip;
		const double now = system::getTime();
		if (t != over_) over_ = t, overAt = now, hush();
		if (!t.empty() && !said && now > overAt + 0.35) APP->scene->addChild(said = new ui::Tooltip), said->text = t;
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!kit::mine(this, e) || e.action != GLFW_PRESS) return;
		hush(), overAt = 1e18;  // pressed: it has been understood
		APP->event->setSelectedWidget(nullptr);
		for (int k = int(zones.size()) - 1; k >= 0; k--) {
			if (!zones[k].r.contains(e.pos)) continue;
			held = zones[k];
			if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
				if (held.menu) held.menu();
				return;
			}
			if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
			const double now = system::getTime();
			const bool twice = held.twice && now - pressAt < 0.3 && e.pos.minus(pressPos).norm() < 6.f;
			pressAt = now, pressPos = e.pos;
			if (twice) return held.twice();
			if (held.drag) holding = true, going = false;
			else if (held.click) Fn(held.click)();
			return;
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!holding || e.button != GLFW_MOUSE_BUTTON_LEFT || e.mouseDelta.x == 0.f) return;
		held.drag(e.mouseDelta.x, going), going = true;
	}
	void onDragEnd(const DragEndEvent&) override {
		if (holding && !going && held.click) Fn(held.click)();  // a click on what can be dragged too
		holding = false;
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		for (auto& s : scrolls)
			if ((!embedded() || (tab == 0 ? s.first < 3 : s.first == tab + 2)) && s.second.r.contains(e.pos)) s.second.off = math::clamp(s.second.off - e.scrollDelta.y, 0.f, s.second.max);
		e.consume(this);
	}

	// --- the little curves of the sources
	struct Trace { float v[64] = {}; int at = 0; };
	std::map<std::pair<int64_t, int>, Trace> traces;
	void curve(const Src& k, Rect r) {
		Trace& t = traces[{k.dev, k.s}];
		t.v[t.at = (t.at + 1) & 63] = math::clamp(srcNow(k), -1.f, 1.f);
		kit::box(vg, r, hex(kGround), 3.f);
		nvgBeginPath(vg);
		for (int n = 0; n < 64; n++) {
			const float x = r.pos.x + 1.f + n * (r.size.x - 2.f) / 63.f, y = r.getCenter().y - t.v[(t.at + 1 + n) & 63] * (r.size.y / 2.f - 2.f);
			n ? nvgLineTo(vg, x, y) : nvgMoveTo(vg, x, y);
		}
		nvgStrokeWidth(vg, 1.4f), nvgStrokeColor(vg, srcColor(k)), nvgStroke(vg);
	}

	// --- MODULATION
	std::vector<Link> all() const {
		std::vector<Link> v;
		for (const Dev& d : devs) {
			for (const auto& r : d.routes) {
				if (r.target < 0 || r.amount == 0.f) continue;
				Link l;
				l.src = srcOf(d, r.source), l.dev = d.id, l.target = r.target, l.source = r.source;
				l.amount = r.amount, l.curve = r.curve, l.off = r.off;
				v.push_back(l);
			}
			for (int j = 0; j < core::kModIns; j++) {
				const int target = d.mod->shownTarget[j].load();
				if (!d.t->valid(target) || !(d.mod->shownWired[j].load() || (d.mod->feed && d.mod->feed->feeder()))) continue;
				Link l;
				l.kind = Link::JACK, l.src = {d.id, kJack + j}, l.dev = d.id, l.target = target, l.index = j;
				l.amount = d.mod->shownAmount[j].load();
				v.push_back(l);
			}
			for (int n = 0, c = d.inst->modLinkCount(); n < c; n++) {
				char a[16] = {}, b[16] = {};
				Link l;
				if (!d.inst->modLinkText(n, a, b, l.amount)) continue;
				l.kind = Link::OWN, l.src = {d.id, -1}, l.dev = d.id, l.index = n, l.from = a, l.to = b, l.at = "ONDE engine";
				v.push_back(l);
			}
		}
		for (int n = 0; coreM() && n < appcore::kMacros; n++)
			for (const auto& t : appcore::macro(coreM(), n).targets) {
				Link l;
				l.kind = Link::MACRO, l.src = {-1, core::MSRC_MACRO1 + n}, l.dev = t.module, l.index = t.index, l.amount = t.depth, l.to = t.name, l.at = "rack macro";
				v.push_back(l);
			}
		return v;
	}
	bool wanted(const Link& l) const {
		if (only >= 0) return l.dev == onlyDev && l.target == only;
		const bool inside = l.src.dev == l.dev;
		if ((view == 1 && !inside) || (view == 2 && inside) || (view == 3 && !(l.src == src))) return false;
		if (asked.empty()) return true;
		const Dev* d = dev(l.dev);
		const std::string s = fold((d ? d->name + " " + (l.target >= 0 ? label(*d, l.target) + " " + where(*d, l.target) : l.to) : l.to) + " " + srcName(l.src));
		return holds(s, asked);
	}
	void linkRow(const Link& l, Rect r) {
		const Dev* d = dev(l.dev);
		const Dev* o = l.src.dev >= 0 ? dev(l.src.dev) : nullptr;
		const NVGcolor c = l.kind == Link::OWN ? hex(kDim) : srcColor(l.src);
		const float f = l.off ? 0.4f : 1.f, x = r.pos.x, y = r.pos.y, w = r.size.x;
		const bool controls = embedded() && l.kind == Link::ROUTE;
		const float right = controls ? 0.f : 108.f + 62.f, half = (w - right - 34.f) / 2.f;
		kit::box(vg, r, hex(over(r) ? kHover : kRaised), 6.f);
		const Src k = l.src;
		const int64_t id = l.dev;
		const int target = l.target;
		zone(r, [=] {
			if (k) src = k, from = k.dev;
			if (const Dev* q = dev(id)) goTo(*q, target);
		});
		dot(vg, Vec(x + 12, y + 14), 4.5f, alpha(c, f));
		text(vg, x + 22, y + 14, l.kind == Link::OWN ? l.from : k.dev == -3 ? core::kModSourceNamesEvery[k.s] : srcName(k), 13.5f, alpha(hex(kText), f), NVG_ALIGN_LEFT, true, half - 14.f);
		text(vg, x + 22, y + 29, k.dev == -1 ? "RACK" : o ? o->name : "machine missing", 11.5f, o ? alpha(o->color, f) : hex(kDim), NVG_ALIGN_LEFT, false, half - 14.f);
		const float ax = x + half + 14.f, ay = y + 20.f;
		nvgBeginPath(vg), nvgMoveTo(vg, ax - 6, ay), nvgLineTo(vg, ax + 6, ay), nvgMoveTo(vg, ax + 2, ay - 4), nvgLineTo(vg, ax + 6, ay), nvgLineTo(vg, ax + 2, ay + 4);
		nvgStrokeWidth(vg, 1.5f), nvgStrokeColor(vg, alpha(c, f)), nvgStroke(vg);
		const float tx = x + half + 28.f;
		text(vg, tx, y + 14, d && target >= 0 ? label(*d, target) : l.to, 13.5f, alpha(hex(kText), f), NVG_ALIGN_LEFT, true, half - 2.f);
		text(vg, tx, y + 29, (d ? d->name : std::string("machine missing")) + " · " + (d && l.kind == Link::ROUTE && !fits(*d, target, l.source) ? std::string("no effect on this engine") : d && target >= 0 ? where(*d, target) : l.at), 11.5f, d ? alpha(d->color, f) : hex(kDim), NVG_ALIGN_LEFT, false, half - 2.f);
		if (controls) {
			const int s = l.source, next = d ? alternateSource(*d, s) : -1;
			const bool off = l.off, note = core::noteSource(s);
			const float a = l.amount, by = y + 40.f, bw = (w - 16.f) / 9.f;
			auto cell = [=](int n, int count) { return Rect(Vec(x + 8 + n * bw, by), Vec(count * bw - 3, 23)); };
			dose(cell(0, 3), a, true, c, string::f("%+.0f %%", a * 100.f), [=](float v, bool g) {
				if (const Dev* q = dev(id)) ask(*q, target, s, kept(v), -1, off, g);
			}, 0.5f);
			btn(cell(3, 1), "±", false, [=] { if (const Dev* q = dev(id)) ask(*q, target, s, -a, -1, off); }).tip = "Reverse direction";
			btn(cell(4, 1), off ? "OFF" : "ON", !off, [=] { if (const Dev* q = dev(id)) ask(*q, target, s, a, -1, !off); });
			btn(cell(5, 2), "Per note", note, [=] {
				if (const Dev* q = dev(id)) {
					swapNote(*q, target, s, next);
					if (src == k && !routeOf(*q, target, next)) src = srcOf(*q, next);
				}
			},
			    hex(kAccent), 12.f, next >= 0 && fits(*d, target, next)).tip = "Move each note separately where the instrument allows it";
			const int bend = (l.curve + 1) % core::kRouteCurves;
			btn(cell(7, 1), core::kRouteCurveNames[math::clamp(l.curve, 0, core::kRouteCurves - 1)], l.curve != 0, [=] { if (const Dev* q = dev(id)) ask(*q, target, s, a, bend, off); }).tip = "Change the response curve";
			btn(cell(8, 1), "×", false, [=] { if (const Dev* q = dev(id)) ask(*q, target, s, 0.f); }).tip = "Remove this link";
			return;
		}
		const float bx = x + w - right;
		const Rect amt(Vec(bx, y + 9), Vec(104, 22));
		const std::string say = string::f("%+.0f %%", l.amount * 100.f);
		auto rec = [&](float q, Fn fn, bool cross) {
			const Rect b(Vec(q, y + 10), Vec(20, 20));
			if (over(b)) kit::box(vg, b, hex(kPanel), 4.f);
			const Vec p = b.getCenter();
			nvgBeginPath(vg);
			if (cross) nvgMoveTo(vg, p.x - 4, p.y - 4), nvgLineTo(vg, p.x + 4, p.y + 4), nvgMoveTo(vg, p.x + 4, p.y - 4), nvgLineTo(vg, p.x - 4, p.y + 4);
			else nvgCircle(vg, p.x, p.y, 4.5f);
			nvgStrokeWidth(vg, 1.6f), nvgStrokeColor(vg, cross ? hex(over(b) ? kRed : kDim) : l.off ? hex(kFaint) : hex(kGreen)), nvgStroke(vg);
			if (!cross && !l.off) dot(vg, p, 2.5f, hex(kGreen));
			zone(b, std::move(fn));
		};
		if (l.kind == Link::ROUTE) {
			const int s = l.source;
			const bool off = l.off;
			dose(amt, l.amount, true, c, say, [=](float v, bool g) { if (const Dev* q = dev(id)) ask(*q, target, s, kept(v), -1, off, g); }, 0.5f);
			// the bend: straight, slow then fast, fast then slow
			const Rect b(Vec(bx + 107, y + 10), Vec(20, 20));
			if (over(b)) kit::box(vg, b, hex(kPanel), 4.f);
			nvgBeginPath(vg);
			for (int n = 0; n <= 10; n++) {
				const float u = n / 10.f, px = b.pos.x + 3 + 14 * u, py = b.pos.y + 17 - 14 * core::routeCurved(u, l.curve);
				n ? nvgLineTo(vg, px, py) : nvgMoveTo(vg, px, py);
			}
			nvgStrokeWidth(vg, 1.6f), nvgStrokeColor(vg, hex(l.curve ? kAccent : kDim)), nvgStroke(vg);
			const float a = l.amount;
			const int next = (l.curve + 1) % core::kRouteCurves;
			zone(b, [=] { if (const Dev* q = dev(id)) ask(*q, target, s, a, next, off); });
			rec(bx + 127, [=] { if (const Dev* q = dev(id)) ask(*q, target, s, a, -1, !off); }, false);
			rec(bx + 147, [=] { if (const Dev* q = dev(id)) ask(*q, target, s, 0.f); }, true);
		}
		else if (l.kind == Link::JACK) {
			const int j = l.index, p = d ? jackParam(*d, j) : -1;
			dose(amt, l.amount, true, c, say, [=](float v, bool) { if (const Dev* q = dev(id)) if (p >= 0) APP->engine->setParamValue(q->inst, p, v); }, 0.5f);
			rec(bx + 147, [=] { if (const Dev* q = dev(id)) q->mod->askSet(j, -1); }, true);
		}
		else if (l.kind == Link::MACRO) {
			const int n = k.s - core::MSRC_MACRO1, t = l.index;
			dose(amt, l.amount, true, c, say, [=](float v, bool) { if (coreM()) appcore::macroDepth(coreM(), n, t, kept(v)); }, 0.5f);
			rec(bx + 147, [=] { if (coreM()) appcore::macroRemove(coreM(), n, t); }, true);
		}
		else {
			const int n = l.index;
			text(vg, amt.getCenter().x, amt.getCenter().y, say, 12.f, hex(kDim), NVG_ALIGN_CENTER);
			rec(bx + 147, [=] { if (const Dev* q = dev(id)) set(*q, core::ModIn::AS_UNLINK, n); }, true);
		}
	}
	void goTo(const Dev& d, int target) {
		if (!followed) from = d.id;
		to = d.id, followed = true;
		if (d.t->valid(target)) elem = d.t->t[target].prefix, tabNo = d.t->t[target].tab;
	}

	/// The settings of the source chosen, under its row. The height.
	float sourceSettings(const Src& k, float x, float y, float w) {
		using namespace core;
		const Dev* d = dev(k.dev);
		const float y0 = y;
		const int s = k.s;
		if (k.dev == -1 && s >= MSRC_MACRO1 && s < MSRC_OTHER1 && coreM()) {
			const int n = s - MSRC_MACRO1;
			const float v = appcore::macro(coreM(), n).value;
			dose(Rect(Vec(x, y), Vec(w, 22)), v, false, srcColor(k), string::f("Value  %.0f %%", v * 100.f), [n, gesture = uint64_t(0)](float q, bool going) mutable {
				if (!going) gesture = appcore::nextMixGesture();
				if (coreM()) appcore::macroValue(coreM(), n, q, gesture);
			}, 0.f);
			return 26.f;
		}
		if (k.dev == -1 && seveOf(s) >= 0) {
			btn(Rect(Vec(x, y), Vec(w, 22)), "Set it in SÈVE", false, [s] { seve(true, seveOf(s)); }, hex(kAccent), 12.f);
			return 26.f;
		}
		if (!d) return 0.f;
		auto cell = [&](int page, int amp, int enc, const char* name, std::function<std::string(int)> say) {
			ModPageCell c;
			if (!modPageCell(*d->mod, page, amp, enc, c) || c.hi <= c.lo) return;
			const int id = kAutoPageBit + page * 64 + amp * 8 + enc;
			const int64_t di = d->id;
			const float now = c.get();
			const bool whole = c.i || c.b;
			const int n = whole ? int(c.hi - c.lo) + 1 : 0;
			const float lo = c.lo, hi = c.hi, lw = 74.f;
			text(vg, x + 2, y + 11, name, 12.f, hex(kDim), NVG_ALIGN_LEFT, false, lw - 4.f);
			const Rect r(Vec(x + lw, y), Vec(w - lw, 21));
			auto put = [=](float v) { if (const Dev* q = dev(di)) set(*q, ModIn::AS_PAGE, id, (v - lo) / (hi - lo)); };
			if (whole && n <= 24) pick(r, say(int(now)), n, int(now - lo), [=](int q) { return say(q + int(lo)); }, [=](int q) { put(lo + q); });
			else {
				const bool centred = lo < 0.f;
				dose(r, centred ? now / hi : (now - lo) / (hi - lo), centred, srcColor(k), say(int(std::lround(centred || whole ? now : now * 100.f))), [=](float v, bool) { put(centred ? v * hi : lo + v * (hi - lo)); }, centred ? 0.f : (c.def - lo) / (hi - lo));
			}
			y += 24.f;
		};
		if (s >= MSRC_AMP1 && s < MSRC_MAC1) {
			const int n = s - MSRC_AMP1, now = d->mod->src.amp[n].from;
			const int64_t di = d->id;
			const int parts = d->mod->src.partCount;
			text(vg, x + 2, y + 11, "Listens to", 12.f, hex(kDim));
			pick(Rect(Vec(x + 74, y), Vec(w - 74, 21)), heard(now, true), kAmpFroms, now, [parts](int f) { return f >= AF_PART1 + parts && f < AF_MACH1 ? std::string() : heard(f); },
			     [=](int f) { if (const Dev* q = dev(di)) set(*q, ModIn::AS_AMPFROM, n << 8 | f); });
			y += 24.f;
		}
		for (const SrcSet& c : setsOf(k)) cell(c.page, c.amp, c.enc, c.name, c.say);
		return y - y0 + (y > y0 ? 4.f : 0.f);
	}
	/// What a follower, a sound stage listens to. "" = not in the rack.
	static std::string heard(int f, bool always = false) {
		using namespace core;
		if (f == AF_OFF) return "Nothing";
		if (f == AF_SELF) return "Itself";
		if (f < AF_MACH1) return string::f("Its part %d", f - AF_PART1 + 1);
		if (f < AF_VOX) {
			const Dev* o = devAt(f - AF_MACH1);
			return o ? o->name : always ? std::string(kRackMachineKeys[f - AF_MACH1]) + " (missing)" : "";
		}
		static const char* const rest[] = {"ORAGE's mic", "Input", "Master", "Return A", "Return B", "Return C", "Return D"};
		return f < kAmpFroms ? rest[f - AF_VOX] : "";
	}
	void sources(Rect r) {
		std::vector<Chip> c = {{"RACK", from == -1, hex(kText), [this] { from = -1; }}};
		for (const Dev& d : devs) c.push_back({d.name, from == d.id, d.color, [this, id = d.id] { from = id; }});
		text(vg, r.pos.x, r.pos.y + 9, embedded() ? "WHERE IT COMES FROM" : "Where it comes from", 13.f, hex(kDim));
		float y = r.pos.y + 22.f;
		if (embedded()) {
			side = "from ";
			for (Chip& chip : c) chip.f = [this, choose = chip.f] {
				choose();
				scrolls[0].off = 0;
				src = {from, from < 0 ? int(core::MSRC_KICK) : from == to ? int(core::MSRC_LFO) : int(core::MSRC_ENV)};
			};
		}
		y += selector(r.pos.x, y, r.size.x, c) + 8.f;
		side.clear();
		const float foot = embedded() ? 32.f : 40.f;
		const Rect l(Vec(r.pos.x, y), Vec(r.size.x, r.pos.y + r.size.y - y - foot));
		float at = begin(0, l);
		const float top = at;
		const std::vector<Link> links = all();
		for (int s : sourcesOf(from == -1 ? nullptr : dev(from))) {
			const Src k{from, s};
			const bool on = k == src;
			if (s == core::MSRC_NENV) {
				if (seen(at, 22.f)) text(vg, l.pos.x + 2, at + 12.f, "PER NOTE", 12.f, hex(kDim), NVG_ALIGN_LEFT, true);
				at += 22.f;
			}
			const Rect q(Vec(l.pos.x, at), Vec(l.size.x - 8.f, 30.f));
			if (seen(at, 30.f)) {
				int n = 0;
				for (const Link& i : links) n += i.src == k;
				kit::box(vg, q, hex(on ? kHover : over(q) ? kHover : kRaised, on ? 1.f : 0.7f), 6.f);
				if (on) frame(vg, q, srcColor(k), 6.f, 1.4f);
				dot(vg, Vec(q.pos.x + 12, q.getCenter().y), 4.5f, srcColor(k));
				text(vg, q.pos.x + 22, q.getCenter().y + 0.5f, srcName(k), 13.5f, hex(kText), NVG_ALIGN_LEFT, on, q.size.x - 116.f);
				if (n) text(vg, q.pos.x + q.size.x - 74, q.getCenter().y + 0.5f, string::f("%d", n), 12.f, hex(kDim), NVG_ALIGN_RIGHT);
				curve(k, Rect(Vec(q.pos.x + q.size.x - 68, q.pos.y + 5), Vec(62, 20)));
				zone(q, [this, k] { src = src == k ? Src() : k; if (view == 3 && !src) view = 0; }).word = srcName(k);
			}
			at += 34.f;
			if (on) at += sourceSettings(k, q.pos.x + 12.f, at, q.size.x - 12.f);
		}
		end(0, at - top);
		if (embedded()) {
			const bool here = to == machine;
			const float bottom = r.pos.y + r.size.y - 27;
			btn(Rect(Vec(r.pos.x, bottom), Vec(84, 26)), "See links", inspect, [this] {
				inspect = !inspect;
				if (!inspect) only = -1;
				else if (narrow()) column = 2;
			}).tip = "Click a setting on the right to see all its links";
			btn(Rect(Vec(r.pos.x + 88, bottom), Vec(r.size.x - 88, 26)), here ? "Link on the knobs" : "Open destination", false, [this] {
				if (const Dev* d = dev(to)) {
					if (src && indexFor(src, *d) >= 0) armed = src;
					select(to);
				}
			}, hex(kAccent), 13.f, !here || (src && dev(to) && indexFor(src, *dev(to)) >= 0));
			return;
		}
		btn(Rect(Vec(r.pos.x, r.pos.y + r.size.y - 32.f), Vec(r.size.x, 30)), src ? "Link on the knobs" : "Choose a source", false, [this] {
			if (!src || src.s >= kJack) return;
			armed = src;
			const Dev* d = dev(to);
			links_(d ? d->id : -1);
		}, hex(kAccent), 13.f, bool(src) && src.s < kJack);
	}
	static void links_(int64_t id) {
		links(false);
		if (id >= 0) select(id);
	}
	void middle(Rect r) {
		std::vector<Link> v = all();
		if (embedded()) std::stable_partition(v.begin(), v.end(), [this](const Link& l) { return l.dev == machine || l.src.dev == machine; });
		text(vg, r.pos.x, r.pos.y + 9, embedded() ? "THIS MACHINE FIRST · ALL LINKS" : "What is linked", 13.f, hex(kDim));
		std::vector<Chip> c;
		const Dev* od = only >= 0 ? dev(onlyDev) : nullptr;
		if (only >= 0 && !od) only = -1;
		if (od) c.push_back({label(*od, only) + " of " + od->name + "   ×", true, hex(kAccent), [this] { only = -1; }});
		else {
			const char* n[] = {"All", "Inside the machine", "Between machines"};
			const char* shortNames[] = {"All", "Inside", "Between"};
			for (int k = 0; k < 3; k++) c.push_back({embedded() ? shortNames[k] : n[k], view == k, hex(kText), [this, k] { view = k; if (embedded()) scrolls[1].off = 0; }});
			if (src) c.push_back({embedded() ? "Source" : srcName(src), view == 3, srcColor(src), [this] { view = view == 3 ? 0 : 3; if (embedded()) scrolls[1].off = 0; }});
		}
		float y = r.pos.y + 22.f;
		y += chips(r.pos.x, y, r.size.x, c) + 8.f;
		const Rect l(Vec(r.pos.x, y), Vec(r.size.x, r.pos.y + r.size.y - y));
		float at = begin(1, l);
		const float top = at;
		int n = 0;
		for (const Link& k : v) {
			if (!wanted(k)) continue;
			n++;
			const float h = embedded() && k.kind == Link::ROUTE ? 68.f : 40.f;
			if (seen(at, h)) linkRow(k, Rect(Vec(l.pos.x, at), Vec(l.size.x - 8.f, h)));
			at += h + 4.f;
		}
		if (!n) {
			const char* s[] = {v.empty() ? "Nothing is linked yet." : "No link here.", "Choose a source on the left, then click the setting", "it should move, on the right."};
			for (int k = 0; k < 3; k++) text(vg, l.getCenter().x, l.pos.y + 50.f + 20.f * k, s[k], 14.f, hex(k ? kDim : kText), NVG_ALIGN_CENTER, !k, l.size.x);
		}
		end(1, at - top);
	}
	struct Hit { int64_t dev; int target; };
	std::vector<Hit> hits;
	std::string hitsKey;
	void targets(Rect r) {
		text(vg, r.pos.x, r.pos.y + 9, embedded() ? (asked.empty() ? "WHERE IT GOES" : "RESULTS") : asked.empty() ? "Where it goes" : "Found in every machine", 13.f, hex(kDim));
		float y = r.pos.y + (embedded() ? 32.f : 22.f);
		const Dev* d = dev(to);
		if (asked.empty()) {
			std::vector<Chip> c;
			for (const Dev& q : devs) c.push_back({q.name, to == q.id, q.color, [this, id = q.id] { to = id, tabNo = -1, elem.clear(); }});
			y += selector(r.pos.x, y, r.size.x, c) + 6.f;
			if (d) {
				std::vector<std::string> es;
				std::vector<int> tabs;
				for (int i = 0; i < d->t->count; i++)
					if (std::find(es.begin(), es.end(), d->t->t[i].prefix) == es.end()) es.push_back(d->t->t[i].prefix);
				if (std::find(es.begin(), es.end(), elem) == es.end()) elem = es.empty() ? "" : es.front();
				for (int i = 0; i < d->t->count; i++)
					if (elem == d->t->t[i].prefix && std::find(tabs.begin(), tabs.end(), d->t->t[i].tab) == tabs.end()) tabs.push_back(d->t->t[i].tab);
				if (!tabs.empty() && std::find(tabs.begin(), tabs.end(), tabNo) == tabs.end()) tabNo = tabs.front();
				c.clear();
				if (es.size() > 1)
					for (const std::string& e : es) c.push_back({e.empty() ? "Machine" : e == "*" ? "Chosen" : e, elem == e, hex(kText), [this, e] { elem = e; }});
				if (!c.empty()) y += selector(r.pos.x, y, r.size.x, c, 21.f, 12.f) + 6.f;
				c.clear();
				for (int t : tabs) {
					char n[16];
					d->t->tabName(t, n, sizeof(n));
					c.push_back({n, tabNo == t, hex(kDim), [this, t] { tabNo = t; }});
				}
				y += selector(r.pos.x, y, r.size.x, c, 21.f, 12.f) + 8.f;
			}
		}
		const std::string key = asked.empty() ? string::f("%lld/%s/%d/%d", (long long) to, elem.c_str(), tabNo, d ? d->t->count : 0) : asked + string::f("/%d", int(devs.size()));
		if (key != hitsKey) {
			hitsKey = key, hits.clear(), scrolls[2].off = 0.f;
			for (const Dev& q : devs) {
				if (asked.empty() && q.id != to) continue;
				for (int i = 0; i < q.t->count && hits.size() < 400; i++)
					if (asked.empty() ? elem == q.t->t[i].prefix && tabNo == q.t->t[i].tab
					                  : holds(fold(q.name + " " + where(q, i) + " " + label(q, i)), asked))
						hits.push_back({q.id, i});
			}
		}
		const Rect l(Vec(r.pos.x, y), Vec(r.size.x, r.pos.y + r.size.y - y));
		const float top = begin(2, l);
		const int cols = asked.empty() && l.size.x > 250.f ? 2 : 1;
		const float w = (l.size.x - 8.f - (cols - 1) * 4.f) / cols, h = asked.empty() ? 28.f : 34.f;
		for (int n = 0; n < int(hits.size()); n++) {
			const Rect q(Vec(l.pos.x + (n % cols) * (w + 4.f), top + (n / cols) * (h + 4.f)), Vec(w, h));
			if (seen(q.pos.y, h)) targetCell(hits[n], q);
		}
		if (hits.empty() && !asked.empty()) text(vg, l.getCenter().x, l.pos.y + 40.f, "No setting has this name", 14.f, hex(kDim), NVG_ALIGN_CENTER);
		end(2, ((hits.size() + cols - 1) / cols) * (h + 4.f));
	}
	void targetCell(const Hit& hit, Rect r) {
		const Dev* d = dev(hit.dev);
		if (!d || !d->t->valid(hit.target)) return;
		const int s = src ? indexFor(src, *d) : -1, t = hit.target;
		const int64_t id = d->id;
		const bool jack = src.s >= kJack && src.dev == id;
		const core::ModRoute* now = s >= 0 ? routeOf(*d, t, s) : nullptr;
		const bool can = jack || (s >= 0 && (now || fits(*d, t, s)));
		kit::box(vg, r, hex(over(r) ? kHover : kRaised), 5.f);
		const Rect in(Vec(r.pos.x + 1, r.pos.y + 1), r.size.minus(Vec(2, 2)));
		if (now) {  // the dose, behind the name
			const float len = std::fabs(now->amount) * in.size.x / 2.f, mid = in.getCenter().x;
			kit::box(vg, Rect(Vec(now->amount < 0.f ? mid - len : mid, in.pos.y), Vec(len, in.size.y)), alpha(srcColor(src), 0.35f), 4.f);
			frame(vg, r, srcColor(src), 5.f, 1.3f);
		}
		if (only == t && onlyDev == id) frame(vg, r, hex(kText), 5.f, 1.3f);
		float dx = r.pos.x + r.size.x - 9.f;
		for (const auto& q : d->routes)
			if (q.target == t && q.amount != 0.f && dx > r.pos.x + r.size.x * 0.6f) dot(vg, Vec(dx, r.pos.y + 9.f), 3.5f, alpha(srcColor(srcOf(*d, q.source)), q.off ? 0.35f : 1.f)), dx -= 9.f;
		const bool wide = !asked.empty();
		text(vg, r.pos.x + 9, wide ? r.pos.y + 12 : r.getCenter().y + 0.5f, label(*d, t), 13.f, hex(can || !src ? kText : kFaint), NVG_ALIGN_LEFT, bool(now), dx - r.pos.x - 10.f);
		if (wide) text(vg, r.pos.x + 9, r.pos.y + 25, d->name + " · " + where(*d, t), 11.f, d->color, NVG_ALIGN_LEFT, false, r.size.x - 20.f);
		if (now) text(vg, r.pos.x + r.size.x - 7, r.pos.y + r.size.y - 8, string::f("%+.0f", now->amount * 100.f), 11.f, hex(kText), NVG_ALIGN_RIGHT);
		const Src k = src;
		Zone& z = zone(r, [=] {
			const Dev* q = dev(id);
			if (!q) return;
			if (inspect) {
				only = t, onlyDev = id, scrolls[1].off = 0, inspect = false, column = 1;
				return;
			}
			if (!k) return H().notice("First choose a source, on the left", true);
			if (s >= 0 && routeOf(*q, t, s)) {
				only = t, onlyDev = id;
				if (embedded()) scrolls[1].off = 0;
			}
			else connect(k, *q, t, 0.5f);
		});
		z.word = side + label(*d, t);
		if (s >= 0 && can && !inspect) {
			auto at = std::make_shared<float>(now ? now->amount : 0.f);
			const float half = r.size.x / 2.f;
			const bool off = embedded() && now && now->off;
			z.drag = [=](float px, bool g) {
				const Dev* q = dev(id);
				if (!q || (!g && !routeOf(*q, t, s) && routesOf(*q) >= core::kModRoutes)) return;
				*at = math::clamp(*at + px / half, -1.f, 1.f);
				ask(*q, t, s, kept(*at), -1, off, g);
			};
		}
		z.menu = [=] {
			const Dev* q = dev(id);
			if (!q) return;
			ui::Menu* m = createMenu();
			m->addChild(createMenuLabel(q->name + " · " + label(*q, t)));
			for (const auto& ro : q->routes)
				if (ro.target == t && ro.amount != 0.f)
					m->addChild(createMenuItem("Cut the link with " + srcName(srcOf(*q, ro.source)), "", [=, so = int(ro.source)] { if (const Dev* p = dev(id)) ask(*p, t, so, 0.f); }));
			m->addChild(createMenuItem("See its links", "", [=] { only = t, onlyDev = id; }));
			m->addChild(createMenuItem("Open the machine", "", [=] { links_(id); }));
		};
	}

	// --- NOTES
	/// `d` plays the notes of the machine at place `from`, or its own (-1): the others give it theirs no more.
	static void playsOf(const Dev& d, int from) {
		std::vector<int64_t> writers;
		const Dev* given = nullptr;  // that one writes them there already (CHANT: PLAYS)
		for (const Dev& o : devs) {
			if (o.id == d.id || !o.inst->notesTo(d.id)) continue;
			if (from >= 0 && o.place == from) given = &o;
			else writers.push_back(o.id);
		}
		const int want = given ? -1 : from;
		// Check the whole requested chain before changing either end (including PLAYS).
		if (from >= 0) {
			// CHANT can write directly (PLAYS), with no followFrom at the other end.
			uint8_t seen[core::kRackMachines] = {};
			auto loops = [&](auto&& self, int at) -> bool {
				if (at < 0 || at >= core::kRackMachines) return false;
				if (at == d.place) return true;
				if (seen[at]) return seen[at] == 1;
				const Dev* src = devAt(at);
				if (!src) return false;
				seen[at] = 1;
				if (self(self, src->mod->requestedFrom())) return true;
				for (const Dev& o : devs)
					if (o.id != src->id && o.inst->notesTo(src->id) && self(self, o.place)) return true;
				seen[at] = 2;
				return false;
			};
			if (loops(loops, from))
				return H().notice("Refused: the notes would loop", true);
			const int64_t owner = (given && d.inst->namedVoices() > 1 ? d.inst->melodyLink : d.inst->noteLink).ownerId();
			if (owner >= 0 && H().find(owner) && !(given && given->id == owner)
			    && std::find(writers.begin(), writers.end(), owner) == writers.end())
				return H().notice("Refused: another machine already gives it notes", true);
		}
		if (d.mod->appFromPending.load(std::memory_order_acquire) != -2)
			return H().notice("Still changing notes. Try again.", true);
		const bool follow = d.mod->followFrom != want;
		if (!follow && writers.empty()) return;
		undoLook();
		if (follow) {
			d.mod->appFromPending.store(want, std::memory_order_release);
			if (!d.mod->appSets.push({core::ModIn::AS_FROM, want, 0.f})) {
				d.mod->appFromPending.store(-2, std::memory_order_release);
				return H().notice("Could not change notes", true);
			}
		}
		for (int64_t id : writers) dev(id)->inst->askNotesTo(d.id, false);
		undoNotes(d.id, follow, writers);
	}
	void notes(Rect r) {
		text(vg, r.pos.x, r.pos.y + 9, "A machine can play another one's notes, live: it keeps its own sound and effects.", 13.f, hex(kDim), NVG_ALIGN_LEFT, false, r.size.x);
		const Rect l(Vec(r.pos.x, r.pos.y + 28), r.size.minus(Vec(0, 28)));
		float y = begin(3, l);
		const float top = y;
		static const char* const givers[] = {"Racine", "Spore", "Canopee", "Pollen", "Source", "Chant", "Rosee"};
		std::vector<const Dev*> give;
		for (const Dev& d : devs)
			for (const char* g : givers)
				if (d.inst->model->slug == g && d.place >= 0 && devAt(d.place) == &d) give.push_back(&d);
		for (int pass = embedded() ? 0 : 1; pass < 2; pass++) for (const Dev& d : devs) {
			if (embedded() && (d.id == machine) != (pass == 0)) continue;
			const float w = l.size.x - 8.f, left = l.pos.x + 130.f, right = l.pos.x + w - 10.f, from = left + 38.f;
			const int now = d.mod->followFrom;
			const int64_t id = d.id;
			const Dev* writer = nullptr;  // the machine that writes its notes there (CHANT: PLAYS), and which ones
			const char* gets = "";
			for (const Dev& o : devs) if (!writer && o.id != id && o.inst->notesTo(id, &gets)) writer = &o;
			const Item* driver = nullptr;  // a guest: CHORDS...
			for (const core::NoteLink* k : {&d.inst->noteLink, &d.inst->melodyLink})
				if (const Item* i = H().find(k->ownerId())) if (!writer || i->id != writer->id) driver = i;
			const bool can = d.mod->followVoices > 0, follows = can && now >= 0;

			// "POLLEN plays: its own notes / the notes of RACINE / the notes of CHANT", the one that is true lit
			std::vector<Chip> c;
			if (can || writer) {
				c.push_back({"its own notes", now < 0 && !writer, hex(kText), [id] { if (const Dev* q = dev(id)) playsOf(*q, -1); }, d.name + " plays its own notes: its steps, its pads, the keyboard"});
				bool there = now < 0;
				for (const Dev* g : give) {
					const bool lit = now == g->place || (writer && writer->id == g->id);
					if (g->id == id || g->place == d.place || (!can && !lit)) continue;
					there |= g->place == now;
					c.push_back({"the notes of " + g->name, lit, g->color, [id, p = g->place] { if (const Dev* q = dev(id)) playsOf(*q, p); }, d.name + " plays the notes of " + g->name + ", with its own sound"});
				}
				if (!there) c.push_back({std::string("the notes of ") + core::kRackMachineKeys[math::clamp(now, 0, core::kRackMachines - 1)] + " (missing)", true, hex(kFaint), [] {}, "That machine is not in this session: " + d.name + " waits for it"});
			}

			// what happens now, in a line
			std::string say;
			NVGcolor ink = hex(kDim);
			auto add = [&](const std::string& t) { say += (say.empty() ? "" : "   ") + t; };
			if (writer) {
				const bool no = !std::strncmp(gets, "refused", 7);
				ink = hex(no ? kRed : kGreen);
				add(no ? "The notes of " + writer->name + " are " + gets : "It gets " + std::string(gets) + " of " + writer->name + ": PLAYS, at the top of the panel of " + writer->name);
			}
			if (follows) {
				static const char* const st[] = {"", "Playing them", "Waiting for them", "Refused: the two would follow each other in a loop", "Refused: another machine already gives it notes", "Refused: itself"};
				const int q = math::clamp(d.mod->followState, 0, 5);
				if (q) ink = hex(q == 1 ? kGreen : q >= 3 ? kRed : kDim), add(st[q]);
			}
			if (driver) {
				if (say.empty()) ink = driver->color;
				add("It also receives the notes of " + driver->name);
			}

			// the settings of what it follows: Octave, Semitones, Delay, Notes, on as many rows as it takes
			static const float wide[] = {126.f, 142.f, 156.f, 160.f};
			Vec at[4];
			float cx = 0.f, cy = 0.f;
			for (int k = 0; k < 4; k++) {
				if (cx > 0.f && left + cx + wide[k] > right) cx = 0.f, cy += 28.f;
				at[k] = Vec(left + cx, cy), cx += wide[k] + 10.f;
			}
			const float tall = c.empty() ? 24.f : chipsTall(right - from, c), mid = y + 5.f + tall + (say.empty() ? 0.f : 22.f);
			const float h = mid - y + (follows ? cy + 28.f : 0.f) + 5.f;
			if (seen(y, h)) {
				kit::box(vg, Rect(Vec(l.pos.x, y), Vec(w, h)), hex(kRaised), 7.f);
				kit::box(vg, Rect(Vec(l.pos.x, y + 8), Vec(3, h - 16)), d.color, 1.5f);
				text(vg, l.pos.x + 14, y + 17.5f, d.name, 16.f, d.color, NVG_ALIGN_LEFT, true, 110.f);
				text(vg, left, y + 17.5f, c.empty() ? "plays its own notes, no others" : "plays", 13.f, hex(c.empty() ? kFaint : kDim));
				side = d.name + ": ", chips(from, y + 5.f, right - from, c), side.clear();
				if (!say.empty()) text(vg, left, y + 5.f + tall + 12.f, say, 12.5f, ink, NVG_ALIGN_LEFT, false, right - left);
				if (follows) {
					auto lab = [&](int k, const char* s, float lw) { text(vg, at[k].x, mid + at[k].y + 15.f, s, 12.f, hex(kDim)); return at[k].x + lw; };
					auto step = [&](int k, const char* s, float lw, int v, int lo, int hi, int enc) {
						const float x = lab(k, s, lw), ry = mid + at[k].y + 4.f;
						const int pid = core::kAutoPageBit + core::MP_FOLLOW * 64 + enc;
						auto go = [=](int q) { return [=] { if (const Dev* p = dev(id)) set(*p, core::ModIn::AS_PAGE, pid, float(math::clamp(q, lo, hi) - lo) / (hi - lo)); }; };
						btn(Rect(Vec(x, ry), Vec(22, 22)), "−", false, go(v - 1), hex(kAccent), 14.f);
						text(vg, x + 38, ry + 11.5f, string::f("%+d", v), 13.f, hex(kText), NVG_ALIGN_CENTER, true);
						btn(Rect(Vec(x + 54, ry), Vec(22, 22)), "+", false, go(v + 1), hex(kAccent), 14.f);
					};
					step(0, "Octave", 42.f, d.mod->followOct, -3, 3, 1);
					step(1, "Semitones", 58.f, d.mod->followSemi, -12, 12, 2);
					const int de = math::clamp(d.mod->followDelay, 0, core::kFollowDelays - 1), co = math::clamp(d.mod->followCond, 0, core::kFollowConds - 1);
					auto dn = [](int k) { return k ? std::string(core::kFollowDelayNames[k]) + " of a whole note" : std::string("none"); };
					pick(Rect(Vec(lab(2, "Delay", 42.f), mid + at[2].y + 4.f), Vec(104, 22)), dn(de), core::kFollowDelays, de, dn, [id](int k) { if (const Dev* q = dev(id)) set(*q, core::ModIn::AS_DELAY, k); });
					auto cn = [](int k) {
						static const char* const n[] = {"all", "1st of 2", "2nd of 2", "1st of 3", "2nd of 3", "3rd of 3", "1st of 4", "4th of 4", "random, 50 %"};
						return std::string(n[math::clamp(k, 0, 8)]);
					};
					pick(Rect(Vec(lab(3, "Notes", 38.f), mid + at[3].y + 4.f), Vec(118, 22)), cn(co), core::kFollowConds, co, cn, [id](int k) { if (const Dev* q = dev(id)) set(*q, core::ModIn::AS_COND, k); });
				}
			}
			y += h + 6.f;
		}
		end(3, y - top);
	}

	// --- SON
	/// The dose of the machine's duck, through its panel (its Undo).
	struct DuckAt { WeakPtr<facade::EditorWidget> w; const void* none = nullptr; core::EditCell c; };  // `none`: this panel has no such dose
	std::map<int64_t, DuckAt> ducks;
	DuckAt duckOf(const Item& i) {
		auto f = ducks.find(i.id);
		if (f != ducks.end() && (f->second.w.get() || f->second.none == i.mw)) return f->second;  // another session, the same numbers: another panel
		DuckAt a;
		if (auto* w = i.mw->getFirstDescendantOfType<facade::EditorWidget>())
			if (w->cfg.link && w->table)
				for (int k = 0; k < w->table->count && !a.w.get(); k++)
					if (!std::strcmp(w->table->c[k].t.name, "Duck") && !w->table->c[k].t.prefix[0]) a.w = w, a.c = w->table->c[k];
		if (!a.w.get()) a.none = i.mw;
		return ducks[i.id] = a;
	}
	void sound(Rect r) {
		if (!H().core) return text(vg, r.pos.x, r.pos.y + 20, "Push Core is missing: it is what links the sounds", 14.f, hex(kText));
		engine::Module* c = coreM();
		const float w = r.size.x - 8.f, nw = 116.f, cw = (w - nw) * 0.125f, dw = cw, sx = r.pos.x + nw + 4 * cw + dw;
		const auto& b = core::busesLink();
		auto level = [&](Rect q, int p, NVGcolor col) {
			engine::ParamQuantity* pq = p >= 0 ? c->getParamQuantity(p) : nullptr;
			if (!pq) return;
			const float v = pq->getScaledValue();
			dose(q, v, false, col, v < 0.001f ? "–" : string::f("%.0f %%", v * 100.f), [=](float x, bool g) {
				engine::ParamQuantity* k = coreM() ? coreM()->getParamQuantity(p) : nullptr;
				if (!k) return;
				static history::ParamChange* h = nullptr;  // one entry a drag, as a knob of the panel
				if (!g || APP->history->actions.empty() || APP->history->actions.back() != h) {
					h = new history::ParamChange;
					h->name = "move " + k->getLabel();
					h->moduleId = coreM()->id, h->paramId = p, h->oldValue = k->getValue();
					APP->history->push(h);
				}
				k->setScaledValue(x);
				h->newValue = k->getValue();
			}, 0.f);
		};
		text(vg, r.pos.x, r.pos.y + 11, "Sends to", 13.f, hex(kDim));
		text(vg, r.pos.x, r.pos.y + 36, "Return", 13.f, hex(kDim));
		for (int k = 0; k < 4; k++) {
			const float x = r.pos.x + nw + k * cw;
			const int t = b.type(k);
			text(vg, x + cw / 2 - 2, r.pos.y + 11, string::f("%c  %s", 'A' + k, appcore::busName(t).c_str()), 13.f, hex(kText), NVG_ALIGN_CENTER, true, cw - 6.f);
			level(Rect(Vec(x, r.pos.y + 25), Vec(cw - 6, 22)), appcore::returnParam(k), hex(kText));
		}
		const std::string trigger = dipsOn();
		if (trigger == "Dips on the kick")
			text(vg, sx + 6, r.pos.y + 36, "Kick still dips the sound when muted (M).", 12.f, hex(kDim), NVG_ALIGN_LEFT, false, r.pos.x + w - sx);
		text(vg, r.pos.x + nw + 4.5f * cw - 2, r.pos.y + 11, trigger, 13.f, hex(kText), NVG_ALIGN_CENTER, true, cw);
		text(vg, sx + 6, r.pos.y + 11, "Sound changed by another one's", 13.f, hex(kText), NVG_ALIGN_LEFT, true, r.pos.x + w - sx);
		const Rect l(Vec(r.pos.x, r.pos.y + 56), r.size.minus(Vec(0, 56)));
		float y = begin(4, l);
		const float top = y;
		for (int pass = embedded() ? 0 : 1; pass < 2; pass++) for (Item& i : H().items) {
			if (embedded() && (i.id == machine) != (pass == 0)) continue;
			if (i.core || i.ch.index < 0) continue;
			if (seen(y, 36.f)) {
				kit::box(vg, Rect(Vec(l.pos.x, y), Vec(w, 34)), hex(kRaised), 6.f);
				text(vg, l.pos.x + 12, y + 17.5f, i.name, 14.5f, i.color, NVG_ALIGN_LEFT, true, nw - 16.f);
				for (int k = 0; k < 4; k++) level(Rect(Vec(l.pos.x + nw + k * cw, y + 6), Vec(cw - 6, 22)), appcore::sendParam(k, i.ch.index), i.color);
				const DuckAt du = duckOf(i);
				const Rect dq(Vec(l.pos.x + nw + 4 * cw, y + 6), Vec(cw - 6, 22));
				if (du.w.get()) {
					const float v = du.c.norm(du.w->cfg.link->shown(du.c.t.ref));
					dose(dq, v, false, hex(0xFF7A3C), v < 0.001f ? "–" : string::f("%.0f %%", v * 100.f), [du](float x, bool g) {
						static int gesture = 0;
						if (!du.w.get()) return;
						if (!g) gesture = (gesture + 1) & 0x3FFF;
						du.w->cfg.link->set(du.c.t.ref, du.c.denorm(x), core::kEditGestureBase + 0x20000 + gesture, du.c.element);
					}, 0.f);
					zones.back().word = "dips " + i.name;
				}
				if (const Dev* d = dev(i.id)) {
					const core::SoundStage& s = d->mod->stage;
					const int64_t id = i.id;
					const float x = sx + 6, room = l.pos.x + w - x - 6.f;
					pick(Rect(Vec(x, y + 6), Vec(room * 0.36f, 22)), s.from ? heard(s.from, true) : "none", core::kAmpFroms, s.from,
					     [self = s.selfCell](int f) { return !core::SoundStage::fromOk(f) || f == core::AF_MACH1 + self ? std::string() : f ? heard(f) : std::string("none"); },
					     [id](int f) { if (const Dev* q = dev(id)) set(*q, core::ModIn::AS_STAGEFROM, f), f && !q->mod->stage.depth ? set(*q, core::ModIn::AS_PAGE, core::kAutoPageBit + core::MP_SOUND * 64 + 6, 0.5f) : void(); }, s.from != 0);
					if (s.from) {
						static const char* const mn[] = {"Tremble (AM)", "Ring", "Filter", "FM"};
						const int page = core::kAutoPageBit + core::MP_SOUND * 64;
						pick(Rect(Vec(x + room * 0.36f + 5, y + 6), Vec(room * 0.32f - 5, 22)), mn[s.mode & 3], 4, s.mode, [](int k) { return std::string(mn[k]); }, [=](int k) { if (const Dev* q = dev(id)) set(*q, core::ModIn::AS_PAGE, page + 5, k / 3.f); });
						dose(Rect(Vec(x + room * 0.68f + 5, y + 6), Vec(room * 0.32f - 5, 22)), s.depth / 100.f, false, i.color, string::f("%d %%", s.depth), [=](float v, bool) { if (const Dev* q = dev(id)) set(*q, core::ModIn::AS_PAGE, page + 6, v); }, 0.5f);
					}
				}
			}
			y += 38.f;
		}
		end(4, y - top);
	}

	void followMachine() {
		if (!followed && !devs.empty()) {
			followed = true;
			const Dev* d = dev(embedded() ? machine : current());
			if (!d) d = dev(played());
			from = to = d ? d->id : devs.front().id, tabNo = -1, elem.clear();
			if (Item* i = d ? H().find(d->id) : nullptr)  // the track, the sound its panel shows, and the tab
				if (auto* w = i->mw->getFirstDescendantOfType<facade::EditorWidget>(); w && w->table && w->elements() > 1)
					elem = w->table->elementName[math::clamp(w->element, 0, w->elements() - 1)], tabNo = w->tab;
		}
	}
	void step() override {
		if (isPanel && !visible) return;
		look();
		tell();
		followMachine();
		if (from != -1 && !dev(from)) from = -1;
		if (!dev(to)) to = devs.empty() ? -1 : devs.front().id;
		if (src.dev >= 0 && !dev(src.dev)) src = Src();
		if (view == 3 && !src) view = 0;
		asked = fold(string::trim(search->text));
		if (asked.size() < 2) asked.clear();
		search->visible = tab == 0 && (!narrow() || column == 2);
		if (embedded()) {
			const float w = narrow() ? 200.f : std::min(218.f, box.size.x * 0.30f - 115.f);
			search->box = Rect(Vec(box.size.x - w - 10.f, narrow() ? 34.f : 5.f), Vec(w, 26));
		}
		else {
			const float w = math::clamp(box.size.x - 655.f, 100.f, 218.f);
			search->box = Rect(Vec(box.size.x - 88.f - w, 9), Vec(w, 28));
		}
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		vg = a.vg, zones.clear(), clip = box.zeroPos();
		kit::box(vg, box.zeroPos(), hex(kPanel), 0.f);
		if (embedded()) {
			body(Rect(Vec(10, 6), box.size.minus(Vec(20, 12))));
			OpaqueWidget::draw(a);
			return;
		}
		const char* names[] = {"ALL LINKS", "NOTES", "SOUND"};
		const bool small = box.size.x < 755.f;
		float x = small ? 6.f : 16.f;
		btn(Rect(Vec(x, 9), Vec(small ? 60 : 76, 28)), "CURVES", false, [this] { seve(true, core::seveOf(src.s)); }, hex(kAccent), 13.f, bool(H().seve.m));  // SÈVE: the other half of this window
		x += small ? 65.f : 81.f;
		for (int k = 0; k < 3; k++) {
			const float w = small ? (k ? 58.f : 76.f) : (k ? 76.f : 92.f);
			btn(Rect(Vec(x, 9), Vec(w, 28)), names[k], tab == k, [this, k] { tab = k; });
			x += w + 5.f;
		}
		btn(Rect(Vec(x, 9), Vec(122, 28)), "XL AND MACROS", false, [] { links(false), page(4); });
		btn(Rect(Vec(search->box.pos.x - (small ? 62 : 86), 9), Vec(small ? 56 : 78, 28)), "Undo", false, [] { undoLast(false); }, hex(kAccent), 13.f, undoCan(false));
		btn(Rect(Vec(box.size.x - 80, 9), Vec(66, 28)), "Close", false, [] { links(false); });
		body(Rect(Vec(16, 50), box.size.minus(Vec(32, 60))));
		OpaqueWidget::draw(a);
	}
	void body(Rect r) {
		if (devs.empty()) text(vg, 16, 70, "No machine in this session", 15.f, hex(kText));
		else if (tab == 1) notes(r);
		else if (tab == 2) sound(r);
		else if (narrow()) {
			const char* names[] = {"Sources", "Links", "Settings"};
			const float w = r.size.x / 3;
			for (int i = 0; i < 3; i++)
				btn(Rect(Vec(r.pos.x + i * w, r.pos.y), Vec(w - 3, 24)), names[i], column == i, [this, i] { column = i; });
			r.pos.y += 29, r.size.y -= 29;
			if (column == 0) sources(r);
			else if (column == 1) middle(r);
			else side = "to ", targets(r), side.clear();
		}
		else {
			const float g = embedded() ? 10.f : 18.f, l = std::max(236.f, r.size.x * 0.25f), t = std::max(250.f, r.size.x * 0.30f), m = r.size.x - l - t - 2 * g;
			sources(Rect(r.pos, Vec(l, r.size.y)));
			for (float gx : {r.pos.x + l + g / 2, r.pos.x + l + g * 1.5f + m}) kit::box(vg, Rect(Vec(gx, r.pos.y), Vec(1, r.size.y)), hex(kLine), 0.f);
			middle(Rect(r.pos.plus(Vec(l + g, 0)), Vec(m, r.size.y)));
			side = "to ", targets(Rect(r.pos.plus(Vec(l + m + 2 * g, 0)), Vec(t, r.size.y))), side.clear();
		}
	}
};
static Links* page_ = nullptr;

/// Over the panels while a source is armed.
struct Banner : widget::OpaqueWidget {
	void step() override {
		if (!open_ && armed) look();
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS) disarm();
	}
	void draw(const DrawArgs& a) override {
		const NVGcolor c = srcColor(armed);
		kit::box(a.vg, box.zeroPos(), hex(kGround, 0.94f), 8.f);
		frame(a.vg, box.zeroPos(), c, 8.f, 1.5f);
		dot(a.vg, Vec(18, box.size.y / 2), 5.f, c);
		const Dev* d = dev(armed.dev);
		const Dev* here = dev(current());
		const bool can = here && indexFor(armed, *here) >= 0;
		text(a.vg, 32, box.size.y / 2 + 0.5f,
		     srcName(armed) + (d ? " of " + d->name : "") + (can ? ": drag a knob up or down, that is the amount" : ": does not leave its machine, choose it on the left"), 14.f,
		     hex(can ? kText : kRed), NVG_ALIGN_LEFT, true, box.size.x - 150.f);
		text(a.vg, box.size.x - 14, box.size.y / 2 + 0.5f, "Done (Esc)", 13.f, hex(kDim), NVG_ALIGN_RIGHT);
	}
};

widget::Widget* createLinks() {
	auto& a = facade::AppLinks::get();
	a.say = [](const char* s) { H().notice(s); };
	a.armed = armedIn;
	a.turn = [](core::ModIn* m, int target, int source, float amount, bool going) {
		const Dev* d = devOf(m);
		if (!d) return;
		if (!routeOf(*d, target, source) && routesOf(*d) >= core::kModRoutes) return H().notice(d->name + " already has 32 links", true);
		ask(*d, target, source, kept(amount), -1, false, going);
		H().notice(srcName(armed) + " → " + d->name + " " + label(*d, target) + string::f("  %+.0f %%", amount * 100.f));
	};
	a.ink = [](const core::ModIn* m, int s) {
		const Dev* d = devOf(m);
		return d ? srcColor(srcOf(*d, s)) : hex(kAccent);
	};
	a.open = [](const core::ModIn* m, int target) {
		look();
		const Dev* d = devOf(m);
		if (!d) return;
		links(true);
		d = devOf(m);  // opening rebuilds devs
		if (!d) return;
		page_->from = d->id;
		page_->tab = 0, page_->only = target, page_->onlyDev = d->id, page_->goTo(*d, target);
	};
	return page_ = new Links;
}
widget::Widget* createBanner() { return new Banner; }
bool linksOpen() { return open_; }
bool linkArmed() { return bool(armed); }
void disarm() { armed = Src(); }
void linksShown(bool on) {
	open_ = on;
	if (!on && page_) page_->hush();
	if (on) armed = Src();
	look();
	if (on && page_) {
		page_->followed = false, page_->only = -1, page_->ducks.clear();
		page_->tab = 0, page_->search->setText("");
		page_->followMachine();  // before a SÈVE source takes over the left column
	}
}
void linksShake(int a, int b, int c) {
	look();
	if (devs.empty() || !page_) return;
	const Dev d = devs[b % devs.size()], o = devs[c % devs.size()];
	const auto all = page_->all();
	switch (a % 12) {
		case 0: links(!open_); break;
		case 1: page_->tab = b % 3; break;
		case 2: case 3: case 4: {
			const auto v = sourcesOf(c % 3 ? &o : nullptr);
			if (v.empty()) break;
			page_->src = {c % 3 ? o.id : -1, v[c % v.size()]}, page_->from = page_->src.dev;
			page_->goTo(d, b % std::max(1, d.t->count)), page_->only = -1;
			connect(page_->src, d, b % std::max(1, d.t->count), (c % 201) / 100.f - 1.f);
			break;
		}
		case 5: if (!all.empty()) { const Link& l = all[c % all.size()]; const Dev* q = dev(l.dev); if (q && l.kind == Link::ROUTE) ask(*q, l.target, l.source, b % 2 ? 0.f : l.amount, b % 3, c % 2); } break;
		case 6: set(d, core::ModIn::AS_FROM, c % (core::kRackMachines + 1) - 1); break;
		case 7: set(d, core::ModIn::AS_PAGE, core::kAutoPageBit + (b % core::kModPages) * 64 + (c % 8) * 8 + (b / 7) % 8, (c % 101) / 100.f); break;
		case 8: set(d, core::ModIn::AS_AMPFROM, (b % core::kAmpFollowers) << 8 | c % core::kAmpFroms); break;
		case 9: set(d, core::ModIn::AS_STAGEFROM, c % core::kAmpFroms); break;
		case 10: page_->search->text = c % 3 ? "" : "cut"; break;
		case 11: armed = c % 2 ? Src{d.id, core::MSRC_LFO2} : Src(); break;
	}
}
bool linksTest() {
	static int f = 0;
	look();
	if (devs.size() < 2) return std::printf("liens : il faut deux machines\n"), true;
	const Dev a = devs[0], b = devs[1];  // opening LINKS rebuilds devs
	const int s = indexFor({a.id, core::MSRC_LFO2}, b), in = core::MSRC_LFO3;
	static int t = 0, was = 0;
	auto say = [&](const char* what, int src, bool want) {
		const auto* r = routeOf(b, t, src);
		std::printf("liens : %s : %s%s\n", what, r ? string::f("%+.2f%s", r->amount, r->off ? " coupé" : "").c_str() : "aucun", bool(r) == want ? "" : "   <<< FAUX"), std::fflush(stdout);
	};
	switch (f++) {
		case 0:
			for (t = 0; t < b.t->count && (routeOf(b, t, s) || b.t->t[t].stepped); t++) {}
			was = routesOf(b);
			std::printf("liens : %s LFO 2 -> %s %s (%d réglages, %d liens)\n", a.name.c_str(), b.name.c_str(), label(b, t).c_str(), b.t->count, was);
			links(true), page_->src = {a.id, core::MSRC_LFO2}, page_->from = a.id, page_->goTo(b, t);
			connect(page_->src, b, t, 0.5f);
			break;
		case 20: say("relié", s, true), ask(b, t, s, -0.25f), ask(b, t, in, 0.8f); break;
		case 40: say("dose changée", s, true), say("deuxième source", in, true), ask(b, t, s, -0.25f, 1, true); break;
		case 60: say("coupé", s, true), ask(b, t, s, 0.f); break;
		case 80: say("enlevé", s, false), undoLast(false); break;
		case 100: say("annulé", s, true); for (Item& i : H().items) if (i.id == a.id) set(a, core::ModIn::AS_PAGE, core::kAutoPageBit + core::MP_LFO2 * 64, 1.f), set(b, core::ModIn::AS_AMPFROM, core::AF_MACH1 + a.place), set(b, core::ModIn::AS_STAGEFROM, core::AF_MACH1 + a.place), set(b, core::ModIn::AS_FROM, a.place); break;
		case 120:
			std::printf("liens : LFO 2 de %s, vitesse %s ; suiveur écoute %s ; scène %s ; notes de %d (état %d)\n", a.name.c_str(), core::ModLfo::kRateNames[a.mod->src.lfo2.rate], Links::heard(b.mod->src.amp[0].from, true).c_str(), Links::heard(b.mod->stage.from, true).c_str(), b.mod->followFrom, b.mod->followState);
			std::fflush(stdout);
			return true;
	}
	return false;
}
int linksTab(int t) { return page_ ? page_->tab = t : 0; }

// --- for the page SÈVE (Seve.cpp): what its sources move
NVGcolor seveColor(int n) { return nvgHSL(0.30f + 0.045f * n, 0.55f, 0.62f); }
std::vector<SeveLink> seveLinks() {
	look();
	std::vector<SeveLink> v;
	for (const Dev& d : devs)
		for (const auto& r : d.routes)
			if (r.target >= 0 && r.amount != 0.f && core::seveOf(r.source) >= 0)
				v.push_back({core::seveOf(r.source), d.id, r.target, d.name, label(d, r.target), where(d, r.target), d.color, r.amount, r.off, r.curve});
	return v;
}
static void removeSeveLink(const Dev& d, int target, int source) {
	if (!routeOf(d, target, core::seveSource(source))) return;
	undoLook();
	if (d.mod->appSets.push({core::ModIn::AS_SEVE_REMOVE, target, float(source)}))
		undoSeveRemoval(d.id);
	else H().notice("Could not remove the link", true);
}
void seveLinkSet(const SeveLink& l, float amount, bool off, bool going) {
	if (const Dev* d = dev(l.dev)) {
		if (amount == 0.f) return removeSeveLink(*d, l.target, l.source);
		ask(*d, l.target, core::seveSource(l.source), kept(amount), l.curve, off, going);
	}
}
// --- for the page of a machine (Page.cpp): the sources it can follow, its links, by numbers
/// `group`: 0 its own and the kick, 1 SÈVE, 2 the others. `note`: the same one, a value a note; -1 = it has not that.
struct PageSrc {
	Src k;
	std::string name;
	int group, note;
};
static std::vector<PageSrc> pageSrc(const Dev& d) {
	using namespace core;
	std::vector<PageSrc> v;
	for (const auto& p : localSources) v.push_back({{d.id, p.s}, p.name, 0, d.mod->noteOf ? p.note : -1});
	v.push_back({{-1, MSRC_KICK}, "KICK", 0, -1});
	const size_t first = v.size();
	const auto rest = [&](const Src& k, const std::string& name) {
		for (size_t n = 0; n < first; n++)
			if (v[n].k == k || (k.dev == d.id && v[n].note == k.s)) return;
		v.push_back({k, name, seveOf(k.s) >= 0 ? 1 : 2, -1});
	};
	for (int s : sourcesOf(nullptr)) rest({-1, s}, srcName({-1, s}));
	for (int s : sourcesOf(&d))
		if (s < kJack && !noteSource(s) && !slowSource(s)) rest({d.id, s}, srcName({d.id, s}));
	for (const Dev& o : devs)
		if (o.id != d.id && o.place >= 0 && devAt(o.place) == &o) rest({o.id, MSRC_ENV}, o.name + " envelope"), rest({o.id, MSRC_LFO2}, o.name + " LFO 2");
	if (d.mod->slowLayers)
		for (int s = MSRC_SLOW1; s < kModSourcesEvery; s++) rest({d.id, s}, srcName({d.id, s}));
	return v;
}
widget::Widget* createLinkPanel() {
	auto* w = new Links;
	w->isPanel = true;
	return w;
}
void showLinkPanel(widget::Widget* widget, int64_t id, LinkPanel* panel) {
	auto& w = *static_cast<Links*>(widget);
	const bool active = panel && panel->tab && id >= 0;
	if (!active && !w.visible && !w.embedded()) return;
	const int tab = active ? panel->tab - 1 : 0;
	if (!active || panel->folded || tab != w.tab || id != w.machine) {
		if (APP->event->getSelectedWidget() == w.search) APP->event->setSelectedWidget(nullptr);
		w.hush();
		w.zones.clear();
		w.mouse = Vec(-1, -1);
		w.holding = false;
	}
	if (!active) {
		w.machine = -1;
		w.hide();
		return;
	}
	if (w.machine != id) {
		look();
		w.machine = id, w.followed = false, w.from = w.to = id;
		w.view = 0, w.only = -1, w.inspect = false, w.column = 1, w.tabNo = -1, w.elem.clear();
		w.followMachine();
		w.scrolls.clear(), w.ducks.clear(), w.hitsKey.clear(), w.traces.clear();
		w.search->setText("");
		w.src = Src(), w.publishAt = 0.0;
		if (const Dev* d = dev(id)) {
			const auto v = pageSrc(*d);
			if (panel->source >= 0 && panel->source < int(v.size())) w.src = v[panel->source].k, w.from = w.src.dev;
		}
	}
	w.tab = tab;
	w.visible = !panel->folded;
	if (tab != 0 || !w.visible) return;
	// Publish only an exact match. A local-only source of another machine must never move a stale knob.
	const double now = system::getTime();
	if (w.src == w.published && now < w.publishAt && panel->choice != -2) return;
	w.published = w.src, w.publishAt = now + 0.5;
	panel->choice = -1;
	if (w.src) if (const Dev* d = dev(id)) {
		const auto v = pageSrc(*d);
		for (int i = 0; i < int(v.size()); i++) {
			if (v[i].k == w.src) { panel->choice = 2 * i; break; }
			if (v[i].k.dev == w.src.dev && v[i].note == w.src.s) { panel->choice = 2 * i + 1; break; }
		}
	}
}

static std::string written(const std::string& s) {
	std::string o = "\"";
	for (char c : s) {
		if (c == '"' || c == '\\') o += '\\';
		o += uint8_t(c) < 32 ? ' ' : c;
	}
	return o + "\"";
}
std::string pageSources(int64_t id) {
	look();
	std::string o = "[";
	if (const Dev* d = dev(id))
		for (const PageSrc& s : pageSrc(*d)) {
			const NVGcolor c = srcColor(s.k);
			o += string::f("%s[%s,\"#%02X%02X%02X\",%d,%d]", o.size() > 1 ? "," : "", written(s.name).c_str(), int(c.r * 255.f + 0.5f), int(c.g * 255.f + 0.5f), int(c.b * 255.f + 0.5f), s.group, int(s.note >= 0));
		}
	return o + "]";
}
std::string pageLinks(int64_t id, const std::function<int(int)>& cellOf) {
	look();
	std::string o = "[";
	const Dev* d = dev(id);
	if (!d) return "[]";
	std::vector<PageSrc> v;
	for (const core::ModRoute& r : d->routes) {
		if (r.target < 0 || r.amount == 0.f) continue;
		if (v.empty()) v = pageSrc(*d);
		const Src k = srcOf(*d, r.source);
		const int cell = cellOf(r.target);
		// A legacy "*" target or an effect absent from the current sheet still belongs in MOD.
		if (cell < 0 && !(d->mod->slowLayers && d->t->valid(r.target) && (r.source == core::MSRC_LFO || core::slowSource(r.source)))) continue;
		for (size_t n = 0; n < v.size(); n++) {
			const bool note = v[n].note >= 0 && v[n].note == r.source && v[n].k.dev == k.dev;
			if (!note && !(v[n].k == k)) continue;
			o += string::f("%s[%d,%d,%.4g,%d,%d", o.size() > 1 ? "," : "", cell, int(n), r.amount, int(note), int(r.off));
			if (cell < 0) {
				const core::ModTarget& t = d->t->t[r.target];
				o += "," + written(t.prefix) + "," + written(label(*d, r.target));
			}
			o += "]";
			break;
		}
	}
	return o + "]";
}
/// Source `source` of the list moves setting `target` by `amount` (0: no more), as a link of the window LINKS.
void pageLink(int64_t id, int target, int source, float amount, int how, bool first) {
	const bool note = how & 1, swaps = how & 2, off = how & 4;
	look();
	const Dev* d = dev(id);
	if (!d || !d->t->valid(target)) return;
	const std::vector<PageSrc> v = pageSrc(*d);
	if (source < 0 || size_t(source) >= v.size()) return;
	const PageSrc& p = v[size_t(source)];
	const int s = note ? p.note : indexFor(p.k, *d);
	if (s < 0) return H().notice(p.name + (note ? " has no value of its own for each note" : " stays inside its machine"), true);
	if (amount == 0.f) return ask(*d, target, s, 0.f);
	if (swaps) return swapNote(*d, target, note ? indexFor(p.k, *d) : p.note, s);
	if (!routeOf(*d, target, s)) {
		if (!fits(*d, target, s)) return H().notice(label(*d, target) + " cannot be set note by note here: take the source of the whole machine", true);
		if (routesOf(*d) >= core::kModRoutes) return H().notice(d->name + " already has 32 links", true);
	}
	ask(*d, target, s, kept(amount), -1, off, !first);
}
/// A source is armed and a knob of the page is dragged: `by`, how far of its whole way, is how much that source moves it.
bool pageArmed(int64_t id, int target, float by, bool first) {
	static float was = 0.f;
	if (!armed || open_ || target < 0) return false;
	look();
	const Dev* d = dev(id);
	const int s = d && d->t->valid(target) ? indexFor(armed, *d) : -1;
	if (s < 0 || (core::noteSource(s) && !fits(*d, target, s))) return false;
	const core::ModRoute* r = routeOf(*d, target, s);
	if (first) was = r ? r->amount : 0.f;
	facade::AppLinks::get().turn(d->mod, target, s, math::clamp(was + by, -1.f, 1.f), !first);
	return true;
}
/// The source armed, by its number in the list of this machine, for its page: it opens its own window on it (res/pages/pont.js,
/// suitArme) and a knob dragged there is a dose; the banner has nothing more to say. -1: none, or it does not come here.
static double takenAt = -10.0;
int pageTakes(int64_t id) {
	if (!armed || open_) return -1;
	look();
	const Dev* d = dev(id);
	if (!d) return -1;
	const std::vector<PageSrc> v = pageSrc(*d);
	for (size_t n = 0; n < v.size(); n++)
		if (v[n].k == armed || (v[n].k.dev == armed.dev && v[n].note >= 0 && v[n].note == armed.s)) return takenAt = system::getTime(), int(n);
	return -1;
}
bool linkTaken() { return bool(armed) && system::getTime() - takenAt < 0.5; }
/// What a source gives now, -1 to 1.
float pageSource(int64_t id, int source) {
	look();
	const Dev* d = dev(id);
	if (!d) return 0.f;
	static std::vector<PageSrc> v;  // asked at each image, one source after the other: the list is made again now and then
	static int64_t of = -1;
	static double till = 0.0;
	if (const double t = system::getTime(); of != id || t > till) v = pageSrc(*d), of = id, till = t + 0.4;
	return source >= 0 && size_t(source) < v.size() ? srcNow(v[size_t(source)].k) : 0.f;
}
/// SÈVE set from the page of a machine: its own asks, its own Undo (facade::SeveSheet). The first settings of its table, sixteen of
/// each: type, rate, shape, phase, the fourth, amplitude, offset, smoothing, time.
static constexpr int kSeveSets = 9;
static appcore::Sheet* seveSheet() {
	auto* s = H().seve.m ? dynamic_cast<appcore::Sheet*>(H().seve.mw) : nullptr;
	uint32_t key = 0;
	return s && s->sheetCount(key) >= kSeveSets * core::kSeveSources ? s : nullptr;  // (it reads what the module has now)
}
static std::string seveSets(int curve) {
	appcore::Sheet* s = seveSheet();
	std::string o = "[";
	for (int k = 0; s && k < kSeveSets; k++) {
		const int at = k * core::kSeveSources + curve;
		appcore::SheetCell c;
		float v = 0.f, played = 0.f;
		s->sheetCell(at, c), s->sheetValue(at, v, played);
		const auto says = [&](float x) {
			char w[48] = {};
			s->sheetWords(at, x, w, sizeof(w));
			return written(w);
		};
		const int places = c.stepped ? int(std::lround(c.max - c.min)) + 1 : 0;
		o += string::f("%s[%s,%.6g,%.6g,%.6g,[", k ? "," : "", written(c.name).c_str(), c.min, c.max, v);
		for (int i = 0; i < places && places <= 64; i++) o += (i ? "," : "") + says(c.min + float(i));
		o += "]," + says(v) + "]";
	}
	return o + "]";
}
/// What a button of the page asks SÈVE by a word (appcore::Does): "1" or "0", done or not, then what it says.
std::string seveAsk(const std::string& verb, const std::string& word, int n) {
	std::string said;
	appcore::Does* d = seveSheet() ? dynamic_cast<appcore::Does*>(H().seve.mw) : nullptr;
	const bool ok = d && d->appDo(verb.c_str(), word.c_str(), n, said);
	return (ok ? "1" : "0") + said;
}
/// The hand let go: one entry of SÈVE's Undo.
void pageSourceEnd() {
	if (auto* s = H().seve.m ? dynamic_cast<appcore::Sheet*>(H().seve.mw) : nullptr) s->sheetEnd();
}
/// Its settings: [[name, lowest, highest, now, [the words of each place], the word of now], ...]; a long one has only the last.
std::string pageSourceSets(int64_t id, int source) {
	look();
	const Dev* d = dev(id);
	if (!d) return "[]";
	const std::vector<PageSrc> v = pageSrc(*d);
	if (source < 0 || size_t(source) >= v.size()) return "[]";
	if (const Src& k = v[size_t(source)].k; k.dev == -1 && core::seveOf(k.s) >= 0) return seveSets(core::seveOf(k.s));
	const Dev* of = dev(v[size_t(source)].k.dev);
	std::string o = "[";
	for (const SrcSet& c : of ? setsOf(v[size_t(source)].k) : std::vector<SrcSet>()) {
		core::ModPageCell x;
		if (!core::modPageCell(*of->mod, c.page, c.amp, c.enc, x) || x.hi <= x.lo) continue;
		const int n = x.i || x.b ? int(x.hi - x.lo) + 1 : 0;
		o += string::f("%s[%s,%.6g,%.6g,%.6g,[", o.size() > 1 ? "," : "", written(c.name).c_str(), x.lo, x.hi, x.get());
		for (int k = 0; k < n && n <= 32; k++) o += (k ? "," : "") + written(c.say(int(x.lo) + k));
		o += "]," + written(c.say(int(std::lround(n || x.lo < 0.f ? x.get() : x.get() * 100.f)))) + "]";
	}
	return o + "]";
}
void pageSourceSet(int64_t id, int source, int n, float v, bool first) {
	look();
	const Dev* d = dev(id);
	if (!d) return;
	const std::vector<PageSrc> s = pageSrc(*d);
	if (source < 0 || size_t(source) >= s.size()) return;
	if (const Src& k = s[size_t(source)].k; k.dev == -1 && core::seveOf(k.s) >= 0) {
		if (appcore::Sheet* q = n >= 0 && n < kSeveSets ? seveSheet() : nullptr) q->sheetSet(n * core::kSeveSources + core::seveOf(k.s), v, first);
		return;
	}
	const Dev* of = dev(s[size_t(source)].k.dev);
	int at = 0;
	for (const SrcSet& c : of ? setsOf(s[size_t(source)].k) : std::vector<SrcSet>()) {
		core::ModPageCell x;
		if (!core::modPageCell(*of->mod, c.page, c.amp, c.enc, x) || x.hi <= x.lo || at++ != n) continue;
		return set(*of, core::ModIn::AS_PAGE, core::kAutoPageBit + c.page * 64 + c.amp * 8 + c.enc, (v - x.lo) / (x.hi - x.lo));
	}
}
/// For the page of SÈVE: the machines a curve can move, their settings, a link (seve::LinksDoor).
std::string seveMachines() {
	look();
	std::string o = "[";
	for (const Dev& d : devs)
		o += string::f("%s[\"%lld\",%s,\"#%02X%02X%02X\",%d]", o.size() > 1 ? "," : "", (long long) d.id, written(d.name).c_str(), int(d.color.r * 255.f + 0.5f), int(d.color.g * 255.f + 0.5f), int(d.color.b * 255.f + 0.5f), int(d.id == current()));  // last: the machine the hand comes from, its settings are listed first
	return o + "]";
}
std::string seveGoals(const char* machine, const char* word) {
	look();
	const std::string want = fold(string::trim(word));
	const int64_t id = std::strtoll(machine, nullptr, 10);
	std::string o = "[";
	int n = 0;
	for (const Dev& d : devs) {
		if (want.empty() && d.id != id) continue;
		for (int i = 0; i < d.t->count && n < (want.empty() ? 4000 : 60); i++) {
			if (!d.t->valid(i) || !fits(d, i, core::seveSource(0))) continue;
			if (!want.empty() && !holds(fold(d.name + " " + where(d, i) + " " + label(d, i)), want)) continue;
			char tab[16];
			d.t->tabName(d.t->t[i].tab, tab, sizeof(tab));
			const std::string p = d.t->t[i].prefix;
			o += string::f("%s[\"%lld\",%d,%s,%s,%s]", n++ ? "," : "", (long long) d.id, i, written(label(d, i)).c_str(), written(p == "*" ? "The one chosen" : p).c_str(), written(tab).c_str());
		}
	}
	return o + "]";
}
void seveLinkMake(int source, int64_t machine, int target, float amount) {
	look();
	const Dev* d = dev(machine);
	if (!d || !d->t->valid(target) || source < 0 || source >= core::kSeveSources) return;
	const int s = core::seveSource(source);
	if (amount == 0.f) return removeSeveLink(*d, target, source);
	if (!routeOf(*d, target, s) && routesOf(*d) >= core::kModRoutes) return H().notice(d->name + " already has 32 links", true);
	ask(*d, target, s, kept(amount));
}
/// The page of the links, on this source of SÈVE.
void linksOnSeve(int n) {
	links(true);
	if (page_) page_->tab = 0, page_->src = {-1, core::seveSource(n)}, page_->from = -1, page_->view = 3;
}
void linksOn(int tab) {
	if (tab >= 3) return seve(false), links(false), page(4);
	links(true);
	if (page_) page_->tab = math::clamp(tab, 0, 2);
}
/// This source armed: the next knob pulled on a panel is its dose.
void armSeve(int n) { look(), armed = {-1, core::seveSource(n)}; }
}  // namespace shell
