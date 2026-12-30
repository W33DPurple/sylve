#pragma once
// (v3 SENTIER) The song mode at the Push: pads, encoders, buttons, display.
// Rack-free (tests/test_sentier.cpp): instruments/Sentier.cpp only carries
// the module (jacks, patch, panel) around it.
//
// PADS        the 64 sections of the song shown, left to right, top to bottom.
//             Colour = the page of its scene (A amber, B lime, C sky, D orchid;
//             "--" grey); the section that plays pulses, the one asked blinks,
//             the one edited is bright. The pad after the last = add a section.
//             tap         = that section on the next bar line (the hand jumps)
//             Shift + tap = now (stopped: the song starts there)
//             held        = edit it (the encoders); a held pad is not a jump
//                           ((lot 0812B) nor one held 0.4 s, turned or not)
//             Select + pad = edit it only (never a jump)
//             Delete + pad = removed; Duplicate + pad + pad = copied there
// ENCODERS    (Note, PAS) the section edited: SCENE BARS REPEAT TRANSIT OVER
//             CURVE, then the song's END and TEMPO. (MACHINE 1/2) the song:
//             END TEMPO; (MACHINE 2/2) GEN: STYLE, MUTATE amount;
//             (lot 0812I session2) SCENES (encoder 2: ALL, A..D, A-B, C-D)
//             and LENGTH (encoder 3: PLAN, 10 / 20 / 30 MIN); (lot 1212
//             jointures) DERIVE (encoder 4: GEN has Core make the BREAK,
//             AIR, INTRO, OUTRO scenes it lacks from the song's DROP scene).
//             (PAS 3/3, VARY) the section edited: OUT (none, KICK, BASS,
//             KICK+BAS), WHEN (ALL, its LAST 1 / 2 / 4 bars), FILL (its last
//             1 / 2 / 4 bars): a variation without a scene of its own.
// SCENE BTNS  the eight songs of the page (Octave - / + = pages A-D): tap = the
//             song shown; while a song plays, tap = that song at the end of the
//             section that plays (Shift = on the next bar line); Delete + song =
//             cleared; Duplicate + song + song = copied.
// LOWER ROW   PLAY (OFF/HOLD: plays; plays: HOLD), < SEC, SEC >, LOOP, REC,
//             INSERT, CLEAR, RESTART.
// NEW         MUTATE the song; Shift + New = GEN in the style; Delete + New =
//             back to the anchor. Undo / Shift + Undo, 16 levels.
// RECORD      (lot 0812B) = REC of the lower row (it said "nothing to record").
//             Delete + TEMPO = RACK.
#include "../../core/GenFresh.hpp"  // (lot 29) mix(): what the last GEN were
#include "../../core/Guide.hpp"
#include "../../core/RackStyleNow.hpp"  // (corr genres, G34) the song's style to the rack
#include "../../core/Shared.hpp"
#include "../../core/SongLink.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../push/Push1.hpp"
#include "Song.hpp"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace pushsentier {

using push::Button;
using push::ButtonColor;
using push::Led;
using push::PadAnim;
using push::PushColor;
using push::PushEvent;
using namespace sentier;

/// The tabs: PAS = the section, then GEN (v10 console, pass 2: the charter's
/// place, PAS 2/2, Style on encoder 1 and Mutate on 8; it was MACHINE 2/2);
/// MACHINE = the song.
// (corr genres, G35) "SECTION": "SECT/GEN" was cut to ">SECT/GE" (7 letters).
constexpr const char* kTabNames[core::TAB_COUNT] = {"", "", "", "", "", "SECTION", "SONG", ""};
// (lot 1212 jointures) PAS 3/3 = VARY: what the section edited takes out
// (OUT, WHEN) and its FILL; MACHINE (the song) moved from page 3 to 4.
constexpr core::TabSet kTabs = {{0, 0, 0, 0, 0, 3, 1, 0}, "", kTabNames};
constexpr int kPageSection = 1, kPageGen = 2, kPageVary = 3, kPageSong = 4, kDevPages = 4;
constexpr int kGenDeriveEnc = 3;  // (lot 1212 jointures) GEN page, encoder 4: DERIVE
constexpr int kGenMutateEnc = 7;
constexpr int kGenRangeEnc = 1, kGenLengthEnc = 2;  // (lot 0812I session2) SCENES, LENGTH
constexpr int kGenTempoEnc = 4;  // (corr genres, G32 / T41) GEN page, encoder 5: TEMPO (RACK / STYLE)

enum Lower : uint8_t { L_PLAY, L_PREV, L_NEXT, L_LOOP, L_REC, L_INSERT, L_CLEAR, L_RESTART, kLowers };
constexpr const char* kLowerNames[kLowers] = {"PLAY", "<SEC", "SEC>", "LOOP", "REC", "INSERT", "CLEAR", "RESTART"};

/// The bars an encoder steps through (Shift: one by one).
constexpr int kBarSteps[] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64};
constexpr int kBarStepCount = static_cast<int>(sizeof(kBarSteps) / sizeof(kBarSteps[0]));
inline int stepBars(int bars, int delta, bool fine) {
	if (fine)
		return bars + delta < 1 ? 1 : (bars + delta > kBarsMax ? kBarsMax : bars + delta);
	int at = 0;
	for (int i = 0; i < kBarStepCount; i++)
		if (kBarSteps[i] <= bars)
			at = i;
	if (delta < 0 && kBarSteps[at] < bars)
		at++;  // between two steps: down goes to the lower one
	at += delta;
	at = at < 0 ? 0 : (at >= kBarStepCount ? kBarStepCount - 1 : at);
	return kBarSteps[at];
}

/// The colour of a scene's page on the pads.
inline PushColor pageHue(int scene) {
	if (scene < 0)
		return PushColor::Grey;
	switch (scene / 8) {
		case 0: return PushColor::Amber;
		case 1: return PushColor::Lime;
		case 2: return PushColor::Sky;
		default: return PushColor::Orchid;
	}
}
inline int padSection(int row, int col) { return (push::kPadRows - 1 - row) * push::kPadCols + col; }
inline void sectionPad(int i, int& row, int& col) {
	row = push::kPadRows - 1 - i / push::kPadCols;
	col = i % push::kPadCols;
}

/// What the surface is told of the world at each call.
struct Ctx {
	bool running = false;
	int64_t tick = 0;
	bool shift = false;
	int64_t frame = 0;
};

struct Surface {
	// --- what the patch keeps ---
	Set set;
	Song anchor[kSongs];  // GEN / a load: what Delete + New brings back (not in the Undo)
	int song = 0;         // the song shown / edited
	int sel = 0;          // the section edited
	int style = ST_TEKNO;
	float mutateAmount = 0.35f;
	// (lot 0812I session2) GEN page, encoders 2-3: the scenes GEN draws from
	// (sentier::GenRange, ALL as before) and the song's length (PLAN as before).
	int genRange = GR_ALL;
	int genLength = 0;
	// (lot 1212 jointures) GEN derives the scenes it lacks (a BREAK without the
	// kick...) into free scenes, by Core. Off here (and in a patch from before);
	// a new SENTIER module turns it on.
	bool derive = false;
	// (corr genres, G32 / T41) GEN page, encoder 5: TEMPO STYLE = GEN gives the
	// song its style's tempo (a set of genres plays each at its own); RACK (as
	// before, and a patch of before) = the song's TEMPO stays as it is.
	bool genTempoStyle = false;
	// (corr2 genres, N7 / G40, U30) TEMPO AUTO (between RACK and STYLE on
	// encoder 5; a new SENTIER, key "genTempoAuto", absent = off = as before):
	// GEN gives the song its genre's tempo when the style came from a pad of
	// genre of the rack (DNB 174, AFRO 120), else the song keeps TEMPO (RACK).
	bool genTempoAuto = false;
	// (corr2 genres, N6 / E16) The rack's genre SENTIER took its style from
	// (rackStyleTake) and that style: a GEN in it keeps the genre in the song
	// (Song::genre), which Core takes back at its start. -1 = none (not saved).
	int rackGenre = -1;
	int rackStyle = -1;
	/// The genre of the rack the style now comes from, -1 = a style of the hand.
	int styleFromRack() const { return rackGenre >= 0 && rackStyle == style ? rackGenre : -1; }
	int bridgeSong = -1;  // (corr genres, T44) the song whose tempo the bridge asked already
	// (lot 1212 jointures, ANALYSE_1212 chaine M1) REC SONG: Core records the
	// song from its top to its end (core/SongRec.hpp); not in the patch.
	bool recSong = false;
	int recSongIdx = -1;
	bool recSongStarted = false;
	uint8_t varyShown = 0;  // what was published to Core last (core::SongLink::vary)
	uint8_t heldVary = 0;   // the OUT of the section PLAY put on HOLD: it stays until the hand's scene, or the section again
	uint8_t varyNow = 0;    // what the section wants, read again at each tick (not each sample)
	int64_t varyTick = -2;
	bool varyRuns = false;
	int varyState = -1, varySection = -2, varySong = -2;
	// --- the player ---
	Player player;
	core::UndoStack<Set> undo;
	Set scratch;
	core::TabNav nav;
	int devPage = 0;
	// --- the hands ---
	int heldPad = -1;          // the section held
	bool heldTurned = false;   // an encoder turned while it was held (no jump at the release)
	float heldTime = 0.f;      // (lot 0812B) how long it is held (0.4 s: an edit, no jump)
	bool deleteHeld = false, dupHeld = false;
	bool selectHeld = false;   // (lot 0812B) Select + pad = edit only
	int dupFrom = -1;          // Duplicate + a section: its copy goes to the next one pressed
	int dupSongFrom = -1;
	int page = 0;              // the page of songs on the scene buttons (A-D)
	bool rec = false;          // REC: each scene launched by the hand is added
	int64_t recBar = -1;       // the bar the last scene recorded landed on
	int recInto = 0;           // the song REC writes, whatever song is shown
	bool recWrote = false;     // its last section is REC's own (its length to close)
	uint32_t landSeen = 0;
	bool landPrimed = false;
	int64_t lastBar = -1;
	bool wasRunning = false;
	// (lot 0812I session2) A set arrived while a song played: its song from
	// section 1 at the next sample (process: the clock is known there), -1 none.
	int setArrivedSong = -1;
	uint32_t dice = 0x51E7E1u;
	// --- what the module reads after a call ---
	bool gateSection = false, gateBar = false, gateEnd = false;  // a pulse to send
	bool tempoAsk = false;
	bool tempoNow = false;  // turned by the hand: at once, no ramp
	float tempoBpm = 0.f;
	int64_t moduleId = 0;
	// --- messages ---
	char said[64] = {};
	uint32_t saidCount = 0;

