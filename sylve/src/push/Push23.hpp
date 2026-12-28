#pragma once
// The Push 2 and the Push 3, under the machines: nothing above this file knows about them.
// The machines and Core keep speaking Push 1 (Push1.hpp); PushSurface::flush() writes its messages
// here instead of a port, and this file says them again in the language of the device:
//   pads and buttons   the same picture, by the device's own numbers and palette
//   the four lines     kept, for the picture of the display (Screen.hpp)
//   what comes back    decoded into the PushEvents of the Push 1
// Pure C++17. Every number: docs_push23/SOURCES.md; every button: docs_push23/BOUTONS.md.
// Not tried on a device yet. The Push 1 never goes through here.
#include "Push1.hpp"

#include <atomic>
#include <cstdint>
#include <initializer_list>
#include <string>

namespace push {

/// SETTINGS, "Push 2 and 3 (trial)": off, Sylve leaves such a device alone.
inline std::atomic<bool>& trial23() {
	static std::atomic<bool> on{false};
	return on;
}
/// The mode without a device (the robot's "push2 2 FOLDER"): 2 or 3 as if one were plugged in, 0 no.
/// Its messages and its pictures go to `folder`; no port and no USB is opened. Read on the UI thread.
struct Pretend {
	int model = 0;
	std::string folder;
};
inline Pretend& pretend() {
	static Pretend p;
	return p;
}

enum class PushModel : uint8_t { None = 0, Push1 = 1, Push2 = 2, Push3 = 3 };

/// Where a button of the Push 1 is on the two others (its controller number; 255 = nowhere).
struct ButtonPlace {
	Button button;
	uint8_t push2, push3;
	bool coloured;       // a palette index, not a white level
	const char* name2;   // what is printed on it
	const char* name3;
};
extern const ButtonPlace kPlaces[kButtonCount];
const ButtonPlace& placeOf(Button b);

/// The device behind an identity reply, None when it is not a Push 2 or 3.
PushModel identityOf(const uint8_t* bytes, int size);

/// The closed list of what may be sent to the device. Everything Sylve sends to a Push 2 or 3
/// passes here last; what is not in the list does not leave.
bool allowed(PushModel m, const uint8_t* bytes, int size);

/// The port the device plays on: User for the Push 2, the first one for the Push 3.
/// None when the name is of something else (a Push 1 included).
PushModel portModel(const char* name, bool input);

class Push23 : public MidiSink {
public:
	enum class Phase : uint8_t { Off, Asking, Opening, Reading, Writing, Ready, Closing };

	/// The device just came (or came back): nothing is known of it, it is asked who it is.
	/// `expected`: what its port is called; another answer and nothing more is sent.
	void start(PushModel expected);
	void stop() { phase_ = Phase::Off; }
	/// What PushSurface sends: kept, and said to the device by tick().
	void send(const uint8_t* bytes, int size) override;
	/// A message of the device. True: `e` is an event for Core.
	bool receive(const uint8_t* bytes, int size, PushEvent& e);
	/// Time goes by: sends what is due, a few messages at a time.
	void tick(float dt, MidiSink& out);
	/// The device given back: lights off, its palette, its Live mode. Call tick() until closed().
	void close();
	bool closed() const { return phase_ == Phase::Off; }
	/// Messages were lost on the way: every light is said again.
	void forget() { for (bool& s : sent_) s = false; }

	PushModel model() const { return model_; }
	Phase phase() const { return phase_; }
	const char* phaseText() const;
	/// Another device answered under that name: nothing is sent to it.
	bool stranger() const { return stranger_; }
	/// True once after the device forgot its lights: the surface has to be sent whole.
	bool wantsAll() { const bool w = wantsAll_; wantsAll_ = false; return w; }
	/// The palette of the machines is in the device (false: the nearest colours of its own).
	bool ownPalette() const { return ownPalette_; }
	/// Messages the closed list refused: 0, or a fault of this file.
	uint32_t refused() const { return refused_; }

	const char* line(int l) const { return lines_[l]; }
	uint32_t linesVersion() const { return linesVersion_; }
	/// The lights of the two rows beside the display, 0xRRGGBB, 0 = off.
	uint32_t rowLight(bool above, int index) const;
	/// Encoders under a finger, bit 0 = the first.
	uint8_t touched() const { return touched_; }
	/// Push 3: the small knob is one for tempo and swing, a press changes over.
	bool knobIsSwing() const { return knobSwing_; }
	bool knobSaid() const { return knobSaid_ > 0.f; }

	/// The colour of the device's palette that is nearest (tests).
	static uint8_t nearest(uint32_t rgb, const uint32_t* palette, const bool* known);

private:
	/// A light: 64 pads, then 128 controllers.
	struct Light {
		uint8_t a = 0, b = 0, anim = 0;  // the colour, the second one, the channel it moves on (0 = still)
		bool operator!=(const Light& o) const { return a != o.a || b != o.b || anim != o.anim; }
	};
	static constexpr int kLights = kPadCount + 128;

	void give(MidiSink& out, const uint8_t* bytes, int size);
	void command(MidiSink& out, std::initializer_list<uint8_t> args);
	void light(MidiSink& out, int item, const Light& l, bool force);
	void setLight(int cc, const Light& l);
	void enter(Phase p);
	void paletteRead();
	void nearestMap();
	bool lightsStep(MidiSink& out, int budget);

	PushModel model_ = PushModel::None;
	Phase phase_ = Phase::Off;
	int step_ = 0;            // inside a phase
	int tries_ = 0;
	float since_ = 0.f;       // since the last question
	bool stranger_ = false, wantsAll_ = false, ownPalette_ = false;
	int takes_ = 0;           // times the device was taken back from Live
	uint32_t refused_ = 0;

	struct Entry { uint8_t v[8]; };  // r, g, b, w: low 7 bits, high bit
	Entry palette_[128];      // as read now
	Entry saved_[128];        // as it was before Sylve
	bool known_[128] = {};
	bool savedSet_ = false;
	uint8_t map_[128];        // colour of the machines -> entry of the device

	Light want_[kLights], has_[kLights];
	bool sent_[kLights] = {};
	int cursor_ = 0;
	float clock_ = 0.f, blink_ = 0.f, beat_ = 0.f;
	bool clockStarted_ = false;

	char lines_[kDisplayLines][kDisplayWidth];
	uint32_t linesVersion_ = 0;
	uint8_t touched_ = 0;
	bool knobSwing_ = false;
	float knobSaid_ = 0.f;
};

}  // namespace push
