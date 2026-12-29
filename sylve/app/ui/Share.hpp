#pragma once
// (voies, 28/12) The channel of a machine, chosen with the mouse: the same list from its card, from its track
// of the ARRANGEMENT and over its column of SESSION. Up to four machines on one channel, one strip for all of
// them (core/ChannelOrder.hpp). Taken back by Ctrl+Z.
#include "../host/Host.hpp"
#include <rack.hpp>
#include <history.hpp>
#include <algorithm>
#include <string>
#include <vector>

namespace shell {
/// Machines on their way back to a channel nobody chose for them: once there, AUTO again (put there, it is by hand).
struct Loose { int64_t id; int ch, wait; };
inline std::vector<Loose> loose_;
inline void shareStep() {  // each frame
	for (size_t k = 0; k < loose_.size();) {
		Loose& l = loose_[k];
		const host::Item* i = host::get().find(l.id);
		if (i && ++l.wait < 30) { k++; continue; }  // it moves a few images later
		if (i && i->ch.index == l.ch && i->ch.many < 2) appcore::setChannel(i->m, -1);  // alone there: it stays, and follows the order again
		loose_.erase(loose_.begin() + ptrdiff_t(k));
	}
}
/// Undo puts it back on the channel it left: the strip waits there as it was.
struct ChannelMove : rack::history::ModuleAction {
	int from = -1, to = -1;
	bool hand = true;  // it was there by hand
	void put(int ch, bool byHand) const {
		rack::engine::Module* m = APP->engine->getModule(moduleId);
		if (!m || !appcore::setChannel(m, ch).empty()) return;
		loose_.erase(std::remove_if(loose_.begin(), loose_.end(), [&](const Loose& l) { return l.id == moduleId; }), loose_.end());
		if (!byHand) loose_.push_back({moduleId, ch, 0});
	}
	void undo() override { put(from, hand); }
	void redo() override { put(to, true); }
};
inline void putOnChannel(int64_t id, int ch) {
	host::Item* i = host::get().find(id);
	if (!i) return;
	const int was = i->ch.index;
	const bool hand = appcore::channelByHand(i->m);
	const std::string no = appcore::setChannel(i->m, ch);
	if (!no.empty()) return host::get().notice(i->name + ": " + no, true);
	loose_.erase(std::remove_if(loose_.begin(), loose_.end(), [&](const Loose& l) { return l.id == id; }), loose_.end());  // chosen: it stays there
	if (hand ? ch == was : ch < 0 && i->ch.many < 2) return;  // it is there, and as asked: nothing changes
	auto* a = new ChannelMove;
	a->name = "channel of " + i->name, a->moduleId = id, a->from = was, a->to = ch, a->hand = hand;
	APP->history->push(a);
}
/// Two channels exchange all they have: machines, level, pan, mutes, solo, EQ, sends, insert, group. The column of the
/// Launch Control is the channel: its knobs, its fader follow by themselves. Undo: the same again.
struct ChannelSwap : rack::history::Action {
	int a = 0, b = 0;
	void put() const {
		const std::string no = appcore::swapChannels(a, b);
		if (!no.empty()) host::get().notice(no, true);
	}
	void undo() override { put(); }
	void redo() override { put(); }
};
inline void swapChannels(int a, int b) {
	if (a == b) return;
	const std::string no = appcore::swapChannels(a, b);
	if (!no.empty()) return host::get().notice(no, true);
	auto* s = new ChannelSwap;
	s->name = rack::string::f("channels %d and %d exchanged", a + 1, b + 1), s->a = a, s->b = b;
	APP->history->push(s);
	host::get().notice(rack::string::f("Channels %d and %d exchanged, with all they have. The Launch Control follows", a + 1, b + 1));
}
/// Who is on channel `ch`: "RACINE, SPORE", "" = nobody.
inline std::string onThatChannel(int ch, int* machines = nullptr) {
	rack::engine::Module* on[appcore::kOnChannel] = {};
	const int n = appcore::machinesOf(ch, on);
	std::string who;
	for (int k = 0; k < n; k++)
		if (const host::Item* i = host::get().find(on[k]->id)) who += (who.empty() ? "" : ", ") + i->name;
	if (const host::Item* core = host::get().core; core && appcore::audioFed(core->m, ch)) who += who.empty() ? "an audio track" : ", an audio track";
	if (machines) *machines = n;
	return who;
}
/// The list: AUTO, then the sixteen, each with who is there.
inline void channelsIn(rack::ui::Menu* m, int64_t id) {
	using namespace rack;
	const host::Item* i = host::get().find(id);
	if (!i) return;
	const int now = i->ch.index;
	const bool hand = appcore::channelByHand(i->m);
	m->addChild(createMenuLabel(i->name + ": its channel of the mixer"));
	m->addChild(createMenuLabel("Machines on one channel share its fader, EQ, sends and insert"));
	m->addChild(createMenuItem("AUTO: a channel of its own", CHECKMARK(!hand), [=] { putOnChannel(id, -1); }));
	for (int c = 0; c < 16; c++) {
		int n = 0;
		const std::string who = onThatChannel(c, &n);
		const bool full = n >= appcore::kOnChannel && c != now;
		m->addChild(createMenuItem(string::f("%d", c + 1) + (who.empty() ? "" : "  " + who), full ? "full" : CHECKMARK(c == now), [=] { putOnChannel(id, c); }, full));
	}
	if (now < 0) return;
	m->addChild(new ui::MenuSeparator);
	m->addChild(createSubmenuItem(string::f("Exchange all of channel %d with", now + 1), "", [=](ui::Menu* s) {
		s->addChild(createMenuLabel("Its machines, level, EQ, sends, insert: all of it crosses"));
		for (int c = 0; c < 16; c++) {
			if (c == now) continue;
			const std::string who = onThatChannel(c);
			s->addChild(createMenuItem(string::f("%d", c + 1) + (who.empty() ? "" : "  " + who), "", [=] { swapChannels(now, c); }));
		}
	}));
}
/// A line of a menu that opens the list: "3, with SPORE". Nothing for a machine without a channel.
inline void channelItem(rack::ui::Menu* m, int64_t id) {
	using namespace rack;
	const host::Item* i = host::get().find(id);
	if (!i || i->core || i->ch.index < 0) return;
	m->addChild(createSubmenuItem("Its channel", string::f("%d", i->ch.index + 1) + (i->ch.many > 1 ? string::f(", shared by %d", i->ch.many) : ""), [=](ui::Menu* s) { channelsIn(s, id); }));
}
inline void channelMenuOf(int64_t id) {
	const host::Item* i = host::get().find(id);
	if (i && !i->core && i->ch.index >= 0) channelsIn(rack::createMenu(), id);
}
}  // namespace shell