	Surface() {
		for (Song& s : anchor)
			s = Song();
	}
	void say(const char* fmt, ...) {
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(said, sizeof(said), fmt, ap);
		va_end(ap);
		saidCount++;
	}
	Song& cur() { return set.song[song]; }
	const Song& cur() const { return set.song[song]; }
	uint32_t roll() {
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		return dice;
	}
	void keep(const char* fmt, const char* what = "") {
		if (Set* s = undo.keep(fmt, what))
			*s = set;
	}
	struct Derived {
		int id = 0, n = 0;
		DeriveAsk ask[8];
	};
	static constexpr int kDerivedLog = 16;  // as many as Undo holds
	Derived derivedLog[kDerivedLog];
	int derivedLast = 0;
	bool derivedBack[kDerivedLog] = {};  // that batch was taken back by an Undo
	int anchorDerived[kSongs] = {};      // the batch each anchor's sections play (0: none)
	/// Bit k: a machine still sounds in role r's copy of scene k (the module fills it).
	uint32_t roleSounds[kRoles] = {~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u};
	void askDerived(const Derived& d, int id) {
		if (d.id == id)
			derivedBack[id % kDerivedLog] = false;
		for (int k = 0; d.id == id && k < d.n; k++)
			core::SongLink::get().askDerive(d.ask[k].from, d.ask[k].to, d.ask[k].role, id);
	}
	void keepGesture(int id, const char* what) {
		if (Set* s = undo.keepGesture(id, "%s", what))
			*s = set;
	}
	void undoPress(bool redo) {
		char msg[64];
		scratch = set;
		const int was = set.derived;
		const int ps = player.active() ? player.song : -1;
		const Song before = ps >= 0 ? set.song[ps] : Song();
		if (redo ? undo.redo(scratch, msg, sizeof msg) : undo.undo(scratch, msg, sizeof msg)) {
			set = scratch;
			if (ps >= 0) {
				songUndone(ps, before);
				if (set.song[ps].bpm != before.bpm)
					askTempoNow(set.song[ps]);
			}
		}
		// (corrjeu) The scenes the GEN derived go and come back with it.
		if (set.derived != was && !redo) {
			core::SongLink::get().askUnderive(was);
			if (derivedLog[was % kDerivedLog].id == was)
				derivedBack[was % kDerivedLog] = true;
		}
		else if (set.derived != was)
			askDerived(derivedLog[set.derived % kDerivedLog], set.derived);
		clampSel();
		say("%s", msg);
	}
	/// GEN or the anchor put another song under the player (it stopped on the
	/// next bar, or went on in the middle of the new one): the section that
	/// plays ends, then section 1.
	void songSwapped(int sg) {
		if (!player.active() || set.song[sg].empty())
			return;
		if (player.jumpSong == sg)
			player.jump = 0;
		const bool asked = player.pendSection >= 0 && player.pendSong == sg;
		if (player.song == sg) {
			std::memset(player.jumped, 0, sizeof(player.jumped));
			player.loop = false;
			if (player.state != Player::PLAY)
				player.section = 0;  // ARMED, HOLD: from its top
			else {
				if (player.section >= set.song[sg].count)
					player.section = set.song[sg].count - 1;
				if (player.jumpSong < 0) {
					player.jump = asked ? -1 : 0;
					player.jumpLate = false;
				}
			}
		}
		if (asked) {
			player.pendSection = 0;
			player.handAsk = false;
			Out o;
			player.askAgain(set, player.lastBar, o);
			send(o);
		}
	}
	/// A section went from place `from` to place `to`: where the one of place `k` is now.
	static int placeMoved(int k, int from, int to) {
		return k == from ? to : from < to ? (k > from && k <= to ? k - 1 : k) : (k >= to && k < from ? k + 1 : k);
	}
	/// The same in song `sg`, for the player: it goes on in its section, and what it counted follows.
	void playerMoved(int sg, int from, int to) {
		if (player.song == sg) {
			const uint8_t times = player.jumped[from];
			const int step = from < to ? 1 : -1;
			for (int k = from; k != to; k += step)
				player.jumped[k] = player.jumped[k + step];
			player.jumped[to] = times;
			player.section = placeMoved(player.section, from, to);
		}
		if (player.pendSong == sg)
			player.pendSection = placeMoved(player.pendSection, from, to);
		if ((player.jumpSong < 0 && player.song == sg) || player.jumpSong == sg)
			player.jump = placeMoved(player.jump, from, to);
	}
	/// `now` is `before` with one section at another place: from where, to where. (Their JUMPs were renumbered: not looked at.)
	static bool oneMoved(const Song& before, const Song& now, int& from, int& to) {
		const auto same = [&](int was, int is) {
			Section x = before.s[was];
			x.jumpTo = now.s[is].jumpTo;
			return x == now.s[is];
		};
		int lo = 0, hi = before.count - 1;
		if (now.count != before.count)
			return false;
		while (lo < hi && same(lo, lo))
			lo++;
		while (hi > lo && same(hi, hi))
			hi--;
		for (int way = 0; lo < hi && way < 2; way++) {
			from = way ? hi : lo, to = way ? lo : hi;
			const int step = way ? -1 : 1;
			bool all = same(from, to);
			for (int k = from; all && k != to; k += step)
				all = same(k + step, k);
			if (all)
				return true;
		}
		return false;
	}
	/// Undo gave back the song that plays: the player follows its section (the
	/// same one, the nearest), or stays within the song.
	void songUndone(int sg, const Song& before) {
		const Song& now = set.song[sg];
		if (now.empty() || now.sameSections(before))
			return;
#ifdef PUSHRACK_APP
		if (int from = 0, to = 0; oneMoved(before, now, from, to)) {  // its page moves a section (E_MOVE)
			playerMoved(sg, from, to);
			return;
		}
#endif
		auto follow = [&](int& idx) {
			if (idx < 0)
				return;
			if (before.valid(idx))
				for (int d = 0; d < kSections; d++)
					for (int at : {idx - d, idx + d})
						if (now.valid(at) && !(now.s[at] != before.s[idx])) {
							idx = at;
							return;
						}
			if (idx >= now.count)
				idx = now.count - 1;
		};
		bool any = false;  // a section of the one is in the other: an edit, not another song
		for (int i = 0; i < before.count && !any; i++)
			for (int k = 0; k < now.count && !any; k++)
				any = !(now.s[k] != before.s[i]);
		if (!any) {
			songSwapped(sg);
			return;
		}
		if (now.count == before.count)
			return;  // a setting undone: every section is where it was
		follow(player.section);
		if (player.pendSong == sg)
			follow(player.pendSection);
		if (player.jumpSong == sg || player.jumpSong < 0)
			follow(player.jump);
	}
	/// TEMPO turned on the song that plays: heard now (0: the rack's).
	void askTempoNow(const Song& sg) {
		if (player.song < 0 || &sg != &set.song[player.song] || bridgeSong >= 0
		    || (player.state != Player::PLAY && player.state != Player::ARMED))
			return;
		tempoAsk = tempoNow = true;
		tempoBpm = sg.bpm >= kTempoMin ? static_cast<float>(sg.bpm) : 0.f;
	}
	void clampSel() {
		if (sel >= cur().count)
			sel = cur().count > 0 ? cur().count - 1 : 0;
		if (sel < 0)
			sel = 0;
	}

	// --- the link to Push Core ---
	void send(const Out& o) {
		if (o.ask) {
			core::SongLink::get().ask(o.scene, o.kind, o.bars, o.curve, o.now);
			player.askedScene = o.scene;
			player.askedKind = o.kind;
		}
		if (recSong)
			recSongFollow(o);  // (lot 1212 jointures)
		if (o.sectionStarted)
			gateSection = true;
		if (o.songEnded) {
			gateEnd = true;
			say("END of %s, scene plays on", songLabel(player.song).s);
		}
		if (o.bridgeSong >= 0 && o.bridgeSong < kSongs) {
			// (corr genres, T44) the bridge to another genre: the next song's tempo
			// from now, gliding under the BREAKDOWN (not at its landing).
			const Song& nx = set.song[o.bridgeSong];
			tempoAsk = true;
			tempoBpm = nx.bpm >= kTempoMin ? static_cast<float>(nx.bpm) : 0.f;
			bridgeSong = o.bridgeSong;
			say("%s: bridge %d bars", songLabel(o.bridgeSong).s, kBridgeBars);
		}
		if (o.songChanged && player.song >= 0) {
			const Song& sg = set.song[player.song];
			// (corr genres, G34 / T43) a song named for a style: the rack's style too
			// (a GEN of the rack then draws that genre); a name of the hand: nothing.
			// (corr2 genres, N6) the rack's genre it was made for first (DNB, not DOWNTMPO).
			const int g = songGenre(sg);
			if (g >= 0)
				core::rackgen::styleOfSong(g);
			if (bridgeSong == player.song) {
				bridgeSong = -1;  // its tempo glides already (asked at the bridge)
			}
			else if (sg.bpm >= kTempoMin) {
				tempoAsk = true;
				tempoBpm = static_cast<float>(sg.bpm);
			}
			else {
				// (v6, S13) a song at the RACK tempo after a song of its own: the
				// rack's tempo comes back (the module kept it; 0 = nothing to do).
				tempoAsk = true;
				tempoBpm = 0.f;
			}
			song = player.song;  // the song that plays is shown
			clampSel();
		}
	}
	struct Label {
		char s[16];
	};
	Label songLabel(int i) const {
		Label l;
		if (i < 0 || i >= kSongs)
			std::snprintf(l.s, sizeof(l.s), "-");
		else
			set.song[i].label(i, l.s, sizeof(l.s));
		return l;
	}
	int64_t barOf(const Ctx& c) const { return c.tick < 0 ? 0 : core::meter::barIndex(c.tick); }
	/// Less than a beat before the bar line: a transition lands a bar later (core::Transition::landingTick).
	bool lateIn(const Ctx& c) const { return c.tick >= 0 && core::meter::nextBar(c.tick) - c.tick < core::kPPQN; }

	// --- the transport, every sample ---
	void process(const Ctx& c) {
		core::SongLink& link = core::SongLink::get();
		// (lot 0812I session2) A set arrived while a song played: the song of the
		// new set from its section 1, its scene now (the set landed on its bar),
		// its tempo over SONG RAMP; the bar line of this sample is that start.
		if (setArrivedSong >= 0) {
			const int sg = setArrivedSong;
			setArrivedSong = -1;
			if (sg < kSongs && !set.song[sg].empty()) {
				Out o;
				player.jumpTo(set, sg, 0, true, c.running, barOf(c), o);
				if (player.song == sg)
					o.songChanged = true;  // the same number, another song: its tempo
				send(o);
				if (c.running)
					lastBar = barOf(c);
				say("SET: %s from section 1", songLabel(sg).s);
			}
		}
		// The clock.
		if (!c.running) {
			if (wasRunning) {
				player.onStop();
				if (rec)
					recStop(lastBar + 1);
			}
			lastBar = -1;
		}
		else if (c.tick >= 0 && core::meter::isBarLine(c.tick) && barOf(c) != lastBar) {
			lastBar = barOf(c);
			gateBar = player.playing() || player.state == Player::ARMED;
			Out o;
			player.playingScene = link.playing.load(std::memory_order_relaxed);  // (v6, S2 / S8)
			const int was = player.section, wasSong = player.song;
			renewReady(was);
			player.onBar(set, lastBar, o);
			if (o.sectionStarted)
				renewLand(was, wasSong);
			send(o);
			// The bridge called back (LOOP, HOLD, another section): the tempo of the song that stays.
			if (bridgeSong >= 0 && player.pendSong != bridgeSong && player.song != bridgeSong) {
				bridgeSong = -1;
				if (player.song >= 0) {
					const Song& sg = set.song[player.song];
					tempoAsk = true;
					tempoBpm = sg.bpm >= kTempoMin ? static_cast<float>(sg.bpm) : 0.f;
				}
			}
			link.sectionEnd.store(sectionEndTick(c), std::memory_order_relaxed);
		}
		wasRunning = c.running;
		// The rack scenes that landed: the hand, REC.
		uint32_t land = link.landings.load(std::memory_order_relaxed);
		if (!landPrimed) {
			landSeen = land;
			landPrimed = true;
		}
		if (land != landSeen) {
			landSeen = land;
			int scene = link.playing.load(std::memory_order_relaxed);
			bool songs = player.playing();
			bool took = player.handTook(set, scene);
			if (scene == player.askedScene)
				player.askedScene = -1;  // it landed
			if (player.state == Player::HOLD)
				heldVary = 0;  // the hand's scene: its own mutes
			if (took) {
				holdSong();
				say("HAND took over: HOLD");
			}
			// (v6, S14) REC writes what the hand launches, not the song's own
			// scenes (the song grew by a section each time, up to 64).
			if (rec && (!songs || took))
				recLanded(scene, c.running ? barOf(c) : 0);
		}
		// (lot 1212 jointures) The section's mutes and FILL, to Core (it lets
		// them go by itself once the song is no longer alive).
		{
			if (c.tick != varyTick || c.running != varyRuns || player.state != varyState || player.section != varySection || player.song != varySong) {
				varyTick = c.tick;
				varyRuns = c.running;
				varyState = player.state;
				varySection = player.section;
				varySong = player.song;
				varyNow = c.running && player.playing() ? player.vary(set, barOf(c)) : 0;
			}
			uint8_t v = varyNow;
			// HOLD asked in a break made by OUT: the break lasts, up to the section again.
			if (heldVary && link.owner.load(std::memory_order_relaxed) == moduleId
			    && (player.state == Player::HOLD || (player.playing() && player.section < 0))) {
				v = c.running ? heldVary : 0;
				link.heldFrame.store(c.frame, std::memory_order_relaxed);
			}
			else
				heldVary = 0;
			if (v != varyShown) {
				varyShown = v;
				link.vary.store(v, std::memory_order_relaxed);
			}
		}
		if (player.active() && player.state != Player::HOLD)
			link.alive(c.frame, moduleId);
		else
			link.quiet(moduleId);
	}
	/// The tick the section that plays ends at, when another scene comes after it; -1.
	int64_t sectionEndTick(const Ctx& c) const {
		if (!player.playing() || player.song < 0 || !set.song[player.song].valid(player.section))
			return -1;
		int ts = player.pendSong, tx = player.pendSection;
		int64_t end = player.pendBar;
		if (tx < 0) {
			if (!player.following(set, ts, tx))
				return -1;
			end = player.endsAt(set);
		}
		if (ts < 0 || !set.song[ts].valid(tx))
			return -1;
		const int next = set.song[ts].s[tx].scene, own = set.song[player.song].s[player.section].scene;
		if (next < 0 || next == (own >= 0 ? own : player.playingScene) || end <= lastBar)
			return -1;
		return core::meter::barStart(c.tick) + core::meter::bars(end - lastBar);
	}
	/// (lot 2512, machines) END EVOLVE / FRESH. On the bar the last section is under way, the
	/// song that follows is made: its first section goes in the place of the one played
	/// first (long gone), so that its scene and its transition are asked as any other; the
	/// rest comes in when it lands. A song of one section only loops.
	Song renewSong;
	Song renewLeft;          // the song as renewReady left it: one the hand edits since is kept
	int renewFor = -1;       // the song it is for, -1 = none ready
	int64_t renewBar = -1;   // the start of the section it was made under
	void renewReady(int section) {
		if (player.state != Player::PLAY || player.song < 0 || player.pendSection >= 0 || player.loop)
			return;
		Song& sg = set.song[player.song];
		if (!endRenews(sg.end) || sg.count < 2 || section < 1 || (renewFor == player.song && renewBar == player.startBar))
			return;
		int ts = -1, tx = -1;
		bool byJump = false;
		if (player.jump >= 0 || !player.following(set, ts, tx, &byJump) || byJump || ts != player.song || tx != 0)
			return;  // its last section, CHANCE counted
		renewSong = sg;
		if (sg.end == END_EVOLVE)  // never the same twice in a row
			for (int tries = 0; tries < 4 && renewSong.sameSections(sg); tries++)
				mutate(renewSong, mutateAmount, roll());
		else {
			const int st = styleOfName(sg.name) >= 0 ? styleOfName(sg.name) : style;
			gen(renewSong, st, roll(), genUsed(usedScenes, genRange), sceneNames, sceneLook, player.song + 1, sg.target ? sg.target : sg.totalBars(), nullptr, true);
			renewSong.genre = sg.genre;
		}
		if (renewSong.empty())
			return;
		renewFor = player.song;
		renewBar = player.startBar;
		if (anchor[player.song].empty()) {  // a song of the hand or of REC: Delete + New gives it back
			anchor[player.song] = sg;
			anchorDerived[player.song] = set.derived;
		}
		sg.s[0] = renewSong.s[0];
		renewLeft = sg;
	}
	void renewLand(int was, int wasSong) {
		if (renewFor < 0)
			return;
		const bool mine = renewFor == player.song && wasSong == player.song && player.section == 0 && was > 0;
		if (mine && endRenews(set.song[player.song].end) && set.song[player.song].sameSections(renewLeft)) {
			renewSong.end = set.song[player.song].end;
			renewSong.bpm = set.song[player.song].bpm;
			std::memcpy(renewSong.name, set.song[player.song].name, sizeof(renewSong.name));
			set.song[player.song] = renewSong;
			clampSel();
			say("%s: %s, %d bars", songLabel(player.song).s, renewSong.end == END_EVOLVE ? "evolved" : "a fresh one", renewSong.totalBars());
		}
		renewFor = -1;
	}
	void advance(float dt) {
		undo.advance(dt);
		if (heldPad >= 0)
			heldTime += dt;
	}
	static constexpr float kHoldEdit = 0.4f;  // (lot 0812B) held this long: an edit, no jump

