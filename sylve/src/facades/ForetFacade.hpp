#pragma once
// The panel of Push FORÊT (instruments/Foret.cpp includes this file after the
// module, in its own translation unit).
//
// (2026-11-19, CERNES) Drawn in the CERNES look (src/core/CHARTE_CERNES.md,
// facades/Look.hpp): an umber wood, amber resin, pines in the title band, the
// brand disc with two rings (FORET is the second layer of the forest). 98 HP
// (80 before). The layout was thought again around what one looks at and
// touches while playing:
//
//   the pattern screen   (top left, the largest thing) the 64 steps of the
//                        track chosen as discs (size = velocity, colour = the
//                        track's), four rows of sixteen; its name big in its
//                        colour and its voice on the first line (a click = the
//                        voices), the pattern, the mode, the length, REC / FILL
//                        / MORPH; what the step under the mouse holds replaces
//                        that line. At its right the eight tracks at once, a
//                        row each (light, name, M, S, their 64 steps): click =
//                        select, right click = the voices. (The column of the
//                        sequencer at the right is gone into it.)
//   the keys             under the screen: the eight scenes (the grammar of
//                        every machine: facades/Editor.hpp EditorScenes), the
//                        row of Clip as keys with their word under them (PAGE,
//                        LENGTH, EUCLID, ROTATE, DOUBLE, FILL held), the ENERGY
//                        gauge (the touch strip)
//   the bay              (top right) every jack: MOD IN 1-4 (target under the
//                        jack, AMOUNT under it), CV OUT 1-2 (source under the
//                        jack), MIX L / R and TRIG; the tracks' OUT 1-8 in their
//                        colours. An output wears two rings of resin.
//   the editor           (bottom left, magnified 1.3: its words at 10.4 px)
//                        everything the Push sets (facades/Editor.hpp)
//   the strips           (bottom right) a console: eight tracks and MASTER; a
//                        strip = its light and name (a click = select), its
//                        voice (a click = the voices), its waveform (right
//                        click = its insert), its meter, LEVEL (the big trunk),
//                        PAN, M, S. MASTER: its knob, the meter, the insert of
//                        the master bus.
//
// The lines of help of the panel went into the tooltips and "How to play"; the
// ids of the params and the jacks did not change (the cables of a patch stay).
// What moved, gesture by gesture: RAPPORT_CERNES.md.
//
// The mouse does what the Push does (the owner's ask: "clickable on VCV as on
// the Push"). The 64 steps of the screen: click = a hit at 100 / erased,
// Shift + click = soft (40) / back to 100, Alt + click = the last step, the
// wheel = the velocity, a right click = the menu of the step (velocity,
// accent, probability, condition, ratchet, micro-timing, its locks to see and
// take off, erase). Every edit is a request (pushforet::PanelAsk) the audio
// thread takes, with its entry of FORET's Undo: nothing is written from the UI
// thread. Everything live reads what the audio thread publishes (Surface::shown,
// the scope rings of the engine: atomics).
#include "../core/ScenePages.hpp"  // (patterns32) the scene cells = the rack page shown
#include "Editor.hpp"
#include "Facade.hpp"
#include "FindSound.hpp"
#include "InsertMenu.hpp"
#include "LiveMenu.hpp"
#include "ModMenu.hpp"
#include "StepCard.hpp"
#include "PatternButton.hpp"
#include "../core/Bars.hpp"
#include "StepCopy.hpp"
#include "StepDrag.hpp"
#include "Look.hpp"  // (2026-11-19, CERNES)

#include <osdialog.h>

