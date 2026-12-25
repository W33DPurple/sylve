#pragma once
// (corrmod, 24/12) THE UNDO OF THE MODULATION that no machine kept: the common
// pages of MOD (core/ModPages.hpp: LFO 2 / 3, ENV, ROUTES, CURVE, ALL, MACRO,
// AMP, PITCH, SOUND, FOLLOW, FIND) and, on a machine whose own Undo does not hold
// its routes (ATELIER, LISIERE), the links MOD, LEARN and the jacks make.
// Before: Undo there took back the machine's last action (a GEN) and the turn
// stayed. Pure C++17, no Rack (Instrument drives it, on the audio thread; no
// allocation).
//
// An entry = the settings before a gesture (the turns of one control, or of one
// hold of MOD). The order with the machine's own Undo is kept by counting: `at` =
// how many entries the machine had kept (Instrument::undoStamp) and not taken back
// when the gesture was made. Undo takes ours back when nothing newer is the
// machine's, else the machine takes its own; Shift + Undo gives ours again.
#include "ModPages.hpp"

#include <cstdint>
#include <cstdio>

namespace core {

/// What the player set in a ModIn: the settings only (the phases, the envelopes
/// run on: an Undo makes no jump there).
struct ModKept {
	ModAssign a;
	int lfo2 = 0, lfo3 = 0, times = 0, link = 0, velFrom = 0, noteEnv = 0, noteLfo = 0;
	AmpFollow amp[kAmpFollowers];
	float macro[kMachineMacros] = {}, macroAmt[kMachineMacros] = {};
	int8_t macroSrc[kMachineMacros] = {};
	uint8_t sceneSet[ModSources::kMacroScenes] = {}, stepSet[ModSources::kMacroSteps] = {};
	float scene[ModSources::kMacroScenes][kMachineMacros] = {}, step[ModSources::kMacroSteps][kMachineMacros] = {};
	int penvDecay = 0, penvCurve = 0;
	float penvSemis = 0.f;
	SoundStage stage;
	int follow[5] = {};

	void take(const ModIn& m) {
		const ModSources& s = m.src;
		a = m.a;
		lfo2 = s.lfo2.pack();
		lfo3 = s.lfo3.pack();
		times = s.packTimes();
		link = s.link;
		velFrom = s.velFrom;
		noteEnv = s.note1.packEnv();  // (parnote)
		noteLfo = s.note1.packLfo();
		for (int k = 0; k < kAmpFollowers; k++)
			amp[k].settingsFrom(s.amp[k]);
		std::memcpy(macro, s.macro, sizeof(macro));
		std::memcpy(macroAmt, s.macroAmt, sizeof(macroAmt));
		std::memcpy(macroSrc, s.macroSrc, sizeof(macroSrc));
		std::memcpy(sceneSet, s.macroSceneSet, sizeof(sceneSet));
		std::memcpy(stepSet, s.macroStepSet, sizeof(stepSet));
		std::memcpy(scene, s.macroScene, sizeof(scene));
		std::memcpy(step, s.macroStepVal, sizeof(step));
		penvDecay = s.penvDecay;
		penvCurve = s.penvCurve;
		penvSemis = s.penvSemis;
		stage.settingsFrom(m.stage);
		const int f[5] = {m.followFrom, m.followOct, m.followSemi, m.followDelay, m.followCond};
		std::memcpy(follow, f, sizeof(follow));
	}
	bool same(const ModKept& b) const {
		for (int k = 0; k < kAmpFollowers; k++)
			if (amp[k].from != b.amp[k].from || amp[k].pack() != b.amp[k].pack())
				return false;
		return a.same(b.a) && lfo2 == b.lfo2 && lfo3 == b.lfo3 && times == b.times && link == b.link && velFrom == b.velFrom && noteEnv == b.noteEnv && noteLfo == b.noteLfo
		    && !std::memcmp(macro, b.macro, sizeof(macro)) && !std::memcmp(macroAmt, b.macroAmt, sizeof(macroAmt))
		    && !std::memcmp(macroSrc, b.macroSrc, sizeof(macroSrc)) && !std::memcmp(sceneSet, b.sceneSet, sizeof(sceneSet))
		    && !std::memcmp(stepSet, b.stepSet, sizeof(stepSet)) && !std::memcmp(scene, b.scene, sizeof(scene))
		    && !std::memcmp(step, b.step, sizeof(step)) && penvDecay == b.penvDecay && penvCurve == b.penvCurve && penvSemis == b.penvSemis
		    && stage.from == b.stage.from && stage.pack() == b.stage.pack() && !std::memcmp(follow, b.follow, sizeof(follow));
	}
	void put(ModIn& m) const {
		ModSources& s = m.src;
		m.a = a;
		if (s.lfo2.pack() != lfo2)
			s.lfo2.unpack(lfo2);
		if (s.lfo3.pack() != lfo3)
			s.lfo3.unpack(lfo3);
		s.unpackTimes(times);
		s.link = link;
		s.velFrom = velFrom;
		s.note1.unpack(noteEnv, noteLfo);
		for (int k = 0; k < kAmpFollowers; k++)
			s.amp[k].settingsFrom(amp[k]);
		std::memcpy(s.macro, macro, sizeof(macro));
		std::memcpy(s.macroAmt, macroAmt, sizeof(macroAmt));
		std::memcpy(s.macroSrc, macroSrc, sizeof(macroSrc));
		std::memcpy(s.macroSceneSet, sceneSet, sizeof(sceneSet));
		std::memcpy(s.macroStepSet, stepSet, sizeof(stepSet));
		std::memcpy(s.macroScene, scene, sizeof(scene));
		std::memcpy(s.macroStepVal, step, sizeof(step));
		s.penvDecay = penvDecay;
		s.penvCurve = penvCurve;
		s.penvSemis = penvSemis;
		m.stage.settingsFrom(stage);
		m.followFrom = follow[0];
		m.followOct = follow[1];
		m.followSemi = follow[2];
		m.followDelay = follow[3];
		m.followCond = follow[4];
	}
};

struct ModUndo {
	static constexpr int kDeep = 8;
	static constexpr double kRunSeconds = 1.2;  // the turns of one control closer than this = one entry
	struct Entry {
		ModKept kept;
		char what[24] = {};
		int64_t at = 0;
	};
	Entry undo[kDeep], redo[kDeep];
	int nUndo = 0, nRedo = 0;
	int64_t clock = 0;       // the machine's entries kept, less those it took back
	uint32_t stampSeen = 0;
	bool primed = false;
	int runKey = -1;
	double runAt = -1e9;
	uint32_t serial = 0;     // one more an entry of ours, an Undo or a redo of it (as the machine's: core::UndoPlace)