	// --- REC: the hand's scenes, written down ---
	void recStart(const Ctx& c) {
		keep("REC into %s", songLabel(song).s);
		rec = true;
		recInto = song;
		recWrote = false;
		recBar = c.running ? barOf(c) : 0;
		int playing = core::SongLink::get().playing.load(std::memory_order_relaxed);
		if (playing >= 0 && cur().count < kSections) {
			Section x;
			x.scene = static_cast<int8_t>(playing);
			x.bars = 8;
			cur().insert(cur().count, x);
			sel = cur().count - 1;
			recWrote = true;
		}
		say("REC into %s  REC=end", songLabel(song).s);
	}
	/// The section written last gets the bars it really played.
	void recClose(int64_t bar) {
		Song& sg = set.song[recInto];
		if (sg.count <= 0 || recBar < 0 || !recWrote)
			return;
		int64_t n = bar - recBar;
		if (n >= 1) {
			Section& x = sg.s[sg.count - 1];
			int64_t bars = n, reps = 1;
			if (n > kBarsMax) {  // over 64 bars: in passes (100 = 50 x2)
				for (reps = 2; reps <= kRepsMax && (n % reps != 0 || n / reps > kBarsMax); reps++) {}
				if (reps <= kRepsMax)
					bars = n / reps;
				else {  // no such passes: 64 bars, and the rest in a section that keeps the scene
					bars = kBarsMax;
					const bool room = sg.count < kSections;
					reps = std::min<int64_t>((room ? n : n + kBarsMax / 2) / kBarsMax, kRepsMax);
					if (room) {
						Section rest;
						rest.scene = -1;
						rest.bars = static_cast<uint8_t>(std::min<int64_t>(n - bars * reps, kBarsMax));
						sg.insert(sg.count, rest);
					}
				}
			}
			x.bars = static_cast<uint8_t>(bars);
			x.reps = static_cast<uint8_t>(reps);
		}
	}
	void recLanded(int scene, int64_t bar) {
		if (scene < 0)
			return;
		recClose(bar);
		recBar = bar;
		Song& sg = set.song[recInto];
		recWrote = sg.count < kSections;
		if (recWrote) {
			Section x;
			x.scene = static_cast<int8_t>(scene);
			x.bars = 8;
			sg.insert(sg.count, x);
			if (song == recInto)
				sel = sg.count - 1;
			char tag[4];
			sceneTag(scene, tag, sizeof(tag));
			say("REC: %s added (section %d)", tag, sg.count);
		}
		else
			say("REC: %s full (64)", songLabel(recInto).s);  // (v10) 34 characters at most
	}
	void recStop(int64_t bar) {
		recClose(bar);
		rec = false;
		say("REC: %s, %d sections", songLabel(recInto).s, set.song[recInto].count);
	}

	/// (v10 console, pass 2) The song held or stopped: the scene it asked is
	/// taken back with it (it landed, the song on HOLD or gone).
	void holdSong() {
		recSongCut();  // (lot 1212 jointures) REC SONG ends with the song
		player.hold();
		core::SongLink::get().withdraw();
	}
	void stopSong() {
		recSongCut();
		heldVary = 0;
		player.stopSong();
		core::SongLink::get().withdraw();
	}
	// --- the gestures ---
	/// (v6, S7) Another SENTIER plays a song: this one does not start (the two
	/// put each other in HOLD within a bar, before).
	bool otherPlays(const Ctx& c) {
		if (player.active() && player.state != Player::HOLD)
			return false;
		const core::SongLink& link = core::SongLink::get();
		// (v10 console, pass 2) Core's ARRANGE plays: the two took each other's
		// scenes for the hand's (the other way round was refused already).
		if (link.arrangePlays(c.frame)) {
			say("ARRANGE plays (Session: Record)");
			return true;
		}
		int64_t own = link.owner.load(std::memory_order_relaxed);
		if (own >= 0 && own != moduleId && link.songPlays(c.frame)) {
			say("another SENTIER plays");
			return true;
		}
		return false;
	}
	void playPress(const Ctx& c) {
		Out o;
		if (otherPlays(c))
			return;
		if (player.state == Player::PLAY || player.state == Player::ARMED) {
			heldVary = static_cast<uint8_t>(varyShown & ~kVaryFill);
			holdSong();
			core::SongLink::get().quiet(moduleId);
			say("HOLD at section %d  PLAY=on", player.section + 1);
			return;
		}
		if (player.state == Player::HOLD && !c.shift && player.song >= 0 && !set.song[player.song].empty()) {
			player.resume(set, c.running, barOf(c), o);
			send(o);
			song = player.song;  // the song that goes on is shown
			clampSel();
			say("PLAY %s sec %d%s", songLabel(player.song).s, player.section < 0 ? player.pendSection + 1 : player.section + 1,
			    c.running ? " next bar" : "");
			return;
		}
		if (cur().empty()) {
			say("%s empty: Shift+New=GEN", songLabel(song).s);
			return;
		}
		int from = c.shift ? sel : 0;
		player.start(set, song, from, c.running, barOf(c), o);
		send(o);
		say("PLAY %s sec %d%s", songLabel(song).s, from + 1, c.running ? " next bar" : " w/ Play");
	}
	void restartPress(const Ctx& c) {
		// (v6, S11) the song that plays (not the one shown) while it plays.
		int sg = player.playing() && player.song >= 0 ? player.song : song;
		if (set.song[sg].empty() || otherPlays(c))
			return;
		Out o;
		player.jumpTo(set, sg, 0, c.shift, c.running, barOf(c), o, lateIn(c));
		send(o);
		say("RESTART %s%s", songLabel(sg).s, c.shift || !c.running ? "" : " next bar");
	}
	void stepSection(int d, const Ctx& c) {
		// (v6, S11) while a song plays, < SEC / SEC > move it (the song shown
		// may be another one).
		if (player.playing() && player.song >= 0 && !set.song[player.song].empty()) {
			int ps = player.song;
			const Song& sg = set.song[ps];
			// From the section that plays; from the one the hand asked already (or
			// the first one, not landed yet): twice goes two on.
			const bool fromAsked = player.pendSection >= 0 && player.pendSong == ps && (player.handAsk || player.section < 0);
			int at = (fromAsked ? player.pendSection : player.section) + d;
			at = at < 0 ? 0 : (at >= sg.count ? sg.count - 1 : at);
			Out o;
			player.jumpTo(set, ps, at, c.shift, c.running, barOf(c), o, lateIn(c));
			send(o);
			if (ps == song)
				sel = at;
			say("SECTION %d%s", at + 1, c.shift ? " now" : " next bar");
			return;
		}
		if (cur().empty())
			return;
		sel += d;
		clampSel();
		say("SECTION %d edited", sel + 1);
	}
	void insertPress() {
		if (cur().count >= kSections) {
			say("INSERT: 64 sections, the most");
			return;
		}
		keep("section inserted");
		Section x = cur().valid(sel) ? cur().s[sel] : Section();
		x.jumpTo = -1;  // the copy does not jump too
		x.jumpTimes = 1;
		int at = cur().empty() ? 0 : sel + 1;
		if (cur().empty())
			x.scene = static_cast<int8_t>(core::SongLink::get().playing.load(std::memory_order_relaxed) >= 0
			                                  ? core::SongLink::get().playing.load(std::memory_order_relaxed)
			                                  : 0);
		cur().insert(at, x);
		shiftPlayer(at, 1);
		sel = at;
		say("INSERT: section %d (a copy)", at + 1);
	}
	/// (v6, S3) A section inserted (d = 1) or removed (d = -1) at `at` of the
	/// song shown: the player's indices into it follow (a section skipped, or
	/// the song stopped dead, before).
	void shiftPlayer(int at, int d) {
		auto fix = [&](int& idx) {
			if (idx < 0)
				return;
			if (d > 0 && idx >= at)
				idx++;
			else if (d < 0 && idx > at)
				idx--;
			else if (d < 0 && idx == at && idx >= cur().count)
				idx = cur().count - 1;  // the last one went: the one before it
		};
		if (player.song == song)
			fix(player.section);
		if (player.pendSong == song)
			fix(player.pendSection);
		if ((player.jumpSong < 0 && player.song == song) || player.jumpSong == song)
			fix(player.jump);
		// The JUMPs are numbers too: they go on aiming at the same section.
		Song& sg = cur();
		for (int k = 0; k < sg.count; k++) {
			int8_t& to = sg.s[k].jumpTo;
			if (d > 0 && to >= at && to < sg.count - 1)
				to++;
			else if (d < 0 && to > at && to <= sg.count)
				to--;
			else if (d < 0 && to == at && to >= sg.count)
				to = -1;
		}
		if (player.song == song) {
			if (d > 0) {
				for (int k = kSections - 1; k > at; k--)
					player.jumped[k] = player.jumped[k - 1];
				player.jumped[at] = 0;
			}
			else {
				for (int k = at; k + 1 < kSections; k++)
					player.jumped[k] = player.jumped[k + 1];
				player.jumped[kSections - 1] = 0;
			}
		}
	}
	void clearPress() {
		if (cur().empty())
			return;
		keep("%s cleared", songLabel(song).s);
		if (player.song == song)
			stopSong();
		cur().clear();
		anchorDerived[song] = 0;
		anchor[song].clear();  // (v6, S18) Delete + New no longer brings back what was cleared
		sel = 0;
		say("CLEAR %s (Undo=back)", songLabel(song).s);
	}
	void sectionTap(int i, const Ctx& c) {
		if (!cur().valid(i) || otherPlays(c))
			return;
		Out o;
		player.jumpTo(set, song, i, c.shift, c.running, barOf(c), o, lateIn(c));
		send(o);
		if (!c.running && !c.shift)
			say("SECTION %d: from there with Play", i + 1);
		else if (o.kind != K_NONE && !c.shift)  // (corr genres, T42) its transition plays
			say("SECTION %d: %s %d bar%s", i + 1, kKindNames[o.kind < kKinds ? o.kind : 0], o.bars, o.bars == 1 ? "" : "s");
		else
			say("SECTION %d %s", i + 1, c.shift || !c.running ? "now" : "on the next bar");
	}
	void songTap(int i, const Ctx& c) {
		if (i < 0 || i >= kSongs)
			return;
		if (player.playing() && i == player.song && player.jumpSong >= 0) {
			// (v6, S9) the song that plays tapped again: the change is let go.
			player.jump = player.jumpSong = -1;
			player.jumpLate = false;
			song = i;
			clampSel();
			say("%s goes on", songLabel(i).s);
			return;
		}
		if (player.playing() && i != player.song && !set.song[i].empty()) {
			// The song chosen comes at the end of the section that plays (Shift: the next bar line).
			if (c.shift) {
				Out o;
				player.jumpTo(set, i, 0, false, c.running, barOf(c), o);
				send(o);
				say("%s on the next bar", songLabel(i).s);
			}
			else {
				player.jump = 0;
				player.jumpSong = i;
				// (v6, S9) the next section is asked already: after that one.
				player.jumpLate = player.pendSection >= 0;
				// (corr genres, G30) Shift = the next bar line, said; the wait is counted on line 1
				say(player.jumpLate ? "%s after next sec, Shift=bar" : "%s after this sec, Shift=bar", songLabel(i).s);
			}
			song = i;
			clampSel();
			return;
		}
		song = i;
		clampSel();
		say("%s: %d sections, %d bars", songLabel(i).s, set.song[i].count, set.song[i].totalBars());
	}