namespace {

typedef Foret M;
using foret::kTracks;
using foret::kSteps;
namespace G = cernes::foretGeom;

const float kPanelWidth = G::kW;

inline const cernes::Identity& foretId() { return cernes::identity(cernes::kIdForet); }
inline NVGcolor resin(float a = 1.f) { return cernes::rgb(foretId().resin, a); }

NVGcolor hueOf(int t, float alpha = 1.f) {
	uint32_t rgb = push::paletteRgb(pushforet::kTrackHue[t < 0 ? 0 : t % kTracks]);
	return nvgRGBA((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, static_cast<unsigned char>(255.f * clamp(alpha, 0.f, 1.f)));
}
NVGcolor rgbOf(push::PushColor c, float alpha = 1.f) {
	uint32_t rgb = push::paletteRgb(c);
	return nvgRGBA((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, static_cast<unsigned char>(255.f * clamp(alpha, 0.f, 1.f)));
}
float stripX(int t) { return G::kStripX + G::kStripW * t; }

static const char* const kDemoNames[kTracks] = {"KICK", "CLAP", "HAT C", "HAT O", "WOOD", "CLAVE", "SHAKER", "ZAP"};

// The keys under the screen: x of each tool key (the row of Clip, b = 0..7).
inline float toolX(int b) {
	// PAGE < >, LENGTH - +: two small keys a pair; EUCLID, ROTATE, DOUBLE, FILL wider.
	static const float x[push::kRowButtons] = {G::kToolX, G::kToolX + 34.f, G::kToolX + 82.f, G::kToolX + 116.f,
	                                            G::kToolX + 164.f, G::kToolX + 222.f, G::kToolX + 280.f, G::kToolX + 338.f};
	return x[b < 0 ? 0 : b % push::kRowButtons];
}
inline float toolW(int b) { return b < 4 ? G::kToolSmallW : G::kToolW; }

// --- the plate (once, in a framebuffer) -----------------------------------------------------------

void paintPanel(NVGcontext* vg, Vec size) {
	using namespace cernes;
	const Identity& id = foretId();
	plate(vg, size.x, size.y, id);
	header(vg, size.x, id, "eight tracks  \xC2\xB7  drum machine");

	// The pattern screen, the divider between the track chosen and the eight tracks.
	well(vg, G::kScreenX, G::kScreenY, G::kScreenW, G::kScreenH, 7.f);
	vline(vg, G::kScreenX + G::kTracksX - 12.f, G::kScreenY + 10.f, G::kScreenY + G::kScreenH - 10.f, ink(0.08f));

	// The words under the keys.
	const float ly = G::kKeyLabelY;
	sectionCentered(vg, G::kSceneX, G::kSceneX + 7 * G::kScenePitch + G::kSceneW, ly, "SCENES");
	text(vg, (toolX(0) + toolX(1) + toolW(1)) / 2.f, ly, "PAGE", kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, (toolX(2) + toolX(3) + toolW(3)) / 2.f, ly, "LENGTH", kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	static const char* const tools[4] = {"EUCLID", "ROTATE", "DOUBLE", "FILL"};
	for (int k = 0; k < 4; k++)
		text(vg, toolX(4 + k) + toolW(4 + k) / 2.f, ly, tools[k], kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, G::kEnergyX, ly, "ENERGY", kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);

	// The bay: MOD IN, CV OUT, MIX; the tracks' OUT.
	const float bx0 = G::kBayX, c0 = G::bayCol(0);
	zone(vg, bx0, cernes::kTop, G::kBayW, G::kOutJackY + 18.f - cernes::kTop, 7.f, 0.03f);
	sectionCentered(vg, bx0 + 8.f, bx0 + 4 * G::kBayPitch - 6.f, G::kBayTitleY, "MOD IN");
	sectionCentered(vg, bx0 + 4 * G::kBayPitch + 6.f, bx0 + 6 * G::kBayPitch - 6.f, G::kBayTitleY, "CV OUT", alpha(resin(), 0.9f));
	sectionCentered(vg, bx0 + 6 * G::kBayPitch + 6.f, bx0 + 8 * G::kBayPitch - 8.f, G::kBayTitleY, "MIX", alpha(resin(), 0.9f));
	char n[8];
	for (int i = 0; i < 4; i++) {
		std::snprintf(n, sizeof(n), "%d", i + 1);
		text(vg, G::bayCol(i) - 20.f, G::kBayJackY - 8.f, n, kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	for (int o = 0; o < 2; o++) {
		std::snprintf(n, sizeof(n), "%d", o + 1);
		text(vg, G::bayCol(4 + o) - 20.f, G::kBayJackY - 8.f, n, kFontSection, resin(0.9f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}
	text(vg, G::bayCol(6), G::kBayLabelY, "L", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, G::bayCol(7), G::kBayLabelY, "R", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, (G::bayCol(6) + G::bayCol(7)) / 2.f, G::kBayTrimY + 22.f, "TRIG", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	text(vg, (c0 + G::bayCol(3)) / 2.f, G::kBayTrimY + 22.f, "AMOUNT", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, kSectionSpacing);
	sectionCentered(vg, bx0 + 8.f, bx0 + G::kBayW - 8.f, G::kOutTitleY, "TRACK OUT");
	for (int t = 0; t < kTracks; t++) {
		std::snprintf(n, sizeof(n), "%d", t + 1);
		text(vg, G::bayCol(t), G::kOutNumY, n, kFontLabel, hueOf(t), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}

	// The editor's well.
	well(vg, G::kEditorX, G::kRowY, G::kEditorW, G::kRowH3, 7.f);

	// The strips: a tint each, the track's colour on top; MASTER apart.
	for (int t = 0; t < G::kStrips; t++) {
		float x = stripX(t);
		zone(vg, x + 2.f, G::kRowY, G::kStripW - 4.f, G::kRowH3, 6.f, t == kTracks ? 0.055f : 0.035f);
		if (t < kTracks)
			rrect(vg, x + 10.f, G::kRowY + 1.f, G::kStripW - 20.f, 2.f, 1.f, hueOf(t, 0.85f));
		else
			rrect(vg, x + 10.f, G::kRowY + 1.f, G::kStripW - 20.f, 2.f, 1.f, resin(0.9f));
	}
	text(vg, stripX(kTracks) + G::kStripW / 2.f, G::kRowY + 13.f, "MASTER", kFontSection, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, kSectionSpacing);
}

// --- the mouse: requests to the audio thread (pushforet::PanelAsk) ---------------------------

void ask(M* m, uint8_t kind, int track, int step = -1, int a = 0, bool shift = false) {
	if (!m)
		return;
	pushforet::PanelAsk q;
	q.kind = kind;
	q.track = static_cast<int8_t>(track);
	q.step = static_cast<int8_t>(step);
	q.a = static_cast<int16_t>(a);
	q.shift = shift;
	m->surface_.panelAsks.push(q);
}
/// The mouse chooses a track: the steps go to it, and the editor of the panel with them. (The editor's own
/// 1-8 move the editor only; the Push's choice moves the editor only when it follows.)
void pickTrack(M* m, int t) {
	if (!m)
		return;
	ask(m, pushforet::PK_SELECT, t);
	m->surface_.editor.panelElement.store(t, std::memory_order_relaxed);
}
int shownTrack(M* m) { return m ? clamp(m->surface_.shown.track.load(std::memory_order_relaxed), 0, kTracks - 1) : 0; }
int voiceOf(M* m, int t) { return m ? static_cast<int>(std::lround(m->params[foret::trackParam(t, foret::TP_VOICE)].getValue())) : 0; }

/// The sounds of a track by instrument (Sounds.hpp, 2026-11-03: KICK, CLAP,
/// SNARE, CH, OH, CYMBAL ...): the family of the track's sound first, open
/// (the kits' sounds named after their kit, the bare voices, then his own),
/// then every family a submenu; "Save this sound" (into the bank, in its
/// family); the voice alone (it changes VOICE only, the settings stay), by
/// family of voices as before. A click loads the whole sound (Undo takes it back).
/// (2026-11-03, "vide") EMPTY first of every list (the track silent), and
/// the same sounds by machine too: "By instrument" / "By machine" submenus,
/// each machine by instrument inside, then MINE (his sounds, by family).
/// (2026-11-04) The samples of the folders of family `f` (Ableton's one-shots,
/// his folder), after the family's sounds: "S: <file>", fifty a submenu. The
/// folders are read the first time (here, the UI thread). A click reads the
/// file and loads it on the track (Undo takes it back).
void sampleItems(M* m, int t, int f, ui::Menu* menu) {
	const foret::SampleLibrary* L = &m->surface_.samples.libraryNow();  // kept for the module's life (Samples::scans)
	int n = L->count(f);
	auto item = [=](ui::Menu* into, int i) {
		const foret::SampleFile& file = L->at(f, i);
		std::string path = file.path;
		into->addChild(createMenuItem("S: " + file.stem, file.source == foret::SRC_MINE ? "mine" : "", [=]() {
			ask(m, pushforet::PK_SAMPLE, t, -1, m->surface_.samples.loadFile(path));
		}));
	};
	if (n <= 50) {
		for (int i = 0; i < n; i++)
			item(menu, i);
		return;
	}
	for (int from = 0; from < n; from += 50) {
		int to = std::min(n, from + 50);
		menu->addChild(createSubmenuItem(string::f("S: %s .. %s", L->at(f, from).stem.c_str(), L->at(f, to - 1).stem.c_str()), "", [=](ui::Menu* sub) {
			for (int i = from; i < to; i++)
				item(sub, i);
		}));
	}
}
void soundEmptyItem(M* m, int t, ui::Menu* menu) {
	menu->addChild(createMenuItem("EMPTY  (silent track)", "", [=]() { ask(m, pushforet::PK_SOUND_EMPTY, t); }));
}
void soundFamilyItems(M* m, int t, int f, ui::Menu* menu) {
	const foret::SoundLibrary& L = foret::soundLibrary();
	soundEmptyItem(m, t, menu);
	for (int i = 0; i < L.countOf(f); i++) {
		int index = L.first[f] + i;
		char text[48];
		foret::soundItemText(L.item[index], text, sizeof(text));
		menu->addChild(createMenuItem(text, "", [=]() { ask(m, pushforet::PK_SOUND, t, -1, index); }));
	}
	for (int b = 0; b < m->userBank_.count(); b++)
		if (m->userBank_.tag(b) == foret::soundTag(f))
			menu->addChild(createMenuItem(string::f("%s  (mine)", m->userBank_.name(b)), "", [=]() { ask(m, pushforet::PK_SOUND_USER, t, -1, b); }));
	sampleItems(m, t, f, menu);
}
int soundUserCount(M* m, int f) {
	int n = 0;
	for (int b = 0; b < m->userBank_.count(); b++)
		n += m->userBank_.tag(b) == foret::soundTag(f);
	return n;
}
/// The sounds of machine `mc` of instrument `f` (EMPTY first); -1 = every instrument.
void soundMachineItems(M* m, int t, int mc, int f, ui::Menu* menu) {
	const foret::SoundLibrary& L = foret::soundLibrary();
	soundEmptyItem(m, t, menu);
	for (int i = 0; i < L.countOfMachine(mc); i++) {
		int index = L.machineItem[L.machineFirst[mc] + i];
		if (f >= 0 && L.item[index].family != f)
			continue;
		char text[48];
		foret::soundItemText(L.item[index], text, sizeof(text));
		menu->addChild(createMenuItem(text, "", [=]() { ask(m, pushforet::PK_SOUND, t, -1, index); }));
	}
}
/// A machine: EMPTY, then its instruments, each a submenu.
void soundMachineMenu(M* m, int t, int mc, ui::Menu* menu) {
	const foret::SoundLibrary& L = foret::soundLibrary();
	soundEmptyItem(m, t, menu);
	for (int f = 0; f < foret::kSoundFamilies; f++) {
		int n = 0;
		for (int i = 0; i < L.countOfMachine(mc); i++)
			n += L.atMachine(mc, i).family == f;
		if (n)
			menu->addChild(createSubmenuItem(foret::kSoundFamilyLong[f], string::f("%d", n), [=](ui::Menu* sub) { soundMachineItems(m, t, mc, f, sub); }));
	}
}
/// MINE: EMPTY, then his sounds, every family.
void soundMineItems(M* m, int t, ui::Menu* menu) {
	soundEmptyItem(m, t, menu);
	for (int f = 0; f < foret::kSoundFamilies; f++)
		for (int b = 0; b < m->userBank_.count(); b++)
			if (m->userBank_.tag(b) == foret::soundTag(f))
				menu->addChild(createMenuItem(string::f("%s  (%s)", m->userBank_.name(b), foret::kSoundFamilyName[f]), "", [=]() { ask(m, pushforet::PK_SOUND_USER, t, -1, b); }));
}
void voiceMenu(M* m, int t) {
	if (!m)
		return;
	pickTrack(m, t);  // the sounds of a track: what is turned and drawn next is on it
	ui::Menu* menu = createMenu();
	char name[9];
	m->surface_.shown.names(t, name);
	int now = voiceOf(m, t);
	int here = foret::soundFamilyOf(name, now);
	menu->addChild(createMenuLabel(string::f("Sounds of track %d %s: %s (Undo takes them back)", t + 1, name, foret::kSoundFamilyLong[here])));
	soundFamilyItems(m, t, here, menu);
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createSubmenuItem("By instrument", "", [=](ui::Menu* by) {
		soundEmptyItem(m, t, by);
		for (int f = 0; f < foret::kSoundFamilies; f++) {
			int mine = soundUserCount(m, f);
			int smp = m->surface_.samples.lib() ? m->surface_.samples.lib()->count(f) : 0;
			by->addChild(createSubmenuItem(foret::kSoundFamilyLong[f], string::f("%d", foret::soundLibrary().countOf(f)) + (mine ? string::f(" + %d", mine) : "") + (smp ? string::f(" + %d S", smp) : ""),
			                               [=](ui::Menu* sub) { soundFamilyItems(m, t, f, sub); }));
		}
	}));
	menu->addChild(createSubmenuItem("By machine", "", [=](ui::Menu* by) {
		soundEmptyItem(m, t, by);
		const foret::SoundLibrary& L = foret::soundLibrary();
		for (int mc = 0; mc < foret::kSoundMachines; mc++)
			by->addChild(createSubmenuItem(foret::soundMachineLong(mc), string::f("%d", L.countOfMachine(mc)), [=](ui::Menu* sub) { soundMachineMenu(m, t, mc, sub); }));
		int mine = 0;
		for (int b = 0; b < m->userBank_.count(); b++)
			mine += foret::isSoundTag(m->userBank_.tag(b));
		if (mine)
			by->addChild(createSubmenuItem(foret::soundMachineLong(foret::kSoundMine), string::f("%d", mine), [=](ui::Menu* sub) { soundMineItems(m, t, sub); }));
	}));
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createMenuItem("Save this sound (User)", string::f("into %s", foret::kSoundBankName[here]), [=]() { ask(m, pushforet::PK_SOUND_SAVE, t); }));
	// (lot1512 liste, 19) The key found in the track's sample, and its tuning into Core's key.
	{
		const int id = m->surface_.engine.sampleId[t];
		const foret::SampleEntry* se = id >= 0 && voiceOf(m, t) == foret::kSampleVoice ? m->surface_.samples.pool.at(id) : nullptr;
		if (se && se->keyRoot >= 0) {
			core::KeyGuess k;
			k.root = se->keyRoot;
			k.minor = se->keyMinor;
			char kn[8];
			core::keyName(k, kn, sizeof(kn));
			menu->addChild(createMenuItem(string::f("Tune the sample to Core's key (key found: %s)", kn), "",
			                              [=]() { ask(m, pushforet::PK_KEYFIT, t); }));
		}
	}
	facade::addFindSound(menu, m, [=]() { pickTrack(m, t); });
	// (2026-11-04) Any WAV / AIFF, anywhere, as the track's sample.
	menu->addChild(createMenuItem("Load a sample file (WAV / AIFF)...", "", [=]() {
		osdialog_filters* filters = osdialog_filters_parse("Audio:wav,aif,aiff,aifc");
		char* p = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
		osdialog_filters_free(filters);
		if (!p)
			return;
		ask(m, pushforet::PK_SAMPLE, t, -1, m->surface_.samples.loadFile(p));
		std::free(p);
	}));
	// The voice alone (as before 2026-11-03): VOICE changes, every setting stays.
	menu->addChild(createSubmenuItem("The voice alone (keeps the settings)", foret::voiceShort(now), [=](ui::Menu* vm) {
		int vhere = foret::voiceFamilyOf(now);
		for (int vf = 0; vf < foret::kVoiceFamilies; vf++) {
			vm->addChild(createSubmenuItem(foret::kVoiceFamilyName[vf], vf == vhere ? foret::voiceShort(now) : "", [=](ui::Menu* sub) {
				int vs[foret::kOrderCount];
				int count = foret::voicesOfFamily(vf, vs);
				for (int i = 0; i < count; i++) {
					int v = vs[i];
					sub->addChild(createCheckMenuItem(string::f("%s  (%s)", foret::voiceShort(v), foret::kSoundFamilyName[foret::voiceSoundFamily(v)]), "",
					                                  [=]() { return voiceOf(m, t) == v; }, [=]() { ask(m, pushforet::PK_VOICE, t, -1, v); }));
				}
			}));
		}
	}));
	// The alternate sound of the track (its upper pad held + an encoder at the
	// Push), set in the editor: each cell of the track = its alternate value.
	menu->addChild(new ui::MenuSeparator);
	core::EditorLink* link = &m->surface_.editor;
	int key = pushforet::editLockKey(t, pushforet::kAltLock);
	bool editing = link->lockStep.load() == key;
	menu->addChild(createMenuItem(editing ? "ALT sound in the editor: done" : "ALT sound: set it in the editor", "ALT pad held + encoder", [=]() {
		link->lockStep.store(editing ? -1 : key);
		if (!editing)
			link->panelElement.store(t);
	}));
}

/// What the panel knows of step `i` of track `t` (the step under the mouse,
/// copied by the audio thread: Shown::peek...). False: not there yet.
struct Peek {
	int on = 0, vel = 100, prob = 100, cond = 0, ratch = 1, micro = 0, locks = 0;
	int lockId[foret::kStepLocks] = {};
	float lockValue[foret::kStepLocks] = {};
};
bool peek(M* m, int t, int i, Peek& p) {
	if (!m || i < 0)
		return false;
	const pushforet::Shown& s = m->surface_.shown;
	const std::memory_order r = std::memory_order_relaxed;
	int key = t * 256 + i;
	if (s.peekAt.load(std::memory_order_acquire) != key)
		return false;
	p.on = s.peekOn.load(r);
	p.vel = s.peekVel.load(r);
	p.prob = s.peekProb.load(r);
	p.cond = s.peekCond.load(r);
	p.ratch = s.peekRatch.load(r);
	p.micro = s.peekMicro.load(r);
	p.locks = clamp(s.peekLocks.load(r), 0, foret::kStepLocks);
	for (int k = 0; k < foret::kStepLocks; k++) {
		p.lockId[k] = s.peekLockId[k].load(r);
		p.lockValue[k] = s.peekLockValue[k].load(r);
	}
	return s.peekAt.load(std::memory_order_acquire) == key;
}
/// A lock as text: its name for the track's voice and its value.
std::string lockText(int k, float v, int voice) {
	if (foret::pseudoLock(k))  // (lot 1412, condverrou) the step's RATCH / VEL on the passes of a condition
		return k == foret::kLockMicro ? string::f("MICRO %+d", static_cast<int>(std::lround(v)))  // (lot 1512, verrous)
		                              : string::f("%s %d", k == foret::kLockRatch ? "RATCH x" : "VEL", static_cast<int>(std::lround(v)));
	if (k == foret::LK_DTYPE)  // (lot 1512, verrous) the drive TYPE by name
		return string::f("DRIVE %s", core::drive::kTypeNames[core::drive::clampType(static_cast<int>(std::lround(v)))]);
	if (k >= foret::kSoundParams)
		return foret::patternLockDef(k).name;
	const char* name = k < foret::TP_COUNT ? foret::paramLabel(k, voice) : "";
	if (!name || !name[0])
		name = foret::soundParamDef(k).name;
	const foret::ParamDef& d = foret::soundParamDef(k);
	if (k == foret::TP_VOICE)
		return string::f("%s %s", name, foret::voiceShort(static_cast<int>(std::lround(v))));
	if (d.stepped)
		return string::f("%s %d", name, static_cast<int>(std::lround(v)));
	float u = d.max > d.min ? (v - d.min) / (d.max - d.min) : 0.f;
	return string::f("%s %d%%", name, static_cast<int>(std::lround(u * 100.f)));
}

/// (28/12) "Copy this step" of a FORET: the machine, its track * 128 + the step (the grid's StepCopy::held).
struct StepHeld {
	const M* m = nullptr;
	int at = -1;
};
static StepHeld stepHeld;
/// (28/12) How long `length` steps of track `t` last, in bars, at its SPEED and the machine's RATE.
inline core::BarsWord trackBars(M* m, int t, int length) {
	const int sp = m ? clamp(static_cast<int>(std::lround(m->surface_.editor.shown(pushforet::kEditSpeed + t))), 0, foret::kTrackSpeeds - 1) : foret::kSpeedNormal;
	return core::barsWord(length, m ? m->surface_.rate() : static_cast<int>(core::RATE_NORMAL), foret::kTicksPerStep * foret::kSpeedDen[sp], foret::kSpeedNum[sp]);
}
/// The length most of the eight tracks have (the longest of two as frequent).
inline int usualLength(const pushforet::Shown& s) {
	int best = 0, times = 0;
	for (int t = 0; t < kTracks; t++) {
		const int len = s.lengths[t].load(std::memory_order_relaxed);
		int n = 0;
		for (int k = 0; k < kTracks; k++)
			n += s.lengths[k].load(std::memory_order_relaxed) == len ? 1 : 0;
		if (n > times || (n == times && len > best))
			best = len, times = n;
	}
	return best;
}
/// The menu of a step (a right click): what holding it on the Push reaches.
void stepMenu(M* m, int t, int i) {
	if (!m)
		return;
	using namespace pushforet;
	Peek p;
	bool known = peek(m, t, i, p);
	if (!known) {
		uint8_t cell = m->surface_.shown.cell[i].load(std::memory_order_relaxed);
		p.on = (cell & 3) != 0;
	}
	ui::Menu* menu = createMenu();
	char name[9];
	m->surface_.shown.names(t, name);
	menu->addChild(createMenuLabel(string::f("Step %d - track %d %s", i + 1, t + 1, name)));
	// The editor: the step's locks, turned there (each cell of the track = its lock).
	core::EditorLink* link = &m->surface_.editor;
	int key = editLockKey(t, i);
	bool editing = link->lockStep.load() == key;
	menu->addChild(createMenuItem(editing ? "Settings of this step only: done" : "Settings of this step only", editing ? "" : "then turn a knob", [=]() {
		link->lockStep.store(editing ? -1 : key);
		if (!editing)
			link->panelElement.store(t);
	}));
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createCheckMenuItem("Hit", "click", [=]() { return p.on != 0; }, [=]() { ask(m, PK_STEP, t, i); }));
	menu->addChild(createMenuItem("Clear the step", "Delete + step", [=]() { ask(m, PK_CLEAR, t, i); }));
	menu->addChild(createMenuItem("Copy this step", facade::kCopyKeys, [=]() { stepHeld.m = m, stepHeld.at = t * 128 + i, facade::sayCopied(i); }));
	if (const int from = stepHeld.at; stepHeld.m == m && from >= 0 && from != t * 128 + i)
		menu->addChild(createMenuItem(from / 128 == t ? string::f("Paste step %d here", from % 128 + 1) : string::f("Paste step %d of track %d here", from % 128 + 1, from / 128 + 1),
		                              facade::kPasteKeys, [=]() { ask(m, PK_COPY, t, i, from); }));
	menu->addChild(createMenuItem(string::f("Last step of the track (%d = %s)", i + 1, trackBars(m, t, i + 1).t), "Alt + click", [=]() { ask(m, PK_LAST, t, i); }));
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createSubmenuItem("Velocity", string::f("%d", p.vel), [=](ui::Menu* sub) {
		for (int v : {20, 40, 64, 80, 100, 110, 127})
			sub->addChild(createCheckMenuItem(string::f("%d", v), v == kGhostVelocity ? "Shift + click" : "", [=]() { return p.on && p.vel == v; }, [=]() { ask(m, PK_VEL, t, i, v); }));
	}));
	menu->addChild(createCheckMenuItem("Accent (127)", "Accent + step", [=]() { return p.on && p.vel >= kAccentVelocity; }, [=]() { ask(m, PK_ACCENT, t, i); }));
	menu->addChild(createSubmenuItem("Probability", string::f("%d %%", p.prob), [=](ui::Menu* sub) {
		for (int v : {100, 90, 75, 66, 50, 33, 25, 10})
			sub->addChild(createCheckMenuItem(string::f("%d %%", v), "", [=]() { return p.prob == v; }, [=]() { ask(m, PK_PROB, t, i, v); }));
	}));
	char cname[8];
	foret::condName(p.cond, cname, sizeof(cname));
	menu->addChild(createSubmenuItem("Condition", cname, [=](ui::Menu* sub) {
		for (int c = 0; c < foret::COND_RATIO; c++) {
			char n[8];
			foret::condName(c, n, sizeof(n));
			sub->addChild(createCheckMenuItem(n, "", [=]() { return p.cond == c; }, [=]() { ask(m, PK_COND, t, i, c); }));
		}
		sub->addChild(createCheckMenuItem("LAST", "", [=]() { return p.cond == foret::COND_LAST; }, [=]() { ask(m, PK_COND, t, i, foret::COND_LAST); }));  // (corrjeu)
		for (int b = 2; b <= 8; b++)
			sub->addChild(createSubmenuItem(string::f("A:%d", b), "", [=](ui::Menu* sub2) {
				for (int a = 1; a <= b; a++) {
					int c = foret::ratioCond(a, b);
					sub2->addChild(createCheckMenuItem(string::f("%d:%d", a, b), "", [=]() { return p.cond == c; }, [=]() { ask(m, PK_COND, t, i, c); }));
				}
			}));
	}));
	menu->addChild(createSubmenuItem("Ratchet", string::f("x%d", p.ratch), [=](ui::Menu* sub) {
		for (int v : foret::kRatchets)
			sub->addChild(createCheckMenuItem(string::f("x%d", v), "", [=]() { return p.ratch == v; }, [=]() { ask(m, PK_RATCH, t, i, v); }));
	}));
	menu->addChild(createSubmenuItem("Micro-timing", string::f("%+d/24", p.micro), [=](ui::Menu* sub) {
		for (int v : {-12, -9, -6, -4, -2, 0, 2, 4, 6, 9, 12})
			sub->addChild(createCheckMenuItem(string::f("%+d/24 of the step", v), v < 0 ? "EARLY" : v > 0 ? "LATE" : "", [=]() { return p.micro == v; }, [=]() { ask(m, PK_MICRO, t, i, v); }));
	}));
	menu->addChild(new ui::MenuSeparator);
	int voice = voiceOf(m, t);
	if (!known)
		menu->addChild(createMenuLabel("Locks: hover the step, then open the menu again"));
	else if (p.locks == 0)
		menu->addChild(createMenuLabel("No lock (at the Push: hold the step + an encoder)"));
	else {
		menu->addChild(createMenuLabel(string::f("Locks (%d / %d): click = remove it", p.locks, foret::kStepLocks)));
		for (int k = 0; k < p.locks; k++) {
			int id = p.lockId[k];
			menu->addChild(createMenuItem(lockText(id, p.lockValue[k], voice), "remove", [=]() { ask(m, PK_LOCK_OFF, t, i, id); }));
		}
		menu->addChild(createMenuItem("Remove every lock", "", [=]() { ask(m, PK_LOCK_OFF, t, i, -1); }));
	}
}



/// (28/12) The card of a step (a right click): StepCard.hpp. `key` = the track * 256 + the step; `last` = what was
/// read of it (the audio thread copies one step at a time, the mouse's own when it is over the grid).
bool foretStepCard(M* m, int key, const std::shared_ptr<std::pair<int, Peek>>& last, facade::StepCardSpec& c) {
	using namespace pushforet;
	const int t = key / 256, i = key % 256;
	if (!m || key < 0 || t >= kTracks || i >= foret::kSteps)
		return false;
	Peek p;
	if (peek(m, t, i, p))
		*last = std::make_pair(key, p);
	else {
		m->surface_.shown.peekAsk.store(key, std::memory_order_relaxed);
		p = last->first == key ? last->second : Peek();
	}
	char name[9];
	m->surface_.shown.names(t, name);
	c.note = p.on != 0;
	c.title = string::f("STEP %d   %s", i + 1, name);
	c.bar("Velocity", 1, 127, 100, p.vel, facade::stepNumber, [=](int x) { ask(m, PK_VEL, t, i, x); });
	c.bar("Probability", 0, 100, 100, p.prob, facade::stepPercent, [=](int x) { ask(m, PK_PROB, t, i, x); });
	int hits = 0;
	for (int k = 0; k < 6; k++)
		if (foret::kRatchets[k] <= p.ratch)
			hits = k;
	c.bar("Repeats", 0, 5, 0, hits, [](int x) { return facade::stepTimes(foret::kRatchets[clamp(x, 0, 5)]); },
	      [=](int x) { ask(m, PK_RATCH, t, i, foret::kRatchets[clamp(x, 0, 5)]); });
	c.bar("Timing", -12, 12, 0, p.micro, facade::stepMicro, [=](int x) { ask(m, PK_MICRO, t, i, x); });
	c.key("HIT", p.on != 0, [=]() { ask(m, PK_STEP, t, i); });
	c.key("ACCENT", p.on && p.vel >= kAccentVelocity, [=]() { ask(m, PK_ACCENT, t, i); });
	c.fx = [=](ui::Menu* menu) {
		core::EditorLink* link = &m->surface_.editor;
		facade::stepLevelMenu(menu, "Echo on this step", link, key, foret::soundParam(t, foret::TP_COUNT + foret::TF_ECHO));
		facade::stepLevelMenu(menu, "Reverb on this step", link, key, foret::soundParam(t, foret::TP_COUNT + foret::TF_VERB));
		facade::stepInsertMenu(menu, link, &m->surface_.engine.trackIns[t], key, t);
		facade::stepOnlyMenu(menu, link, key, t);
	};
	c.more = [=]() { stepMenu(m, t, i); };
	return true;
}
inline void foretCard(facade::StepCardHolder& card, widget::Widget* grid, M* m, int key, bool anywhere) {
	auto last = std::make_shared<std::pair<int, Peek>>(-1, Peek());
	card.toggle(grid, key, [m, last](int at, facade::StepCardSpec& c) { return foretStepCard(m, at, last, c); }, anywhere);
}

// --- live parts ----------------------------------------------------------------------------

/// The live part of a strip (80 x 118): the light and the name (a click =
/// select), the voice (a click or a right click = the voices), the waveform as
/// it plays (right click = the track's insert), the meter, M and S (LEVEL and
/// PAN are Rack knobs over it). Drawn on the light layer (over the room's
/// dimming), in a framebuffer repainted only when what it shows changes.
/// (2026-11-20, perf GPU) What the grid and the keys draw of `shown`: all of it
/// but the meters (they draw none) and the flashes as lit or not (the light
/// they draw). The whole block made them paint again at each frame while
/// anything sounded (the meters and flashes move at every block).
inline void addShownDrawn(core::PaintSig& g, const pushforet::Shown& s) {
	const char* b = reinterpret_cast<const char*>(&s);
	g.addBytes(b, reinterpret_cast<const char*>(&s.meter) - b);
	for (int t = 0; t < kTracks; t++)
		g.addBool(s.flash[t].load(std::memory_order_relaxed) > 0.f);
	const char* a = reinterpret_cast<const char*>(&s.running);
	g.addBytes(a, reinterpret_cast<const char*>(&s + 1) - a);
}

struct StripView : widget::Widget APP_SPOTS {
#ifdef PUSHRACK_APP
	/// "#strip 1": the name of its sound (a click = the sounds); "#track 1": its top (a click = the track on the screen).
	bool spot(const char* word, math::Rect& out) override {
		if (numbered(word, "#track") == track + 1)
			return place(this, math::Rect(Vec(4.f, 2.f), Vec(kMeterX - 8.f, kNameH - 4.f)), out);
		return numbered(word, "#strip") == track + 1 && place(this, math::Rect(Vec(4.f, kNameH), Vec(box.size.x - 8.f, kVoiceH - kNameH)), out);
	}
#endif
	facade::FbCache cache{1.f / 30.f};
	M* m = nullptr;
	int track = 0;
	// Local geometry.
	static constexpr float kNameH = 20.f, kVoiceH = 34.f;
	static constexpr float kWaveX = 6.f, kWaveY = 40.f, kWaveW = 56.f, kWaveH = 28.f;
	static constexpr float kMeterX = 68.f, kMeterY = 8.f, kMeterW = 5.f, kMeterH = 60.f;
	static constexpr float kMsX = 45.f, kMsY = 116.f, kMsW = 14.f, kMsH = 14.f, kMsGap = 2.f;
	void step() override {
		core::PaintSig g;
		g.addInt(track);
		if (m) {
			// (2026-11-20, perf GPU) what paint() reads of its own track only (the
			// whole `shown` and every track's ring painted the eight strips again
			// whenever any track moved); its waveform in the order it is drawn,
			// so a silent track stays still while the ring turns.
			const std::memory_order r = std::memory_order_relaxed;
			const pushforet::Shown& sh = m->surface_.shown;
			const int t = track;
			g.addBool(sh.track.load(r) == t);
			g.add(sh.muted.load(r)), g.add(sh.soloed.load(r));
			g.addBool(sh.flash[t].load(r) > 0.f);
			g.addFloat(sh.meter[t].load(r));
			char name[9];
			sh.names(t, name);
			g.addText(name);
			g.addFloat(m->params[foret::trackParam(t, foret::TP_VOICE)].getValue());
			const foret::Engine& e = m->surface_.engine;
			g.addInt(e.trackIns[t].shownFx.load(r));
			int at = e.scopeAt.load(r);
			for (int i = 0; i < foret::kScope; i++)
				g.addFloat(e.scope[t][(at + 1 + i) % foret::kScope].load(r));
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	static bool inMute(Vec p) { return p.x >= kMsX && p.x < kMsX + kMsW && p.y >= kMsY && p.y < kMsY + kMsH; }
	static bool inSolo(Vec p) { return p.x >= kMsX + kMsW + kMsGap && p.x < kMsX + 2 * kMsW + kMsGap && p.y >= kMsY && p.y < kMsY + kMsH; }
	static bool inWave(Vec p) { return p.x >= kWaveX && p.x < kWaveX + kWaveW && p.y >= kWaveY && p.y < kWaveY + kWaveH; }
	void onButton(const event::Button& e) override {
		if (m && e.action == GLFW_PRESS) {
			if (e.button == GLFW_MOUSE_BUTTON_RIGHT && e.pos.y < kVoiceH) {
				voiceMenu(m, track);
				e.consume(this);
				return;
			}
			if (e.button == GLFW_MOUSE_BUTTON_RIGHT && inWave(e.pos)) {
				ui::Menu* menu = createMenu();
				menu->addChild(createMenuLabel(string::f("Track %d: its insert (Device > FX 2/7)", track + 1)));
				facade::insertMenu(menu, &m->surface_.engine.trackIns[track]);
				e.consume(this);
				return;
			}
			if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
				if (e.pos.y < kNameH)
					pickTrack(m, track);
				else if (e.pos.y < kVoiceH)
					voiceMenu(m, track);
				else if (inMute(e.pos))
					ask(m, pushforet::PK_MUTE, track);
				else if (inSolo(e.pos))
					ask(m, pushforet::PK_SOLO, track);
				else {
					Widget::onButton(e);
					return;
				}
				e.consume(this);
				return;
			}
		}
		Widget::onButton(e);
	}
	void draw(const DrawArgs& args) override {
		if (!m)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && m && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		int t = track;
		const float w = box.size.x;
		bool selected = m ? m->surface_.shown.track.load(std::memory_order_relaxed) == t : t == 0;
		uint8_t muted = m ? m->surface_.shown.muted.load(std::memory_order_relaxed) : 0;
		uint8_t soloed = m ? m->surface_.shown.soloed.load(std::memory_order_relaxed) : 0;
		bool off = (muted >> t) & 1u;
		NVGcolor hue = hueOf(t, off ? 0.4f : 1.f);
		if (selected) {
			rrect(vg, 2.f, 0.f, w - 4.f, box.size.y, 6.f, hueOf(t, 0.10f));
			rstroke(vg, 2.f, 0.f, w - 4.f, box.size.y, 6.f, hueOf(t, 0.55f), 1.f);
		}
		float flash = m ? m->surface_.shown.flash[t].load(std::memory_order_relaxed) : (t == 0 ? 1.f : 0.f);
		light(vg, 11.f, 12.f, flash > 0.f, hueOf(t), 3.5f);
		char name[9] = "TRACK";
		if (m)
			m->surface_.shown.names(t, name);
		else
			std::snprintf(name, sizeof(name), "%s", kDemoNames[t]);
		textCut(vg, 19.f, 12.f, name, kFontLabel + 1.f, selected ? hueOf(t) : (off ? faint() : ink()), w - 24.f);
		int voice = m ? static_cast<int>(std::lround(m->params[foret::trackParam(t, foret::TP_VOICE)].getValue())) : 0;
		textCut(vg, 8.f, 27.f, foret::voiceShort(voice), kFontSection, dim(), kMeterX - 10.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);

		// The waveform: the peaks of the last tenth of a second, newest on the right.
		float sx = kWaveX, sy = kWaveY, sw = kWaveW, sh = kWaveH;
		rrect(vg, sx, sy, sw, sh, 3.f, rgb(kWell));
		if (m) {
			const foret::Engine& e = m->surface_.engine;
			int at = e.scopeAt.load(std::memory_order_relaxed);
			float mid = sy + sh / 2;
			nvgBeginPath(vg);
			nvgMoveTo(vg, sx + 1.f, mid);
			for (int i = 0; i < foret::kScope; i++) {
				float v = e.scope[t][(at + 1 + i) % foret::kScope].load(std::memory_order_relaxed);
				float a = clamp(std::sqrt(v / 6.f), 0.f, 1.f) * (sh / 2 - 2.f);
				nvgLineTo(vg, sx + 1.f + (sw - 2.f) * i / (foret::kScope - 1), mid - a);
			}
			for (int i = foret::kScope - 1; i >= 0; i--) {
				float v = e.scope[t][(at + 1 + i) % foret::kScope].load(std::memory_order_relaxed);
				float a = clamp(std::sqrt(v / 6.f), 0.f, 1.f) * (sh / 2 - 2.f);
				nvgLineTo(vg, sx + 1.f + (sw - 2.f) * i / (foret::kScope - 1), mid + a);
			}
			nvgClosePath(vg);
			nvgFillColor(vg, hueOf(t, off ? 0.25f : 0.8f));
			nvgFill(vg);
			// The track's insert: a small full ring in the corner (its name: the tooltip of the editor, the menu).
			int fx = e.trackIns[t].shownFx.load(std::memory_order_relaxed);
			if (fx > core::IFX_NONE && fx < core::IFX_COUNT)
				light(vg, sx + sw - 5.f, sy + 5.f, true, ink(0.9f), 2.f);
		}
		else
			hline(vg, sx + 3.f, sx + sw - 3.f, sy + sh / 2.f, hueOf(t, 0.5f));

		// The meter.
		float meter = m ? m->surface_.shown.meter[t].load(std::memory_order_relaxed) : (t < 3 ? 4.f : 0.f);
		meterV(vg, kMeterX, kMeterY, kMeterW, kMeterH, std::sqrt(clamp(meter / 10.f, 0.f, 1.f)), hue);

		// M and S.
		bool mOn = off && !(soloed && !((soloed >> t) & 1u)), sOn = (soloed >> t) & 1u;
		key(vg, kMsX, kMsY, kMsW, kMsH, mOn, rgb(kMute), "M", kFontSection);
		key(vg, kMsX + kMsW + kMsGap, kMsY, kMsW, kMsH, sOn, rgb(kSolo), "S", kFontSection);
	}
};

/// MASTER's live part: the meter of the mix (the loudest track).
struct MasterView : widget::Widget {
	facade::FbCache cache{1.f / 30.f};
	M* m = nullptr;
	void step() override {
		core::PaintSig g;
		if (m)
			for (int t = 0; t < kTracks; t++)
				g.addFloat(m->surface_.shown.meter[t].load(std::memory_order_relaxed));
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!m)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && m && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		float peak = 0.f;
		for (int t = 0; t < kTracks && m; t++)
			peak = std::max(peak, m->surface_.shown.meter[t].load(std::memory_order_relaxed));
		if (!m)
			peak = 5.f;
		float lv = std::sqrt(clamp(peak / 10.f, 0.f, 1.f));
		cernes::meterV(args.vg, 0.f, 0.f, 5.f, box.size.y, lv, resin());
		cernes::meterV(args.vg, 8.f, 0.f, 5.f, box.size.y, lv, resin());
	}
};

/// The pattern screen: the 64 steps of the track chosen (left), the eight
/// tracks (right). The steps are the mouse's: click, Shift + click, Alt +
/// click, the wheel, the right click (the menu of the step). A track's row:
/// click = select, its M / S, right click = the voices. The first line: the
/// track chosen (a click = its voices), the pattern, the mode, the length; the
/// step under the mouse when there is one.
struct PatternScreen : widget::Widget APP_SPOTS {
#ifdef PUSHRACK_APP
	/// "#step 5" of the track shown; "#row 3": the track 3 at the right.
	bool spot(const char* word, math::Rect& out) override {
		if (const int t = numbered(word, "#row"); t > 0 && t <= kTracks)
			return place(this, math::Rect(Vec(G::kTracksX, rowY(t - 1)), Vec(muteX() - G::kTracksX - 6.f, G::kRowH)), out);
		const int i = numbered(word, "#step") - 1 - gridBase;
		return i >= 0 && i < 16 * rows && place(this, math::Rect(cellCenter(i).minus(Vec(8.f, 8.f)), Vec(16.f, 16.f)), out);
	}
#endif
	// (2026-11-20, perf GPU, 2) Three layers, each its own framebuffer, drawn in
	// this order: BASE (the first line, the 64 steps) again only when what they
	// hold changes; OVER (the eight tracks at once, the steps they play) at each
	// step; CUR (the step playing: its ring, its disc lit by the hit, the light of
	// the track) over them, a few shapes. The whole screen (640 calls) was
	// painted again at each step played. CUR draws over BASE the same disc and
	// light, lit: the same picture but for their edge (half a pixel) and a step
	// held while it plays (its ring 0.98 opaque instead of 0.95).
	// (v10, perf) and OCUR: the step each of the eight tracks plays and its
	// light, out of OVER (v8: OVER, 82 calls, painted again at each step).
	enum Part { P_ALL, P_BASE, P_OVER, P_CUR, P_OCUR };
	facade::FbCache cache{1.f / 30.f}, overCache{1.f / 30.f}, curCache{1.f / 30.f}, ocurCache{1.f / 30.f};
	M* m = nullptr;
	int hover = -1;  // the step under the mouse
	int rows = 2;    // the rows of the grid shown (G::gridRows of the length)
	// (lot 1212, longueurs) The grid shows 64 steps of the 128: the half where the
	// Push's page of 32 is (pages 1-2: steps 1-64, pages 3-4: 65-128).
	int gridBase = 0;
	PatternScreen() {
		cache.painter = [this](const DrawArgs& a) { paintPart(a, P_BASE); };
		overCache.painter = [this](const DrawArgs& a) { paintPart(a, P_OVER); };
		curCache.painter = [this](const DrawArgs& a) { paintPart(a, P_CUR); };
		ocurCache.painter = [this](const DrawArgs& a) { paintPart(a, P_OCUR); };
	}
	void step() override {
		{
			const int pg = m ? m->surface_.shown.page.load(std::memory_order_relaxed) : 0;
			gridBase = clamp((pg / 2) * 64, 0, kSteps - 64);
			const int len = m ? m->surface_.shown.length.load(std::memory_order_relaxed) : 16;
			rows = G::gridRows(clamp(len - gridBase, 1, 64));
		}
		const std::memory_order r = std::memory_order_relaxed;
		core::PaintSig g, o, c, oc;
		for (int t = 0; m && t < kTracks; t++)  // the bars said beside the lengths
			g.addFloat(m->surface_.editor.shown(pushforet::kEditSpeed + t)), o.addFloat(m->surface_.editor.shown(pushforet::kEditSpeed + t));
		for (core::PaintSig* p : {&g, &o})
			p->addInt(m ? m->surface_.rate() : 0), p->addInt(core::meter::ticksPerBar());
		g.addInt(hover);
		g.addInt(drag.sign());
		if (m)
			copy.held = stepHeld.m == m ? stepHeld.at : -1;
		g.addInt(copy.sign());
		g.addInt(rows);
		g.addInt(gridBase);
		c.addInt(rows);
		c.addInt(gridBase);
		if (m) {
			const pushforet::Shown& sh = m->surface_.shown;
			// BASE: all of `shown` but the step playing, the meters, the flashes and
			// the steps the eight tracks play.
			auto span = [&](const void* from, const void* to) {
				g.addBytes(from, static_cast<size_t>(reinterpret_cast<const char*>(to) - reinterpret_cast<const char*>(from)));
			};
			span(&sh, &sh.playStep);
			span(&sh.cell, &sh.meter);
			span(&sh.running, &sh.playing);
			span(&sh.pulses, &sh + 1);
			for (int t = 0; t < kTracks; t++)
				g.addFloat(m->params[foret::trackParam(t, foret::TP_VOICE)].getValue());
			g.addInt(m->surface_.editor.lockStep.load(r));
			// OVER: the tracks, their steps, the step each one plays, their lights.
			o.addInt(sh.track.load(r));
			o.add(sh.muted.load(r)), o.add(sh.soloed.load(r));
			o.addBytes(&sh.name, sizeof(sh.name));
			o.addBytes(&sh.all, sizeof(sh.all));
			o.addBytes(&sh.lengths, sizeof(sh.lengths));
			// OCUR (v10): the step each track plays, what is there, its light.
			for (int k = 0; k < kTracks; k++) {
				int kp = sh.playing[k].load(r);
				oc.addInt(kp);
				oc.add(kp >= 0 && kp < kSteps ? sh.all[k][kp].load(r) : 0u);
				oc.addBool(sh.flash[k].load(r) > 0.f);
			}
			// CUR: the step playing and what its disc shows.
			int t = clamp(sh.track.load(r), 0, kTracks - 1), play = sh.playStep.load(r);
			c.addInt(t), c.addInt(play), c.addInt(sh.length.load(r));
			c.add(sh.muted.load(r));
			c.addBool(sh.flash[t].load(r) > 0.f);
			c.add(play >= 0 && play < kSteps ? sh.cell[play].load(r) | sh.cellVel[play].load(r) << 8 : 0u);
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		overCache.step(this, o.h);
		curCache.step(this, c.h);
		ocurCache.step(this, oc.h);
		widget::Widget::step();
	}
	// The grid (local): sixteen columns in four groups, `rows` rows (the steps past them are not shown).
	Vec cellCenter(int i) const {
		int row = i / 16, col = i % 16;
		float ch = G::cellH(rows);
		return Vec(G::kGridX + col * G::kCellW + (col / 4) * G::kGroupGap + G::kCellW / 2.f, G::kGridY + row * ch + ch / 2.f);
	}
	static constexpr float patternX() { return G::kGridX + 16 * G::kCellW + 3 * G::kGroupGap - facade::kPatternButtonW; }
	int stepAt(Vec p) const {
		for (int i = 0; i < 16 * rows && gridBase + i < kSteps; i++) {
			Vec c = cellCenter(i);
			if (std::fabs(p.x - c.x) <= G::kCellW / 2.f + 0.5f && std::fabs(p.y - c.y) <= G::cellH(rows) / 2.f)
				return i;
		}
		return -1;
	}
	// The eight tracks.
	static float rowY(int t) { return G::kTracksY + t * G::kRowH; }
	static float muteX() { return G::kTracksX + 14.f + G::kNameW + 4.f; }
	static float miniX(int i) { return muteX() + 2.f * G::kMsW + 8.f + i * G::kMiniPitch + (i / 16) * G::kMiniGap; }
	enum Hit { H_NONE, H_STEP, H_ROW, H_MUTE, H_SOLO, H_TRACK };
	Hit hitAt(Vec p, int& arg) const {
		arg = stepAt(p);
		if (arg >= 0)
			return H_STEP;
		if (p.x >= G::kTracksX - 4.f && p.y >= G::kTracksY && p.y < rowY(kTracks)) {
			arg = clamp(static_cast<int>((p.y - G::kTracksY) / G::kRowH), 0, kTracks - 1);
			if (p.x >= muteX() && p.x < muteX() + G::kMsW)
				return H_MUTE;
			if (p.x >= muteX() + G::kMsW + 2.f && p.x < muteX() + 2.f * G::kMsW + 2.f)
				return H_SOLO;
			return H_ROW;
		}
		if (p.y < G::kGridY - 4.f && p.x < 330.f)
			return H_TRACK;
		return H_NONE;
	}
	facade::StepCardHolder card;  // (28/12) the card of a step
	void setHover(int i) {
		hover = i;
		if (m)
			m->surface_.shown.peekAsk.store(i < 0 ? -1 : shownTrack(m) * 256 + gridBase + i, std::memory_order_relaxed);
	}
	void onHover(const event::Hover& e) override {
		setHover(stepAt(e.pos));
		Widget::onHover(e);
	}
	void onLeave(const event::Leave& e) override {
		setHover(-1);
		Widget::onLeave(e);
	}
	void onButton(const event::Button& e) override {
		int arg;
		Hit h = m ? hitAt(e.pos, arg) : H_NONE;
		if (h == H_NONE) {
			Widget::onButton(e);
			return;
		}
		if (e.action == GLFW_PRESS) {
			int t = shownTrack(m), mods = e.mods & RACK_MOD_MASK;
			if (h == H_STEP) {
				setHover(arg);
				if (e.button == GLFW_MOUSE_BUTTON_RIGHT)
					foretCard(card, this, m, t * 256 + gridBase + arg, false);
				else if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
					card.follow(t * 256 + gridBase + arg);
					const pushforet::Shown& sh = m->surface_.shown;
					const int i = gridBase + arg;
					if (copy.press(mods, t * 128 + i, e.pos, (sh.cell[i].load(std::memory_order_relaxed) & 3) != 0)) {
					}
					// (souris) Alt on a hit: dragged, its velocity (+ Shift: its probability); let go at once, the last step.
					else if ((sh.cell[i].load(std::memory_order_relaxed) & 3)
					         && drag.press(mods, i, t, sh.cellVel[i].load(std::memory_order_relaxed), sh.cellProb[i].load(std::memory_order_relaxed))) {
					}
					else if (mods & GLFW_MOD_ALT)
						ask(m, pushforet::PK_LAST, t, gridBase + arg);
					else if (mods & GLFW_MOD_SHIFT)
						ask(m, pushforet::PK_SOFT, t, gridBase + arg);
					else
						ask(m, pushforet::PK_STEP, t, gridBase + arg);
				}
			}
			else if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
				if (h == H_ROW || h == H_TRACK)
					voiceMenu(m, h == H_ROW ? arg : t);
			}
			else if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
				switch (h) {
					case H_ROW: pickTrack(m, arg); break;
					case H_MUTE: ask(m, pushforet::PK_MUTE, arg); break;
					case H_SOLO: ask(m, pushforet::PK_SOLO, arg); break;
					case H_TRACK: voiceMenu(m, t); break;
					default: break;
				}
			}
		}
		e.consume(this);
	}
	facade::StepDrag drag;
	facade::StepCopy copy;  // (28/12) Ctrl + drag; "Copy this step", then Ctrl + click (on another track too)
	void onDragMove(const event::DragMove& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.move(e.mouseDelta.y))
			ask(m, drag.what == facade::StepDrag::VEL ? pushforet::PK_VEL : pushforet::PK_PROB, drag.track, drag.step, drag.now, drag.seq() == facade::StepDrag::DS_NEXT);
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && m)
			copy.move(e.mouseDelta.div(getAbsoluteZoom()), [this](Vec p) { return stepAt(p) < 0 ? -1 : shownTrack(m) * 128 + gridBase + stepAt(p); });
		Widget::onDragMove(e);
	}
	void onDragEnd(const event::DragEnd& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag.release())
			ask(m, pushforet::PK_LAST, drag.track, drag.step);
		int a, b;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			if (const facade::StepCopy::End end = copy.release(a, b))
				ask(m, end == facade::StepCopy::COPY ? pushforet::PK_COPY : (copy.mods & GLFW_MOD_SHIFT) ? pushforet::PK_SOFT : pushforet::PK_STEP, b / 128, b % 128,
				    end == facade::StepCopy::COPY ? a : 0);
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && stepHeld.m == m && copy.held < 0)  // clicked again: let go
			stepHeld = StepHeld();
		Widget::onDragEnd(e);
	}
	/// The wheel over a hit: its velocity (Shift: one at a time).
	void onHoverScroll(const event::HoverScroll& e) override {
		int i = m ? stepAt(e.pos) : -1;
		if (i >= 0)
			i += gridBase;  // (lot 1212) the step, not its place on the screen
		if (i < 0 || !(m->surface_.shown.cell[i].load(std::memory_order_relaxed) & 3) || e.scrollDelta.y == 0.f) {
			Widget::onHoverScroll(e);
			return;
		}
		const int notch = core::stepNotch(this, i, true, e.scrollDelta.y);
		if (!notch)
			return e.consume(this);
		bool fine = (APP->window->getMods() & RACK_MOD_MASK) & GLFW_MOD_SHIFT;
		int d = (fine ? 1 : pushforet::kWheelVelocity) * notch;
		ask(m, pushforet::PK_VEL_NUDGE, shownTrack(m), i, d);
		e.consume(this);
	}

