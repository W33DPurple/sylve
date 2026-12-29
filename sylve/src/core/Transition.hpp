#pragma once
// Rack transitions and rack ENERGY, on the Session page of Push Core.
// Pure C++17, no Rack dependency (tests/test_transitions.cpp).
//
// A transition is one gesture for the whole rack: hold a scene button of the
// Session page, choose on the row above the pads how long (1, 4, 8, 16 bars,
// Shift = to the next phrase of that length) and what kind (BUILD, CUT,
// BREAKDOWN, FADE; Shift = with the rack energy curve), let go. During the
// waiting bars every instrument is told "transition of this kind, this far
// along" once per tick, and on the landing downbeat the rack moves to the
// scene exactly as a tap of the scene button does on that bar.
//
// What a tap did stays what it does: the scene button still launches its
// scene when it goes down. The menu only opens once the button has been held
// (Menu::kHoldSeconds) with the clock running and EVERYBODY ON THE BAR on;
// the first kind chosen takes back the scene the press had asked for (every
// instrument is asked again for the pattern it plays, on the bar: a scene
// that plays already is not restarted). Nothing chosen: the hold was a tap.
//
// The same hold edits the scene (2026-11-02, core/Session.hpp): a pad pressed
// while the button is down says which pattern that column plays in this
// scene. The first edit takes the press back as a kind does, and the menu
// closes (or never opens) unless a kind was chosen already.
//
// Threading, as everywhere in Core (core/Shared.hpp): Core never calls into
// an instrument. It publishes the plan of the transition (one atomic word)
// and the rack energy (one atomic float) in a Link; the Instrument base class
// reads them in its own process() with a Receiver and calls its two virtuals,
// onTransition() at each tick and onRackEnergy() when the value moved.
// Nothing here allocates.
#include "Session.hpp"
#include "Shared.hpp"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace transition {

/// The kinds, as every machine receives them (`kind` of onTransition()).
///   BUILD      montée: tension rising to the downbeat
///   CUT        coupure: silence or a hard drop on the last beat before it
///   BREAKDOWN  everything opens and thins
///   FADE       a slow morph, no gesture of its own
enum Kind : int { None = 0, Build = 1, Cut = 2, Breakdown = 3, Fade = 4 };
constexpr int kKinds = 5;

inline const char* kindName(int k) {
	switch (k) {
		case Build: return "BUILD";
		case Cut: return "CUT";
		case Breakdown: return "BREAKDOWN";
		case Fade: return "FADE";
		default: return "-";
	}
}
/// Eight characters at most: the name over its button.
inline const char* kindLabel(int k) { return k == Breakdown ? "BREAKDWN" : kindName(k); }
/// The kinds that have a rack energy curve (BUILD raises it, BREAKDOWN lowers it).
inline bool hasCurve(int k) { return k == Build || k == Breakdown; }
/// The colour of a kind on the pads and on the buttons.
inline push::PushColor kindHue(int k) {
	switch (k) {
		case Build: return push::PushColor::Amber;
		case Cut: return push::PushColor::Red;
		case Breakdown: return push::PushColor::Ocean;
		case Fade: return push::PushColor::Orchid;
		default: return push::PushColor::Grey;
	}
}
inline push::ButtonColor kindButton(int k) {
	switch (k) {
		case Cut: return push::ButtonColor::Red;
		case Breakdown:
		case Fade: return push::ButtonColor::Yellow;
		default: return push::ButtonColor::Amber;
	}
}

/// The lengths on buttons 1-4 of the row above the pads, the kinds on 5-8.
constexpr int kLengthCount = 4;
constexpr int kLengths[kLengthCount] = {1, 4, 8, 16};
constexpr int kFirstKindButton = kLengthCount;

// --- rack ENERGY ------------------------------------------------------------
// The strip on the Session page: -1 at the bottom, +1 at the top, 0 in a
// detent around the middle. The value stays where the finger left it: the
// strip reports its rest position when the finger leaves it (pitch bend 8192
// on the device, 0.5 from the virtual Push), and that one is not a gesture.
constexpr float kStripCentre = 0.5f;
constexpr float kDetent = 0.06f;  // half of the neutral zone, in strip travel

