#pragma once
// (v3 SENTIER) The song mode: songs of sections, the player that walks them
// bar by bar, GEN and MUTATE of a song. Pure C++17, no Rack, nothing
// allocated (tests/test_sentier.cpp).
//
// A SECTION is a rack scene (A1-D8, or "--" = the scene stays) for BARS bars,
// played REPS times, entered by a TRANSITION of ORAGE's kinds (none, CUT,
// BUILD, BREAKDOWN, FADE) over 1-16 bars before its first bar, with the rack
// ENERGY curve or not. A SONG is up to 64 sections, its END (STOP: the last
// scene plays on; LOOP: from the first again; NEXT: the next song of the set)
// and its tempo (0 = the rack's). A SET is 32 songs.
//
// The PLAYER is told each bar line (onBar), the clock stopping (onStop), the
// hand (jump, hold, loop) and the rack scenes that land (Core's count). It
// says what to ask of Push Core: a scene on the next bar line (kind 0), a
// transition landing on a section's first bar, or a scene now.
#include "../../core/Shared.hpp"  // (lot2012 mesure) core::meter: the bars of a length in minutes
#include "../../core/RackGen.hpp"  // (corr2 genres) songGenre: the rack's genres
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace sentier {

constexpr int kSections = 64;
constexpr int kSongs = 32;
constexpr int kNameLen = 8;
constexpr int kBarsMax = 64;
constexpr int kRepsMax = 16;
constexpr int kTransLens = 5;
constexpr int kTransBars[kTransLens] = {1, 2, 4, 8, 16};
constexpr const char* kTransLenNames[kTransLens] = {"1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS"};
/// The kinds, as transition::Kind numbers them (core/Transition.hpp).
enum Kind : uint8_t { K_NONE = 0, K_BUILD = 1, K_CUT = 2, K_BREAKDOWN = 3, K_FADE = 4, kKinds = 5 };
constexpr const char* kKindNames[kKinds] = {"NONE", "BUILD", "CUT", "BREAKDWN", "FADE"};
/// (lot 2512, machines) EVOLVE = again, MUTATEd each time (the scenes in their order); FRESH =
/// a new song of its style every time, over the same scenes: a set that never ends.
enum End : uint8_t { END_STOP, END_LOOP, END_NEXT, END_EVOLVE, END_FRESH, kEnds };
constexpr const char* kEndNames[kEnds] = {"STOP", "LOOP", "NEXT", "EVOLVE", "FRESH"};
constexpr bool endRenews(int end) { return end == END_EVOLVE || end == END_FRESH; }
constexpr int kTempoMin = 60, kTempoMax = 220;

/// "A1" ... "D8", "--" for none.
inline void sceneTag(int s, char* out, size_t size) {
	if (s < 0 || s >= 32)
		std::snprintf(out, size, "--");
	else
		std::snprintf(out, size, "%c%d", 'A' + s / 8, s % 8 + 1);
}

// (lot 1212 jointures, ANALYSE_1212 chaine M3) A section varies without a
// scene of its own: what is OUT (the kick of the drum machine, the bass
// machines), over the whole section or its last bars, and the rack FILL over
// its last bars. Core does it (core/SongLink.hpp `vary`): the kick leaves
// FORET's mix (its other tracks play on), RACINE / SPORE leave Core's mix.
enum Out_ : uint8_t { OUT_NONE = 0, OUT_KICK = 1, OUT_BASS = 2, OUT_KB = 3, kOuts = 4 };
constexpr const char* kOutNames[kOuts] = {"none", "KICK", "BASS", "KICK+BAS"};
/// WHEN of the mutes, FILL: the whole section (mutes only), or its last 1 / 2 / 4 bars.
constexpr int kVaryWhens = 4;
constexpr int kVaryBars[kVaryWhens] = {0, 1, 2, 4};
constexpr const char* kMuteWhenNames[kVaryWhens] = {"ALL", "LAST 1", "LAST 2", "LAST 4"};
constexpr const char* kFillNames[kVaryWhens] = {"off", "LAST 1", "LAST 2", "LAST 4"};
/// The bits SENTIER publishes (core::SongLink::vary).
constexpr uint8_t kVaryKick = 1, kVaryBass = 2, kVaryFill = 4;
/// (corr2 genres, N9 / G42, U10) With kVaryBass: the song's form cuts dry (its
/// plan enters a section on a CUT: TECHNO, FULL-ON...), Core takes the bass out
/// in 5 ms; without it the bass's note ends (the musical mute).
constexpr uint8_t kVaryDry = 8;

struct Section {
	int8_t scene = 0;     // 0..31, -1 = the scene stays
	uint8_t bars = 8;     // 1..64
	uint8_t reps = 1;     // 1..16
	uint8_t kind = K_NONE;
	uint8_t tlen = 2;     // index in kTransBars (4 bars)
	uint8_t curve = 0;    // the transition carries the rack ENERGY curve
	uint8_t out = OUT_NONE;  // (lot 1212 jointures) what leaves the mix
	uint8_t outWhen = 0;     // 0 = the whole section, 1..3 = its last 1 / 2 / 4 bars
	uint8_t fill = 0;        // 0 = off, 1..3 = the rack FILL on its last 1 / 2 / 4 bars
	// (lot2012 core2) The Octatrack's JUMP / LOOP row: at its end, back to section
	// `jumpTo` (-1 = none), `jumpTimes` times, then on in the song's order.
	int8_t jumpTo = -1;
	uint8_t jumpTimes = 1;   // 1..16
	// (lot 2512, machines) CHANCE: the odds the song goes through it (%, drawn each time the
	// song arrives; 100 = always). The first section always plays.
	uint8_t chance = 100;

	int total() const { return bars * reps; }
	int transBars() const { return kTransBars[tlen < kTransLens ? tlen : kTransLens - 1]; }
	bool operator==(const Section& o) const {
		return scene == o.scene && bars == o.bars && reps == o.reps && kind == o.kind && tlen == o.tlen && curve == o.curve && out == o.out
		    && outWhen == o.outWhen && fill == o.fill && jumpTo == o.jumpTo && jumpTimes == o.jumpTimes && chance == o.chance;
	}
	bool operator!=(const Section& o) const { return !(*this == o); }
	void sanitize() {
		if (scene < -1 || scene >= 32)
			scene = -1;
		bars = static_cast<uint8_t>(bars < 1 ? 1 : (bars > kBarsMax ? kBarsMax : bars));
		reps = static_cast<uint8_t>(reps < 1 ? 1 : (reps > kRepsMax ? kRepsMax : reps));
		kind = static_cast<uint8_t>(kind >= kKinds ? 0 : kind);
		tlen = static_cast<uint8_t>(tlen >= kTransLens ? kTransLens - 1 : tlen);
		curve = curve ? 1 : 0;
		out = static_cast<uint8_t>(out >= kOuts ? 0 : out);
		outWhen = static_cast<uint8_t>(outWhen >= kVaryWhens ? 0 : outWhen);
		fill = static_cast<uint8_t>(fill >= kVaryWhens ? 0 : fill);
		jumpTo = static_cast<int8_t>(jumpTo < -1 || jumpTo >= kSections ? -1 : jumpTo);
		jumpTimes = static_cast<uint8_t>(jumpTimes < 1 ? 1 : (jumpTimes > kRepsMax ? kRepsMax : jumpTimes));
		chance = static_cast<uint8_t>(chance < 10 ? 10 : (chance > 100 ? 100 : chance));
	}
	/// (lot 1212 jointures) The bits of `vary` at bar `inSection` (from 0) of
	/// this section: its mutes, its FILL.
	uint8_t varyAt(int inSection) const {
		const int left = total() - inSection;  // bars left, this one counted
		uint8_t v = 0;
		if (out != OUT_NONE && (outWhen == 0 || left <= kVaryBars[outWhen < kVaryWhens ? outWhen : 0]))
			v = static_cast<uint8_t>(v | ((out & OUT_KICK) ? kVaryKick : 0) | ((out & OUT_BASS) ? kVaryBass : 0));
		if (fill > 0 && fill < kVaryWhens && left <= kVaryBars[fill])
			v = static_cast<uint8_t>(v | kVaryFill);
		return v;
	}
};

struct Song {
	Section s[kSections];
	uint8_t count = 0;
	uint8_t end = END_STOP;
	uint16_t bpm = 0;  // 0 = the rack's tempo
	char name[kNameLen + 1] = {};
	// (corr genres, G33) The length LENGTH asked of GEN (bars; 0 = PLAN, a song
	// of the hand, a patch of before): MUTATE keeps the song within 10 % of it.
	uint16_t target = 0;
	// (corr2 genres, N6 / E16) The rack's genre the song was made for (GEN after
	// a pad of genre: DNB, HOUSE... whatever SENTIER's form is called), the one
	// Core takes back at its start; -1 = none (a song of the hand, a patch of
	// before: its name says it, as before). Key "genre".
	int8_t genre = -1;
	bool sameSections(const Song& o) const {
		if (count != o.count)
			return false;
		for (int i = 0; i < count; i++)
			if (s[i] != o.s[i])
				return false;
		return true;
	}

	bool empty() const { return count == 0; }
	bool valid(int i) const { return i >= 0 && i < count; }
	int totalBars() const {
		int n = 0;
		for (int i = 0; i < count; i++)
			n += s[i].total();
		return n;
	}
	/// The bar (from 0) section `i` starts at.
	int barOf(int i) const {
		int n = 0;
		for (int k = 0; k < i && k < count; k++)
			n += s[k].total();
		return n;
	}
	/// A section put at `at` (its place and the ones after move down). False: full.
	bool insert(int at, const Section& x) {
		if (count >= kSections)
			return false;
		at = at < 0 ? 0 : (at > count ? count : at);
		for (int k = count; k > at; k--)
			s[k] = s[k - 1];
		s[at] = x;
		count++;
		return true;
	}
	bool erase(int at) {
		if (!valid(at))
			return false;
		for (int k = at; k + 1 < count; k++)
			s[k] = s[k + 1];
		s[count - 1] = Section();
		count--;
		return true;
	}
	void clear() { *this = Song(); }
	void label(int index, char* out, size_t size) const {
		if (name[0])
			std::snprintf(out, size, "%s", name);
		else
			std::snprintf(out, size, "SONG %c%d", 'A' + index / 8, index % 8 + 1);
	}
};

struct Set {
	Song song[kSongs];
	int derived = 0;  // (corrjeu) the last GEN whose scenes are derived (Surface::derivedLog); not saved
	/// The next song after `from` that holds something (round), -1 none.
	int nextFull(int from) const {
		for (int k = 1; k <= kSongs; k++) {
			int i = (from + k) % kSongs;
			if (!song[i].empty())
				return i;
		}
		return -1;
	}
};

// --- the player -------------------------------------------------------------------------------
/// What the player wants of Push Core (and the jacks) after a call.
struct Out {
	bool ask = false;  // ask `scene` (kind, bars, curve, now)
	int scene = -1;
	int kind = 0;
	int bars = 1;
	bool curve = false;
	bool now = false;
	bool sectionStarted = false;  // a section starts (the SECTION gate)
	bool songEnded = false;       // the END gate
	bool songChanged = false;     // the next song of the set started (its tempo)
	// (corr genres, G34 / T44) END NEXT into a song of another genre: the bridge
	// (a BREAKDOWN of kBridgeBars into its first section) starts; its tempo
	// glides from now, under the bridge, instead of jumping at its landing.
	int bridgeSong = -1;
	void clear() { *this = Out(); }
};

/// (corr genres, G34 / T44) The bars of the bridge between two genres.
constexpr int kBridgeBars = 8;
inline int styleOfName(const char* name);  // below, with the styles
inline bool styleCutsDry(int st);          // (corr2 genres) below, with the plans
/// Does song `b` change the genre after song `a` (END NEXT)? Both named for
/// a style and not the same one, or both with a TEMPO of their own more than
/// 5 BPM apart.
inline bool genreChanges(const Song& a, const Song& b) {
	if (a.genre >= 0 && b.genre >= 0 && a.genre != b.genre)
		return true;  // (corr2 genres) two genres of the rack (TRIPHOP, DOWNTMPO: one form)
	const int sa = styleOfName(a.name), sb = styleOfName(b.name);
	if (sa >= 0 && sb >= 0 && sa != sb)
		return true;
	return a.bpm >= kTempoMin && b.bpm >= kTempoMin && (a.bpm > b.bpm + 5 || b.bpm > a.bpm + 5);
}

struct Player {
	enum State : uint8_t { OFF, ARMED, PLAY, HOLD };
	int state = OFF;
	int song = -1;
	int section = -1;      // the section that plays (-1: the first one not landed yet)
	int64_t startBar = 0;  // the absolute bar it started on
	int pendSong = -1;     // asked, landing on pendBar
	int pendSection = -1;
	int64_t pendBar = -1;
	int jump = -1;         // the hand: this section next (-1 = the song's order)
	int jumpSong = -1;     // with this song (a song chosen on a scene button), -1 = the same
	bool loop = false;     // LOOP: the section plays again and again
	int64_t lastBar = -1;  // the last bar line seen
	// (v6, S2 / S8) The rack scene that plays (the surface sets it from Core
	// before each onBar; -2 = not known: nothing asked again).
	int playingScene = -2;
	// (v6, S9) The hand's jump was set after the next section was asked: it
	// waits for the section after that one (it was lost at the landing).
	bool jumpLate = false;
	// (lot2012 core2) The jumps each section has made (Section::jumpTo), counted
	// again when it goes on in order, and at every start.
	uint8_t jumped[kSections] = {};
	bool handAsk = false;  // the section asked is the hand's (SEC> twice goes two on), not the song's order
	bool songMoved = false;  // the clock stopped on a change of song: said at the next Play
	// The scene asked of Core last, not landed yet (-1 none), and its kind: a
	// section's scene may be turned after that.
	int askedScene = -1;
	int askedKind = K_NONE;

	bool playing() const { return state == PLAY; }
	bool active() const { return state != OFF; }
	void reset() { *this = Player(); }

	/// (lot 2512, machines) CHANCE of section `i`, asked while the one of now plays: one draw
	/// for the whole of it (the display and the ask say the same), another the next time.
	bool chanceTakes(const Section& x, int i) const {
		if (x.chance >= 100)
			return true;
		uint32_t h = static_cast<uint32_t>(startBar) * 2654435761u ^ static_cast<uint32_t>(i * 7919 + section * 104729 + song * 31);
		h ^= h >> 15;
		h *= 0x2C1B3C6Du;
		h ^= h >> 12;
		h *= 0x297A2D39u;
		h ^= h >> 15;
		return h % 100u < x.chance;
	}
	/// The section after (song, section) and its song: the hand's jump, the
	/// song's order, its END. False: the song ends (STOP).
	bool following(const Set& set, int& toSong, int& toSection, bool* byJump = nullptr) const {
		if (byJump)
			*byJump = false;
		if (jump >= 0) {
			toSong = jumpSong >= 0 ? jumpSong : song;
			toSection = jump;
			return set.song[toSong].valid(toSection);
		}
		const Song& sg = set.song[song];
		if (loop && sg.valid(section)) {
			toSong = song;
			toSection = section;
			return true;
		}
		// (lot2012 core2) the section's JUMP, while it has times left
		if (sg.valid(section) && sg.valid(sg.s[section].jumpTo) && jumped[section] < sg.s[section].jumpTimes) {
			toSong = song;
			toSection = sg.s[section].jumpTo;
			if (byJump)
				*byJump = true;
			return true;
		}
		for (int i = section + 1; i < sg.count; i++) {
			if (!chanceTakes(sg.s[i], i))
				continue;  // (lot 2512, machines) CHANCE: past it, this time
			toSong = song;
			toSection = i;
			return true;
		}
		if ((sg.end == END_LOOP || endRenews(sg.end)) && sg.count > 0) {
			toSong = song;
			toSection = 0;
			return true;
		}
		if (sg.end == END_NEXT) {
			int n = set.nextFull(song);
			if (n >= 0) {
				toSong = n;
				toSection = 0;
				return true;
			}
		}
		return false;
	}

	/// PLAY on song `sg` from section `from`. Clock running: its scene on the
	/// next bar line (the section starts there); stopped: its scene now, the
	/// section starts with Play.
	void start(const Set& set, int sg, int from, bool running, int64_t curBar, Out& o) {
		o.clear();
		if (sg < 0 || sg >= kSongs || !set.song[sg].valid(from)) {
			state = OFF;
			return;
		}
		song = sg;
		jump = jumpSong = -1;
		handAsk = false;
		askedScene = -1;
		loop = false;
		std::memset(jumped, 0, sizeof(jumped));  // (lot2012 core2)
		const Section& x = set.song[sg].s[from];
		if (running) {
			state = PLAY;
			section = -1;
			pendSong = sg;
			pendSection = from;
			pendBar = curBar + 1;
			if (x.scene >= 0) {
				o.ask = true;
				o.scene = x.scene;
			}
		}
		else {
			state = ARMED;
			section = from;
			pendSong = pendSection = -1;
			pendBar = -1;
			if (x.scene >= 0) {
				o.ask = true;
				o.scene = x.scene;
				o.now = true;
			}
		}
		o.songChanged = true;
		songMoved = false;
	}
	/// HOLD: the song waits at its section (the rack plays on); PLAY again =
	/// resume: the section's scene on the next bar line, the section from its start.
	void hold() {
		if (state == PLAY || state == ARMED) {
			state = HOLD;
			pendSong = pendSection = -1;
			pendBar = -1;
			jump = jumpSong = -1;
			handAsk = false;
			askedScene = -1;
		}
	}
	void resume(const Set& set, bool running, int64_t curBar, Out& o) {
		o.clear();
		if (state != HOLD)
			return;
		int from = section >= 0 ? section : 0;
		const bool goesRound = loop;  // LOOP and the JUMPs made stay: it is the same turn
		const bool moved = songMoved;
		uint8_t made[kSections];
		std::memcpy(made, jumped, sizeof(made));
		start(set, song, from, running, curBar, o);
		loop = goesRound;
		std::memcpy(jumped, made, sizeof(made));
		o.songChanged = moved;
	}
	void stopSong() {
		state = OFF;
		pendSong = pendSection = -1;
		pendBar = -1;
		jump = jumpSong = -1;
		handAsk = false;
		askedScene = -1;
		loop = false;
	}
	/// The hand: section `to` (of song `toSong`, -1 = this one) next. `now`: at
	/// once (its scene now, the section from this bar); else on the next bar line.
	/// `late`: less than a beat is left before that line.
	void jumpTo(const Set& set, int toSong, int to, bool now, bool running, int64_t curBar, Out& o, bool late = false) {
		o.clear();
		int sg = toSong >= 0 ? toSong : song;
		if (sg < 0 || sg >= kSongs || !set.song[sg].valid(to))
			return;
		if (state == OFF || state == HOLD || !running) {
			start(set, sg, to, running, curBar, o);
			if (now && running) {  // now, while the clock runs: the section from this bar
				section = to;
				startBar = curBar;
				pendSong = pendSection = -1;
				pendBar = -1;
				o.now = true;
				o.sectionStarted = true;
			}
			return;
		}
		const Section& x = set.song[sg].s[to];
		jump = jumpSong = -1;
		bool changed = sg != song;
		bool hadAsk = pendSection >= 0;  // (v6, S15) a scene asked already (it would land under a "--")
		if (now) {
			song = sg;
			section = to;
			startBar = curBar;
			pendSong = pendSection = -1;
			pendBar = -1;
			o.sectionStarted = true;
			if (x.scene >= 0) {
				o.ask = true;
				o.scene = x.scene;
				o.now = true;
			}
		}
		else {
			// (corr genres, E27 / T42) A section of this song tapped: its own
			// transition (BUILD, FADE...) plays when the section that plays still
			// has its bars (it lands after them); else the cut on the next bar
			// line, as before. Shift (`now`) cuts at once, as before.
			int len = 1;
			bool trans = false;
			int wait = 0;  // less than a beat before the bar line: Core lands a transition a bar later (Transition::landingTick)
			if (!changed && x.kind != K_NONE && x.scene >= 0 && set.song[song].valid(section)) {
				len = x.transBars();
				wait = late ? 1 : 0;
				trans = len >= 1 && curBar + len + wait <= startBar + set.song[song].s[section].total();
			}
			pendSong = sg;
			pendSection = to;
			pendBar = curBar + (trans ? len + wait : 1);
			handAsk = true;
			if (x.scene >= 0) {
				o.ask = true;
				o.scene = x.scene;
				if (trans) {
					o.kind = x.kind;
					o.bars = len;
					o.curve = x.curve != 0;
				}
			}
			else if (hadAsk && playingScene >= 0) {
				o.ask = true;  // (v6, S15) the scene that plays asked again: the old transition is let go
				o.scene = playingScene;
			}
		}
		o.songChanged = changed && now;  // else said when it lands (onBar)
	}

	/// The clock stopped: what was asked has landed (Core lands it at once);
	/// the song waits at its section, from its start at the next Play.
	void onStop() {
		if (state == PLAY) {
			if (pendSection >= 0) {
				songMoved = songMoved || pendSong != song;
				if (pendBar <= lastBar + 1 || section < 0) {
					song = pendSong;
					section = pendSection;
				}
				// else a transition far from its end, Core let it go: the section that plays starts again
			}
			if (section < 0)
				section = 0;
			pendSong = pendSection = -1;
			pendBar = -1;
			handAsk = false;
			state = ARMED;
		}
	}

	/// The first tick of absolute bar `bar` (clock running).
	void onBar(const Set& set, int64_t bar, Out& o) {
		o.clear();
		bool back = lastBar >= 0 && bar < lastBar;  // (v6, S8) the transport went back
		lastBar = bar;
		auto askOwn = [&]() {
			// (v6, S2 / S8) the section's scene, now, when it is not the one playing.
			if (song < 0 || !set.song[song].valid(section))
				return;
			int sc = set.song[song].s[section].scene;
			if (sc >= 0 && playingScene != -2 && sc != playingScene) {
				o.ask = true;
				o.scene = sc;
				o.kind = 0;
				o.bars = 1;
				o.now = true;
			}
		};
		if (state == ARMED) {
			state = PLAY;
			startBar = bar;
			if (section < 0)
				section = 0;
			o.sectionStarted = true;
			o.songChanged = songMoved;
			songMoved = false;
			askOwn();
		}
		else if (state == PLAY && back) {
			// (v6, S8) Continue / Song Position earlier: the section starts again
			// from this bar (it waited for the old bar count to come back).
			if (pendSection >= 0) {
				o.songChanged = pendSong != song;
				song = pendSong;
				section = pendSection;
			}
			pendSong = pendSection = -1;
			pendBar = -1;
			startBar = bar;
			o.sectionStarted = true;
			askOwn();
		}
		if (state != PLAY)
			return;
		if (pendSection >= 0 && bar >= pendBar) {
			o.songChanged = pendSong != song;
			song = pendSong;
			section = pendSection;
			startBar = bar;
			pendSong = pendSection = -1;
			pendBar = -1;
			handAsk = false;
			if (!jumpLate)
				jump = jumpSong = -1;
			jumpLate = false;
			o.sectionStarted = true;
		}
		const Song& sg = set.song[song < 0 ? 0 : song];
		if (!sg.valid(section)) {
			if (section >= 0) {  // the song was shortened under it
				state = OFF;
				o.songEnded = true;
			}
			return;
		}
		int64_t end = startBar + sg.s[section].total();
		if (bar >= end && pendSection < 0) {
			// Its end passed with nothing asked (the song changed under it): the
			// next section from this bar, or the end.
			int ts = -1, tx = -1;
			bool byJump = false;
			if (!following(set, ts, tx, &byJump)) {
				state = OFF;
				o.songEnded = true;
				return;
			}
			countJump(byJump);
			o.songChanged = ts != song;
			song = ts;
			section = tx;
			startBar = bar;
			jump = jumpSong = -1;
			o.sectionStarted = true;
			const Section& x = set.song[ts].s[tx];
			if (x.scene >= 0) {
				o.ask = true;
				o.scene = x.scene;
				o.now = true;
			}
			return;
		}
		if (pendSection >= 0) {  // the next one is asked already
			askAgain(set, bar, o);
			return;
		}
		int ts = -1, tx = -1;
		bool byJump = false;
		if (!following(set, ts, tx, &byJump))
			return;  // a STOP song: nothing to ask, it ends on its last bar line
		const Section& nx = set.song[ts].s[tx];
		int total = sg.s[section].total();
		int len = nx.kind != K_NONE ? nx.transBars() : 1;
		// (corr genres, G34 / T44) END NEXT into another genre: the bridge, a
		// BREAKDOWN of 8 bars into the next song's first section (its scene).
		const bool bridge = ts != song && tx == 0 && jump < 0 && sg.end == END_NEXT && nx.scene >= 0 && genreChanges(sg, set.song[ts]);
		if (bridge)
			len = kBridgeBars;
		if (len > total)
			len = total;
		int64_t askAt = end - len;
		// (v6, S4) Not on the bar its own section lands on (Core would cancel
		// that landing): a bar later, the transition a bar shorter.
		if (askAt <= startBar && total > 1)
			askAt = startBar + 1;
		if (bar < askAt)
			return;
		pendSong = ts;
		pendSection = tx;
		pendBar = end;
		handAsk = false;
		countJump(byJump);
		bool same = ts == song && tx == section;  // LOOP on itself: no new scene
		if (nx.scene >= 0 && !same) {
			o.ask = true;
			o.scene = nx.scene;
			o.kind = nx.kind;
			o.bars = static_cast<int>(end - bar);
			o.curve = nx.curve != 0;
			if (bridge) {
				o.kind = K_BREAKDOWN;
				o.curve = true;
				o.bridgeSong = ts;
			}
			if (o.kind == K_NONE)
				o.bars = 1;
		}
	}
	/// The section that comes has another scene than the one asked (turned, a
	/// section removed, GEN): this one is asked, for the same bar line.
	void askAgain(const Set& set, int64_t bar, Out& o) const {
		if (askedScene < 0 || pendSong < 0 || pendSection < 0 || !set.song[pendSong].valid(pendSection))
			return;
		const int sc = set.song[pendSong].s[pendSection].scene;
		const int64_t left = pendBar - bar;
		if (sc < 0 || sc == askedScene || left < 1 || left > 16 || (askedKind == K_NONE && left > 1))
			return;
		o.ask = true;
		o.scene = sc;
		o.kind = askedKind;
		o.bars = static_cast<int>(left);
	}
	/// (lot2012 core2) The section that plays leaves: by its JUMP (one more), or
	/// in order (its count starts again: the song played again jumps again).
	void countJump(bool byJump) {
		if (section < 0 || section >= kSections)
			return;
		if (byJump)
			jumped[section]++;
		else
			jumped[section] = 0;
	}
	/// After a STOP song's last bar: called by onBar's caller when the bar line
	/// after the end passed (see endsAt()).
	int64_t endsAt(const Set& set) const {
		if (state != PLAY || song < 0 || !set.song[song].valid(section))
			return -1;
		return startBar + set.song[song].s[section].total();
	}

	// --- where it is, for the display ---
	/// The bar within the section (from 0), its pass (from 0), the bar in the pass.
	bool position(const Set& set, int64_t bar, int& inSection, int& pass, int& inPass) const {
		if (state != PLAY || song < 0 || !set.song[song].valid(section))
			return false;
		int64_t b = bar - startBar;
		if (b < 0)
			b = 0;
		const Section& x = set.song[song].s[section];
		inSection = static_cast<int>(b);
		pass = static_cast<int>(b / x.bars);
		inPass = static_cast<int>(b % x.bars);
		return true;
	}
	/// (lot 1212 jointures) What the section that plays wants at bar `bar`:
	/// its mutes and its FILL (Section::varyAt), 0 when no song plays.
	uint8_t vary(const Set& set, int64_t bar) const {
		int inSection = 0, pass = 0, inPass = 0;
		if (!position(set, bar, inSection, pass, inPass))
			return 0;
		const uint8_t v = set.song[song].s[section].varyAt(inSection);
		// (corr2 genres, N9 / U10) the bass out of a form that cuts: dry
		return (v & kVaryBass) && styleCutsDry(styleOfName(set.song[song].name)) ? static_cast<uint8_t>(v | kVaryDry) : v;
	}
	/// The scenes the rack may play now without the hand: the section's and
	/// the one asked (for the hand-took-over check). -1 = any.
	void expected(const Set& set, int& a, int& b) const {
		a = b = -1;
		if (song >= 0 && set.song[song].valid(section))
			a = set.song[song].s[section].scene;
		if (pendSection >= 0 && pendSong >= 0 && set.song[pendSong].valid(pendSection))
			b = set.song[pendSong].s[pendSection].scene;
	}
	/// A rack scene landed (Core's count moved), `scene` the one that plays now:
	/// true when the hand launched it (the song goes on HOLD).
	bool handTook(const Set& set, int scene) const {
		if (state != PLAY || scene < 0)
			return false;
		int a = -1, b = -1;
		expected(set, a, b);
		if (a < 0 && b < 0)
			return false;  // a section that keeps the scene: anything goes
		return scene != a && scene != b && scene != askedScene;
	}
};

// --- GEN and MUTATE ---------------------------------------------------------------------------
struct Dice {
	uint32_t s = 0x9E3779B9u;
	explicit Dice(uint32_t seed = 0x9E3779B9u) : s(seed ? seed : 0x9E3779B9u) {}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float unit() { return static_cast<float>(next() % 10000u) / 10000.f; }
	int range(int n) { return n <= 0 ? 0 : static_cast<int>(next() % static_cast<uint32_t>(n)); }
};

/// The roles of a section in a style's plan.
enum Role : uint8_t { R_INTRO, R_GROOVE, R_BUILD, R_DROP, R_BREAK, R_PEAK, R_OUTRO, R_AMBI, kRoles };
constexpr const char* kRoleNames[kRoles] = {"INTRO", "GROOVE", "BUILD", "DROP", "BREAK", "PEAK", "OUTRO", "AMBI"};
/// How hot each role is (0 the calmest scene of the rack, 1 the hottest).
constexpr float kRoleHeat[kRoles] = {0.1f, 0.5f, 0.6f, 0.85f, 0.25f, 1.f, 0.05f, 0.3f};
/// Words of a scene's name that say its role (Session's scene names).
constexpr const char* kRoleWords[kRoles][3] = {
    {"INTRO", "START", "IN"}, {"GROOVE", "MAIN", "LOOP"}, {"BUILD", "UP", "RISE"}, {"DROP", "HIT", "BANG"},
    {"BREAK", "BRK", "DOWN"}, {"PEAK", "CLIMAX", "MAX"},  {"OUTRO", "END", "OUT"},  {"AMBI", "AIR", "PAD"}};

struct Plan {
	uint8_t role, bars, reps, kind, tlen, curve;
	int total() const { return bars * reps; }
};
// (v4 balayage) TRIBE ... DOWNTMPO come after the ten of before: no number moves.
enum Style : uint8_t {
	ST_TEKNO, ST_HARDTEK, ST_HARDCORE, ST_PSY, ST_FULLON, ST_DARK, ST_GOA, ST_CHILL, ST_AMBIENT, ST_DUB,
	ST_TRIBE, ST_HRDTECHN, ST_FOREST, ST_HITECH, ST_DOWNTMPO,
	ST_PSYCHILL,  // (v10 console) the thirteen genres of the house: PSYCHILL was missing (CHILL stays)
	ST_TECHNO,    // (lot 0812B) club techno at 130: there was TEKNO (175) and HRDTECHN (150) only
	ST_MENTAL, ST_ACIDCORE,  // (lot 0812D mental) the acid of the free party at 190 / 200, at the end
	ST_CLASSIC, ST_JAZZ,     // (corr genres, G25) the forms of the classical and of the jazz, at the end
	ST_HOUSE, ST_DNB,        // (corr2 genres, N8 / G41, U32) the club's two forms that were missing, at the end
	ST_SWING, ST_FUNK, ST_DISCO,  // (lot2012 core2) electro swing, funk, disco: their own forms, at the end
	ST_HIPHOP, ST_IDM,
	kStyles
};
constexpr int kStylesOld = 10;  // the ten of before v4 (tests: their songs never move)
constexpr const char* kStyleNames[kStyles] = {"TEKNO", "HARDTEK", "HARDCORE", "PSY",   "FULL-ON",  "DARK",   "GOA",     "CHILL",
                                              "AMBIENT", "DUB",   "TRIBE",    "HRDTECHN", "FOREST", "HI-TECH", "DOWNTMPO", "PSYCHILL",
                                              "TECHNO", "MENTAL", "ACIDCORE", "CLASSIC", "JAZZ",
                                              "HOUSE", "DNB",      // (corr2 genres)
                                              "SWING", "FUNK", "DISCO", "HIPHOP", "IDM"};
/// (v10 console) The tempo of each style. Aligned on the house (RACINE's
/// styles): TEKNO 175, HARDTEK 180, HI-TECH 185, PSY (progressive) 138.
/// (lot 0812B) A GEN no longer gives it to the song: the song keeps the rack's
/// tempo (TEMPO = RACK; a PSYCHILL made at 95 jumped to 105 at PLAY, a techno
/// at 130 to 175). TEMPO turned up from RACK starts on the style's.
constexpr int kStyleTempo[kStyles] = {175, 180, 190, 138, 146, 150, 148, 100, 80, 120, 175, 150, 155, 185, 95, 105, 130,
                                      170, 180,   // (lot 0812D mental) MENTAL ACIDCORE, the rack's
                                      80,  140,   // (corr genres) CLASSIC JAZZ: the rack's genres of that name
                                      122, 174,   // (corr2 genres) HOUSE DNB, the rack's
                                      124, 104, 118, 88, 120};
constexpr int kPlanMax = 12;
struct StylePlan {
	int n;
	Plan p[kPlanMax];
};
// role, bars, reps, kind (entering it), transition length index, curve
constexpr StylePlan kPlans[kStyles] = {
    // TEKNO: long grooves, a breakdown, the drop on a build ((lot 0812B) the
    // build of 16 bars, the acid opening up: it was 8; 184 bars, 4.2 min)
    {9, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 16, 2, K_NONE, 2, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 2, 1}, {R_BUILD, 16, 1, K_NONE, 2, 0},
         {R_DROP, 16, 2, K_BUILD, 3, 1}, {R_GROOVE, 16, 1, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_BREAKDOWN, 2, 0}, {R_PEAK, 16, 2, K_BUILD, 3, 1},
         {R_OUTRO, 16, 1, K_FADE, 3, 0}}},
    // HARDTEK: shorter, cut hard ((v10, pass 2) 200 bars, 4.4 min at 180: 144, 3.2 min before)
    {9, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 16, 2, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_BREAKDOWN, 1, 0}, {R_DROP, 16, 3, K_BUILD, 2, 1},
         {R_GROOVE, 16, 1, K_CUT, 0, 0}, {R_BUILD, 8, 1, K_NONE, 2, 0}, {R_PEAK, 16, 3, K_BUILD, 3, 1}, {R_BREAK, 8, 1, K_CUT, 0, 0},
         {R_OUTRO, 16, 1, K_FADE, 2, 0}}},
    // HARDCORE: fast cuts, short sections, more of them ((v10, pass 2) 228 bars, 4.8 min at 190: 104, 2.2 min before)
    // ((lot 0812B) the first build of 16, the acid opening up before the peak: 236 bars)
    {12, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_DROP, 8, 4, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_CUT, 0, 0}, {R_BUILD, 16, 1, K_NONE, 2, 0},
          {R_PEAK, 8, 4, K_BUILD, 2, 1}, {R_GROOVE, 8, 2, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_BREAKDOWN, 1, 0}, {R_BUILD, 4, 1, K_NONE, 1, 0},
          {R_DROP, 8, 4, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_CUT, 0, 0}, {R_PEAK, 8, 6, K_BUILD, 1, 1}, {R_OUTRO, 16, 1, K_CUT, 0, 0}}},
    // PSY (progressive): long rolls, a long breakdown
    {8, {{R_INTRO, 32, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 2, K_NONE, 2, 0}, {R_BREAK, 16, 2, K_BREAKDOWN, 3, 1}, {R_BUILD, 16, 1, K_NONE, 2, 0},
         {R_DROP, 32, 2, K_BUILD, 4, 1}, {R_GROOVE, 32, 1, K_CUT, 0, 0}, {R_PEAK, 32, 1, K_BUILD, 3, 1}, {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
    // FULL-ON: drops all the way ((v10, pass 2) 272 bars, 7.5 min at 146: 176, 4.8 min before)
    {9, {{R_INTRO, 32, 1, K_NONE, 2, 0}, {R_DROP, 32, 1, K_BUILD, 3, 1}, {R_BREAK, 16, 1, K_CUT, 0, 0}, {R_BUILD, 16, 1, K_NONE, 2, 0},
         {R_DROP, 32, 1, K_BUILD, 3, 1}, {R_BREAK, 16, 1, K_BREAKDOWN, 2, 0}, {R_PEAK, 32, 2, K_BUILD, 3, 1}, {R_GROOVE, 32, 1, K_CUT, 0, 0},
         {R_OUTRO, 32, 1, K_FADE, 3, 0}}},
    // DARK: grooves that do not let go, cuts ((lot 0812B) an intro of 32, an
    // air, a build of 16 before the peak: 296 bars, 7.9 min at 150; 216, 5.8 before)
    {10, {{R_INTRO, 32, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 2, K_NONE, 2, 0}, {R_BREAK, 8, 1, K_CUT, 0, 0}, {R_DROP, 32, 1, K_BUILD, 2, 1},
          {R_GROOVE, 16, 2, K_CUT, 0, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 3, 0}, {R_AMBI, 16, 1, K_FADE, 3, 0}, {R_BUILD, 16, 1, K_NONE, 3, 1},
          {R_PEAK, 32, 2, K_BUILD, 3, 1}, {R_OUTRO, 16, 1, K_FADE, 3, 0}}},
    // GOA: melodies, a long break, builds ((lot 0812B) an intro of 32, the
    // grooves twice, a second (melodic) break before the peak: 320 bars, 8.6 min
    // at 148; 200, 5.4 before)
    {11, {{R_INTRO, 32, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 2, K_NONE, 2, 0}, {R_BUILD, 16, 1, K_NONE, 2, 0}, {R_DROP, 32, 1, K_BUILD, 3, 1},
          {R_BREAK, 32, 1, K_BREAKDOWN, 3, 1}, {R_BUILD, 16, 1, K_NONE, 2, 0}, {R_PEAK, 32, 1, K_BUILD, 4, 1}, {R_BREAK, 16, 1, K_BREAKDOWN, 2, 0},
          {R_GROOVE, 32, 1, K_CUT, 0, 0}, {R_PEAK, 16, 1, K_BUILD, 2, 1}, {R_OUTRO, 32, 1, K_FADE, 3, 0}}},
    // CHILL: slow fades
    {6, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 1, K_FADE, 3, 0}, {R_AMBI, 16, 1, K_FADE, 3, 0}, {R_DROP, 32, 1, K_FADE, 2, 0},
         {R_BREAK, 16, 1, K_BREAKDOWN, 3, 0}, {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
    // AMBIENT: long tides, fades only
    {5, {{R_AMBI, 32, 1, K_NONE, 2, 0}, {R_INTRO, 32, 1, K_FADE, 4, 0}, {R_GROOVE, 64, 1, K_FADE, 4, 0}, {R_BREAK, 32, 1, K_FADE, 4, 0},
         {R_OUTRO, 64, 1, K_FADE, 4, 0}}},
    // DUB: drops and drop-outs
    {8, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 16, 2, K_FADE, 2, 0}, {R_BREAK, 8, 1, K_CUT, 0, 0}, {R_GROOVE, 16, 1, K_CUT, 0, 0},
         {R_AMBI, 16, 1, K_BREAKDOWN, 2, 0}, {R_DROP, 16, 2, K_BUILD, 2, 0}, {R_BREAK, 8, 1, K_CUT, 0, 0}, {R_OUTRO, 16, 1, K_FADE, 3, 0}}},
    // (v4 balayage) TRIBE (~175): the free party, the groove that goes round and
    // round, cut dry; a breakdown and a short build before the peak
    {10, {{R_INTRO, 8, 1, K_NONE, 2, 0}, {R_GROOVE, 16, 3, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_CUT, 0, 0}, {R_GROOVE, 16, 2, K_CUT, 0, 0},
          {R_BUILD, 8, 1, K_NONE, 2, 0}, {R_DROP, 16, 2, K_BUILD, 1, 1}, {R_BREAK, 8, 1, K_BREAKDOWN, 1, 0}, {R_PEAK, 16, 3, K_BUILD, 2, 1},
          {R_GROOVE, 16, 1, K_CUT, 0, 0}, {R_OUTRO, 8, 1, K_CUT, 0, 0}}},
    // HRDTECHN (~150): hard techno, long rolling grooves, one long breakdown and
    // a slow build, the kick back on a cut
    {8, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 2, K_NONE, 2, 0}, {R_DROP, 32, 1, K_CUT, 0, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 3, 1},
         {R_BUILD, 16, 1, K_NONE, 2, 0}, {R_PEAK, 32, 2, K_CUT, 0, 0}, {R_GROOVE, 32, 1, K_NONE, 2, 0}, {R_OUTRO, 16, 1, K_FADE, 3, 0}}},
    // FOREST (~155): dark and organic, an air section, long breaks fading in and
    // out, builds that take their time
    // ((lot 0812B) the analysis' plan: air and intro of 32, a break of 32, a
    // build of 16, the drop twice, a second break: 336 bars, 8.7 min at 155; 256, 6.6 before)
    {10, {{R_AMBI, 32, 1, K_NONE, 2, 0}, {R_INTRO, 32, 1, K_FADE, 3, 0}, {R_GROOVE, 32, 2, K_BUILD, 3, 0}, {R_BREAK, 32, 1, K_BREAKDOWN, 3, 1},
          {R_AMBI, 16, 1, K_FADE, 3, 0}, {R_BUILD, 16, 1, K_NONE, 3, 1}, {R_DROP, 32, 2, K_BUILD, 4, 1}, {R_BREAK, 16, 1, K_BREAKDOWN, 2, 0},
          {R_PEAK, 32, 1, K_BUILD, 3, 1}, {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
    // HI-TECH (~185): fast, short sections, cut after cut, builds of a bar or
    // two ((v10, pass 2) 256 bars, 5.5 min: 120, 2.6 min before)
    {12, {{R_INTRO, 16, 1, K_NONE, 1, 0}, {R_DROP, 8, 4, K_BUILD, 1, 1}, {R_BREAK, 8, 1, K_CUT, 0, 0}, {R_GROOVE, 8, 4, K_CUT, 0, 0},
          {R_BUILD, 8, 1, K_NONE, 1, 0}, {R_PEAK, 8, 4, K_BUILD, 0, 1}, {R_BREAK, 8, 1, K_CUT, 0, 0}, {R_DROP, 8, 4, K_CUT, 0, 0},
          {R_BREAK, 16, 1, K_BREAKDOWN, 1, 0}, {R_BUILD, 8, 1, K_NONE, 1, 0}, {R_PEAK, 8, 6, K_BUILD, 1, 1}, {R_OUTRO, 16, 1, K_CUT, 0, 0}}},
    // DOWNTMPO (~95): grooves that fade in, a breakdown, air, no big build
    {7, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 16, 2, K_FADE, 2, 0}, {R_AMBI, 16, 1, K_FADE, 3, 0}, {R_DROP, 16, 2, K_FADE, 2, 0},
         {R_BREAK, 16, 1, K_BREAKDOWN, 2, 0}, {R_GROOVE, 16, 2, K_FADE, 3, 0}, {R_OUTRO, 16, 1, K_FADE, 4, 0}}},
    // (v10 console) PSYCHILL (~105): psy grooves at a walk, air between them,
    // long breakdowns, builds that rise slowly (a curve), fades out
    {8, {{R_AMBI, 16, 1, K_NONE, 2, 0}, {R_INTRO, 16, 1, K_FADE, 3, 0}, {R_GROOVE, 32, 1, K_FADE, 3, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 3, 1},
         {R_BUILD, 16, 1, K_NONE, 3, 1}, {R_DROP, 32, 1, K_BUILD, 3, 1}, {R_AMBI, 16, 1, K_FADE, 4, 0}, {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
    // (lot 0812B) TECHNO (~130): club techno, grooves of 32 that roll, a break
    // of 16, a filtered build of 8 (its curve), the kick back on a cut; 264 bars, 8.1 min
    {9, {{R_INTRO, 32, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 2, K_NONE, 2, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 3, 1}, {R_BUILD, 8, 1, K_NONE, 2, 1},
         {R_DROP, 32, 1, K_BUILD, 3, 1}, {R_GROOVE, 32, 1, K_CUT, 0, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 2, 0}, {R_PEAK, 32, 1, K_CUT, 0, 0},
         {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
    // (lot 0812D mental) MENTAL (~190): the acid mental of the free party: the
    // groove cut dry, two builds of 16 bars (the 303 opening up, a curve) before
    // the drop and the peak; 216 bars, 4.5 min at 190
    {10, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 16, 2, K_CUT, 0, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 2, 0}, {R_BUILD, 16, 1, K_NONE, 3, 1},
          {R_DROP, 16, 2, K_BUILD, 3, 1}, {R_GROOVE, 16, 1, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_BREAKDOWN, 1, 0}, {R_BUILD, 16, 1, K_NONE, 3, 1},
          {R_PEAK, 16, 3, K_BUILD, 3, 1}, {R_OUTRO, 16, 1, K_FADE, 2, 0}}},
    // (lot 0812D mental) ACIDCORE (~200): straight in, cut after cut, two builds
    // of 16 bars before the peaks; 200 bars, 4.0 min at 200
    {10, {{R_INTRO, 8, 1, K_NONE, 1, 0}, {R_DROP, 16, 2, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_CUT, 0, 0}, {R_BUILD, 16, 1, K_NONE, 3, 1},
          {R_PEAK, 16, 2, K_BUILD, 2, 1}, {R_GROOVE, 16, 1, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_BREAKDOWN, 1, 0}, {R_BUILD, 16, 1, K_NONE, 3, 1},
          {R_PEAK, 16, 3, K_BUILD, 2, 1}, {R_OUTRO, 16, 1, K_CUT, 0, 0}}},
    // (corr genres, G25) CLASSIC (~80): a long crescendo in fades, no drop, no
    // cut: air, the theme, a rise, the peak, a long outro; 128 bars, 6.4 min at 80
    {5, {{R_AMBI, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 1, K_FADE, 3, 0}, {R_BUILD, 16, 1, K_FADE, 3, 0}, {R_PEAK, 32, 1, K_FADE, 3, 0},
         {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
    // (corr genres, G25) JAZZ (~140): the head, the solos twice, a break, the
    // head again, a short outro; 152 bars, 4.3 min at 140
    {6, {{R_INTRO, 8, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 1, K_NONE, 2, 0}, {R_PEAK, 32, 2, K_BUILD, 1, 0}, {R_BREAK, 8, 1, K_BREAKDOWN, 1, 0},
         {R_GROOVE, 32, 1, K_NONE, 2, 0}, {R_OUTRO, 8, 1, K_FADE, 2, 0}}},
    // (corr2 genres, N8) HOUSE (~122): the DJ's 16-bar blocks, long grooves that
    // fade into each other, one breakdown and a filtered build of 8 before the
    // drop, the kick back without a hard cut; 240 bars, 7.9 min at 122
    {8, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 2, K_FADE, 3, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 3, 0}, {R_BUILD, 8, 1, K_NONE, 2, 1},
         {R_DROP, 32, 2, K_BUILD, 3, 1}, {R_GROOVE, 16, 1, K_FADE, 3, 0}, {R_AMBI, 8, 1, K_BREAKDOWN, 2, 0}, {R_OUTRO, 16, 1, K_FADE, 4, 0}}},
    // (corr2 genres, N8) DNB (~174): the intro of 32 for the mix, the build and
    // the drop (twice), the long breakdown in the middle, the second drop after
    // a build, the outro of 32 for the next record; 320 bars, 7.4 min at 174
    {9, {{R_INTRO, 32, 1, K_NONE, 2, 0}, {R_BUILD, 16, 1, K_NONE, 2, 1}, {R_DROP, 32, 2, K_BUILD, 2, 1}, {R_BREAK, 32, 1, K_BREAKDOWN, 3, 0},
         {R_BUILD, 16, 1, K_NONE, 2, 1}, {R_PEAK, 32, 2, K_BUILD, 2, 1}, {R_GROOVE, 16, 1, K_FADE, 2, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 2, 0},
         {R_OUTRO, 32, 1, K_FADE, 3, 0}}},
    // (lot2012 core2) SWING (~124): the electro swing's club form (JAZZ's head and
    // solos before): 16-bar blocks, a short breakdown and a build of 8 before the
    // drop, the second drop after a break, no dry cut (the swing rolls on);
    // 168 bars, 5.4 min at 124
    {9, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 16, 2, K_FADE, 2, 0}, {R_BREAK, 8, 1, K_BREAKDOWN, 1, 0}, {R_BUILD, 8, 1, K_NONE, 2, 1},
         {R_DROP, 16, 2, K_BUILD, 2, 1}, {R_GROOVE, 16, 1, K_FADE, 1, 0}, {R_BREAK, 8, 1, K_BREAKDOWN, 1, 0}, {R_PEAK, 16, 2, K_BUILD, 2, 1},
         {R_OUTRO, 16, 1, K_FADE, 2, 0}}},
    // (lot2012 core2) FUNK (~104): the vamp and the chorus in turn, the break (the
    // drums alone) in the middle, the vamp out; 120 bars, 4.6 min at 104
    {8, {{R_INTRO, 8, 1, K_NONE, 1, 0}, {R_GROOVE, 16, 2, K_NONE, 1, 0}, {R_PEAK, 8, 2, K_BUILD, 1, 0}, {R_GROOVE, 16, 1, K_NONE, 1, 0},
         {R_BREAK, 8, 1, K_BREAKDOWN, 1, 0}, {R_PEAK, 8, 2, K_BUILD, 1, 0}, {R_GROOVE, 16, 1, K_NONE, 1, 0}, {R_OUTRO, 8, 1, K_FADE, 2, 0}}},
    // (lot2012 core2) DISCO (~118): the long groove of the 12", the strings'
    // breakdown, the build and the peak twice as long, fades all through;
    // 168 bars, 5.7 min at 118
    {8, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 1, K_FADE, 2, 0}, {R_PEAK, 16, 2, K_BUILD, 2, 1}, {R_BREAK, 16, 1, K_BREAKDOWN, 2, 0},
         {R_BUILD, 8, 1, K_NONE, 2, 1}, {R_PEAK, 32, 1, K_BUILD, 2, 1}, {R_GROOVE, 16, 1, K_FADE, 2, 0}, {R_OUTRO, 16, 1, K_FADE, 3, 0}}},
    // HIPHOP: sixteen-bar verses, eight-bar hooks, a four-bar drum break before the final verse.
    {9, {{R_INTRO, 4, 1, K_NONE, 0, 0}, {R_GROOVE, 16, 1, K_CUT, 0, 0}, {R_PEAK, 8, 1, K_NONE, 0, 0},
         {R_GROOVE, 16, 1, K_CUT, 0, 0}, {R_PEAK, 8, 1, K_NONE, 0, 0}, {R_BREAK, 4, 1, K_BREAKDOWN, 0, 0},
         {R_GROOVE, 16, 1, K_CUT, 0, 0}, {R_PEAK, 8, 2, K_BUILD, 1, 0}, {R_OUTRO, 4, 1, K_FADE, 1, 0}}},
    // IDM: interrupted phrases, alternating hard edits and longer evolving sections.
    {11, {{R_INTRO, 8, 1, K_NONE, 1, 0}, {R_GROOVE, 8, 2, K_FADE, 1, 0}, {R_BREAK, 4, 1, K_CUT, 0, 0},
          {R_BUILD, 8, 1, K_NONE, 1, 0}, {R_DROP, 8, 1, K_CUT, 0, 0}, {R_BREAK, 8, 1, K_BREAKDOWN, 1, 1},
          {R_GROOVE, 16, 1, K_FADE, 2, 0}, {R_BREAK, 4, 1, K_CUT, 0, 0}, {R_PEAK, 8, 2, K_BUILD, 1, 1},
          {R_GROOVE, 8, 1, K_CUT, 0, 0}, {R_OUTRO, 16, 1, K_FADE, 2, 1}}},
};
static_assert(kPlans[kStyles - 1].n > 0 && kStyleTempo[kStyles - 1] > 0, "a plan and a tempo for the last style (corr2 genres)");

/// (lot2012 styles3) The plan a GEN of `seed` follows. AMBIENT, CLASSIC and CHILL had
/// one form of five or six sections each (27, 38, 52 % of the songs different): five
/// each, kPlans' first; still fades, no dry cut, no build in AMBIENT; the fades one
/// length shorter or longer now and then. The other styles: kPlans, no die thrown.
constexpr int kForms = 4;
constexpr StylePlan kAmbientForms[kForms] = {
    // the tide that comes back: air, a swell, air, a second swell
    {6, {{R_AMBI, 32, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 1, K_FADE, 4, 0}, {R_BREAK, 32, 1, K_FADE, 4, 0}, {R_AMBI, 32, 1, K_FADE, 3, 0},
         {R_GROOVE, 32, 2, K_FADE, 4, 0}, {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
    // one arch: the top in the middle
    {5, {{R_INTRO, 32, 1, K_NONE, 2, 0}, {R_AMBI, 32, 1, K_FADE, 4, 0}, {R_PEAK, 64, 1, K_FADE, 4, 0}, {R_AMBI, 32, 1, K_FADE, 4, 0}, {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
    // nearly still: air, a break that lasts, air
    {4, {{R_AMBI, 64, 1, K_NONE, 2, 0}, {R_BREAK, 64, 1, K_FADE, 4, 0}, {R_AMBI, 64, 1, K_FADE, 4, 0}, {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
    // the slow descent: from the groove to the air
    {6, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 64, 1, K_FADE, 4, 0}, {R_AMBI, 32, 1, K_FADE, 4, 0}, {R_BREAK, 32, 1, K_FADE, 4, 0},
         {R_AMBI, 32, 1, K_FADE, 4, 0}, {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
};
constexpr StylePlan kClassicForms[kForms] = {
    // ABA: the theme, another, the theme
    {5, {{R_INTRO, 8, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 1, K_FADE, 2, 0}, {R_BREAK, 32, 1, K_FADE, 3, 0}, {R_GROOVE, 32, 1, K_FADE, 2, 0}, {R_OUTRO, 16, 1, K_FADE, 3, 0}}},
    // the rondo: the refrain between the couplets
    {8, {{R_GROOVE, 16, 1, K_NONE, 2, 0}, {R_BREAK, 16, 1, K_FADE, 2, 0}, {R_GROOVE, 16, 1, K_FADE, 2, 0}, {R_BUILD, 16, 1, K_FADE, 2, 0},
         {R_PEAK, 16, 1, K_FADE, 2, 0}, {R_AMBI, 16, 1, K_FADE, 3, 0}, {R_GROOVE, 16, 1, K_FADE, 2, 0}, {R_OUTRO, 8, 1, K_FADE, 3, 0}}},
    // the sonata: exposition twice, development, return, coda
    {6, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 16, 2, K_FADE, 2, 0}, {R_BREAK, 16, 1, K_FADE, 3, 0}, {R_BUILD, 16, 1, K_FADE, 3, 0},
         {R_PEAK, 32, 1, K_FADE, 3, 0}, {R_OUTRO, 16, 1, K_FADE, 3, 0}}},
    // the slow movement: air, the theme, air, the end that dies
    {5, {{R_AMBI, 32, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 1, K_FADE, 4, 0}, {R_AMBI, 16, 1, K_FADE, 3, 0}, {R_PEAK, 16, 1, K_FADE, 3, 0}, {R_OUTRO, 32, 1, K_FADE, 4, 0}}},
};
constexpr StylePlan kChillForms[kForms] = {
    // the beat comes in at once, one air in the middle
    {5, {{R_INTRO, 8, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 1, K_FADE, 2, 0}, {R_AMBI, 16, 1, K_BREAKDOWN, 3, 0}, {R_GROOVE, 32, 1, K_FADE, 3, 0}, {R_OUTRO, 16, 1, K_FADE, 4, 0}}},
    // out of the air, two grooves, the break between
    {6, {{R_AMBI, 32, 1, K_NONE, 2, 0}, {R_GROOVE, 32, 1, K_FADE, 3, 0}, {R_BREAK, 16, 1, K_BREAKDOWN, 3, 0}, {R_DROP, 32, 1, K_FADE, 3, 0},
         {R_AMBI, 16, 1, K_FADE, 3, 0}, {R_OUTRO, 16, 1, K_FADE, 4, 0}}},
    // verse and chorus, softly
    {7, {{R_INTRO, 16, 1, K_NONE, 2, 0}, {R_GROOVE, 16, 1, K_FADE, 2, 0}, {R_DROP, 16, 1, K_FADE, 2, 0}, {R_GROOVE, 16, 1, K_FADE, 2, 0},
         {R_DROP, 16, 1, K_FADE, 2, 0}, {R_AMBI, 16, 1, K_BREAKDOWN, 3, 0}, {R_OUTRO, 16, 1, K_FADE, 3, 0}}},
    // the long rise to one top, then down
    {6, {{R_INTRO, 32, 1, K_NONE, 2, 0}, {R_BREAK, 16, 1, K_FADE, 3, 0}, {R_GROOVE, 32, 1, K_FADE, 3, 0}, {R_PEAK, 32, 1, K_FADE, 3, 0},
         {R_AMBI, 16, 1, K_FADE, 3, 0}, {R_OUTRO, 16, 1, K_FADE, 4, 0}}},
};
inline StylePlan planOf(int style, uint32_t seed) {
	StylePlan pl = kPlans[style];
	const bool ambient = style == ST_AMBIENT, classic = style == ST_CLASSIC, chill = style == ST_CHILL;
	if (!ambient && !classic && !chill)
		return pl;
	Dice df(seed ^ 0xF0423Au);  // its own dice: the scenes' draws stay as they were
	const int form = static_cast<int>(df.unit() * (kForms + 1)) % (kForms + 1);
	if (form > 0)
		pl = (ambient ? kAmbientForms : classic ? kClassicForms : kChillForms)[form - 1];
	for (int i = 1; i < pl.n; i++)
		if (pl.p[i].kind == K_FADE) {
			const float r = df.unit();
			const int t = pl.p[i].tlen + (r < 0.25f ? -1 : r > 0.8f ? 1 : 0);
			pl.p[i].tlen = static_cast<decltype(pl.p[i].tlen)>(t < 1 ? 1 : t > 4 ? 4 : t);
		}
	return pl;
}

/// (lot 2512, machines) The FORM turned: every style but three had one plan, a hundred GEN of
/// TEKNO were a hundred times the same song but for a pass. Two GEN in three take one to three
/// turns of the arranger's trade, on dice of their own (the scenes' draws do not move): a false
/// drop, a drop in two waves, a break left out or stretched, an air before the build, a short
/// opening. The intro stays first, the outro last, the peak after the drop.
inline void turnForm(StylePlan& pl, int style, uint32_t seed) {
	Dice d(seed ^ 0x464F524Du);
	d.next();
	const bool calm = style == ST_CHILL || style == ST_AMBIENT || style == ST_CLASSIC || style == ST_DUB || style == ST_DOWNTMPO || style == ST_PSYCHILL || style == ST_JAZZ;
	if (d.unit() < 0.33f)
		return;
	auto open = [&](int at, Plan x) {
		if (pl.n >= kPlanMax || at < 1 || at > pl.n)
			return false;
		for (int k = pl.n; k > at; k--)
			pl.p[k] = pl.p[k - 1];
		pl.p[at] = x;
		pl.n++;
		return true;
	};
	auto hot = [&](int i) { return pl.p[i].role == R_DROP || pl.p[i].role == R_PEAK; };
	const int turns = 1 + d.range(3);
	for (int t = 0, tries = 0; t < turns && tries < 24; tries++) {
		const int what = d.range(calm ? 4 : 6), i = 1 + d.range(pl.n > 2 ? pl.n - 2 : 1);  // not the first, not the last
		if (i >= pl.n - 1)
			break;
		Plan& x = pl.p[i];
		bool done = false;
		switch (what) {
			case 0:  // a break or a build twice as long, or half
				if (x.role == R_BREAK || x.role == R_BUILD || x.role == R_AMBI) {
					const bool more = d.unit() < 0.5f;
					if (more ? x.bars <= 16 : x.bars >= 8) {
						x.bars = static_cast<uint8_t>(more ? x.bars * 2 : x.bars / 2);
						done = true;
					}
				}
				break;
			case 1:  // a break left out: the groove goes straight on
				if (x.role == R_BREAK && pl.n > 6 && !hot(i + 1)) {
					for (int k = i; k + 1 < pl.n; k++)
						pl.p[k] = pl.p[k + 1];
					pl.n--;
					done = true;
				}
				break;
			case 2:  // an air after a break, before what builds
				if (x.role == R_BREAK && pl.p[i + 1].role != R_AMBI)
					done = open(i + 1, Plan{R_AMBI, 8, 1, K_FADE, 1, 0});
				break;
			case 3:  // the opening cut short
				if (pl.p[0].bars >= 16) {
					pl.p[0].bars = static_cast<uint8_t>(pl.p[0].bars / 2);
					done = true;
				}
				break;
			case 4:  // a false drop: four bars of it, a hole, then the true one on a cut
				if (hot(i) && x.kind == K_BUILD && x.total() >= 16 && pl.n + 2 <= kPlanMax) {
					const Plan first{x.role, 4, 1, x.kind, x.tlen, x.curve};
					x.kind = K_CUT;
					x.tlen = 0;
					x.curve = 0;
					done = open(i, Plan{R_BREAK, 4, 1, K_CUT, 0, 0}) && open(i, first);
				}
				break;
			default:  // two waves: the drop, four bars of air, the drop again
				if (hot(i) && x.reps >= 2) {
					Plan again = x;
					again.reps = static_cast<uint8_t>(x.reps / 2);
					again.kind = K_CUT;
					again.tlen = 0;
					again.curve = 0;
					if (pl.n + 2 <= kPlanMax) {
						x.reps = static_cast<uint8_t>(x.reps - again.reps);
						done = open(i + 1, again) && open(i + 1, Plan{R_BREAK, 4, 1, K_CUT, 0, 0});
					}
				}
				break;
		}
		t += done;
	}
}

/// (corr2 genres, N9 / U10) Does style `st`'s form cut dry (a section of its
/// plan entered on a CUT)? Its VARY takes the bass out dry then (kVaryDry).
inline bool styleCutsDry(int st) {
	if (st < 0 || st >= kStyles)
		return false;
	for (int i = 0; i < kPlans[st].n; i++)
		if (kPlans[st].p[i].kind == K_CUT)
			return true;
	return false;
}

/// (corr genres, G34) The style a song's name says (GEN names a song by its
/// style), -1 = none (a name of the hand, "SONG A1").
inline int styleOfName(const char* name) {
	if (!name || !name[0])
		return -1;
	for (int k = 0; k < kStyles; k++)
		if (std::strncmp(name, kStyleNames[k], kNameLen) == 0)
			return k;
	return -1;
}

/// (corr2 genres, N6 / E16) The rack's genre a song puts on the rack at its
/// start: the one it was made for (Song::genre), else the one its name says
/// (a song named for a style, as before), kOwn = none (a name of the hand).
inline int songGenre(const Song& sg) {
	return sg.genre >= 0 && sg.genre < core::rackgen::kGenres ? static_cast<int>(sg.genre) : core::rackgen::genreOfName(sg.name);
}

/// Does `name` hold `word` (letters only, either case)? (lot 0812) A word of
/// three letters or fewer (IN, UP, END, OUT, MAX...) only as a word of its own:
/// "IN" found MAIN (a GROOVE taken for the INTRO), "UP" found SUPER.
/// (lot 0812I session2) `songNo` (1.., 0 = any): a word followed by a number
/// is that song's only ("DROP2" = the DROP of song 2, no longer song 1's).
inline bool nameHas(const char* name, const char* word, int songNo = 0) {
	if (!name || !word || !word[0])
		return false;
	size_t n = std::strlen(name), w = std::strlen(word);
	auto letter = [](char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'); };
	for (size_t i = 0; i + w <= n; i++) {
		if (w <= 3 && ((i > 0 && letter(name[i - 1])) || (i + w < n && letter(name[i + w]))))
			continue;
		if (songNo > 0 && i + w < n && name[i + w] >= '0' && name[i + w] <= '9') {
			int num = 0;
			for (size_t j = i + w; j < n && name[j] >= '0' && name[j] <= '9' && num < 1000; j++)
				num = num * 10 + (name[j] - '0');
			if (num != songNo)
				continue;
		}
		size_t k = 0;
		while (k < w) {
			char a = name[i + k], b = word[k];
			if (a >= 'a' && a <= 'z')
				a = static_cast<char>(a - 32);
			if (a != b)
				break;
			k++;
		}
		if (k == w)
			return true;
	}
	return false;
}

/// (lot 0812I session2) A role's word followed by another number than
/// `songNo` (1..): the scene is another song's ("DROP2", "BREAK3").
inline bool namedForOther(const char* name, int songNo) {
	if (!name || songNo <= 0)
		return false;
	for (int r = 0; r < kRoles; r++)
		for (const char* w : kRoleWords[r]) {
			const size_t n = std::strlen(name), l = std::strlen(w);
			for (size_t i = 0; i + l < n; i++) {
				if (name[i + l] < '0' || name[i + l] > '9')
					continue;
				size_t k = 0;
				while (k < l && (name[i + k] == w[k] || name[i + k] == w[k] + 32))
					k++;
				if (k < l || (l <= 3 && i > 0 && ((name[i - 1] >= 'A' && name[i - 1] <= 'Z') || (name[i - 1] >= 'a' && name[i - 1] <= 'z'))))
					continue;
				int num = 0;
				for (size_t j = i + l; j < n && name[j] >= '0' && name[j] <= '9' && num < 1000; j++)
					num = num * 10 + (name[j] - '0');
				if (num != songNo)
					return true;
			}
		}
	return false;
}

/// (lot 0812B) What a rack scene holds, read on the rack by the module
/// (instruments/Sentier.cpp): a drum machine with that scene (the kick), a
/// bass machine (the bass), how many machines play it (the density). A GEN
/// reads it instead of the scene's number (a BREAK scene in A3 played as the
/// GROOVE, the OUTRO as the PEAK).
struct SceneLook {
	uint8_t kick = 0;      // FORET plays that scene
	uint8_t bass = 0;      // RACINE or SPORE plays it
	uint8_t machines = 0;  // the machines that play it
};
/// How hot a scene is, from what it holds (0..1): the kick most, the bass,
/// then the machines (`most` = the most machines of a used scene).
inline float lookHeat(const SceneLook& l, int most) {
	float dens = most > 0 ? static_cast<float>(l.machines) / static_cast<float>(most) : 0.f;
	return 0.4f * (l.kick ? 1.f : 0.f) + 0.3f * (l.bass ? 1.f : 0.f) + 0.3f * dens;
}
/// (lot 0812B) Which scenes suit a role by what they hold: the parts that
/// drive (GROOVE, BUILD, DROP, PEAK) want the kick; a BREAK or an AIR wants no
/// kick, at least not the kick and the bass together.
inline bool lookSuits(int role, const SceneLook& l) {
	switch (role) {
		case R_GROOVE:
		case R_BUILD:
		case R_DROP:
		case R_PEAK: return l.kick != 0;
		case R_BREAK:
		case R_AMBI: return l.kick == 0;
		default: return true;
	}
}
inline bool lookSuitsLess(int role, const SceneLook& l) {
	return (role == R_BREAK || role == R_AMBI) ? !(l.kick && l.bass) : true;
}

// --- (lot 1212 jointures, ANALYSE_1212 genres manque 1) GEN derives the scenes it lacks ---
/// A scene GEN asks Core to make: `to` = `from` as `role` (core/SceneRoles.hpp
/// derive(): the machines that role leaves out say "nothing" there).
struct DeriveAsk {
	int8_t from = -1, to = -1, role = 0;
};
struct Derive {
	bool on = false;
	uint32_t free = 0;  // the scenes GEN may fill (nothing in them, no name)
	int n = 0;
	DeriveAsk ask[8];
};
/// Does the scene a role took lack what the role needs? A BREAK or an AIR
/// with the kick, an INTRO or an OUTRO with the bass.
inline bool deriveWanted(int role, const SceneLook& l) {
	switch (role) {
		case R_BREAK:
		case R_AMBI: return l.kick != 0;
		case R_INTRO:
		case R_OUTRO: return l.bass != 0;
		default: return false;
	}
}

/// The rack scene for `role`: a scene named for it, else the used scene at
/// its heat, jittered. `used`: a bit per rack scene that holds something
/// (0 = A1-A8 all). (lot 0812B) `look` (32, may be null): what each scene
/// holds; the used scenes are then ranked by what they hold (the calmest
/// first) and a role takes only the scenes that suit it (a BREAK without the
/// kick, a DROP with it) when there are some. No look (or nothing known on any
/// scene): their numbers, the calmest first, as before.
inline int sceneFor(int role, uint32_t used, const char (*names)[kNameLen + 1], Dice& d, const SceneLook* look = nullptr, int songNo = 0) {
	if (!used)
		used = 0xFFu;
	int list[32], n = 0;
	for (int s = 0; s < 32; s++)
		if ((used >> s) & 1u)
			list[n++] = s;
	// (lot 0812I session2) A scene named for another song's number (DROP2 for
	// song 1) is that song's: left out (unless nothing else is left).
	if (names && songNo > 0) {
		int own[32], m = 0;
		for (int k = 0; k < n; k++)
			if (!namedForOther(names[list[k]], songNo))
				own[m++] = list[k];
		if (m > 0) {
			for (int k = 0; k < m; k++)
				list[k] = own[k];
			n = m;
		}
	}
	if (names) {
		int hits[32], h = 0;
		for (int k = 0; k < n; k++)
			for (const char* w : kRoleWords[role])
				if (nameHas(names[list[k]], w, songNo)) {
					hits[h++] = list[k];
					break;
				}
		if (h > 0)
			return hits[d.range(h)];
	}
	if (look) {
		int most = 0;
		for (int k = 0; k < n; k++)
			most = look[list[k]].machines > most ? look[list[k]].machines : most;
		if (most > 0) {
			// Ranked by heat (a stable insertion sort: equal heat, the number's order).
			for (int k = 1; k < n; k++) {
				int v = list[k], j = k - 1;
				float hv = lookHeat(look[v], most);
				while (j >= 0 && lookHeat(look[list[j]], most) > hv + 1e-6f) {
					list[j + 1] = list[j];
					j--;
				}
				list[j + 1] = v;
			}
			int fit[32], f = 0;
			for (int k = 0; k < n; k++)
				if (lookSuits(role, look[list[k]]))
					fit[f++] = list[k];
			if (f == 0)
				for (int k = 0; k < n; k++)
					if (lookSuitsLess(role, look[list[k]]))
						fit[f++] = list[k];
			if (f > 0) {
				for (int k = 0; k < f; k++)
					list[k] = fit[k];
				n = f;
			}
		}
	}
	float heat = kRoleHeat[role < kRoles ? role : 0];
	int at = static_cast<int>(heat * static_cast<float>(n - 1) + 0.5f);
	if (n > 3 && d.unit() < 0.3f)
		at += d.unit() < 0.5f ? -1 : 1;
	at = at < 0 ? 0 : (at >= n ? n - 1 : at);
	return list[at];
}

// --- (lot 0812I session2) GEN's SCENES and LENGTH (GEN page, encoders 2 and 3) ---
/// The rack scenes a GEN draws from: two songs of one set no longer mix.
enum GenRange : uint8_t { GR_ALL, GR_A, GR_B, GR_C, GR_D, GR_AB, GR_CD, kGenRanges };
constexpr const char* kGenRangeNames[kGenRanges] = {"ALL", "A", "B", "C", "D", "A-B", "C-D"};
constexpr uint32_t kGenRangeMask[kGenRanges] = {0xFFFFFFFFu, 0xFFu, 0xFF00u, 0xFF0000u, 0xFF000000u, 0xFFFFu, 0xFFFF0000u};
/// The used scenes of range `r` (ALL: as they are); none used there = the whole range.
inline uint32_t genUsed(uint32_t used, int r) {
	if (r <= GR_ALL || r >= kGenRanges)
		return used;
	const uint32_t u = used & kGenRangeMask[r];
	return u ? u : kGenRangeMask[r];
}
/// The length of a song GEN makes: the style's plan, or about 10 / 20 / 30 min.
constexpr int kGenLengths = 4;
constexpr int kGenMinutes[kGenLengths] = {0, 10, 20, 30};
constexpr const char* kGenLengthNames[kGenLengths] = {"PLAN", "10 MIN", "20 MIN", "30 MIN"};
/// (lot2012 mesure) Quarter notes in a bar of the rack's meter (4 in 4/4, 3 in 6/8).
inline float barQuarters() { return static_cast<float>(core::meter::ticksPerBar()) / static_cast<float>(core::kPPQN); }
/// The bars of `minutes` at `bpm` (in the rack's meter: 4/4 as before), 0 = the plan.
inline int genTargetBars(int minutes, float bpm) {
	return minutes > 0 && bpm > 1.f ? static_cast<int>(static_cast<float>(minutes) * bpm / barQuarters() + 0.5f) : 0;
}
/// The roles a long song stretches (a pass more each in turn), then their bars.
inline bool roleStretches(int role) { return role == R_GROOVE || role == R_PEAK || role == R_DROP || role == R_AMBI; }
/// (corr genres, G31) The longest a section LENGTH makes (bars x passes).
constexpr int kSectionCap = 64;
/// Is anything known of the rack's scenes (the module looked at them)?
inline bool lookKnownAt(const SceneLook* look) {
	for (int k = 0; look && k < 32; k++)
		if (look[k].machines > 0)
			return true;
	return false;
}

/// (lot 29) Is a scene named for `role` (then the names decide, GEN looks no further)?
inline bool roleNamed(int role, uint32_t used, const char (*names)[kNameLen + 1], int songNo) {
	for (int s = 0; names && s < 32; s++)
		if (((used ? used : 0xFFu) >> s) & 1u)
			for (const char* w : kRoleWords[role])
				if (nameHas(names[s], w, songNo))
					return true;
	return false;
}
/// (lot 29) The shortest song GEN writes on PLAN, minutes at its style's tempo.
constexpr float kPlanMinutes = 4.f;

/// GEN: song `sg` made in `style` from the rack's used scenes. (lot 0812B)
/// The song keeps the rack's tempo (bpm 0) and `look` says what the scenes
/// hold (null: their numbers, as before). (lot 0812I session2) `songNo`
/// (1.., 0 = any): a scene named with another song's number is not taken;
/// `targetBars` (0 = the plan): the grooves, peaks, drops and airs a pass
/// longer in turn, then twice as long, until the song lasts that long.
inline void gen(Song& sg, int style, uint32_t seed, uint32_t used, const char (*names)[kNameLen + 1], const SceneLook* look = nullptr,
                int songNo = 0, int targetBars = 0, Derive* der = nullptr, bool turns = false) {
	style = style < 0 || style >= kStyles ? 0 : style;
	Dice d(seed);
	// (lot 1212 jointures) DERIVE: a BREAK or an AIR that would take a scene
	// with the kick (an INTRO, an OUTRO one with the bass) gets a scene of its
	// own, made by Core from the song's DROP scene (core/SceneRoles.hpp);
	// two sections of one role share it. Off (or nothing known of the
	// scenes): GEN as before, to the bit (its own dice untouched).
	int derived[kRoles];
	for (int& r : derived)
		r = -1;
	int deriveFrom = -1;
	bool lookKnown = false;
	if (der && der->on && look) {
		der->n = 0;
		for (int k = 0; k < 32; k++)
			lookKnown = lookKnown || look[k].machines > 0;
		if (lookKnown) {
			Dice d2(seed ^ 0xD3A1u);
			deriveFrom = sceneFor(R_DROP, used, names, d2, look, songNo);
		}
	}
	char keep[kNameLen + 1];
	std::memcpy(keep, sg.name, sizeof(keep));
	uint8_t end = sg.end;
	// (lot 0812B) GEN no longer gives the style's tempo (105 on a psychill made
	// at 95). (corr genres, G29) The song's own TEMPO, set by hand, stays: GEN
	// set it back to RACK after the length was made for it (480 bars for 95,
	// played at 150: 12.8 min instead of 20).
	const uint16_t bpm = sg.bpm;
	sg.clear();
	std::memcpy(sg.name, keep, sizeof(keep));
	sg.end = end;
	sg.bpm = bpm;
	sg.target = static_cast<uint16_t>(targetBars > 0 ? (targetBars > 65535 ? 65535 : targetBars) : 0);
	StylePlan pl = planOf(style, seed);  // (lot2012 styles3) AMBIENT, CLASSIC, CHILL: five forms
	if (turns)
		turnForm(pl, style, seed);  // (lot 2512, machines) the surface's
	for (int i = 0; i < pl.n && i < kSections; i++) {
		const Plan& p = pl.p[i];
		Section x;
		x.scene = static_cast<int8_t>(sceneFor(p.role, used, names, d, look, songNo));
		if (lookKnown && deriveFrom >= 0 && x.scene >= 0 && deriveWanted(p.role, look[x.scene])) {
			if (derived[p.role] < 0 && der->free && der->n < 8) {
				int to = 0;
				while (!((der->free >> to) & 1u))
					to++;
				der->free &= ~(1u << to);
				derived[p.role] = to;
				der->ask[der->n].from = static_cast<int8_t>(deriveFrom);
				der->ask[der->n].to = static_cast<int8_t>(to);
				der->ask[der->n].role = static_cast<int8_t>(p.role);
				der->n++;
			}
			if (derived[p.role] >= 0)
				x.scene = static_cast<int8_t>(derived[p.role]);
		}
		// (lot 29) The scene of the section before, for another role: nothing happened there (the
		// drop was the groove again). Another scene that suits the role when there is one; else
		// what plays changes: a build lets the bass go on its last bars.
		const int before = sg.count > 0 ? sg.s[sg.count - 1].scene : -1;
		if (turns && x.scene >= 0 && x.scene == before && p.role != pl.p[i - 1].role && !roleNamed(p.role, used, names, songNo)) {
			const uint32_t others = (used ? used : 0xFFu) & ~(1u << x.scene);
			if (others) {
				Dice dn(seed ^ (0x4E455854u + static_cast<uint32_t>(i) * 7919u));
				dn.next();
				const int sc = sceneFor(p.role, others, names, dn, look, songNo);
				if (sc >= 0 && (!lookKnownAt(look) || lookSuits(p.role, look[sc])))
					x.scene = static_cast<int8_t>(sc);
			}
			if (x.scene == before && p.role == R_BUILD && p.total() >= 8) {
				x.out = OUT_BASS;
				x.outWhen = 3;  // its last 4 bars
			}
		}
		// (lot 29) A BREAK or an AIR whose scene has the kick (no scene without one, none derived):
		// the kick leaves for the section, the bass too when the scene is the one before.
		if (turns && x.scene >= 0 && look && look[x.scene].kick && (p.role == R_BREAK || p.role == R_AMBI))
			x.out = static_cast<uint8_t>(x.scene == before && look[x.scene].bass ? OUT_KICK | OUT_BASS : OUT_KICK);
		x.bars = p.bars;
		x.reps = p.reps;
		x.kind = p.kind;
		x.tlen = p.tlen;
		x.curve = p.curve;
		// A little of the dice: a pass shorter, or a groove or a peak a pass
		// longer ((lot 0812B) the long grooves of 32 too: the dice only cut
		// the psy plans before).
		if (d.unit() < 0.25f && x.reps > 1)
			x.reps = static_cast<uint8_t>(x.reps - 1);
		else if (d.unit() < 0.2f && x.bars <= 32 && (p.role == R_GROOVE || p.role == R_PEAK) && x.reps < kRepsMax)
			x.reps = static_cast<uint8_t>(x.reps + 1);
		x.sanitize();
		sg.insert(sg.count, x);
	}
	// (lot 29) PLAN: the turns and the dice took up to a third of the plan away (a TEKNO of 2.5
	// minutes): a pass more to the grooves, the drops, the peaks, in turn, up to kPlanMinutes.
	if (turns && targetBars <= 0) {
		const int least = static_cast<int>(kPlanMinutes * static_cast<float>(kStyleTempo[style]) / 4.f);
		Dice dl(seed ^ 0x4C4F4E47u);
		dl.next();
		int at = 1 + dl.range(sg.count);
		for (int turnsLeft = 4 * sg.count; turnsLeft > 0 && sg.totalBars() < least; turnsLeft--, at++) {
			const int k = at % sg.count;
			Section& x = sg.s[k];
			if (k > 0 && k < pl.n && roleStretches(pl.p[k].role) && (x.reps + 1) * x.bars <= kSectionCap && x.reps < kRepsMax)
				x.reps = static_cast<uint8_t>(x.reps + 1);
		}
	}
	// (lot 0812I session2) LENGTH. (corr genres, G31 / T40) By sections, no
	// longer by passes (a scene repeated up to 192-288 bars, 5-9 min; FOREST 20
	// MIN opened on 3.4 min of air): first a pass more to each section that
	// stretches, in turn, up to kSectionCap bars a section (the first one, the
	// opening, as the plan has it); then new sections after them, of the same
	// role: another scene of that role when the rack has one, else the same
	// scene varied (a GROOVE without its bass on its last 4 bars, a DROP or a
	// PEAK with the rack FILL on its last 2, an AIR without its kick), up to
	// kSectionCap bars each, the last one cut to what is left. PLAN: nothing
	// of this (the song of before, to the bit).
	if (targetBars > 0) {
		int origin[kSections];  // the plan's section each section comes from
		for (int i = 0; i < sg.count; i++) {
			origin[i] = i;
			while (sg.s[i].total() > kSectionCap && sg.s[i].reps > 1)  // the dice's x3 of 32 too
				sg.s[i].reps = static_cast<uint8_t>(sg.s[i].reps - 1);
		}
		for (bool grew = true; grew && sg.totalBars() < targetBars;) {
			grew = false;
			for (int i = 1; i < sg.count && sg.totalBars() < targetBars; i++) {
				Section& x = sg.s[i];
				// a pass more only where it does not go past the length asked (the rest: sections below)
				if (origin[i] < pl.n && roleStretches(pl.p[origin[i]].role) && (x.reps + 1) * x.bars <= kSectionCap && x.reps < kRepsMax
				    && sg.totalBars() + x.bars <= targetBars + 3) {
					x.reps = static_cast<uint8_t>(x.reps + 1);
					grew = true;
				}
			}
		}
		const uint32_t u = used ? used : 0xFFu;
		Dice dv(seed ^ 0x5EC7A11u);  // its own dice: the plan's draws stay as they were
		int copies[kPlanMax] = {};
		for (bool grew = true; grew && sg.totalBars() < targetBars && sg.count < kSections;) {
			grew = false;
			for (int p = 1; p < pl.n && sg.totalBars() < targetBars && sg.count < kSections; p++) {
				const int role = pl.p[p].role;
				if (!roleStretches(role))
					continue;
				int first = -1, last = -1;
				for (int i = 0; i < sg.count; i++)
					if (origin[i] == p) {
						first = first < 0 ? i : first;
						last = i;
					}
				if (first < 0)
					continue;
				const Section& src = sg.s[first];
				Section x = src;
				x.out = OUT_NONE;
				x.outWhen = 0;
				x.fill = 0;
				x.curve = 0;
				const int left = targetBars - sg.totalBars();
				int reps = kSectionCap / (x.bars > 0 ? x.bars : 1);
				reps = reps < 1 ? 1 : (reps > kRepsMax ? kRepsMax : reps);
				const int need = left / (x.bars > 0 ? x.bars : 1);  // whole passes that fit in what is left
				x.reps = static_cast<uint8_t>(need < reps ? need : reps);
				if (need < 1) {  // the last one: what is left, by 4 bars
					int b = (left + 3) / 4 * 4;
					x.bars = static_cast<uint8_t>(b < 4 ? 4 : (b > x.bars ? x.bars : b));
					x.reps = 1;
				}
				bool other = false;
				if (copies[p]++ % 2 == 0 && src.scene >= 0) {
					const uint32_t others = u & ~(1u << src.scene);
					if (others) {
						const int sc = sceneFor(role, others, names, dv, look, songNo);
						if (sc >= 0 && sc != src.scene && (!look || !lookKnownAt(look) || lookSuits(role, look[sc]))) {
							x.scene = static_cast<int8_t>(sc);
							other = true;
						}
					}
				}
				if (other)
					x.kind = src.kind == K_FADE ? K_FADE : K_NONE;  // a fading style fades into it
				else {
					x.kind = K_NONE;
					if (role == R_GROOVE) {
						x.out = OUT_BASS;
						x.outWhen = 3;  // its last 4 bars
					}
					else if (role == R_AMBI)
						x.out = OUT_KICK;  // an air without the kick, all along
					else
						x.fill = 2;  // DROP, PEAK: the rack FILL on its last 2 bars
				}
				x.sanitize();
				const int at = last + 1;
				if (!sg.insert(at, x))
					break;
				for (int k = sg.count - 1; k > at; k--)
					origin[k] = origin[k - 1];
				origin[at] = p;
				grew = true;
			}
		}
		// Past the length by 4 bars or more (a pass of 16 or 32, a section's
		// bars rounded up): a pass less where one fits in what is over, from the
		// end; then the bars of a section added (not the plan's), by 4. The
		// length within 4 bars of the one asked (within 3 %).
		for (bool cut = true; cut && sg.totalBars() - targetBars >= 4;) {
			cut = false;
			const int over = sg.totalBars() - targetBars;
			for (int i = sg.count - 1; i >= 1 && !cut; i--) {
				Section& x = sg.s[i];
				if (origin[i] < pl.n && roleStretches(pl.p[origin[i]].role) && x.reps > 1 && x.bars <= over) {
					x.reps = static_cast<uint8_t>(x.reps - 1);
					cut = true;
				}
			}
			for (int i = sg.count - 1; i >= 1 && !cut; i--) {
				Section& x = sg.s[i];
				bool added = false;
				for (int k = 0; k < i; k++)
					added = added || origin[k] == origin[i];
				if (added && x.reps == 1 && x.bars > 4) {
					const int b = x.bars - over / 4 * 4;
					x.bars = static_cast<uint8_t>(b < 4 ? 4 : b);
					cut = true;
				}
			}
		}
	}
	// Two sections in a row on the same scene and nothing between them: one.
	// (corr genres) Not when they vary otherwise, nor past kSectionCap bars
	// with LENGTH (a GEN without LENGTH or variations: as before).
	for (int i = 1; i < sg.count;) {
		Section& a = sg.s[i - 1];
		const Section& b = sg.s[i];
		const bool sameVary = a.out == b.out && a.outWhen == b.outWhen && a.fill == b.fill;
		const bool fits = targetBars <= 0 || (a.reps + b.reps) * a.bars <= kSectionCap;
		if (a.scene == b.scene && b.kind == K_NONE && a.bars == b.bars && a.reps + b.reps <= kRepsMax && sameVary && fits) {
			a.reps = static_cast<uint8_t>(a.reps + b.reps);
			sg.erase(i);
		}
		else
			i++;
	}
}

/// (corr genres, G33) A song GEN made at a LENGTH (`target` > 0) brought back
/// within 10 % of `before` bars after a MUTATE (x0.90 .. x1.41 before): no
/// section past kSectionCap, then a pass less (or half its bars) where it
/// is too long, a pass more where it is too short, the largest that fits
/// first. No LENGTH (PLAN, a song of the hand): nothing (as before).
inline void keepLength(Song& sg, int before) {
	if (sg.target == 0 || before <= 0)
		return;
	for (int i = 0; i < sg.count; i++) {
		Section& x = sg.s[i];
		while (x.total() > kSectionCap && x.reps > 1)
			x.reps = static_cast<uint8_t>(x.reps - 1);
		while (x.total() > kSectionCap && x.bars > 1)
			x.bars = static_cast<uint8_t>(x.bars / 2);
	}
	const int lo = (before * 9 + 9) / 10, hi = before * 11 / 10;
	for (int guard = 0; guard < 1024; guard++) {
		const int t = sg.totalBars();
		int best = -1;
		if (t > hi) {
			for (int i = 0; i < sg.count; i++)
				if (sg.s[i].reps > 1 && sg.s[i].bars <= t - lo && (best < 0 || sg.s[i].bars > sg.s[best].bars))
					best = i;
			if (best >= 0) {
				sg.s[best].reps = static_cast<uint8_t>(sg.s[best].reps - 1);
				continue;
			}
			for (int i = 0; i < sg.count; i++) {
				const Section& x = sg.s[i];
				if (x.bars >= 2 && (x.bars / 2) * x.reps <= t - lo && (best < 0 || x.total() > sg.s[best].total()))
					best = i;
			}
			if (best < 0)
				break;
			sg.s[best].bars = static_cast<uint8_t>(sg.s[best].bars / 2);
		}
		else if (t < lo) {
			for (int i = 0; i < sg.count; i++) {
				const Section& x = sg.s[i];
				if (x.reps < kRepsMax && x.total() + x.bars <= kSectionCap && x.bars <= hi - t && (best < 0 || x.bars > sg.s[best].bars))
					best = i;
			}
			if (best < 0)
				break;
			sg.s[best].reps = static_cast<uint8_t>(sg.s[best].reps + 1);
		}
		else
			break;
	}
}

inline void mutateOnce(Song& sg, float amount, uint32_t seed);
constexpr int kMutateLeast = 64, kMutateMost = 320;  // (lot 29) bars: 2 and 9 minutes at 140
/// MUTATE: the song moved a little (`amount` 0..1); the scenes and their order stay.
/// (lot 29) Always something: a short song came out as it went in.
inline void mutate(Song& sg, float amount, uint32_t seed) {
	const Song was = sg;
	Song some = sg;
	// It gets no longer than kMutateMost bars, no shorter than kMutateLeast, when it was not already:
	// END EVOLVE, a mutation a turn, made songs ten times as long.
	const int least = std::min(was.totalBars(), kMutateLeast), most = std::max(was.totalBars(), kMutateMost);
	for (int tries = 0; tries < 12 && amount > 0.f; tries++) {
		mutateOnce(sg, amount, seed + static_cast<uint32_t>(tries) * 2654435761u);
		const int bars = sg.totalBars();
		if (!sg.sameSections(was)) {
			if (bars >= least && bars <= most)
				return;
			some = sg;
		}
		sg = was;
	}
	sg = some;
}
/// (corr genres, G33) A song GEN made at a LENGTH keeps it within 10 %.
inline void mutateOnce(Song& sg, float amount, uint32_t seed) {
	const int before = sg.totalBars();
	Dice d(seed);
	amount = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	for (int i = 0; i < sg.count; i++) {
		Section& x = sg.s[i];
		if (d.unit() < amount * 0.5f) {  // the length: twice or half
			// (lot 29) a long one is halved more often than doubled, a short one doubled: MUTATE again
			// and again (END EVOLVE) went to songs three times as long, or a third
			const int t = x.total();
			if (d.unit() < (t <= 8 ? 0.75f : t <= 16 ? 0.55f : t <= 32 ? 0.4f : 0.2f) && x.bars * 2 <= kBarsMax)
				x.bars = static_cast<uint8_t>(x.bars * 2);
			else if (x.bars >= 8)
				x.bars = static_cast<uint8_t>(x.bars / 2);
		}
		if (d.unit() < amount * 0.5f) {  // a pass more or less
			int r = x.reps + (d.unit() < (x.total() <= 16 ? 0.4f : x.total() <= 32 ? 0.55f : 0.7f) ? -1 : 1);
			int most = x.reps > 4 ? x.reps : 4;  // (v10) a GEN's x6 is no longer cut to 4
			x.reps = static_cast<uint8_t>(r < 1 ? 1 : (r > most ? most : r));
		}
		if (i > 0 && d.unit() < amount * 0.4f) {  // another way in
			static const uint8_t kinds[] = {K_NONE, K_CUT, K_BUILD, K_BREAKDOWN, K_FADE};
			x.kind = kinds[d.range(5)];
			x.curve = (x.kind == K_BUILD || x.kind == K_BREAKDOWN) && d.unit() < 0.5f ? 1 : 0;
		}
		if (x.kind != K_NONE && d.unit() < amount * 0.4f) {
			int t = x.tlen + (d.unit() < 0.5f ? -1 : 1);
			x.tlen = static_cast<uint8_t>(t < 0 ? 0 : (t >= kTransLens ? kTransLens - 1 : t));
		}
		x.sanitize();
	}
	if (sg.end == END_LOOP || endRenews(sg.end)) {  // (lot 2512, machines) CHANCE, where the song comes round; its own dice
		Dice c(seed ^ 0x43484E43u);
		for (int i = 1; i + 1 < sg.count; i++) {
			Section& x = sg.s[i];
			if (c.unit() < amount * 0.12f)
				x.chance = static_cast<uint8_t>(x.chance < 100 ? 100 : 40 + 10 * c.range(5));
		}
	}
	keepLength(sg, before);
}

// --- the patch ------------------------------------------------------------------------------------
/// A section as text: "A3 8x2 BUILD4~" (scene, bars x reps, kind + its bars, ~ = curve); "--" = stays.
inline void sectionText(const Section& x, char* out, size_t size) {
	char tag[4];
	sceneTag(x.scene, tag, sizeof(tag));
	if (x.kind == K_NONE)
		std::snprintf(out, size, "%s %dx%d", tag, x.bars, x.reps);
	else
		std::snprintf(out, size, "%s %dx%d %s%d%s", tag, x.bars, x.reps, kKindNames[x.kind], x.transBars(), x.curve ? "~" : "");
}
/// The six numbers of a section, for the patch (the JSON of the module).
inline void sectionPack(const Section& x, int v[6]) {
	v[0] = x.scene;
	v[1] = x.bars;
	v[2] = x.reps;
	v[3] = x.kind;
	v[4] = x.tlen;
	v[5] = x.curve;
}
inline Section sectionUnpack(const int v[6]) {
	Section x;
	x.scene = static_cast<int8_t>(v[0] < -1 || v[0] > 31 ? -1 : v[0]);
	x.bars = static_cast<uint8_t>(v[1] < 1 ? 1 : (v[1] > kBarsMax ? kBarsMax : v[1]));
	x.reps = static_cast<uint8_t>(v[2] < 1 ? 1 : (v[2] > kRepsMax ? kRepsMax : v[2]));
	x.kind = static_cast<uint8_t>(v[3] < 0 || v[3] >= kKinds ? 0 : v[3]);
	x.tlen = static_cast<uint8_t>(v[4] < 0 || v[4] >= kTransLens ? 2 : v[4]);
	x.curve = v[5] ? 1 : 0;
	return x;
}
/// (lot 1212 jointures) The three numbers of a section's variation (OUT, WHEN,
/// FILL), after the six of before in the patch: a patch from before has six,
/// its sections vary in nothing.
inline void sectionPackVary(const Section& x, int v[3]) {
	v[0] = x.out;
	v[1] = x.outWhen;
	v[2] = x.fill;
}
/// (lot2012 core2) JUMP and its times, after the nine in the patch (absent: none).
inline void sectionPackJump(const Section& x, int v[2]) {
	v[0] = x.jumpTo;
	v[1] = x.jumpTimes;
}
/// (lot 2512, machines) CHANCE, the twelfth number (absent: 100).
inline int sectionNumbers(const Section& x) { return x.chance != 100 ? 12 : (x.jumpTo >= 0 ? 11 : 9); }
inline uint8_t chanceUnpack(int v) { return static_cast<uint8_t>(v < 10 ? 10 : (v > 100 ? 100 : v)); }
inline void sectionUnpackJump(Section& x, const int v[2]) {
	x.jumpTo = static_cast<int8_t>(v[0] < -1 || v[0] >= kSections ? -1 : v[0]);
	x.jumpTimes = static_cast<uint8_t>(v[1] < 1 ? 1 : (v[1] > kRepsMax ? kRepsMax : v[1]));
}
inline void sectionUnpackVary(Section& x, const int v[3]) {
	x.out = static_cast<uint8_t>(v[0] < 0 || v[0] >= kOuts ? 0 : v[0]);
	x.outWhen = static_cast<uint8_t>(v[1] < 0 || v[1] >= kVaryWhens ? 0 : v[1]);
	x.fill = static_cast<uint8_t>(v[2] < 0 || v[2] >= kVaryWhens ? 0 : v[2]);
}


}  // namespace sentier