	// --- GEN / MUTATE ---
	uint32_t usedScenes = 0;  // the rack scenes that hold something (the module fills it)
	char sceneNames[32][kNameLen + 1] = {};
	SceneLook sceneLook[32];  // (lot 0812B) what each holds (the module fills it; all 0 = unknown)
	float bpmNow = 0.f;       // (lot 0812I session2) the rack's tempo (the module fills it; 0 = unknown)
	uint32_t genLast[4] = {};  // (lot 29) the last songs GEN made
	/// What makes a song: its scenes, its lengths, its ways in.
	static uint32_t songHash(const Song& sg) {
		uint32_t h = 2166136261u;
		for (int i = 0; i < sg.count; i++) {
			const Section& x = sg.s[i];
			for (int v : {static_cast<int>(x.scene), x.total(), static_cast<int>(x.kind)})
				h = core::genfresh::mix(h, static_cast<uint32_t>(v + 2));
		}
		return h | 1u;
	}
	void genPress() {
		keep("GEN %s", kStyleNames[style]);
		// (lot 0812I session2) the range of scenes, the scenes named for this
		// song's number, the length at the song's tempo (else the rack's, else the style's).
		const int len = genLength >= 0 && genLength < kGenLengths ? genLength : 0;
		const float bpm = cur().bpm >= kTempoMin ? static_cast<float>(cur().bpm) : bpmNow > 1.f ? bpmNow : static_cast<float>(kStyleTempo[style]);
		// (lot 1212 jointures) DERIVE: the free scenes of the range (nothing in
		// them, no name) GEN may fill with a scene Core derives.
		Derive der;
		der.on = derive;
		if (derive) {
			const uint32_t range = genRange > GR_ALL && genRange < kGenRanges ? kGenRangeMask[genRange] : 0xFFFFFFFFu;
			for (int k = 0; k < 32; k++)
				if (((range >> k) & 1u) && !((usedScenes >> k) & 1u) && !sceneNames[k][0])
					der.free |= 1u << k;
		}
		// (corr genres, G32 / T41) TEMPO STYLE: the song gets its style's tempo
		// (its length made for it); RACK: its TEMPO stays (G29: GEN set it back to RACK).
		// (corr2 genres, N6 / N7) the style from a pad of genre: the genre's tempo
		// (DNB 174, not DOWNTMPO's 95), and TEMPO AUTO gives it.
		const int fromRack = styleFromRack();
		const int styleBpm = fromRack >= 0 && core::rackgen::genreTempo(fromRack) > 0 ? core::rackgen::genreTempo(fromRack) : kStyleTempo[style];
		const bool tempoStyle = genTempoStyle || (genTempoAuto && fromRack >= 0);
		const float genBpm = tempoStyle ? static_cast<float>(styleBpm) : bpm;
		// (lot 29) None of the last four songs again (one GEN in several gave back the same form on the
		// same scenes): another draw, eight at most.
		const Derive free = der;
		uint32_t h = 0;
		for (int tries = 0; tries < 8; tries++) {
			der = free;
			gen(cur(), style, roll(), genUsed(usedScenes, genRange), sceneNames, sceneLook, song + 1, genTargetBars(kGenMinutes[len], genBpm),
			    &der, true);
			h = songHash(cur());
			bool again = false;
			for (uint32_t v : genLast)
				again = again || v == h;
			if (!again)
				break;
		}
		for (int k = 3; k > 0; k--)
			genLast[k] = genLast[k - 1];
		genLast[0] = h;
		if (tempoStyle)
			cur().bpm = static_cast<uint16_t>(styleBpm);
		cur().genre = static_cast<int8_t>(fromRack);  // (corr2 genres, N6) -1: a style of the hand
		for (int k = 0; k < der.n; k++) {
			const DeriveAsk& a = der.ask[k];
			// Taken until the module looks at the rack again: a second GEN does not reuse it.
			usedScenes |= 1u << a.to;
			std::snprintf(sceneNames[a.to], sizeof(sceneNames[a.to]), "%s", kRoleNames[a.role]);
		}
		if (der.n > 0) {  // (corrjeu) one batch: this GEN's Undo takes them back
			derivedLast = derivedLast % 255 + 1;
			Derived& d = derivedLog[derivedLast % kDerivedLog];
			d.id = set.derived = derivedLast;
			d.n = der.n;
			for (int k = 0; k < der.n; k++)
				d.ask[k] = der.ask[k];
			askDerived(d, derivedLast);
		}
		// (v6, S16) a name of the hand stays; a style's name follows the style.
		bool styleName = false;
		for (int k = 0; k < kStyles; k++)
			styleName |= std::strncmp(cur().name, kStyleNames[k], kNameLen) == 0;
		if (!cur().name[0] || std::strncmp(cur().name, "SONG", 4) == 0 || styleName)
			std::snprintf(cur().name, sizeof(cur().name), "%s", kStyleNames[style]);
		anchor[song] = cur();
		anchorDerived[song] = set.derived;
		const char* silent = nullptr;  // (corrjeu) FORET + RACINE: a BREAK leaves nobody
		for (int k = 0; k < der.n; k++)
			if (der.ask[k].role < kRoles && der.ask[k].from >= 0 && !((roleSounds[der.ask[k].role] >> der.ask[k].from) & 1u))
				silent = kRoleNames[der.ask[k].role];
		sel = 0;
		songSwapped(song);
		// (lot 0812B) the rack's tempo kept: the style's is said (TEMPO up = it), 34 at most
		if (silent)
			say("GEN %s +%d: %s is SILENT", kStyleNames[style], der.n, silent);
		else if (der.n > 0)
			say("GEN %s +%d scene%s derived", kStyleNames[style], der.n, der.n == 1 ? "" : "s");  // (lot 1212 jointures)
		else if (cur().bpm >= kTempoMin)  // (corr genres) its own tempo kept or the style's
			say("GEN %s %d bars %d BPM", kStyleNames[style], cur().totalBars(), cur().bpm);
		else
			say("GEN %s %d bars RACK(%d)", kStyleNames[style], cur().totalBars(), kStyleTempo[style]);
	}
	/// (lot 0812F gensons) The style of the rack chosen on Session, as SENTIER
	/// names it (-1: nothing close, its own stays): its STYLE, as encoder 1;
	/// the song stays (Shift + New = a song of it).
	/// (corr2 genres, N6) `genre`: the rack's genre it comes from (kept for the
	/// next GEN even when the style does not change: DNB after DOWNTMPO).
	void rackStyleTake(int st, int genre = -1) {
		if (st < 0 || st >= kStyles)
			return;
		rackGenre = genre;
		rackStyle = st;
		if (st == style)
			return;
		style = st;
		const int bpm = genre >= 0 && core::rackgen::genreTempo(genre) > 0 ? core::rackgen::genreTempo(genre) : kStyleTempo[style];
		say("STYLE %s %d (rack)", kStyleNames[style], bpm);
	}
	void mutatePress() {
		if (cur().empty()) {
			say("%s empty: Shift+New=GEN", songLabel(song).s);
			return;
		}
		keep("MUTATE");
		if (anchor[song].empty()) {
			anchor[song] = cur();
			anchorDerived[song] = set.derived;
		}
		mutate(cur(), mutateAmount, roll());
		say("MUTATE %s %d%%  Del+New=back", songLabel(song).s, static_cast<int>(mutateAmount * 100.f + 0.5f));
	}
	void anchorPress() {
		if (anchor[song].empty()) {
			say("ANCHOR: none (GEN makes one)");
			return;
		}
		keep("back to the anchor");
		cur() = anchor[song];
		clampSel();
		songSwapped(song);
		// (corrjeu) After GEN then Undo, the scenes the GEN derived are gone: they come back with
		// the song (a scene filled or named since stays as it is), and go again with this Undo.
		const int id = anchorDerived[song];
		if (id > 0 && derivedLog[id % kDerivedLog].id == id && derivedBack[id % kDerivedLog]) {
			const Derived& d = derivedLog[id % kDerivedLog];
			int n = 0;
			for (int k = 0; k < d.n; k++)
				n += !((usedScenes >> d.ask[k].to) & 1u) && !sceneNames[d.ask[k].to][0];
			if (n == d.n) {
				set.derived = id;
				askDerived(d, id);
				say("%s: anchor +%d scene%s", songLabel(song).s, n, n == 1 ? "" : "s");
			}
			else
				say("%s: anchor, its scenes are taken", songLabel(song).s);
			return;
		}
		say("%s: back to the anchor", songLabel(song).s);
	}