inline float clampEnergy(float e) { return e < -1.f ? -1.f : (e > 1.f ? 1.f : e); }
/// Strip position (0..1) -> rack energy (-1..+1).
inline float stripEnergy(float strip) {
	float d = strip - kStripCentre;
	float a = std::fabs(d);
	if (a <= kDetent)
		return 0.f;
	float e = (a - kDetent) / (0.5f - kDetent);
	e = e > 1.f ? 1.f : e;
	return d < 0.f ? -e : e;
}
/// And back, for the LEDs of the virtual Push.
inline float energyStrip(float e) {
	e = clampEnergy(e);
	if (e == 0.f)
		return kStripCentre;
	float a = kDetent + std::fabs(e) * (0.5f - kDetent);
	return e < 0.f ? kStripCentre - a : kStripCentre + a;
}
/// The value the strip sends when the finger leaves it.
inline bool isRest(float strip) {
	return std::fabs(strip - 0.5f) < 1e-4f || std::fabs(strip - push::stripValue(8192)) < 1e-4f;
}

// --- what Core publishes, what the instruments read ----------------------------
struct Link {
	/// landing tick << 32 | ticks from the start to the landing << 8 | kind;
	/// 0 = no transition.
	qt::Timed<uint64_t> plan{0};
	/// The rack energy offset, -1..+1 (0 = neutral).
	qt::Timed<float> energy{0.f};
	/// (2026-11-05, live) The rack FILL: Accent held on the Session page or
	/// the console (Instrument::onRackFill).
	qt::Timed<bool> fill{false};
	/// (lot 1212 jointures) SENTIER's section asks the FILL (its last bars),
	/// and what leaves the mix (sentier::kVaryKick: a drum machine's kick).
	qt::Timed<bool> songFill{false};
	qt::Timed<uint8_t> songMute{0};

	struct Plan {
		int kind = None;
		int64_t from = 0;
		int64_t landing = 0;
	};
	static uint64_t pack(int kind, int64_t from, int64_t landing) {
		if (kind <= None || kind >= kKinds || landing <= from || landing < 0)
			return 0;
		uint64_t span = static_cast<uint64_t>(landing - from);
		span = span > 0xFFFFFFu ? 0xFFFFFFu : span;
		return ((static_cast<uint64_t>(landing) & 0xFFFFFFFFu) << 32) | (span << 8) | static_cast<uint64_t>(kind);
	}
	static Plan unpack(uint64_t w) {
		Plan p;
		p.kind = static_cast<int>(w & 0xFFu);
		p.landing = static_cast<int64_t>(w >> 32);
		p.from = p.landing - static_cast<int64_t>((w >> 8) & 0xFFFFFFu);
		return p;
	}
	Plan read() const { return unpack(plan.load(std::memory_order_acquire)); }
};
/// The one the plugin uses (Push Core writes it, every instrument reads it).
inline Link& shared() {
	static Link l;
	return l;
}

/// The instrument side: one per instrument (the Instrument base class holds
/// it). `call(kind, progress)` is the instrument's onTransition().
struct Receiver {
	int shown = None;      // the kind told and not ended yet
	float energy = 0.f;    // the rack energy last told (an instrument starts at 0)
	bool fill = false;     // (2026-11-05) the rack FILL last told

	/// One tick of the clock, after the scenes waiting for the bar were taken
	/// and before the instrument plays the tick.
	template <typename F>
	void onTick(const Link& link, int64_t tick, F&& call) {
		Link::Plan p = link.read();
		if (p.kind == None) {
			end(call);  // cancelled (or never there)
			return;
		}
		if (tick < p.from)
			return;  // the plan was made one tick ahead of this instrument
		if (tick < p.landing) {
			float span = static_cast<float>(p.landing - p.from);
			call(p.kind, static_cast<float>(tick - p.from) / span);
			shown = p.kind;
		}
		else if (tick == p.landing) {
			call(p.kind, 1.f);
			call(static_cast<int>(None), 0.f);
			shown = None;
		}
		else
			end(call);
	}
	/// The clock stopped: a transition in progress ends.
	template <typename F>
	void onStopped(F&& call) {
		end(call);
	}
	/// At every sample: the rack energy, when it moved.
	template <typename F>
	void onEnergy(const Link& link, F&& call) {
		float e = link.energy.load(std::memory_order_relaxed);
		if (e != energy) {
			energy = e;
			call(e);
		}
	}

