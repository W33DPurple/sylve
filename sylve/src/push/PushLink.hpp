#pragma once
// (2026-11-12, final) The Push unplugged and plugged back in the middle of a
// set. Pure C++17, no Rack dependency: tests/test_final_socle_jeu.cpp drives it.
//
// What Rack's MIDI API does (checked in the SDK, include/midi.hpp, Rack 2):
// a midi::Port keeps its `deviceId` until somebody calls setDeviceId(); there
// is no callback and no flag for a device that went away, and a driver's
// device object (the open handle) lives as long as a port is subscribed to
// it. So after a cable pulled out the port still says "open", on a handle
// that is dead, and plugging the Push back does not revive it: the port has
// to be closed (setDeviceId(-1), which drops the dead handle) and opened
// again. Two things tell that the device is gone:
//   * the port list: the name behind the id is no longer the Push's User port
//     (the list shrank, or the id now names something else);
//   * silence: the device no longer answers the identity request (it does in
//     both modes, every two seconds), nor sends anything.
// LinkWatch turns those into what the adapter must do; HeldSet remembers what
// was held on the device, so that everything is let go when it is lost.
#include "Push1.hpp"

#include <atomic>

namespace push {

/// (2026-12-25) How far the eight encoders and the master's go for a turn of the hand, in
/// per cent of what the device sends (100 = as before). SYLVE's setting; Rack stays at 100.
inline std::atomic<int>& encoderPercent() {
	static std::atomic<int> p{100};
	return p;
}

/// The steps of an encoder, eased: what is not given now is kept for the next step, so a
/// long turn goes exactly encoderPercent() as far. The first step after a touch or a change
/// of direction is always given. TEMPO and SWING have detents: as they are.
struct EncoderEase {
	int rest[static_cast<int>(Encoder::Count)] = {};  // hundredths of a step
	int8_t way[static_cast<int>(Encoder::Count)] = {};

	/// False: nothing to say this time. `e.delta` is what is left of the turn.
	bool pass(PushEvent& e, int percent) {
		const int i = static_cast<int>(e.encoder);
		if (i >= static_cast<int>(Encoder::Count) || e.encoder == Encoder::Tempo || e.encoder == Encoder::Swing)
			return true;
		if (e.type == PushEvent::Type::EncoderTouch) {
			rest[i] = way[i] = 0;
			return true;
		}
		if (e.type != PushEvent::Type::Encoder || percent >= 100)
			return true;
		const int8_t w = e.delta < 0 ? -1 : 1;
		if (w != way[i]) {
			way[i] = w;
			rest[i] = 100 - percent;  // the first step whole
		}
		rest[i] += (e.delta < 0 ? -e.delta : e.delta) * percent;
		const int steps = rest[i] / 100;
		rest[i] -= steps * 100;
		e.delta = static_cast<int8_t>(w * steps);
		return steps > 0;
	}
};

/// The decision of the adapter's poll (UI thread, every couple of seconds).
struct LinkWatch {
	enum class Act : uint8_t {
		None,
		Scan,    // ports closed: look for the Push
		Reopen,  // ports open on a device that is gone: close them, then look for it
	};
	/// Polls of silence in a row before the ports are closed and opened again
	/// (a device that is there but mute a moment is not torn down at once), and
	/// polls between two such tries while the silence lasts.
	static constexpr int kSilentPolls = 1;
	static constexpr int kRetryPolls = 2;

	int silentPolls = 0;
	int sinceReopen = 0;
	uint32_t reopens = 0;  // how many times the ports were closed for a lost device

	/// `autoDetect`: the adapter finds the port by itself (off: the hand chose
	/// the ports in the menu, nothing is ever closed for it).
	/// `open`: both ports have a device. `present`: the names behind their ids
	/// are still the Push's. `silent`: no answer for kSilenceTimeout.
	Act poll(bool autoDetect, bool open, bool present, bool silent) {
		if (!autoDetect) {
			silentPolls = 0;
			return Act::None;
		}
		if (!open) {
			silentPolls = 0;
			sinceReopen = 0;
			return Act::Scan;
		}
		if (!present) {
			silentPolls = 0;
			sinceReopen = 0;
			reopens++;
			return Act::Reopen;
		}
		if (!silent) {
			silentPolls = 0;
			sinceReopen = 0;
			return Act::None;
		}
		// Open, the name is there, and nothing answers: the handle of before the
		// cable came out. Closed and opened again, then left a moment to answer.
		silentPolls++;
		if (sinceReopen > 0) {
			sinceReopen--;
			return Act::None;
		}
		if (silentPolls < kSilentPolls)
			return Act::None;
		sinceReopen = kRetryPolls;
		reopens++;
		return Act::Reopen;
	}
};

/// The engine side of the link: when to greet the device again and when to
/// let go of what was held.
struct LinkState {
	bool connected = false;
	bool alive = false;       // it answered since the last (re)connection
	bool lostSaid = false;    // the loss was reported, until it answers again
	uint32_t seenOpens = 0;

	struct Out {
		bool greet = false;  // send User mode, aftertouch, inquiry, the whole surface
		bool lost = false;   // the device is gone: let go of everything held (once)
	};

