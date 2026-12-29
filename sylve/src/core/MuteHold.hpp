#pragma once
// (corr console, A1, 14/12) The musical mute of Core's channels. Pure C++17.
//
// Before: a mute brought the channel's gain down in 5 ms: the note playing and
// what it sent to the reverb / echo were cut. Now a mute, by default, lets the
// machine's sound go on until the machine starts a NEW note (or falls silent):
// the note playing keeps its decay / release, and the sends with it (the bus
// tails stay, as before). Then the channel closes.
//
// Three kinds of channel (Core chooses, PushCore.cpp muteKindOf):
//  - K_RAMP    : the ramp of before (a cable, a drone, a machine that reports no
//                notes: BRUME, FRICHE, RECOLTE, a replica, FORET until its tracks
//                follow the rule).
//  - K_NOTES   : the machine reports its note starts (Instrument::noteCount, from
//                modNoteNow): the channel stays open until the next start (then
//                closes in 2 ms), the sound falls under -80 dBFS for 20 ms, or
//                6 s passed (then a 300 ms fade).
//  - K_HONORED : the machine itself plays no new note while Instrument::notesOff
//                is set (Instrument::notesOffHonored): the channel stays open
//                until silence (or 12 s), nothing is cut.
// The DRY cut: the ramp of before, at once (5 ms). (corr2 console) Shift + Mute
// + the button on the Push; the XL's button twice only when nothing waits.
//
// (corr2 console, A1-A3, 14/12) The musical mute, Core's side of the rule
// (CORRECTIONS_FINALE2/COMMUN.md, contract 1):
//  - `notesOff` armed before the line: a mute waiting for MUTE QUANT's line arms
//    the machine's notesOff during the last tick before the line (landing,
//    aheadSeconds), so the note on the 1 is never started; it is taken off at the
//    unmute (and when the ask is taken back), not when the channel closes.
//    (lot6) An unmute that waits takes it off as early: the note on the 1 plays.
//  - K_FADE (new, at the end): a machine without notes (BRUME, FRICHE, RECOLTE,
//    ORAGE, ECORCE, a cable, a machine that never reported a note) fades over
//    `fadeSec` (Core's menu "muteFade", absent = 1 s) instead of 5 ms.
//  - (29/12) A SOLO is no mute: the channels it leaves out are silent in 5 ms
//    (soloCut), whatever they hold: a long note, a drone, an echo that turns were
//    heard up to 12 s beside the machine in solo. Their machines play on, unheard,
//    and come back as they play when the solo goes.
//  - (29/12) K_PLAYED: K_HONORED, but notesOff holds only the machine's own line
//    (RACINE, SPORE): the first note CHANT, a cable or the hand plays closes it.
//  - The dry cut is Shift + Mute + the button (pressOf): the Push has no double
//    press any more (a second press while the mute waits = taken back, at any
//    speed); the XL (no Shift) keeps it only when nothing waits.
#include <cstdint>

namespace core {
namespace mutehold {

enum Kind : uint8_t { K_RAMP, K_NOTES, K_HONORED, K_FADE, K_PLAYED };
/// The machine's notes stop with the mute.
inline bool holdsNotes(Kind k) { return k == K_HONORED || k == K_PLAYED; }

constexpr float kOnsetFade = 0.002f;   // a new note: closed in 2 ms
constexpr float kDryFade = 0.005f;     // = livecore::GainRamp::kClickSeconds
constexpr float kCapFade = 0.3f;       // held too long: a 300 ms fade
constexpr float kQuietVolts = 1e-3f;   // -80 dBFS (10 V = 0 dBFS)
constexpr float kQuietSeconds = 0.02f;
constexpr float kCapNotes = 6.f;       // K_NOTES: a note held (a pad) does not keep it open longer
constexpr float kCapHonored = 12.f;    // K_HONORED: the machine's last release
constexpr float kPlayedGrace = 0.005f; // K_PLAYED: a note already on its way when the mute came is its last one
constexpr double kDoubleSeconds = 0.3; // the dry cut: the second press within
constexpr float kFadeDefault = 1.f;    // (corr2 console, A3) K_FADE: "muteFade" absent
constexpr float kFadeMin = 0.05f, kFadeMax = 8.f;

struct Hold {
	bool started = false;
	bool was = false;     // muted at the last sample
	bool open = false;    // muted, but still heard (the musical part)
	bool dryAsk = false;  // the next mute (or the one held open) is the dry cut
	float fade = 1.f, fadeStep = 0.f;  // closing (fadeStep > 0): the gain times `fade`
	uint32_t notes = 0;
	float quiet = 0.f, left = 0.f;
	float fadeSec = kFadeDefault;  // (corr2 console, A3) K_FADE's fade (Core's "muteFade")