	// --- the encoders ---
	/// The page of encoders now: the section (Note, PAS), the song, GEN.
	int encPage() const {
		return devPage == kPageSong ? kPageSong : (devPage == kPageGen ? kPageGen : (devPage == kPageVary ? kPageVary : kPageSection));
	}
	void sayEnd(const Song& sg) {  // (lot 2512, machines)
		static constexpr const char* kSays[kEnds] = {"stops", "again", "the next song", "again, varied", "a new song, same style"};
		say("END: %s", kSays[sg.end < kEnds ? sg.end : 0]);
	}
	void encoder(int enc, int delta, bool fine) {
		int pg = encPage();
		if (pg == kPageGen) {
			if (enc == 0) {
				style = core::families::styleTurn(kStyleNames, style, delta, fine);  // (familles) by genre, Shift = the next one
				say("%s: %s %d Shift+New=GEN", core::families::styleFamily(kStyleNames[style]), kStyleNames[style], kStyleTempo[style]);  // (v10) 34 at most
			}
			else if (enc == kGenMutateEnc) {
				float v = mutateAmount + delta * (fine ? 0.002f : 0.01f);
				mutateAmount = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			}
			else if (enc == kGenRangeEnc) {  // (lot 0812I session2)
				genRange = (genRange + (delta > 0 ? 1 : -1) + kGenRanges) % kGenRanges;
				say("SCENES: %s  Shift+New=GEN", kGenRangeNames[genRange]);
			}
			else if (enc == kGenLengthEnc) {  // (lot 0812I session2)
				genLength = (genLength + (delta > 0 ? 1 : -1) + kGenLengths) % kGenLengths;
				say("LENGTH: %s  Shift+New=GEN", kGenLengthNames[genLength]);
			}
			else if (enc == kGenDeriveEnc) {  // (lot 1212 jointures)
				derive = delta > 0;
				say(derive ? "DERIVE on: GEN makes a BREAK" : "DERIVE off: rack scenes only");
			}
			else if (enc == kGenTempoEnc) {  // (corr genres, G32 / T41)
				// (corr2 genres, N7) three places: RACK, AUTO (a genre's style gives its tempo), STYLE
				int m = genTempoStyle ? 2 : genTempoAuto ? 1 : 0;
				m = m + (delta > 0 ? 1 : -1);
				m = m < 0 ? 0 : (m > 2 ? 2 : m);
				genTempoStyle = m == 2;
				genTempoAuto = m == 1;
				const int g = styleFromRack();
				const int bpm = g >= 0 && core::rackgen::genreTempo(g) > 0 ? core::rackgen::genreTempo(g) : kStyleTempo[style];
				if (m == 2)
					say("TEMPO STYLE: GEN gives %d", bpm);
				else if (m == 1)
					say("TEMPO AUTO: a genre gives %d", bpm);
				else
					say("TEMPO RACK: GEN keeps TEMPO");
			}
			return;
		}
		if (pg == kPageVary && (enc == 3 || enc == 4)) {
			// (corr genres, G35) SECTION 3/3 has the SCENE and the BARS of the
			// section edited too (encoders 4-5, as encoders 1-2 of page 1/3)
			pg = kPageSection;
			enc -= 3;
		}
		if (pg == kPageVary && enc < 6) {  // (lot 1212 jointures) the section edited: OUT, WHEN, FILL
			Song& sv = cur();
			if (sv.valid(sel) && enc == 5) {
				// (lot2012 core2) encoder 6 = JUMP (back to which section at its end,
				// "--" = none), Shift + encoder 6 = how many times (x1-x16)
				keepGesture(300 + sel * 4 + 3, fine ? "JUMP x" : "JUMP");
				Section& x = sv.s[sel];
				const int d = delta > 0 ? 1 : -1;
				if (fine)
					x.jumpTimes = static_cast<uint8_t>(x.jumpTimes + d);
				else {
					int j = x.jumpTo + d;  // none, then the sections before it and itself
					j = j < -1 ? sel : (j > sel ? -1 : j);
					x.jumpTo = static_cast<int8_t>(j);
				}
				x.sanitize();
				if (x.jumpTo >= 0)
					say("S%d: JUMP > S%d x%d at its end", sel + 1, x.jumpTo + 1, x.jumpTimes);
				else
					say("S%d: no JUMP", sel + 1);
				return;
			}
			if (!sv.valid(sel) || enc > 2)
				return;
			static const char* const kVaryWhat[3] = {"OUT", "WHEN", "FILL"};
			keepGesture(300 + sel * 4 + enc, kVaryWhat[enc]);
			Section& x = sv.s[sel];
			const int d = delta > 0 ? 1 : -1;
			if (enc == 0)
				x.out = static_cast<uint8_t>((x.out + d + kOuts) % kOuts);
			else if (enc == 1)
				x.outWhen = static_cast<uint8_t>((x.outWhen + d + kVaryWhens) % kVaryWhens);
			else
				x.fill = static_cast<uint8_t>((x.fill + d + kVaryWhens) % kVaryWhens);
			x.sanitize();
			return;
		}
		Song& sg = cur();
		if (pg == kPageSong) {
			if (enc == 0) {
				keepGesture(100, "END");
				sg.end = static_cast<uint8_t>((sg.end + (delta > 0 ? 1 : kEnds - 1)) % kEnds);
				sayEnd(sg);
			}
			else if (enc == 1)
				turnTempo(sg, delta, fine);
			else if (enc == 2 || enc == 3)  // (corrjeu) a reading, said
				say(enc == 2 ? "LENGTH: read only, set it on GEN" : "SECTIONS: read only, on the pads");
			else if (enc == 4) {  // (v6, S16) the name: 5 = the letter, 6 = which letter
				nameAt += delta > 0 ? 1 : -1;
				nameAt = nameAt < 0 ? 0 : (nameAt >= kNameLen ? kNameLen - 1 : nameAt);
			}
			else if (enc == 5) {
				keepGesture(101, "NAME");
				stepNameChar(sg, delta > 0 ? 1 : -1);
			}
			else if (enc == 7 && sg.valid(sel)) {  // (lot 2512, machines) CHANCE of the section chosen
				keepGesture(500 + sel, "CHANCE");
				Section& x = sg.s[sel];
				const int v = x.chance + (delta > 0 ? 10 : -10);
				x.chance = static_cast<uint8_t>(v < 10 ? 10 : (v > 100 ? 100 : v));
				if (x.chance < 100)
					say(sel ? "S%d: %d%% of the times" : "S%d: always (the first), %d%%", sel + 1, x.chance);
				else
					say("S%d: always", sel + 1);
			}
			return;
		}
		if (enc == 6) {
			keepGesture(100, "END");
			sg.end = static_cast<uint8_t>((sg.end + (delta > 0 ? 1 : kEnds - 1)) % kEnds);
			sayEnd(sg);
			return;
		}
		if (enc == 7) {
			turnTempo(sg, delta, fine);
			return;
		}
		if (!sg.valid(sel))
			return;
		Section& x = sg.s[sel];
		static const char* const kWhat[6] = {"SCENE", "BARS", "REPEAT", "TRANSIT", "OVER", "CURVE"};
		if (enc < 0 || enc > 5)
			return;
		keepGesture(200 + sel * 8 + enc, kWhat[enc]);
		int d = delta > 0 ? 1 : -1;
		switch (enc) {
			case 0: {
				int s = x.scene + delta;
				x.scene = static_cast<int8_t>(s < -1 ? -1 : (s > 31 ? 31 : s));
				break;
			}
			case 1: x.bars = static_cast<uint8_t>(stepBars(x.bars, d, fine)); break;
			case 2: {
				int r = x.reps + d;
				x.reps = static_cast<uint8_t>(r < 1 ? 1 : (r > kRepsMax ? kRepsMax : r));
				break;
			}
			case 3: x.kind = static_cast<uint8_t>((x.kind + (d > 0 ? 1 : kKinds - 1)) % kKinds); break;
			case 4: {
				int t = x.tlen + d;
				x.tlen = static_cast<uint8_t>(t < 0 ? 0 : (t >= kTransLens ? kTransLens - 1 : t));
				break;
			}
			case 5: x.curve = d > 0 ? 1 : 0; break;
		}
		x.sanitize();
	}
	void turnTempo(Song& sg, int delta, bool fine) {
		(void) fine;
		keepGesture(101, "TEMPO");
		if (deleteHeld) {  // (lot 0812B) Delete + TEMPO = RACK (116 detents from TEKNO before)
			sg.bpm = 0;
			askTempoNow(sg);
			say("TEMPO: RACK (the rack's)");
			return;
		}
		int b = sg.bpm;
		if (b < kTempoMin) {
			// (lot 0812B) up from RACK: the style's tempo first (it was 60)
			if (delta <= 0)
				return;
			sg.bpm = static_cast<uint16_t>(kStyleTempo[style < 0 || style >= kStyles ? 0 : style]);
			if (player.active() && player.state != Player::HOLD && &sg == &set.song[player.song < 0 ? 0 : player.song] && bpmNow > 1.f) {
				// it plays: from the tempo heard, not a jump to the style's
				const int now = static_cast<int>(bpmNow + 0.5f);
				sg.bpm = static_cast<uint16_t>(now < kTempoMin ? kTempoMin : (now > kTempoMax ? kTempoMax : now));
			}
			askTempoNow(sg);
			return;
		}
		b += delta;
		if (b < kTempoMin)
			b = 0;
		sg.bpm = static_cast<uint16_t>(b > kTempoMax ? kTempoMax : b);
		askTempoNow(sg);
	}

	// --- the device pages ---
	void devicePage(int q) {
		if (q == 0xFF || q == 0xFE)
			q = nav.open() ? (q == 0xFE ? prevPage() : nextPage()) : nav.reopen(kTabs);
		else if (q == 0xFD)
			q = 0;  // no FX tab
		nav.show(kTabs, q);
		devPage = nav.shown;
	}
	int nextPage() const {
		int t = kTabs.tabOf(nav.shown);
		int sub = kTabs.subOf(nav.shown);
		return kTabs.page(t, (sub + 1) % kTabs.pages[t]);
	}
	int prevPage() const {
		int t = kTabs.tabOf(nav.shown);
		int sub = kTabs.subOf(nav.shown);
		return kTabs.page(t, (sub + kTabs.pages[t] - 1) % kTabs.pages[t]);
	}