	/// (2026-11-05, live) At every sample: the rack FILL, when it changed; `own` = the machine's alone (app).
	template <typename F>
	void onFill(const Link& link, F&& call, bool own = false) {
		bool f = own || link.fill.load(std::memory_order_relaxed) || link.songFill.load(std::memory_order_relaxed);  // (lot 1212 jointures)
		if (f != fill) {
			fill = f;
			call(f);
		}
	}
	/// (lot 1212 jointures) At every sample: what SENTIER's section takes out, when it changed.
	uint8_t songMute = 0;
	template <typename F>
	void onSongMute(const Link& link, F&& call) {
		uint8_t m = link.songMute.load(std::memory_order_relaxed);
		if (m != songMute) {
			songMute = m;
			call(m);
		}
	}

private:
	template <typename F>
	void end(F& call) {
		if (shown != None) {
			shown = None;
			call(static_cast<int>(None), 0.f);
		}
	}
};

// --- Core side ----------------------------------------------------------------
/// The transition queued (or none), the rack energy, and the tick by tick.
struct Conductor {
	/// The scene is asked of the rack (on the bar) this long before the landing:
	/// inside the last bar, after its own bar line was played by everybody.
	static int askTicks() { return core::meter::ticksPerBar() / 2; }  // (lot2012 mesure) half a bar of the rack's meter

	int kind = None;
	int scene = -1;
	int bars = 4;
	bool phrase = false;
	bool autoEnergy = false;
	int64_t from = 0;
	int64_t landing = 0;
	bool asked = false;  // the scene was asked of the rack for the landing bar
	float base = 0.f;    // the energy of the strip (saved with the patch)

	bool active() const { return kind != None; }

	/// `bars` from the next bar line (1 = the next bar line itself, as a tap),
	/// or with `phrase` the next multiple of `bars` counted from bar 1.
	/// (2026-11-17, fix) A landing less than a beat away goes one bar (one
	/// phrase) further: a CUT "1 bar" chosen late in the bar cut from 0 to 1
	/// beat depending on the moment of the gesture.
	static int64_t landingTick(int64_t now, int bars, bool phrase) {
		if (bars < 1)
			bars = 1;
		if (phrase) {
			int64_t span = core::meter::bars(bars);
			int64_t at = core::meter::nextBars(now, bars);  // (lot2012 mesure) 4/4 from 0: (now / span + 1) * span
			return at - now < core::kPPQN ? at + span : at;
		}
		int64_t next = core::meter::nextBar(now);
		if (next - now < core::kPPQN)
			next += core::meter::ticksPerBar();
		return next + core::meter::bars(bars - 1);
	}
	void start(int k, int n, int length, bool toPhrase, bool curve, int64_t now) {
		kind = k;
		scene = n;
		bars = length;
		phrase = toPhrase;
		autoEnergy = curve && hasCurve(k);
		from = now;
		landing = landingTick(now, length, toPhrase);
		asked = false;
		clearAt_ = -1;
	}
	void cancel() {
		kind = None;
		asked = false;
		clearAt_ = -1;
	}
	float progress(int64_t tick) const {
		if (!active() || landing <= from)
			return 0.f;
		float p = static_cast<float>(tick - from) / static_cast<float>(landing - from);
		return p < 0.f ? 0.f : (p > 1.f ? 1.f : p);
	}
	/// What the instruments get: the strip, and the curve of the transition
	/// (BUILD rises to the top and lands back on the strip, BREAKDOWN falls).
	float energy(int64_t tick) const {
		float e = base;
		if (active() && autoEnergy) {
			float p = progress(tick);
			if (kind == Build)
				e = base + (1.f - base) * p * p;
			else if (kind == Breakdown)
				e = base + (-1.f - base) * (1.f - (1.f - p) * (1.f - p));
		}
		return clampEnergy(e);
	}
	/// The word for Link::plan. After the landing it stays one beat, so that an
	/// instrument that runs after Core in a sample still sees the landing tick.
	uint64_t plan(int64_t tick) const {
		if (active())
			return Link::pack(kind, from, landing);
		if (clearAt_ >= 0 && tick < clearAt_)
			return landed_;
		return 0;
	}

