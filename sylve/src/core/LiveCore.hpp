#pragma once
// LIVE batch (2026-11-05): what Push Core decides for the stage, kept free of
// Rack so that tests/test_live_core.cpp checks it. Push Core
// (core/PushCore.cpp) does the Rack side: the buttons, the params, the display.
//
//   TransportGuard  CONCERT MODE: Play / Stop stop the music only held half a
//                   second or with Shift; a short press says HOLD TO STOP.
//   GainRamp        every level and mute of a mixer channel moves in 5 ms (no
//                   click); GLIDE (Volume > MIX, encoder 8) makes the next
//                   change of a channel a fade of 1 beat ... 8 bars.
//   PendingMix      a mute / solo asked while the clock runs lands on the next
//                   bar line (the upper button blinks red meanwhile).
//   upperLed        the upper row says who plays: full = it sounds, dim =
//                   silent or muted, blink = waiting for the bar, red = cut,
//                   slow red blink = no mixer channel (a ninth machine uncabled).
//   KeyBook         Scales: the key / mood asked lands on the next bar (Shift =
//                   now); 8 key memories on the scene buttons; its own Undo.
//   phraseText      "DROP1 13/16 > BREAK": the rack scene that plays, the bar of
//                   its phrase, where it goes.
//   shiftLine       the Shift line of every page, with that phrase.
// Nothing here allocates.
#include "Shared.hpp"
#include "Undo.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace livecore {

// --- CONCERT MODE: Play and Stop ---------------------------------------------------
struct TransportGuard {
	static constexpr double kHoldSeconds = 0.5;  // core::kSceneStoreSeconds: the same hand
	enum Which { PLAY = 0, STOP = 1 };
	enum Act { NONE, NOW, TOLD };

	int held = -1;     // the button held whose act waits for the half second, -1 none
	double since = 0.0;

	/// A press. `guarded`: it would stop the music (the clock runs) and CONCERT
	/// MODE is on. NOW: do it now (Shift, or nothing to guard); TOLD: say
	/// "HOLD TO STOP", it acts if still held after kHoldSeconds (advance()).
	Act press(int which, bool shift, bool guarded, double now) {
		if (!guarded || shift) {
			held = -1;
			return NOW;
		}
		held = which;
		since = now;
		return TOLD;
	}
	/// Its release: before the half second, nothing was done.
	void release(int which) {
		if (held == which)
			held = -1;
	}
	/// At each frame: the button whose hold is long enough now (-1 none); once.
	int advance(double now) {
		if (held < 0 || now - since < kHoldSeconds)
			return -1;
		int w = held;
		held = -1;
		return w;
	}
};

// --- GLIDE and the 5 ms ramp -------------------------------------------------------
constexpr int kGlideCount = 6;
inline const char* glideName(int i) {
	static const char* kNames[kGlideCount] = {"off", "1 beat", "1 bar", "2 bars", "4 bars", "8 bars"};
	return kNames[i < 0 ? 0 : (i >= kGlideCount ? kGlideCount - 1 : i)];
}
/// The length of glide `i` in beats (0 = no glide: the 5 ms ramp).
inline double glideBeats(int i) {
	static const double kBeats[kGlideCount] = {0.0, 1.0, 4.0, 8.0, 16.0, 32.0};
	return kBeats[i < 0 ? 0 : (i >= kGlideCount ? kGlideCount - 1 : i)];
}
inline double glideSeconds(int i, double bpm) { return bpm > 1.0 ? glideBeats(i) * 60.0 / bpm : 0.0; }

