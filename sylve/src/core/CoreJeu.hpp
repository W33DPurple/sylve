#pragma once
// (2026-11-17, SONS3 jeu) Push Core's side of TUNING and HUMAN. Pure C++17,
// no Rack dependency (tests/test_jeu.cpp); the patch, the menus and the
// Scala folder are in core/JeuRack.hpp.
//
// SCALES page (Push Core, Scales): the encoders 1-2 stay MOOD and ROOT;
//   enc 3  TUNING   the tunings (core/Tuning.hpp), a click each; Shift = the
//                   tuning and the mood it fits; Delete held = 12-TET
//   enc 4  HUMAN    the rack's amount (0..100 %, 1 % a click); Delete = 0
//   enc 5  <MACHINE> the focused machine's own HUMAN: RACK (follows enc 4),
//                   then 0..100 %; Delete = RACK
//   pads row 6 (the one under the moods): the eight families (EQUAL JUST EDO
//                   MAQAM MAKAM RAGA GAMELAN SCALA), a press = the next
//                   tuning of that family; Shift = with its mood
//   pads rows 4-5 (the twelve keys from the root) show the tuning: a key of
//                   the mood more than 5 cents flat is blue, sharp is orange,
//                   a quarter tone (35 cents and more) the strong colour
// A rack scene's KEY & TEMPO page (Session: a scene held + Scales): enc 5
//   TUNING of the scene (KEEP, then the tunings; Delete = KEEP), taken when
//   the scene lands, as its key.
// The tuning plays at once (no bar to wait for: a key change waits, a
// tuning moves notes already in the key).
#include "Feel.hpp"
#include "ScenePages.hpp"
#include "Tuning.hpp"
#include "../push/Push1.hpp"
#include "../theory/Theory.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace corejeu {

using core::tuning::kKeyLen;

/// The pad row of the families on the Scales page (row 6 from the bottom).
constexpr int kFamilyRow = push::kPadRows - 2;
constexpr int kEncTuning = 2, kEncHuman = 3, kEncMachine = 4;
constexpr int kSceneEncTuning = 4;  // on a scene's KEY & TEMPO page

struct CoreJeu {
	int tuning = 0;                      // the index that plays (core::tuning list)
	char tuningKey[kKeyLen] = "equal";   // its key in the patch (kept when a file is missing)
	float rackHuman = 0.f;               // the rack's HUMAN, 0..1
	bool humanStyle = false;             // (lot1512 son, 5) HUMAN BY STYLE (Shift + HUMAN), off by default
	int8_t sceneTuning[session::kScenes];      // -1 = KEEP
	char sceneKey[session::kScenes][kKeyLen];  // the scene's tuning by key ("" = KEEP)
	int published = -1;                  // what Live has from us (-1 = nothing)
	uint32_t sclSeen = 0;                // the Scala files counted when the keys were resolved
	bool missing = false;                // a saved Scala file was not found (the display says it)
	// What the panel's menu asks (UI thread), taken by publish() on the audio thread.
	std::atomic<int> askTuning{-1};
	std::atomic<float> askHuman{-1.f};

	CoreJeu() { reset(); }
	void reset() {
		tuning = 0;
		std::snprintf(tuningKey, sizeof(tuningKey), "equal");
		rackHuman = 0.f;
		humanStyle = false;  // (lot1512 son, 5)
		for (int n = 0; n < session::kScenes; n++) {
			sceneTuning[n] = -1;
			sceneKey[n][0] = 0;
		}
		missing = false;
		published = -1;  // publish again
	}

