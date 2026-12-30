#pragma once
// (réanalyse 4, 2026-11-19) The Rack side of a guest machine (core/Guests.hpp:
// who is a host) and what it gives the machine it sits against, with no cable:
//   * feed(): the four MOD jacks (core/GuestFeed.hpp) — Push Turing, Steps;
//   * notes(): the notes, through the machine's note link (core/NoteLink.hpp,
//     the rules of Push Chords: a cable in the machine's GATE wins, a poly
//     machine adds them to its own keys) — Push Keys;
//   * host(): the machine itself, for a guest that reads it (Push Grain
//     records its sound, core/VoiceBus.hpp).
//
// The neighbour is found again through Rack's expander pointers at every
// sample; only a change costs anything (a dynamic_cast). Nothing allocated.
// Saved in the patch as "guestMod" / "guestNotes" (absent, an old patch: on).
#include "../plugin.hpp"
#include "../core/Guests.hpp"
#include "../core/Instrument.hpp"

#include <atomic>
#include <string>

struct GuestSide {
	int64_t seenL = -2, seenR = -2, hostId = -1;
	Instrument* host_ = nullptr;  // good while an expander still names hostId
	std::atomic<bool> on{true};       // feed the MOD jacks
	std::atomic<bool> notesOn{true};  // play the machine
	std::atomic<const char*> hostName{nullptr};  // the machine next door (displays, menu)
	bool feeding = false, playing = false;
	int noteMode(int set) {
		if (set >= 0) notesOn.store(set != 2, std::memory_order_relaxed);
		return notesOn.load(std::memory_order_relaxed) ? 0 : 2;
	}

	/// The machine this guest (`self`, of model slug `model`) sits against right
	/// now, nullptr = none. Audio thread, once a sample.
	Instrument* host(Module& self, const char* model) {
		Module* l = self.leftExpander.module;
		Module* r = self.rightExpander.module;
		int64_t lid = l ? l->id : -1, rid = r ? r->id : -1;
		if (lid != seenL || rid != seenR) {
			seenL = lid;
			seenR = rid;
			guests::Side ls, rs;
			if (l && l->model) {
				ls.id = lid;
				ls.model = l->model->slug.c_str();
			}
			if (r && r->model) {
				rs.id = rid;
				rs.model = r->model->slug.c_str();
			}
			hostId = guests::hostOf(model, ls, rs);
			Module* h = hostId < 0 ? nullptr : (hostId == lid ? l : r);
			host_ = dynamic_cast<Instrument*>(h);
			hostName.store(host_ ? host_->pushName() : nullptr, std::memory_order_relaxed);
			feeding = playing = false;
		}
		if (!host_ || !((l && l->id == hostId) || (r && r->id == hostId)))
			return nullptr;
		return host_;
	}

	/// The four MOD volts (`v`, bit i of `mask` = volt i given); `tag`: a string
	/// literal for the machine's displays.
	void feed(Module& self, const char* model, const float* v, uint8_t mask, const char* tag) {
		Instrument* h = host(self, model);
		if (!h)
			return;
		if (!on.load(std::memory_order_relaxed)) {
			if (feeding)
				h->guestFeed.drop(self.id);
			feeding = false;
			return;
		}
		feeding = h->guestFeed.write(self.id, v, mask, tag);
	}
	/// The notes of this sample, to a machine that takes notes (linkVoices() >
	/// 0: CANOPEE, RACINE, BRUME...). A mono machine gets the last note (role
	/// Lead), a poly one the chord. False: nothing played (no such machine, off,
	/// or another driver has it).
	/// `mono`: what a mono machine plays (the last note on channel 0), nullptr = `f`.
	bool notes(Module& self, const char* model, int64_t frame, const core::NoteFrame& f, const char* tag,
	           const core::NoteFrame* mono = nullptr) {
		Instrument* h = host(self, model);
		if (!h)
			return false;
		int voices = h->linkVoices();
		if (voices <= 0)
			return false;
		if (!notesOn.load(std::memory_order_relaxed)) {
			if (playing)
				h->noteLink.drop(self.id);
			playing = false;
			return false;
		}
		const core::NoteFrame& sent = voices > 1 || !mono ? f : *mono;
		playing = h->noteLink.write(frame, self.id, sent, voices > 1 ? core::NoteLink::Chords : core::NoteLink::Lead, tag);
		return playing;
	}
	/// The machine fed now, nullptr = none (any thread).
	const char* fed() const { return on.load(std::memory_order_relaxed) ? hostName.load(std::memory_order_relaxed) : nullptr; }
	const char* hostNow() const { return hostName.load(std::memory_order_relaxed); }

	void toJson(json_t* rootJ) const {
		json_object_set_new(rootJ, "guestMod", json_boolean(on.load(std::memory_order_relaxed)));
		json_object_set_new(rootJ, "guestNotes", json_boolean(notesOn.load(std::memory_order_relaxed)));
	}
	void fromJson(json_t* rootJ) {
		json_t* gm = json_object_get(rootJ, "guestMod");
		on.store(!gm || json_is_true(gm), std::memory_order_relaxed);
		json_t* gn = json_object_get(rootJ, "guestNotes");
		notesOn.store(!gn || json_is_true(gn), std::memory_order_relaxed);
	}
	/// The context menu: whose guest it is, and a switch. `what`: what the
	/// switch gives the machine; `mod`: the MOD feed (else the notes).
	void menu(Menu* menu, const char* what, bool mod = true) {
		const char* h = hostName.load(std::memory_order_relaxed);
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel(h ? std::string("Guest of ") + h + " (no cable)"
		                                 : std::string("Guest: put it right next to one of the nine machines")));
		std::atomic<bool>* flag = mod ? &on : &notesOn;
		menu->addChild(createBoolMenuItem(what, "", [flag]() { return flag->load(std::memory_order_relaxed); },
		                                  [flag](bool v) { flag->store(v, std::memory_order_relaxed); }));
	}
};
