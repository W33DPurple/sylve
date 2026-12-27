#pragma once
// (2026-11-05) wave 3: the RACK CROSSFADER. Pure C++17, no Rack dependency
// (tests/test_rackmix.cpp).
//
// The Octatrack's gesture, on the whole rack: on the Session page, Shift + a
// finger on the touch strip = the crossfader. A = what plays now, B = the
// rack scene the chain goes to (or the next one down; a scene button pressed
// while the finger is on the strip = that one instead). The strip from the
// bottom (A) to the top (B) slides the SOUND of every machine that can do it
// from what it plays to the sound of its scene in B: the continuous controls
// glide, the switches change at half way. Let go at the top (>= 90 %) = the
// rack scene B is launched (on the bar, as a tap; the sounds are already
// there); let go at the bottom (<= 10 %) = back to A; let go between = it
// stays where it is (Shift + the strip again goes on from there). Any other
// launch of a rack scene drops it (the machines keep what they have and the
// scene glides from there, as a recall).
//
// Threading: Core publishes one word per instrument (Instrument::xfadeAsk);
// the Instrument base class reads it in its own process() with an
// XfadeReceiver and calls onRackXfade() / onRackXfadeEnd(). A machine that
// can do it (Instrument::rackXfadeHas()) keeps an XfadeBlend of its controls.
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

enum XfadeState : int { XF_IDLE = 0, XF_ON = 1, XF_TAKE = 2, XF_BACK = 3, XF_DROP = 4 };
constexpr float kXfadeTake = 0.9f;  // let go at or above: the scene is taken
constexpr float kXfadeBack = 0.1f;  // at or below: back to A

/// serial << 40 | state << 32 | (pattern + 1) << 16 | x * 65535.
inline uint64_t xfadePack(uint32_t serial, int state, int pattern, float x) {
	x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	uint64_t p = static_cast<uint64_t>((pattern < -1 ? -1 : (pattern > 254 ? 254 : pattern)) + 1) & 0xFFu;
	uint64_t q = static_cast<uint64_t>(x * 65535.f + 0.5f) & 0xFFFFu;
	return (static_cast<uint64_t>(serial & 0xFFFFFFu) << 40) | (static_cast<uint64_t>(state & 0xFF) << 32) | (p << 16) | q;
}
struct XfadeWord {
	int state = XF_IDLE;
	int pattern = -1;
	float x = 0.f;
};
inline XfadeWord xfadeUnpack(uint64_t w) {
	XfadeWord r;
	r.state = static_cast<int>((w >> 32) & 0xFFu);
	r.pattern = static_cast<int>((w >> 16) & 0xFFu) - 1;
	r.x = static_cast<float>(w & 0xFFFFu) / 65535.f;
	return r;
}

/// The instrument side: called at every sample with the word Core wrote.
struct XfadeReceiver {
	uint64_t seen = 0;
	bool on = false;

	template <typename Move, typename End>
	void take(uint64_t w, Move&& move, End&& end) {
		if (w == seen)
			return;
		seen = w;
		XfadeWord a = xfadeUnpack(w);
		if (a.state == XF_ON) {
			on = true;
			move(a.pattern, a.x);
		}
		else if (on && (a.state == XF_TAKE || a.state == XF_BACK || a.state == XF_DROP)) {
			on = false;
			end(a.state);
		}
	}
};

/// A machine's side: `N` controls between what played when the hand came
/// (`from`) and the sound of the scene it goes to.
template <int N>
struct XfadeBlend {
	float from[N] = {};
	int pattern = -1;    // the scene it goes to, -1 = not crossfading
	float x = 0.f;
	bool taken = false;  // TAKE: the scene left keeps `from` (AUTO STORE)
	int takenFrom = -1;  // ... which scene that is
	int64_t dropAt = -1;  // DROP: the serial of the machine's Undo then, -1 = TAKE

	bool active() const { return pattern >= 0; }
	static float mix(float a, float b, float t, bool stepped) { return stepped ? (t >= 0.5f ? b : a) : a + (b - a) * t; }
	/// The hand comes: `now` is what plays. A second scene asked while it
	/// slides keeps the first `from`.
	void begin(const float* now, int n, int scene) {
		if (pattern < 0) {
			std::memcpy(from, now, sizeof(float) * static_cast<size_t>(n < N ? n : N));
			taken = false;
		}
		pattern = scene;
	}
	void end() { pattern = -1; }
	/// TAKE or DROP: `scene`, when it is left, keeps `from`, not the mix. After a DROP (`undoSerial`
	/// given) an edit of the hand makes what plays the scene's own again.
	void leave(int scene, int64_t undoSerial = -1) {
		taken = true;
		takenFrom = scene;
		dropAt = undoSerial;
	}
	bool leaves(int scene, unsigned undoSerial) const {
		return taken && takenFrom == scene && (dropAt < 0 || dropAt == static_cast<int64_t>(undoSerial));
	}
};

/// Core's side of the gesture (Session, Shift + the strip).
struct XfadeHand {
	bool touching = false;  // the finger is on the strip for the crossfader
	bool active = false;    // a crossfade holds the machines (between two touches too)
	int sceneA = -1;        // the rack scene that played when it began
	int sceneB = -1;        // the rack scene it goes to
	float x = 0.f;
	uint32_t serial = 0;

	/// The finger lands (Shift held on the Session page).
	void touch(int playing, int next) {
		touching = true;
		if (!active) {
			sceneA = playing;
			sceneB = next;
			x = 0.f;
		}
	}
	/// A strip position while touching (the rest value is not a gesture: the caller drops it).
	void move(float strip) { x = strip < 0.f ? 0.f : (strip > 1.f ? 1.f : strip); active = true; }
	/// The finger leaves: what the machines are told.
	int release() {
		touching = false;
		if (!active)
			return XF_IDLE;
		if (x >= kXfadeTake) {
			active = false;
			return XF_TAKE;
		}
		if (x <= kXfadeBack) {
			active = false;
			return XF_BACK;
		}
		return XF_ON;  // stays where it is
	}
	void drop() {
		active = touching = false;
		x = 0.f;
	}
	/// "XF S1>S3 40%".
	void text(char* out, size_t size, const char* a, const char* b) const {
		std::snprintf(out, size, "XF %s>%s %d%%", a, b, static_cast<int>(x * 100.f + 0.5f));
	}
};

}  // namespace core