/// The gain of one mixer channel, at every sample. Any change of its target
/// is a straight line of kClickSeconds (no click); after glide(), the next
/// change is a fade of that many seconds instead.
/// (lot 0812C live, ANALYSE_0712 D4) The fade is a straight line in dB, not
/// in gain: a fade out was still -2.5 dB at a quarter, -12 dB at three
/// quarters and fell from -20 dB in its last tenth ("nothing moves, then it
/// drops"); now it goes down evenly to the ear (-12 dB at a quarter of a fade
/// to silence, -24 at half, -36 at three quarters), silence counted as
/// kFloorDb, the last step to 0 exact. Its length is the same as before.
struct GainRamp {
	static constexpr float kClickSeconds = 0.005f;
	static constexpr float kArmSeconds = 30.f;  // a glide asked and never used is forgotten
	static constexpr float kFloorDb = -48.f;    // (lot 0812C live) silence, for a fade in dB
	float now = 0.f;
	float target = 0.f;
	float step = 0.f;      // per sample, toward target
	float armed = 0.f;     // seconds of the next change's fade (0 = none)
	float armLeft = 0.f;   // seconds before an armed glide is forgotten
	bool started = false;
	bool gliding = false;  // the line under way is a glide
	// (lot 0812C live) the glide in dB: from, to, where it is (0..1), per sample.
	float dbFrom = 0.f, dbTo = 0.f, x = 0.f, dx = 0.f;

	static float toDb(float g) {
		g = std::fabs(g);
		float db = g > 1e-9f ? 20.f * std::log10(g) : kFloorDb;
		return db < kFloorDb ? kFloorDb : db;
	}
	static float fromDb(float db) { return std::exp(db * 0.11512925465f); }  // ln(10) / 20

	/// The next change of target fades over `seconds` (<= 0: none).
	void glide(float seconds) {
		armed = seconds > 0.f ? seconds : 0.f;
		armLeft = kArmSeconds;
	}
	/// A glide under way stops being one (an encoder took the level): the rest
	/// of the way in 5 ms.
	void unglide() {
		armed = 0.f;
		gliding = false;
		step = 0.f;
	}
	/// One sample: the gain for target `t` (`dt`: the sample time).
	float next(float t, float dt) {
		if (!started) {
			started = true;
			now = target = t;
			return now;
		}
		if (armed > 0.f) {
			armLeft -= dt;
			if (armLeft <= 0.f)
				armed = 0.f;
		}
		if (t != target) {
			target = t;
			float span = armed > 0.f ? armed : kClickSeconds;
			gliding = armed > 0.f;
			armed = 0.f;
			float samples = span / (dt > 0.f ? dt : 1.f / 48000.f);
			step = std::fabs(target - now) / (samples > 1.f ? samples : 1.f);
			if (gliding && (now < 0.f || target < 0.f))
				gliding = false;  // (a gain below 0: the straight line of before)
			if (gliding) {
				dbFrom = toDb(now);
				dbTo = toDb(target);
				x = 0.f;
				dx = 1.f / (samples > 1.f ? samples : 1.f);
			}
		}
		if (gliding && now != target) {
			x += dx;
			if (x >= 1.f || dbFrom == dbTo)
				now = target;
			else {
				now = fromDb(dbFrom + (dbTo - dbFrom) * x);
			}
		}
		else if (now != target) {
			if (step <= 0.f)  // (after unglide())
				step = std::fabs(target - now) * dt / kClickSeconds;
			if (std::fabs(target - now) <= step)
				now = target;
			else
				now += now < target ? step : -step;
		}
		if (now == target)
			gliding = false;
		return now;
	}
	bool silent() const { return now == 0.f && target == 0.f; }
};

// --- mutes on the bar ----------------------------------------------------------------
/// The mixer channels: Core's sixteen (2026-11-20, volume2: were eight), then
/// the sixteen tracks of a MindMeld console.
constexpr int kCoreMix = 16;
constexpr int kMixChannels = kCoreMix + 16;
inline int coreIndex(int ch) { return ch; }
inline int consoleIndex(int track) { return kCoreMix + track; }

struct PendingMix {
	int8_t mute[kMixChannels];  // -1 nothing waits, 0 / 1 the value asked
	int8_t solo[kMixChannels];