	struct Step {
		int ask = -1;     // ask the rack for this scene, on the bar
		int landed = -1;  // the landing downbeat of this scene
	};
	/// One tick of the clock (while running).
	Step onTick(int64_t tick) {
		Step s;
		if (!active()) {
			if (clearAt_ >= 0 && tick >= clearAt_)
				clearAt_ = -1;
			return s;
		}
		if (tick < from) {
			cancel();  // the transport went back to bar 1
			return s;
		}
		if (!asked && tick >= landing - askTicks()) {
			asked = true;
			s.ask = scene;
		}
		if (tick >= landing) {
			s.landed = scene;
			landed_ = Link::pack(kind, from, landing);
			clearAt_ = landing + core::kPPQN;
			kind = None;
			asked = false;
		}
		return s;
	}

	/// "BUILD 4 > SCENE A3", "BREAKDOWN 16 > SCENE A8 phrase" (2026-11-05, wave 4: A1-D8).
	void title(char* out, size_t size) const {
		std::snprintf(out, size, "%s %d > SCENE %s%s", kindName(kind), bars, session::sceneTag(scene), phrase ? " phrase" : "");
	}
	/// "in 3 bars 2 beats", with the energy when it is not neutral.
	void countdown(char* out, size_t size, int64_t tick) const {
		int64_t left = landing - tick;
		left = left < 0 ? 0 : left;
		const int tpb = core::meter::ticksPerBar();
		int b = static_cast<int>(left / tpb);
		int beats = static_cast<int>((left % tpb + core::kPPQN - 1) / core::kPPQN);
		if (beats * core::kPPQN >= tpb) {  // (lot2012 mesure) a whole bar of the meter (4 beats in 4/4)
			b++;
			beats = 0;
		}
		char when[24];
		if (b > 0 && beats > 0)
			std::snprintf(when, sizeof(when), "in %d bar%s %d beat%s", b, b > 1 ? "s" : "", beats, beats > 1 ? "s" : "");
		else if (b > 0)
			std::snprintf(when, sizeof(when), "in %d bar%s", b, b > 1 ? "s" : "");
		else
			std::snprintf(when, sizeof(when), "in %d beat%s", beats, beats > 1 ? "s" : "");
		float e = energy(tick);
		int pc = static_cast<int>(std::lround(e * 100.f));
		if (autoEnergy || pc != 0)
			std::snprintf(out, size, "%s  E%+d%%%s", when, pc, autoEnergy ? " auto" : "");
		else
			std::snprintf(out, size, "%s", when);
	}

private:
	int64_t clearAt_ = -1;
	uint64_t landed_ = 0;
};

/// The hold of a scene button: after kHoldSeconds the row above the pads is
/// the menu of the transition.
struct Menu {
	static constexpr double kHoldSeconds = 0.35;  // as the tap of Volume / Scales / Session (wall::Pages)

	int scene = -1;  // the scene button held, -1 = none
	double downAt = 0.0;
	bool open = false;
	int length = 1;  // index into kLengths (4 bars at first; kept from one hold to the next)
	bool phrase = false;
	int kind = None;  // chosen during this hold
	bool autoEnergy = false;
	/// The press launched its scene (no transition was queued): an edit or a
	/// kind chosen takes it back first.
	bool launched = false;
	/// A pad was pressed during this hold (the scene edited, core/Session.hpp):
	/// the hold is an edit, the menu does not open any more.
	bool edited = false;
	/// (lot 0812F, scenes, ANALYSE_0712 g_core_session B5) The scene a
	/// transition lands on, pressed again: a tap (let go within kHoldSeconds,
	/// nothing done meanwhile) cancels the transition; held, it is an edit of
	/// that scene (its pads, New...) and the drop still comes.
	bool cancelTap = false;
	/// (lot 0812F, scenes, B7) Shift + the scene: it landed at once; no menu
	/// of transition opens on this hold (nothing would be left to take back).
	bool atOnce = false;

