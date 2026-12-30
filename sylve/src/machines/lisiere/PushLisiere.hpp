#pragma once
// Push LISIERE — four whole sounds of ATELIER played, sequenced, mixed and
// changed by scenes (Lisiere.hpp). Pure C++17, no Rack header. The surface is
// the audio thread's.
//
//   no page up   encoders = the track selected: Volume Cutoff Reso Decay Release
//                Snd M1 FX MIX Pan (LIVE: each can be given another setting)
//   a machine new or emptied has no sound and no note: SEND from ATELIER, or Browse
//   Device       MACHINE opens on PLAY: Filter Space Drive Density Length Bright Tail
//                Octave, the four tracks at once, neutral at first (Delete + an encoder:
//                back); then MIX. SOURCE .. MOD: ATELIER's settings of the track; In / Out =
//                the oscillator, the VLFO pair or the effect slot of the page
//   lower row    (no page up) 1-4 = the track selected; 5-8 = the mutes of tracks
//                1-4, on the bar (Shift: now; again while it blinks: cancelled).
//                Shift + 1-4 = RETURN: the track's sound back into ATELIER.
//                Delete + 1-4 = the track emptied (sound and notes). Duplicate + a
//                track + another = the first into the second. (a page up) the tabs
//   scene        a short tap: the scene, on the bar (Shift, or clock stopped:
//                now). Delete + scene = emptied; Duplicate + scene = the scene
//                that plays copied there; Duplicate + A + B = A into B
//                A scene held + another = chained (again: off); held + encoders 1-2 = its
//                next scene, its bars
//   Solo, Mute   held + a lower button = that track's solo, its mute, on the bar (Shift: now)
//   Note         the keyboard of the track; again = the four tracks at once, two rows
//                each (the upper one an octave higher); again = back. Left / Right = the
//                track before / after
//   Shift+Delete ALL OFF: the notes held, latched and arpeggiated, of every track
//   Shift+Accent held = FILL
//   Clip         its 1-64 steps on rows 8-5, the keyboard on rows 4-1, as ATELIER:
//                a tap = the last key played there; a step held + keys = its notes,
//                + the encoders = NOTE VEL GATE PROB COND SLIDE (a page up: locks),
//                + a step further = TIE. Left / Right = the steps (one page: the track)
//   Record       the keys go into the steps (overdub), one Undo a take
//   Double       the steps twice as long; Duplicate held + a step + others = copied
//   New          MUTATE; Shift + New = GEN; Delete + New = the track as it was
//                last sent, browsed or drawn whole. What they touch: PAS, encoder 4
//                (NOTES, SOUND, ALL)
//   Undo         16 levels, sounds and notes; Shift + Undo = Redo
#include "Lisiere.hpp"
#include "../atelier/Jump.hpp"
#include "../atelier/Pen.hpp"
#include "../atelier/Lines.hpp"  // GEN of notes: the same rhythms and contours as ATELIER
#include "../../core/Editor.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Liberty.hpp"
#include "../../core/Live.hpp"
#include "../../core/MeterGen.hpp"
#include "../../core/ModIn.hpp"
#include "../../core/NoteLink.hpp"
#include "../../core/ScenePages.hpp"
#include "../../core/Shared.hpp"
#include "../../core/StepClip.hpp"
#include "../../core/StepGrammar.hpp"
#include "../../core/StripDose.hpp"  // (corrjeu)
#include "../../core/Tabs.hpp"

namespace pushlisiere {

using lisiere::kScenes;
using lisiere::kTracks;
using lisiere::Lisiere;
using machine::Context;
using push::ButtonColor;
using push::Led;
using push::PushColor;

constexpr PushColor kHueOf[kTracks] = {PushColor::Orchid, PushColor::Cyan, PushColor::Lime, PushColor::Amber};
constexpr const char* kTabOwn[core::TAB_COUNT] = {"SOURCE", "FILTER", "AMP", "FX", "MOD", "SEQ", "PLAY", ""};
constexpr core::TabSet kTabs = {{4, 3, 4, 2, 4, 2, 3, 1}, "LISIERE", kTabOwn};
constexpr int kDevPages = 23;
constexpr const char* kSubNames[core::TAB_COUNT] = {"MAIN|OSC|UNI|SUB", "FILT1|FILT2|DRIVE", "AMPENV|FLTENV|MODENV3|MODENV4", "FX|SET", "VLFO|MACRO|CV IN|CV OUT", "SEQ|ARP", "PLAY|MIX|DUCK", "LISIERE"};
constexpr int kKeyRows = 4, kRowDegrees = 3;

// A ref: the track (0-3) x kRefs + ONDE's param, or one of these.
constexpr int kRefs = 1000;
constexpr int R_VOL = 900, R_PAN = 901, R_DUCK = 902, R_DUCKREL = 903;  // (corrlis) DUCK: turned and in the editor, no LIVE nor MOD
constexpr int R_PLAY = 4000;  // + PlayKnob: the four tracks at once
// ... and those of the panel's editor only, in a track's thousand.
constexpr int R_FXSLOT = 400, R_FXFAM = 401, R_FXMIX = 402, R_FXSET = 410, R_PAS = 420, R_ARP = 430, R_ECO = 440, R_SENDTO = 441;
constexpr int R_RECV = R_PAS + 7;  // (souris) which track the notes of another machine play: 0 = the one shown, 1-4
constexpr int kSubPlay = 0, kSubMix = 1, kSubDuck = 2, kSubVlfo = 0, kSubMacro = 1, kSubCvIn = 2, kSubCvOut = 3, kSubSeq = 0, kSubArp = 1;
constexpr int kOwn[push::kEncoders] = {R_VOL, onde::filtP(0, onde::FP_CUTOFF), onde::filtP(0, onde::FP_RESO), onde::envP(0, 1), onde::envP(0, 3), onde::P_M1, onde::P_FXMIX, R_PAN};
constexpr const char* kOwnNames[push::kEncoders] = {"Volume", "Cutoff", "Reso", "Decay", "Release", "Snd M1", "FX MIX", "Pan"};
constexpr int kSourcePage[push::kEncoders] = {onde::oscP(0, onde::OP_LEVEL), onde::oscP(0, onde::OP_POS), onde::oscP(1, onde::OP_LEVEL), onde::oscP(1, onde::OP_POS),
                                              onde::oscP(2, onde::OP_LEVEL), onde::P_SUBLVL,                onde::P_NOISE,                  onde::P_M1};
constexpr const char* kSourceNames[push::kEncoders] = {"Osc1 Lv", "Osc1Pos", "Osc2 Lv", "Osc2Pos", "Osc3 Lv", "Sub", "Noise", "Snd M1"};
constexpr int kPlusPage[push::kEncoders] = {-2, onde::P_VOICES, onde::P_LEGATO, onde::P_GLIDE, onde::P_VELAMP, onde::P_WIDTH, onde::P_DRIFT, -3};
constexpr int kDrivePage[push::kEncoders] = {onde::P_DRIVEX, onde::P_DRIVEX + 1, onde::P_FMORPH, onde::P_FMORPH + 1, onde::P_FOLD, onde::P_FOLDSYM, onde::P_FTYPE + 3, onde::P_FPLACE};
/// (29/12) The other settings of the folds, on the panel only: each oscillator's, then what ENV 1 and the velocity add to the mix's.
constexpr int kFoldCells[] = {onde::foldP(0, 0),    onde::foldP(0, 1),     onde::foldP(1, 0),     onde::foldP(1, 1), onde::foldP(2, 0), onde::foldP(2, 1),
                              onde::P_FTYPE,        onde::P_FTYPE + 1,     onde::P_FTYPE + 2,     onde::P_FENV,      onde::P_FVEL};
constexpr int kMacroPage[push::kEncoders] = {onde::P_M1, onde::P_M2, onde::P_M3, onde::P_M4, onde::P_M5, onde::P_M6, onde::P_M7, onde::P_M8};
constexpr int kLfoPages[4] = {12, 13, 18, 19};  // ONDE's pages of VLFO 1-2, 3-4, 5-6, 7-8
constexpr const char* kSendToNames[2] = {"TRACK", "EMPTY"};
constexpr const char* kStepNames[push::kEncoders] = {"NOTE", "VEL", "GATE", "PROB", "COND", "", "", "SLIDE"};
constexpr const char* kPasNames[push::kEncoders] = {"Length", "Rate", "Transp", "New does", "Style", "Family", "Mut Amt", ""};
constexpr const char* kFxNames[4] = {"Slot", "Effect", "Mix", "FX MIX"};
enum Target { T_NOTES, T_SOUND, T_ALL, T_COUNT };
constexpr const char* kTargetNames[T_COUNT] = {"NOTES", "SOUND", "ALL"};

/// ONDE's param of encoder `e` on flat page `page` (-1: not one), oscillator `osc` (0-2) and
/// VLFO pair `lfo` (0-3) chosen.
inline int pageId(int page, int e, int osc = 0, int lfo = 0) {
	const int t = kTabs.tabOf(page), sub = kTabs.subOf(page);
	switch (t) {
		case core::TAB_SOURCE: return sub == 0 ? kSourcePage[e] : onde::kPageParams[sub == 3 ? 7 : 2 * osc + sub - 1][e];
		case core::TAB_FILTRE: return sub == 2 ? kDrivePage[e] : onde::kPageParams[8 + sub][e];
		case core::TAB_AMPLI: return onde::kEnvPageParams[sub][e];  // (lot 7) an envelope a page, the loudness first
		case core::TAB_MOD: return sub == kSubVlfo ? onde::kPageParams[kLfoPages[lfo]][e] : sub == kSubMacro ? kMacroPage[e] : -1;
		case core::TAB_FX: return sub == 0 && e == 3 ? static_cast<int>(onde::P_FXMIX) : -1;
		case core::TAB_PLUS: return kPlusPage[e];
		default: return -1;
	}
}
/// The name of ONDE's setting `p`: an oscillator's with its number.
inline void nameOfParam(int p, char* out, size_t n) {
	if (p < onde::P_SUBLVL)
		std::snprintf(out, n, "O%d %.8s", p / onde::OP_COUNT + 1, onde::params()[p].name);
	else
		std::snprintf(out, n, "%s", onde::params()[p].name);
}
inline bool movable(int p) {
	return p >= 0 && p < onde::P_COUNT && !onde::params()[p].stepped && !onde::keptParam(p) && !(p >= onde::P_GENT && p < onde::P_GENT + 4 * onde::kGenTables);
}
inline bool describeParam(int p, int el, const char* name, core::ModTarget& m) {
	if (!movable(p))
		return false;
	const char pre[2] = {static_cast<char>('1' + el), 0};
	const onde::ParamDef& d = onde::params()[p];
	char key[24], own[16];
	std::snprintf(key, sizeof(key), "T%d_P%d", el + 1, p);  // ONDE's list only grows at its end
	nameOfParam(p, own, sizeof(own));
	m.set(key, pre, name ? name : own, el * kRefs + p, d.lo, d.hi, false);
	return true;
}
/// What LIVE, a MOD jack, a route can hold: the continuous settings of the pages, each track's, and PLAY's.
inline bool describe(int page, int e, int el, core::ModTarget& m) {
	const char pre[2] = {static_cast<char>('1' + el), 0};
	char key[24];
	if (kTabs.tabOf(page) == core::TAB_MACHINE && kTabs.subOf(page) == kSubPlay) {
		if (el != 0)
			return false;
		m.set(lisiere::kPlayKeys[e], "", lisiere::kPlayNames[e], R_PLAY + e, lisiere::kPlayLo[e], lisiere::kPlayHi[e], e == lisiere::PK_OCTAVE);
		return true;
	}
	if (kTabs.tabOf(page) == core::TAB_MACHINE && kTabs.subOf(page) == kSubDuck)
		return false;
	if (kTabs.tabOf(page) == core::TAB_MACHINE) {
		if (e % kTracks != el)
			return false;
		const bool pan = e >= kTracks;
		std::snprintf(key, sizeof(key), "T%d_%s", el + 1, pan ? "PAN" : "VOL");
		m.set(key, pre, pan ? "Pan" : "Volume", el * kRefs + (pan ? R_PAN : R_VOL), pan ? -1.f : 0.f, pan ? 1.f : lisiere::kVolMax, false);
		return true;
	}
	return describeParam(pageId(page, e), el, kTabs.tabOf(page) == core::TAB_SOURCE && kTabs.subOf(page) == 0 ? kSourceNames[e] : nullptr, m);
}
/// CV OUT by nature: the envelope, the pitch, the gate, the velocity of each track.
inline const core::CvNatural* naturals() {
	static const core::CvNatural n[4 * kTracks] = {
	    {"@ENV1", "ENV 1", core::CV_UNI}, {"@ENV2", "ENV 2", core::CV_UNI}, {"@ENV3", "ENV 3", core::CV_UNI}, {"@ENV4", "ENV 4", core::CV_UNI},
	    {"@PITCH1", "PITCH 1", core::CV_PITCH}, {"@PITCH2", "PITCH 2", core::CV_PITCH}, {"@PITCH3", "PITCH 3", core::CV_PITCH}, {"@PITCH4", "PITCH 4", core::CV_PITCH},
	    {"@GATE1", "GATE 1", core::CV_GATE}, {"@GATE2", "GATE 2", core::CV_GATE}, {"@GATE3", "GATE 3", core::CV_GATE}, {"@GATE4", "GATE 4", core::CV_GATE},
	    {"@VEL1", "VEL 1", core::CV_UNI}, {"@VEL2", "VEL 2", core::CV_UNI}, {"@VEL3", "VEL 3", core::CV_UNI}, {"@VEL4", "VEL 4", core::CV_UNI}};
	return n;
}
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, kTracks, describe, true);
		for (int el = 0; el < kTracks; el++)  // the oscillators and the VLFO that In / Out choose
			for (int page = 1; page <= kDevPages; page++)
				for (int c = 1; c < 4; c++)
					for (int e = 0; e < push::kEncoders; e++) {
						core::ModTarget m;
						if (describeParam(pageId(page, e, std::min(c, 2), c), el, nullptr, m))
							t.add(m, kTabs.tabOf(page), page);
					}
		t.setNaturals(naturals(), 4 * kTracks, true);
		return &t;
	}();
	return *table;
}
using atelier::scaleStep;

/// A patch, a Set, a reset: all of the machine but its jacks and LIVE (the module's), made by another
/// thread, taken whole by the audio thread (Surface::takeState).
struct State {
	std::unique_ptr<lisiere::Scene[]> sc{new lisiere::Scene[kScenes]};
	std::unique_ptr<atelier::Pattern[]> pat{new atelier::Pattern[kTracks * kScenes]};
	int cur = 0, track = 0, target = 0, style = 0, sendTo = 0;
	int octave[kTracks] = {};
	bool zones = false;
	lisiere::PlaySet play;
	float mutAmt = 0.3f;
	bool eco = false;
	int drawLaw = atelier::kDrawLaw1;       // (1.6) Surface::drawLaw
	uint8_t handLen[kTracks][kScenes] = {};  // and its lengths chosen by hand
};
/// The buttons of the panel's editor.
enum PanelAction { PA_GEN, PA_MUTATE, PA_RETURN, PA_INIT, PA_BACK, PA_COUNT };

struct Surface {
	Lisiere* m = nullptr;  // the module's
	core::EditorLink editor;
	core::ModIn mod;
	core::ModLfo routeLfo;  // the LFO of the routes (a sine of one bar)
	core::Guide guide;
	core::TabNav nav;
	core::Live liveSet;
	int devPage = 0;
	int track = 0;
	bool clip = false;
	int octave[kTracks] = {};
	int fxSlot = 0, osc = 0, lfoPair = 0;
	int sendTo = 0;      // SEND: the track chosen, or the first empty one from it
	bool zones = false;  // Note again: the four tracks on the pads
	float homeLeft = 0.f;  // Note has just closed a page: it changes nothing else
	int target = T_NOTES;
	int style = onde::ST_PSY;
	float mutAmt = 0.3f, liberty = 0.f;
	uint32_t dice = 0x9E3779B9u;
	bool running = false;
	bool rec = false, recKept = false;
	int recNotes = 0;
	// the hands
	bool deleteHeld = false, dupHeld = false, fixedHeld = false, soloHeld = false, muteHeld = false;
	int heldScene = -1;        // a scene button down: another = the chain
	bool heldQueued = false;   // its press made it wait for the bar
	int heldWas = -1;          // ... in the place of that scene
	float stopAgain = 0.f;     // Stop with the clock stopped: what rings goes (s to wait: a Play resets the clock too)
	bool chainOn = false;      // the chain counts from a bar
	int editGesture = -1;
	int dupTrack = -1, dupFrom = -1, dupBtn = -1, dupStep = -1;
	struct Hand {  // a finger, or a channel of the V/OCT and GATE jacks
		int8_t key = -1, track = 0;
		int8_t note[lisiere::kChordNotes] = {-1, -1, -1, -1};  // the chord under it
		lisiere::Deck* deck = nullptr;  // nullptr: nothing taken, or the arpeggiator's
		uint32_t gen = 0;
		bool rec = false, arp = false;
		bool guest = false;  // (souris) a note of another machine: HOLD and the last key played are not its
	} hand[push::kPadCount];
	Hand cv[kTracks][4];
	struct Linked {  // (souris) a voice of the note link: CHANT, CHORDS beside it, a line it follows
		Hand h;
		bool down = false;
		uint16_t serial = 0;
		int key = -1;
		float volts = 0.f;
	} linked[core::kLinkVoices];
	struct Latched {  // HOLD with no arpeggiator: what the hand left sounding
		static constexpr int kMax = 32;
		int8_t key[kMax];
		int n = 0;
		lisiere::Deck* deck = nullptr;
		uint32_t gen = 0;
	} latched[kTracks];
	arp::FreeClock arpFree;  // clock stopped: the arpeggiators go on
	int pen[kTracks] = {48, 60, 60, 60};
	atelier::PenKey penKey;
	static constexpr int kNoteRun = 0x40000000;  // keepRun's keys of the notes turned in Clip
	int lastStep = 0;  // the last step touched: its row is on the encoders in Clip
	int heldStep = -1, stepPage = 0;
	int heldPad = -1;  // the pad that holds it: its release ends it, whatever the pads show then
	bool heldUsed = false, heldWasOn = false, stepKept = false;
	bool heldPen = false;  // the step held was empty: it got the last note played, the first key takes its place
	int runParam = -1;
	float runLeft = 0.f;
	core::EncFire fire;
	// The last whole sound (SEND, Browse, GEN) of each track, and its notes then.
	struct Anchor {
		lisiere::Slot s;
		atelier::Pattern p;
		bool ok = false;
	};
	std::unique_ptr<Anchor[]> anchors{new Anchor[kScenes * kTracks]};  // each scene its own
	Anchor& anchor(int t, int scene = -1) const { return anchors[static_cast<size_t>((scene < 0 ? m->cur : scene) * kTracks + t)]; }
	/// Scene `to` was made from scene `from`.
	void anchorsFrom(int from, int to) {
		for (int t = 0; from != to && t < kTracks; t++)
			anchor(t, to) = anchor(t, from);
	}
	int64_t meterOriginSeen = 0;

