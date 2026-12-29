#pragma once
// The machine's own bank in the Rack menu (2026-11-04), for every instrument
// with a userFolder(): facade::appendMenu and InstrumentPanel call it, so a
// machine that gets a bank gets these items with it.
//   "Enregistrer dans la banque..."  a name typed (eight characters at most,
//                  A-Z 0-9 - _ + ! #, upper case), Enter = saved under it: the
//                  snapshot is taken on the audio thread as User does
//                  (UserBank::askSaveNamed), the file written by the bank.
//                  Empty = the next USER nn.
//   "Rename..."  the files; each opens a field with its name, Enter = renamed.
//   "Delete"    the files; a click = to the bank's trash (Undo in
//                  Browse > USER on the Push brings it back, this session).
// A name another file has, or not allowed: the menu stays, and says why.
// Everything here runs on the UI thread, the one that serves the bank.
#include "../plugin.hpp"
#include "Instrument.hpp"
#ifdef PUSHRACK_APP
#include "AppSpot.hpp"
#endif

#include <functional>
#include <string>

namespace bankmenu {

/// A field of the menu: eight characters, upper case; Enter asks `done`,
/// which says what is wrong ("" = done: the menu closes).
struct NameField : ui::TextField {
	std::function<std::string(const std::string&)> done;
	ui::MenuLabel* why = nullptr;
	void onChange(const ChangeEvent& e) override {
		std::string t = text;
		for (char& c : t)
			if (c >= 'a' && c <= 'z')
				c = static_cast<char>(c - 'a' + 'A');
		if (t.size() > static_cast<size_t>(core::UserBank::kNameLen))
			t.resize(core::UserBank::kNameLen);
		if (t != text) {
			int at = cursor;
			setText(t);
			cursor = selection = std::min(at, static_cast<int>(t.size()));
		}
		ui::TextField::onChange(e);
	}
	void onSelectKey(const SelectKeyEvent& e) override {
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
			std::string wrong = done ? done(text) : "";
			if (wrong.empty()) {
				if (ui::MenuOverlay* o = getAncestorOfType<ui::MenuOverlay>())
					o->requestDelete();
			}
			else if (why)
				why->text = wrong;
			e.consume(this);
		}
		if (!e.getTarget())
			ui::TextField::onSelectKey(e);
	}
};

inline std::string whyNot(int r, const std::string& typed) {
	switch (r) {
		case core::UserBank::kNameTaken: return "Name already taken: " + typed;
		case core::UserBank::kNameBad: return "Characters allowed: A-Z 0-9 - _ + ! # (not CON, NUL...)";
		case core::UserBank::kNameGone: return "This sound is no longer in the bank";
		case core::UserBank::kNameFailed: return "The disk refused";
		default: return "";
	}
}

inline NameField* addField(ui::Menu* menu, const std::string& text) {
	ui::MenuLabel* why = createMenuLabel("Enter = confirm");
	NameField* field = new NameField;
	field->box.size.x = 120.f;
	field->text = text;
	field->placeholder = "8 characters";
	field->why = why;
	menu->addChild(field);
	menu->addChild(why);
	APP->event->setSelectedWidget(field);
	field->selectAll();
	return field;
}

/// The bank's items, after a separator; nothing for an instrument without one.
inline void appendBankMenu(ui::Menu* menu, Instrument* inst) {
	if (!inst || !inst->userFolder())
		return;
	inst->serviceUser();  // the folder known and the list fresh (Push Core may be absent)
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createSubmenuItem("Save into the bank...", "User", [inst](ui::Menu* sub) {
		sub->addChild(createMenuLabel("Name (empty = USER nn):"));
		NameField* f = addField(sub, "");
		f->done = [inst](const std::string& typed) -> std::string {
			int r = inst->userBank_.checkName(typed.c_str(), nullptr);
			if (r != core::UserBank::kNameOk && r != core::UserBank::kNameKept)
				return whyNot(r, typed);
			inst->userBank_.askSaveNamed(r == core::UserBank::kNameOk ? typed.c_str() : "");
			return "";
		};
	}));
	int n = inst->userBank_.count();
	if (n <= 0)
		return;
	menu->addChild(createSubmenuItem("Rename...", "", [inst](ui::Menu* sub) {
		for (int i = 0; i < inst->userBank_.count(); i++) {
			std::string from = inst->userBank_.name(i);
#ifdef PUSHRACK_APP
			// (app) A line: the lists of its page can click it too.
			sub->addChild(createMenuItem(from, "", [inst, from]() {
				appcore::typeWord("Another name for " + from, from, core::UserBank::kNameLen, true, [inst, from](const std::string& typed) -> std::string {
					const int r = inst->userBank_.renameNow(from.c_str(), typed.c_str());
					return r == core::UserBank::kNameOk || r == core::UserBank::kNameKept ? "" : whyNot(r, typed);
				});
			}));
			continue;
#endif
			sub->addChild(createSubmenuItem(from, "", [inst, from](ui::Menu* sub2) {
				NameField* f = addField(sub2, from);
				f->done = [inst, from](const std::string& typed) -> std::string {
					int r = inst->userBank_.renameNow(from.c_str(), typed.c_str());
					return r == core::UserBank::kNameOk || r == core::UserBank::kNameKept ? "" : whyNot(r, typed);
				};
			}));
		}
	}));
	menu->addChild(createSubmenuItem("Delete", "", [inst](ui::Menu* sub) {
		sub->addChild(createMenuLabel("Undo in Browse > User (Push) brings it back"));
		for (int i = 0; i < inst->userBank_.count(); i++) {
			std::string name = inst->userBank_.name(i);
			sub->addChild(createMenuItem(name, "", [inst, name]() { inst->userBank_.deleteNow(name.c_str()); }));
		}
	}));
}

}  // namespace bankmenu