	// --- the events ---
	void releaseAll() {
		heldPad = -1;
		deleteHeld = dupHeld = selectHeld = false;
		dupFrom = dupSongFrom = -1;
	}
	void onEvent(const PushEvent& e, const Ctx& c) {
		using T = PushEvent::Type;
		switch (e.type) {
			case T::Button:
				buttonEvent(e, c);
				break;
			case T::PadDown: {
				int i = padSection(e.row, e.col);
				if (deleteHeld) {
					if (cur().valid(i)) {
						{
							char w[8];
							std::snprintf(w, sizeof(w), "%d", i + 1);
							keep("section %s removed", w);  // (v10) was given "" for its number
						}
						cur().erase(i);
						shiftPlayer(i, -1);
						if (cur().empty() && player.song == song)
							stopSong();
						clampSel();
						say("SECTION %d removed (Undo = back)", i + 1);
					}
					return;
				}
				if (dupHeld) {
					if (dupFrom < 0) {
						if (cur().valid(i)) {
							dupFrom = i;
							say("SEC %d: press where it goes", i + 1);
						}
						else
							say("SECTION %d: empty, no copy", i + 1);  // (uifin)
					}
					else if (i <= cur().count && cur().count < kSections) {
						keep("section copied");
						Section x = cur().s[dupFrom];
						if (cur().valid(i))
							cur().s[i] = x;
						else
							cur().insert(cur().count, x);
						sel = i;
						say("SECTION %d = a copy of %d", i + 1, dupFrom + 1);
					}
					else if (cur().count >= kSections)  // (uifin) said why nothing came
						say("SONG FULL: %d sections", kSections);
					else
						say("SECTION %d: the next free is %d", i + 1, cur().count + 1);
					return;
				}
				if (i == cur().count && i < kSections) {  // the pad after the last: a new section
					insertAtEnd();
					return;
				}
				if (!cur().valid(i))
					return;
				sel = i;
				if (selectHeld) {  // (lot 0812B) Select + pad: edited only, the song goes on
					say("SECTION %d edited (no jump)", i + 1);
					return;
				}
				heldPad = i;
				heldTurned = false;
				heldTime = 0.f;
				if (c.shift) {
					sectionTap(i, c);
					heldTurned = true;  // done: the release does nothing
				}
				break;
			}
			case T::PadUp: {
				int i = padSection(e.row, e.col);
				if (i == heldPad) {
					if (!heldTurned && heldTime < kHoldEdit)
						sectionTap(i, c);
					else if (!heldTurned)
						say("SECTION %d edited (held: no jump)", i + 1);
					heldPad = -1;
				}
				break;
			}
			case T::Encoder: {
				int enc = static_cast<int>(e.encoder);
				if (enc < 0 || enc >= push::kEncoders || e.delta == 0)
					return;
				if (heldPad >= 0)
					heldTurned = true;
				encoder(enc, e.delta, c.shift);
				break;
			}
			case T::EncoderTouch:
				if (!e.down)
					undo.endGesture(-1);
				break;
			case T::StripTouch:
				if (e.down)
					say("STRIP: nothing on SENTIER");  // (corrjeu)
				break;
			case T::LowerButton:
				if (!e.down)
					return;
				if (nav.open()) {
					if (nav.press(kTabs, e.index))
						devPage = nav.shown;
					else if (e.index != 5 && e.index != 6)  // (corrjeu)
						say("Lower 6 = SECTION, 7 = SONG");
					return;
				}
				lowerPress(e.index, c);
				break;
			case T::SceneButton: {
				if (!e.down)
					return;
				int i = page * push::kSceneButtons + e.index;
				if (deleteHeld) {
					if (!set.song[i].empty()) {
						keep("%s cleared", songLabel(i).s);
						if (player.song == i)
							stopSong();
						set.song[i].clear();
						anchor[i].clear();  // (v6, S18)
						anchorDerived[i] = 0;
						clampSel();
						say("%s cleared (Undo = back)", songLabel(i).s);
					}
					return;
				}
				if (dupHeld) {
					if (dupSongFrom < 0)
						dupSongFrom = i;
					else if (dupSongFrom != i) {
						keep("song copied");
						set.song[i] = set.song[dupSongFrom];
						anchorDerived[i] = anchorDerived[dupSongFrom];
						anchor[i] = anchor[dupSongFrom];  // (v6, S18) the copy's anchor is its source's
						say("%s = a copy of %s", songLabel(i).s, songLabel(dupSongFrom).s);
					}
					return;
				}
				songTap(i, c);
				break;
			}
			default:
				break;
		}
	}
	void insertAtEnd() {
		keep("section added");
		Section x;
		if (cur().count > 0) {  // the next scene, as long: not its OUT, FILL, JUMP, CHANCE
			const Section& last = cur().s[cur().count - 1];
			x.scene = static_cast<int8_t>(last.scene >= 0 && last.scene < 31 ? last.scene + 1 : last.scene);
			x.bars = last.bars;
			x.reps = last.reps;
		}
		else {
			int p = core::SongLink::get().playing.load(std::memory_order_relaxed);
			x.scene = static_cast<int8_t>(p >= 0 ? p : 0);
		}
		x.kind = K_NONE;
		cur().insert(cur().count, x);
		sel = cur().count - 1;
		say("SEC %d added: turn SCENE", sel + 1);
	}
	void lowerPress(int i, const Ctx& c) {
		switch (i) {
			case L_PLAY: playPress(c); break;
			case L_PREV: stepSection(-1, c); break;
			case L_NEXT: stepSection(1, c); break;
			case L_LOOP:
				player.loop = !player.loop;
				// (v6, S10) the next section asked already (a long BUILD): it is
				// called back, the section that plays goes round (LOOP was dead
				// until that section landed).
				if (player.loop && player.playing() && player.pendSection >= 0 && player.song >= 0
				    && !(player.pendSong == player.song && player.pendSection == player.section) && set.song[player.song].valid(player.section)) {
					player.pendSong = player.song;
					player.pendSection = player.section;
					player.jump = player.jumpSong = -1;
					player.jumpLate = false;
					int sc = set.song[player.song].s[player.section].scene;
					if (sc >= 0) {
						core::SongLink::get().ask(sc, 0, 1, false, false);
						player.askedScene = sc;
						player.askedKind = K_NONE;
					}
				}
				// LOOP off with this section asked again: called back, the real next
				// one is asked with the bars that are left (it went round once more).
				else if (!player.loop && player.playing() && player.pendSection >= 0 && player.pendSong == player.song
				         && player.pendSection == player.section) {
					player.pendSong = player.pendSection = -1;
					player.pendBar = -1;
					renewReady(player.section);
					Out o;
					player.onBar(set, player.lastBar, o);
					send(o);
				}
				say(player.loop ? "LOOP: this section goes round" : "LOOP off: the song goes on");
				break;
			case L_REC: recPress(c); break;
			case L_INSERT: insertPress(); break;
			case L_CLEAR:  // (lot 0812) under guard, as every other emptying: Delete + CLEAR (alone it stopped the song live)
				if (deleteHeld)
					clearPress();
				else if (!cur().empty())
					say("CLEAR: Delete + CLEAR to empty");
				break;
			case L_RESTART: restartPress(c); break;
		}
	}
	// --- (lot 1212 jointures, ANALYSE_1212 chaine M1) REC SONG ---
	/// Shift + REC (Shift + Record): Core opens a file named for the song; the
	/// song starts from section 1 on the next bar line (stopped: with Play) and
	/// is recorded from that bar to its end (STOP: the clock stops, the tail
	/// rings into the file; LOOP: one round; NEXT: up to the next song).
	/// Again: the file ends on the next bar line.
	void recSongPress(const Ctx& c) {
		core::SongLink& link = core::SongLink::get();
		if (recSong) {
			link.recSongEnd(c.running ? barOf(c) + 1 : 0, false);
			recSong = false;
			say("REC SONG: ends on the next bar");
			return;
		}
		if (cur().empty()) {
			say("%s empty: Shift+New=GEN", songLabel(song).s);
			return;
		}
		if (otherPlays(c))
			return;
		const float bpm = cur().bpm >= kTempoMin ? static_cast<float>(cur().bpm) : bpmNow;
		link.askRecSong(songLabel(song).s, bpm);
		recSong = true;
		recSongIdx = song;
		recSongStarted = false;
		Out o;
		if (c.running)
			player.jumpTo(set, song, 0, false, true, barOf(c), o);
		else
			player.start(set, song, 0, false, barOf(c), o);
		send(o);
		say(c.running ? "REC SONG %s: next bar" : "REC SONG %s: press Play", songLabel(song).s);
	}
	/// The song moved (send()): the file starts on section 1's first bar, ends
	/// with the song (its end, one round, another song).
	void recSongFollow(const Out& o) {
		core::SongLink& link = core::SongLink::get();
		if (o.sectionStarted && player.song == recSongIdx && player.section == 0) {
			if (!recSongStarted) {
				recSongStarted = true;
				link.recSongGo(player.startBar);
			}
			else {  // round again: one round is the song
				link.recSongEnd(player.startBar, false);
				recSong = false;
				say("REC SONG: one round, file kept");
			}
			return;
		}
		if (!recSongStarted)
			return;
		if (o.songEnded) {
			link.recSongEnd(player.lastBar, true);
			recSong = false;
			say("REC SONG: the end, tail to -60 dB");
		}
		else if (o.songChanged && player.song != recSongIdx) {
			link.recSongEnd(player.startBar, false);
			recSong = false;
			say("REC SONG: next song, file kept");
		}
	}
	/// HOLD, the song stopped: the file ends on the next bar line.
	void recSongCut() {
		if (!recSong)
			return;
		core::SongLink::get().recSongEnd(player.lastBar >= 0 ? player.lastBar + 1 : 0, false);
		recSong = false;
	}
	void recPress(const Ctx& c) {
		if (c.shift) {  // (lot 1212 jointures) Shift + REC = REC SONG
			recSongPress(c);
			return;
		}
		if (rec) {
			int64_t bar = recBar + 8;
			if (c.running) {  // the nearest bar line
				bar = barOf(c);
				if (c.tick >= 0 && core::meter::nextBar(c.tick) - c.tick <= core::meter::ticksPerBar() / 2)
					bar++;
			}
			recStop(bar);
		}
		else
			recStart(c);
	}
	void buttonEvent(const PushEvent& e, const Ctx& c) {
		switch (e.button) {
			case Button::Record:  // (lot 0812B) the red button = REC (the module says RecordMode::Own)
				if (e.down)
					recPress(c);
				break;
			case Button::Select:
				selectHeld = e.down;
				break;
			case Button::Delete:
				deleteHeld = e.down;
				if (e.down)
					delNewUsed = false;
				break;
			case Button::Duplicate:
				dupHeld = e.down;
				if (!e.down)
					dupFrom = dupSongFrom = -1;
				break;
			case Button::Undo:
				if (e.down)
					undoPress(c.shift);
				break;
			case Button::New:
				if (!e.down)
					return;
				if (deleteHeld) {
					delNewUsed = true;
					anchorPress();
				}
				else if (c.shift)
					genPress();
				else
					mutatePress();
				break;
			case Button::OctaveDown:
			case Button::OctaveUp:
				if (e.down) {
					page += e.button == Button::OctaveUp ? 1 : -1;
					page = page < 0 ? 0 : (page > 3 ? 3 : page);
					say("SONGS: page %c (%c1-%c8)", 'A' + page, 'A' + page, 'A' + page);
				}
				break;
			case Button::Note:
			case Button::Clip:
			case Button::Track:
				if (e.down)
					devicePage(0);
				if (e.down && e.button == Button::Clip)  // (corrjeu)
					say("CLIP: as Note, pads = sections");
				break;
			default:
				break;
		}
	}
	bool delNewUsed = false;