	void draw(const DrawArgs& args) override {
		if (!m)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1 || !m)
			return;
		if (!cache.draw(args))
			paintPart(args, P_BASE);
		if (!overCache.draw(args))
			paintPart(args, P_OVER);
		if (!ocurCache.draw(args))
			paintPart(args, P_OCUR);
		if (!curCache.draw(args))
			paintPart(args, P_CUR);
	}
	void paint(const DrawArgs& args) { paintPart(args, P_ALL); }
	void paintPart(const DrawArgs& args, Part part) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const bool all = part == P_ALL, base = all || part == P_BASE, over = all || part == P_OVER, cur = part == P_CUR;
		const bool ocur = part == P_OCUR, split = part == P_OVER;  // (v10) OVER without the steps playing, OCUR them alone
		const pushforet::Shown* s = m ? &m->surface_.shown : nullptr;
		const std::memory_order r = std::memory_order_relaxed;
		int t = s ? clamp(s->track.load(r), 0, kTracks - 1) : 0, mode = s ? s->mode.load(r) : 0, pattern = s ? s->pattern.load(r) : 0;
		int queued = s ? s->queued.load(r) : -1, length = s ? s->length.load(r) : 16, play = s ? s->playStep.load(r) : -1;
		int heldStep = s ? s->held.load(r) : -1;
		if (play >= 0)
			play -= gridBase;
		if (heldStep >= 0)
			heldStep -= gridBase;
		length -= gridBase;
		uint8_t muted = s ? s->muted.load(r) : 0, soloed = s ? s->soloed.load(r) : 0;
		char name[9] = "KICK";
		if (s)
			s->names(t, name);
		int voice = m ? static_cast<int>(std::lround(m->params[foret::trackParam(t, foret::TP_VOICE)].getValue())) : 0;
		char buf[128];

		// --- the first line: the track chosen, big, and its voice.
		const float ty = 16.f;
		float flash = s ? s->flash[t].load(r) : 0.f;
		const float dr = G::discR(rows);
		push::PushColor hueC = pushforet::kTrackHue[t];
		bool silent = (muted >> t) & 1u;
		if (cur) {  // the light lit over its ring, the step playing over its disc
			if (flash > 0.f)
				light(vg, G::kGridX + 4.f, ty, true, hueOf(t), 4.f);
			if (play >= 0 && play < 16 * rows && gridBase + play < kSteps) {
				Vec c = cellCenter(play);
				uint8_t cell = s ? s->cell[gridBase + play].load(r) : 0;
				bool in = play < length, on = (cell & 3) != 0;
				if (in && on && flash > 0.f && !silent) {
					const float vel = s->cellVel[gridBase + play].load(r) / 127.f;
					NVGcolor col = mix(rgbOf((cell & 4) ? pushforet::lockHue(hueC) : hueC), ink(), 0.55f);
					stepDisc(vg, c.x, c.y, dr, 1, vel, col, play % 4 == 0, in);
					if (cell & 8)  // conditional: its dark heart, over the disc again
						disc(vg, c.x, c.y, 2.4f, rgb(kWell));
				}
				ring(vg, c.x, c.y, dr + 1.f, ink(0.95f), 1.5f);
			}
			return;
		}
		if (!all)
			play = -1;  // BASE and OVER: not the step playing (CUR draws it over them)
		if (base) {
			light(vg, G::kGridX + 4.f, ty, all && flash > 0.f, hueOf(t), 4.f);
			text(vg, G::kGridX + 14.f, ty + 1.f, name, kFontBig, hueOf(t), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.6f);
		}
		if (base) {
			float nx = G::kGridX + 14.f + width(vg, name, kFontBig, 0.6f) + 10.f;
			char tn[9] = {};
			if (m)
				m->surface_.shown.names(t, tn);
			std::snprintf(buf, sizeof(buf), "%s  \xC2\xB7  %s", foret::voiceShort(voice), foret::kSoundFamilyLong[foret::soundFamilyOf(tn, voice)]);
			text(vg, nx, ty + 1.5f, buf, kFontScreen, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);

			// At the right of the grid: the step under the mouse, or the pattern, the mode, the length.
			const float rx = patternX() - 8.f;  // the button PATTERN at the right end
			Peek p;
			if (hover >= 0 && peek(m, t, gridBase + hover, p)) {
				char cond[8];
				foret::condName(p.cond, cond, sizeof(cond));
				if (p.on)
					std::snprintf(buf, sizeof(buf), "STEP %d  \xC2\xB7  VEL %d  \xC2\xB7  %d %%  \xC2\xB7  %s  \xC2\xB7  x%d  \xC2\xB7  %+d/24%s", gridBase + hover + 1, p.vel, p.prob, cond, p.ratch, p.micro,
					              p.locks ? string::f("  \xC2\xB7  %d LOCK%s", p.locks, p.locks > 1 ? "S" : "").c_str() : "");
				else
					std::snprintf(buf, sizeof(buf), "STEP %d  \xC2\xB7  EMPTY%s", gridBase + hover + 1, hover >= length ? "  (PAST THE LENGTH)" : "");
				text(vg, rx, ty + 1.f, buf, kFontLabel + 1.f, resin(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			}
			else {
				std::snprintf(buf, sizeof(buf), "%s%s   %s   LEN %d = %s", session::sceneTag(pattern), queued >= 0 ? string::f(" \xE2\x80\xBA %s", session::sceneTag(queued)).c_str() : "", pushforet::kModeNames[mode], length + gridBase,
				              trackBars(m, t, length + gridBase).t);
				text(vg, rx, ty + 1.f, buf, kFontScreen, ink(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
				float x = rx - width(vg, buf, kFontScreen) - 12.f;
				bool fill = s && s->fill.load(r), rec = s && s->record.load(r);
				float morph = s ? s->morph.load(r) : 1.f;
				auto tag = [&](const char* w, NVGcolor c) {
					float tw = width(vg, w, kFontSection) + 12.f;
					x -= tw;
					rrect(vg, x, ty - 7.f, tw, 15.f, 4.f, c);
					text(vg, x + tw / 2.f, ty + 0.5f, w, kFontSection, rgb(0x15100B), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
					x -= 6.f;
				};
				if (fill)
					tag("FILL", rgb(kRec));
				if (rec)
					tag("REC", rgb(kRec));
				if (morph < 1.f)
					tag(string::f("MORPH %d%%", static_cast<int>(morph * 100.f)).c_str(), resin());
			}

			// --- the 64 steps: discs, the size is the velocity.
			if (length > 32) {  // the 32 steps on the pads of the Push (PAGE < >): a bracket at the left
				int pg = s ? s->page.load(r) % 2 : 0;  // (lot 1212) its half of the grid
				float y0 = G::kGridY + 2 * pg * G::cellH(rows) + 3.f;
				rrect(vg, 5.f, y0, 2.5f, 2 * G::cellH(rows) - 6.f, 1.f, resin(0.6f));
			}
			for (int i = 0; i < 16 * rows && gridBase + i < kSteps; i++) {
				Vec c = cellCenter(i);
				uint8_t cell = s ? s->cell[gridBase + i].load(r) : (i % 4 == 0 ? 3 : (i == 6 || i == 14) ? 1 : 0);
				bool in = i < length, on = (cell & 3) != 0;
				int level = cell & 3;
				float vel = s ? s->cellVel[gridBase + i].load(r) / 127.f : level == 3 ? 1.f : level == 2 ? 0.62f : 0.3f;
				const int prob = s && on ? s->cellProb[gridBase + i].load(r) : 100;
				NVGcolor col = rgbOf((cell & 4) ? pushforet::lockHue(hueC) : hueC);
				if (in && on && i == play && flash > 0.f && !silent)
					col = mix(col, ink(), 0.55f);
				stepDisc(vg, c.x, c.y, dr, on ? 1 : 0, vel, alpha(col, silent ? 0.4f : facade::probFade(prob)), i % 4 == 0, in);
				if (in && on && (cell & 8))  // conditional: a dark heart
					disc(vg, c.x, c.y, 2.4f, rgb(kWell));
				if (in)
					facade::probMark(vg, c.x + G::kCellW / 2.f, c.y - G::cellH(rows) / 2.f + 5.f, prob);
				if (i == hover && m)
					ring(vg, c.x, c.y, dr + 2.f, resin(0.8f), 1.2f);
				if (m && m->surface_.editor.lockStep.load(r) == pushforet::editLockKey(t, gridBase + i))
					ring(vg, c.x, c.y, dr + 3.f, rgb(kLock), 1.6f);
				if (i == play || i == heldStep)
					ring(vg, c.x, c.y, dr + 1.f, ink(i == play ? 0.95f : 0.6f), 1.5f);
			}
			if (const int i = drag.step - gridBase; drag.on(drag.step, t) && i >= 0 && i < 16 * rows)
				facade::stepBubble(vg, drag, cellCenter(i), box.size.x, ink(), hueOf(t));
			copy.draw(vg, hueOf(t), [this, t](int at, math::Rect& r) {
				const int i = at % 128 - gridBase;
				const Vec size(G::kCellW, G::cellH(rows));
				r = math::Rect(cellCenter(i).minus(size.div(2.f)), size);
				return at / 128 == t && i >= 0 && i < 16 * rows;
			});
		}

		if (ocur) {  // (v10) the step each track plays and its light, over OVER
			for (int k = 0; k < kTracks; k++) {
				float y = rowY(k), h = G::kRowH, mid = y + h / 2.f;
				float kf = s ? s->flash[k].load(r) : 0.f;
				if (kf > 0.f)
					light(vg, G::kTracksX + 4.f, mid, true, hueOf(k), 3.f);
				int kPlay = s ? s->playing[k].load(r) : -1;
				if (kPlay < 0 || kPlay >= 64)  // (lot 1212) the rows show the first 64 steps
					continue;
				uint8_t cell = s ? s->all[k][kPlay].load(r) : 0;
				bool on = (cell & 3) != 0;
				nvgBeginPath(vg);
				nvgRoundedRect(vg, miniX(kPlay), y + 3.f, 2.6f, h - 6.f, 1.f);
				nvgFillColor(vg, on && kf > 0.f ? ink() : ink(on ? 0.7f : 0.35f));
				nvgFill(vg);
			}
			return;
		}
		if (over) {
			// --- the eight tracks at once.
			// (28/12) A track whose length is not the others': said over the rows, and its number at the end of its row.
			const int usual = s ? usualLength(*s) : 16;
			std::string odd;
			int odds = 0;
			for (int k = 0; s && k < kTracks; k++)
				if (const int len = s->lengths[k].load(r); len != usual) {
					odd = ++odds == 1 ? string::f("TRACK %d: %d STEPS = %s", k + 1, len, trackBars(m, k, len).t) : string::f("%d TRACKS OF ANOTHER LENGTH", odds);
				}
			const float oddW = odds ? width(vg, odd.c_str(), kFontSection) + 10.f : 0.f;
			section(vg, G::kTracksX, ty + 1.f, "TRACKS", G::kScreenW - 12.f - oddW);
			if (odds)
				text(vg, G::kScreenW - 12.f, ty + 1.f, odd.c_str(), kFontSection, rgb(kSolo), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			for (int k = 0; k < kTracks; k++) {
				float y = rowY(k), h = G::kRowH, mid = y + h / 2.f;
				bool kOff = (muted >> k) & 1u;
				if (k == t)
					rrect(vg, G::kTracksX - 6.f, y + 0.5f, G::kScreenW - G::kTracksX - 4.f, h - 1.f, 3.f, hueOf(k, 0.13f));
				float kf = s ? s->flash[k].load(r) : 0.f;
				light(vg, G::kTracksX + 4.f, mid, !split && kf > 0.f, hueOf(k), 3.f);  // (v10) lit by OCUR
				char kn[9];
				if (s)
					s->names(k, kn);
				else
					std::snprintf(kn, sizeof(kn), "%s", kDemoNames[k]);
				std::snprintf(buf, sizeof(buf), "%d %s", k + 1, kn);
				textCut(vg, G::kTracksX + 14.f, mid + 0.5f, buf, kFontLabel, k == t ? hueOf(k) : (kOff ? faint() : ink()), G::kNameW);
				bool mOn = kOff && !(soloed && !((soloed >> k) & 1u)), sOn = (soloed >> k) & 1u;
				key(vg, muteX(), y + 1.5f, G::kMsW, h - 3.f, mOn, rgb(kMute), "M", kFontMin, !mOn);
				key(vg, muteX() + G::kMsW + 2.f, y + 1.5f, G::kMsW, h - 3.f, sOn, rgb(kSolo), "S", kFontMin, !sOn);
				int len = s ? s->lengths[k].load(r) : 16, kPlay = split ? -1 : (s ? s->playing[k].load(r) : -1);
				push::PushColor kc = pushforet::kTrackHue[k];
				for (int i = 0; i < 64 && i < kSteps; i++) {  // (lot 1212) the first 64 of 128: the row's width
					uint8_t cell = s ? s->all[k][i].load(r) : (k < 3 && i % (k + 2) == 0 ? 2 : 0);
					bool in = i < len, on = (cell & 3) != 0;
					NVGcolor c;
					if (i == kPlay)
						c = on && kf > 0.f ? ink() : ink(on ? 0.7f : 0.35f);
					else if (!in)
						c = ink(0.04f);
					else if (!on)
						c = ink(i % 4 == 0 ? 0.14f : 0.07f);
					else {
						float b = (cell & 3) == 3 ? 1.f : (cell & 3) == 2 ? 0.75f : 0.45f;
						c = rgbOf((cell & 4) ? pushforet::lockHue(kc) : kc, kOff ? b * 0.4f : b);
					}
					nvgBeginPath(vg);
					nvgRoundedRect(vg, miniX(i), y + 3.f, 2.6f, h - 6.f, 1.f);
					nvgFillColor(vg, c);
					nvgFill(vg);
				}
				if (len != usual && (len <= 56 || len > 64)) {  // over the end of the row: nothing of it is there, or more is past it
					std::snprintf(buf, sizeof(buf), "%d", len);
					rrect(vg, miniX(57) - 1.f, y + 1.5f, 25.f, h - 3.f, 2.f, rgb(kWell));
					text(vg, miniX(57) + 11.5f, mid + 0.5f, buf, kFontSection, rgb(kSolo), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
				}
			}
		}
	}
};

/// The keys under the screen: the eight scenes (their clicks: facades/Editor.hpp
/// EditorScenes, over them), the row of Clip as keys (PAGE < >, LENGTH - +,
/// EUCLID, ROTATE, DOUBLE, FILL held; Shift + click = with the Push's Shift),
/// the ENERGY gauge (the touch strip, FILL past its mark).
struct ClipKeys : widget::Widget APP_SPOTS {
#ifdef PUSHRACK_APP
	bool spot(const char* word, math::Rect& out) override {
		const int b = same(word, "HOLD") || same(word, "FILL") ? int(pushforet::CT_FILL) : same(word, "EUCLID") ? int(pushforet::CT_EUCLID) : same(word, "ROTATE") ? int(pushforet::CT_ROTATE) : same(word, "DOUBLE") ? int(pushforet::CT_DOUBLE) : -1;
		return b >= 0 && place(this, math::Rect(Vec(lx(toolX(b)), 0.f), Vec(toolW(b), G::kKeyH)), out);
	}
	int grip() const override { return 0; }
#endif
	facade::FbCache cache{0.f};
	M* m = nullptr;
	bool fillDown = false;
	void step() override {
		core::PaintSig g;
		g.addBool(fillDown);
		if (m) {
			addShownDrawn(g, m->surface_.shown);  // (perf GPU) not the meters
			g.addFloat(m->params[M::ENERGY_PARAM].getValue());
			if (m->surface_.shown.queued.load(std::memory_order_relaxed) >= 0)
				g.addBlink(system::getTime(), 0.5);  // the scene that waits
		}
		g.addInt(session::shownPage());  // (patterns32) the page of scenes shown
		cache.step(this, g.h);
		widget::Widget::step();
	}
	// Local x: the panel's minus the box's.
	float lx(float x) const { return x - box.pos.x; }
	int toolAt(Vec p) const {
		if (p.y < 0.f || p.y > G::kKeyH)
			return -1;
		for (int b = 0; b < push::kRowButtons; b++)
			if (p.x >= lx(toolX(b)) && p.x < lx(toolX(b)) + toolW(b))
				return b;
		return -1;
	}
	void onButton(const event::Button& e) override {
		int b = m ? toolAt(e.pos) : -1;
		if (b < 0) {
			Widget::onButton(e);
			return;
		}
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			int t = shownTrack(m);
			bool shift = (e.mods & RACK_MOD_MASK) & GLFW_MOD_SHIFT;
			if (b == pushforet::CT_FILL) {  // held while the button is down
				ask(m, pushforet::PK_FILL, t, -1, 1);
				fillDown = true;
			}
			else
				ask(m, pushforet::PK_TOOL, t, -1, b, shift);
		}
		e.consume(this);
	}
	void onDragEnd(const event::DragEnd& e) override {
		if (fillDown) {
			fillDown = false;
			ask(m, pushforet::PK_FILL, shownTrack(m), -1, 0);
		}
		Widget::onDragEnd(e);
	}
	void draw(const DrawArgs& args) override {
		if (!m)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && m && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const pushforet::Shown* s = m ? &m->surface_.shown : nullptr;
		const std::memory_order r = std::memory_order_relaxed;
		// The scenes.
		int pattern = s ? s->pattern.load(r) : 0, queued = s ? s->queued.load(r) : -1;
		uint32_t used = s ? s->used.load(r) : 0x0Fu;
		bool blink = std::fmod(system::getTime(), 0.5) < 0.25;
		char n[24];
		for (int b = 0; b < push::kSceneButtons; b++) {  // (patterns32) the rack's page shown: "B3"
			const int p = session::buttonPattern(b);
			float x = lx(G::kSceneX + b * G::kScenePitch);
			bool on = p == pattern, next = p == queued && blink, has = (used >> p) & 1u;
			std::snprintf(n, sizeof(n), "%s", session::sceneTag(p));
			key(vg, x, 0.f, G::kSceneW, G::kKeyH, on || next, on ? resin() : resin(0.5f), n, kFontLabel, !has);
		}
		// The row of Clip.
		int len = s ? s->length.load(r) : 16, page = s ? s->page.load(r) : 0;
		int pulses = s ? s->pulses.load(r) : 0, rotate = s ? s->rotate.load(r) : 0;
		bool fill = fillDown || (s && (s->fillHeld.load(r) || s->fill.load(r)));
		int pages = core::pagesOf(len);
		for (int b = 0; b < push::kRowButtons; b++) {
			bool lit = false, off = false;
			const char* word = "";
			switch (b) {
				case core::ROW_PAGE_BACK: word = nullptr; off = !(len > 32 && page > 0); break;
				case core::ROW_PAGE_NEXT: word = nullptr; off = !(len > 32 && page < pages - 1); break;
				case core::ROW_LEN_DOWN: word = "\xE2\x88\x92"; break;
				case core::ROW_LEN_UP: word = "+"; break;
				case pushforet::CT_EUCLID:
					std::snprintf(n, sizeof(n), "%d / %d", pulses, len);
					word = pulses > 0 ? n : "OFF";
					lit = pulses > 0;
					break;
				case pushforet::CT_ROTATE: {
					static char rb[8];
					std::snprintf(rb, sizeof(rb), "%d", rotate);
					word = rb;
					off = pulses <= 0;
					break;
				}
				case pushforet::CT_DOUBLE: word = 2 * len <= kSteps ? "\xC3\x97" "2" : "128"; off = 2 * len > kSteps; break;
				case pushforet::CT_FILL: word = fill ? "ON" : "HOLD"; lit = fill; break;
				default: break;
			}
			key(vg, lx(toolX(b)), 0.f, toolW(b), G::kKeyH, lit, b == pushforet::CT_FILL ? rgb(kRec) : resin(), word, kFontLabel, off);
			if (!word) {  // PAGE: a triangle
				float cx = lx(toolX(b)) + toolW(b) / 2.f, cy = G::kKeyH / 2.f, d = b == core::ROW_PAGE_BACK ? -1.f : 1.f;
				nvgBeginPath(vg);
				nvgMoveTo(vg, cx + 4.f * d, cy);
				nvgLineTo(vg, cx - 3.f * d, cy - 4.5f);
				nvgLineTo(vg, cx - 3.f * d, cy + 4.5f);
				nvgClosePath(vg);
				nvgFillColor(vg, off ? faint() : ink());
				nvgFill(vg);
			}
			if (!word) {  // PAGE: a triangle
				float cx = lx(toolX(b)) + toolW(b) / 2.f, cy = G::kKeyH / 2.f, d = b == core::ROW_PAGE_BACK ? -1.f : 1.f;
				nvgBeginPath(vg);
				nvgMoveTo(vg, cx + 4.f * d, cy);
				nvgLineTo(vg, cx - 3.f * d, cy - 4.5f);
				nvgLineTo(vg, cx - 3.f * d, cy + 4.5f);
				nvgClosePath(vg);
				nvgFillColor(vg, off ? faint() : ink());
				nvgFill(vg);
			}
		}
		// ENERGY: the touch strip, the middle (as written) and the FILL mark.
		float e = m ? clamp(m->params[M::ENERGY_PARAM].getValue(), 0.f, 1.f) : 0.5f;
		float gx = lx(G::kEnergyX), gw = G::kEnergyW, gy = 5.f, gh = 10.f;
		rrect(vg, gx, gy, gw, gh, gh / 2.f, nvgRGBA(0, 0, 0, 130));
		nvgBeginPath(vg);
		nvgRoundedRect(vg, gx, gy, std::max(gh, gw * e), gh, gh / 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, gx, 0.f, gx + gw, 0.f, resin(0.35f), resin()));
		nvgFill(vg);
		vline(vg, gx + gw * 0.5f, gy - 3.f, gy + gh + 3.f, ink(0.45f));
		vline(vg, gx + gw * foret::kFillEnergy, gy - 3.f, gy + gh + 3.f, rgb(kRec, 0.9f));
	}
};

const facade::Help kForetHelp = {
	"FORET: eight tracks, built for the Push",
	"A cable in MIX L / R takes the machine out of Push Core's mixer; a cable in a track's output takes that track out of the mix.",
	{
		"Note = PLAY, Clip = STEP, Track = the console, Device = the eight tabs. In / Out = the track before / after. Scene buttons = the 32 scenes (A1-D8: the buttons = the rack's page shown) (pattern and sound): tap = next bar, Shift + tap = now, hold = store (empty, or the one that plays); AUTO STORE on (SEQ 1/5, encoder 8): a scene left keeps its sound, Undo takes it back; MORPH (MACHINE) glides. Strip = ENERGY. Undo: sixteen levels (a turn, a step, a kit, a scene recalled), Shift + Undo = redo.",
		"STEP (the grammar of every machine): rows 8-5 = 32 steps of the selected track, rows 4-1 = the tracks (row 4 the alternate sound, 3 play / select, 2 solo, 1 mute). Lower row = the eight tabs of Device (a step held too); Left / Right = the pages (Shift: follow the playhead); LEN = SEQ 1 or Fixed Length + step; EUCLID, ROTATE = SEQ; Fixed Length + Double = LEN x2 of the track, Fixed Length + Left / Right = LEN - / +, Shift + Fixed Length + Left / Right = ROTATE; Shift + Accent held = FILL. Tap = a hit, a short tap = erased, Shift + step = soft (40), Fixed Length + step = last step, Duplicate + step + step = copy, Delete + step = cleared.",
		"A step held: the encoders are NOTE (its tune) VEL LENGTH (its decay) PROB COND MICRO RATCH, SLIDE --; the row COND < > PROB < > RATCH < > EARLY LATE; Accent = its accent. Delete + NOTE / LENGTH = that lock off.",
		"PLAY: left 4x4 = the eight tracks (lower two rows) and their ALTERNATE sounds (upper two: hold the pad + turn an encoder, the display says ALT); right = note repeat rates, repeat velocity, latch. The row above the pads (Note, Track) = the tracks, Shift = mute.",
		"TRACK = the console: a column a track, row 1 mute, 2 solo, rows 3-8 the level fader (the lit top again = 0); Shift: the pads of a column = its pan (eight notches, row 5 the centre). Encoders = the eight levels, Shift = the pans.",
		"Record writes the hits with their timing; Double; Quantize. Repeat held = roll, the rates on the scene buttons. Pressure (MOD 2/4 Press>) acts on every voice.",
		"Device: SOURCE (1/2 the voice's first controls, level, pan, voice, family; 2/2 its further controls, the pitch envelope), FILTER (OFF, LP / HP / BP, LP / HP 24, MS-20, SEM), AMP, FX (1/7 the selected track: its Own Echo and Own Rvb sends, duck, EQ, choke, retrig; 2/7 TRK INSERT, 3/7 TRK INSERT 2: its insert; 4/7 DYN: REVERB / ECHO, the sends to Push Core's shared reverb and echo, then DUCK / GATE / GLUE / GLUE+ on encoder 3 and their settings on 4-8; 5/7 OWN ECHO: FORET's own echo, TIME, FEEDBACK, TONE, LEVEL, HiCut, LoCut, Ping, FX Duck; 6/7 OWN VERB: its own reverb, SIZE, TONE, LEVEL, Pre-delay, Damp; 7/7 REVERB/ECHO/DUCK, Device there = CORE FX, Core's reverb and echo), MOD (1/4 the LFO, 2/4 the pressure, 3/4 CV IN, 4/4 CV OUT: the assignable jacks), SEQ (1/5 length, Euclid, rotation, ENERGY mode, the chain, FILL, AUTO STORE; 2/5 GEN; 3/5 EUCLID; 4/5 STEP: a held step's NOTE VEL LENGTH PROB COND MICRO RATCH SLIDE; 5/5 EUCLID 2), MACHINE (the bus: 1/4 master, MORPH, RATE, ENERGY, glue, tape, the side chain; 2/4 MST INSERT, 3/4 MST INSERT 2: the insert of the master bus; 4/4 SCALE), + = KIT (the eight voices; Shift + an encoder = the next family: 808, 909, CR-78, 606, SYNTH, ACOUSTIC), as tabs on the row above the pads; Device again = the next sub-page, Add Effect = FX 2/7 TRK INSERT.",
		"ACOUSTIC voices (after DRUMSYNT): darbuka DOUM, TEK, KA, djembe, bendir, riqq, tabla NA (dayan) and GE (bayan), hang, singing bowl, kalimba, shaker, wood block, claves, cajon, udu. TUNE, DECAY, then CTRL 1 = what the pad's pressure reaches (DAMP, BEND, SHAKE) and CTRL 2 = the stroke (POSITION, STROKE, GLIDE, BEAT...). The velocity changes the timbre. HANG, BOWL and KALIMBA play the degrees of Core's mood (NOTE), TABLA NA sits on Core's root.",
		"DRUM SYNTHS and TICKS (after SCRATCH in the list): DFAM (Moog's: two VCOs, noise, the ladder; CTRL 1 = FM, the pressure; CTRL 2 = CUTOFF; "
		"SOURCE 2/2: VCO 2, NOISE, RESO, PITCH EG, SEQ, PATTERN: with SEQ up each hit plays the next of its own 8 steps, so a track of plain hits is "
		"a DFAM sequence; kit DFAM), MBASE 11 (Jomox's hard short kick, in KICK: DRIVE on the pressure, PITCH EG, P.DECAY, PULSE, NOISE; kit FREETEK), the kit INDUS (industrial techno: CLANK and ANVIL on the Basimilus' METAL, a PIPE through FOLD, the tam-tam, metal hats; Browse > BREAKS/DNB, GEN style INDUS), "
		"and the ticks in SYNTH/FX: SDS-V (tone and noise, press = noise), SYNCUSS (the Syncussion's sweep and LFO, press = the LFO), BLIP, ZAP.",
		"SIMMONS SDS-V (lot 0312): SDS KICK (last of KICK) and SDS SNR (last of SNARE/CLAP): TUNE, DECAY, NOISE (the pressure), BEND, then CLICK; the snare FILTER (its noise) then CLICK. Kits SIMMONS (Browse > HIPHOP/LOFI) and DRUMSYN (Browse > PSY CHILL: the SDS-V kick, a DFAM rolling between the kicks, Simmons toms, a Syncussion laser); GEN draws them in PSY, FOREST, HITECH, DnB, BREAK, and DFAM in TECHNO. "
		"SAMPLE: EXTRA 4 = SP-1200, the E-mu's colour (12 bits at 26 kHz): OFF (the middle), SP FIX (its filter), SP DYN (the filter closes with the sound), SP RAW (none); DROP FIX, DROP DYN, DROP RAW = the same, tuned by its stored samples (tune it down: the steps grow). GEN gives BOOMBAP (most tracks), DOWNTMPO and BREAK the SP-1200 on the track's insert (CRUSH, MODEL SP1200) when it is empty.",
		"BYTEBEAT and MORSING (lot 0312): BYTEBEAT (last of SYNTH/FX, after ZAP), SPORE's 8-bit formulas struck: TUNE, DECAY, SHIFT (the pressure), FORMULA, then OP, FLIP, RATE, BITS, SMOOTH; MORSING (last of TONAL), the jaw harp plucked in Core's key: NOTE, DECAY, MOUTH (the pressure), TWANG, then SWEEP, WAH, Q, REED, BREATH.",
		"DRUM BOXES (lot 2412), last of each instrument's list: DRM (Vermona DRM1), MP (Korg Mini Pops 7), ER (Korg ER-1), 110 (Boss DR-110), P23 (SOMA Pulsar-23), KPR (Korg KPR-77), TS (Tama Techstar); "
		"then the Elektron Machinedrum (MD = TRX, EFM = FM, E12, PI = modelled), AR (Analog Rytm), ND (Nord Drum), VK (Volca Kick), VB (Volca Beats); then XB (Jomox XBase 09: XB REV plays its metals backwards), PK (Erica Perkons: MODE has three places, DECAY at the end = a drone of 8 s), PB (Ciat-Lonbarde Plumbutter: gongs that answer at their own pace), "
		"DMX (Oberheim: 8 bits, a memory that stops, tuned by its clock) and the HARDCORE box: GABBER K, PIEP K, SAW K, TRIBE K, TERROR K, HC SNARE, ANVIL, distorted by themselves. "
		"Six boxes no one sells (lot 2512c): TB (TUBES, a box of valves: VALVE, CHOKE, CONTACT = the wiper bounces), BN (BENT, a sample memory rewired: ADDR and DATA choose the wires, LOOP on the pressure, BANK), MT (MOUTH, beatbox: VOWEL on the pressure), LG (VACTROL: struck before it is dark, it opens more, AFTERGLO), "
		"MS (MESH, a skin or a sheet of metal computed point by point: STICK, PLACE, STIFF, TENSION), MO (MOTORS: stepping motor, solenoid, relay, printer, servo, shutter, air). "
		"Eight boxes that are matters and places (lot 2512d): WT (WATER: bubbles, RISE = their pitch climbs; WT HAND is a river struck with cupped hands), GL (GLASS: SHAPE from flared to straight, FILL pours into it, the rubbed rim, the pane that buzzes, the shards), PP (PAPER: STIFF from tissue to card, GRAIN from a rustle to a few big cracks), "
		"WR (WIRES: a blow far away falls in pitch, LENGTH = how far, ECHOES; the ice sings, the ruler pulled in), PH (PHONE: KEY chooses the two tones, CALL dial ring busy error, BAUD, LINE = heard down the wire), RD (RADIO: lightning, spark, squelch, Morse, a heterodyne for a bass, whistlers; STATIC, BAND), FA (FAUNA: grouse, woodpecker, cricket, cicada, frogs, bird; FAR = across the clearing), PL (PALMAS: claps, heels, finger snaps, chest; HANDS = how many). "
		"Six more (lot 2612): DS (DISCO, the drum synthesizers of 1976: a sweep that a fast saw shakes, FM on the pressure; the filter that sings and falls; the siren), LS (LARSEN, every hit wakes a loop in tune: FEED from a dead drum to a howl, GRUNGE folds it, MODE and SWEEP choose the harmonic that wins), "
		"PR (PREPARED, a piano with a bolt, a loose nut, an eraser, a coin, a sheet of paper in its strings: WEIGHT and PLACE move the harmonics, LOOSE = how the nut dances), SC (SCRAP: an oil barrel and its LIQUID, a dropped tube, a chain, a blade bent as it rings, a hub cap that spins down, a grinder, a spray can), "
		"GT (GATED: ROOM, HOLD, SIZE = the great room of 1980 and the gate that shuts it, GRAIN its converter; a snare backwards, the orchestra on one beat with CHORD), SW (SWARM: seven tones; SPREAD how far apart, LOCK pulls them into one voice). "
		"Then the TR-707 (its converter, its memories that stop, the envelopes after them; the words made here, not one of Roland's samples): TUNE = its clock, DECAY longer than the machine past the middle, TONE; every control in the middle = the machine. "
		"The sounds of a track by machine: Shift + rows 8 to 4 = the thirty-eight boxes, or encoder 1. A kit each: Browse > MACHINES, MACHINES 2, 3 and 4, MATTER and MATTER/707, after the sixteen pages of the scene buttons (encoder 2 = the next family; pages 17, 19, 23, 25, 27 and 29 with the pattern, 18, 20, 24, 26, 28 and 30 the sound alone). "
		"The pressure reaches CTRL 1: WAVE, FM, RING, NOISE; on the PULSAR-23 it also holds the sound as long as the pad is down, and HOLD keeps it up to 8 s: a drum becomes a drone.",
		"PERCUSSION OF THE WORLD (lot 2512), physical models at the end of each instrument's list, under ACOUSTIC by machine. HANDDRUM: TABLA (CTRL 2 = the bol: NA TIN TUN TE GE KE DHA DHIN; the pressure = MEEND, the palm that bends the bass drum; GLIDE, BAYAN, SYAHI, FINGER), GHATAM, TAMBORIM. "
		"TOM: DUNUN (with its iron bell), SHIME (FLAM, TENSION), REPIQUE (STICK RIM HAND SLAP). WOOD: TEMPLE B (five blocks). SHAKER: GUIRO, GUIRA (LONG SHORT TWO WAY; the pressure keeps scraping), CAXIXI. COWBELL: CENCERRO (neck .. mouth). TAMB: GHUNGROO. "
		"METAL: SAGAT (ring .. closed; low = manjira), KRAKEB (ROLL = one to four clacks), OPERA G (GLIDE: the large gong falls, the small one rises), KANE (CHON CHI CHIKI), FLEXATON (the pressure = the thumb). SNARE: BR SWISH, the brushes' swish (HALF CIRCLE TAP DRAG FAN), beside BRUSH, the tap. "
		"In Core's key: STEELPAN (COUPLE = the octave that blooms after the hit), BALAFON (BUZZ), ANGKLUNG, BERIMBAU (DONG TCHI DIN; the pressure shuts the gourd), GOPICHND (the pressure squeezes, up to an octave). SYNTH/FX: RAINSTIK (the pressure keeps it falling). "
		"A stroke locked on a step (hold the step, CTRL 2) writes a phrase of bols. Kits INDIA, AFRICA, DESERT, CAPOEIRA, CARIBE, TAIKO, BRUSHES: Browse > WORLD (page 21 with the pattern, 22 the sound alone).",
		"Hold a step + turn a tab = a lock on that step (eight a step, Delete too = off). Hold an alternate pad + turn = its alternate sound. The kick is published: RACINE (and every machine with a Duck) ducks under it with no cable, and RACINE's GEN reads the steps of the kick (avoids them or lands on them).",
		"A held step (26/10/2026): in Note as in Clip, the encoders are its attributes (NOTE VEL LENGTH PROB COND MICRO RATCH), Accent = its accent; with a page of Device open, its locks. The first line says which: STEP 5 = ATTRS / STEP 5 = LOCKS.",

		"ENERGY track by track (Device > SEQ 1/5, encoder 4 E.Mode): OFF (the track ignores ENERGY and its FILL; FILL held still counts), EUCLID (ENERGY moves the pulses of the track's Euclid around their number), THIN (the soft steps out below the middle), GHOST (ghost notes above it), THIN+GH (both, as before). The ghosts are dealt by the track and the bar: the same ENERGY plays the same ghosts. A kit loaded: its kick OFF. A patch of before plays as it did.",
		"SEQ 3/5 EUCLID: PULSES, ROTATE, LENGTH, ACC PULSES and ACC ROT (accents as an Euclid of their own), PROB and VEL of the Euclid's hits (VEL 0 = each step's own), FILL+ (pulses more while FILL is on). SEQ 5/5 EUCLID 2: a second Euclid of the same length joined to the first, OR (both), AND (common), XOR (one of them), SUB (the first less the second).",
		"GEN and MUTATE: New = MUTATE (a variation of the tracks not kept, as strong as MUTATE), Shift + New = GEN (a new pattern on the tracks not kept, a new seed, on the next bar when it plays; Undo = back). SEQ 2/5 GEN: STYLE (PSY, PSYCHILL, TECHNO, HOUSE, DnB, BREAK, DUB, ORIENT; eight more: Shift + New held + row 3; then Shift + New held + Right = page 3 TEKNO HARDTEK HARDTECH HARDCORE GOA FULLON DARKPSY HITECH, page 4 AMBIENT DOWNTMPO TRIBE FOREST INDUS), DENSITY, SWING, GHOSTS, FILLS, COMPLEX, TARGET, MUTATE; a turn re-shapes the pattern GEN wrote (the same dice); row 8 = KEEP (a pad a track). ORIENT: the kick's length 14 or 28 = 7/8, 18 or 36 = 9/8. Each track plays the role of its voice (the kick = SC Trk's track). The editor: SEQ > GEN, STYLE, KEEP, MUTATE.",
		"Browse: the factory kits by family, a page each: scene 1-8 = FOREST PSY, PSY CHILL, ACOUSTIC, TECHNO, HOUSE, BREAKS/DNB, HIPHOP/LOFI, INIT with their pattern, Shift + scene = the same, the sound alone; encoder 1 = the kit, encoder 2 = the next family. User in Browse = your own, sorted by family (a kit takes the family of the kit it came from; encoder 3 = move the highlighted one to another family). A track set to the voice NONE plays nothing. User = save into your bank (Clip: kit + pattern, Note / Track: the kit, Device > SEQ: the pattern).",
		"The voices by family: KICK, SNARE/CLAP, HATS/CYMB, TOMS/CONGA, PERC, HAND DRUM, TONAL, SYNTH, NONE. FAMILY (2026-11-03, page 1 encoder 8, next to VOICE; Shift + a VOICE of Device > KIT; the editor's Family cell) chooses the instrument: EMPTY, KICK, CLAP, SNARE, CH, OH, CYMBAL, TOM ... and the track takes the voice it had last there; VOICE then turns only inside it (KICK: the kicks, \"KICK 3/14 PSY KICK\"). LENGTH stays on SEQ 1/5 and Fixed Length + a step. On the panel: right click a track = its family first, then every family.",
		"The panel with the mouse (what the Push does, each edit one entry of the same Undo): the pattern screen shows 64 steps of the selected track (of 128: the half where the Push's page is) as discs (the bigger, the louder); click = a hit (100) / erased, Shift + click = soft (40) / back to 100, Alt + click = the last step, " RACK_MOD_CTRL_NAME " + drag = the step copied where it is let go, the wheel = the velocity (Shift: by one), right click = the step's menu (velocity, accent, probability, condition, ratchet, micro-timing, its locks to see and take off, copy, erase). The step under the mouse is written on the first line of the screen. The track's name on that line = its voices. A strip's name = select its track (the steps and the editor go to it), its voice line or a right click = the voices by family (the track is selected too); M / S = mute / solo.",
		"The eight tracks at the right of the screen, a row each: click = select (the editor too), right click = the voices, M / S; the step that plays white, bright on a hit, the light of the track that strikes. Under the screen: the 32 scenes (A1-D8: the buttons = the rack's page shown), then the row of Clip as keys (PAGE < >, LENGTH - +, EUCLID with its pulses, ROTATE, DOUBLE = LEN x2, FILL held; Shift + click = with the Push's Shift), then the ENERGY gauge (the touch strip: the middle = as written, the red mark = FILL). UNDO / REDO are on the editor's bar.",
		facade::kEditorHelp,
		"FORET's editor (bottom left): the tracks 1-8 on the left (what is edited; they move neither the steps nor the Push's track; a click on a strip, on a row of the tracks or in the menu of a sound brings the steps and the editor to that track), the eight tabs; SOURCE names the voice's own controls, KIT the tracks. The bar = UNDO, REDO, x2 (Double), QUANT (Quantize the track shown), KIT (the 32 factory kits by family, with their pattern or the sound only), USER (save, load by family, move a kit to another family); SEQ adds CLEAR (Delete + track pad) and COPY TO (Duplicate + track pad). "
		"The scenes under the screen: click = next bar, Shift + click = now, held = store (if empty, or it plays), right click = go, store, copy, clear. A step's locks: right click on the step > Settings of this step only (the step framed in yellow), then turn the track's cells. The alternate sound of a track: its voice line > Alternate sound in the editor. "
		"The strips are the console, bottom right (name, voice, the waveform as it plays, meter, LEVEL the big knob, PAN, M, S): their effect chain is in the editor (FILTER, AMP, FX, MOD). MASTER ends the row, with the insert of the master bus. Every jack is in the bay at the top right: MOD IN 1-4 with their AMOUNT, CV OUT 1-2, MIX L / R, TRIG (the eight triggers on one cable), and each track's own OUT in its colour (an output wears two rings).",
		facade::kModHelp,
		facade::kInitHelp,
		facade::kLiveHelp,
		core::kInsertHelp,
		"FORET's insert is on the master bus (one for the machine; Device > MACHINE 2/4 MST INSERT, 3/4 MST INSERT 2): PRE = on the dry sum of the tracks, before the bus (the sends go "
		"to the echo and the reverb as they are; the glue and the tape take the insert's sound); POST = at the very end, after the "
		"master. Each scene keeps its insert, the kits of your bank too; a factory kit leaves it as it is. The track outputs stay dry of it.",
		"Each track has an insert of its own too (Device > FX 2/7 TRK INSERT, 3/7 TRK INSERT 2, of the selected track; the header says "
		"FX:TRK INSERT, MACH:MST INSERT (MACHINE 2/4, 3/4) being the master bus's): the same effects and the same encoders (1 = the effect, Shift = a family, 2 = MIX, "
		"3 = the slot A / B, 4-8 = its settings), one place: after the track's EQ, before its level, pan and sends; the track's own output takes it. A stereo "
		"effect makes the track stereo (PAN = a balance). Add Effect opens it (FX 2/7). Kept with the track: Undo, the scenes, "
		"your bank's kits, the patch; a factory kit has none. The panel: the editor's FX tab of the track, or a right click on a strip's waveform.",
		"FORET's targets (Device > MOD:CV IN): every setting of the tabs, of the track chosen (*:CUTOFF: it follows the track selected) or of one track (3:DECAY), and the machine's (MASTER, MORPH, ENERGY, the bus, the side chain). LEARN takes the track chosen (in Track and with Shift, the encoder's own track). A step locked on that setting plays its lock. "
		"CV OUT (MOD:CV OUT): KICK ENV (the side chain FORET publishes), TRIG and TRK ENV of the selected track, ACCENT (a hit of velocity 110 or more on any track), LFO (the selected track's), ENERGY, MORPH (a scene morphing in, 0 V at rest), or a setting as it plays.",
	},
	true,
};

}  // namespace

/// The bank by family (Families.hpp, core/UserBank.hpp): a submenu a family
/// with its files (a click = loaded), then "Move to another family": a kit
/// of the bank into another family (its file rewritten; a pattern stays
/// PATTERN). The same as encoder 3 on Browse's USER page.
void userBankMenu(M* module, ui::Menu* menu) {
	if (!module)
		return;
	int n = module->userBank_.count();
	if (n <= 0) {
		menu->addChild(createMenuLabel("Nothing saved yet (User saves what you edit)"));
		return;
	}
	menu->addChild(new ui::MenuSeparator);
	for (int i = 0; i < n;) {
		int tag = module->userBank_.tag(i), from = i;
		while (i < n && module->userBank_.tag(i) == tag)
			i++;
		int to = i;
		menu->addChild(createSubmenuItem(foret::bankFamilyName(tag), string::f("%d", to - from), [module, from, to](ui::Menu* sub) {
			for (int k = from; k < to; k++)
				sub->addChild(createMenuItem(std::string("Load ") + module->userBank_.name(k), "", [module, k]() { module->userBank_.askLoad(k); }));
		}));
	}
	menu->addChild(createSubmenuItem("Move to another family", "", [module, n](ui::Menu* sub) {
		for (int k = 0; k < n; k++) {
			int tag = module->userBank_.tag(k);
			if (tag == foret::kBankPattern)
				continue;
			sub->addChild(createSubmenuItem(module->userBank_.name(k), foret::bankFamilyName(tag), [module, k, tag](ui::Menu* sub2) {
				if (foret::isSoundTag(tag)) {  // a track's sound: among the families of sounds (2026-11-03)
					for (int f = 0; f < foret::kSoundFamilies; f++)
						sub2->addChild(createCheckMenuItem(foret::kSoundBankName[f], "", [tag, f]() { return tag == foret::soundTag(f); }, [module, k, f]() { module->userBank_.askTag(k, foret::soundTag(f)); }));
					return;
				}
				for (int f = 0; f < foret::kBankFamilies; f++) {
					if (f == foret::kBankPattern)
						continue;
					sub2->addChild(createCheckMenuItem(foret::bankFamilyName(f), "", [tag, f]() { return tag == f; }, [module, k, f]() { module->userBank_.askTag(k, f); }));
				}
			}));
		}
	}));
}

// --- the editor of the panel ------------------------------------------------------------------
/// The buttons of the Push on FORET (pushforet::PanelAction), in the bar and in PAS.
enum ForetMenu { FM_KIT = 1000, FM_USER, FM_COPY, FM_GEN_STYLE, FM_GEN_KEEP, FM_MUT_KIND, FM_AUTOFILL };
const std::string kKitTip = string::f("The %d factory kits by family (Browse)", foret::kKits);
const facade::EditorButton kForetButtons[] = {
	{"UNDO", "Undo (sixteen levels)", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
	// (accueil) GEN and MUTATE in sight, whatever the tab, as on the other machines.
	{"GEN", "A new pattern on the tracks not kept (SEQ tab: STYLE, KEEP), on the next bar when it plays (Shift + New)", pushforet::PA_GEN, facade::EB_BUTTON, -1, -1, false},
	{"MUTATE", "A variation of the pattern, as strong as MUTATE in the SEQ tab (New)", pushforet::PA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"x2", "Every track twice (Double)", pushforet::PA_DOUBLE, facade::EB_BUTTON, -1, 0, false},
	{"QUANT", "The micro-timing of the track shown back on the grid (Quantize)", pushforet::PA_QUANTIZE, facade::EB_BUTTON, -1, 0, true},
	{"KIT", kKitTip.c_str(), FM_KIT, facade::EB_MENU, -1, 0, false},
	{"USER", "Your bank: save, load (User)", FM_USER, facade::EB_MENU, -1, 0, false},
	// PAS: what Delete / Duplicate + a track pad do.
	{"CLEAR", "The steps of the track shown cleared (Delete + track pad)", pushforet::PA_TRACK_CLEAR, facade::EB_BUTTON, core::TAB_PAS, 0, true},
	{"COPY TO", "The track shown copied over another (Duplicate + track pad)", FM_COPY, facade::EB_MENU, core::TAB_PAS, 0, false},
	{"QUANT", "The micro-timing of the track shown back on the grid (Quantize)", pushforet::PA_QUANTIZE, facade::EB_BUTTON, core::TAB_PAS, 0, true},
	// PAS: GEN (Shift + New) and MUTATE (New), 26/10/2026.
	{"GEN", "A new pattern on the tracks not kept, in the style of SEQ 2/5 (Shift + New; on the next bar when it plays)", pushforet::PA_GEN, facade::EB_BUTTON, core::TAB_PAS, -1, false},
	{"STYLE", "GEN in a style: PSY, PSYCHILL, TECHNO, HOUSE, DnB, BREAK, DUB, ORIENT ... TEKNO, HARDTEK, HARDTECH, HARDCORE, GOA, FULLON, DARKPSY, HITECH, AMBIENT, DOWNTMPO, TRIBE, FOREST, INDUS", FM_GEN_STYLE, facade::EB_MENU, core::TAB_PAS, 0, false},
	{"KEEP", "The tracks GEN and MUTATE leave as they are (row 8 on SEQ 2/5)", FM_GEN_KEEP, facade::EB_MENU, core::TAB_PAS, 0, false},
	{"MUTATE", "A variation of the tracks not kept, as strong as MUTATE (New)", pushforet::PA_MUTATE, facade::EB_BUTTON, core::TAB_PAS, 0, false},
	// (2026-11-03) MUTATE anchored: back to the anchor, the typed mutations.
	{"ANCHOR", "MUTATE: back to the anchor, the pattern before the variations (Delete + New)", pushforet::PA_ANCHOR, facade::EB_BUTTON, core::TAB_PAS, 0, false},
	{"AUTO FILL", "A fill by itself every 2 to 16 bars, on the last beat or the last bar (Shift + encoder 7 of SEQ 1/5)", FM_AUTOFILL, facade::EB_MENU, core::TAB_PAS, 0, false},
	{"MUT KIND", "MUTATE of one kind: all, hats, percussion, fill, accents (Shift + New + a pad of row 2)", FM_MUT_KIND, facade::EB_MENU, core::TAB_PAS, 0, false},
};

facade::EditorConfig foretEditor(M* module) {
	facade::EditorConfig c;
	c.elementWord = "Track";
	pushforet::Surface* s = module ? &module->surface_ : nullptr;
	core::EditorLink* link = s ? &s->editor : nullptr;
	c.link = link;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s](appcore::MoreList& l) { s->appMore(l); };
#endif
	c.mod = s ? &s->mod : nullptr;
	c.mods = &pushforet::modTable();
	c.withLive(s ? &s->liveSet : nullptr, module);
	c.ins = s ? &s->engine.ins : nullptr;
	// The tracks' inserts (2026-11-02): FX 2/5, 3/5 of each track; 4/5, 5/5 the master bus's (2026-11-04).
	for (int t = 0; t < kTracks; t++)
		c.insOf[t] = s ? &s->engine.trackIns[t] : nullptr;
	c.insOfPages = (1ull << pushforet::DP_TINSERT) | (1ull << pushforet::DP_TINSERT2);
	c.insLocks = [](int page, int key) {  // (28/12) a step of a track: both slots of its insert; not the master's, not its ALT sound
		return (page == pushforet::DP_TINSERT || page == pushforet::DP_TINSERT2) && key % 256 != pushforet::kAltLock ? 1 | 2 : 0;
	};
	for (int t = 0; t < kTracks; t++)
		c.element[t] = hueOf(t);
	// (2026-11-19, CERNES) the editor in the wood and the cream of the panel,
	// magnified 1.3 (look::addEditor): one sub-page a row, its cells as wide
	// as the room gives (the long names fit), the others scroll.
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x2E2620);
	c.tabDim = cernes::rgb(0x5A4A38);  // the tabs at rest: a key of wood; the one shown in the track's colour
	c.liveInk = cernes::rgb(0xB8D08A);
	c.metrics.cellW = std::floor(((G::kEditorW - 10.f) / G::kEditorZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	// The names follow the voices (SOURCE) and the tracks' names (KIT): rebuilt when they change.
	c.key = [module]() {
		uint32_t h = 2166136261u;
		if (!module)
			return h;
		for (int t = 0; t < kTracks; t++) {
			h = (h ^ static_cast<uint32_t>(voiceOf(module, t))) * 16777619u;
			h = (h ^ static_cast<uint32_t>(module->surface_.shown.name[t].load(std::memory_order_relaxed))) * 16777619u;
			h = (h ^ static_cast<uint32_t>(module->surface_.shown.name[t].load(std::memory_order_relaxed) >> 32)) * 16777619u;
		}
		h = (h ^ static_cast<uint32_t>(module->surface_.shown.dynSection.load(std::memory_order_relaxed))) * 16777619u;  // (2026-11-05) FX:DYN
		return h;
	};
	c.build = [module](core::EditorTable& t) {
		int voices[kTracks] = {};
		char names[kTracks][9] = {};
		for (int k = 0; k < kTracks && module; k++) {
			voices[k] = voiceOf(module, k);
			module->surface_.shown.names(k, names[k]);
		}
		pushforet::editorBuild(t, voices, names, module ? module->surface_.shown.dynSection.load(std::memory_order_relaxed) : 0);
#ifdef PUSHRACK_APP  // the sections FX:DYN shows one at a time, all of them for the page of the window
		auto o = std::make_unique<core::EditorTable>();
		for (int k = 0; k < foret::kDynSections; k++) {
			pushforet::editorBuild(*o, voices, names, k);
			t.also(*o);
		}
		// App-only cells. Keep all existing cells and encoder positions.
		const char* keys[] = {"gkeep", "gdensity", "gliberty", "gtarget"};
		const char* labels[] = {"Keep", "Density Trim", "Min Freedom", "Target"};
		for (int tr = 0; tr < foret::kTracks; tr++)
			for (int i = 0; i < pushforet::LC_COUNT && t.count < core::kEditCellsMax; i++) {
				core::EditCell cell;
				char key[24], pre[4];
				std::snprintf(pre, sizeof(pre), "%d", tr + 1);
				std::snprintf(key, sizeof(key), "%s_%s", pre, keys[i]);
				cell.t.set(key, pre, labels[i], pushforet::kEditLane + tr * pushforet::LC_COUNT + i,
				           0.f, i == pushforet::LC_TARGET ? 3.f : 1.f, i == pushforet::LC_KEEP || i == pushforet::LC_TARGET);
				cell.t.page = cell.page = pushforet::DP_GEN;
				cell.t.tab = core::TAB_PAS;
				cell.element = static_cast<int8_t>(tr);
				cell.def = i == pushforet::LC_DENSITY ? 0.5f : 0.f;
				if (i == pushforet::LC_KEEP) cell.kind = core::EK_SWITCH;
				if (i == pushforet::LC_TARGET) cell.kind = core::EK_LIST;
				t.c[t.count++] = cell;
			}
#endif
	};
	// The words of the Push.
	// TUNE of a track in Core's key (MACHINE:SCALE ON, 27/10/2026): the note it plays ("A1").
	c.format = [module](const core::EditCell& cell, float v, char* out, size_t size) {
		int t = foret::soundTrack(cell.t.ref);
		if (module && t >= 0 && foret::soundIndex(cell.t.ref) == foret::TP_TUNE
		    && pushforet::scaleCellText(module->surface_.shown, voiceOf(module, t), module->params[foret::trackParam(t, foret::TP_C2)].getValue(), cell.t.ref, v, out, size))
			return;
		pushforet::editorValueText(cell, v, out, size);
	};
	// (lot 25) A setting of a voice that nobody hears while its neighbour is at 0 (the time of a
	// stutter whose depth is 0): dim, and its tooltip says which one to turn first.
	c.idle = [module](const core::EditCell& cell, char* why, size_t size) {
		const int t = foret::soundTrack(cell.t.ref);
		if (!module || t < 0)
			return false;
		const foret::lib::InstrumentInfo& in = foret::infoOf(foret::voiceInstrument(voiceOf(module, t)));
		const int k = foret::soundIndex(cell.t.ref);
		for (int i = 2; i < 10; i++) {
			if (foret::controlParam(i) != k)
				continue;
			const int by = foret::silentBy(in, i, [&](int n) {
				const int ref = foret::trackParam(t, foret::controlParam(n));
				float v = module->surface_.editor.shown(ref);
				module->surface_.editor.lockOf(ref, v);  // the lock of the step edited, when it has one
				return v;
			});
			if (by < 0)
				return false;
			std::snprintf(why, size, "Nothing to hear while %s is at 0: turn it up first", in.label[by]);
			return true;
		}
		return false;
	};
	c.lockName = [](int key, char* out, size_t size) {
		if (key % 256 == pushforet::kAltLock)
			std::snprintf(out, size, "TRACK %d ALTERNATE SOUND", key / 256 + 1);
		else
			std::snprintf(out, size, "TRACK %d STEP %d", key / 256 + 1, key % 256 + 1);
	};
	// A VOICE cell (SOURCE, KIT): the voices by fine family (2026-11-03: CH,
	// OH, KICK...), the family of the voice it plays first.
	c.listMenu = [](const core::EditCell& cell, float value, ui::Menu* menu, const std::function<void(float)>& set) {
		if (foret::soundIndex(cell.t.ref) != foret::TP_VOICE)
			return false;
		int now = clamp(static_cast<int>(std::lround(value)), 0, foret::kAllVoices - 1);  // (2026-11-04) up to SAMPLE; (ultime) the Basimilus
		int here = foret::voiceSoundFamily(now);
		menu->addChild(createMenuLabel(string::f("%s: %s (%s)", cell.t.name, foret::voiceShort(now), foret::kSoundFamilyLong[here])));
		// (2026-11-03, FAMILY) the voices of its family first, open, then every family.
		{
			int vs[foret::kOrderCount];
			int n = foret::voicesOfSound(here, vs);
			std::function<void(float)> send = set;
			for (int i = 0; i < n; i++) {
				int v = vs[i];
				menu->addChild(createCheckMenuItem(string::f("%d/%d  %s", i + 1, n, foret::voiceShort(v)), "", [=]() { return now == v; }, [=]() { send(static_cast<float>(v)); }));
			}
			menu->addChild(new ui::MenuSeparator);
		}
		for (int f = 0; f < foret::kSoundFamilies; f++) {
			int vs[foret::kOrderCount], n = 0;
			for (int i = 0; i < foret::kOrderCount; i++)
				if (foret::voiceSoundFamily(foret::kVoiceOrder[i]) == f)
					vs[n++] = foret::kVoiceOrder[i];
			if (!n)
				continue;  // BASS: only kits' sounds (the right click on the track)
			std::function<void(float)> send = set;
			menu->addChild(createSubmenuItem(foret::kSoundFamilyLong[f], f == here ? foret::voiceShort(now) : "", [=](ui::Menu* sub) {
				for (int i = 0; i < n; i++) {
					int v = vs[i];
					sub->addChild(createCheckMenuItem(foret::voiceShort(v), "", [=]() { return now == v; }, [=]() { send(static_cast<float>(v)); }));
				}
			}));
		}
		return true;
	};
	c.buttons = kForetButtons;
	c.buttonCount = static_cast<int>(sizeof(kForetButtons) / sizeof(kForetButtons[0]));
	c.buttonMenu = [module, link](int id, ui::Menu* menu) {
		if (!link || !module)
			return;
		if (id == FM_KIT) {
			for (int with = 0; with < 2; with++)
				menu->addChild(createSubmenuItem(with == 0 ? "Kit + pattern" : "The sound only", "", [link, with](ui::Menu* sub) {
					// By family, as Browse shows them (Families.hpp).
					int now = link->actionState(pushforet::PA_KIT);
					for (int f = 0; f < foret::kKitFamilies; f++) {
						bool here = false;
						for (int i = 0; i < 8; i++)
							here = here || (foret::kKitFamilyKits[f][i] >= 0 && foret::kKitFamilyKits[f][i] + (with ? foret::kKits : 0) == now);
						sub->addChild(createSubmenuItem(foret::kKitFamilyName[f], here ? CHECKMARK_STRING : "", [link, with, f](ui::Menu* sub2) {
							for (int i = 0; i < 8; i++) {
								int k = foret::kKitFamilyKits[f][i];
								if (k < 0)
									continue;
								int arg = k + (with ? foret::kKits : 0);
								sub2->addChild(createCheckMenuItem(foret::kitName(k), "", [link, arg]() { return link->actionState(pushforet::PA_KIT) == arg; },
								                                   [link, arg]() { link->act(pushforet::PA_KIT, arg); }));
							}
						}));
					}
				}));
		}
		else if (id == FM_USER) {
			menu->addChild(createMenuItem("Save (Clip: kit + pattern, Note / Track: the kit, SEQ: the pattern)", "User", [link]() { link->act(pushforet::PA_USER_SAVE); }));
			userBankMenu(module, menu);
		}
		else if (id == FM_GEN_STYLE) {
			for (int t = 0; t < kTracks; t++)
				menu->addChild(createMenuItem(string::f("GEN track %d", t + 1), "", [link, t]() { link->act(pushforet::PA_GEN_ONE, t); }));
			int now = static_cast<int>(std::lround(link->shown(pushforet::kEditGen + pushforet::GC_STYLE)));
			for (int i = 0; i < foret::kGenStyles; i++) {  // (v9 gen browse) in the order of the pages of Shift + New
				int k = foret::genStyleAtPlace(i);
				menu->addChild(createCheckMenuItem(string::f("GEN %s", foret::kGenStyleNames[k]), "", [now, k]() { return now == k; },
				                                   [link, k]() { link->act(pushforet::PA_GEN, k); }));
			}
		}
		else if (id == FM_GEN_KEEP) {
			int mask = static_cast<int>(std::lround(link->shown(pushforet::kEditGen + pushforet::GC_KEEP)));
			for (int t = 0; t < kTracks; t++) {
				char name[9];
				module->surface_.shown.names(t, name);
				menu->addChild(createCheckMenuItem(string::f("Keep track %d %s", t + 1, name), "", [mask, t]() { return (mask >> t) & 1; },
				                                   [link, t]() { link->act(pushforet::PA_GEN_KEEP, t); }));
			}
		}
		else if (id == FM_MUT_KIND) {
			for (int k = 0; k < foret::kMutKinds; k++)
				menu->addChild(createMenuItem(foret::kMutKindNames[k], string::f("Shift + New + row 2, pad %d", k + 1), [link, k]() { link->act(pushforet::PA_MUTATE_KIND, k); }));
			menu->addChild(createMenuItem("Back to the anchor", "Delete + New", [link]() { link->act(pushforet::PA_ANCHOR); }));
		}
		else if (id == FM_AUTOFILL) {
			menu->addChild(createMenuLabel("A fill played by itself, never written"));
			for (int k = 0; k < foret::kAutoFills; k++)
				menu->addChild(createMenuItem(k ? string::f("Every %d bars, on the last %s", foret::kAutoFillEvery[k], foret::autoFillLong(k) ? "bar" : "beat") : "Off", "", [module, k]() { ask(module, pushforet::PK_AUTOFILL, 0, -1, k); }));
		}
		else if (id == FM_COPY) {
			int from = clamp(link->panelElement.load(), 0, kTracks - 1);
			for (int to = 0; to < kTracks; to++) {
				if (to == from)
					continue;
				char name[9];
				module->surface_.shown.names(to, name);
				menu->addChild(createMenuItem(string::f("Over track %d %s", to + 1, name), "", [link, from, to]() { link->act(pushforet::PA_TRACK_COPY, from * kTracks + to); }));
			}
		}
	};
	return c;
}

#ifdef PUSHRACK_APP
struct ForetWidget : ModuleWidget, appcore::Drums, appcore::Does {
	/// "voices": the voices of the family at place `n` of FAMILY, [voice, name] each, in the order the Push walks them.
	bool appDo(const char* verb, const char*, int n, std::string& said) override {
		if (std::strcmp(verb, "voices") || n < 0 || n >= foret::kFamilyPlaces)
			return false;
		int vs[foret::kOrderCount];
		const int count = foret::voicesOfSound(foret::familyAt(n), vs);
		said = "[";
		for (int i = 0; i < count; i++)
			said += string::f("%s[%d,\"%s\"]", i ? "," : "", vs[i], foret::voiceShort(vs[i]));
		return said += "]", true;
	}
	// (souris) The eight tracks for the page NOTES of the window.
	mutable int soundAt[kTracks] = {-1, -1, -1, -1, -1, -1, -1, -1};
	double soundAsked[kTracks] = {};  // when it was chosen (the machine takes it a moment after)
	int soundScene[kTracks] = {};     // and in which scene
	int drumTrack() const override { return shownTrack(m); }
	void drumInfo(int t, Track& out) const override {
		if (!m || t < 0 || t >= kTracks)
			return;
		const std::memory_order r = std::memory_order_relaxed;
		const pushforet::Shown& s = m->surface_.shown;
		char n[9];
		s.names(t, n);
		std::snprintf(out.name, sizeof(out.name), "%s", n);
		out.length = s.lengths[t].load(r), out.playing = s.playing[t].load(r);
		out.muted = (s.muted.load(r) >> t) & 1, out.soloed = (s.soloed.load(r) >> t) & 1;
		out.meter = s.meter[t].load(r), out.flash = s.flash[t].load(r);
		out.color = hueOf(t);
		const int sp = clamp(static_cast<int>(std::lround(m->surface_.editor.shown(pushforet::kEditSpeed + t))), 0, foret::kTrackSpeeds - 1);
		out.num = foret::kSpeedNum[sp], out.den = foret::kSpeedDen[sp];
	}
	uint8_t drumCell(int t, int i) const override { return m ? m->surface_.shown.all[t][i].load(std::memory_order_relaxed) : 0; }
	void drumAsk(int op, int t, int i, int a, bool kept) override {
		if (op == SELECT)
			return pickTrack(m, t);
		static const uint8_t k[] = {pushforet::PK_SELECT, pushforet::PK_MUTE, pushforet::PK_SOLO, pushforet::PK_LAST, pushforet::PK_GROUP,
		                            pushforet::PK_GRAB, pushforet::PK_PUT, pushforet::PK_PAINT, pushforet::PK_VEL_NUDGE, pushforet::PK_UNDO};
		ask(m, k[op], t, i, a, kept);
	}
	/// The sound of the library nearest to what the track plays.
	int soundOf(int t) const {
		const foret::SoundLibrary& L = foret::soundLibrary();
		char name[9];
		m->surface_.shown.names(t, name);
		const int f = foret::soundFamilyOf(name, voiceOf(m, t));
		int best = L.countOf(f) > 0 ? L.first[f] : 0;
		float least = 1e30f;
		for (int i = L.first[f]; i < L.first[f + 1]; i++) {
			float d = 0.f;
			for (int k = 0; k < foret::kSoundParams && d < least; k++)
				d += std::fabs(m->params[foret::soundParam(t, k)].getValue() - L.item[i].s[k]);
			if (d < least)
				least = d, best = i;
		}
		return best;
	}
	void drumSound(int t, int by) override {
		if (!m)
			return;
		const foret::SoundLibrary& L = foret::soundLibrary();
		int& at = soundAt[t];
		if (at < 0 || at >= L.count)
			at = soundOf(t);
		else {  // still the one chosen here?
			char name[9];
			m->surface_.shown.names(t, name);
			if (foret::soundFamilyOf(name, voiceOf(m, t)) != familyOf(at))
				at = soundOf(t);
		}
		const int f = familyOf(at), n = L.countOf(f);
		if (n < 1)
			return;
		at = L.first[f] + ((at - L.first[f] + by) % n + n) % n;
		soundAsked[t] = system::getTime();
		soundScene[t] = m->surface_.shown.pattern.load(std::memory_order_relaxed);
		ask(m, pushforet::PK_SOUND, t, -1, at);
	}
	static int familyOf(int item) {
		const foret::SoundLibrary& L = foret::soundLibrary();
		int f = 0;
		while (f + 1 < foret::kSoundFamilies && L.first[f + 1] <= item)
			f++;
		return f;
	}
	std::string drumSoundName(int t) const override {
		const foret::SoundLibrary& L = foret::soundLibrary();
		if (!m || soundAt[t] < 0 || soundAt[t] >= L.count)
			return "";
		// (relecture) A scene, a kit, an Undo, another voice since: no more that sound.
		if (system::getTime() - soundAsked[t] > 0.4) {
			const foret::SoundItem& it = L.item[soundAt[t]];
			char name[9];
			m->surface_.shown.names(t, name);
			if (voiceOf(m, t) != it.voice || (!it.bare() && it.name[0] && std::strcmp(name, it.name))
			    || m->surface_.shown.pattern.load(std::memory_order_relaxed) != soundScene[t]) {
				soundAt[t] = -1;
				return "";
			}
		}
		char text[48];
		foret::soundItemText(L.item[soundAt[t]], text, sizeof(text));
		return text;
	}
	void drumSoundMenu(int t) override { voiceMenu(m, t); }
	facade::StepCardHolder drumCard;
	void drumStepMenu(int t, int i) override { if (m) foretCard(drumCard, this, m, t * 256 + i, true); }
#else
struct ForetWidget : ModuleWidget {
#endif
	M* m = nullptr;
	bool roomMade = false;  // look::makeRoom, once
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(foretId());
		return c;
	}

	// (2026-11-19, CERNES) the look while it steps and draws.
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		stepMachine();
	}
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
	}

	ForetWidget(M* module) {
		setModule(module);
		m = module;
		box.size = Vec(kPanelWidth, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());

		// The plate, once.
		Vec size = box.size;
		look::addPlate(this, [size](NVGcontext* vg) { paintPanel(vg, size); });

		// The tag at the right of the band.
		look::addTag(this, module, Vec(kPanelWidth - cernes::kMargin - 250.f, 10.f), 250.f);

		// The pattern screen and the keys under it.
		PatternScreen* screen = new PatternScreen;
		screen->m = module;
		screen->box.pos = Vec(G::kScreenX, G::kScreenY);
		screen->box.size = Vec(G::kScreenW, G::kScreenH);
		addChild(screen);
		facade::addPatternButton(this, Vec(G::kScreenX + PatternScreen::patternX(), G::kScreenY + 9.f), cernes::ink(), resin());
		ClipKeys* keys = new ClipKeys;
		keys->m = module;
		keys->box.pos = Vec(G::kScreenX, G::kKeysY);
		keys->box.size = Vec(G::kScreenW, G::kKeyH + 2.f);
		addChild(keys);
		// The scenes' clicks (facades/Editor.hpp), over their keys.
		facade::addPatternScenes(this, module ? &module->surface_.editor : nullptr, Vec(G::kSceneX, G::kKeysY), Vec(8 * G::kScenePitch, G::kKeyH), 0.f, G::kScenePitch);

		// The editor, magnified (its words at 10.4 px).
		look::addEditor(this, foretEditor(module), Vec(G::kEditorX + 5.f, G::kRowY + 4.f), Vec(G::kEditorW - 10.f, G::kRowH3 - 8.f), G::kEditorZoom);

		// The strips.
		for (int t = 0; t < kTracks; t++) {
			float x = stripX(t);
			StripView* v = new StripView;
			v->m = module;
			v->track = t;
			v->box.pos = Vec(x, G::kRowY);
			v->box.size = Vec(G::kStripW, G::kRowH3);
			addChild(v);
			look::addKnob(this, Vec(x + 25.f, G::kRowY + 98.f), M::TRACK_PARAM + foret::trackParam(t, foret::TP_LEVEL), cernes::kKnobBig, hueOf(t));
			look::addKnob(this, Vec(x + 60.f, G::kRowY + 92.f), M::TRACK_PARAM + foret::trackParam(t, foret::TP_PAN), cernes::kKnobSmall, hueOf(t), true);
		}
		// MASTER: its knob, its meter, the insert of the master bus.
		{
			float x = stripX(kTracks);
			look::addKnob(this, Vec(x + 30.f, G::kRowY + 72.f), M::MASTER_PARAM, cernes::kKnobBig + 2.f, resin());
			MasterView* mv = new MasterView;
			mv->m = module;
			mv->box.pos = Vec(x + 56.f, G::kRowY + 28.f);
			mv->box.size = Vec(13.f, 84.f);
			addChild(mv);
			facade::InsertLabel* il = facade::addInsert(this, module ? &module->surface_.engine.ins : nullptr, Vec(x + G::kStripW / 2.f, G::kRowY + 128.f), cernes::ink(), G::kStripW - 6.f);
			il->prefix = "INSERT";
		}

		// The bay: MOD IN 1-4 (target under the jack, AMOUNT under it), CV OUT 1-2, MIX L / R, TRIG; the tracks' OUT.
		core::ModIn* mod = module ? &module->surface_.mod : nullptr;
		const core::ModTable* table = &pushforet::modTable();
		for (int i = 0; i < core::kModIns; i++) {
			Vec c(G::bayCol(i), G::kBayJackY);
			facade::ModJack<look::Jack>* j = createInputCentered<facade::ModJack<look::Jack>>(c, module, M::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x, G::kBayLabelY));
			look::addKnob(this, Vec(c.x, G::kBayTrimY), M::MODAMT_PARAM + i, cernes::kKnobTrim, resin(), true);
		}
		for (int o = 0; o < core::kCvOuts; o++) {
			Vec c(G::bayCol(4 + o), G::kBayJackY);
			facade::ModJack<look::Jack>* j = createOutputCentered<facade::ModJack<look::Jack>>(c, module, M::CVOUT_OUTPUT + o);
			j->mod = mod;
			j->table = table;
			j->slot = core::kModIns + o;
			addOutput(j);
			look::addModLabel(this, mod, table, core::kModIns + o, Vec(c.x, G::kBayLabelY));
		}
		look::addJack(this, Vec(G::bayCol(6), G::kBayJackY), M::LEFT_OUTPUT, true);
		look::addJack(this, Vec(G::bayCol(7), G::kBayJackY), M::RIGHT_OUTPUT, true);
		look::addJack(this, Vec((G::bayCol(6) + G::bayCol(7)) / 2.f, G::kBayTrimY), M::TRIG_OUTPUT, true);
		for (int t = 0; t < kTracks; t++)
			look::addJack(this, Vec(G::bayCol(t), G::kOutJackY), M::TRACK_OUTPUT + t, true, hueOf(t));
	}

	/// UI thread, each frame: the tracks' inserts get their Space Echo and the
	/// house's Big here when chosen (the master's: its label, InsertLabel).
	void stepMachine() {
		if (m) {
			m->surface_.engine.serviceTrackInserts();
			m->surface_.samples.service();  // (2026-11-04) the samples: the folders, the files asked for, the ones to free
		}
		ModuleWidget::step();
	}

	void appendContextMenu(ui::Menu* menu) override {
		if (!m)
			return;
		facade::appendMenu(menu, m, kForetHelp);
		facade::addLiveMenu(menu, &m->surface_.liveSet, &pushforet::liveTable(), m);  // + the inserts' doses
		// The editor: follow the tab and the track the Push shows (saved with the patch).
		core::EditorLink* link = &m->surface_.editor;
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool on) { link->follow.store(on); }));
		menu->addChild(new ui::MenuSeparator);
		M* mod = m;
		// By family (Families.hpp, 2026-11-03), as Browse shows them; the
		// numbers asked stay factoryKit()'s.
		for (int with = 0; with < 2; with++)
			menu->addChild(createSubmenuItem(with == 0 ? "Factory kit (sound and pattern)" : "Factory kit (sound only)", "", [mod, with](ui::Menu* sub) {
				for (int f = 0; f < foret::kKitFamilies; f++)
					sub->addChild(createSubmenuItem(foret::kKitFamilyName[f], "", [mod, with, f](ui::Menu* sub2) {
						for (int i = 0; i < 8; i++) {
							int k = foret::kKitFamilyKits[f][i];
							if (k >= 0)
								sub2->addChild(createMenuItem(foret::kitName(k), "", [mod, k, with]() { mod->askKit.store(k + (with ? foret::kKits : 0), std::memory_order_relaxed); }));
						}
					}));
			}));
		menu->addChild(createSubmenuItem("USER bank (by family)", "", [mod](ui::Menu* sub) { userBankMenu(mod, sub); }));
		// (lot1512 liste) A folder added to the samples: read again now, no restart of Rack
		// (the UI thread, as the panel's step that serves them; the tracks keep their files).
		const foret::SampleLibrary* lib = mod->surface_.samples.lib();
		menu->addChild(createMenuItem("Rescan samples (read the folders again)", lib ? string::f("%d files", lib->total()) : "",
		                              [mod]() { mod->surface_.samples.scan(); }));
		// (final) The options of the final phase: on for a new FORET, off for a
		// patch saved before them (saved with the patch, line FINAL).
		menu->addChild(createSubmenuItem("Options", "", [mod](ui::Menu* sub) {
			static const char* const kNames[pushforet::kFinalOpts] = {
				"Bus: a linear zone before the clipping",
				"Side-chain: a muted kick still pumps",
				"Mutes and solos on the bar (Shift = now), kept by the scenes",
				"Strip: takes ENERGY when it passes its value",
				"Note: VOICE / FAMILY when the encoder is let go",
				"Mute: lets the tail ring (no new hits)",
				"Voices: each at the level of its family",
				"Vel>Tone: 30% where it was never set",
			};
			pushforet::Surface* s = &mod->surface_;
			for (int i = 0; i < pushforet::kFinalOpts; i++)
				sub->addChild(createBoolMenuItem(kNames[i], "", [s, i]() {
					int ask = s->finalAsk.load(std::memory_order_relaxed);
					return (((ask >= 0 ? ask : s->finalShown.load(std::memory_order_relaxed)) >> i) & 1) != 0;
				}, [s, i](bool on) {
					int ask = s->finalAsk.load(std::memory_order_relaxed);
					int now = ask >= 0 ? ask : s->finalShown.load(std::memory_order_relaxed);
					s->finalAsk.store(on ? (now | (1 << i)) : (now & ~(1 << i)), std::memory_order_relaxed);
				}));
		}));
	}
};