	Surface() {
		modTable();
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, kTracks + 1, kAppWords, AW_COUNT);
		editor.steps.lockKey = [](int t, int i) { return kAppKey * (t + 1) + i; };
#endif
	}
	int tab() const { return kTabs.tabOf(devPage); }
	int sub() const { return kTabs.subOf(devPage); }
	atelier::Seq& seq() const { return m->seq[track]; }
	uint32_t nextSeed() {
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		return dice ? dice : (dice = 1u);
	}
	static int barLen() { return core::metergen::barLength(16, atelier::kSeqSteps); }
	void devicePage(int q) {
		char msg[64];
		if (q == 0xFF && livePage() && liveSet.touched) {  // Device while a finger is on an encoder: LIVE learns, the pages open
			const int s = liveSet.arm();
			if (liveSet.learning >= 0)
				liveSet.learnText(msg, sizeof(msg));
			else
				std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", s + 1);
			guide.say("%.34s", msg);
		}
		else if (q == 0 && liveSet.learning >= 0) {
			std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", liveSet.learning + 1);
			liveSet.cancel();
			guide.say("%.34s", msg);
		}
		if (q == 0xFF || q == 0xFE)
			q = nav.next(kTabs, q == 0xFE);
		else if (q == 0xFD)
			q = kTabs.page(core::TAB_FX, nav.sub[core::TAB_FX]);
		const int was = devPage;
		nav.show(kTabs, q);
		devPage = nav.shown;
		if (was > 0 && devPage == 0)
			homeLeft = 0.05f;
		if (!cvPage() && mod.learning >= 0 && mod.learning < core::kModSlots && devPage == 0)
			mod.learning = -1;
	}

	// --- one entry of Undo a gesture --------------------------------------------------------------
	/// A run of turns of the same encoder, a second apart at most: true on its first.
	bool firstOfRun(int key) {
		key += 1000000 * m->cur;  // the scene changed under the hand: another gesture
		const bool first = key != runParam || runLeft <= 0.f;
		runParam = key;
		runLeft = 1.f;
		return first;
	}
	void keep(const char* what) {
		if (recKept)
			recFlush();  // the take so far is its own entry
		m->remember(m->cur, what);
		runParam = -1;  // a run of turns under way: what follows is another
	}
	/// ... of a run of turns: its next ones are of the same entry.
	void keepTurn(const char* what) {
		const int key = runParam;
		keep(what);
		runParam = key;
	}
	void keepRun(int key, const char* what) {
		if (firstOfRun(track * 10000 + key))
			keepTurn(what);
	}
	void stepKeep(const char* what) {
		if (!stepKept)
			keep(what);
		stepKept = true;
	}

	// --- the settings -------------------------------------------------------------------------------
	static const char* nameOf(int id) { return id == R_VOL ? "Volume" : id == R_PAN ? "Pan" : id == R_DUCK ? "Duck" : id == R_DUCKREL ? "Duck Rel" : onde::params()[id].name; }
	/// LIVE, a jack or MOD waits for a control: `ref` is it, its value does not move.
	bool learnTaken(int ref) {
		char msg[64];
		if (mod.learnWants(modTable(), ref)) {
			mod.learnTurn(modTable(), ref);
			mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
		}
		else if (liveSet.learning >= 0 && devPage > 0 && liveSet.learnWants(modTable(), ref)) {
			liveSet.learnTurn(modTable(), ref);
			liveSet.assignedText(liveSet.lastLearned, modTable(), "", msg, sizeof(msg));
		}
		else
			return false;
		guide.say("%.34s", msg);
		return true;
	}
	void turnPlay(int k, int delta, bool fine) {
		if (k < 0 || k >= lisiere::PK_COUNT || learnTaken(R_PLAY + k))
			return;
		float x = m->play.v[k];
		if (deleteHeld)
			x = 0.f;
		else if (k == lisiere::PK_OCTAVE) {
			if (!(delta = fire.turn(delta)))
				return;
			x = std::round(x) + (delta > 0 ? 1.f : -1.f);
		}
		else {
			const float was = x;
			x += 0.01f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
			if (was * x < 0.f)
				x = 0.f;  // stops on the middle
		}
		setPlay(k, x);
	}
	void setPlay(int k, float x) {
		x = onde::clampf(std::isfinite(x) ? x : 0.f, lisiere::kPlayLo[k], lisiere::kPlayHi[k]);
		if (std::fabs(x) < 0.0005f)
			x = 0.f;
		if (x == m->play.v[k])
			return;
		keepRun(4000 + k, lisiere::kPlayNames[k]);
		m->play.v[k] = x;
	}
	static void playText(int k, float x, char* out, size_t n) {
		const int pc = static_cast<int>(std::lround(std::fabs(x) * 100.f));
		if (k == lisiere::PK_OCTAVE)
			std::snprintf(out, n, x == 0.f ? "0" : "%+d oct", static_cast<int>(std::lround(x)));
		else if (k == lisiere::PK_FILTER)
			std::snprintf(out, n, pc < 3 ? "open" : x < 0.f ? "LP %d" : "HP %d", pc);
		else if (k == lisiere::PK_LENGTH)
			std::snprintf(out, n, "x%.2f", static_cast<double>(std::exp2(3.f * x)));
		else if (k == lisiere::PK_SPACE || k == lisiere::PK_DRIVE)
			std::snprintf(out, n, pc ? "%d %%" : "off", pc);
		else
			std::snprintf(out, n, pc ? "%+d %%" : "0", x < 0.f ? -pc : pc);
	}
	void turn(int t, int id, int delta, bool fine) {
		if (t < 0 || t >= kTracks || id < 0)
			return;
		if (learnTaken(t * kRefs + id))
			return;
		const float k = static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		if (id >= onde::P_COUNT || m->slot(t).full) {
			char what[20];
			std::snprintf(what, sizeof(what), "T%d %.8s", t + 1, nameOf(id));
			if (firstOfRun(t * 10000 + id))
				keepTurn(what);
		}
		if (id == R_VOL)
			m->now().vol[t] = deleteHeld && devPage > 0 ? 1.f : onde::clampf(m->now().vol[t] + 0.01f * k, 0.f, lisiere::kVolMax);
		else if (id == R_PAN)
			m->now().pan[t] = deleteHeld && devPage > 0 ? 0.f : onde::clampf(m->now().pan[t] + 0.02f * k, -1.f, 1.f);
		else if (id == R_DUCK)
			m->now().duck[t] = deleteHeld ? 0.f : onde::clampf(m->now().duck[t] + 0.01f * k, 0.f, 1.f);
		else if (id == R_DUCKREL)
			m->now().duckRel[t] = deleteHeld ? core::kDuckUnderRelease : onde::clampf(m->now().duckRel[t] + 0.01f * k, 0.f, 1.f);
		else if (id < onde::P_COUNT && m->slot(t).full) {
			const onde::ParamDef& d = onde::params()[id];
			float x = m->slot(t).s.v[id];
			const atelier::Jump j = atelier::jumpOf(id, static_cast<int>(std::lround(x)), delta, fine);
			if (j.to >= 0)  // (familles) a long list: in its family, Shift = the next one
				x = static_cast<float>(j.to);
			else
				x = d.stepped ? std::round(x) + (delta > 0 ? 1.f : -1.f) : x + (d.hi - d.lo) * 0.01f * k;
			m->edit(t, id, onde::clampf(x, d.lo, d.hi));
		}
		else
			sayEmpty(t);
	}
	void sayEmpty(int t) { guide.say("TRACK %d is empty: SEND or Browse", t + 1); }
	void turnFx(int i, int delta, bool fine) {
		if (sub() == 0 && i == 0) {
			fxSlot = machine::nudgeStepped(fxSlot, fire.turn(delta), 0, onde::kFxSlots - 1);
			return;
		}
		if (sub() == 0 && i == 3) {
			turn(track, onde::P_FXMIX, delta, fine);
			return;
		}
		if (!m->slot(track).full) {
			sayEmpty(track);
			return;
		}
		core::InsertState s = m->slot(track).s.fx.slot[fxSlot];
		s.edit = 0;
		if (sub() == 0 && i == 1) {
			const int f = deleteHeld ? static_cast<int>(core::IFX_NONE) : fine ? core::insertJump(s.fx, delta) : core::insertStep(s.fx, delta);  // Shift: a shelf at a time
			if (f == s.fx)
				return;
			if (s.fx == core::IFX_NONE && s.mix > 0.999f)
				s.mix = 0.5f;
			s.fx = static_cast<uint8_t>(f);
			s.pos = core::INS_POST;
			guide.say("FX %d: %s", fxSlot + 1, f == core::IFX_NONE ? "none" : core::kInsertSpecs[f].name);
		}
		else if (sub() == 0 && i == 2) {
			if (s.fx == core::IFX_NONE)
				return;
			s.mix = onde::clampf(s.mix + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f), 0.f, 1.f);
		}
		else if (!core::insertTurn(s, 1, sub() == 0 ? i - 4 : i, delta, fine))
			return;
		keepRun(2000 + 10 * fxSlot + (sub() == 0 ? i : 4 + i), "an effect");
		m->slot(track).s.fx.slot[fxSlot] = s;
		m->fxChanged(track);
	}
	void turnPas(int i, int delta, bool fine) {
		const int d = delta > 0 ? 1 : -1;
		switch (i) {
			case 0:
				keepRun(3000, "the length");
				handLen[track][m->cur] = static_cast<uint8_t>(seq().now().len = machine::nudgeStepped(seq().now().len, delta, 1, atelier::kSeqSteps));
				break;
			case 1:
			case 2:
				if (i == 1 && !(delta = fire.turn(delta)))
					return;
				keepRun(3000 + i, i == 1 ? "the rate" : "transpose");
				if (i == 1)
					m->now().rate[track] = static_cast<uint8_t>(machine::nudgeStepped(m->now().rate[track], d, 0, atelier::kRates - 1));
				else
					m->now().transpose[track] = static_cast<int8_t>(machine::nudgeStepped(m->now().transpose[track], d, -24, 24));
				m->rates();
				break;
			case 3:
				target = machine::nudgeStepped(target, fire.turn(delta), 0, T_COUNT - 1);
				guide.say("New, Shift+New: %s of track %d", kTargetNames[target], track + 1);
				break;
			case 4:  // (familles)
				style = core::families::styleTurn(atelier::kStyleNames, style, d, fine);
				guide.say("STYLE %s: %s", core::families::styleFamily(atelier::kStyleNames[style]), atelier::kStyleNames[style]);
				break;
			case 5:
				if (!m->slot(track).full) {
					sayEmpty(track);
					break;
				}
				keepRun(3005, "the family");
				m->slot(track).family = static_cast<uint8_t>(atelier::familyTurn(std::min<int>(m->slot(track).family, atelier::kFamilies - 1), d, fine));  // (lot8) Shift: the group after
				guide.say("FAMILY %s: %s", atelier::kGroupNames[atelier::groupOf(m->slot(track).family)], atelier::kFamilyNames[m->slot(track).family]);
				break;
			case 6: mutAmt = onde::clampf(mutAmt + 0.01f * static_cast<float>(delta), 0.05f, 1.f); break;
			default: break;
		}
	}
	void encoder(int i, int delta, bool fine) {
		if (i < 0 || i >= push::kEncoders || delta == 0)
			return;
		if (heldScene >= 0 && i < 2) {
			chainTurn(heldScene, i, delta);
			return;
		}
		if (clip && heldStep >= 0) {
			const int p = devPage > 0 ? idAt(devPage, i) : -1;
			if (p >= 0)
				lockTurn(p, delta, fine);
			else
				turnStep(i, delta);
			return;
		}
		if (devPage == 0) {
			liveEncoder(i, delta, fine);
			return;
		}
		switch (tab()) {
			case core::TAB_FX: turnFx(i, delta, fine); break;
			case core::TAB_PAS:
				if (sub() == kSubArp)
					turnArp(i, delta, fine);
				else
					turnPas(i, delta, fine);
				break;
			case core::TAB_MACHINE:
				if (sub() == kSubPlay)
					turnPlay(i, delta, fine);
				else if (sub() == kSubDuck)
					turn(i % kTracks, i < kTracks ? R_DUCK : R_DUCKREL, delta, fine);
				else
					turn(i % kTracks, i < kTracks ? R_VOL : R_PAN, delta, fine);
				break;
			default: {
				if (cvPage()) {
					modEncoder(i, delta, fine);
					break;
				}
				const int p = idAt(devPage, i);
				if (p == -2) {
					if ((delta = fire.turn(delta)) != 0)
						setEcoSay(delta > 0);
				}
				else if (p == -3) {
					if ((delta = fire.turn(delta)) != 0) {
						sendTo = delta > 0;
						guide.say(sendTo ? "SEND goes to the first empty track" : "SEND goes to the track chosen");
					}
				}
				else
					turn(track, p, delta, fine);
			}
		}
	}
	/// ONDE's param of encoder `e` on page `page`, the oscillator and the VLFO chosen.
	int idAt(int page, int e) const {
		const int p = pageId(page, e, osc, lfoPair);
		return p >= onde::P_COUNT ? -1 : p;
	}
	/// In / Out: what the page shows one of; elsewhere the track.
	void inOut(int d) {
		if (tab() == core::TAB_SOURCE && (sub() == 1 || sub() == 2)) {
			osc = (osc + d + 3) % 3;
			guide.say("OSC %d of track %d", osc + 1, track + 1);
		}
		else if (tab() == core::TAB_MOD && sub() == kSubVlfo) {
			lfoPair = (lfoPair + d + 4) % 4;
			guide.say("VLFO %d-%d of track %d", 2 * lfoPair + 1, 2 * lfoPair + 2, track + 1);
		}
		else if (tab() == core::TAB_FX) {
			fxSlot = (fxSlot + d + onde::kFxSlots) % onde::kFxSlots;
			guide.say("FX SLOT %d of track %d", fxSlot + 1, track + 1);
		}
		else
			selectTrack(track + d);
	}

	// --- PAS 2/2: the arpeggiator, HOLD and the chord of the track --------------------------------------
	void turnArp(int i, int delta, bool fine) {
		arp::Arp& a = m->play.arp[track];
		if ((i == 0 || i == 5) && !(delta = fire.turn(delta)))  // on or off: one a gesture
			return;
		if (i == 7) {
			const int to = machine::nudgeStepped(m->play.chord[track], delta > 0 ? 1 : -1, 0, lisiere::kChords - 1);
			if (to == m->play.chord[track])
				return;
			keepRun(3107, "the chord");
			m->play.chord[track] = static_cast<uint8_t>(to);
			guide.say("TRACK %d: CHORD %s", track + 1, lisiere::kChordNames[to]);
			return;
		}
		arp::ArpSettings was, is;
		was.from(a);
		if (i == 0) {
			if ((delta > 0) == a.on)
				return;
			keepRun(3100, "ARP");
			setArp(track, delta > 0);
			return;
		}
		arp::Arp b = a;
		if (!arp::arpPageTurn(b, i, delta, fine, arp::ARP_MODES, dice))
			return;
		keepRun(3100 + i, "ARP");
		if (i == 5)
			setHold(track, delta > 0);
		else
			arp::arpPageTurn(a, i, delta, fine, arp::ARP_MODES, dice);
	}
	void setArp(int t, bool on) {
		if (on == m->play.arp[t].on)
			return;
		m->arpSwitch(t, on);
		fingersFollow(t);
		guide.say("TRACK %d: ARP %s", t + 1, on ? "on" : "off");
	}
	/// The arpeggiator of track `t` was turned on or off, its HOLD let go: the keys under the hand go to it, or are nobody's.
	void fingersFollow(int t) {
		const arp::Arp& a = m->play.arp[t];
		if (a.on || !a.latch)
			dropLatched(t);
		eachFinger([&](Hand& h) {
			if (h.key < 0 || h.track != t || h.arp == a.on)
				return;
			fingerQuiet(h);
			h.arp = a.on;
			for (int k : h.note)
				if (a.on && k >= 0)
					m->play.arp[t].press(k, 100);
		});
	}
	void setHold(int t, bool on) {
		m->play.arp[t].setLatch(on);
		if (!on)
			dropLatched(t);
		guide.say(on ? "TRACK %d: HOLD, the keys stay" : "TRACK %d: HOLD off", t + 1);
	}

	// --- MOD 3/4, 4/4: the jacks (core/ModIn.hpp) ---------------------------------------------------------
	bool cvPage() const { return tab() == core::TAB_MOD && sub() >= kSubCvIn; }
	bool cvOutPage() const { return tab() == core::TAB_MOD && sub() == kSubCvOut; }
	void sayMod(int slot) {
		char msg[64];
		mod.assignedText(slot, modTable(), msg, sizeof(msg));
		guide.say("%.34s", msg);
	}
	void modEncoder(int i, int delta, bool fine) {
		if (!cvOutPage()) {
			if (i < core::kModIns) {
				mod.turnTarget(i, delta, modTable(), fine);
				sayMod(i);
			}
			else
				mod.turnAmount(i - core::kModIns, delta, fine);
		}
		else if (i < core::kCvOuts) {
			mod.turnSource(i, delta, modTable(), fine);
			sayMod(core::kModIns + i);
		}
	}
	void modPadDown(int col) {
		const int slot = core::modPadSlot(col, cvOutPage());
		if (slot < 0)
			return;
		char n[12], msg[64];
		core::ModIn::slotName(slot, n, sizeof(n));
		if (deleteHeld) {
			mod.clear(slot);
			guide.say("%s: cleared", n);
			return;
		}
		mod.learn(slot);
		if (mod.learning == slot)
			mod.learnText(msg, sizeof(msg));
		else
			std::snprintf(msg, sizeof(msg), "%s: learn off", n);
		guide.say("%.34s", msg);
	}
	void takeJackAsk() {
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		mod.applyAsk(slot, index, modTable());
		sayMod(slot);
	}
	float flat[4096] = {};  // by ref: the settings the jacks move, as they play
	/// The setting `ref` with no jack on it.
	float refNow(int ref) const {
		if (ref >= R_PLAY)
			return ref - R_PLAY < lisiere::PK_COUNT ? m->play.v[ref - R_PLAY] : 0.f;
		const int t = ref / kRefs, p = ref % kRefs;
		return ref < 0 || t >= kTracks ? 0.f : p == R_VOL ? m->now().vol[t] : p == R_PAN ? m->now().pan[t] : p == R_DUCK ? m->now().duck[t] : p == R_DUCKREL ? m->now().duckRel[t] : p < onde::P_COUNT ? m->played(t, p) : 0.f;
	}
	/// Every 32 samples: what the jacks and the routes add, on the engines and on the PLAY page.
	void modPass() {
		lisiere::Play& pl = m->play;
		if (!mod.any() && !pl.movedN && !modOn)
			return;
		const lisiere::Play::Moved* w = pl.moved;
		lisiere::Play::Moved was[lisiere::Play::kMoved];
		const int wasN = pl.movedN;
		std::copy(w, w + wasN, was);
		int ref[core::kModIns + core::kModRoutes], n = 0;
		auto take = [&](int index) {
			if (!modTable().valid(index))
				return;
			const int r = modTable().t[index].ref;
			for (int k = 0; k < n; k++)
				if (ref[k] == r)
					return;
			ref[n++] = r;
			flat[r] = refNow(r);
		};
		for (int s = 0; s < core::kModIns; s++)
			if (mod.active(s))
				take(mod.a.target[s]);
		for (int r = 0; r < core::kModRoutes; r++)
			if (mod.routeActive(r))
				take(mod.a.route[r].target);
		modOn = n > 0;
		mod.apply(modTable(), flat);
		std::fill(pl.mod, pl.mod + lisiere::PK_COUNT, 0.f);
		std::fill(pl.volAdd, pl.volAdd + kTracks, 0.f);
		std::fill(pl.panAdd, pl.panAdd + kTracks, 0.f);
		pl.movedN = 0;
		for (int k = 0; k < n; k++) {
			const int r = ref[k], t = r / kRefs, p = r % kRefs;
			const float d = flat[r] - refNow(r);
			if (r >= R_PLAY)
				pl.mod[r - R_PLAY] = d;
			else if (p == R_VOL)
				pl.volAdd[t] = d;
			else if (p == R_PAN)
				pl.panAdd[t] = d;
			else if (m->slot(t).full && pl.movedN < lisiere::Play::kMoved) {
				pl.moved[pl.movedN].t = static_cast<int8_t>(t);
				pl.moved[pl.movedN].p = static_cast<int16_t>(p);
				pl.moved[pl.movedN++].d = d;
				m->tr[t].on().a.eng->v[p] = flat[r];
			}
		}
		for (int k = 0; k < wasN; k++)  // a jack taken off: its setting back
			if (pl.movedBy(was[k].t, was[k].p) == 0.f)
				m->tr[was[k].t].on().a.eng->v[was[k].p] = m->played(was[k].t, was[k].p);
	}
	bool modOn = false;
	float cvOut[core::kCvOuts] = {};
	void cvOutputs() {
		if (mod.a.source[0] == core::CVS_OFF && mod.a.source[1] == core::CVS_OFF) {
			cvOut[0] = cvOut[1] = mod.outVolts[0] = mod.outVolts[1] = 0.f;
			return;
		}
		core::CvFrame f;
		f.lfo = mod.lfoNow;
		f.energy = 0.5f + 0.5f * m->play.energy;
		for (int t = 0; t < kTracks; t++) {
			atelier::Atelier& a = m->tr[t].on().a;
			a.envFollow();
			f.natural[t] = a.envNow;
			f.natural[kTracks + t] = static_cast<float>(m->play.lastKey[t] - 60) / 12.f;
			f.natural[2 * kTracks + t] = a.heldN > 0 ? 1.f : 0.f;
			f.natural[3 * kTracks + t] = static_cast<float>(m->play.lastVel[t]) / 127.f;
		}
		for (int o = 0; o < core::kCvOuts; o++)
			cvOut[o] = mod.outVolts[o] = mod.cvVolts(o, modTable(), f, [&](int ref) {
				float x = refNow(ref);
				mod.modulated(modTable(), ref, x);
				return x;
			});
	}
	void setEcoSay(bool on) {
		m->setEco(on);
		int cut = 0;
		for (int t = 0; t < kTracks; t++)
			cut += m->slot(t).full ? lisiere::ecoCutN(m->slot(t).s.fx) : 0;
		if (!m->eco)
			guide.say("ECO off: the sounds as in ATELIER");
		else
			guide.say("ECO: 4 voices, 3 FX (%d FX cut)", cut);
	}

	// --- LIVE ------------------------------------------------------------------------------------------
	bool livePage() const { return devPage == 0 && !clip; }
	void liveEncoder(int i, int delta, bool fine) {
		if (const core::ModTarget* t = liveSet.targetOf(modTable(), i))
			turnRef(t->ref, delta, fine);
		else if (i >= 0 && i < push::kEncoders)
			turn(track, kOwn[i], delta, fine);
	}
	/// (corrjeu) TEMP: the setting encoder `i` turns now, as turnRef() names it, or -1.
	int tempRef(int i) const {
		if (i < 0 || i >= push::kEncoders || heldScene >= 0 || (clip && heldStep >= 0) || cvPage())
			return -1;
		int id = -1;
		if (devPage == 0) {
			if (const core::ModTarget* t = liveSet.targetOf(modTable(), i))
				return t->ref;
			id = kOwn[i];
		}
		else if (tab() == core::TAB_MACHINE)
			return sub() == kSubPlay ? (i < lisiere::PK_COUNT ? R_PLAY + i : -1) : sub() != kSubMix ? -1 : (i % kTracks) * kRefs + (i < kTracks ? R_VOL : R_PAN);  // (fus2412) DUCK: no target
		else if (tab() != core::TAB_FX && tab() != core::TAB_PAS)
			id = idAt(devPage, i);
		return id == R_VOL || id == R_PAN || (id >= 0 && id < onde::P_COUNT && m->slot(track).full) ? track * kRefs + id : -1;
	}
	void turnRef(int ref, int delta, bool fine) {
		if (ref >= R_PLAY)
			turnPlay(ref - R_PLAY, delta, fine);
		else
			turn(ref / kRefs, ref % kRefs, delta, fine);
	}
	/// Setting `ref` as the display writes it, '~' before it while a jack or a route moves it.
	void refText(int ref, char* out, size_t n) const {
		float x = 0.f;
		const bool moved = mod.modulated(modTable(), ref, x);
		char b[24] = "";
		textAt(ref, moved ? x : refKept(ref), b, sizeof(b));
		std::snprintf(out, n, "%s%s", moved ? "~" : "", b);
	}
	/// ... as the scene or the page keeps it.
	float refKept(int ref) const {
		const int t = ref / kRefs, p = ref % kRefs;
		return ref < R_PLAY && t < kTracks && p < onde::P_COUNT ? m->slot(t).s.v[p] : refNow(ref);
	}
	void textAt(int ref, float v, char* out, size_t n) const {
		if (ref >= R_PLAY) {
			playText(ref - R_PLAY, v, out, n);
			return;
		}
		const int t = ref / kRefs, p = ref % kRefs;
		if (p == R_VOL || p == R_DUCK)
			std::snprintf(out, n, "%d %%", static_cast<int>(std::lround(v * 100.f)));
		else if (p == R_DUCKREL)
			std::snprintf(out, n, "%dms", static_cast<int>(std::lround(core::duckUnderSeconds(v) * 1000.f)));
		else if (p == R_PAN) {
			const int x = static_cast<int>(std::lround(v * 50.f));
			std::snprintf(out, n, x == 0 ? "C" : x < 0 ? "%dL" : "%dR", std::abs(x));
		}
		else if (t >= kTracks || p >= onde::P_COUNT || !m->slot(t).full)
			std::snprintf(out, n, "--");
		else
			m->tr[t].on().a.eng->textOf(p, v, out, n);
	}
	void valueOf(int t, int id, char* out, size_t n) const {
		if (id < 0 || (id >= onde::P_COUNT && (id < R_VOL || id > R_DUCKREL)))
			std::snprintf(out, n, "--");
		else
			refText(t * kRefs + id, out, n);
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		if (const core::ModTarget* t = liveSet.targetOf(modTable(), i)) {
			core::Live::nameOf(*t, name, ns);
			refText(t->ref, value, vs);
		}
		else if (i >= 0 && i < push::kEncoders) {
			std::snprintf(name, ns, "%s", kOwnNames[i]);
			valueOf(track, kOwn[i], value, vs);
		}
		else {
			std::snprintf(name, ns, "--");
			std::snprintf(value, vs, "--");
		}
		return liveSet.target(i);
	}
	void liveTouch(int i, bool down, bool shift) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		liveSet.touch(i, down && livePage() && !shift);
		if (!down || !livePage() || shift || !deleteHeld)
			return;
		char msg[64];
		liveSet.reset(i);
		liveSet.assignedText(i, modTable(), kOwnNames[i], msg, sizeof(msg));
		guide.say("%.34s", msg);
	}
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		liveSet.applyAsk(s, index, modTable());
		char msg[64];
		liveSet.askText(s, modTable(), s >= 0 && s < core::kLiveSlots ? kOwnNames[s] : "", msg, sizeof(msg));
		guide.say("%.34s", msg);
	}

	// --- sounds that come: SEND, Browse, GEN, MUTATE ---------------------------------------------------
	void anchorNow(int t, int scene = -1) {
		const int s = scene < 0 ? m->cur : scene;
		Anchor& a = anchor(t, s);
		a.s = m->scenes[s].s[t];
		a.p = m->seq[t].pat[s];
		a.ok = true;
	}
	void soundIn(int t, const lisiere::Slot& s, const char* what, const char* from) {
		keep(what);
		m->rev[m->cur][t]++;
		m->putSound(t, m->cur, s);
		if (s.s.duck[0] > 0.f) {  // (corrlis) ATELIER's DUCK comes with its sound; none: the track keeps its own
			m->now().duck[t] = s.s.duck[0];
			m->now().duckRel[t] = s.s.duck[1];
		}
		anchorNow(t);
		guide.say("TRACK %d: %.16s%s", t + 1, s.name, from);
	}
	uint32_t takenCmds = 0;
	void takeResults() {
		// Count only commands completed before this drain. A later one
		// may still be waiting in results when a session is saved.
		takenCmds = m->cmdDone.load(std::memory_order_acquire);
		lisiere::Result r;
		while (m->results.pop(r)) {
			switch (r.kind) {
				case lisiere::R_SENT: {
					if (core::SendTickets::get().dropped(r.ticket))
						break;  // it was off: ATELIER has said it was not taken
					// (1.7) the track ATELIER named, whichever is open here; none named: the one open, or the first empty
					const bool empty = r.place == core::kSendEmpty || (r.place == core::kSendOpen && sendTo == 1);
					int t = r.place >= 0 && r.place < kTracks ? r.place : track;
					bool found = !empty;
					for (int k = 0; empty && k < kTracks && !found; k++) {
						const int at = r.place == core::kSendEmpty ? k : (track + k) % kTracks;
						if (!m->slot(at).full)
							t = at, found = true;
					}
					if (!found && r.place == core::kSendEmpty) {
						core::SendTickets::get().landed(r.ticket, core::kSendNoRoom);
						guide.say("No empty track for ATELIER's sound");
						break;
					}
					soundIn(t, r.slot, "SEND", " from ATELIER");
					core::SendTickets::get().landed(r.ticket, t);
					break;
				}
				default:
					if (r.epoch != m->epoch || r.track >= kTracks || r.rev != m->rev[r.scene][r.track])
						break;  // an Undo, a SEND, an INIT came meanwhile
					m->intoEntries(r.stamp, r.scene, r.track, r.slot);
					m->putSound(r.track, r.scene, r.slot);
					if (r.kind == lisiere::R_GEN)
						anchorNow(r.track, r.scene);
					break;
			}
		}
	}
	bool askSound(int t, int scene, lisiere::CmdKind kind, int st, uint32_t seed) {
		lisiere::Cmd c;
		c.kind = kind;
		c.track = static_cast<uint8_t>(t);
		c.scene = static_cast<uint8_t>(scene);
		c.base = m->scenes[scene].s[t];
		c.style = static_cast<uint8_t>(st);
		c.family = c.base.family;
		c.seed = seed ? seed : 1u;
		c.law = static_cast<uint8_t>(lawNow());
		c.epoch = m->epoch;
		c.stamp = m->stamp;
		c.rev = m->rev[scene][t];
		c.amount = kind == lisiere::C_GEN ? core::libertyDose(liberty, st == atelier::AS_FREE) : mutAmt;
		return m->post(c);
	}
	/// `cut`: what sounds stops; not for an edit of the application's grid (souris).
	void writeNotes(int t, int scene, const atelier::Pattern& p, bool cut = true) {
		Lisiere::Edition e(m->edition);
		if (cut && scene == m->cur)
			m->quietIfOther(t, p);
		m->seq[t].pat[scene] = p;
		m->scenes[scene].used = 1;
	}
	/// (1.6) The law of GEN's draws (atelier::kDrawLaw1 ..), as ATELIER's surface: a machine of before keeps
	/// its own, a seed of before given back on Session plays by the first.
	int drawLaw = atelier::kDrawLaw1;
	bool seedOfBefore = false;
	int lawNow() const { return seedOfBefore ? atelier::kDrawLaw1 : drawLaw; }
	core::genfresh::Recent genRecent[kTracks];  // each track's last four rhythms
	uint8_t handLen[kTracks][kScenes] = {};     // the length of each line last set by hand
	/// line(), by a rhythm that is none of the track's last four when the style has others.
	atelier::Pattern lineNew(int t, int scene, int st, uint32_t sd, const Context& c, uint32_t soundSeed = 0) {
		if (lawNow() < atelier::kDrawLaw2)
			return line(t, scene, st, sd, c, soundSeed);
		atelier::Pattern p;
		genRecent[t].draw(sd, [&](uint32_t s) { p = line(t, scene, st, s, c, soundSeed); }, [&](int i) { return atelier::seqKind(p, i); });
		return p;
	}
	/// A line for the family of track `t` in style `st`.
	/// (lot8) `soundSeed`: the GEN of sound asked with it (0: the notes alone), for a RISER's length.
	atelier::Pattern line(int t, int scene, int st, uint32_t sd, const Context& c, uint32_t soundSeed = 0) const {
		const int fam = m->scenes[scene].s[t].family;
		const atelier::Pattern& was = m->seq[t].pat[scene];
		atelier::Pattern p;
		p.len = was.any() ? was.len : lawNow() >= atelier::kDrawLaw2 ? atelier::lines::freshLen(was.len, handLen[t][scene], st) : barLen();
		atelier::Dice d(sd ^ 0xB42FCDA5u ^ (0x9E37u * static_cast<uint32_t>(t)));
		core::Liberty freedom(core::libertyDose(liberty, st == atelier::AS_FREE), sd);
		const int bar = core::metergen::barSteps(core::meter::id());
		if (fam == onde::R_PAD || fam == onde::R_STRINGS || fam == onde::R_TEXTURE) {  // chords, tied: a bar, or half of one
			static constexpr int roots[6] = {0, 5, 3, 4, 2, 6};
			int span = d.chance(0.35f) ? std::max(1, bar / 2) : bar;
			// (1.6) law 2: where the chord changes in each bar, in eighths of it (0: it holds the whole bar). There
			// were two rhythms, all bars alike; a change before the beat, or late, and never the same chord again.
			static constexpr int turns[8] = {0, 0, 4, 4, 6, 6, 3, 5};
			const bool law2 = lawNow() >= atelier::kDrawLaw2;
			int cut[2] = {};
			for (int& x : cut)
				x = law2 ? turns[d.below(8)] : 0;  // law 1 draws nothing here
			int k = 0, last = -1;
			for (int i = 0; i < p.len; i += span, k++) {
				if (law2) {
					const int in = i % bar, at = bar * cut[i / bar % 2] / 8;
					span = in < at ? at - in : bar - in;
				}
				atelier::SeqStep& a = p.s[i];
				int root = k == 0 ? 0 : freedom.degree(roots[d.below(6)]);
				for (int turn = 0; law2 && root == last && turn < 4; turn++)
					root = roots[d.below(6)];
				last = root;
				const int shape[3] = {0, d.chance(0.2f) ? 3 : 2, d.chance(0.3f) ? 6 : 4};
				for (int n = 0; n < 3; n++)
					a.note[n] = static_cast<int8_t>(std::max(0, std::min(127, 48 + theory::degreePitch(*c.scale, c.root, root + shape[n], 0))));
				a.vel = static_cast<uint8_t>(80 + d.below(20));
				a.gate = 4;
				for (int j = i + 1; j < std::min(p.len, i + span); j++)
					p.s[j].tie = 1;
			}
			return p;
		}
		if (atelier::fams::own(fam)) {
			const float beats = !atelier::fams::travels(fam) ? 0.f
			                    : soundSeed ? onde::kDivBeats[atelier::fams::travelDiv(fam, soundSeed, 0.f)]
			                                : atelier::fams::beatsOf(m->scenes[scene].s[t].s.v);
			if (atelier::fams::line(p, fam, beats > 0.f ? beats : 4.f, barLen(), d, freedom, *c.scale, c.root, lawNow() >= atelier::kDrawLaw2))
				return p;
		}
		const int base = fam == onde::R_BASS ? 36 : 60;
		if (fam != onde::R_FX) {
			atelier::lines::write(p, st, base, d, freedom, *c.scale, c.root);
			if (lawNow() >= atelier::kDrawLaw2 && fam == atelier::FAM_ALIEN)
				atelier::fams::holdOn(p);
			return p;
		}
		static constexpr int degrees[8] = {0, 2, 4, 6, 4, 2, 1, 0};
		const int turn = d.below(4);
		int n = 0;
		for (int i = 0; i < p.len; i++) {
			const int j = p.len % bar ? i % 16 : core::metergen::srcStep(core::meter::id(), i % bar);
			if (j < 0 || j % 8 || !d.chance(0.6f))
				continue;
			if (n > 0 && freedom.roll(0.2f))
				continue;
			atelier::SeqStep& a = p.s[i];
			const int deg = freedom.degree(degrees[(turn + n++) % 8]);
			a.note[0] = static_cast<int8_t>(std::max(0, std::min(127, base + theory::degreePitch(*c.scale, c.root, deg, 0))));
			a.vel = static_cast<uint8_t>((j % 4 ? 74 : 97) + d.below(20));
			a.gate = 16;
		}
		if (!n)
			p.s[0].note[0] = static_cast<int8_t>(base + c.root);
		return p;
	}
	atelier::Pattern mutated(int t, uint32_t sd, const Context& c) const {
		atelier::Pattern p = m->seq[t].now();
		atelier::Dice d(sd);
		bool moved = false;
		for (int pass = 0; pass < 8 && !moved; pass++)
			for (int i = 0; i < p.len; i++) {
				atelier::SeqStep& s = p.s[i];
				if (s.tie)
					continue;
				if (s.on()) {
					if (d.chance(0.5f * mutAmt)) {
						const int dir = d.chance(0.5f) ? 1 : -1;
						for (int8_t& n : s.note)
							if (n >= 0)
								n = static_cast<int8_t>(scaleStep(*c.scale, c.root, n, dir));
						moved = true;
					}
					if (d.chance(0.4f * mutAmt))
						s.vel = static_cast<uint8_t>(std::max(40, std::min(127, s.vel + d.below(41) - 20)));
					if (i > 0 && d.chance(0.15f * mutAmt) && !p.s[(i + 1) % p.len].tie) {
						s.clear();
						moved = true;
					}
				}
				else if (d.chance(0.12f * mutAmt)) {
					for (int k = 1; k < p.len; k++) {
						const atelier::SeqStep& q = p.s[(i + p.len - k) % p.len];
						if (!q.on())
							continue;
						s.note[0] = static_cast<int8_t>(scaleStep(*c.scale, c.root, q.note[0], d.chance(0.5f) ? 1 : -1));
						s.vel = q.vel;
						s.gate = q.gate > 4 ? 4 : q.gate;
						moved = true;
						break;
					}
				}
			}
		return p;
	}
	/// The tracks of `mask` that hold a sound: GEN and MUTATE never make one up in an empty track.
	uint8_t withSound(uint8_t mask, int scene) {
		const uint8_t full = static_cast<uint8_t>(mask & m->filled(scene));
		if (!full) {
			if (!m->filled(scene))
				guide.say("LISIERE empty: SEND from ATELIER");
			else
				guide.say("TRACK %d empty: SEND from ATELIER", track + 1);
		}
		return full;
	}
	/// GEN of the tracks of `mask` in scene `scene`: the notes now, the sounds when the worker made them.
	/// A scene still empty takes the sounds of the one that plays first (as when it is launched).
	/// False: no track with a sound, nothing done.
	/// `make`: a track with no sound gets one too, with its notes (the GEN of the panel and of the page: a machine just added plays).
	bool gen(uint8_t mask, int scene, int what, int st, uint32_t seed, const Context& c, bool make = false) {
		if (!c.scale)
			return false;
		const bool blank = !m->scenes[scene].used;
		if (make && !(mask & m->filled(blank ? m->cur : scene)))
			what = T_ALL;
		else
			mask = withSound(mask, blank ? m->cur : scene);
		if (!mask)
			return false;
		st = st < 0 || st >= atelier::kStyles ? style : st;
		m->remember(scene, what == T_NOTES ? "GEN notes" : what == T_SOUND ? "GEN sound" : "GEN");
		if (blank) {
			Lisiere::Edition e(m->edition);
			m->scenes[scene] = m->now();
			m->scenes[scene].used = 1;
			anchorsFrom(m->cur, scene);
		}
		for (int t = 0; t < kTracks; t++) {
			if (!((mask >> t) & 1u))
				continue;
			if (what != T_SOUND)
				writeNotes(t, scene, lineNew(t, scene, st, seed, c, what == T_NOTES ? 0u : std::max(1u, seed + 7919u * static_cast<uint32_t>(t))));
			if (what != T_NOTES)
				askSound(t, scene, lisiere::C_GEN, st, seed + 7919u * static_cast<uint32_t>(t));
		}
		if (what == T_NOTES)
			for (int t = 0; t < kTracks; t++)
				if ((mask >> t) & 1u)
					anchorNow(t, scene);
		runParam = -1;
		return true;
	}
	bool mutate(uint8_t mask, int what, const Context& c) {
		if (!c.scale || !(mask = withSound(mask, m->cur)))
			return false;
		keep(what == T_NOTES ? "MUTATE notes" : what == T_SOUND ? "MUTATE sound" : "MUTATE");
		for (int t = 0; t < kTracks; t++) {
			if (!((mask >> t) & 1u))
				continue;
			const uint32_t seed = nextSeed();
			if (!anchor(t).ok)
				anchorNow(t);  // no SEND nor GEN here yet: what played before the first MUTATE
			if (what != T_SOUND)
				writeNotes(t, m->cur, m->seq[t].now().any() ? mutated(t, seed, c) : lineNew(t, m->cur, style, seed, c));
			if (what != T_NOTES)
				askSound(t, m->cur, lisiere::C_MUTATE, style, seed);
		}
		return true;
	}
	/// INIT: track `t` empty again, its sound and its notes (its volume, pan and mute stay), one Undo.
	void initTrack(int t) {
		if (!m->slot(t).full && !m->seq[t].now().any()) {
			guide.say("TRACK %d is empty already", t + 1);
			return;
		}
		keep("track emptied");
		handLen[t][m->cur] = 0;
		m->clearTrack(t, barLen());
		guide.say("TRACK %d: emptied  Undo = back", t + 1);
	}
	void toAnchor(uint8_t mask) {
		bool any = false;
		for (int t = 0; t < kTracks; t++)
			any = any || (((mask >> t) & 1u) && anchor(t).ok);
		if (!any) {
			guide.say("ANCHOR: none yet");
			return;
		}
		keep("ANCHOR");
		for (int t = 0; t < kTracks; t++)
			if (((mask >> t) & 1u) && anchor(t).ok) {
				m->rev[m->cur][t]++;  // a MUTATE still in the worker's hands does not come after it
				m->putSound(t, m->cur, anchor(t).s);
				writeNotes(t, m->cur, anchor(t).p);
			}
	}
	void newPress(const Context& c) {
		const uint8_t mask = static_cast<uint8_t>(1u << track);
		if (deleteHeld) {
			toAnchor(mask);
			if (anchor(track).ok)
				guide.say("TRACK %d: back to %.16s", track + 1, anchor(track).s.name);
		}
		else if (c.shift) {
			if (gen(mask, m->cur, target, style, nextSeed(), c))
				guide.say("GEN %s, track %d", kTargetNames[target], track + 1);
		}
		else {
			if (mutate(mask, target, c))
				guide.say("MUTATE %s, track %d", kTargetNames[target], track + 1);
		}
	}
	void recForget() {
		for (int t = 0; t < kTracks; t++)
			m->seq[t].recForget();
		for (Hand& h : hand)
			h.rec = false;
		recKept = false;
	}
	void undoPress(bool redo) {
		const lisiere::Snap* s = redo ? m->next() : m->last();
		if (!s) {
			guide.say(redo ? "REDO: nothing" : "UNDO: nothing");
			return;
		}
		guide.say("%s: %.18s (scene %d)", redo ? "REDO" : "UNDO", s->what, s->scene + 1);
		if (redo)
			m->redoOnce();
		else
			m->undoOnce();
		for (int t = 0; t < kTracks; t++)
			fingersFollow(t);
		runLeft = 0.f;
		if (strip.touched)
			strip.down();
		recForget();
		stepKept = false;
		heldUsed = true;
	}

	// --- the scenes ---------------------------------------------------------------------------------------
	void launchNow(int i) {
		core::tempLeave();  // (corrjeu) TEMP
		recFlush();
		const int was = m->cur;
		const bool empty = m->launch(i, true);
		if (empty)
			anchorsFrom(was, i);
		stepPage = 0;
		if (heldStep >= 0)
			heldStep = -1;
		if (empty)
			guide.say("SCENE %s empty: sounds, no notes", session::sceneTag(i));
		else
			guide.say("SCENE %s", session::sceneTag(i));
	}
	/// (corrlis) Select + a scene: its sounds and notes as the last whole ones put there (SEND, GEN, Browse,
	/// a copy, the patch), the turns since dropped; one Undo. False: nothing to go back to.
	bool reloadScene(int p) {
		bool any = false;
		for (int t = 0; p >= 0 && p < kScenes && t < kTracks; t++)
			any = any || (m->sceneUsed(p) && anchor(t, p).ok);
		if (!any) {
			guide.say("SCENE %s: nothing stored", session::sceneTag(p));
			return false;
		}
		if (recKept)
			recFlush();
		m->remember(p, "scene reloaded");
		runParam = -1;
		for (int t = 0; t < kTracks; t++)
			if (anchor(t, p).ok) {
				m->rev[p][t]++;  // a MUTATE still in the worker's hands does not come after it
				m->putSound(t, p, anchor(t, p).s);
				writeNotes(t, p, anchor(t, p).p);
			}
		guide.say("SCENE %s RELOADED  Undo = back", session::sceneTag(p));
		return true;
	}
	/// Scene `p` (0..31): its button down.
	void sceneDown(int p, bool shift) {
		if (guide.select && !deleteHeld && !dupHeld) {
			if (reloadScene(p) && p != m->cur) {  // then as a tap
				if (running) {
					m->queued = p;
					m->prepare(p);
				}
				else {
					launchNow(p);
					guide.say("SCENE %s RELOADED  Undo = back", session::sceneTag(p));
				}
			}
			return;
		}
		if (deleteHeld) {
			if (!m->sceneUsed(p)) {
				guide.say("SCENE %s is empty already", session::sceneTag(p));
				if (m->play.chain.chained(p)) {
					m->remember(p, "the chain");
					m->play.chain.unlink(p);
					guide.say("SCENE %s: chain off", session::sceneTag(p));
				}
				return;
			}
			clearScene(p);
			return;
		}
		if (dupHeld) {
			if (dupFrom >= 0 && dupBtn != p) {
				copyScene(dupFrom, p);
				dupFrom = -1;
			}
			else {
				dupFrom = dupBtn = p;
			}
			return;
		}
		if (heldScene >= 0 && heldScene != p) {  // Shift: Core makes it a "?" after
			chainScenes(heldScene, p);
			return;
		}
		if (!shift) {
			heldScene = p;
			heldQueued = false;
		}
		if (shift || !running) {
			launchNow(p);
			return;
		}
		if (m->queued == p) {
			m->queued = -1;
			guide.say("SCENE %s: cancelled", session::sceneTag(p));
			return;
		}
		heldWas = m->queued;
		m->queued = p;
		heldQueued = true;
		m->prepare(p);
		guide.say(p == m->cur ? "SCENE %s: from step 1, on the bar" : "SCENE %s on the bar", session::sceneTag(p));
	}
	/// A scene held and another, or an encoder: its press was for the chain, it does not start.
	void chainHold(int s) {
		if (heldQueued && m->queued == s)
			m->queued = heldWas;  // the scene that waited before goes on waiting
		heldQueued = false;
	}
	void chainSay(int s) {
		char b[40];
		m->play.chain.text(s, true, b, sizeof(b), 'S');
		guide.say("CHAIN %s", b);
	}
	void chainScenes(int from, int to) {
		chainHold(from);
		keep("the chain");
		m->play.chain.toggle(from, to);
		chainSay(from);
	}
	void chainTurn(int s, int e, int delta) {
		chainHold(s);
		keepRun(3200 + 10 * s + e, "the chain");
		int next = m->play.chain.next(s), times = m->play.chain.times(s);
		if (e == 0) {
			for (int d = delta > 0 ? 1 : -1, to = next + d; to >= -1 && to < kScenes; to += d)
				if (to != s) {  // not itself
					next = to;
					break;
				}
		}
		else
			times += delta > 0 ? 1 : -1;
		m->play.chain.set(s, next, times, core::kChainBarsMax);
		chainSay(s);
	}
	/// A bar starts: a pass of the scene that plays has ended; the scene it leads to waits for this very bar.
	void chainBar() {
		core::SceneChain<kScenes>& ch = m->play.chain;
		if (!chainOn || ch.playing != m->cur) {
			ch.start(m->cur);
			chainOn = true;
			return;
		}
		const int n = ch.passEnded();
		if (n < 0 || m->queued >= 0 || m->play.halted)
			return;
		if (!m->sceneUsed(n)) {
			guide.say("CHAIN: SCENE %s is empty, goes on", session::sceneTag(n));
			return;
		}
		m->queued = n;
	}
	/// The scene the chain goes to on the next bar, -1 none.
	int chainNext() const {
		const int n = running && chainOn && !m->play.halted && m->play.chain.playing == m->cur ? m->play.chain.dueNext() : -1;
		return n >= 0 && n != m->cur && m->sceneUsed(n) ? n : -1;
	}
	/// Button `b` (0..7) let go; the page may have turned since it went down.
	void sceneUp(int b) {
		if (heldScene >= 0 && session::rowOfScene(heldScene) == b)
			heldScene = -1;
		if (dupBtn < 0 || session::rowOfScene(dupBtn) != b)
			return;
		if (dupFrom >= 0)
			copyScene(m->cur, dupFrom);
		dupFrom = dupBtn = -1;
	}
	void clearScene(int p) {
		m->remember(p, "scene emptied");
		for (auto& h : handLen)
			h[p] = 0;
		m->clearScene(p, barLen());
		runParam = -1;
		guide.say(p == m->cur ? "SCENE %s: notes gone, sounds kept" : "SCENE %s: emptied", session::sceneTag(p));
	}
	void copyScene(int from, int to) {
		if (from == to) {
			guide.say("SCENE %s onto itself: nothing", session::sceneTag(to));
			return;
		}
		if (!m->sceneUsed(from)) {
			guide.say("SCENE %s is empty: nothing copied", session::sceneTag(from));
			return;
		}
		m->remember(to, "scene copied over");
		m->copyScene(from, to);
		anchorsFrom(from, to);
		runParam = -1;
		guide.say("SCENE %s > %s copied", session::sceneTag(from), session::sceneTag(to));
	}

	// --- the lower row --------------------------------------------------------------------------------------
	void selectTrack(int t) {
		if (t < 0 || t >= kTracks)
			return;
		track = t;
		heldStep = -1;
		stepPage = 0;
		guide.say("TRACK %d: %.16s", t + 1, m->slot(t).full ? m->slot(t).name : "no sound");
	}
	void muteTake(int t, bool now) {
		if (t < 0 || t >= kTracks)
			return;
		const uint8_t bit = static_cast<uint8_t>(1u << t);
#ifdef PUSHRACK_APP
		if (now || !running || !(m->muteWait & bit))
			keep("mute");
#endif
		if (now || !running) {
			m->muteWait &= static_cast<uint8_t>(~bit);
			m->turnMutes(bit);
			guide.say("TRACK %d: %s", t + 1, m->muted(t) ? "MUTE" : "plays");
			return;
		}
		m->muteWait ^= bit;
		if (m->muteWait & bit)
			guide.say("TRACK %d: %s on the bar", t + 1, m->muted(t) ? "plays" : "MUTE");
		else
			guide.say("TRACK %d: stays %s", t + 1, m->muted(t) ? "muted" : "on");
	}
	void soloTake(int t, bool now) {
		if (t < 0 || t >= kTracks)
			return;
		const uint8_t bit = static_cast<uint8_t>(1u << t);
		lisiere::Play& p = m->play;
#ifdef PUSHRACK_APP
		if (now || !running || !(p.soloWait & bit))
			keep("solo");
#endif
		if (now || !running) {
			p.soloWait &= static_cast<uint8_t>(~bit);
			p.solo ^= bit;
			m->silence();
			guide.say("TRACK %d: SOLO %s", t + 1, p.solo & bit ? "on" : "off");
			return;
		}
		p.soloWait ^= bit;
		guide.say(p.soloWait & bit ? "TRACK %d: SOLO %s on the bar" : "TRACK %d: SOLO stays %s", t + 1, ((p.solo & bit) != 0) != ((p.soloWait & bit) != 0) ? "on" : "off");
	}
	void lower(int i, bool shift) {
		if (soloHeld || muteHeld) {
			if (soloHeld)
				soloTake(i % kTracks, shift);
			else
				muteTake(i % kTracks, shift);
			return;
		}
		if (devPage > 0) {
			nav.press(kTabs, i);
			devPage = nav.shown;
			return;
		}
		if (i >= kTracks) {
			muteTake(i - kTracks, shift);
			return;
		}
		if (deleteHeld) {
			initTrack(i);
		}
		else if (dupHeld) {
			if (dupTrack < 0 || dupTrack == i) {
				dupTrack = i;
				guide.say("TRACK %d > ?", i + 1);
				return;
			}
			keep("track copied over");
			const lisiere::Slot s = m->slot(dupTrack);
			m->rev[m->cur][i]++;
			m->putSound(i, m->cur, s);
			writeNotes(i, m->cur, m->seq[dupTrack].now());
			m->now().rate[i] = m->now().rate[dupTrack];
			m->now().transpose[i] = m->now().transpose[dupTrack];
			m->rates();
			guide.say("TRACK %d > %d copied", dupTrack + 1, i + 1);
			dupTrack = -1;
		}
		else if (shift) {
			giveBack(i);
		}
		else
			selectTrack(i);
	}
	void giveBack(int i) {
		if (!m->slot(i).full) {
			guide.say("TRACK %d: no sound to give back", i + 1);
			return;
		}
		lisiere::Cmd c;
		c.kind = lisiere::C_RETURN;
		c.base = m->slot(i);
		guide.say(m->post(c) ? "TRACK %d: RETURN to ATELIER" : "TRACK %d: busy, again", i + 1);
	}

	// --- the steps --------------------------------------------------------------------------------------------
	int stepPages() const { return (seq().now().len + core::kStepsPerPage - 1) / core::kStepsPerPage; }
	/// Clip with no page open and no step held: the notes of eight steps on the encoders, as RACINE
	/// (the row of the page the last step touched is on).
	bool notesPage() const { return clip && heldStep < 0 && devPage == 0 && heldScene < 0; }
	int noteStep(int i) const {
		const int first = core::kStepsPerPage * stepPage;
		const int row = lastStep >= first && lastStep < first + core::kStepsPerPage ? (lastStep - first) / push::kPadCols : 0;
		return first + push::kPadCols * row + i;
	}
	void noteTurn(int i, int delta, const Context& c) {
		const int st = i < 0 || i >= push::kEncoders ? -1 : noteStep(i);
		if (st < 0 || st >= seq().now().len || !delta || !c.scale)
			return;
		keepRun(kNoteRun + st, "notes of the steps");
		atelier::SeqStep& s = seq().now().s[st];
		const int d = delta > 0 ? 1 : -1;
		if (!s.on()) {  // a rest or a tie becomes the note of the pen
			s.tie = 0;
			s.note[0] = static_cast<int8_t>(pen[track]);
			m->now().used = 1;
		}
		else
			for (int8_t& n : s.note)
				if (n >= 0) {
					const int to = c.shift ? n + 12 * d : scaleStep(*c.scale, c.root, n, d);
					if (to >= 0 && to <= 127)
						n = static_cast<int8_t>(to);
				}
		pen[track] = s.note[0];
		lastStep = st;
	}
	void noteColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		const int st = noteStep(i);
		if (st >= seq().now().len) {
			std::snprintf(name, ns, "%d", st + 1);
			std::snprintf(value, vs, "..");
			return;
		}
		const atelier::SeqStep& s = seq().now().s[st];
		std::snprintf(name, ns, (guide.touched >> i & 1u) ? "[%d%s]" : "%d%s", st + 1, s.slide ? "s" : "");
		int more = 0;
		for (int8_t n : s.note)
			more += n >= 0;
		if (!s.on())
			std::snprintf(value, vs, s.tie ? "tie" : "--");
		else if (more > 1)
			std::snprintf(value, vs, "%s%d+%d", theory::noteName(s.note[0] % 12), s.note[0] / 12 - 1, more - 1);
		else
			std::snprintf(value, vs, "%s%d", theory::noteName(s.note[0] % 12), s.note[0] / 12 - 1);
	}
	void turnStep(int i, int delta) {
		atelier::SeqStep& own = seq().now().s[heldStep];
		atelier::SeqStep st = own;
		heldUsed = true;
		const int d = delta > 0 ? 1 : -1;
		switch (i) {
			case 0:
				heldPen = false;  // its note turned: chosen
				for (int8_t& n : st.note)
					if (n >= 0)
						n = static_cast<int8_t>(machine::nudgeStepped(n, d, 0, 127));
				break;
			case 1: st.vel = static_cast<uint8_t>(machine::nudgeStepped(st.vel, d * 4, 1, 127)); break;
			case 2: st.gate = static_cast<uint8_t>(machine::nudgeStepped(st.gate, d, 1, 16)); break;
			case 3: st.prob = static_cast<uint8_t>(machine::nudgeStepped(st.prob, d * 5, 0, 100)); break;
			case 4:
				st.cond = static_cast<uint8_t>(machine::nudgeStepped(st.cond, d, 0, core::kTrigConds - 1));
				guide.say("STEP %d: %s", heldStep + 1, st.cond ? core::trigCondName(st.cond) : "always");
				break;
			case 7:
				st.slide = d > 0 ? 1 : 0;
				guide.say("STEP %d: SLIDE %s", heldStep + 1, st.slide ? "ON" : "off");
				break;
			default: break;
		}
		// (corr3) at its end, nothing moved: no empty entry of Undo
		if (std::equal(st.note, st.note + atelier::kStepNotes, own.note) && st.vel == own.vel && st.gate == own.gate && st.prob == own.prob && st.cond == own.cond &&
		    st.slide == own.slide)
			return;
		stepKeep("a step");
		own = st;
	}
	void lockTurn(int p, int delta, bool fine) {
		if (!m->slot(track).full)
			return;
		atelier::SeqStep& st = seq().now().s[heldStep];
		stepKeep("a lock");
		heldUsed = true;
		const onde::ParamDef& d = onde::params()[p];
		const int l = st.locks.find(p);
		if (deleteHeld) {
			if (l >= 0) {
				st.locks.remove(p);
				guide.say("STEP %d: %.8s unlocked", heldStep + 1, d.name);
			}
			return;
		}
		if (fixedHeld) {
			if (l < 0)
				return;
			st.locks.cond[l] = static_cast<uint8_t>(machine::nudgeStepped(st.locks.cond[l], delta > 0 ? 1 : -1, 0, core::kTrigConds - 1));
			guide.say("STEP %d %.8s: %s", heldStep + 1, d.name, st.locks.cond[l] ? core::trigCondName(st.locks.cond[l]) : "always");
			return;
		}
		const float span = d.hi - d.lo > 0.f ? d.hi - d.lo : 1.f;
		float v = core::stepPlay(onde::lockNorm(p, m->slot(track).s.v[p]), st.locks.get(p, onde::lockNorm(p, m->slot(track).s.v[p])));
		if (onde::isFiltType(p))  // (corrfiltres) the list of before keeps its places
			v = onde::lockNorm(p, onde::lockReal(p, v) + (delta > 0 ? 1.f : -1.f));
		else
			v += d.stepped ? static_cast<float>(delta > 0 ? 1 : -1) / span : static_cast<float>(delta) * (fine ? 0.001f : 0.01f);
		v = onde::clamp01(v);
		if (!st.locks.set(p, core::stepStore(onde::lockNorm(p, m->slot(track).s.v[p]), v, d.stepped)))
			guide.say("LOCKS: eight on this step already");
	}
	void stepDown(int st, int vel, int pad) {
		atelier::Pattern& pt = seq().now();
		atelier::SeqStep& s = pt.s[st];
		if (deleteHeld) {
			if (s.on() || s.tie) {
				keep("a step");
				s.clear();
			}
			return;
		}
		if (dupHeld) {
			dupStepAt(st);
			return;
		}
		if (heldStep >= 0 && st > heldStep) {  // a step held + a step further: TIE up to there
			bool all = true;
			for (int k = heldStep + 1; k <= st; k++)
				all = all && pt.s[k].tie;
			stepKeep("a TIE");
			for (int k = heldStep + 1; k <= st; k++) {
				if (!all)
					pt.s[k].clear();
				pt.s[k].tie = all ? 0 : 1;
			}
			heldUsed = true;
			guide.say(all ? "UNTIE %d-%d" : "TIE %d > %d", heldStep + 1, st + 1);
			return;
		}
		heldStep = lastStep = st;
		heldPad = pad;
		heldUsed = stepKept = false;
		heldWasOn = s.on() || s.tie;
		heldPen = !heldWasOn;
		if (!heldWasOn) {
			stepKeep("a step");
			s.note[0] = static_cast<int8_t>(pen[track]);
			s.vel = static_cast<uint8_t>(vel < 1 ? 1 : vel);
			heldUsed = true;
			m->now().used = 1;
		}
	}
	void stepUp(int pad) {
		if (pad != heldPad)
			return;
		heldPad = -1;
		if (heldStep < 0)
			return;  // the track, the scene or the view changed meanwhile
		if (heldWasOn && !heldUsed) {
			stepKeep("a step");
			seq().now().s[heldStep].clear();
		}
		heldStep = -1;
		stepKept = false;
	}
	void doublePress() {
		if (2 * seq().now().len > atelier::kSeqSteps) {
			guide.say("DOUBLE: %d steps is the most", atelier::kSeqSteps);
			return;
		}
		keep("DOUBLE");
		seq().doubleUp();
		guide.say("DOUBLE: %d steps", seq().now().len);
	}
	/// Duplicate held: the first step pressed is copied onto the next ones.
	void dupStepAt(int st) {
		dupFrom = dupTrack = -1;
		const atelier::SeqStep& s = seq().now().s[st];
		if (dupStep < 0) {
			if (s.on() || s.tie)
				dupStep = st;
			guide.say(dupStep < 0 ? "STEP %d is empty: nothing to copy" : "COPY STEP %d: tap where", st + 1);
			return;
		}
		if (st == dupStep)
			return;
		keep("a step copied");
		seq().copyStep(dupStep, st);
		guide.say("STEP %d = copy of %d", st + 1, dupStep + 1);
	}
	/// The keys held end in their steps; another note opens another entry of Undo.
	void recFlush() {
		for (int t = 0; t < kTracks; t++)
			m->seq[t].recFlush();
		for (Hand& h : hand)
			h.rec = false;
		recKept = false;
	}

	// --- the keys ----------------------------------------------------------------------------------------------
	int keyAt(const Context& c, int row, int col) const {
		const int k = 48 + theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave[track]);
		return k < 0 ? 0 : (k > 127 ? 127 : k);
	}
	/// The track the pads of `row` play: the one chosen, or two rows each (NOTE again).
	int padTrack(int row) const { return zones && !clip ? kTracks - 1 - row / 2 : track; }
	int padKey(const Context& c, int row, int col) const {
		if (!zones || clip)
			return keyAt(c, row, col);
		const int t = padTrack(row), k = 48 + theory::degreePitch(*c.scale, c.root, col + (row & 1 ? c.scale->size : 0), octave[t]);
		return k < 0 ? 0 : (k > 127 ? 127 : k);
	}
	template <class F>
	void eachFinger(F&& f) {
		for (Hand& h : hand)
			f(h);
		for (auto& t : cv)
			for (Hand& h : t)
				f(h);
		for (Linked& l : linked)
			f(l.h);
	}
	bool live(const lisiere::Deck* d, uint32_t gen, int t) const { return d && d == &m->tr[t].on() && d->gen == gen; }
	void voiceQuiet(lisiere::Deck* d, uint32_t gen, int t, int k) {
		if (k < 0 || !live(d, gen, t))
			return;  // the sound it played left: its deck has let everything go
		uint8_t& n = m->hand[t][k];
		n = n > 0 ? n - 1 : 0;
		if (n == 0)
			d->a.noteOff(k);
	}
	void fingerQuiet(Hand& h) {
		for (int k : h.note)
			voiceQuiet(h.deck, h.gen, h.track, k);
		h.deck = nullptr;
	}
	void dropLatched(int t) {
		Latched& l = latched[t];
		for (int i = 0; i < l.n; i++)
			voiceQuiet(l.deck, l.gen, t, l.key[i]);
		l.n = 0;
		l.deck = nullptr;
	}
	bool fingersOn(int t, const Hand* but) {
		bool any = false;
		eachFinger([&](const Hand& h) { any = any || (&h != but && h.key >= 0 && h.track == t && !h.guest); });
		return any;
	}
	/// A key, its chord, on track `t`. False: nothing takes it.
	bool fingerOn(Hand& h, int t, int k, int vel, const theory::Scale& sc, int root, bool guest = false) {
		h = Hand();
		h.guest = guest;
		h.key = static_cast<int8_t>(k);
		h.track = static_cast<int8_t>(t);
		if (!guest)
			pen[t] = k;
		if (!m->slot(t).full)
			return false;
		h.note[0] = static_cast<int8_t>(k);
		const int* deg = lisiere::kChordDegrees[m->play.chord[t]];
		for (int i = 0; i < 3 && deg[i]; i++) {
			int x = k;
			if (deg[i] == 7)
				x = k + 12;
			else
				for (int d = 0; d < deg[i]; d++)
					x = scaleStep(sc, root, x, 1);
			h.note[1 + i] = static_cast<int8_t>(x > k && x < 128 ? x : -1);
		}
		arp::Arp& a = m->play.arp[t];
		if (a.on) {
			h.arp = true;
			if (guest) {  // as a step of the sequence: what the hand latched stays
				const bool latch = a.latch;
				a.latch = false;
				for (int8_t& x : h.note) {
					if (x >= 0 && a.find(x) < 0)
						a.press(x, vel);
					else
						x = -1;  // the hand or the sequence gave it already: it is not its to take away
				}
				a.latch = latch;
				return true;
			}
			for (int x : h.note)
				if (x >= 0) {
					arpParked[t] = false;
					a.press(x, vel);
					m->play.seqKey[t][x] = false;  // the hand's now
				}
			return true;
		}
		if (!m->plays(t))
			return false;
		if (a.latch && !guest && !fingersOn(t, &h))
			dropLatched(t);
		h.deck = &m->tr[t].on();
		h.gen = h.deck->gen;
		for (int x : h.note)
			if (x >= 0) {
				m->noteOn(t, x, vel);
				if (m->hand[t][x] < 255)
					m->hand[t][x]++;
			}
		return true;
	}
	void fingerOff(Hand& h) {
		if (h.key < 0)
			return;
		const int t = h.track;
		if (h.arp) {
			for (int k : h.note) {
				bool other = false;
				eachFinger([&](const Hand& o) {
					for (int x : o.note)
						other = other || (&o != &h && o.arp && o.track == t && x == k);
				});
				if (k >= 0 && !other) {
					arp::Arp& a = m->play.arp[t];
					const int i = h.guest ? a.find(k) : -1;
					if (!h.guest)
						a.release(k);
					else if (i >= 0)
						a.remove(i);
				}
			}
		}
		else if (m->play.arp[t].latch && !h.guest && live(h.deck, h.gen, t)) {
			Latched& l = latched[t];
			if (l.deck != h.deck || l.gen != h.gen)
				l.n = 0;
			l.deck = h.deck;
			l.gen = h.gen;
			for (int k : h.note)
				if (k >= 0) {
					if (l.n < Latched::kMax)
						l.key[l.n++] = static_cast<int8_t>(k);
					else
						voiceQuiet(h.deck, h.gen, t, k);
				}
		}
		else
			fingerQuiet(h);
		if (h.rec)
			for (int k : h.note)
				if (k >= 0)
					m->seq[t].recOff(k);
		h = Hand();
	}
	void keyOn(int pad, int t, int k, int vel, const Context& c) {
		Hand& h = hand[pad];
		const bool took = fingerOn(h, t, k, vel, *c.scale, c.root);
		if (!m->slot(t).full)
			sayEmpty(t);
		else if (!m->plays(t) && !m->play.deaf)
			guide.say(m->muted(t) ? "TRACK %d is muted" : "TRACK %d: another is SOLO", t + 1);
		if (rec && running && took && m->plays(t) && !(clip && heldStep >= 0)) {
			if (!recKept)
				keep("a take");
			recKept = true;
			atelier::Seq& q = m->seq[t];
			for (int x : h.note) {
				if (x < 0)
					continue;
				if (!h.arp)
					q.recSteal(x);
				if (q.recOn(q.recAt(), x, vel)) {
					recNotes++;
					h.rec = true;
					m->now().used = 1;
				}
				else
					guide.say("STEP full: four notes at most");
			}
		}
	}
	void keyOff(int pad) { fingerOff(hand[pad]); }
	/// The V/OCT and GATE jacks of track `t`, channel `ch`, every 32 samples.
	void jackKey(int t, int ch, float volts, float gate, const Context& c) {
		Hand& h = cv[t][ch];
		const int k = std::max(0, std::min(127, 60 + static_cast<int>(std::lround(12.f * (std::isfinite(volts) ? volts : 0.f)))));
		const bool on = h.key >= 0 ? gate > 0.5f : gate >= 1.f;
		if (h.key >= 0 && (!on || h.key != k))
			fingerOff(h);
		if (on && h.key < 0 && c.scale)
			fingerOn(h, t, k, 100, *c.scale, c.root);
	}

	// --- (souris) the notes of another machine ---------------------------------------------------------------
	/// The track they play: the one chosen for them, or the one shown.
	int receiver() const { return m->play.recv > 0 && m->play.recv <= kTracks ? m->play.recv - 1 : track; }
	/// The voice of `h` can glide to another key: it sounds, alone under its note, on the track that receives.
	bool glides(const Hand& h) const {
		return h.key >= 0 && !h.arp && h.track == receiver() && h.note[1] < 0 && live(h.deck, h.gen, h.track) && m->hand[h.track][h.note[0]] == 1;
	}
	/// What the link says, every sample: each of its voices is a finger on the track that receives (its
	/// chord, its arpeggiator). A note that numbers itself starts at a new number; its pitch that moves
	/// under the same one, or a slide, is a glide. A note struck goes where it was struck: the track may
	/// change under it. Nobody writes any more, a track muted: it is let go.
	void linkNotes(bool driven, const core::NoteFrame& f, const Context& c) {
		for (int ch = 0; ch < core::kLinkVoices; ch++) {
			Linked& l = linked[ch];
			if (!driven || ch >= f.channels || f.gate[ch] < 1.f || !c.scale) {
				if (l.down) {
					l.down = false;
					fingerOff(l.h);
				}
				continue;
			}
			if (l.h.deck && (m->muted(l.h.track) || m->play.shut(l.h.track)))
				fingerQuiet(l.h);  // it stays down, silent: the next one sounds when the track is back
			const float volts = std::isfinite(f.pitch[ch]) ? f.pitch[ch] : 0.f, semis = 60.f + 12.f * volts;
			const int k = std::max(0, std::min(127, static_cast<int>(std::lround(semis))));
			const uint16_t id = f.serial[ch];
			bool strike = !l.down || (id ? id != l.serial && !f.slide[ch] : k != l.key);
			if (!strike && l.key >= 0 && k != l.key && std::fabs(semis - static_cast<float>(l.key)) > 0.75f) {
				if (glides(l.h))
					slideLinked(l, k);
				else
					strike = std::fabs(volts - l.volts) < 1e-5f;  // where the glide ends
			}
			if (strike) {
				if (l.down)
					fingerOff(l.h);
				const float vel = std::isfinite(f.vel[ch]) ? f.vel[ch] : 0.8f;
				fingerOn(l.h, receiver(), k, std::max(1, std::min(127, static_cast<int>(std::lround(127.f * vel)))), *c.scale, c.root, true);
				l.down = true;
				l.key = k;
			}
			l.serial = id;
			l.volts = volts;
		}
	}
	void slideLinked(Linked& l, int to) {
		Hand& h = l.h;
		const int t = h.track, from = h.note[0];
		l.key = to;
		if (!h.deck->a.slideTo(from, to, h.deck->a.lastVel))
			return;  // its voice was taken: the next note
		m->hand[t][from] = 0;
		if (m->hand[t][to] < 255)
			m->hand[t][to]++;
		h.key = h.note[0] = static_cast<int8_t>(to);
		m->play.lastKey[t] = to;
	}
	/// ALL OFF: every note held, latched, arpeggiated or left by the sequence, of every track.
	void allKeysOff() {
		for (int t = 0; t < kTracks; t++) {
			m->play.arp[t].clear();
			std::memset(m->play.seqKey[t], 0, sizeof(m->play.seqKey[t]));
			m->arpQuiet(t);
			latched[t].n = 0;
			m->seq[t].allOff([](int) {});
			std::memset(m->hand[t], 0, sizeof(m->hand[t]));
			m->tr[t].on().a.eng->allOff();
			std::memset(m->tr[t].on().a.keyDown, 0, sizeof(m->tr[t].on().a.keyDown));
			m->tr[t].on().a.heldN = 0;
		}
		eachFinger([](Hand& h) {
			h.deck = nullptr;  // a pad still down says nothing more
			h.arp = false;
		});
	}

	// --- the clock ------------------------------------------------------------------------------------------------
	void tick(int64_t t, const Context& c) {
		penKey.follow(c.scale, c.root, pen, kTracks);
		running = true;
		{  // the meter changed on this bar: the sequences start again with it
			const int64_t o = core::meter::current().origin;
			if (o != meterOriginSeen) {
				meterOriginSeen = o;
				if (t == o && o > 0)
					for (int i = 0; i < kTracks; i++)
						if (m->seq[i].pos >= 0)
							m->seq[i].pos = m->seq[i].now().len - 1;
			}
		}
		if (recKept && m->queued >= 0 && core::meter::isBarLine(t))
			recFlush();  // the scene leaves: the keys held end there
		const bool bar = core::meter::isBarLine(t);
		if (t <= m->lastTick)
			chainOn = false;  // the clock went back: the chain counts from there
		if (bar)
			chainBar();
		const int was = m->cur;
		const int r = m->tick(t, c.swing, bar);
		if (r > 100)
			anchorsFrom(was, m->cur);
		if (r > 0) {
			m->play.chain.start(m->cur);
			heldQueued = false;
			stepPage = 0;
			heldStep = -1;
			if (r > 100)
				guide.say("SCENE %s empty: sounds, no notes", session::sceneTag(r - 101));
			else
				guide.say("SCENE %s", session::sceneTag(r - 1));
		}
	}
	bool arpParked[kTracks] = {};
	void transportStopped() {
		for (int t = 0; t < kTracks; t++) {
			arpParked[t] = true;
			m->arpQuiet(t);
		}
		running = false;
		chainOn = false;
		recFlush();
		m->stopped();
		if (m->play.soloWait) {
			m->play.solo ^= m->play.soloWait;
			m->play.soloWait = 0;
			m->silence();
		}
		if (m->queued >= 0)
			launchNow(m->queued);
		if (m->muteWait) {  // no bar to come
			m->turnMutes(m->muteWait);
			m->muteWait = 0;
		}
	}
	/// Core's clock put back: it runs (tick() sees it), or Stop was pressed with the clock stopped.
	void transportReset() {
		if (!running)
			stopAgain = 0.001f;
	}

	// --- events ------------------------------------------------------------------------------------------------------
	bool bendTouch = false;
	core::StripDose strip;  // (corrjeu) the strip alone = PLAY's Filter, open in the middle
	bool stripTurns(float v) const { return bendTouch ? !core::stripAtRest(v) : strip.turns(v, 0.5f + 0.5f * m->play.v[lisiere::PK_FILTER]); }
	void stripTo(float v) {
		if (strip.follow(v, 0.5f + 0.5f * m->play.v[lisiere::PK_FILTER])) {
			const float x = 2.f * v - 1.f;
			setPlay(lisiere::PK_FILTER, std::fabs(x) < 0.03f ? 0.f : x);
		}
		stripSay();
	}
	void stripSay() {
		char b[16];
		playText(lisiere::PK_FILTER, m->play.v[lisiere::PK_FILTER], b, sizeof(b));
		guide.say(strip.caught || strip.last < 0.f ? "STRIP = Filter   %s" : "STRIP = Filter   slide to %s", b);
	}
	/// The track of the keyboard, both its decks: a scene under the finger keeps the bend.
	void bendBy(float semis) {
		for (int t = 0; t < kTracks; t++)
			for (lisiere::Deck& d : m->tr[t].deck)
				d.a.eng->handBend = t == track ? semis : 0.f;
	}
	void onEvent(const push::PushEvent& e, const Context& c) {
		penKey.follow(c.scale, c.root, pen, kTracks);
		using T = push::PushEvent::Type;
		guide.onEvent(e, c.shift);
		switch (e.type) {
			case T::PadDown: {
				if (e.note >= 0) {  // (clavier) a MIDI keyboard: its own note on the track chosen, whatever the pads show
					keyOff(e.row * push::kPadCols + e.col);
					keyOn(e.row * push::kPadCols + e.col, track, e.note, e.value, c);
					break;
				}
				if (cvPage() && e.row == core::kModPadRow) {
					modPadDown(e.col);
					break;
				}
				if (clip && e.row >= kKeyRows) {
					const int st = core::stepAt(e.row, e.col, stepPage);
					if (st >= 0 && st < atelier::kSeqSteps)
						stepDown(st, e.value, e.row * push::kPadCols + e.col);
					break;
				}
				const int k = padKey(c, e.row, e.col);
				keyOff(e.row * push::kPadCols + e.col);
				keyOn(e.row * push::kPadCols + e.col, padTrack(e.row), k, e.value, c);
				if (clip && heldStep >= 0) {
					atelier::SeqStep& st = seq().now().s[heldStep];
					stepKeep("a step");
					if ((!heldUsed && heldWasOn) || heldPen)
						for (int8_t& n : st.note)
							n = -1;
					heldPen = false;
					st.tie = 0;
					const Hand& h = hand[e.row * push::kPadCols + e.col];
					for (int x : h.note)
						if (x >= 0)
							st.toggle(x);
					if (!st.on())
						st.note[0] = static_cast<int8_t>(k);
					heldUsed = true;
				}
				break;
			}
			case T::PadUp:
				if (hand[e.row * push::kPadCols + e.col].key >= 0)
					keyOff(e.row * push::kPadCols + e.col);
				else
					stepUp(e.row * push::kPadCols + e.col);
				break;
			case T::Encoder:
				if (notesPage())
					noteTurn(static_cast<int>(e.encoder), e.delta, c);
				else
					encoder(static_cast<int>(e.encoder), e.delta, c.shift);
				break;
			case T::EncoderTouch:
				if (!e.down) {
					runLeft = 0.f;
					fire.release();
				}
				liveTouch(static_cast<int>(e.encoder), e.down, c.shift);
				break;
			case T::StripTouch:  // (corrjeu) as RACINE: Shift + strip = the bend, two semitones each way, springing back
				bendTouch = e.down && c.shift;
				bendBy(0.f);
				runLeft = 0.f;  // a touch = one entry of Undo
				strip.up();
				if (e.down && !c.shift) {  // alone: the dose of PLAY's Filter
					strip.down();
					stripSay();
				}
				break;
			case T::Strip:
				if (bendTouch)
					bendBy(4.f * (std::max(0.f, std::min(1.f, e.strip)) - 0.5f));
				else if (strip.touched)
					stripTo(e.strip);
				break;
			case T::LowerButton:
				if (e.down)
					lower(e.index, c.shift);
				break;
			case T::SceneButton:
				if (e.down)
					sceneDown(session::buttonPattern(e.index), c.shift);
				else
					sceneUp(e.index);
				break;
			case T::Button: button(e.button, e.down, c); break;
			default: break;
		}
	}
	void button(push::Button b, bool down, const Context& c) {
		using B = push::Button;
		if (b == B::Delete) {
			deleteHeld = down;
			if (down && c.shift) {
				allKeysOff();
				guide.say("ALL OFF: no note held, 4 tracks");
			}
			return;
		}
		if (b == B::Solo) {
			soloHeld = down;
			return;
		}
		if (b == B::Mute) {
			muteHeld = down;
			return;
		}
		if (b == B::Accent) {
			if (down && c.shift)
				guide.say("FILL");
			m->play.fill = down && c.shift;
			return;
		}
		if (b == B::Duplicate) {
			dupHeld = down;
			if (!down)
				dupTrack = dupFrom = dupBtn = dupStep = -1;
			return;
		}
		if (b == B::FixedLength) {
			fixedHeld = down;
			return;
		}
		if (!down)
			return;
		switch (b) {
			case B::New: newPress(c); break;
			case B::Undo: undoPress(c.shift); break;
			case B::Double: doublePress(); break;
			case B::Record:
				if (rec) {
					recFlush();
					guide.say(recNotes ? "RECORD off: %d notes  Undo = back" : "RECORD off", recNotes);
				}
				else {
					recNotes = 0;
					guide.say(running ? "RECORD: track %d, the keys go into the steps" : "RECORD: waits for Play, track %d", track + 1);
				}
				rec = !rec;
				recKept = false;
				break;
			case B::Clip:
				devicePage(0);
				clip = true;
				guide.say("TRACK %d: rows 8-5 steps, 4-1 keys", track + 1);
				break;
			case B::Note:
				if (!clip && homeLeft <= 0.f) {
					zones = !zones;
					if (zones)
						guide.say("4 TRACKS: 2 rows each, 1 on top");
					else
						guide.say("TRACK %d alone on the pads", track + 1);
				}
				clip = false;
				heldStep = -1;
				break;
			case B::In:
			case B::Out: inOut(b == B::Out ? 1 : -1); break;
			case B::OctaveUp:
			case B::OctaveDown:
				octave[track] = std::max(-3, std::min(3, octave[track] + (b == B::OctaveUp ? 1 : -1)));
				guide.say("OCTAVE: %+d", octave[track]);  // (corrjeu)
				break;
			case B::Left:
			case B::Right:
				if (clip && stepPages() > 1) {
					const int p = core::arrowPage(b, c.shift, stepPage, stepPages());
					if (p >= 0 && p != stepPage) {
						stepPage = p;
						dupStep = dupHeld ? dupStep : -1;
					}
				}
				else
					selectTrack(track + (b == B::Right ? 1 : -1));
				break;
			default: break;
		}
	}
	void advance(float dt) {
		guide.advance(dt);
		if (runLeft > 0.f && !strip.caught)
			runLeft -= dt;
		if (homeLeft > 0.f)
			homeLeft -= dt;
		if (stopAgain > 0.f && (stopAgain -= dt) <= 0.f && !running)
			m->play.cutAsk.fetch_or(0xF, std::memory_order_acq_rel);
		if (!running && dt > 0.f)  // clock stopped: the arpeggiators on a clock of their own
			arpFree.sample(m->bpm, 1.f / dt, [&](int64_t k) {
				for (int t = 0; t < kTracks; t++)
					if (!arpParked[t]) m->arpTick(t, k);
			});
		if (stepPage >= stepPages())
			stepPage = 0;
		takeLiveAsk();
		takeJackAsk();
		core::EditAsk e;
		while (editor.take(e))
			editorAsk(e);
		takeResults();
		modPass();
	}
	void releaseAll() {
		bendTouch = false;
		strip.up();
		bendBy(0.f);
		recFlush();
		rec = false;
		for (int p = 0; p < push::kPadCount; p++)
			keyOff(p);
		heldStep = heldPad = -1;
		stepKept = false;
		runParam = -1;
		runLeft = 0.f;
		fire.release();
		dupTrack = dupFrom = dupBtn = dupStep = -1;
		deleteHeld = dupHeld = fixedHeld = soloHeld = muteHeld = false;
		heldScene = -1;
		heldQueued = false;
		m->play.fill = false;
		mod.learning = -1;
		liveSet.learning = -1;
		liveSet.untouch();
		guide.release();
	}

	/// `in` takes the place of everything, nothing of what played stays in it: no note, no key HOLD kept,
	/// no GEN or scene on its way, no solo, no Undo. It may play: the sequences go on where the bar is.
	void takeState(const State& in) {
		{
			Lisiere::Edition e(m->edition);
			releaseAll();
			const int64_t at = m->lastTick;  // -1: stopped
			m->stopped();
			m->lastTick = at;
			for (int t = 0; t < kTracks; t++) {  // nothing of the arpeggios of before (HOLD kept their keys)
				m->arpSwitch(t, false);
				m->arpQuiet(t);
				m->play.arp[t].clear();
				std::memset(m->play.seqKey[t], 0, sizeof(m->play.seqKey[t]));
				fingersFollow(t);
				dropLatched(t);
			}
			std::memset(m->hand, 0, sizeof(m->hand));
			for (int i = 0; i < kScenes; i++) {
				m->scenes[i] = in.sc[i];
				for (int t = 0; t < kTracks; t++)
					m->seq[t].pat[i] = in.pat[t * kScenes + i];
			}
			m->cur = in.cur;
			for (int t = 0; t < kTracks; t++) {
				m->seq[t].cur = m->cur;
				m->seq[t].recForget();
				octave[t] = in.octave[t];
			}
			m->queued = heldWas = -1;
			m->muteWait = 0;
			m->eco = in.eco;
			m->putPlay(in.play, Lisiere::PART_ARP | Lisiere::PART_CHAIN | Lisiere::PART_RECV);  // PLAY's page: Rack's own params
			for (int t = 0; t < kTracks; t++)
				fingersFollow(t);
			m->play.solo = m->play.soloWait = 0;
			chainOn = false;
			sendTo = in.sendTo;
			zones = in.zones;
			m->xf.end();
			m->forget();
			m->epoch++;
			track = in.track;
			target = in.target;
			style = in.style;
			drawLaw = in.drawLaw;
			std::memcpy(handLen, in.handLen, sizeof(handLen));
			for (auto& r : genRecent)
				r.clear();
			mutAmt = in.mutAmt;
			panelMake = 0;
			m->rates();
			m->reload.store(true);
			m->joinDue = at >= 0;
		}
		for (int i = 0; i < kScenes; i++)
			for (int t = 0; t < kTracks; t++)
				if (m->scenes[i].s[t].full)
					anchorNow(t, i);
				else
					anchor(t, i).ok = false;
	}

	// --- the display ------------------------------------------------------------------------------------------------------
	/// The page is of the track's sound, and it has none: it says what to do.
	bool emptyShown() const {
		if (m->slot(track).full || (clip && heldStep >= 0) || heldScene >= 0 || (notesPage() && seq().now().any()))
			return false;
		if (devPage == 0) {
			for (int i = 0; i < core::kLiveSlots; i++)
				if (liveSet.targetOf(modTable(), i))
					return false;
			return true;
		}
		const int t = tab();
		return t == core::TAB_SOURCE || t == core::TAB_FILTRE || t == core::TAB_AMPLI || t == core::TAB_FX || (t == core::TAB_MOD && !cvPage());
	}
	void column(int i, char* name, size_t ns, char* value, size_t vs) const {
		name[0] = value[0] = 0;
		const int p = devPage > 0 ? idAt(devPage, i) : -1;
		if (heldScene >= 0 && i < 2) {
			std::snprintf(name, ns, i ? "Bars" : "Next");
			if (i)
				std::snprintf(value, vs, "%d", m->play.chain.times(heldScene));
			else if (m->play.chain.chained(heldScene))
				std::snprintf(value, vs, "%s", session::sceneTag(m->play.chain.next(heldScene)));
			else
				std::snprintf(value, vs, "none");
			return;
		}
		if (notesPage()) {
			noteColumn(i, name, ns, value, vs);
			return;
		}
		const lisiere::Slot& s = m->slot(track);
		if (clip && heldStep >= 0) {
			const atelier::SeqStep& st = seq().now().s[heldStep];
			if (p >= 0) {
				std::snprintf(name, ns, "%s", onde::params()[p].name);
				const int l = st.locks.find(p);
				if (l < 0)
					std::snprintf(value, vs, "--");
				else if (fixedHeld)
					std::snprintf(value, vs, "%s", st.locks.cond[l] ? core::trigCondName(st.locks.cond[l]) : "always");
				else {
					char b[24];
					m->tr[track].on().a.eng->textOf(p, Lisiere::lockReal(p, core::stepPlay(onde::lockNorm(p, m->slot(track).s.v[p]), st.locks.value[l])), b, sizeof(b));
					core::offsetColumn(b, sizeof(b), st.locks.value[l]);
				std::snprintf(value, vs, core::hasOffset(st.locks.value[l]) ? "%s" : "L%s", b);
				}
				return;
			}
			std::snprintf(name, ns, "%s", kStepNames[i]);
			switch (i) {
				case 0: std::snprintf(value, vs, st.on() ? "%s%d" : "--", theory::noteName(st.on() ? st.note[0] % 12 : 0), st.note[0] / 12 - 1); break;
				case 1: std::snprintf(value, vs, "%d", st.vel); break;
				case 2: std::snprintf(value, vs, "%d/4", st.gate); break;
				case 3: std::snprintf(value, vs, "%d %%", st.prob); break;
				case 4: std::snprintf(value, vs, "%s", st.cond ? core::trigCondName(st.cond) : "always"); break;
				case 7: std::snprintf(value, vs, "%s", st.slide ? "ON" : "off"); break;
				default: break;
			}
			return;
		}
		switch (tab()) {
			case core::TAB_FX: {
				const core::InsertState& f = s.s.fx.slot[fxSlot];
				if (sub() == 1 || i > 3) {
					if (f.fx != core::IFX_NONE)
						core::insertColumn(f, 1, sub() == 1 ? i : i - 4, name, ns, value, vs);
					return;
				}
				std::snprintf(name, ns, "%s", kFxNames[i]);
				if (i == 2 && m->eco && lisiere::ecoCuts(s.s.fx, fxSlot))
					std::snprintf(value, vs, "ECO cut");
				else if (i == 0)
					std::snprintf(value, vs, "%d/%d", fxSlot + 1, onde::kFxSlots);
				else if (i == 1)
					std::snprintf(value, vs, "%s", f.fx == core::IFX_NONE ? "--" : core::kInsertSpecs[f.fx].name);
				else if (i == 2 && f.fx != core::IFX_NONE)
					std::snprintf(value, vs, "%d %%", static_cast<int>(std::lround(f.mix * 100.f)));
				else if (i == 3)
					valueOf(track, onde::P_FXMIX, value, vs);
				return;
			}
			case core::TAB_PAS:
				if (sub() == kSubArp) {
					std::snprintf(name, ns, "%s", i == 7 ? "Chord" : arp::kArpPageLabels[i]);
					if (i == 7)
						std::snprintf(value, vs, "%s", lisiere::kChordNames[m->play.chord[track]]);
					else
						arp::arpPageValue(m->play.arp[track], i, value, vs);
					return;
				}
				std::snprintf(name, ns, "%s", i == 4 ? core::families::styleFamily(atelier::kStyleNames[style]) : i == 5 && m->slot(track).full ? atelier::kGroupNames[atelier::groupOf(m->slot(track).family)] : kPasNames[i]);
				switch (i) {
					case 0: std::snprintf(value, vs, "%d", seq().now().len); break;
					case 1: std::snprintf(value, vs, "%s", atelier::kRateNames[m->now().rate[track]]); break;
					case 2: std::snprintf(value, vs, "%+d st", m->now().transpose[track]); break;
					case 3: std::snprintf(value, vs, "%s", kTargetNames[target]); break;
					case 4: std::snprintf(value, vs, "%s", atelier::kStyleNames[style]); break;
					case 5: std::snprintf(value, vs, "%s", s.full ? atelier::kFamilyNames[s.family] : ""); break;
					case 6: std::snprintf(value, vs, "%d %%", static_cast<int>(std::lround(mutAmt * 100.f))); break;
					default: break;
				}
				return;
			case core::TAB_MACHINE:
				if (sub() == kSubPlay) {
					std::snprintf(name, ns, "%s", lisiere::kPlayNames[i]);
					refText(R_PLAY + i, value, vs);
					return;
				}
				if (sub() == kSubDuck) {  // (corrlis) under the kick, a dose a track
					std::snprintf(name, ns, "%s %d", i < kTracks ? "Duck" : "Release", i % kTracks + 1);
					valueOf(i % kTracks, i < kTracks ? R_DUCK : R_DUCKREL, value, vs);
					return;
				}
				std::snprintf(name, ns, "%s %d", i < kTracks ? "Vol" : "Pan", i % kTracks + 1);
				valueOf(i % kTracks, i < kTracks ? R_VOL : R_PAN, value, vs);
				return;
			case -1: liveColumn(i, name, ns, value, vs); return;
			default:
				if (p == -2) {
					std::snprintf(name, ns, "ECO");
					std::snprintf(value, vs, "%s", m->eco ? "ON" : "off");
				}
				else if (p == -3) {
					std::snprintf(name, ns, "SEND to");
					std::snprintf(value, vs, "%s", kSendToNames[sendTo]);
				}
				else if (p >= 0 && s.full) {
					std::snprintf(name, ns, "%s", tab() == core::TAB_SOURCE && sub() == 0 ? kSourceNames[i] : onde::params()[p].name);
					valueOf(track, p, value, vs);
				}
		}
	}
	void where(char* out, size_t n) const {
		if (tab() == core::TAB_FX)
			std::snprintf(out, n, m->eco && lisiere::ecoCuts(m->slot(track).s.fx, fxSlot) ? "FX %d %s ECO CUT" : "FX %d %s", fxSlot + 1,
			              core::insertSpec(m->slot(track).s.fx.slot[fxSlot].fx).name);
		else if (tab() == core::TAB_SOURCE && (sub() == 1 || sub() == 2))
			std::snprintf(out, n, "OSC %d%s", osc + 1, sub() == 2 ? " UNI" : "");
		else if (tab() == core::TAB_MOD && sub() == kSubVlfo)
			std::snprintf(out, n, "VLFO %d-%d", 2 * lfoPair + 1, 2 * lfoPair + 2);
		else if (tab() == core::TAB_AMPLI)  // (corrjeu) whose four settings these are
			std::snprintf(out, n, "AMP:%s", onde::kEnvPageNames[sub() < 0 || sub() >= onde::kEnvsAll ? 0 : sub()]);
		else if (devPage > 0)
			kTabs.title(devPage, out, n);
		else
			std::snprintf(out, n, "%s", clip ? "CLIP" : zones ? "4 TRACKS" : "NOTE");
	}
	void legend(core::Legend& l, bool shift) const {
		for (int i = 0; i < kTracks; i++) {
			char b[12];
			std::snprintf(b, sizeof(b), soloHeld ? "SOLO %d" : muteHeld ? "MUTE %d" : deleteHeld ? "INIT %d" : dupHeld ? "COPY %d" : shift ? "RETURN %d" : "TRACK %d", i + 1);
			l.setLower(i, b);
			std::snprintf(b, sizeof(b), soloHeld ? "SOLO %d" : "MUTE %d", i + 1);
			l.setLower(kTracks + i, b, shift ? "now" : "bar");
		}
		for (int n = 0; n < push::kSceneButtons; n++) {
			const int i = session::buttonPattern(n);  // the rack's page shown
			char b[12];
			std::snprintf(b, sizeof(b), "SCENE %s", session::sceneTag(i));
			l.setScene(n, b, i == m->queued ? "next" : i == m->cur ? "play" : m->sceneUsed(i) ? "used" : "empty");
		}
		std::snprintf(l.hint, sizeof(l.hint), "%s", shift ? "SHIFT+New=GEN  +strip=bend  +track=RETURN  +scene=now  +Delete=ALL OFF  +Accent=FILL" : cvPage() ? core::kModInHint : clip ? "Record=keys write  Double=x2  Dup+step+step=copy  Del+step=clear"
		                                       : "New=MUTATE  Note=1 or 4 tracks  Clip=steps  strip=Filter  Scene+scene=chain");
	}
	void render(core::Canvas& cv, const Context& c) const {
		char ed[24], wh[24], badges[24];
		const lisiere::Slot& s = m->slot(track);
		std::snprintf(ed, sizeof(ed), "%d:%s", track + 1, s.full ? s.name : "EMPTY");
		where(wh, sizeof(wh));
		const arp::Arp& ar = m->play.arp[track];
		std::snprintf(badges, sizeof(badges), "%s%s%s%s%s", session::sceneTag(m->cur), rec ? " REC" : "", m->muted(track) ? " MUTE" : m->play.shut(track) ? " SOLO" : "",
		              ar.on ? " ARP" : "", ar.latch ? " HOLD" : "");
		core::modBadge(mod, badges, sizeof(badges));
		core::header(cv, "LISIERE", ed, wh, badges);
		for (int i = 0; i < push::kEncoders; i++) {
			char n[24], v[24];
			column(i, n, sizeof(n), v, sizeof(v));
			n[push::kDisplayColumnWidth] = 0;
			v[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, i, n);
			cv.setColumn(2, i, v);
		}
		if (cvPage() && !(clip && heldStep >= 0) && heldScene < 0) {
			if (cvOutPage())
				mod.drawOutPage(cv, modTable());
			else
				mod.drawInPage(cv, modTable());
		}
		if (emptyShown()) {
			char b[push::kDisplayWidth];
			std::snprintf(b, sizeof(b), m->filled(m->cur) ? "TRACK %d IS EMPTY: no sound, no notes" : "LISIERE IS EMPTY: a sound comes to track %d", track + 1);
			cv.setLine(1, b);
			cv.setLine(2, "1 ATELIER: GEN   2 SEND   3 back here: play the pads   (Browse)");
		}
		core::liveLearnLine(liveSet, cv);
		if (devPage > 0) {
			core::drawTabs(cv, kTabs, devPage, ButtonColor::Amber, ButtonColor::Yellow);
			core::tabsLine(cv, kTabs, devPage);
		}
		else {
			char names[push::kRowButtons][12];
			const char* row[push::kRowButtons];
			for (int i = 0; i < kTracks; i++) {
				const bool full = m->slot(i).full, off = m->muted(i), so = (m->play.solo >> i) & 1u;
				const bool wait = ((m->muteWait | m->play.soloWait) >> i) & 1u;
				std::snprintf(names[i], sizeof(names[i]), i == track ? "[%d%.5s]" : "%d %.6s", i + 1, full ? m->slot(i).name : "empty");
				std::snprintf(names[kTracks + i], sizeof(names[0]), "%s %d", off ? "MUTED" : so ? "SOLO" : m->play.solo ? "shut" : soloHeld ? "solo" : "mute", i + 1);
				cv.setLower(i, i == track ? ButtonColor::Green : full ? ButtonColor::Amber : ButtonColor::Off, i == track ? Led::Full : full ? Led::Dim : Led::Off);
				cv.setLower(kTracks + i, off ? ButtonColor::Red : so ? ButtonColor::Green : ButtonColor::Yellow, wait ? Led::Blink : off || so ? Led::Full : m->play.solo ? Led::Off : Led::Dim);
			}
			for (int i = 0; i < push::kRowButtons; i++)
				row[i] = names[i];
			core::rowLine(cv, row);
		}
		for (int n = 0, i; n < push::kSceneButtons && (i = session::buttonPattern(n)) >= 0; n++)
			cv.setScene(n, i == m->cur || i == m->queued ? ButtonColor::Green : m->sceneUsed(i) ? ButtonColor::Amber : ButtonColor::Off,
			            i == m->queued ? Led::Blink : i == m->cur ? Led::Full : m->sceneUsed(i) ? Led::Dim : Led::Off);
		renderPads(cv, c);
		if (cvPage())
			mod.drawPads(cv, cvOutPage(), kHueOf[track]);
		cv.setButton(push::Button::Solo, soloHeld || m->play.solo ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Mute, muteHeld || m->now().mutes ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Accent, m->play.fill || m->play.rackFill ? Led::Full : Led::Dim);
		cv.setButton(push::Button::In, Led::Dim);
		cv.setButton(push::Button::Out, Led::Dim);
		cv.setButton(push::Button::Note, zones && !clip ? Led::Full : Led::Dim);
		machine::drawHeld(cv, push::Button::Delete, deleteHeld);
		machine::drawHeld(cv, push::Button::Duplicate, dupHeld);
		cv.setButton(push::Button::New, Led::Full);
		cv.setButton(push::Button::Undo, m->undoN > 0 ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Double, 2 * seq().now().len <= atelier::kSeqSteps ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Record, !rec ? Led::Dim : running ? Led::Blink : Led::Full);
		cv.setButton(push::Button::Clip, clip ? Led::Full : Led::Dim);
		cv.setButton(push::Button::OctaveUp, octave[track] < 3 ? Led::Full : Led::Dim);
		cv.setButton(push::Button::OctaveDown, octave[track] > -3 ? Led::Full : Led::Dim);
		if (clip && stepPages() > 1)
			core::pageArrows(cv, stepPage, stepPages());
		else
			core::pageArrows(cv, track, kTracks);
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shift) { legend(l, shift); });
	}
	/// Key `k` of track `t` sounds: under a finger, kept by HOLD, struck by the arpeggiator or the sequence.
	bool keyLit(int t, int k) const {
		bool lit = false;
		auto of = [&](const Hand& h) {
			if (h.key >= 0 && h.track == t)
				for (int x : h.note)
					lit = lit || x == k;
		};
		for (const Hand& h : hand)
			of(h);
		for (const Hand& h : cv[t])
			of(h);
		for (const Linked& n : linked)
			of(n.h);
		const Latched& l = latched[t];
		for (int i = 0; i < l.n && live(l.deck, l.gen, t); i++)
			lit = lit || l.key[i] == k;
		const arp::Arp& a = m->play.arp[t];
		for (int i = 0; i < a.outs; i++)
			lit = lit || a.out[i] == k;
		if (running && !a.on)
			for (const auto& p : m->seq[t].playing)
				lit = lit || p.key == k;
		return lit;
	}
	void renderPads(core::Canvas& cv, const Context& c) const {
		const atelier::Pattern& pt = seq().now();
		for (int row = 0; row < push::kPadRows; row++) {
			const int t = padTrack(row);
			const PushColor hue = kHueOf[t];
			for (int col = 0; col < push::kPadCols; col++) {
				if (clip && row >= kKeyRows) {
					const int st = core::stepAt(row, col, stepPage);
					core::StepLook look;
					look.inLength = st >= 0 && st < pt.len;
					if (st >= 0 && st < atelier::kSeqSteps) {
						const atelier::SeqStep& s = pt.s[st];
						look.note = s.on() || s.tie;
						look.legato = s.tie || (st > 0 && pt.s[st - 1].slide && s.on());
						look.vel = s.vel;
						look.unsure = s.prob < 100 || s.cond;
						look.locked = s.locks.count() > 0;
						look.playhead = st == seq().readStep() || st == heldStep || st == dupStep;
						look.beat = seq().rate == 1 ? core::metergen::stepIsBeat(st, pt.len) : st % 4 == 0;
					}
					const push::PadState ps = core::stepColor(look, hue);
					cv.setPad(row, col, ps.color, ps.anim, ps.color2);
					continue;
				}
				const int degree = theory::floorMod(zones && !clip ? col : col + kRowDegrees * row, c.scale->size), k = padKey(c, row, col);
				if (!m->slot(t).full && !clip) {  // an empty track: only its tonics, dark
					cv.setPad(row, col, degree == 0 ? push::dim(hue) : PushColor::Off);
					continue;
				}
				const bool lit = keyLit(t, k);
				bool inStep = false;
				if (clip && heldStep >= 0)
					for (int8_t n : pt.s[heldStep].note)
						inStep = inStep || n == k;
				cv.setPad(row, col, lit ? PushColor::White : inStep ? PushColor::Green : degree == 0 ? hue
				                    : theory::isThirdOrFifth(*c.scale, degree) ? push::dim(hue) : PushColor::DarkGrey);
			}
		}
	}

	// --- the panel's editor (facades/Editor.hpp): the settings of a track, as the Push's pages --------------
	/// UI thread: its table; `slot`, `fx`: the effect slot chosen, the effect of it on each track.
	static void editorBuild(core::EditorTable& t, int osc, int lfo, int slot, const int* fx) {
		t.build(kTabs, kTracks, [&](int page, int e, int el, core::EditCell& c) {
			const int tab = kTabs.tabOf(page), sub = kTabs.subOf(page), at = el * kRefs;
			const char pre[2] = {static_cast<char>('1' + el), 0};
			char key[24];
			auto own = [&](const char* k, const char* name, int ref, float lo, float hi, float def, bool stepped, bool turned = false) {
				std::snprintf(key, sizeof(key), "T%d_%s%d", el + 1, k, e);
				c.t.set(key, pre, name, at + ref, lo, hi, stepped);
				c.def = def;
				c.turned = turned;
				return true;
			};
			if (tab == core::TAB_MACHINE) {
				if (sub == kSubPlay) {
					c.t.set(lisiere::kPlayKeys[e], "", lisiere::kPlayNames[e], R_PLAY + e, lisiere::kPlayLo[e], lisiere::kPlayHi[e], e == lisiere::PK_OCTAVE);
					c.def = 0.f;
					return true;
				}
				const bool pan = e >= kTracks;
				const int k = e % kTracks;
				char name[12];
				if (sub == kSubDuck) {  // (corrlis)
					std::snprintf(key, sizeof(key), "T%d_%s", k + 1, pan ? "DUCKREL" : "DUCK");
					std::snprintf(name, sizeof(name), "%s %d", pan ? "Release" : "Duck", k + 1);
					c.t.set(key, "", name, k * kRefs + (pan ? R_DUCKREL : R_DUCK), 0.f, 1.f, false);
					c.def = pan ? core::kDuckUnderRelease : 0.f;
					return true;
				}
				std::snprintf(key, sizeof(key), "T%d_%s", k + 1, pan ? "PAN" : "VOL");
				std::snprintf(name, sizeof(name), "%s %d", pan ? "Pan" : "Vol", k + 1);
				c.t.set(key, "", name, k * kRefs + (pan ? R_PAN : R_VOL), pan ? -1.f : 0.f, pan ? 1.f : lisiere::kVolMax, false);
				c.def = pan ? 0.f : 1.f;
				return true;
			}
			if (tab == core::TAB_PAS && sub == kSubArp) {
				static constexpr float hi[8] = {1.f, arp::ARP_MODES - 1, arp::kRates - 1, 1.f, 3.f, 1.f, arp::kPatShapes, lisiere::kChords - 1};
				return own("ARP", e == 7 ? "Chord" : arp::kArpPageLabels[e], R_ARP + e, e == 3 ? 0.05f : e == 4 ? 1.f : 0.f, hi[e], e == 2 ? 3.f : e == 3 ? 0.5f : e == 4 ? 1.f : 0.f, e != 3);
			}
			if (tab == core::TAB_PAS) {
				static constexpr float lo[8] = {1.f, 0.f, -24.f, 0.f, 0.f, 0.f, 0.05f, 0.f};
				static constexpr float hi[8] = {atelier::kSeqSteps, atelier::kRates - 1, 24.f, T_COUNT - 1, atelier::kStyles - 1, atelier::kFamilies - 1, 1.f, 0.f};
				static constexpr float def[8] = {16.f, 1.f, 0.f, 0.f, 0.f, onde::R_LEAD, 0.3f, 0.f};
				if (e == 7) {  // (souris) on the panel only
					c.help = "Which track plays the notes another machine sends (CHANT, LINKS): the track shown, or always the same";
					return own("SEQ", "Notes in", R_RECV, 0.f, kTracks, 0.f, true);
				}
				return e < 7 && own("SEQ", kPasNames[e], R_PAS + e, lo[e], hi[e], def[e], e != 6, e == 0 || e == 2);
			}
			const core::InsertSpec& sp = core::insertSpec(fx[el]);
			if (tab == core::TAB_FX && !(sub == 0 && e == 3)) {
				if (sub == 0 && e == 0)
					return own("FXSLOT", "Slot", R_FXSLOT, 1.f, onde::kFxSlots, 1.f, true);
				if (sub == 0 && e == 1)
					return own("FXFAM", "Effect", R_FXFAM, 0.f, core::IFX_COUNT - 1, 0.f, true);
				if (sub == 0 && e == 2)
					return own("FXMIX", "Mix", R_FXMIX, 0.f, 1.f, 0.5f, false);
				const int k = sub == 0 ? e - 4 : e;
				if (k >= sp.count)
					return false;
				const core::InsertParam& q = sp.p[k];
				return own(sub == 0 ? "FXA" : "FXB", q.name, R_FXSET + k, 0.f, q.steps > 1 ? static_cast<float>(q.steps - 1) : 1.f, q.def, q.steps > 0);
			}
			const int p = pageId(page, e, osc, lfo);
			if (p == -2)
				return own("ECO", "ECO", R_ECO, 0.f, 1.f, 0.f, true);
			if (p == -3)
				return own("SENDTO", "SEND to", R_SENDTO, 0.f, 1.f, 0.f, true);
			if (p < 0 || p >= onde::P_COUNT)
				return false;
			const onde::ParamDef& d = onde::params()[p];
			std::snprintf(key, sizeof(key), "T%d_P%d", el + 1, p);
			c.t.set(key, pre, tab == core::TAB_SOURCE && sub == 0 ? kSourceNames[e] : d.name, at + p, d.lo, d.hi, d.stepped);
			c.def = d.def;
			return true;
		});
		for (int el = 0; el < kTracks; el++) {
			const char name[2] = {static_cast<char>('1' + el), 0};
			t.setElement(el, name);
			int at = 0;
			for (int p : kFoldCells) {  // (29/12)
				if (t.count >= core::kEditCellsMax)
					break;
				const onde::ParamDef& d = onde::params()[p];
				core::EditCell c;
				char key[24];
				std::snprintf(key, sizeof(key), "T%d_P%d", el + 1, p);
				c.t.set(key, name, d.name, el * kRefs + p, d.lo, d.hi, d.stepped);
				c.t.page = c.page = static_cast<int16_t>(kTabs.page(core::TAB_FILTRE, 2));
				c.t.tab = core::TAB_FILTRE;
				c.enc = static_cast<int8_t>(at++ % core::kEditCols);
				c.element = static_cast<int8_t>(el);
				c.def = d.def;
				if (d.stepped)
					c.kind = c.positions() <= 3 ? core::EK_SWITCH : core::EK_LIST;
				t.c[t.count++] = c;
			}
			t.addView(core::EV_FILTER, kTabs.page(core::TAB_FILTRE, 0), el, "FILTER 1", el * kRefs + onde::filtP(0, onde::FP_CUTOFF), el * kRefs + onde::filtP(0, onde::FP_RESO));
			t.addView(core::EV_ADSR, kTabs.page(core::TAB_AMPLI, 0), el, "ENV 1", el * kRefs + onde::envP(0, 0), el * kRefs + onde::envP(0, 1), el * kRefs + onde::envP(0, 2),
			          el * kRefs + onde::envP(0, 3));
			t.addView(core::EV_ADSR, kTabs.page(core::TAB_AMPLI, 1), el, "ENV 2", el * kRefs + onde::envP(1, 0), el * kRefs + onde::envP(1, 1), el * kRefs + onde::envP(1, 2),
			          el * kRefs + onde::envP(1, 3));  // (lot 7)
		}
		char b[24];
		for (int u = 0; u < 2; u++) {
			std::snprintf(b, sizeof(b), "OSC %d%s", osc + 1, u ? " UNISON" : "");
			t.setPage(kTabs.page(core::TAB_SOURCE, 1 + u), core::EP_CELLS, b);
		}
		std::snprintf(b, sizeof(b), "VLFO %d-%d", 2 * lfo + 1, 2 * lfo + 2);
		t.setPage(kTabs.page(core::TAB_MOD, kSubVlfo), core::EP_CELLS, b);
		std::snprintf(b, sizeof(b), "FX %d", slot + 1);
		t.setPage(kTabs.page(core::TAB_FX, 0), core::EP_CELLS, b);
		std::snprintf(b, sizeof(b), "FX %d SETTINGS", slot + 1);
		t.setPage(kTabs.page(core::TAB_FX, 1), core::EP_CELLS, b);
		t.setPage(kTabs.page(core::TAB_MOD, kSubCvIn), core::EP_CVIN, "CV IN");
		t.setPage(kTabs.page(core::TAB_MOD, kSubCvOut), core::EP_CVOUT, "CV OUT");
		t.setPage(kTabs.page(core::TAB_MACHINE, 0), core::EP_CELLS, "PLAY  4 tracks");
	}
	/// The value of a cell as the panel writes it (UI thread).
	void editorText(int ref, float v, char* out, size_t n) const {
		const int p = ref % kRefs, i = static_cast<int>(std::lround(v)), t = ref / kRefs;
		if (ref >= R_PLAY || p >= R_VOL || p < onde::P_COUNT)
			textAt(ref, v, out, n);
		else if (p == R_FXSLOT)
			std::snprintf(out, n, "%d/%d", i, onde::kFxSlots);
		else if (p == R_FXFAM)
			std::snprintf(out, n, "%s", i <= 0 || i >= core::IFX_COUNT ? "none" : core::kInsertSpecs[core::insertWalk().order[i]].name);
		else if (p >= R_FXSET && p < R_FXSET + 8) {
			core::InsertState s = m->slot(t).s.fx.slot[fxSlot];
			s.edit = 0;
			char name[24];
			s.p[s.fx][p - R_FXSET] = v;
			core::insertColumn(s, 1, p - R_FXSET, name, sizeof(name), out, n);
		}
		else if (p == R_PAS + 1)
			std::snprintf(out, n, "%s", atelier::kRateNames[std::max(0, std::min(atelier::kRates - 1, i))]);
		else if (p == R_PAS + 3)
			std::snprintf(out, n, "%s", kTargetNames[std::max(0, std::min(T_COUNT - 1, i))]);
		else if (p == R_PAS + 4)
			std::snprintf(out, n, "%s", atelier::kStyleNames[std::max(0, std::min(atelier::kStyles - 1, i))]);
		else if (p == R_PAS + 5)
			std::snprintf(out, n, "%s", atelier::kFamilyNames[std::max(0, std::min(atelier::kFamilies - 1, i))]);
		else if (p == R_FXMIX || p == R_PAS + 6 || p == R_ARP + 3)
			std::snprintf(out, n, "%d %%", static_cast<int>(std::lround(v * 100.f)));
		else if (p == R_PAS + 2)
			std::snprintf(out, n, "%+d st", i);
		else if (p == R_RECV && i <= 0)
			std::snprintf(out, n, "SHOWN");
		else if (p == R_RECV)
			std::snprintf(out, n, "TRACK %d", std::min(kTracks, i));
		else if (p == R_ARP + 1)
			std::snprintf(out, n, "%s", arp::kArpModeNames[std::max(0, std::min(arp::ARP_MODES - 1, i))]);
		else if (p == R_ARP + 2)
			std::snprintf(out, n, "%s", arp::kRateNames[std::max(0, std::min(arp::kRates - 1, i))]);
		else if (p == R_ARP + 6)
			std::snprintf(out, n, "%s", i <= 0 ? "off" : i >= arp::kPatShapes ? "dice" : arp::kPatShapeText[i]);
		else if (p == R_ARP + 7)
			std::snprintf(out, n, "%s", lisiere::kChordNames[std::max(0, std::min(lisiere::kChords - 1, i))]);
		else if (p == R_SENDTO)
			std::snprintf(out, n, "%s", kSendToNames[i > 0]);
		else if (p == R_ECO || p == R_ARP || p == R_ARP + 5)
			std::snprintf(out, n, "%s", i > 0 ? "ON" : "off");
		else
			std::snprintf(out, n, "%d", i);
	}
	/// (corrmod) The entry of the table under encoder `enc` now, -1 = none.
	int modRef(int enc) const {
		if (enc < 0 || enc >= push::kEncoders || cvPage() || heldScene >= 0 || (clip && heldStep >= 0))
			return -1;
		if (devPage == 0) {
			const core::ModTarget* t = liveSet.targetOf(modTable(), enc);
			return t ? t->ref : track * kRefs + kOwn[enc];
		}
		if (tab() == core::TAB_MACHINE)
			return sub() == kSubPlay ? (enc < lisiere::PK_COUNT ? R_PLAY + enc : -1) : sub() != kSubMix ? -1 : (enc % kTracks) * kRefs + (enc < kTracks ? R_VOL : R_PAN);  // (fus2412) DUCK: no target
		if (tab() == core::TAB_FX)
			return sub() == 0 && enc == 3 ? track * kRefs + static_cast<int>(onde::P_FXMIX) : -1;
		if (tab() == core::TAB_PAS)
			return -1;
		const int p = idAt(devPage, enc);
		return p >= 0 ? track * kRefs + p : -1;
	}
	bool refGet(int ref, float& v) const {
		const int t = ref / kRefs, p = ref % kRefs;
		if (ref < 0 || (ref < R_PLAY && (t >= kTracks || (p < onde::P_COUNT && !m->slot(t).full))))
			return false;
		v = refKept(ref);
		return true;
	}
	/// A rack macro, the XL, a lane: the setting itself, no entry of Undo.
	void refSet(int ref, float v) {
		float was = 0.f;
		if (!std::isfinite(v) || !refGet(ref, was) || was == v)
			return;
		const int t = ref / kRefs, p = ref % kRefs;
		if (ref >= R_PLAY) {
			if (ref - R_PLAY < lisiere::PK_COUNT)
				m->play.v[ref - R_PLAY] = v;
		}
		else if (p == R_VOL)
			m->now().vol[t] = onde::clampf(v, 0.f, lisiere::kVolMax);
		else if (p == R_PAN)
			m->now().pan[t] = onde::clampf(v, -1.f, 1.f);
		else if (p < onde::P_COUNT)
			m->edit(t, p, onde::clampf(onde::params()[p].stepped ? std::round(v) : v, onde::params()[p].lo, onde::params()[p].hi));
	}
	void editorSet(int ref, float v) {
		if (!std::isfinite(v))
			return;
		if (ref >= R_PLAY) {
			setPlay(std::min(ref - R_PLAY, lisiere::PK_COUNT - 1), v);
			return;
		}
		const int t = ref / kRefs, p = ref % kRefs, i = static_cast<int>(std::lround(v));
		if (ref < 0 || t >= kTracks)
			return;
		const int was = track;
		if (p < onde::P_COUNT || (p >= R_VOL && p <= R_DUCKREL)) {
			if (p < onde::P_COUNT && !m->slot(t).full) {
				sayEmpty(t);
				return;
			}
			char what[20];
			std::snprintf(what, sizeof(what), "T%d %.8s", t + 1, nameOf(p));
			if (firstOfRun(editGesture >= 0 ? 500000 : t * 10000 + p))  // a drag of the mouse: one entry, whatever it moves
				keepTurn(what);
			if (p == R_VOL)
				m->now().vol[t] = onde::clampf(v, 0.f, lisiere::kVolMax);
			else if (p == R_PAN)
				m->now().pan[t] = onde::clampf(v, -1.f, 1.f);
			else if (p == R_DUCK)
				m->now().duck[t] = onde::clampf(v, 0.f, 1.f);
			else if (p == R_DUCKREL)
				m->now().duckRel[t] = onde::clampf(v, 0.f, 1.f);
			else {
				const float x = onde::clampf(onde::params()[p].stepped ? std::round(v) : v, onde::params()[p].lo, onde::params()[p].hi);
				const int up = x != onde::params()[p].def ? onde::foldToWake(m->slot(t).s.v, p) : -1;  // (29/12) a type chosen on a fold at 0: it opens
				m->edit(t, p, x);
				if (up >= 0)
					m->edit(t, up, onde::kFoldWoken);
			}
			return;
		}
		if (track != t)
			selectTrack(t);
		(void) was;
		if (p == R_FXSLOT)
			fxSlot = std::max(0, std::min(onde::kFxSlots - 1, i - 1));
		else if (p == R_FXFAM || p == R_FXMIX || (p >= R_FXSET && p < R_FXSET + 8)) {
			if (!m->slot(t).full) {
				sayEmpty(t);
				return;
			}
			core::InsertState s = m->slot(t).s.fx.slot[fxSlot];
			if (p == R_FXFAM) {
				const int f = core::insertWalk().order[std::max(0, std::min(core::IFX_COUNT - 1, i))];
				if (f == s.fx)
					return;
				if (s.fx == core::IFX_NONE && s.mix > 0.999f)
					s.mix = 0.5f;
				s.fx = static_cast<uint8_t>(f);
				s.pos = core::INS_POST;
			}
			else if (p == R_FXMIX)
				s.mix = onde::clampf(v, 0.f, 1.f);
			else
				s.p[s.fx][p - R_FXSET] = v;
			keepRun(2000 + 10 * fxSlot + p - R_FXSLOT, "an effect");
			m->slot(t).s.fx.slot[fxSlot] = s;
			m->fxChanged(t);
		}
		else if (p == R_ECO)
			setEcoSay(i > 0);
		else if (p == R_SENDTO)
			sendTo = i > 0;
		else if (p == R_PAS + 3)
			target = std::max(0, std::min(T_COUNT - 1, i));
		else if (p == R_PAS + 4)
			style = std::max(0, std::min(atelier::kStyles - 1, i));
		else if (p == R_PAS + 6)
			mutAmt = onde::clampf(v, 0.05f, 1.f);
		else if (p == R_RECV) {
			const int to = std::max(0, std::min(kTracks, i));
			if (to == m->play.recv)
				return;
			keepRun(3000 + p - R_PAS, Lisiere::kRecvWhat);
			m->play.recv = static_cast<uint8_t>(to);
		}
		else if (p >= R_PAS && p < R_PAS + 6) {
			keepRun(3000 + p - R_PAS, kPasNames[p - R_PAS]);  // the family of an empty track: what GEN makes there
			if (p == R_PAS)
				handLen[track][m->cur] = static_cast<uint8_t>(seq().now().len = std::max(1, std::min(atelier::kSeqSteps, i)));
			else if (p == R_PAS + 1)
				m->now().rate[t] = static_cast<uint8_t>(std::max(0, std::min(atelier::kRates - 1, i)));
			else if (p == R_PAS + 2)
				m->now().transpose[t] = static_cast<int8_t>(std::max(-24, std::min(24, i)));
			else
				m->slot(t).family = static_cast<uint8_t>(std::max(0, std::min(atelier::kFamilies - 1, i)));
			m->rates();
		}
		else if (p >= R_ARP && p < R_ARP + 8) {
			arp::Arp& a = m->play.arp[t];
			keepRun(3100 + p - R_ARP, "ARP");
			switch (p - R_ARP) {
				case 0: setArp(t, i > 0); break;
				case 1: a.mode = std::max(0, std::min(arp::ARP_MODES - 1, i)); break;
				case 2: a.rate = std::max(0, std::min(arp::kRates - 1, i)); break;
				case 3: a.gate = onde::clampf(v, 0.05f, 1.f); break;
				case 4: a.octaves = std::max(1, std::min(3, i)); break;
				case 5: setHold(t, i > 0); break;
				case 6: a.pat = i >= arp::kPatShapes ? arp::patDraw(nextSeed()) : arp::patFromText(arp::kPatShapeText[std::max(0, i)]); break;
				default: m->play.chord[t] = static_cast<uint8_t>(std::max(0, std::min(lisiere::kChords - 1, i))); break;
			}
		}
	}
	/// A step clicked on the panel: written with the last key of its track, or erased.
	void stepClick(int t, int st) {
		if (t < 0 || t >= kTracks || st < 0 || st >= m->seq[t].now().len)
			return;
		keep("a step");
		atelier::SeqStep& s = m->seq[t].now().s[st];
		if (s.on() || s.tie)
			s.clear();
		else {
			s.clear();
			s.note[0] = static_cast<int8_t>(pen[t]);
			s.vel = 100;
			m->now().used = 1;
		}
	}