	/// Once per engine frame. `open`: both ports have a device. `opens`: a
	/// count the UI thread raises each time it opened the ports (a close and
	/// an open between two frames is seen). `silent`: no answer for too long.
	Out step(bool open, uint32_t opens, bool silent) {
		Out o;
		if (open && (!connected || opens != seenOpens)) {
			// Ports just opened, or opened again on a new handle.
			if (connected && !lostSaid)
				o.lost = true;  // closed and opened between two frames: what was held is void
			connected = true;
			alive = false;
			seenOpens = opens;
			o.greet = true;
			lostSaid = lostSaid || o.lost;
		}
		else if (!open && connected) {
			connected = false;
			alive = false;
			o.lost = !lostSaid;
			lostSaid = true;
		}
		else if (connected && silent && !lostSaid) {
			o.lost = true;
			lostSaid = true;
		}
		return o;
	}
	/// The device answered (an identity reply, or anything it sent).
	void heard() {
		alive = true;
		lostSaid = false;
	}
};

/// What is held on the device. Fed with every event that comes from the
/// hardware; when the device is lost, releaseAll() gives the releases it will
/// never send, in an order that undoes the hand (pads and buttons first, the
/// modifiers Shift and Select last, so a release is read with the modifier the
/// press was read with).
struct HeldSet {
	bool pad[kPadCount] = {};
	bool button[128] = {};
	bool upper[kRowButtons] = {};
	bool lower[kRowButtons] = {};
	bool scene[kSceneButtons] = {};
	bool touch[static_cast<int>(Encoder::Count)] = {};
	bool strip = false;
	bool pedal[2] = {};

	void clear() { *this = HeldSet(); }

	void track(const PushEvent& e) {
		switch (e.type) {
			case PushEvent::Type::PadDown:
				if (e.row < kPadRows && e.col < kPadCols)
					pad[e.row * kPadCols + e.col] = true;
				break;
			case PushEvent::Type::PadUp:
				if (e.row < kPadRows && e.col < kPadCols)
					pad[e.row * kPadCols + e.col] = false;
				break;
			case PushEvent::Type::Button:
				if (e.button != Button::None && static_cast<uint8_t>(e.button) < 128)
					button[static_cast<uint8_t>(e.button)] = e.down;
				break;
			case PushEvent::Type::UpperButton: upper[e.index % kRowButtons] = e.down; break;
			case PushEvent::Type::LowerButton: lower[e.index % kRowButtons] = e.down; break;
			case PushEvent::Type::SceneButton: scene[e.index % kSceneButtons] = e.down; break;
			case PushEvent::Type::EncoderTouch:
				if (static_cast<int>(e.encoder) < static_cast<int>(Encoder::Count))
					touch[static_cast<int>(e.encoder)] = e.down;
				break;
			case PushEvent::Type::StripTouch: strip = e.down; break;
			case PushEvent::Type::Pedal: pedal[e.index & 1] = e.down; break;
			default: break;
		}
	}

	/// How many things are held.
	int count() const {
		int n = (strip ? 1 : 0) + (pedal[0] ? 1 : 0) + (pedal[1] ? 1 : 0);
		for (bool b : pad)
			n += b;
		for (bool b : button)
			n += b;
		for (int i = 0; i < kRowButtons; i++)
			n += upper[i] + lower[i] + scene[i];
		for (bool b : touch)
			n += b;
		return n;
	}

	bool any() const {
		for (bool b : pad)
			if (b)
				return true;
		for (bool b : button)
			if (b)
				return true;
		for (int i = 0; i < kRowButtons; i++)
			if (upper[i] || lower[i] || scene[i])
				return true;
		for (bool b : touch)
			if (b)
				return true;
		return strip || pedal[0] || pedal[1];
	}

	/// Calls emit(const PushEvent&) with the release of everything held, then
	/// holds nothing. Returns how many releases were given.
	template <typename F>
	int releaseAll(F&& emit) {
		int n = 0;
		for (int i = 0; i < kPadCount; i++)
			if (pad[i]) {
				pad[i] = false;
				emit(PushEvent::padUp(i / kPadCols, i % kPadCols));
				n++;
			}
		for (int i = 0; i < kSceneButtons; i++)
			if (scene[i]) {
				scene[i] = false;
				emit(PushEvent::sceneButton(i, false));
				n++;
			}
		for (int i = 0; i < kRowButtons; i++) {
			if (lower[i]) {
				lower[i] = false;
				emit(PushEvent::lowerButton(i, false));
				n++;
			}
			if (upper[i]) {
				upper[i] = false;
				emit(PushEvent::upperButton(i, false));
				n++;
			}
		}
		for (int i = 0; i < static_cast<int>(Encoder::Count); i++)
			if (touch[i]) {
				touch[i] = false;
				emit(PushEvent::encoderTouch(static_cast<Encoder>(i), false));
				n++;
			}
		if (strip) {
			strip = false;
			emit(PushEvent::stripTouch(false));
			n++;
		}
		for (int i = 0; i < 2; i++)
			if (pedal[i]) {
				pedal[i] = false;
				emit(PushEvent::pedal(i, false));
				n++;
			}
		// Every button but the two modifiers, then Select, then Shift.
		const uint8_t shift = static_cast<uint8_t>(Button::Shift), select = static_cast<uint8_t>(Button::Select);
		for (int i = 0; i < 128; i++)
			if (button[i] && i != shift && i != select) {
				button[i] = false;
				emit(PushEvent::buttonPress(static_cast<Button>(i), false));
				n++;
			}
		if (button[select]) {
			button[select] = false;
			emit(PushEvent::buttonPress(Button::Select, false));
			n++;
		}
		if (button[shift]) {
			button[shift] = false;
			emit(PushEvent::buttonPress(Button::Shift, false));
			n++;
		}
		return n;
	}
};

}  // namespace push