	PendingMix() { clear(); }
	void clear() {
		std::memset(mute, -1, sizeof(mute));
		std::memset(solo, -1, sizeof(solo));
	}
	static bool valid(int i) { return i >= 0 && i < kMixChannels; }
	/// Asked for the next bar. The same channel asked again while it waits:
	/// the ask is taken back (false: nothing waits any more).
	bool ask(int i, bool isSolo, bool value) {
		if (!valid(i))
			return false;
		int8_t& v = isSolo ? solo[i] : mute[i];
		if (v >= 0) {
			v = -1;
			return false;
		}
		v = value ? 1 : 0;
		return true;
	}
	bool waiting(int i) const { return valid(i) && (mute[i] >= 0 || solo[i] >= 0); }
	bool waiting(int i, bool isSolo) const { return valid(i) && (isSolo ? solo[i] : mute[i]) >= 0; }
	bool any() const {
		for (int i = 0; i < kMixChannels; i++)
			if (waiting(i))
				return true;
		return false;
	}
	/// On the bar line (or the clock stopped): f(index, isSolo, value) for each.
	template <typename F>
	void land(F&& f) {
		for (int i = 0; i < kMixChannels; i++) {
			if (mute[i] >= 0) {
				int v = mute[i];
				mute[i] = -1;
				f(i, false, v != 0);
			}
			if (solo[i] >= 0) {
				int v = solo[i];
				solo[i] = -1;
				f(i, true, v != 0);
			}
		}
	}
};

// --- the upper row: who plays ----------------------------------------------------------
struct UpperState {
	bool focus = false;
	bool muted = false;       // cut on its mixer channel
	bool sounds = false;      // its channel carries a signal (or it plays, on a console)
	bool waiting = false;     // a scene / a stop waits for the bar
	bool muteWaiting = false; // a mute / solo waits for the bar
	bool noChannel = false;   // it wants a channel and has none: silent
};
/// (2026-11-12, final) The colour of the button `i` of the row above for a
/// machine not in front: amber and yellow in turn, so that two neighbours are
/// never alike and none looks like the machine in front (green). The Push 1's
/// row has four colours, red says "cut": seven machines cannot each have one.
inline push::ButtonColor rowColor(int i) {
	return (i & 1) ? push::ButtonColor::Yellow : push::ButtonColor::Amber;
}
/// `own`: the machine's colour; `slowOn`: the phase of a slow blink (1 Hz).
inline void upperLed(const UpperState& s, push::ButtonColor own, bool slowOn, push::ButtonColor& color, push::Led& led) {
	using push::ButtonColor;
	using push::Led;
	if (s.noChannel) {
		color = ButtonColor::Red;
		led = slowOn ? Led::Full : Led::Off;
	}
	else if (s.muteWaiting) {
		color = ButtonColor::Red;
		led = Led::Blink;
	}
	else if (s.muted) {
		color = ButtonColor::Red;
		led = s.focus ? Led::Full : Led::Dim;
	}
	else if (s.waiting) {
		color = s.focus ? ButtonColor::Green : own;
		led = Led::Blink;
	}
	else {
		color = s.focus ? ButtonColor::Green : own;
		led = s.sounds ? Led::Full : Led::Dim;
	}
}

// --- Scales: the key on the bar, its memories, its Undo -----------------------------------
struct Key {
	int root = 0;
	int mood = 0;
	bool operator==(const Key& k) const { return root == k.root && mood == k.mood; }
	bool operator!=(const Key& k) const { return !(*this == k); }
};
struct KeyBook {
	static constexpr int kMemories = push::kSceneButtons;
	Key mem[kMemories];
	uint8_t used = 0;     // bit n: memory n holds a key
	Key next;             // the key asked for the next bar
	bool pending = false;
	core::UndoStack<Key> undo;