#ifdef PUSHRACK_APP
	// --- (app) the steps of its page (core/AppSteps.hpp), as ATELIER's: a line a track; then the names of the
	// four sounds, to look at: a letter a step ("v"), sixteen a track --------------------------------------------
	enum AppWord { AW_ON, AW_TIE, AW_NOTE, AW_NOTE4 = AW_NOTE + atelier::kStepNotes - 1, AW_VEL, AW_PROB, AW_GATE, AW_SLIDE, AW_COND, AW_LOCKS, AW_COUNT };
	static_assert(atelier::kStepNotes == 4 && atelier::kSeqSteps <= 128 && kTracks == 4, "a word a note, a line a track");
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"t", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"v", 1.f}, {"p", 1.f}, {"g", 0.25f},
	    {"sl", 1.f}, {"c", 1.f}, {"lk", 1.f}};
	static constexpr const char* kAppLines[kTracks + 1] = {"T0", "T1", "T2", "T3", "PNAMES"};
	static constexpr int kAppKey = 128;          // EditorLink::lockStep from the page: the track + 1, the step
	int appLow[kTracks] = {48, 48, 48, 48};      // the note of a step whose semitones are 0: the root under the keys, two octaves down for a bass
	atelier::Pattern appWas[kTracks];            // the patterns before the gesture appWasOf
	int appWasOf = -1;
	/// The entry of Undo of a gesture of the page.
	void appKeep(int gesture, const char* what) {
		if (appWasOf == gesture)
			return;
		keep(what);
		appWasOf = gesture;
		for (int t = 0; t < kTracks; t++)
			appWas[t] = m->seq[t].now();
	}
	/// A track silent, alone: with what waits for its bar (muteWait, soloWait).
	bool appMute(int t) const { return m->muted(t) != (((m->muteWait >> t) & 1) != 0); }
	bool appSolo(int t) const { return (((m->play.solo ^ m->play.soloWait) >> t) & 1) != 0; }
	/// One word of one step, asked by the page: one entry of Undo a gesture.
	void appStep(const core::EditAsk& e) {
		const int t = e.element, i = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (t < 0 || t >= kTracks || i < 0 || i >= atelier::kSeqSteps)
			return;
		if (e.a == appcore::kLineMute || e.a == appcore::kLineSolo) {  // on the bar, as the Push's
			if (e.a == appcore::kLineMute && appMute(t) != (v != 0))
				muteTake(t, false);
			else if (e.a == appcore::kLineSolo && appSolo(t) != (v != 0))
				soloTake(t, false);
			return;
		}
		appKeep(e.gesture, "steps");
		const auto lim = [](int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); };
		atelier::Pattern& pt = m->seq[t].now();
		atelier::SeqStep& s = pt.s[i];
		if (e.a >= AW_NOTE && e.a <= AW_NOTE4) {  // semitones over the root; the list ends with kNoWord
			s.note[e.a - AW_NOTE] = static_cast<int8_t>(v == appcore::kNoWord ? -1 : lim(appLow[t] + v, 0, 127));
			if (e.a == AW_NOTE && s.on())
				s.tie = 0, pen[t] = s.note[0];
			return;
		}
		switch (e.a) {
			case appcore::kStepClear: s.clear(); break;
			case appcore::kStepCopy:
				if (v >= 0 && v / 128 < kTracks && v % 128 < atelier::kSeqSteps)
					s = appWas[v / 128].s[v % 128], m->now().used = 1;
				break;
			case appcore::kStepEnd:
				handLen[t][m->cur] = static_cast<uint8_t>(pt.len = i + 1);
				m->rates();
				break;
			case AW_ON:
				if (v)
					s.tie = 0, m->now().used = 1;
				if (v && !s.on())
					s.note[0] = static_cast<int8_t>(lim(appLow[t], 0, 127));
				else if (!v && !s.tie)
					for (int8_t& n : s.note)
						n = -1;
				break;
			case AW_TIE:
				if (v && !s.tie)
					s.clear();
				s.tie = v != 0;
				break;
			case AW_VEL: s.vel = static_cast<uint8_t>(lim(v, 1, 127)); break;
			case AW_PROB: s.prob = static_cast<uint8_t>(lim(v, 0, 100)); break;
			case AW_GATE: s.gate = static_cast<uint8_t>(lim(v, 1, 16)); break;
			case AW_SLIDE: s.slide = v != 0; break;
			case AW_COND: s.cond = static_cast<uint8_t>(lim(v, 0, core::kTrigConds - 1)); break;  // its page lists core::TrigCond
			default: break;
		}
	}
	/// A setting of the track's sound on one step (EA_LOCK), or as on the others again: the Push's lockTurn.
	void appLock(const core::EditAsk& e) {
		const int t = e.b / kAppKey - 1, i = e.b % kAppKey, p = e.a - t * kRefs;
		if (e.b < kAppKey || t >= kTracks || i >= atelier::kSeqSteps)
			return;
		if (p < 0 || p >= onde::P_COUNT || !m->slot(t).full) {
			guide.say("No lock here: the sound's settings only");
			return;
		}
		auto to = m->seq[t].now().s[i].locks;
		if (e.op == core::EA_UNLOCK)
			to.remove(p);
		else if (!to.set(p, core::stepStore(onde::lockNorm(p, m->slot(t).s.v[p]), onde::lockNorm(p, std::isfinite(e.v) ? e.v : onde::params()[p].def), onde::params()[p].stepped))) {
			guide.say("LOCKS: eight on this step already");
			return;
		}
		appKeep(e.gesture, "a lock");
		m->seq[t].now().s[i].locks = to;
	}
	/// With the editor's values: the locks of the step the page has open, its steps while it is up. `root`: of the rack's key.
	void publishSteps(int root) {
		const int key = editor.lockPass(0, -1), ot = key / kAppKey - 1, oi = key % kAppKey;
		const bool open = key >= kAppKey && ot < kTracks && oi < atelier::kSeqSteps;
		int used = 0;
		if (open) {
			const auto& l = m->seq[ot].now().s[oi].locks;
			for (int k = 0; k < l.kMax; k++)
				if (l.id[k] >= 0 && l.id[k] < onde::P_COUNT)
					editor.showLock(used++, ot * kRefs + l.id[k], onde::lockReal(l.id[k], core::stepPlay(onde::lockNorm(l.id[k], m->slot(ot).s.v[l.id[k]]), l.value[k])), l.value[k]);
		}
		editor.showLocksEnd(open ? key : -1, used);
		appcore::StepsBoard& b = editor.steps;
		if (!b.asked())
			return;
		for (int t = 0; t < kTracks; t++) {
			const lisiere::Slot& sl = m->slot(t);
			appLow[t] = (sl.full && sl.family == onde::R_BASS ? 24 : 48) + (root % 12 + 12) % 12;
			const atelier::Pattern& pt = m->seq[t].now();
			for (int i = 0; i < atelier::kSeqSteps; i++) {
				const atelier::SeqStep& s = pt.s[i];
				const auto put = [&](int w, int v) { b.put(t, i, w, v); };
				const bool on = s.on() && !s.tie;
				int8_t n[atelier::kStepNotes];
				int c = 0;
				for (int8_t k : s.note)
					if (on && k >= 0)
						n[c++] = k;
				std::sort(n, n + c);
				put(AW_ON, on), put(AW_TIE, s.tie != 0);
				for (int k = 0; k < atelier::kStepNotes; k++)
					put(AW_NOTE + k, k < c ? n[k] - appLow[t] : appcore::kNoWord);
				put(AW_VEL, s.vel), put(AW_PROB, s.prob), put(AW_GATE, s.gate), put(AW_SLIDE, s.slide != 0), put(AW_COND, s.cond), put(AW_LOCKS, s.locks.count());
			}
			b.lineIs(t, pt.len, m->seq[t].readStep(), appLow[t]);
			b.lineSays(t, sl.full ? sl.name : "", appMute(t), appSolo(t));
			for (int i = 0, end = !sl.full; i < 16; i++) {
				end |= !sl.name[i];
				b.put(kTracks, t * 16 + i, AW_VEL, end ? 0 : static_cast<uint8_t>(sl.name[i]));
			}
		}
		for (int i = 0; i < 64; i++)
			for (int k = 0; k < atelier::kStepNotes; k++)
				b.put(kTracks, i, AW_NOTE + k, appcore::kNoWord);
		b.lineIs(kTracks, 64, -1, -1);
		b.penIs(&pen[track], 1);
		b.shown();
	}