	bool held() const { return scene >= 0; }
	/// (lot 0812, ANALYSE_0712 A3) Scene button `button` is the one held: the
	/// button of the press, on the page of the press (a page changed while it
	/// is held, Shift + Up / Down to chain to another page, does not lose its
	/// release).
	bool heldButton(int button) const {
		return held() && session::rowOfScene(scene) == ((button % session::kScenesPerPage) + session::kScenesPerPage) % session::kScenesPerPage;
	}
	void press(int n, double now) {
		scene = n;
		downAt = now;
		open = false;
		kind = None;
		autoEnergy = false;
		launched = false;
		edited = false;
		cancelTap = false;  // (lot 0812F, scenes)
		atOnce = false;
	}
	/// `allowed`: the clock runs and EVERYBODY ON THE BAR is on.
	void advance(double now, bool allowed) {
		if (held() && !open && !edited && !atOnce && allowed && now - downAt >= kHoldSeconds)  // (lot 0812F, scenes) B7: atOnce
			open = true;
	}
	/// A button of the row above the pads while the menu is open.
	void choose(int index, bool shift) {
		if (index < 0 || index >= push::kRowButtons)
			return;
		if (index < kLengthCount) {
			length = index;
			phrase = shift;
		}
		else {
			kind = index - kFirstKindButton + 1;
			autoEnergy = shift && hasCurve(kind);
		}
	}
	void release() {
		scene = -1;
		open = false;
	}
};

/// The menu, the transition and the rack energy of the Session page, with the
/// view they act on (core/Session.hpp).
struct Stage {
	static constexpr double kEnergyShowSeconds = 2.0;

	Menu menu;
	Conductor conductor;
	double stripSeen = -10.0;  // when the strip was last touched on the page
	/// A message for the right half of the first line (Guide::say), and a
	/// count that moves when there is a new one.
	/// (lot 0812F, scenes, B6) 68 characters: Push Core's sessionSay puts what
	/// is longer than 34 on line 4 (before: cut at 34, "(empty)" lost its ")").
	char said[4 * push::kDisplayBlockWidth + 1] = {};
	uint32_t saidCount = 0;
	/// (lot 0812, ANALYSE_0712 A2) One more each time the press of the scene
	/// held is taken back (a pad, Delete, New, the first kind of transition,
	/// the name, the key or the chain of the scene held): Push Core puts its
	/// count of the chains (and its scene that plays) back as before the press,
	/// so the scene held does not "land" in Core on the next bar.
	uint32_t takenBack = 0;
	/// (lot 0812F, scenes, B3) A transition already asked of the rack was sent
	/// to another scene (retarget in its last bar): that scene, for Push Core
	/// to count its chain from (-1 none; Push Core puts it back to -1).
	int relaunched = -1;
	/// (lot 0812F, scenes, B5) One more each time a tap on its scene cancels a transition.
	uint32_t cancelled = 0;

