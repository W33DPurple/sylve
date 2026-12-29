#pragma once
// (1.7) Every place of the session where ATELIER's SEND can go: the machines that take a sound (Instrument::sendPlaces),
// from the top left as the list of the application has them, two of a kind numbered ("LISIERE 1", "LISIERE 2"). Those that
// play the sound itself first (ONDE, or the whole of it), then those that play a file. The window's thread only: no module
// comes or goes meanwhile. The Push writes these names: no accent (the page has its own, `connue`).
#include "../core/Instrument.hpp"
#include "../machines/onde/OndeSend.hpp"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace sendto {

struct Machine {
	int64_t id = -1;
	std::string name;  // "LISIERE"
	int nth = 0;       // its number, 0: the only one
	std::vector<core::SendPlace> places;
	bool plays() const { return !places.empty() && places[0].way != core::SW_FILE; }
	std::string called() const { return nth ? name + " " + std::to_string(nth) : name; }
};
inline std::string upper(const std::string& s) {
	std::string o = s;
	for (char& c : o)
		c = c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c;
	return o;
}
/// All but `but` (the ATELIER that sends; it counts in the numbers).
inline std::vector<Machine> machines(const rack::engine::Module* but) {
	std::vector<Machine> out;
	if (!APP || !APP->scene || !APP->scene->rack)
		return out;
	std::vector<rack::app::ModuleWidget*> w = APP->scene->rack->getModules();
	std::stable_sort(w.begin(), w.end(), [](const rack::app::ModuleWidget* a, const rack::app::ModuleWidget* b) {
		return a->box.pos.y != b->box.pos.y ? a->box.pos.y < b->box.pos.y : a->box.pos.x < b->box.pos.x;
	});
	std::map<std::string, int> many, seen;
	for (const rack::app::ModuleWidget* mw : w)
		if (mw->module && mw->module->model)
			many[mw->module->model->slug]++;
	for (const rack::app::ModuleWidget* mw : w) {
		const Instrument* i = dynamic_cast<const Instrument*>(mw->module);
		if (!i || !i->model)
			continue;
		const int nth = ++seen[i->model->slug];
		const int n = i == but ? 0 : i->sendPlaces();
		if (n <= 0)
			continue;
		Machine m;
		m.id = i->id;
		m.name = upper(i->model->slug);
		m.nth = many[i->model->slug] > 1 ? nth : 0;
		m.places.resize(static_cast<size_t>(n));
		for (int k = 0; k < n; k++)
			i->sendPlace(k, m.places[static_cast<size_t>(k)]);
		out.push_back(std::move(m));
	}
	std::stable_partition(out.begin(), out.end(), [](const Machine& m) { return m.plays(); });
	return out;
}
/// The address of place `p` of `m`: "LISIERE 2, TRACK 1", "LISI2 T1".
inline core::SendTo address(const Machine& m, const core::SendPlace& p) {
	core::SendTo t;
	t.id = m.id;
	t.place = p.place;
	t.type = p.type;
	t.way = p.way;
	const std::string number = m.nth ? std::to_string(m.nth) : "", place = p.brief;
	const size_t left = sizeof(t.brief) - 1 - number.size() - (place.empty() ? 0 : place.size() + 1);
	t.call((m.called() + ", " + p.name).c_str(), (m.name.substr(0, left) + number + (place.empty() ? "" : " " + place)).c_str());
	return t;
}
/// The whole list, ALL first. What was chosen and is in it no more stays, at the end: a kind of machine (a patch of
/// before), or a machine that is gone (`gone`: SEND says so, and sends nothing).
inline std::vector<core::SendTo> addresses(const std::vector<Machine>& l, const core::SendTo& chosen) {
	std::vector<core::SendTo> out(1);
	for (const Machine& m : l)
		for (const core::SendPlace& p : m.places)
			out.push_back(address(m, p));
	if (out.size() >= static_cast<size_t>(core::SendList::kMost))
		out.resize(static_cast<size_t>(core::SendList::kMost - 1));
	if (std::none_of(out.begin(), out.end(), [&](const core::SendTo& t) { return t.same(chosen); })) {
		out.push_back(chosen);
		out.back().gone = chosen.id >= 0 ? 1 : 0;
	}
	return out;
}
inline bool same(const std::vector<core::SendTo>& a, const std::vector<core::SendTo>& b) {
	return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const core::SendTo& x, const core::SendTo& y) {
		return x.same(y) && x.gone == y.gone && !std::strcmp(x.name, y.name) && !std::strcmp(x.brief, y.brief);
	});
}

}  // namespace sendto
