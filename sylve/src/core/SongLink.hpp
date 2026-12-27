#pragma once
// (v3 SENTIER) The song mode's line to Push Core. Pure C++17, atomics only,
// nothing allocated (tests/test_sentier.cpp).
//
// SENTIER (machines/sentier/) plays a song: a list of sections, each a rack
// scene for some bars. It never calls into a machine: it asks Push Core,
// which launches the rack scene exactly as its Session page does (a tap of
// the scene button on the bar, or a transition of ORAGE's kinds landing on
// the section's first bar: transition::Conductor). Core publishes back the
// rack scene that plays and a count of the landings, so SENTIER sees the
// hand take over (a scene launched that it did not ask for).
//
//   SENTIER, its audio thread:  SongLink::get().ask(scene, kind, bars, curve, now)
//                               SongLink::get().alive(frame, playing)
//   Core, its audio thread:     take(ask, seen) -> launch / start a transition
//                               publish(playing scene, landings)
//
// While a song plays (alive() within the last half second), Core's chains of
// rack scenes wait: the song decides what comes next.
#include "Quantum.hpp"
#include <atomic>
#include <cstdint>
#include <cstdio>

namespace core {

struct SongLink {
	/// What SENTIER asks: `scene` 0..31, `kind` a transition::Kind (0 = none:
	/// the scene on the next bar line, as a tap; `now`: at once), `bars` of the
	/// transition (1..16), `curve`: with the rack ENERGY curve.
	struct Ask {
		int scene = -1;
		int kind = 0;
		int bars = 1;
		bool curve = false;
		bool now = false;
	};
	/// gen << 16 | now << 15 | curve << 14 | bars - 1 (4 bits) << 10 | kind (3 bits) << 6 | scene (6 bits)
	qt::Timed<uint32_t> asked{0};
	/// The engine frame SENTIER last said it plays at (a song under way), its module id.
	qt::Stamp aliveFrame{-1000000};
	std::atomic<int64_t> owner{-1};
	/// (v10 console, pass 2) The ask SENTIER takes back (HOLD, CLEAR, the song
	/// stopped): count << 16 | the number of that ask (a newer ask is never taken back).
	qt::Timed<uint32_t> withdrawn{0};
	/// Core: the frame it last said its ARRANGE plays at.
	qt::Stamp arrangeFrame{-1000000};
	// --- Core -> SENTIER ---
	qt::Timed<int> playing{-1};       // the rack scene that plays (-1 none)
	qt::Timed<uint32_t> landings{0};  // one more each time a rack scene lands

	static constexpr int64_t kAliveFrames = 24000;  // half a second at 48 kHz

	// --- (lot 1212 jointures, ANALYSE_1212 chaine M3) ---
	/// What the section that plays wants now (sentier::kVaryKick / Bass /
	/// Fill): Core takes the kick out of FORET, RACINE / SPORE out of its mix,
	/// the rack FILL on, while the song is alive; 0 otherwise.
	qt::Timed<uint8_t> vary{0};
	/// The song waits on HOLD (asked by PLAY) in a section with an OUT: the
	/// frame SENTIER last said its mutes stay, though no song plays.
	qt::Stamp heldFrame{-1000000};
	bool varyHeld(int64_t frame) const {
		int64_t f = heldFrame.load(std::memory_order_relaxed);
		return frame - f >= 0 && frame - f < kAliveFrames;
	}
	/// The tick the section that plays ends at, when another scene follows (-1
	/// if not): the steps on LAST (Core's sceneEnd).
	qt::Timed<int64_t> sectionEnd{-1};
	/// The scenes SENTIER's GEN asks Core to derive (batch << 24 | from << 16 | to << 8 |
	/// role), a ring; `derives` counts them (Core keeps how many it took).
	/// (corrjeu) `batch`: the GEN (1..255); role kUnderive = that GEN's scenes back (Undo).
	static constexpr int kDeriveRing = 32;
	static constexpr int kUnderive = 0xFF;
	qt::Timed<uint32_t> deriveAsk[kDeriveRing] = {};
	qt::Timed<uint32_t> derives{0};
	void askUnderive(int batch) { pushDerive(0, 0, kUnderive, batch); }
	void askDerive(int from, int to, int role, int batch = 0) {
		if (from >= 0 && from <= 31 && to >= 0 && to <= 31 && role >= 0 && role <= 7)
			pushDerive(from, to, role, batch);
	}
	void pushDerive(int from, int to, int role, int batch) {
		uint32_t n = derives.load(std::memory_order_relaxed);
		deriveAsk[n % kDeriveRing].store(static_cast<uint32_t>(batch & 0xFF) << 24 | static_cast<uint32_t>(from) << 16 | static_cast<uint32_t>(to) << 8 | static_cast<uint32_t>(role),
		                                 std::memory_order_relaxed);
		derives.store(n + 1, std::memory_order_release);
	}
	// --- (lot 1212 jointures, ANALYSE_1212 chaine M1) REC SONG (core/SongRec.hpp) ---
	/// SENTIER asks a file for its song (its name and tempo written first); the
	/// bar it starts on and the bar it ends on come after (-1 until known).
	qt::Timed<uint32_t> recAsk{0};
	char recName[16] = {};
	qt::Timed<float> recBpm{0.f};
	qt::Timed<int64_t> recGoBar{-1};
	qt::Timed<int64_t> recEndBar{-1};
	qt::Timed<bool> recEndTail{false};
	/// Core: the file is open and the song is recorded (SENTIER's badge).
	qt::Timed<bool> recOn{false};
	void askRecSong(const char* name, float bpm) {
		std::snprintf(recName, sizeof(recName), "%s", name ? name : "");
		recBpm.store(bpm, std::memory_order_relaxed);
		recGoBar.store(-1, std::memory_order_relaxed);
		recEndBar.store(-1, std::memory_order_relaxed);
		recAsk.store(recAsk.load(std::memory_order_relaxed) + 1, std::memory_order_release);
	}
	void recSongGo(int64_t bar) { recGoBar.store(bar, std::memory_order_release); }
	void recSongEnd(int64_t bar, bool tail) {
		recEndTail.store(tail, std::memory_order_relaxed);
		recEndBar.store(bar, std::memory_order_release);
	}
	/// Core: the next derive since `seen` (its counter). False: none.
	bool takeDerive(uint32_t& seen, int& from, int& to, int& role, int& batch) const {
		uint32_t n = derives.load(std::memory_order_acquire);
		if (seen == n)
			return false;
		if (n - seen > static_cast<uint32_t>(kDeriveRing))
			seen = n - kDeriveRing;  // the oldest were written over
		uint32_t v = deriveAsk[seen % kDeriveRing].load(std::memory_order_relaxed);
		seen++;
		from = static_cast<int>((v >> 16) & 0xFFu);
		to = static_cast<int>((v >> 8) & 0xFFu);
		role = static_cast<int>(v & 0xFFu);
		batch = static_cast<int>(v >> 24);
		return true;
	}