#endif
	void editorAsk(const core::EditAsk& e) {
		switch (e.op) {
#ifdef PUSHRACK_APP
			case core::EA_STEP: appStep(e); break;
			case core::EA_LOCK:
			case core::EA_UNLOCK: appLock(e); break;
#endif
			case core::EA_SET:
				if (e.gesture != editGesture)
					runLeft = 0.f;  // another gesture of the mouse: another entry of Undo
				editGesture = e.gesture;
				editorSet(e.a, e.v);
				break;
			case core::EA_END:
				editGesture = -1;
				runLeft = 0.f;
				break;
			case core::EA_MODAMT:
				if (e.a >= 0 && e.a < core::kModIns)
					mod.a.amount[e.a] = onde::clampf(e.v, -1.f, 1.f);
				break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_ACTION: panelAction(e.a, e.b); break;
			case core::EA_SCENE: panelScene(e.a, e.b, e.element); break;
			default: break;
		}
	}
	/// The clicks of the façade besides the editor: EA_ACTION from PA_TRACK on, `b` what it says.
	static constexpr int PA_TRACK = 40, PA_STEP = 41, PA_MUTE = 42, PA_SOLO = 43;
	/// (souris) The velocity, the probability of a step dragged (facades/StepDrag.hpp): the same drag going on (bit 20),
	/// the track (16-19), the step (8-15), the value.
	static constexpr int PA_VEL = 44, PA_PROB = 45;
	static constexpr int PA_STEPCOPY = 46;  // (28/12) the step `b` >> 16 (track * 256 + step) copied onto the step `b` & 0xFFFF