	bool has(int n) const { return n >= 0 && n < kMemories && ((used >> n) & 1u); }
	void store(int n, const Key& k) {
		if (n < 0 || n >= kMemories)
			return;
		mem[n] = k;
		used = static_cast<uint8_t>(used | (1u << n));
	}
	/// The memory that holds `k` (the first), -1 none.
	int find(const Key& k) const {
		for (int n = 0; n < kMemories; n++)
			if (has(n) && mem[n] == k)
				return n;
		return -1;
	}
	/// Key `k` asked while the key is `now`. `onBar`: it waits for the bar
	/// (the clock runs, no Shift); else it is the key at once. True: the key
	/// is to change now (the caller writes it, after keep()).
	bool ask(const Key& k, const Key& now, bool onBar) {
		if (onBar) {
			pending = k != now;
			next = k;
			return false;
		}
		pending = false;
		return k != now;
	}
	/// On the bar line (or the clock stopped): the key to write, false none.
	bool land(Key& out) {
		if (!pending)
			return false;
		pending = false;
		out = next;
		return true;
	}
	/// Before the key changes: what Undo puts back.
	void keep(const Key& now, const char* what) {
		if (Key* s = undo.keep("%s", what))
			*s = now;
	}
};

// --- the phrase of the rack scene that plays ------------------------------------------
/// "DROP1 13/16 > BREAK" (17 characters at most: a display block); `bar` < 1:
/// no count ("DROP1 > BREAK"); `to` null or empty: nowhere to go.
inline void phraseText(char* out, size_t size, const char* name, int bar, int total, const char* to) {
	char count[16] = "";
	if (bar >= 1 && total >= 1)
		std::snprintf(count, sizeof(count), " %d/%d", bar, total);
	char buf[48];
	if (to && to[0])
		std::snprintf(buf, sizeof(buf), "%s%s>%s", name ? name : "", count, to);
	else
		std::snprintf(buf, sizeof(buf), "%s%s", name ? name : "", count);
	std::snprintf(out, size, "%.17s", buf);
}

/// The line Shift shows on every page, with the phrase: four blocks
///   "A Dreamy Dorian  140.0bpm sw 12%  bar 33.2         DROP1 13/16>BREAK"
/// `phrase` empty: the line of before (wall::globalLine).
/// (corr genres, T34) `eighths`: Core's swing in eighths, "140bpm sw60% 8T".
inline void shiftLine(char* out, size_t size, const char* rootName, const char* moodName, const char* modeName, float bpm,
                      float swing, bool running, int64_t tick, const char* phrase, bool eighths = false) {
	char key[32], tempo[24], where[24];
	std::snprintf(key, sizeof(key), "%s %s %s", rootName, moodName, modeName);
	if (eighths)
		std::snprintf(tempo, sizeof(tempo), "%.0fbpm sw%d%% 8T", static_cast<double>(bpm), static_cast<int>(std::lround(swing * 100.f)));
	else
		std::snprintf(tempo, sizeof(tempo), "%.1fbpm sw %d%%", static_cast<double>(bpm), static_cast<int>(std::lround(swing * 100.f)));
	if (running)
		std::snprintf(where, sizeof(where), "bar %d.%d", static_cast<int>(core::meter::barIndex(tick)) + 1,
		              core::meter::beatInBar(tick) + 1);
	else
		std::snprintf(where, sizeof(where), "stopped");
	std::snprintf(out, size, "%-17.16s%-17.16s%-17.16s%.17s", key, tempo, where, phrase ? phrase : "");
}