	struct Out {
		bool closed = false;   // the ramp's target is 0 (the mute of before)
		float mult = 1.f;      // the gain times this
		bool snapShut = false; // the fade ended: the ramp to 0 at once
		float unfade = 1.f;    // unmuted while closing: the ramp's level times this first
		bool opened = false;   // a musical hold started at this sample
		bool released = false; // unmuted at this sample
	};

	bool closing() const { return fadeStep > 0.f; }
	void startClose(float seconds, float dt) {
		open = false;
		fade = 1.f;
		fadeStep = dt / (seconds > dt ? seconds : dt);
	}
	/// (corr2 console, A3) Closing already (a K_FADE): the dry cut ends it in
	/// 5 ms at most, from where the fade is (no jump up).
	void hurry(float seconds, float dt) {
		float s = dt / (seconds > dt ? seconds : dt);
		if (s > fadeStep)
			fadeStep = s;
	}

	/// One sample. `muted`: the channel's mute (mute, solo, SENTIER) now;
	/// `notesNow`: the machine's count of note starts; `peak`: max |l|, |r| of
	/// the channel before its fader, in volts; `dt`: the sample time.
	Out step(bool muted, Kind kind, uint32_t notesNow, float peak, float dt) {
		Out o;
		if (!started) {  // a patch loaded muted stays shut: no hold at the first sample
			started = true;
			was = muted;
			o.closed = muted;
			return o;
		}
		if (muted && !was) {
			was = true;
			if (dryAsk || kind == K_RAMP)
				open = false;
			else if (kind == K_FADE) {  // (corr2 console, A3) a drone, a cable: a long fade
				float f = fadeSec < kFadeMin ? kFadeMin : fadeSec > kFadeMax ? kFadeMax : fadeSec;
				startClose(f, dt);
			}
			else {
				open = true;
				o.opened = true;
				notes = notesNow;
				quiet = 0.f;
				left = holdsNotes(kind) ? kCapHonored : kCapNotes;
			}
			dryAsk = false;
		}
		else if (!muted && was) {
			was = false;
			open = false;
			dryAsk = false;
			o.released = true;
			if (closing()) {
				o.unfade = fade;
				fade = 1.f;
				fadeStep = 0.f;
			}
		}
		if (dryAsk && closing() && !open) {  // (corr2 console, A3) the dry cut during a K_FADE
			dryAsk = false;
			hurry(kDryFade, dt);
		}
		if (open) {
			if (dryAsk) {
				dryAsk = false;
				startClose(kDryFade, dt);
			}
			else if (kind == K_PLAYED && notesNow != notes && left > kCapHonored - kPlayedGrace)
				notes = notesNow;
			else if ((kind == K_NOTES || kind == K_PLAYED) && notesNow != notes)
				startClose(kOnsetFade, dt);
			else {
				quiet = peak < kQuietVolts ? quiet + dt : 0.f;
				left -= dt;
				if (quiet >= kQuietSeconds)
					startClose(kDryFade, dt);
				else if (left <= 0.f)
					startClose(kCapFade, dt);
			}
		}
		if (closing()) {
			fade -= fadeStep;
			if (fade <= 0.f) {
				fade = 1.f;
				fadeStep = 0.f;
				o.snapShut = true;
			}
		}
		o.mult = closing() ? fade : 1.f;
		o.closed = muted && !open && !closing();
		return o;
	}
};

/// (29/12) A solo leaves this channel out: before Hold::step, at each sample. Heard
/// until now, or in the musical part of its own mute: closed in 5 ms.
inline void soloCut(Hold& mh) {
	if (mh.started && (!mh.was || mh.open || mh.closing()))
		mh.dryAsk = true;
}

/// (lot1512 resample, nuit) MUTED TAKE (Instrument::mutedTakeAt): a machine a
/// taker (RECOLTE MUTED TAKE, GRAINE RES.MUTE) holds plays on when muted, its
/// channel shut dry. Core, at each sample of a channel, before Hold::step:
/// `taken` now, `wasTaken` at the sample before, `muted`, `honored` (the
/// machine plays no note while notesOff). It may change `kind` (the dry kind)
/// and `mh` (a hold open closes in 5 ms). Returns what notesOff becomes: 0
/// down (the machine plays for the taker), 1 up (the flag went away while
/// muted: its notes stop again, as the mute of before), -1 untouched (never
/// taken: the mute of before, to the sample).
inline int mutedTake(bool taken, bool wasTaken, bool muted, bool honored, Hold& mh, Kind& kind) {
	if (taken) {
		kind = K_RAMP;
		if (muted && mh.open)
			mh.dryAsk = true;
		return 0;
	}
	if (wasTaken && muted && honored)
		return 1;
	return -1;
}

/// The two presses of the dry cut: `t` the time of this press (seconds), the
/// last press of the same button kept in `last`. True on the second press.
inline bool doublePress(double& last, double t) {
	bool two = t - last <= kDoubleSeconds && t >= last;
	last = two ? -1e9 : t;
	return two;
}

/// (corr2 console, A2, U1-U3) What one press of a mute gesture does.
///  P_ASK : wait for MUTE QUANT's line (PendingMix::ask: pressed again while it
///          waits = taken back, at any speed: "again = no" is true);
///  P_NOW : the musical mute at once (MUTE QUANT FREE, the clock stopped, the
///          XL's Record Arm held, Solo + Shift);
///  P_DRY : the dry cut, at once (5 ms, the sends too).
/// `shift`: Shift held with Mute (the Push: the dry cut, every row); `xl`: a
/// button without Shift (the XL's MUTE, its TRACKS): its second press within
/// 300 ms is the dry cut, only when nothing waits; `waits`: this press would
/// wait for the line (clock running, MUTE QUANT not FREE, not "now").
enum Press : uint8_t { P_ASK, P_NOW, P_DRY };
inline Press pressOf(bool shift, bool xl, bool waits, double& last, double t) {
	if (shift) {
		last = -1e9;
		return P_DRY;
	}
	if (waits) {
		last = -1e9;
		return P_ASK;
	}
	if (xl && doublePress(last, t))
		return P_DRY;
	if (!xl)
		last = -1e9;
	return P_NOW;
}

/// (corr2 console, A1; (lot6) both ways) What the landing of the mutes and solos that wait
/// changes: `shuts` the channels heard now and not after it (a mute asked, or a solo asked that
/// leaves them out: their machines' notesOff is armed just before the line), `opens` those muted
/// now and heard after it (their notes come back just before the line: the one on the 1 plays).
/// mute / solo: the channels now; pendMute / pendSolo: -1 nothing waits, 0 / 1 the value asked.
/// Bit i of each: channel i.
inline void landing(int n, const bool* mute, const bool* solo, const int8_t* pendMute, const int8_t* pendSolo, uint32_t& shuts, uint32_t& opens) {
	bool anyNow = false, anyAfter = false;
	for (int i = 0; i < n && i < 32; i++) {
		anyNow = anyNow || solo[i];
		anyAfter = anyAfter || (pendSolo[i] >= 0 ? pendSolo[i] > 0 : solo[i]);
	}
	shuts = opens = 0;
	for (int i = 0; i < n && i < 32; i++) {
		bool now = mute[i] || (anyNow && !solo[i]);
		bool soloAfter = pendSolo[i] >= 0 ? pendSolo[i] > 0 : solo[i];
		bool after = (pendMute[i] >= 0 ? pendMute[i] > 0 : mute[i]) || (anyAfter && !soloAfter);
		if (after && !now)
			shuts |= 1u << i;
		if (now && !after)
			opens |= 1u << i;
	}
}
/// (lot6) How long before its line a channel changes, in seconds. The machine saw the mute
/// taken off one sample after the tick of the line: the note on the 1 was lost, and a held or
/// tied line came in a bar later. `honored`: a machine silent while muted: the last tick, or as
/// early as the 1 itself may come (`human`: HUMAN, 25 ms at most; `nudgeMs` < 0: a voice ahead
/// of Core). Another one plays on behind its mute: only its 5 ms ramp, over when the 1 comes.
inline float aheadSeconds(bool honored, float tickSeconds, bool human, int nudgeMs) {
	if (!honored)
		return kDryFade;
	float s = kDryFade + (human ? 0.025f : 0.f) + (nudgeMs < 0 ? -0.001f * static_cast<float>(nudgeMs) : 0.f);
	return s > tickSeconds ? s : tickSeconds;
}
}  // namespace mutehold
}  // namespace core