	/// SENTIER: ask `scene` (see Ask).
	void ask(int scene, int kind, int bars, bool curve, bool now) {
		if (scene < 0 || scene > 63)
			return;
		kind = kind < 0 ? 0 : (kind > 7 ? 7 : kind);
		bars = bars < 1 ? 1 : (bars > 16 ? 16 : bars);
		uint32_t g = (asked.load(std::memory_order_relaxed) >> 16) + 1;
		asked.store((g << 16) | (now ? 1u << 15 : 0u) | (curve ? 1u << 14 : 0u) | (static_cast<uint32_t>(bars - 1) << 10)
		                | (static_cast<uint32_t>(kind) << 6) | static_cast<uint32_t>(scene),
		            std::memory_order_release);
	}
	/// Core: the ask since `seen` (its own counter), false when none.
	bool take(Ask& a, uint32_t& seen) const {
		uint32_t v = asked.load(std::memory_order_acquire);
		if ((v >> 16) == (seen >> 16))
			return false;
		seen = v;
		a.scene = static_cast<int>(v & 0x3Fu);
		a.kind = static_cast<int>((v >> 6) & 0x7u);
		a.bars = static_cast<int>((v >> 10) & 0xFu) + 1;
		a.curve = ((v >> 14) & 1u) != 0;
		a.now = ((v >> 15) & 1u) != 0;
		return true;
	}
	/// SENTIER: what it asked last is not to land (nothing when it has).
	void withdraw() {
		uint32_t n = (withdrawn.load(std::memory_order_relaxed) >> 16) + 1;
		withdrawn.store((n << 16) | (asked.load(std::memory_order_relaxed) >> 16), std::memory_order_release);
	}
	/// Core, after take(): true when the ask taken last (`seen`, its counter) is taken back.
	bool takeWithdraw(uint32_t seen, uint32_t& withdrawnSeen) const {
		uint32_t v = withdrawn.load(std::memory_order_acquire);
		if ((v >> 16) == (withdrawnSeen >> 16))
			return false;
		withdrawnSeen = v;
		return (v & 0xFFFFu) == (seen >> 16);
	}
	/// Core, every sample: its ARRANGE plays, or not.
	void publishArrange(bool plays, int64_t frame) {
		arrangeFrame.store(plays ? frame : -1000000, std::memory_order_relaxed);
	}
	/// SENTIER: an ARRANGE plays now (its song would fight it for the scenes).
	bool arrangePlays(int64_t frame) const {
		int64_t f = arrangeFrame.load(std::memory_order_relaxed);
		return frame - f >= 0 && frame - f < kAliveFrames;
	}
	/// SENTIER, every sample a song plays.
	void alive(int64_t frame, int64_t who) {
		aliveFrame.store(frame, std::memory_order_relaxed);
		owner.store(who, std::memory_order_relaxed);
	}
	/// SENTIER: the song stopped.
	void quiet(int64_t who) {
		if (owner.load(std::memory_order_relaxed) == who)
			aliveFrame.store(-1000000, std::memory_order_relaxed);
	}
	/// Core: a song plays now (its chains of scenes wait).
	bool songPlays(int64_t frame) const {
		int64_t f = aliveFrame.load(std::memory_order_relaxed);
		return frame - f >= 0 && frame - f < kAliveFrames;
	}
	/// Core, every sample.
	void publish(int scene, uint32_t landed) {
		playing.store(scene, std::memory_order_relaxed);
		landings.store(landed, std::memory_order_relaxed);
	}

	static SongLink& get() {
		static SongLink l;
		return l;
	}
};

/// (v10 console, pass 2) Core's memory of SENTIER's last ask: what HOLD takes
/// back is that one only, never a scene of the hand.
struct SongAsk {
	int scene = -1;
	uint32_t landings = 0;  // Core's count when it was asked

	void asked(int s, uint32_t landed) {
		scene = s;
		landings = landed;
	}
	/// The transition under way is the song's.
	bool ownsTransition(bool active, int target) const { return scene >= 0 && active && target == scene; }
	/// The scene waiting for its bar is the song's (nothing landed since: the
	/// same scene asked later by the hand is the hand's).
	bool ownsWaiting(int waiting, uint32_t landed) const { return scene >= 0 && waiting == scene && landed == landings; }
};

}  // namespace core