	// --- the display, the pads, the LEDs ---
	// (v6, S16) The song's name, a letter at a time (it was GEN's only).
	static constexpr const char* kNameChars = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_+!#";
	int nameAt = 0;  // the letter the NAME encoders edit
	void stepNameChar(Song& sg, int d) {
		char buf[kNameLen + 1];
		std::snprintf(buf, sizeof(buf), "%-*s", kNameLen, sg.name);
		int n = static_cast<int>(std::strlen(kNameChars));
		char c = buf[nameAt];
		if (c >= 'a' && c <= 'z')
			c = static_cast<char>(c - 'a' + 'A');
		const char* p = std::strchr(kNameChars, c);
		int i = p && c ? static_cast<int>(p - kNameChars) : 0;
		i = (i + d + n) % n;
		buf[nameAt] = kNameChars[i];
		int e = kNameLen;
		while (e > 0 && buf[e - 1] == ' ')
			e--;
		buf[e] = 0;
		std::snprintf(sg.name, sizeof(sg.name), "%s", buf);
	}
	void encoderText(int enc, char* name, size_t ns, char* value, size_t vs) const {
		name[0] = value[0] = 0;
		int pg = encPage();
		const Song& sg = cur();
		if (pg == kPageGen) {
			if (enc == 0) {
				std::snprintf(name, ns, "%s", core::families::styleFamily(kStyleNames[style]));
				std::snprintf(value, vs, "%s", kStyleNames[style]);
			}
			else if (enc == kGenMutateEnc) {
				std::snprintf(name, ns, "MUTATE");
				std::snprintf(value, vs, "%d%%", static_cast<int>(mutateAmount * 100.f + 0.5f));
			}
			else if (enc == kGenRangeEnc) {  // (lot 0812I session2)
				std::snprintf(name, ns, "Scenes");
				std::snprintf(value, vs, "%s", kGenRangeNames[genRange >= 0 && genRange < kGenRanges ? genRange : 0]);
			}
			else if (enc == kGenLengthEnc) {
				std::snprintf(name, ns, "LENGTH");
				std::snprintf(value, vs, "%s", kGenLengthNames[genLength >= 0 && genLength < kGenLengths ? genLength : 0]);
			}
			else if (enc == kGenDeriveEnc) {  // (lot 1212 jointures)
				std::snprintf(name, ns, "Derive");
				std::snprintf(value, vs, "%s", derive ? "on" : "off");
			}
			else if (enc == kGenTempoEnc) {  // (corr genres, G32 / T41)
				std::snprintf(name, ns, "Tempo");
				const int g = styleFromRack();  // (corr2 genres, N7) the genre's tempo, AUTO
				const int bpm = g >= 0 && core::rackgen::genreTempo(g) > 0 ? core::rackgen::genreTempo(g) : kStyleTempo[style];
				if (genTempoStyle)
					std::snprintf(value, vs, "STY %d", bpm);
				else if (genTempoAuto)
					std::snprintf(value, vs, g >= 0 ? "AUTO %d" : "AUTO", bpm);
				else
					std::snprintf(value, vs, "RACK");
			}
			return;
		}
		if (pg == kPageVary && (enc == 3 || enc == 4)) {  // (corr genres, G35) SCENE, BARS
			if (!sg.valid(sel)) {
				if (enc == 3) {
					std::snprintf(name, ns, "Scene");
					std::snprintf(value, vs, "pad+");
				}
				return;
			}
			const Section& x = sg.s[sel];
			if (enc == 3) {
				std::snprintf(name, ns, "Scene");
				sceneTag(x.scene, value, vs);
			}
			else {
				std::snprintf(name, ns, "BARS");
				std::snprintf(value, vs, "%d", x.bars);
			}
			return;
		}
		if (pg == kPageVary && enc < 6) {  // (lot 1212 jointures)
			if (!sg.valid(sel)) {  // (corr genres, G35) an empty song: the page says how to fill it
				if (enc == 0) {
					std::snprintf(name, ns, "Out");
					std::snprintf(value, vs, "pad+");
				}
				return;
			}
			if (enc == 5) {  // (lot2012 core2) JUMP
				const Section& j = sg.s[sel];
				std::snprintf(name, ns, "JUMP");
				if (j.jumpTo >= 0)
					std::snprintf(value, vs, "S%d x%d", j.jumpTo + 1, j.jumpTimes);
				else
					std::snprintf(value, vs, "--");
				return;
			}
			if (enc > 2)
				return;
			const Section& x = sg.s[sel];
			if (enc == 0) {
				std::snprintf(name, ns, "Out");
				std::snprintf(value, vs, "%s", kOutNames[x.out < kOuts ? x.out : 0]);
			}
			else if (enc == 1) {
				std::snprintf(name, ns, "WHEN");
				std::snprintf(value, vs, "%s", x.out == OUT_NONE ? "--" : kMuteWhenNames[x.outWhen < kVaryWhens ? x.outWhen : 0]);
			}
			else {
				std::snprintf(name, ns, "FILL");
				std::snprintf(value, vs, "%s", kFillNames[x.fill < kVaryWhens ? x.fill : 0]);
			}
			return;
		}
		if (pg == kPageSong || enc >= 6) {
			int k = pg == kPageSong ? enc : enc - 6;
			if (k == 0) {
				std::snprintf(name, ns, "End");
				std::snprintf(value, vs, "%s", kEndNames[sg.end < kEnds ? sg.end : 0]);
			}
			else if (k == 1) {
				std::snprintf(name, ns, "Tempo");
				if (sg.bpm >= kTempoMin)
					std::snprintf(value, vs, "%d", sg.bpm);
				else
					std::snprintf(value, vs, "RACK");
			}
			else if (pg == kPageSong && k == 2) {
				std::snprintf(name, ns, "LENGTH");
				std::snprintf(value, vs, sg.totalBars() < 1000 ? "%d bars" : "%d", sg.totalBars());  // (v10) 8 characters
			}
			else if (pg == kPageSong && k == 3) {
				std::snprintf(name, ns, "Section");
				std::snprintf(value, vs, "%d", sg.count);
			}
			else if (pg == kPageSong && k == 4) {
				std::snprintf(name, ns, "Name %d", nameAt + 1);
				std::snprintf(value, vs, "%s", sg.name[0] ? sg.name : "-");
			}
			else if (pg == kPageSong && k == 5) {
				char c = nameAt < static_cast<int>(std::strlen(sg.name)) ? sg.name[nameAt] : ' ';
				std::snprintf(name, ns, "Letter");
				std::snprintf(value, vs, "%c", c == ' ' ? '_' : c);
			}
			else if (pg == kPageSong && k == 7 && sg.valid(sel)) {  // (lot 2512, machines)
				std::snprintf(name, ns, sel < 9 ? "S%d Odds" : "S%dOdds", sel + 1);
				std::snprintf(value, vs, "%d%%", sg.s[sel].chance);
			}
			return;
		}
		if (!sg.valid(sel)) {
			if (enc == 0) {
				std::snprintf(name, ns, "Scene");
				std::snprintf(value, vs, "pad+");
			}
			return;
		}
		const Section& x = sg.s[sel];
		switch (enc) {
			case 0:
				std::snprintf(name, ns, "Scene");
				sceneTag(x.scene, value, vs);
				break;
			case 1:
				std::snprintf(name, ns, "BARS");
				std::snprintf(value, vs, "%d", x.bars);
				break;
			case 2:
				std::snprintf(name, ns, "REPEAT");
				std::snprintf(value, vs, "x%d", x.reps);
				break;
			case 3:
				std::snprintf(name, ns, "TRANSIT");
				std::snprintf(value, vs, "%s", kKindNames[x.kind < kKinds ? x.kind : 0]);
				break;
			case 4:
				std::snprintf(name, ns, "OVER");
				if (x.kind == K_NONE)
					std::snprintf(value, vs, "--");
				else
					std::snprintf(value, vs, "%d bar%s", x.transBars(), x.transBars() == 1 ? "" : "s");
				break;
			case 5:
				std::snprintf(name, ns, "CURVE");
				std::snprintf(value, vs, x.kind == K_BUILD || x.kind == K_BREAKDOWN ? (x.curve ? "ENERGY" : "off") : "--");
				break;
		}
	}
	/// (corr genres, G30) The bars before the song chosen by hand lands (-1:
	/// none waits): the end of the section that plays, or of the one asked.
	int songWait(int64_t nowBar) const {
		if (!player.playing() || player.song < 0 || !set.song[player.song].valid(player.section))
			return -1;
		int64_t at = -1;
		if (player.pendSong >= 0 && player.pendSong != player.song)
			at = player.pendBar;
		else if (player.jumpSong >= 0 && player.jumpSong != player.song) {
			if (player.jumpLate && player.pendSection >= 0 && set.song[player.pendSong].valid(player.pendSection))
				at = player.pendBar + set.song[player.pendSong].s[player.pendSection].total();
			else
				at = player.startBar + set.song[player.song].s[player.section].total();
		}
		if (at < 0)
			return -1;
		const int64_t n = at - nowBar;
		return n < 0 ? 0 : static_cast<int>(n);
	}
	/// (corr genres, G30) `bars` as minutes at the tempo that plays: "1:15".
	void clockText(int bars, char* out, size_t size) const {
		const Song* ps = player.song >= 0 ? &set.song[player.song] : nullptr;
		const float bpm = ps && ps->bpm >= kTempoMin ? static_cast<float>(ps->bpm) : (bpmNow > 1.f ? bpmNow : 120.f);
		const int sec = static_cast<int>(static_cast<float>(bars < 0 ? 0 : bars) * (60.f * barQuarters()) / bpm + 0.5f);  // (lot2012 mesure) the rack's bar
		std::snprintf(out, size, "%d:%02d", sec / 60, sec % 60);
	}
	void render(core::Canvas& cv, const Ctx& c) const {
		// Line 1: the header, then where the song is.
		char ed[24], where[16], badges[24];
		std::snprintf(ed, sizeof(ed), "%c%d %s", 'A' + song / 8, song % 8 + 1, cur().name[0] ? cur().name : "");
		if (devPage > 0)
			kTabs.title(devPage, where, sizeof(where));
		else
			std::snprintf(where, sizeof(where), "SEC %d", cur().empty() ? 0 : sel + 1);
		const char* st = player.state == Player::PLAY ? "PLAY" : player.state == Player::ARMED ? "ARMED" : player.state == Player::HOLD ? "HOLD" : "";
		std::snprintf(badges, sizeof(badges), "%s%s%s%s", st, player.loop ? " LOOP" : "", rec ? " REC" : "", recSong ? " SONGREC" : "");
		core::header(cv, "SENTIER", ed, where, badges);
		char pos[48] = "";
		int inSec = 0, pass = 0, inPass = 0;
		const int64_t nowBar = c.running ? barOf(c) : player.startBar;
		if (player.position(set, nowBar, inSec, pass, inPass)) {
			const Section& x = set.song[player.song].s[player.section];
			// (corr genres, G30) A song waits: "A2 in 47 bars" and its time; else
			// where the song is, then its time played / left ("3:12 -17:18").
			char t1[12], t2[12], tw[12];
			const int wait = songWait(nowBar);
			const Song& ps = set.song[player.song];
			const int done = ps.barOf(player.section) + inSec;
			clockText(done, t1, sizeof(t1));
			clockText(ps.totalBars() - done, t2, sizeof(t2));
			if (wait >= 0) {
				clockText(wait, tw, sizeof(tw));
				const int to = player.pendSong >= 0 && player.pendSong != player.song ? player.pendSong : player.jumpSong;
				char l[24], r[24];
				std::snprintf(l, sizeof(l), "%c%d in %d bar%s", 'A' + to / 8, to % 8 + 1, wait, wait == 1 ? "" : "s");
				std::snprintf(r, sizeof(r), "(%s) -%s", tw, t2);
				std::snprintf(pos, sizeof(pos), "%-17.17s %.16s", l, r);
			}
			else {
				char l[24], r[24];
				std::snprintf(l, sizeof(l), "%c%d:%d/%d bar %d/%d", 'A' + player.song / 8, player.song % 8 + 1, player.section + 1, ps.count, inPass + 1,
				              x.bars);
				std::snprintf(r, sizeof(r), "x%d/%d %s -%s", pass + 1, x.reps, t1, t2);
				std::snprintf(pos, sizeof(pos), "%-17.17s %.16s", l, r);
			}
		}
		else if (cur().empty())
			std::snprintf(pos, sizeof(pos), "empty: REC, or Shift+New=GEN");
		else
			std::snprintf(pos, sizeof(pos), "%d sections, %d bars", cur().count, cur().totalBars());
		core::fenceFit(pos, sizeof(pos), 34);  // (corr2 surface, S14) no word on the slot ("184 b|ars")
		cv.setBlock(0, 2, pos);
		cv.setBlock(0, 3, std::strlen(pos) > 17 ? pos + 17 : "");
		// Lines 2-3: the encoders.
		for (int e = 0; e < push::kEncoders; e++) {
			char n[16], v[16];
			encoderText(e, n, sizeof(n), v, sizeof(v));
			cv.setColumn(1, e, n);
			cv.setColumn(2, e, v);
		}
		// Line 4 and the row: the tabs (a page up), else the lower row.
		if (devPage > 0) {
			core::drawTabs(cv, kTabs, devPage);
			core::tabsLine(cv, kTabs, devPage);
		}
		else {
			core::rowLine(cv, kLowerNames);
			for (int i = 0; i < kLowers; i++) {
				ButtonColor col = ButtonColor::Yellow;
				Led led = Led::Dim;
				if (i == L_PLAY) {
					col = player.state == Player::HOLD ? ButtonColor::Amber : ButtonColor::Green;
					led = player.state == Player::PLAY || player.state == Player::ARMED ? Led::Full : (player.state == Player::HOLD ? Led::Full : Led::Dim);
				}
				else if (i == L_LOOP)
					led = player.loop ? Led::Full : Led::Dim;
				else if (i == L_REC) {
					col = ButtonColor::Red;
					led = rec ? Led::Full : Led::Dim;
				}
				// (v10) <SEC, SEC> and RESTART act on the song that plays: lit while one plays
				else if ((i == L_PREV || i == L_NEXT || i == L_RESTART) && cur().empty() && !player.active())
					led = Led::Off;
				else if (i == L_CLEAR && cur().empty())
					led = Led::Off;
				cv.setLower(i, col, led);
			}
		}
		// The pads: the sections.
		const Song& sg = cur();
		bool here = player.song == song && player.active();
		for (int i = 0; i < kSections; i++) {
			int row, col;
			sectionPad(i, row, col);
			if (i < sg.count) {
				PushColor hue = pageHue(sg.s[i].scene);
				bool playingIt = here && player.section == i && player.state == Player::PLAY;
				bool asked = player.pendSection == i && player.pendSong == song;
				if (playingIt)
					cv.setPad(row, col, push::light(hue), PadAnim::PulseBeat, hue);
				else if (asked)
					cv.setPad(row, col, hue, PadAnim::BlinkBeat, push::dark(hue));
				else if (i == sel)
					cv.setPad(row, col, push::light(hue));
				else if (here && player.section == i)
					cv.setPad(row, col, hue);  // HOLD / ARMED on it
				else
					cv.setPad(row, col, push::dim(hue));
			}
			else if (i == sg.count)
				cv.setPad(row, col, rec ? PushColor::RedDim : PushColor::DarkGrey);
			else
				cv.setPad(row, col, PushColor::Off);
		}
		// The scene buttons: the songs of the page.
		for (int b = 0; b < push::kSceneButtons; b++) {
			int i = page * push::kSceneButtons + b;
			bool full = !set.song[i].empty();
			if (player.active() && player.song == i)
				cv.setScene(b, ButtonColor::Green, Led::Full);
			else if (player.jumpSong == i || player.pendSong == i)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else if (i == song)
				cv.setScene(b, ButtonColor::Amber, Led::Full);
			else
				cv.setScene(b, ButtonColor::Yellow, full ? Led::Dim : Led::Off);
		}
		cv.setButton(Button::New, Led::Dim);
		cv.setButton(Button::Record, rec ? Led::Full : Led::Dim);  // (lot 0812B) Record = REC
		cv.setButton(Button::Undo, undo.canUndo() ? Led::Dim : Led::Off);
		cv.setButton(Button::Delete, Led::Dim);
		cv.setButton(Button::Duplicate, Led::Dim);
		cv.setButton(Button::OctaveDown, page > 0 ? Led::Dim : Led::Off);
		cv.setButton(Button::OctaveUp, page < 3 ? Led::Dim : Led::Off);
	}
	void legend(core::Legend& l, bool shiftLayer) const {
		if (devPage == 0) {
			for (int i = 0; i < kLowers; i++)
				l.setLower(i, kLowerNames[i]);
			if (shiftLayer) {
				l.setLower(L_PLAY, "PLAY SEL");
				l.setLower(L_PREV, "<SEC NOW");
				l.setLower(L_NEXT, "SEC> NOW");
				l.setLower(L_RESTART, "TOP NOW");
			}
		}
		l.sceneCompact = true;
		if (shiftLayer)
			l.setHint("Shift+pad=section NOW  Shift+song=next bar  Shift+New=GEN %s", kStyleNames[style]);
		else
			l.setHint("pad=sec next bar  hold=edit  song=after this one  Oct-/+=pages");
		l.setHint2("Del+pad=remove Dup+2 pads=copy New=MUTATE Del+New=back Dev=SONG");
	}

