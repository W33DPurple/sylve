#pragma once
// (souris) Who plays whose notes, read on the machines themselves, and changed: the key "PLAYS"
// of CHANT's panel, its setting Plays, LINKS > NOTES (app/ui/Liens.cpp) say the same thing with
// the same words. Two ways for the notes of a machine to reach another one:
//   DIRECT   the machine writes them there (CHANT: Plays, or the two beside it);
//   FOLLOWS  the other one follows it (MOD:FOLLOW, LINKS): any number of them.
// UI thread only; what changes is asked of the machine that changes, with its Undo.
#include "../core/CernesGeom.hpp"
#include "../core/Instrument.hpp"
#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace noteway {
using namespace rack;

struct Machine {
	int64_t id = -1;
	Instrument* inst = nullptr;
	std::string name;
};
/// The machines of the rack, from the top left; two of a kind are numbered ("POLLEN", "POLLEN 2").
inline std::vector<Machine> machines() {
	std::vector<app::ModuleWidget*> w = APP->scene->rack->getModules();
	std::stable_sort(w.begin(), w.end(), [](app::ModuleWidget* a, app::ModuleWidget* b) {
		return a->box.pos.y != b->box.pos.y ? a->box.pos.y < b->box.pos.y : a->box.pos.x < b->box.pos.x;
	});
	std::vector<Machine> out;
	std::map<std::string, int> seen;
	for (app::ModuleWidget* mw : w) {
		Instrument* i = dynamic_cast<Instrument*>(mw->module);
		if (!i || !i->model)
			continue;
		const int k = cernes::identityOf(i->model->slug.c_str());
		Machine m;
		m.id = i->id;
		m.inst = i;
		m.name = k >= 0 ? cernes::kIdentities[k].name : i->model->name;
		const int n = ++seen[m.name];
		if (n > 1)
			m.name += string::f(" %d", n);
		out.push_back(m);
	}
	return out;
}
inline const Machine* find(const std::vector<Machine>& v, int64_t id) {
	for (const Machine& m : v)
		if (m.id == id)
			return &m;
	return nullptr;
}

/// Its place on the rack's bus, by which it is followed; -1 = it cannot be.
inline int place(const Instrument* i) { return core::rackMachineSlot(i->rackName()); }
/// It can play another one's notes.
inline bool takes(Instrument* i) {
	core::ModIn* m = i->modGesture();
	return i->linkVoices() > 0 || (m && m->followVoices > 0);
}

enum Way { NONE, DIRECT, FOLLOWS };
/// How `to` plays the notes of `from` now; `what` it gets, in words (a text that stays).
inline Way way(Instrument* from, Instrument* to, const char** what = nullptr) {
	if (from->notesTo(to->id, what))
		return DIRECT;
	core::ModIn* m = to->modGesture();
	const int p = place(from);
	if (!m || p < 0 || m->followFrom != p)
		return NONE;
	static const char* const kState[] = {"its notes", "its notes", "waits for its notes", "refused: the two would follow each other",
	                                     "refused: another machine already plays it", "refused: itself"};
	if (what)
		*what = kState[m->followState >= 0 && m->followState <= 5 ? m->followState : 0];
	return FOLLOWS;
}
/// Whose notes `to` plays now, by the word of its own link ("CHANT", "CHANT + CHORDS"); "" = nobody's.
inline std::string giver(Instrument* to) {
	const std::vector<Machine> all = machines();
	core::ModIn* f = to->modGesture();
	std::string out;
	for (const core::NoteLink* l : {&to->melodyLink, &to->noteLink}) {
		if (l->state() != core::NoteLink::Driven)
			continue;
		const int64_t who = l->ownerId();
		for (const Machine& m : all)
			if (m.id == who || (who <= -3 && f && f->followFrom >= 0 && place(m.inst) == f->followFrom)) {
				out += (out.empty() ? "" : " + ") + m.name;
				break;
			}
	}
	return out;
}
inline void follow(Instrument* i, int from) {
#ifdef PUSHRACK_APP
	core::ModIn* m = i->modGesture();
	if (m && m->followFrom != from)
		m->appSets.push({core::ModIn::AS_FROM, from, 0.f});
#else
	(void) i, (void) from;
#endif
}
/// It can play them as well as those that play them now (else only alone).
inline bool joins(Instrument* from, Instrument* to) {
	if (to->linkVoices() > 0 && from->notesRoom(to->id))
		return true;
#ifdef PUSHRACK_APP
	core::ModIn* m = to->modGesture();
	return m && m->followVoices > 0 && place(from) >= 0;
#else
	return false;
#endif
}
/// `to` plays the notes of `from` too, or no more. False: it cannot as well as the others.
inline bool tick(Instrument* from, Instrument* to, bool on) {
	core::ModIn* m = to->modGesture();
	if (!on) {
		if (from->notesTo(to->id))
			from->askNotesTo(to->id, false);
		if (m && m->followFrom >= 0 && m->followFrom == place(from))
			follow(to, -1);
		return true;
	}
	if (way(from, to) != NONE)
		return true;
	if (!joins(from, to))
		return false;
	const bool other = m && m->followFrom >= 0;  // it follows another one: that one goes
	if (!other && to->linkVoices() > 0 && from->notesRoom(to->id)) {
		from->askNotesTo(to->id, true);
		return true;
	}
	if (place(from) < 0)
		return false;
	follow(to, place(from));
	return true;
}
/// None of those that follow `from`, but `but`, plays its notes any more.
inline void unfollow(Instrument* from, int64_t but = -1) {
	const int p = place(from);
	for (const Machine& o : machines())
		if (core::ModIn* m = o.inst->modGesture())
			if (p >= 0 && m->followFrom == p && o.id != but)
				follow(o.inst, -1);
}

}  // namespace noteway