	/// An event of the Session page, before the view sees it. True: it was
	/// taken here and the view must not act on it.
	bool onEvent(const push::PushEvent& e, session::View& v, bool shift, int64_t tick, double now) {
		using T = push::PushEvent::Type;
		if (e.type == T::SceneButton) {
			int n = v.sceneOf(e.index);  // (2026-11-05) wave 4: the scene of the page shown
			if (e.down) {
				if (conductor.active()) {
					if (n == conductor.scene) {
						// (lot 0812F, scenes, B5) held: an edit of that scene; a tap
						// (let go before the menu's time) cancels, at the release.
						menu.press(n, now);
						menu.cancelTap = true;
						say("TRANSITION: tap = cancel, hold = edit");
						return true;
					}
					int was = conductor.scene;
					retarget(n, v);
					// (2026-11-17, fix) The change of target said as such (only the title moved).
					std::snprintf(said, sizeof(said), "%s > %s (was %s)", kindName(conductor.kind), session::sceneTag(n), session::sceneTag(was));
					saidCount++;
					menu.press(n, now);
					return true;
				}
				menu.press(n, now);  // and the view launches it, as a tap always did
				menu.launched = true;
				return false;
			}
			if (menu.heldButton(e.index)) {  // (lot 0812, A3) not the scene of the page shown now
				// (lot 0812F, scenes, B5) the scene of the transition tapped again: cancelled.
				if (menu.cancelTap && !menu.edited && menu.kind == None && now - menu.downAt < Menu::kHoldSeconds
				    && conductor.active() && conductor.scene == menu.scene) {
					cancel(v);
					cancelled++;
					say("TRANSITION cancelled");
					menu.release();
					return true;
				}
				finish(v, tick);
			}
			return false;
		}
		if (e.type == T::LowerButton && menu.open) {
			if (e.down) {
				bool first = menu.kind == None;
				menu.choose(e.index, shift);
				// The first kind chosen: the scene the press asked for is taken back.
				if (first && menu.kind != None && menu.launched) {
					v.withdraw(menu.scene);
					menu.launched = false;
					takenBack++;  // (lot 0812, A2)
				}
			}
			return true;
		}
		// A scene button held: the pads say what that scene asks of each column
		// (core/Session.hpp). They do not launch anything meanwhile.
		if (menu.held() && (e.type == T::PadDown || e.type == T::PadUp || e.type == T::PadPressure)) {
			if (e.type == T::PadDown && v.editable(e.col, e.row)) {
				beforeEdit(v);
				session::View::Edit what = v.editScene(menu.scene, e.col, e.row);
				afterEdit(v);
				v.editText(what, menu.scene, said, sizeof(said));
				saidCount++;
			}
			else if (e.type == T::PadDown) {
				session::View::Edit what = v.editScene(menu.scene, e.col, e.row);
				v.editText(what, menu.scene, said, sizeof(said));
				if (said[0])
					saidCount++;
			}
			return true;
		}
		return false;
	}
	/// Before the scene held is edited (a pad, Delete): the scene the press
	/// launched is taken back, with what it asked before the edit (an edit
	/// prepares a scene, it does not play it), and the menu of the transition
	/// closes unless a kind was chosen already: the hold is an edit.
	void beforeEdit(session::View& v) {
		if (!menu.held())
			return;
		if (menu.launched) {
			v.withdraw(menu.scene);
			menu.launched = false;
			takenBack++;  // (lot 0812, A2)
		}
		menu.edited = true;
		if (menu.kind == None)
			menu.open = false;
		// The scene a transition lands on, already asked of the rack for its
		// landing bar: asked again after the edit, as it is now.
		relaunch_ = conductor.active() && conductor.asked && conductor.scene == menu.scene;
		if (relaunch_)
			v.withdraw(menu.scene);
	}
	/// After the edit: see beforeEdit().
	void afterEdit(session::View& v) {
		if (relaunch_)
			v.launch(menu.scene, true);
		relaunch_ = false;
	}
	/// (2026-11-13, r1) A scene held + New (the rack's GEN / MUTATE / ANCHOR),
	/// or a scene held + Delete: an edit of the hold. The press of the scene is
	/// taken back, so the machines are not sent to that scene's patterns on the
	/// bar: their GEN lands in what they play, which goes on being heard.
	void editHeld(session::View& v) {
		beforeEdit(v);
		afterEdit(v);
	}
	/// The scene button let go (or the page closed under the hand).
	void finish(session::View& v, int64_t tick) {
		if (menu.open && menu.kind != None) {
			bool replacing = conductor.active();
			if (conductor.active() && conductor.asked)
				v.withdraw(conductor.scene);
			conductor.start(menu.kind, menu.scene, kLengths[menu.length], menu.phrase, menu.autoEnergy, tick);
			conductor.title(said, sizeof(said));
			if (replacing) {  // (2026-11-17, fix) the one under way was replaced: said
				size_t n = std::strlen(said);
				std::snprintf(said + n, sizeof(said) - n, " REPL");
			}
			saidCount++;
		}
		menu.release();
	}
	void cancel(session::View& v) {
		if (conductor.asked)
			v.withdraw(conductor.scene);
		conductor.cancel();
	}
	void retarget(int n, session::View& v) {
		if (conductor.asked) {
			v.withdraw(conductor.scene);
			v.launch(n, true);
			relaunched = n;  // (lot 0812F, scenes, B3) Push Core counts the chain from n
		}
		conductor.scene = n;
	}
	/// The clock stopped: the transition is dropped. What was already asked of
	/// the rack is taken at once, as for a tapped scene.
	void stop() { conductor.cancel(); }
	/// One tick of the clock (while running): the scene is asked in the last bar.
	Conductor::Step onTick(int64_t tick, session::View& v) {
		Conductor::Step s = conductor.onTick(tick);
		if (s.ask >= 0)
			v.launch(s.ask, true);
		return s;
	}
	/// The strip on the page.
	void onStrip(const push::PushEvent& e, double now) {
		if (e.type == push::PushEvent::Type::StripTouch) {
			if (e.down)
				stripSeen = now;
			return;
		}
		if (isRest(e.strip))
			return;
		conductor.base = stripEnergy(e.strip);
		stripSeen = now;
	}