	// --- the panel's asks (the mouse, UI thread -> the audio thread) ---
	enum EditOp : uint8_t {
		E_SELECT, E_SCENE, E_BARS, E_REPS, E_KIND, E_TLEN, E_CURVE, E_INSERT, E_REMOVE, E_JUMP, E_SONG, E_END, E_TEMPO,
		E_STYLE, E_GEN, E_MUTATE, E_ANCHOR, E_CLEARSONG, E_LOWER, E_UNDO,
		E_DOUBLE, E_SPLIT, E_ADD, E_COPYSONG, E_PASTESONG, E_NAME,  // (app) the buttons of its page
		E_SET, E_TUNE, E_MOVE, E_PUT, E_STOP, kEditOps  // (app) what its page draws, by hand
	};
	enum Tune : uint8_t { T_STYLE, T_LENGTH, T_TEMPO, T_RANGE, T_DERIVE, T_MUTATE, T_END, T_BPM, kTunes };  // E_TUNE: which
	struct Edit {
		uint8_t op = E_SELECT;
		int8_t song = 0;
		int8_t section = 0;
		int16_t value = 0;
		char text[kNameLen + 1] = {};  // (app) E_NAME
		uint8_t field = 0;             // (app) E_SET: which number of the section, in their order; E_TUNE
		uint64_t gesture = 0;
	};
	uint64_t lastDrag = 0;
	unsigned dragStamp = 0;
	/// (app) The song copied from its page, with what Back to the anchor brings back.
	Song clip, clipAnchor;
	int clipDerived = 0;
	/// One ask of the panel, with the same Undo and words as the Push.
	void applyEdit(const Edit& e, const Ctx& c) {
		if (e.song >= 0 && e.song < kSongs && e.op != E_LOWER)
			song = e.song;
		Song& sg = cur();
		bool valid = sg.valid(e.section);
		static const char* const kWhat[] = {"select", "SCENE", "BARS", "REPEAT", "TRANSIT", "OVER", "CURVE"};
		switch (e.op) {
			case E_SELECT:
				if (valid)
					sel = e.section;
				clampSel();
				break;
			case E_SCENE:
			case E_BARS:
			case E_REPS:
			case E_KIND:
			case E_TLEN:
			case E_CURVE: {
				if (!valid)
					return;
				keep("%s (panel)", kWhat[e.op]);
				Section& x = sg.s[e.section];
				sel = e.section;
				if (e.op == E_SCENE)
					x.scene = static_cast<int8_t>(e.value);
				else if (e.op == E_BARS)
					x.bars = static_cast<uint8_t>(e.value < 1 ? 1 : (e.value > kBarsMax ? kBarsMax : e.value));  // (v10) clamped before the cast (300 gave 44)
				else if (e.op == E_REPS)
					x.reps = static_cast<uint8_t>(e.value < 1 ? 1 : (e.value > kRepsMax ? kRepsMax : e.value));
				else if (e.op == E_KIND)
					x.kind = static_cast<uint8_t>(e.value);
				else if (e.op == E_TLEN)
					x.tlen = static_cast<uint8_t>(e.value);
				else
					x.curve = e.value ? 1 : 0;
				x.sanitize();
				break;
			}
			case E_INSERT:
				sel = valid ? e.section : (sg.count > 0 ? sg.count - 1 : 0);
				insertPress();
				break;
			case E_REMOVE:
				if (valid) {
					keep("section removed");
					sg.erase(e.section);
					// (v10) as Delete + pad: the player's indices follow (it skipped a section)
					shiftPlayer(e.section, -1);
					if (sg.empty() && player.song == song)
						stopSong();
					clampSel();
					say("SECTION %d removed (Undo = back)", e.section + 1);
				}
				break;
			case E_JUMP:
				if (valid) {
					Ctx cc = c;
					cc.shift = e.value != 0;
					sel = e.section;
					sectionTap(e.section, cc);
				}
				break;
			case E_SONG:
				songTap(e.song, c);
				break;
			case E_END:
				keep("END");
				sg.end = static_cast<uint8_t>(e.value >= 0 && e.value < kEnds ? e.value : 0);
				break;
			case E_TEMPO:
				keep("TEMPO");
				sg.bpm = static_cast<uint16_t>(e.value >= kTempoMin && e.value <= kTempoMax ? e.value : 0);
				askTempoNow(sg);
				break;
			case E_STYLE:
				style = e.value >= 0 && e.value < kStyles ? e.value : 0;
				break;
			case E_GEN:
				if (e.value >= 0 && e.value < kStyles)
					style = e.value;
				if (e.section > 0)  // (app) an example of the help: the same song each time
					dice = 0x9E3779B9u * static_cast<uint32_t>(e.section);
				genPress();
				break;
			case E_MUTATE: mutatePress(); break;
			case E_ANCHOR: anchorPress(); break;
			case E_CLEARSONG: clearPress(); break;
			case E_UNDO: undoPress(e.value != 0); break;  // (app)
			case E_DOUBLE: {
				if (!valid)
					return;
				Section& x = sg.s[e.section];
				const bool bars = x.bars * 2 <= kBarsMax;
				if (!bars && x.reps * 2 > kRepsMax) {
					say("SECTION %d: as long as it goes", e.section + 1);
					return;
				}
				keep("section doubled");
				sel = e.section;
				if (bars)
					x.bars = static_cast<uint8_t>(x.bars * 2);
				else
					x.reps = static_cast<uint8_t>(x.reps * 2);
				say("SECTION %d: %d bars", e.section + 1, x.total());
				break;
			}
			case E_SPLIT: {
				// Two sections that sound as the one did: how it came in stays with the first, what it did at its end goes with the second.
				if (!valid)
					return;
				Section a = sg.s[e.section], b = a;
				if (a.reps < 2 && a.bars < 2) {
					say("SECTION %d: one bar, no less", e.section + 1);
					return;
				}
				if (sg.count >= kSections) {
					say("64 sections, the most");
					return;
				}
				if (a.chance < 100) {  // each half would be drawn on its own
					say("SECTION %d: %d%% of the times, not cut", e.section + 1, a.chance);
					return;
				}
				keep("section cut in two");
				if (a.reps > 1) {
					b.reps = static_cast<uint8_t>(a.reps / 2);
					a.reps = static_cast<uint8_t>(a.reps - b.reps);
				}
				else {
					b.bars = static_cast<uint8_t>(a.bars - a.bars / 2);
					a.bars = static_cast<uint8_t>(a.bars / 2);
				}
				a.fill = 0;
				if (a.outWhen) {
					a.out = OUT_NONE;
					a.outWhen = 0;
				}
				a.jumpTo = -1;
				a.jumpTimes = 1;
				b.kind = K_NONE;
				b.curve = 0;
				sg.s[e.section] = a;
				sg.insert(e.section + 1, b);
				shiftPlayer(e.section + 1, 1);
				sel = e.section;
				if (player.song == song) {
					player.jumped[e.section + 1] = player.jumped[e.section];
					player.jumped[e.section] = 0;
					if (player.playing() && player.section == e.section && barOf(c) - player.startBar >= a.total()) {  // it plays its second half
						player.startBar += a.total();
						player.section = e.section + 1;
					}
				}
				say("SECTION %d cut in two", e.section + 1);
				break;
			}
			case E_ADD: {
				if (sg.count >= kSections) {
					say("64 sections, the most");
					return;
				}
				sel = valid ? e.section : (sg.count > 0 ? sg.count - 1 : 0);
				const bool first = sg.empty();
				insertPress();  // its own entry of Undo
				if (!first) {
					Section x;
					x.scene = sg.s[sel].scene;
					sg.s[sel] = x;  // 8 bars of that scene, nothing else
					say("SECTION %d: 8 bars", sel + 1);
				}
				break;
			}
			case E_COPYSONG:
				clip = sg;
				clipAnchor = anchor[song];
				clipDerived = anchorDerived[song];
				say("%s copied", songLabel(song).s);
				break;
			case E_PASTESONG: {
				if (clip.empty()) {
					say("no song copied");
					return;
				}
				keep("song pasted");
				const Song before = sg;
				sg = clip;
				anchor[song] = clipAnchor;
				anchorDerived[song] = clipDerived;
				if (player.active() && player.song == song)
					songUndone(song, before);  // the player goes on in the new one, as after an Undo
				clampSel();
				say("%s pasted (Undo = back)", songLabel(song).s);
				break;
			}
			case E_NAME:
				keep("song named");
				std::snprintf(sg.name, sizeof(sg.name), "%s", e.text);
				say("%s", songLabel(song).s);
				break;
			case E_SET: {  // a number of a section, turned: one entry of Undo a gesture, as the encoders
				static const char* const kNames[12] = {"SCENE", "BARS", "REPEAT", "TRANSIT", "OVER", "CURVE", "OUT", "WHEN", "FILL", "JUMP", "JUMP x", "CHANCE"};
				const bool firstBars = !sg.count && e.section == 0 && e.field == 1;
				if ((!valid && !firstBars) || e.field >= 12)
					return;
				// A mouse drag may span several draws or pause longer than the encoder timeout.
				if (e.gesture) {
					if (e.gesture != lastDrag || dragStamp != undo.serial)
						keep(kNames[e.field]);
					lastDrag = e.gesture;
					dragStamp = undo.serial;
				}
				else keepGesture(2000 + e.section * 16 + e.field, kNames[e.field]);
				if (firstBars) sg.insert(0, Section{});  // kept above, together with the turn
				sel = e.section;
				Section& x = sg.s[e.section];
				const int v = e.value < -1 ? -1 : (e.value > 127 ? 127 : e.value), u = v < 0 ? 0 : v;
				switch (e.field) {
					case 0: x.scene = static_cast<int8_t>(v); break;
					case 1: x.bars = static_cast<uint8_t>(u); break;
					case 2: x.reps = static_cast<uint8_t>(u); break;
					case 3: x.kind = static_cast<uint8_t>(u); break;
					case 4: x.tlen = static_cast<uint8_t>(u); break;
					case 5: x.curve = static_cast<uint8_t>(u); break;
					case 6: x.out = static_cast<uint8_t>(u); break;
					case 7: x.outWhen = static_cast<uint8_t>(u); break;
					case 8: x.fill = static_cast<uint8_t>(u); break;
					case 9: x.jumpTo = static_cast<int8_t>(v < sg.count ? v : -1); break;
					case 10: x.jumpTimes = static_cast<uint8_t>(u); break;
					default: x.chance = static_cast<uint8_t>(u); break;
				}
				x.sanitize();
				break;
			}
			case E_TUNE:
				switch (e.field) {
					case T_STYLE: style = e.value >= 0 && e.value < kStyles ? e.value : style; break;
					case T_LENGTH: genLength = e.value >= 0 && e.value < kGenLengths ? e.value : 0; break;
					case T_TEMPO:
						genTempoStyle = e.value == 2;
						genTempoAuto = e.value == 1;
						break;
					case T_RANGE: genRange = e.value >= 0 && e.value < kGenRanges ? e.value : 0; break;
					case T_DERIVE: derive = e.value != 0; break;
					case T_MUTATE: mutateAmount = static_cast<float>(e.value < 0 ? 0 : (e.value > 100 ? 100 : e.value)) * 0.01f; break;
					case T_END:
						keepGesture(100, "END");
						sg.end = static_cast<uint8_t>(e.value >= 0 && e.value < kEnds ? e.value : 0);
						break;
					case T_BPM:
						keepGesture(101, "TEMPO");
						sg.bpm = static_cast<uint16_t>(e.value >= kTempoMin && e.value <= kTempoMax ? e.value : 0);
						askTempoNow(sg);
						break;
					default: break;
				}
				break;
			case E_MOVE: {  // the section goes to place `value`: the JUMPs and the player follow it
				const int from = e.section, to = e.value;
				if (!valid || !sg.valid(to) || to == from)
					return;
				keep("section moved");
				const int step = from < to ? 1 : -1;
				const Section x = sg.s[from];
				for (int k = from; k != to; k += step)
					sg.s[k] = sg.s[k + step];
				sg.s[to] = x;
				for (int k = 0; k < sg.count; k++)
					if (sg.s[k].jumpTo >= 0)
						sg.s[k].jumpTo = static_cast<int8_t>(placeMoved(sg.s[k].jumpTo, from, to));
				playerMoved(song, from, to);
				sel = to;
				say("SECTION %d is now %d", from + 1, to + 1);
				break;
			}
			case E_PUT: {  // a section of 8 bars of scene `value`, at place `section`
				if (sg.count >= kSections) {
					say("64 sections, the most");
					return;
				}
				keep("section put in");
				Section x;
				x.scene = static_cast<int8_t>(e.value < -1 || e.value > 31 ? -1 : e.value);
				const int at = e.section < 0 ? 0 : (e.section > sg.count ? sg.count : e.section);
				sg.insert(at, x);
				shiftPlayer(at, 1);
				sel = at;
				say("SECTION %d: 8 bars", at + 1);
				break;
			}
			case E_STOP:
				stopSong();
				say("the song stops: the scenes are yours");
				break;
			case E_LOWER: {
				Ctx cc = c;
				cc.shift = e.section != 0;
				lowerPress(e.value, cc);
				break;
			}
			default: break;
		}
	}

	// --- the patch (text, no allocation: the module writes JSON from it) ---
	/// For the Rack module and the tests: a set loaded (old patches: nothing).
	void loaded() {
		for (Song& sg : set.song) {
			if (sg.count > kSections)
				sg.count = kSections;
			for (int i = 0; i < sg.count; i++)
				sg.s[i].sanitize();
			if (sg.end >= kEnds)
				sg.end = END_STOP;
			if (sg.bpm != 0 && (sg.bpm < kTempoMin || sg.bpm > kTempoMax))
				sg.bpm = 0;
			sg.name[kNameLen] = 0;
		}
		song = song < 0 || song >= kSongs ? 0 : song;
		page = song / push::kSceneButtons;
		clampSel();
		// (lot 0812I session2) A set recalled while a song plays (or waits on
		// HOLD): the song of the new set from its section 1 (the one it shows,
		// else the number that played, else its first), at the next sample
		// (process). Before (v6, S6), the player went on at the same number of
		// song and section, the middle of another song, or stopped.
		setArrivedSong = -1;
		if (player.active()) {
			int to = !set.song[song].empty() ? song
			         : player.song >= 0 && player.song < kSongs && !set.song[player.song].empty() ? player.song
			                                                                                     : set.nextFull(-1);
			if (to < 0)
				player.reset();
			else if (player.state == Player::HOLD) {
				player.song = to;  // PLAY again = that song from its section 1
				player.section = 0;
				player.pendSong = player.pendSection = -1;
				player.pendBar = -1;
				player.jump = player.jumpSong = -1;
			}
			else {
				player.pendSong = player.pendSection = -1;  // nothing of the old set lands
				player.pendBar = -1;
				player.jump = player.jumpSong = -1;
				player.loop = false;
				if (player.song < 0 || player.song >= kSongs || !set.song[player.song].valid(player.section >= 0 ? player.section : 0)) {
					player.song = to;  // sane until process() starts it
					player.section = 0;
				}
				setArrivedSong = to;
			}
		}
		undo.clear();
	}
};

}  // namespace pushsentier
