// The settings of a machine by the number the rack's macros give them (Setting.hpp): the entries of its
// table of targets that are there now (Instrument::appTarget, refGet), its Device pages, its other params.
#include "Setting.hpp"
#include "../../src/core/Device.hpp"
#include "../../src/core/ModPages.hpp"
#include <rack.hpp>
#include <set>
#include <typeinfo>

using namespace rack;

namespace appeng {

/// Instrument::refOf() keeps a cache that belongs to the audio thread: this one is the window's.
static int entryOf(const core::ModTable* t, int key) {
	static struct { const core::ModTable* t = nullptr; int key = 0, count = 0, index = -1; } seen[256];
	if (!t || key < core::kAutoRefBit) return -1;
	auto& s = seen[unsigned(key ^ (key >> 9)) % 256];
	if (s.t != t || s.key != key || s.count != t->count) s.t = t, s.key = key, s.count = t->count, s.index = t->findAuto(key);
	return s.index;
}
/// What entry `r` of its table is called by the macros; false: nothing there now, or the sound chosen ("*").
static bool reach(Instrument* i, const core::ModTarget& r, uint8_t& how, int32_t& key) {
	if (r.prefix[0] == '*' || !(r.max > r.min)) return false;
	const int id = i->appTarget(r);
	if (id >= 0) {
		how = uint8_t(i->appKind(core::MK_AUTO, id)), key = id;
		return true;
	}
	float v = 0.f;
	if (r.autoId < 0 || !i->refTable() || !i->refGet(r.ref, v)) return false;
	how = core::MK_AUTO, key = r.autoId;
	return true;
}
static bool numbered(const char* s) {  // "Nat 3", "Ins 5": its place, not its name
	return !std::strncmp(s, "Nat ", 4) || !std::strncmp(s, "Ins ", 4);
}
static int placesOf(const engine::ParamQuantity* q) {
	return q && q->snapEnabled && q->maxValue > q->minValue ? int(q->maxValue - q->minValue + 0.5f) : 0;
}
static Setting named(Instrument* i, const core::ModTable& t, int k, uint8_t how, int32_t key) {
	const core::ModTarget& r = t.t[k];
	Setting s;
	s.key = key, s.how = how;
	char b[48] = "";
	const bool table = &t == i->refTable();
	if ((table || &t == i->modTableOf()) && i->refShown(k, b, sizeof(b)))
		s.name = table || !r.prefix[0] ? std::string(b) : std::string(r.prefix) + " " + b;
	else if (how == core::MK_AUTO && key < core::kAutoRefBit && numbered(r.name)) {
		i->autoName(key, b, sizeof(b));
		s.name = b;
	}
	else s.name = std::string(r.prefix) + (r.prefix[0] ? " " : "") + r.name;
	b[0] = 0;
	t.tabName(r.tab, b, sizeof(b));
	s.where = std::string(r.prefix) + (r.prefix[0] && b[0] ? " · " : "") + b;
	if (s.where.empty()) s.where = "Settings";
	s.steps = how == core::MK_PARAM ? placesOf(i->paramQuantities[key]) : key >= core::kAutoRefBit || r.stepped ? (r.stepped ? int(r.max - r.min + 0.5f) : 0) : i->autoSteps(key);
	return s;
}
static Setting ofParam(Instrument* i, int id, const std::string& where) {
	Setting s;
	engine::ParamQuantity* q = i->appParam(id) ? i->paramQuantities[id] : nullptr;
	if (!q || q->name.empty() || !(q->maxValue > q->minValue)) return s;
	s.key = id, s.how = core::MK_PARAM, s.name = q->getLabel(), s.where = where, s.steps = placesOf(q);
	return s;
}

std::vector<Setting> settingsOf(Instrument* i) {
	std::vector<Setting> r;
	if (!i) return r;
	std::set<std::pair<int, int>> seen;
	auto add = [&](Setting s) { if (s && seen.insert({s.how, s.key}).second) r.push_back(std::move(s)); };
	if (const core::ModTable* t = i->modTableOf())
		for (int k = 0; k < t->count; k++) {
			uint8_t how = 0;
			int32_t key = -1;
			if (reach(i, t->t[k], how, key)) add(named(i, *t, k, how, key));
		}
	if (const core::DeviceMap* m = i->appPages())
		for (int p = 0; p < m->count; p++)
			for (const core::DeviceControl& c : m->pages[p].control) {
				float lo, hi, v;
				if (c.param >= 0 && !i->pageExtra(c.param, lo, hi, v)) add(ofParam(i, i->pageParam(c.param), m->pages[p].name));
			}
	if (i->appParamTargets())
		for (int k = 0; k < int(i->paramQuantities.size()); k++) add(ofParam(i, k, "Panel"));
	return r;
}
Setting settingOf(Instrument* i, uint8_t how, int32_t key) {
	Setting s;
	if (!i || key < 0) return s;
	const core::ModTable* t = i->modTableOf();
	uint8_t h = 0;
	int32_t q = -1;
	if (how == core::MK_AUTO && key >= core::kAutoRefBit) {
		const int k = entryOf(t, key);
		if (k >= 0 && reach(i, t->t[k], h, q)) s = named(i, *t, k, h, q);
		return s;
	}
	for (int k = 0; t && k < t->count; k++)
		if (reach(i, t->t[k], h, q) && h == how && q == key) return named(i, *t, k, h, q);
	if (how == core::MK_PARAM) {
		if (const core::DeviceMap* m = i->appPages())
			for (int p = 0; p < m->count; p++)
				for (const core::DeviceControl& c : m->pages[p].control) {
					float lo, hi, v;
					if (c.param >= 0 && !i->pageExtra(c.param, lo, hi, v) && i->pageParam(c.param) == key) return ofParam(i, key, m->pages[p].name);
				}
		return ofParam(i, key, "Panel");
	}
	// a number of the machine's own that is no entry of its table (a page of MOD, a morph...)
	char b[48] = "";
	int places = 0;
	if (Instrument::isPageTarget(key)) {
		core::ModPageCell c;
		core::ModIn* m = i->modOf();
		if (!m || !core::modPageCellOf(*m, key, c)) return s;
		std::snprintf(b, sizeof(b), "%s", c.name);
		if (!c.f) places = int(c.hi - c.lo + 0.5f);
	}
	else i->autoName(key, b, sizeof(b)), places = i->autoSteps(key);
	s.key = key, s.how = how, s.name = b, s.where = "Settings", s.steps = places;
	return s;
}
bool settingTurned(Instrument* i, int autoId, float& v, uint8_t& how, int32_t& key) {
	const core::ModTable* t = i ? i->modTableOf() : nullptr;
	if (i && !t && i->appParamTargets() && i->appParam(autoId)) {  // a small machine (facades/ParamSheet.hpp): the number is its Rack param
		const engine::ParamQuantity* q = i->paramQuantities[autoId];
		if (!(q->maxValue > q->minValue)) return false;
		how = core::MK_PARAM, key = autoId, v = math::clamp((v - q->minValue) / (q->maxValue - q->minValue), 0.f, 1.f);
		return true;
	}
	const int k = entryOf(t, autoId);
	if (k < 0 || !reach(i, t->t[k], how, key)) return false;
	float lo = t->t[k].min, hi = t->t[k].max;
	if (how == core::MK_PARAM) lo = i->paramQuantities[key]->minValue, hi = i->paramQuantities[key]->maxValue;
	v = math::clamp((v - lo) / (hi - lo), 0.f, 1.f);
	return true;
}
float settingNow(Instrument* i, uint8_t how, int32_t key) {
	if (!i || key < 0) return -1.f;
	if (how == core::MK_PARAM) return i->appParam(key) ? i->paramNorm(key) : -1.f;
	if (key >= core::kAutoRefBit) {
		const core::ModTable* t = i->refTable();
		const int k = entryOf(t, key);
		float v = 0.f;
		if (k < 0 || !i->refGet(t->t[k].ref, v) || !(t->t[k].max > t->t[k].min)) return -1.f;
		return math::clamp((v - t->t[k].min) / (t->t[k].max - t->t[k].min), 0.f, 1.f);
	}
	if (Instrument::isPageTarget(key)) {
		core::ModIn* m = i->modOf();
		return m ? core::modPageRead(*m, key) : -1.f;
	}
	return i->autoRead(key);
}
std::string settingSays(Instrument* i, const Setting& s, float v) {
	if (v < 0.f) return "as it is";
	v = std::min(v, 1.f);
	if (!i || !s) return string::f("%d %%", int(std::lround(v * 100.f)));
	if (s.how == core::MK_PARAM && i->appParam(s.key)) {
		engine::ParamQuantity* q = i->paramQuantities[s.key];
		const float x = i->paramAt(s.key, v);
		if (auto* w = dynamic_cast<engine::SwitchQuantity*>(q)) {
			const int n = int(std::floor(x - w->minValue));
			return n >= 0 && n < int(w->labels.size()) ? w->labels[n] : string::f("%d", int(std::lround(x)));
		}
		if (typeid(*q) == typeid(engine::ParamQuantity) && (!q->unit.empty() || s.steps)) {
			float d = q->displayBase == 0.f ? x : q->displayBase < 0.f ? std::log(x) / std::log(-q->displayBase) : std::pow(q->displayBase, x);
			d = d * q->displayMultiplier + q->displayOffset;
			if (std::isfinite(d)) return string::f("%.3g%s", double(d), q->unit.c_str());
		}
		if (s.steps) return string::f("%d", int(std::lround(x)));
	}
	else if (s.steps) {
		const core::ModTable* t = i->modTableOf();
		const int k = entryOf(t, s.key);
		return string::f("%d", int(std::lround(v * s.steps)) + (k >= 0 ? int(std::lround(t->t[k].min)) : 0));
	}
	return string::f("%d %%", int(std::lround(v * 100.f)));
}

float settingRead(Instrument* i, uint8_t how, int32_t key) { return i ? i->appRead(how, key) : -1.f; }
void settingWrite(Instrument* i, uint8_t how, int32_t key, float v) { if (i) i->appWrite(how, key, v); }
}  // namespace appeng