#ifdef PUSHRACK_APP
	static constexpr int PA_AFTER = 47;  // (app) what follows a scene, from its page: afterArg
	static int afterArg(int s, int next, int times, bool any) { return (s & 31) | (next + 1) << 5 | times << 11 | (any ? 1 << 20 : 0); }
	void afterScene(int b) {
		const int s = b & 31, next = (b >> 5 & 63) - 1, times = b >> 11 & 511;
		keep("the chain");
		m->play.chain.set(s, next == s ? -1 : next, times, core::kChainBarsMax);
		m->play.chain.link[s].any = m->play.chain.chained(s) && (b >> 20 & 1);
		chainSay(s);
	}
#endif
	static int stepArg(int t, int st, int v, bool goesOn) { return (goesOn ? 1 << 20 : 0) | t << 16 | st << 8 | v; }
	void stepSet(int b, bool prob) {
		const int t = (b >> 16) & 15, st = (b >> 8) & 0xFF, v = b & 0xFF;
		if (t >= kTracks || st >= m->seq[t].now().len)
			return;
		atelier::SeqStep& s = m->seq[t].now().s[st];
		if (!s.on())
			return;
		if (!((b >> 20) & 1))
			keep(prob ? "probability of a step" : "velocity of a step");
		if (prob)
			s.prob = static_cast<uint8_t>(std::min(100, v));
		else
			s.vel = static_cast<uint8_t>(std::max(1, std::min(127, v)));
	}
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): what follows the scene that plays.
	enum MoreSet { MS_NEXT, MS_TIMES };
	void appMore(appcore::MoreList& o) const {
		o.add("CHAIN_NEXT", "Next Scene", 0.f, static_cast<float>(kScenes), 0.f, true, [this] { return static_cast<float>(m->play.chain.next(m->cur) + 1); }, o.sets(MS_NEXT))
			.words = [](float v) { const int i = static_cast<int>(std::lround(v)); return i > 0 ? std::to_string(i) : std::string("none"); };
		o.add("CHAIN_TIMES", "After", 1.f, static_cast<float>(core::kChainBarsMax), 1.f, true, [this] { return static_cast<float>(m->play.chain.times(m->cur)); }, o.sets(MS_TIMES))
			.words = [](float v) { return "x" + std::to_string(static_cast<int>(std::lround(v))); };
	}
	void appMoreSet(int k, float v) {
		if (k != MS_NEXT && k != MS_TIMES)
			return;
		const int s = m->cur, n = static_cast<int>(std::lround(v));
		keepRun(3200 + 10 * s + k, "the chain");
		m->play.chain.set(s, k == MS_TIMES ? m->play.chain.next(s) : n - 1 == s ? -1 : n - 1, k == MS_TIMES ? n : m->play.chain.times(s), core::kChainBarsMax);
		chainSay(s);
	}
