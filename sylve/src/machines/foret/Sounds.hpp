#pragma once
// FORÊT — the library of the sounds of a track, by instrument (2026-11-03).
// Pure C++17, no Rack dependency (tests/test_foret_sounds.cpp).
//
// The owner: "not the kits by family, each sound: CH, OH, kick, clave". A
// sound is what a track plays: its voice with all its settings (the thirteen
// params of the track, its step-2 block: filter, amp, drive, sends, LFO...),
// its alternate sound, its name. The library of a fine family
// (Families.hpp, SoundFamily: KICK, CLAP, SNARE, CH, OH...) holds
//   - every track sound of the factory kits that is of that instrument, named
//     after its kit ("FOREST" over "808 CH"), deduplicated (the same sound in
//     two kits is listed once, under the first), in the order of Browse's
//     families of kits (FOREST PSY first: the owner's music);
//   - then the bare voices of that instrument (the voice alone at its
//     library defaults, every other setting neutral), in VOICE's order.
// The sounds the owner saved (the User bank, tags "SND <family>") come after
// them, listed by the surface from the bank (PushForet.hpp).
//
// The table is generated from the kit tables (factoryKit()) the first time it
// is asked for, on the UI thread (the surface's constructor asks for it): it
// cannot drift from the kits. The audio thread only reads it. Nothing here is
// saved: a patch never names a sound of the library (a sound loaded is its
// params, as if turned by hand); the order may change with the kits.
#include "Families.hpp"
#include "Kits.hpp"

#include <cstdio>
#include <cstring>
#include <memory>

namespace foret {

/// One sound of the library.
struct SoundItem {
	int8_t family = SF_NONE;
	int8_t kit = -1;    // the factory kit it comes from, -1 = a bare voice
	int8_t track = 0;   // its track in that kit
	int16_t voice = 0;  // the index of VOICE
	char name[9] = {};  // the kit's track name ("HAT C"), or the voice's short name
	char line1[9] = {}; // the display: the kit ("FOREST"), or "VOICE"
	char line2[9] = {}; // the voice ("808 CH"), or the track's name (two of that voice there, a synthesis voice)
	float s[kSoundParams] = {};  // every sound param (TrackParam, then soundFx(TrackFx))
	uint64_t altMask = 0;
	float alt[kLockParams] = {};
	uint8_t drive = 0;  // (v2 styles rythme) its kit's TYPE of DRIVE for that track (core/Drive.hpp; 0 = SOFT)
	bool bare() const { return kit < 0; }
};

constexpr int kSoundItemsMax = kKits * kTracks + kOrderCount;

// --- by machine (2026-11-03, "vide") --------------------------------------------------------
// The same sounds through the machine of their voice (Library.hpp familyOf:
// TR-808, TR-909, CR-78, TR-606, SYNTH, ACOUSTIC), each machine by instrument
// inside (the fine families' order, the library's order in each). The NONE
// voice is no machine: EMPTY, first of every list, stands for it. His sounds
// are a seventh group, MINE (the surface lists it from the bank).
// (lot 2412) After the six of the library, a machine a drum box (boites::kBoxName): DRM1,
// Mini Pops 7, ER-1, DR-110, Pulsar-23, KPR-77, Techstar; then MINE.
constexpr int kSoundCircuits = 6;
constexpr int kSoundMachines = kSoundCircuits + boites::kBoxes;
constexpr int kSoundMine = kSoundMachines;  // the group of his sounds, after the machines
inline const char* soundMachineName(int m) {
	static const char* const names[kSoundCircuits] = {"808", "909", "CR-78", "606", "SYNTH", "ACOUSTIC"};
	return m >= kSoundMine ? "MINE" : m >= kSoundCircuits ? boites::kBoxName[m - kSoundCircuits] : names[m < 0 ? 0 : m];
}
inline const char* soundMachineLong(int m) {
	static const char* const names[kSoundCircuits] = {"TR-808", "TR-909", "CR-78", "TR-606", "SYNTH (FM drum, drum synth)", "ACOUSTIC"};
	return m >= kSoundMine ? "MINE (my sounds)" : m >= kSoundCircuits ? boites::kBoxLong[m - kSoundCircuits] : names[m < 0 ? 0 : m];
}
/// The machine of voice `voice`, -1 = none (NONE).
inline int soundMachineOf(int voice) {
	if (boxOfVoice(voice) >= 0)
		return kSoundCircuits + boxOfVoice(voice);
	int m = familyOf(voice);
	return m < kSoundCircuits ? m : -1;
}

struct SoundLibrary {
	int count = 0;
	SoundItem item[kSoundItemsMax];
	int first[kSoundFamilies + 1] = {};  // where each family starts (the items are sorted by family)
	// By machine: the items of each (indices of item[]), by family inside.
	int machineItem[kSoundItemsMax] = {};
	int machineFirst[kSoundMachines + 1] = {};
	// Where an empty track opens (the sounds of a track, EMPTY highlighted):
	// what that track is in the first kit (FOREST: 1 KICK, 3 CH...).
	int8_t homeFamily[kTracks] = {};
	int8_t homeMachine[kTracks] = {};