	// --- drawing ---------------------------------------------------------------
	/// Over what the view drew: the transition (first line, pads, its scene
	/// button), or the energy when it is not neutral or the strip was touched.
	/// `page` (2026-11-05, wave 4): the page of scenes shown; the scene's button
	/// is lit only there (its row of pads is the row of its button).
	void render(core::Canvas& cv, int64_t tick, double now, int page = 0) const {
		using push::PushColor;
		char buf[2 * push::kDisplayBlockWidth + 1];
		if (!conductor.active()) {
			float e = conductor.energy(tick);
			if (e != 0.f || now - stripSeen < kEnergyShowSeconds) {
				energyText(buf, sizeof(buf), e);
				cv.setBlock(0, 1, buf);
			}
			return;
		}
		int k = conductor.kind;
		float p = conductor.progress(tick);
		int64_t left = conductor.landing - tick;
		conductor.title(buf, sizeof(buf));
		push::writeField(cv.lines[0], buf, 2 * push::kDisplayBlockWidth);
		conductor.countdown(buf, sizeof(buf), tick);
		push::writeField(cv.lines[0] + 2 * push::kDisplayBlockWidth, buf, 2 * push::kDisplayBlockWidth);

		// The pads: the row of the scene fills from left to right as the landing
		// nears, and a column of light sweeps the matrix on the eighth notes (twice
		// as fast in the last bar; FADE: one slow sweep over the whole wait).
		PushColor hue = kindHue(k);
		int row = session::kRows - 1 - session::rowOfScene(conductor.scene);
		int filled = static_cast<int>(p * session::kColumns + 1e-4f);
		int sweep;
		if (k == Fade)
			sweep = filled < session::kColumns ? filled : session::kColumns - 1;
		else if (left <= core::meter::ticksPerBar())
			sweep = static_cast<int>((core::meter::tickInBar(tick) % (core::meter::ticksPerBar() / 2)) * session::kColumns / (core::meter::ticksPerBar() / 2));
		else
			sweep = static_cast<int>(core::meter::tickInBar(tick) * session::kColumns / core::meter::ticksPerBar());
		bool lastBeat = left <= core::kPPQN;
		bool flash = (tick / (core::kPPQN / 4)) % 2 == 0;  // on the sixteenths
		for (int col = 0; col < session::kColumns; col++) {
			for (int r = 0; r < session::kRows; r++) {
				push::PadState& pad = cv.pads[r * push::kPadCols + col];
				if (r == row) {
					PushColor c = col < filled ? hue : push::dark(hue);
					if (col == sweep || (lastBeat && k == Build && flash))
						c = PushColor::White;
					pad = push::PadState{c, push::PadAnim::Steady, PushColor::Off};
				}
				else if (lastBeat && k == Cut)
					pad = push::PadState();  // the cut, seen before it is heard
				else if (col == sweep && (pad.color == PushColor::Off || pad.color == PushColor::DarkGrey))
					pad = push::PadState{push::dim(hue), push::PadAnim::Steady, PushColor::Off};
			}
		}
		// Its scene button pulses, faster as the landing nears.
		int period = left > core::meter::bars(4) ? core::kPPQN * 2
		           : left > core::meter::bars(2) ? core::kPPQN
		           : left > core::meter::ticksPerBar() ? core::kPPQN / 2
		           : left > core::kPPQN            ? core::kPPQN / 4
		                                           : core::kPPQN / 8;
		bool on = (tick / period) % 2 == 0;
		if (session::pageOfScene(conductor.scene) == page)
			cv.setScene(session::rowOfScene(conductor.scene), kindButton(k), on ? push::Led::Full : push::Led::Dim);
	}
	/// The menu, while a scene button is held: over everything else.
	void renderMenu(core::Canvas& cv, int page = 0) const {
		if (!menu.open)
			return;
		char buf[2 * push::kDisplayBlockWidth + 1];
		std::snprintf(buf, sizeof(buf), "SCENE %s: length, kind", session::sceneTag(menu.scene));
		push::writeField(cv.lines[0], buf, 2 * push::kDisplayBlockWidth);
		push::writeField(cv.lines[0] + 2 * push::kDisplayBlockWidth, "Shift: phrase / energy", 2 * push::kDisplayBlockWidth);
		for (int i = 0; i < push::kRowButtons; i++) {
			bool length = i < kLengthCount;
			bool chosen = length ? menu.length == i : menu.kind == i - kFirstKindButton + 1;
			if (length) {
				std::snprintf(buf, sizeof(buf), kLengths[i] == 1 ? "%d BAR" : "%d BARS", kLengths[i]);
				cv.setColumn(2, i, buf);
				cv.setColumn(1, i, chosen ? (menu.phrase ? "phrase" : "chosen") : "");
				cv.setLower(i, push::ButtonColor::Green, chosen ? push::Led::Full : push::Led::Dim);
			}
			else {
				int k = i - kFirstKindButton + 1;
				cv.setColumn(2, i, kindLabel(k));
				cv.setColumn(1, i, chosen ? (menu.autoEnergy ? "+energy" : "chosen") : "");
				cv.setLower(i, kindButton(k), chosen ? push::Led::Full : push::Led::Dim);
			}
		}
		if (session::pageOfScene(menu.scene) == page)  // (2026-11-05) wave 4
			cv.setScene(session::rowOfScene(menu.scene), push::ButtonColor::Green, push::Led::Full);
	}
	/// "ENERGY +35%", "ENERGY 0 centre".
	static void energyText(char* out, size_t size, float e) {
		int pc = static_cast<int>(std::lround(e * 100.f));
		if (pc == 0)
			std::snprintf(out, size, "ENERGY 0 centre");
		else
			std::snprintf(out, size, "ENERGY %+d%%", pc);
	}

private:
	bool relaunch_ = false;
	void say(const char* text) {
		std::snprintf(said, sizeof(said), "%s", text);
		saidCount++;
	}
};

/// (2026-11-13, r1) A scene held, then Delete, on the Session page. The reset
/// of that scene waits for Delete's release: New pressed in between means
/// Delete + New, the machines of that scene back to their anchors, and the
/// scene is not reset.
struct DeleteHold {
	int scene = -1;  // the scene to reset when Delete goes up, -1 = none
	void down(int held) { scene = held; }
	/// New while Delete is held: the scene whose machines go back to their
	/// anchors (-1 = none held at Delete's press); the reset is dropped.
	int takeForNew() {
		int n = scene;
		scene = -1;
		return n;
	}
	/// Delete let go: the scene to reset now, -1 = none.
	int up() {
		int n = scene;
		scene = -1;
		return n;
	}
	/// (2026-11-14, r2 B6) The same, nothing when the Session page is no longer
	/// up at the release (another page came meanwhile: the hold is forgotten).
	int up(bool sessionUp) {
		int n = up();
		return sessionUp ? n : -1;
	}
	/// (2026-11-14, r2 B6) A scene button pressed while Delete is held: that
	/// press is the gesture "Delete + scene" (it resets the scene pressed at
	/// once); the scene held first is no longer reset at the release.
	void other() { scene = -1; }
};

}  // namespace transition