	// --- what plays ----------------------------------------------------------------
	void setTuning(int i) {
		int n = core::tuning::total();
		tuning = i < 0 ? 0 : (i >= n ? n - 1 : i);
		std::snprintf(tuningKey, sizeof(tuningKey), "%s", core::tuning::keyOf(tuning));
		missing = false;
	}
	/// A saved key: its index, or 12-TET while the file is not there (the key is kept).
	void setTuningKey(const char* key) {
		int i = core::tuning::indexOf(key);
		if (i >= 0) {
			setTuning(i);
			return;
		}
		tuning = 0;
		std::snprintf(tuningKey, sizeof(tuningKey), "%s", key ? key : "equal");
		missing = true;
	}
	/// Primary Core, at every sample: Live and the rack's HUMAN follow. Cheap
	/// when nothing changed. A Scala file read since (a key that waited for
	/// it) is taken here.
	void publish() {
		int at = askTuning.exchange(-1, std::memory_order_acq_rel);
		if (at >= 0 && at < core::tuning::total())
			setTuning(at);
		float ah = askHuman.exchange(-1.f, std::memory_order_acq_rel);
		if (ah >= 0.f)
			rackHuman = ah > 1.f ? 1.f : ah;
		uint32_t s = static_cast<uint32_t>(core::tuning::scl().size());
		if (s != sclSeen) {
			sclSeen = s;
			if (missing)
				setTuningKey(tuningKey);
			for (int n = 0; n < session::kScenes; n++)
				if (sceneKey[n][0] && sceneTuning[n] < 0) {
					int i = core::tuning::indexOf(sceneKey[n]);
					if (i >= 0)
						sceneTuning[n] = static_cast<int8_t>(i);
				}
		}
		if (published != tuning) {
			core::tuning::live().publish(tuning);
			published = tuning;
		}
		core::feel::rack().amount.store(rackHuman, std::memory_order_relaxed);
		core::feel::rack().byStyle.store(humanStyle, std::memory_order_relaxed);  // (lot1512 son, 5)
	}
	/// This Core goes (it published): 12-TET and no HUMAN for the machines.
	void release() {
		if (published < 0)
			return;
		core::tuning::live().publish(0);
		core::feel::rack().amount.store(0.f, std::memory_order_relaxed);
		core::feel::rack().byStyle.store(false, std::memory_order_relaxed);  // (lot1512 son, 5)
		published = -1;
	}

	// --- the Scales page --------------------------------------------------------------
	/// An encoder of the Scales page (0-based). True: ours. `moodAsk` >= 0:
	/// Core asks that mood (Shift + TUNING). `feel`: the focused machine's (or null).
	bool scalesTurn(int enc, int delta, bool shift, bool del, core::feel::Setting* feel, int& moodAsk) {
		moodAsk = -1;
		int step = delta > 0 ? 1 : (delta < 0 ? -1 : 0);
		if (enc == kEncTuning) {
			if (del)
				setTuning(0);
			else if (step != 0) {
				int n = core::tuning::total();
				setTuning(((tuning + step) % n + n) % n);
				if (shift)
					moodAsk = core::tuning::moodOf(tuning);
			}
			return true;
		}
		if (enc == kEncHuman) {
			if (shift && !del) {  // (lot1512 son, 5) Shift + HUMAN: BY STYLE on (right) / off (left)
				if (step != 0)
					humanStyle = step > 0;
				return true;
			}
			if (del)
				rackHuman = 0.f;
			else {
				int p = static_cast<int>(std::lround(rackHuman * 100.f)) + delta;
				rackHuman = p < 0 ? 0.f : (p > 100 ? 1.f : static_cast<float>(p) / 100.f);
			}
			return true;
		}
		if (enc == kEncMachine) {
			if (feel) {
				if (del)
					feel->own.store(core::feel::Setting::kRack, std::memory_order_relaxed);
				else
					feel->turn(delta);
			}
			return true;
		}
		return false;
	}
	/// A pad of the Scales page. True: ours.
	bool scalesPad(int row, int col, bool shift, int& moodAsk) {
		moodAsk = -1;
		if (row != kFamilyRow || col < 0 || col >= core::tuning::F_COUNT)
			return false;
		int from = core::tuning::familyOf(tuning) == col ? tuning : -1;
		int i = core::tuning::nextInFamily(col, from);
		if (i >= 0) {
			setTuning(i);
			if (shift)
				moodAsk = core::tuning::moodOf(i);
		}
		return true;
	}
	/// The words of the tuning ("RAST  fits Bright").
	void tuningText(char* out, size_t size) const {
		if (missing) {
			std::snprintf(out, size, "%s missing", tuningKey);
			return;
		}
		int m = core::tuning::moodOf(tuning);
		if (m >= 0)
			std::snprintf(out, size, "%s fits %s", core::tuning::nameOf(tuning), theory::mood(m).name);
		else
			std::snprintf(out, size, "%s", core::tuning::nameOf(tuning));
	}
	/// What the Scales page shows of ours (Core draws its own first). `S`: a
	/// surface or a canvas (setPad, setColumn, setBlock).
	template <typename S>
	void drawScales(S& s, int root, int moodIdx, const char* machine, const core::feel::Setting* feel) const {
		const theory::Scale& sc = theory::mood(moodIdx);
		const core::tuning::Live& lv = core::tuning::live();
		// The twelve keys (rows 4-5 from the bottom, as Core draws them): the tuning's colours.
		if (lv.on()) {
			for (int k = 0; k < 12; k++) {
				if (!theory::inScale(sc, root, root + k) || k == 0)
					continue;
				float d = lv.deviation(k);
				if (std::fabs(d) < 5.f)
					continue;
				bool strong = std::fabs(d) >= 35.f;
				push::PushColor c = d < 0.f ? (strong ? push::PushColor::Blue : push::PushColor::Sky)
				                            : (strong ? push::PushColor::Orange : push::PushColor::Amber);
				s.setPad(k < 8 ? 4 : 3, k < 8 ? k : k - 8, c);
			}
		}
		// The families.
		int fam = core::tuning::familyOf(tuning);
		for (int f = 0; f < core::tuning::F_COUNT; f++) {
			bool has = f != core::tuning::F_SCALA || core::tuning::scl().size() > 0;
			push::PushColor c = !has ? push::PushColor::Off : (f == fam ? push::PushColor::Turquoise : push::PushColor::TurquoiseDark);
			s.setPad(kFamilyRow, f, c);
		}
		char buf[24];
		s.setColumn(1, kEncTuning, "Tuning");
		s.setColumn(2, kEncTuning, missing ? "missing" : core::tuning::nameOf(tuning));
		s.setColumn(1, kEncHuman, "Human");
		std::snprintf(buf, sizeof(buf), humanStyle ? "%d%%STYL" : "%d%%", static_cast<int>(std::lround(rackHuman * 100.f)));  // (lot1512 son, 5)
		s.setColumn(2, kEncHuman, buf);
		if (feel) {
			std::snprintf(buf, sizeof(buf), "%.5s hum", machine ? machine : "");
			s.setColumn(1, kEncMachine, buf);
			int p = feel->ownPercent();
			if (p < 0)
				std::snprintf(buf, sizeof(buf), "RACK");
			else
				std::snprintf(buf, sizeof(buf), "%d%%", p);
			s.setColumn(2, kEncMachine, buf);
		}
		// Line 1, block 2 (the mode's name): the tuning when one plays.
		if (tuning != 0 || missing) {
			tuningText(buf, sizeof(buf));
			s.setBlock(0, 2, buf);
		}
	}