// --- (2026-11-18, fix4) the buttons over a page of Core ------------------------------
/// What lights a forwarded button over Session, Volume or Scales (charter,
/// live 12: lit = it acts, dark = it does nothing). Push Core fills it from
/// its state (PushCore::overPageLed).
struct OverPage {
	bool session = false, wall = false, mood = false;
	bool coreWall = false;      // the wall shows Core's own channels
	bool insertPage = false;    // ... on INSERT / INSERT 2
	bool focused = false;       // a machine has the Push
	push::Led repeat = push::Led::Off;  // the machine's own Repeat
	bool fillHeld = false;      // Accent held: the rack FILL
	bool keysUndo = false;      // Scales: a key to take back
	bool macroView = false;     // Session: the RACK MACRO page
	bool macroUndo = false, macroTouched = false;
	bool mapUndo = false;       // Session: a scene edit or a pin to take back
	bool consoleUndo = false;   // the console's pins (another bank)
	bool deleteHeld = false, duplicateHeld = false;
	bool sceneHeld = false;     // Session: a scene button held
	bool lastScene = false;     // Session: a rack scene launched (Delete + New = its anchors)
	bool recording = false;     // the set to WAV
	bool modHeld = false;       // MOD (Add Track) held on the RACK MACRO page
	bool deckDefault = false;   // a finger on a LIVE 9-16 encoder of the deck (Delete + it = its default)
	bool setsView = false;      // (v3-live) Session: the SETS page (User)
};
inline push::Led overPageLed(push::Button b, const OverPage& s) {
	using push::Led;
	auto held = [](bool h) { return h ? Led::Full : Led::Dim; };
	bool fill = s.session || s.wall;
	if (b == push::Button::AddEffect && s.wall && s.coreWall)
		return s.insertPage ? Led::Full : Led::Dim;
	switch (b) {
		case push::Button::Clip:
		case push::Button::Track:
		case push::Button::Browse:
		case push::Button::AddEffect: return s.focused ? Led::Dim : Led::Off;
		case push::Button::Repeat: return s.focused ? s.repeat : Led::Off;
		case push::Button::Accent: return !fill ? Led::Off : held(s.fillHeld);
		case push::Button::Undo:
			if (s.mood)
				return s.keysUndo ? Led::Dim : Led::Off;
			if (s.session && s.macroView)
				return s.macroUndo ? Led::Dim : Led::Off;
			if (s.session)
				return s.mapUndo ? Led::Dim : Led::Off;
			return s.coreWall || s.consoleUndo ? Led::Dim : Led::Off;
		// Delete: the scenes on Session; on Scales, + an encoder = TUNING / HUMAN /
		// the machine's HUMAN back (fix4: it was dark there); on the console, +
		// a finger on a LIVE 9-16 encoder = its default.
		case push::Button::Delete:
			return s.session || s.mood || (s.wall && s.deckDefault) ? held(s.deleteHeld) : Led::Off;
		case push::Button::Duplicate: return s.session ? held(s.duplicateHeld) : Led::Off;
		// User: a scene held = its NAME; a finger on a rack macro = its NAME (fix4).
		// (v3-live) User alone on Session: the SETS page (lit while it is up).
		case push::Button::User: return !s.session ? Led::Off : s.setsView ? Led::Full : Led::Dim;
		// New: a scene held = MUTATE / GEN; Delete held = the anchors of the last scene (fix4).
		case push::Button::New: return s.session && (s.sceneHeld || (s.deleteHeld && s.lastScene)) ? Led::Dim : Led::Off;
		case push::Button::Record: return !s.session ? Led::Off : s.recording ? Led::Blink : Led::Dim;
		// MOD on the RACK MACRO page: held + a macro's encoder = its RACK LFO depth (fix4: it was dark).
		case push::Button::AddTrack: return s.session && s.macroView ? held(s.modHeld) : Led::Off;
		default: return Led::Off;
	}
}

// --- (2026-11-18, fix4, from the rythme agent) a release owed to the machine ---------
/// A pad, a button of the row above the pads or a scene button pressed while
/// the machine had the Push, let go after a page of Core opened (Session,
/// Volume, Scales): its release (and the pressure of that pad meanwhile) goes
/// to the machine, which got the press; the page used to keep it (a scene
/// "held" for ever, a pad stuck, a step held). `pad` / `lower` / `scene`: what
/// Push Core forwarded and is still down (PushCore::forward).
inline bool owedToMachine(const push::PushEvent& e, const bool* pad, const bool* lower, const bool* scene) {
	using T = push::PushEvent::Type;
	switch (e.type) {
		case T::PadUp:
		case T::PadPressure: {
			int i = e.row * push::kPadCols + e.col;
			return i >= 0 && i < push::kPadCount && pad[i];
		}
		case T::LowerButton: return !e.down && e.index < push::kRowButtons && lower[e.index];
		case T::SceneButton: return !e.down && e.index < push::kSceneButtons && scene[e.index];
		default: return false;
	}
}

}  // namespace livecore