	int countOfMachine(int m) const { return m < 0 || m >= kSoundMachines ? 0 : machineFirst[m + 1] - machineFirst[m]; }
	const SoundItem& atMachine(int m, int i) const { return item[machineItem[machineFirst[m] + i]]; }

	int countOf(int f) const { return f < 0 || f >= kSoundFamilies ? 0 : first[f + 1] - first[f]; }
	const SoundItem& at(int f, int i) const { return item[first[f] + i]; }

	/// The sound of voice `voice` alone: its library defaults, every other
	/// setting at its default (what a track of INIT would be before the kit).
	static void bareSound(int voice, SoundItem& it) {
		for (int k = 0; k < kSoundParams; k++)
			it.s[k] = soundParamDef(k).def;
		const lib::InstrumentInfo& info = infoOf(voiceInstrument(voice));
		for (int i = 0; i < lib::kControls; i++)
			it.s[controlParam(i)] = info.init[i];
		it.s[TP_VOICE] = static_cast<float>(voice);
		it.altMask = 0;
		for (float& a : it.alt)
			a = 0.f;
	}
	static bool same(const SoundItem& a, const SoundItem& b) {
		if (a.altMask != b.altMask)
			return false;
		if (a.drive != b.drive)
			return false;  // (v2 styles rythme)
		for (int k = 0; k < kSoundParams; k++)
			if (a.s[k] != b.s[k])
				return false;
		for (int k = 0; k < kLockParams; k++)
			if (((a.altMask >> k) & 1ull) && a.alt[k] != b.alt[k])
				return false;
		return true;
	}