	// --- a rack scene's tuning ------------------------------------------------------------
	void sceneSet(int n, int i) {
		if (!session::validScene(n))
			return;
		sceneTuning[n] = static_cast<int8_t>(i);
		if (i < 0)
			sceneKey[n][0] = 0;
		else
			std::snprintf(sceneKey[n], kKeyLen, "%s", core::tuning::keyOf(i));
	}
	/// Encoder 5 of a scene's KEY & TEMPO page: KEEP, then the tunings.
	void sceneTurn(int n, int delta, bool del) {
		if (!session::validScene(n))
			return;
		if (del) {
			sceneSet(n, -1);
			return;
		}
		int total = core::tuning::total();
		int i = sceneTuning[n] + (delta > 0 ? 1 : (delta < 0 ? -1 : 0));
		sceneSet(n, i < -1 ? -1 : (i >= total ? total - 1 : i));
	}
	void sceneText(int n, char* out, size_t size) const {
		if (!session::validScene(n) || (sceneTuning[n] < 0 && !sceneKey[n][0]))
			std::snprintf(out, size, "keep");
		else if (sceneTuning[n] < 0)
			std::snprintf(out, size, "missing");
		else
			std::snprintf(out, size, "%s", core::tuning::nameOf(sceneTuning[n]));
	}
	template <typename C>
	void drawScene(C& cv, int n) const {
		char buf[24];
		cv.setColumn(1, kSceneEncTuning, "TUNING");
		sceneText(n, buf, sizeof(buf));
		cv.setColumn(2, kSceneEncTuning, buf);
		cv.setColumn(1, kSceneEncTuning + 1, "");
		cv.setColumn(2, kSceneEncTuning + 1, "");
	}
	/// Scene `n` landed: its tuning plays (true: it changed).
	bool landScene(int n) {
		if (!session::validScene(n) || sceneTuning[n] < 0 || sceneTuning[n] == tuning)
			return false;
		setTuning(sceneTuning[n]);
		return true;
	}
	/// Scenes `a` and `b` swap or copy (Core's Duplicate + scene + scene).
	void sceneCopy(int from, int to) {
		if (!session::validScene(from) || !session::validScene(to))
			return;
		sceneTuning[to] = sceneTuning[from];
		std::memcpy(sceneKey[to], sceneKey[from], kKeyLen);
	}
};

}  // namespace corejeu