#endif
	void panelAction(int a, int b) {
#ifdef PUSHRACK_APP
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(b));
		if (a == PA_AFTER)
			return afterScene(b);
#endif
		const uint8_t mask = static_cast<uint8_t>(1u << track);
		switch (a) {
			case PA_GEN: panelMake = 1; break;
			case PA_MUTATE: panelMake = 2; break;
			case PA_RETURN: {
				const int t = track;
				giveBack(t);
				break;
			}
			case PA_INIT: initTrack(track); break;
			case PA_BACK: toAnchor(mask); break;
			case PA_TRACK: selectTrack(b); break;
			case PA_STEP: stepClick(b >> 8, b & 0xFF); break;
			case PA_VEL:
			case PA_PROB: stepSet(b, a == PA_PROB); break;
			case PA_STEPCOPY: {
				const int from = b >> 16, to = b & 0xFFFF, ft = from >> 8, tt = to >> 8, fs = from & 0xFF, ts = to & 0xFF;
				if (from == to || ft < 0 || ft >= kTracks || tt >= kTracks || fs >= m->seq[ft].now().len || ts >= m->seq[tt].now().len)
					break;
				keep("a step copied");
				m->seq[tt].now().s[ts] = m->seq[ft].now().s[fs];
				m->now().used = 1;
				guide.say("STEP %d = copy of %d", ts + 1, fs + 1);
				break;
			}
			case PA_MUTE: muteTake(b & 3, (b & 4) != 0); break;
			case PA_SOLO: soloTake(b & 3, (b & 4) != 0); break;
			default: break;
		}
	}
	int panelMake = 0;  // GEN, MUTATE of the panel: they wait for the mood (the module hands it)
	void takePanelMake(const Context& c) {
		const int k = panelMake;
		panelMake = 0;
		const uint8_t mask = static_cast<uint8_t>(1u << track);
		if (k == 1 && gen(mask, m->cur, target, style, nextSeed(), c, true))
			guide.say("GEN %s, track %d", kTargetNames[target], track + 1);
		else if (k == 2 && mutate(mask, target, c))
			guide.say("MUTATE %s, track %d", kTargetNames[target], track + 1);
	}
	void panelScene(int op, int i, int to) {
		if (i < 0 || i >= kScenes)
			return;
		const bool del = deleteHeld;
		switch (op) {
			case core::SC_GO:
				heldScene = -1;
				deleteHeld = false;
				sceneDown(i, false);
				heldScene = -1;
				break;
			case core::SC_NOW: launchNow(i); break;
			case core::SC_STORE:
			case core::SC_COPY: copyScene(m->cur, i); break;
			case core::SC_CLEAR:
				deleteHeld = true;
				sceneDown(i, false);
				break;
			case core::SC_CHAIN:
				keep("the chain");
				if (to < 0)
					m->play.chain.unlink(i);
				else
					m->play.chain.set(i, to, m->play.chain.times(i), core::kChainBarsMax);
				chainSay(i);
				break;
			default: break;
		}
		deleteHeld = del;
	}
	void publishEditor() {
		for (int t = 0; t < kTracks; t++) {
			const lisiere::Slot& s = m->slot(t);
			const int at = t * kRefs;
			for (int p = 0; p < onde::P_COUNT; p++)
				editor.show(at + p, s.s.v[p]);
			editor.show(at + R_VOL, m->now().vol[t]);
			editor.show(at + R_PAN, m->now().pan[t]);
			editor.show(at + R_DUCK, m->now().duck[t]);
			editor.show(at + R_DUCKREL, m->now().duckRel[t]);
			const core::InsertState& f = s.s.fx.slot[fxSlot];
			editor.show(at + R_FXSLOT, static_cast<float>(fxSlot + 1));
			editor.show(at + R_FXFAM, static_cast<float>(core::insertWalk().at[f.fx < core::IFX_COUNT ? f.fx : 0]));
			editor.show(at + R_FXMIX, f.mix);
			for (int k = 0; k < 8; k++)
				editor.show(at + R_FXSET + k, k < core::insertSpec(f.fx).count ? f.p[f.fx][k] : 0.f);
			const float pas[7] = {static_cast<float>(m->seq[t].now().len), static_cast<float>(m->now().rate[t]), static_cast<float>(m->now().transpose[t]),
			                      static_cast<float>(target), static_cast<float>(style), static_cast<float>(s.family), mutAmt};
			for (int k = 0; k < 7; k++)
				editor.show(at + R_PAS + k, pas[k]);
			editor.show(at + R_RECV, static_cast<float>(m->play.recv));
			const arp::Arp& a = m->play.arp[t];
			const float ar[8] = {a.on ? 1.f : 0.f, static_cast<float>(a.mode), static_cast<float>(a.rate), a.gate, static_cast<float>(a.octaves), a.latch ? 1.f : 0.f,
			                     static_cast<float>(arp::patShape(a.pat)), static_cast<float>(m->play.chord[t])};
			for (int k = 0; k < 8; k++)
				editor.show(at + R_ARP + k, ar[k]);
			editor.show(at + R_ECO, m->eco ? 1.f : 0.f);
			editor.show(at + R_SENDTO, static_cast<float>(sendTo));
		}
		for (int k = 0; k < lisiere::PK_COUNT; k++)
			editor.show(R_PLAY + k, m->play.v[k]);
		// (28/12) The locks of the step that plays, on the track the panel shows.
		editor.lockPass(1, -1);
		int heard = 0;
		if (const int on = editor.panelElement.load(std::memory_order_relaxed); on >= 0 && on < kTracks)
			for (int k = 0; k < 8; k++)
				if (m->tr[on].lockId[k] >= 0)
					editor.showLock(heard++, on * kRefs + m->tr[on].lockId[k], m->played(on, m->tr[on].lockId[k]));
		editor.showLocksEnd(-1, heard);
		editor.showChains(true);
		for (int i = 0; i < kScenes; i++)
			editor.showChain(i, m->play.chain.next(i));
		editor.pushPage.store(devPage, std::memory_order_relaxed);
		editor.pushElement.store(track, std::memory_order_relaxed);
		mod.publish();
		liveSet.publish();
	}
	void status(char* out, size_t n) const {
		std::snprintf(out, n, "scene %d, track %d %s", m->cur + 1, track + 1, m->slot(track).full ? m->slot(track).name : "--");
	}
};

}  // namespace pushlisiere