	/// The machine's Undo now: what it kept since the last look is newer than ours.
	void see(uint32_t stamp) {
		if (primed && stamp != stampSeen) {
			clock += static_cast<int32_t>(stamp - stampSeen);
			nRedo = 0;
			runKey = -1;
		}
		stampSeen = stamp;
		primed = true;
	}
	/// The turn `key` begins a new entry (another control, or a pause).
	bool begins(int key, double now) const { return key != runKey || now - runAt > kRunSeconds || now < runAt; }
	/// The turn of `key` was made: `before` = the settings before it.
	void made(int key, double now, const ModKept& before, const char* what, bool held = false) {
		// `held`: a hold of MOD, one entry however long
		if (held ? key != runKey : begins(key, now)) {
			if (nUndo == kDeep) {
				for (int i = 1; i < kDeep; i++)
					undo[i - 1] = undo[i];
				nUndo--;
			}
			Entry& e = undo[nUndo++];
			e.kept = before;
			e.at = clock;
			std::snprintf(e.what, sizeof(e.what), "%s", what && what[0] ? what : "MOD");
			nRedo = 0;
			serial++;
		}
		runKey = key;
		runAt = now;
	}
	bool ours() const { return nUndo > 0 && undo[nUndo - 1].at >= clock; }
	bool oursAgain() const { return nRedo > 0 && redo[nRedo - 1].at == clock; }
	/// Undo: ours back. nullptr = the machine's is newer (or there is none).
	const char* back(ModIn& m) {
		if (!ours())
			return nullptr;
		Entry& e = undo[--nUndo];
		Entry& r = redo[nRedo < kDeep ? nRedo++ : kDeep - 1];
		r.kept.take(m);
		r.at = clock;
		std::snprintf(r.what, sizeof(r.what), "%s", e.what);
		e.kept.put(m);
		runKey = -1;
		serial++;
		return r.what;
	}
	/// Shift + Undo: ours again.
	const char* again(ModIn& m) {
		if (!oursAgain())
			return nullptr;
		Entry& r = redo[--nRedo];
		Entry& e = undo[nUndo < kDeep ? nUndo++ : kDeep - 1];
		e.kept.take(m);
		e.at = clock;
		std::snprintf(e.what, sizeof(e.what), "%s", r.what);
		r.kept.put(m);
		runKey = -1;
		serial++;
		return e.what;
	}
	/// The machine took one of its own back (Undo) or gave it again (Shift + Undo).
	void machineDid(bool redone, uint32_t stamp) {
		if (nUndo > 0 || nRedo > 0)
			clock += redone ? 1 : -1;
		stampSeen = stamp;
		runKey = -1;
	}
	void clear() {
		nUndo = nRedo = 0;
		runKey = -1;
	}
};

}  // namespace core