	void build() {
		count = 0;
		auto kitSound = std::make_unique<KitSound>();
		auto pattern = std::make_unique<Pattern>();
		auto all = std::make_unique<SoundLibrary::Pool>();
		int n = 0;
		// The kits' sounds, in the order of Browse's families of kits.
		for (int kf = 0; kf < kKitFamilies; kf++)
			for (int slot = 0; slot < 8; slot++) {
				int k = kKitFamilyKits[kf][slot];
				if (k < 0)
					continue;
				factoryKit(k, *kitSound, *pattern);
				for (int t = 0; t < kTracks; t++) {
					SoundItem& it = all->item[n];
					it = SoundItem();
					for (int s = 0; s < kSoundParams; s++)
						it.s[s] = kitSound->params[soundParam(t, s)];
					it.altMask = kitSound->altMask[t];
					it.drive = kitSound->drive[t];
					for (int s = 0; s < kLockParams; s++)
						it.alt[s] = kitSound->alt[t][s];
					it.voice = static_cast<int16_t>(std::lround(it.s[TP_VOICE]));
					it.kit = static_cast<int8_t>(k);
					it.track = static_cast<int8_t>(t);
					std::snprintf(it.name, sizeof(it.name), "%s", kitSound->names[t]);
					it.family = static_cast<int8_t>(soundFamilyOf(it.name, it.voice));
					bool dup = false;
					for (int j = 0; j < n && !dup; j++)
						dup = same(all->item[j], it);
					if (!dup)
						n++;
				}
			}
		// The bare voices, in VOICE's order.
		for (int i = 0; i < kOrderCount; i++) {  // (ultime) the Basimilus too
			int v = kVoiceOrder[i];
			SoundItem& it = all->item[n];
			it = SoundItem();
			bareSound(v, it);
			it.voice = static_cast<int16_t>(v);
			it.family = static_cast<int8_t>(voiceSoundFamily(v));
			std::snprintf(it.name, sizeof(it.name), "%s", voiceShort(v));
			n++;
		}
		// The display's two words: the kit over the voice; the track's name
		// when the kit has two sounds of the same voice in the family (DJ TONE,
		// DJ SLAP).
		for (int i = 0; i < n; i++) {
			SoundItem& it = all->item[i];
			if (it.bare()) {
				std::snprintf(it.line1, sizeof(it.line1), "VOICE");
				std::snprintf(it.line2, sizeof(it.line2), "%s", it.name);
				continue;
			}
			std::snprintf(it.line1, sizeof(it.line1), "%s", kitName(it.kit));
			bool twin = false;
			for (int j = 0; j < n; j++)
				twin |= j != i && all->item[j].kit == it.kit && all->item[j].family == it.family && all->item[j].voice == it.voice;
			// The two synthesis voices are anything: their track's name says what
			// (ZAP, STAB, BASS), unless it only repeats the family (KICK).
			bool synth = voiceInstrument(it.voice) == lib::ISYN_FM || voiceInstrument(it.voice) == lib::ISYN_DRUM;
			if (synth && std::strcmp(it.name, kSoundFamilyName[it.family]))
				twin = true;
			std::snprintf(it.line2, sizeof(it.line2), "%s", twin ? it.name : voiceShort(it.voice));
		}
		// Sorted by family, the order above kept inside each.
		for (int f = 0; f < kSoundFamilies; f++) {
			first[f] = count;
			for (int i = 0; i < n; i++)
				if (all->item[i].family == f)
					item[count++] = all->item[i];
		}
		first[kSoundFamilies] = count;
		// By machine (the NONE voice is none: EMPTY is its place).
		int mc = 0;
		for (int m = 0; m < kSoundMachines; m++) {
			machineFirst[m] = mc;
			for (int i = 0; i < count; i++)
				if (soundMachineOf(item[i].voice) == m)
					machineItem[mc++] = i;
		}
		machineFirst[kSoundMachines] = mc;
		// The first kit's tracks: where an empty track opens.
		factoryKit(0, *kitSound, *pattern);
		for (int t = 0; t < kTracks; t++) {
			int v = static_cast<int>(std::lround(kitSound->params[soundParam(t, TP_VOICE)]));
			homeFamily[t] = static_cast<int8_t>(soundFamilyOf(kitSound->names[t], v));
			int m = soundMachineOf(v);
			homeMachine[t] = static_cast<int8_t>(m < 0 ? 0 : m);
		}
	}

private:
	struct Pool {
		SoundItem item[kSoundItemsMax];
	};
};

/// The library, built once (UI thread first: the surface's constructor).
inline const SoundLibrary& soundLibrary() {
	static const std::unique_ptr<SoundLibrary> lib = [] {
		auto l = std::make_unique<SoundLibrary>();
		l->build();
		return l;
	}();
	return *lib;
}

/// The panel's words for an item: "FOREST  HAT C  (808 CH)", "808 CH  (the voice alone)".
inline void soundItemText(const SoundItem& it, char* out, size_t size) {
	if (it.bare())
		std::snprintf(out, size, "%s  (the voice only)", it.name);
	else
		std::snprintf(out, size, "%s  %s  (%s)", kitName(it.kit), it.name, voiceShort(it.voice));
}

}  // namespace foret
