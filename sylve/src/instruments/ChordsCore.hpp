#pragma once
// Push Chords without Rack: everything that decides what its outputs carry.
// Pure C++17 (tests/test_chordsplay.cpp, tests/test_chordsclip.cpp); the
// module (Chords.cpp) hands it its params and its events, and copies what it
// says to the jacks, to the built-in voice and to the synths next door.
//
// ONE PERFORMER. A chord, whoever plays it (a pad under the hand, a
// progression, a recorded loop, the generative player, a scene), goes through
// Performer::play() and comes out as six lines of pitch, gate and velocity.
// There is no second way to make a note, so a passage and its replay can only
// differ by what was not written down. What is written down:
//   * a note loop (Record): every pad with its tick and its velocity, the
//     moment the hand let go, the chords pressure grew (a mark with the
//     pressure, at its tick) and the rests (Delete: a mark);
//   * a progression (a button of the row held): each chord with its velocity,
//     the tension pressure added, and, while the clock runs, its place on the
//     beat and the moment the hand let go (ChordsBank.hpp);
//   * for both, the voicing the first chord was led FROM (Anchor): each pass
//     starts its voice leading from there, so every pass is voiced like the
//     passage that was played, whatever was played in between. (Not the
//     generative player above Drift 0: its passes are not the passage, and
//     its chords are led one from the other all along.)
// What is not written down is what the player keeps under the hand while it
// replays: the encoders, the latch, the strip, the Octave buttons, the mood.
//
// GATE (the encoder, with the built-in voice off). 100 % = LEGATO: a voice
// held over from the chord before is not gated again, its pitch just moves
// (what Chords always did). 90-99 % = FULL: every chord gates all its voices
// again (two milliseconds low first) and holds them until the next one. Below:
// the gate lasts that long, 0.05 s to 8 s, then falls by itself.
#include "ChordsGen.hpp"
#include "../core/NoteLink.hpp"

#include <cmath>
#include <cstdio>

namespace chordscore {

using chordsbank::Step;
using chordsgen::Arp;
using theory::Chord;

constexpr int kVoices = 6;
constexpr float kRetrigSeconds = 0.002f;

/// What the encoders say right now.
struct Settings {
	float octave = 0.f;    // the Octave encoder (rounded when read)
	float tension = 0.f;   // the Tension encoder, as the param holds it
	float spread = 0.f;
	float strum = 0.f;     // seconds between two voices
	float glide = 0.f;     // seconds
	float gate = 1.f;      // 0..1, see gateMode()
	float velocity = 0.5f; // 0..1: 0.5 = as played, 1 = twice as hard
	int colours = 0;       // (corr melodie, M3) 1: the eight rows play the colours of jazz (kJazzRows)
	int tensionFill = 0;   // (corr2 melodie, M17) 1: every step of Tension changes the chord (theory::addTension)
	int jazzVoicing = 0;   // (lot1512 son, 6) 0 as before, 1 ROOTLESS, 2 DROP 2 (Shift + Octave Up again, rows JAZZ on)
};
/// (corr melodie, M3) Rows JAZZ (Shift + Octave Up; Shift + Octave Down: back): the
/// flavour each pad row plays. What is recorded stays the row; it plays as the rows are set.
constexpr theory::ChordFlavor kJazzRows[8] = {theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth, theory::ChordFlavor::Sixth,
                                              theory::ChordFlavor::MinorSixth, theory::ChordFlavor::SixNine, theory::ChordFlavor::Thirteenth,
                                              theory::ChordFlavor::Dom7, theory::ChordFlavor::Alt};
inline Step coloured(Step st, const Settings& set) {
	if (set.colours == 1 && st.flavor >= 0 && st.flavor < 8)
		st.flavor = static_cast<int8_t>(kJazzRows[st.flavor]);
	return st;
}

// --- the two encoders that change with the built-in voice ------------------------------
// Encoders 6 and 7 are Bright and Length of the built-in voice. With that
// voice off (the default) they would turn nothing: they are Velocity and Gate
// of what the synths get. The ids are those of the Rack params of the module.
constexpr int kBrightParam = 5, kLengthParam = 6, kGateParam = 11, kVelocityParam = 12;
constexpr const char* kVoiceLabels[8] = {"Tension", "Spread", "Octave", "Strum", "Glide", "Bright", "Length", "Space"};
constexpr const char* kDriverLabels[8] = {"Tension", "Spread", "Octave", "Strum", "Glide", "Velocity", "Gate", "Space"};
/// The Rack param encoder 0..7 turns, -1 = none.
inline int encoderParam(int encoder, bool voiceOn) {
	if (encoder < 0 || encoder >= push::kEncoders)
		return -1;
	if (!voiceOn && encoder == kBrightParam)
		return kVelocityParam;
	if (!voiceOn && encoder == kLengthParam)
		return kGateParam;
	return encoder;
}
inline const char* encoderLabel(int encoder, bool voiceOn) { return (voiceOn ? kVoiceLabels : kDriverLabels)[encoder & 7]; }

enum class GateMode : uint8_t { Timed, Full, Legato };
inline GateMode gateMode(float g) {
	return g >= 0.995f ? GateMode::Legato : g >= 0.9f ? GateMode::Full : GateMode::Timed;
}
/// The length of a timed gate: 0.05 s at 0, 8 s just under FULL.
inline float gateSeconds(float g) {
	float x = g < 0.f ? 0.f : (g > 0.9f ? 0.9f : g);
	return 0.05f * std::pow(160.f, x / 0.9f);
}
inline void gateText(float g, char* out, size_t size) {
	switch (gateMode(g)) {
		case GateMode::Legato: std::snprintf(out, size, "legato"); break;
		case GateMode::Full: std::snprintf(out, size, "full"); break;
		default: {
			float s = gateSeconds(g);
			if (s < 1.f)
				std::snprintf(out, size, "%dms", static_cast<int>(std::lround(s * 1000.f)));
			else
				std::snprintf(out, size, "%.1fs", s);
		}
	}
}

/// One of the six voices, as the jacks carry it.
struct Line {
	float target = 0.f;    // volts
	float pitch = 0.f;     // volts, after the glide
	bool gate = false;
	bool pending = false;  // the gate rises when `wait` has run out (strum, or a gate being struck again)
	float wait = 0.f;      // seconds
	float left = -1.f;     // seconds of gate left; < 0 = it holds
	float vel = 1.f;       // as played, 0..1
	bool tail = false;     // the built-in voice still rings on it (the module says so)
};

struct Performer {
	chordsgen::Voicing voicing;  // the last chord as played: voice-led, then what a step adds
	Arp arp;
	Line line[kVoices];
	bool chordOn = false;  // a chord is held or latched
	int litDegree = -1, litFlavor = -1;
	int litRow = -1;  // (corr melodie, M3) the pad row (litFlavor: the flavour it played, a colour of jazz with Rows JAZZ)
	int arpVoice = -1;
	int64_t chordTick = -1;  // the tick the chord was played on
	float bass = 0.f, lead = 0.f;  // volts: the lowest note an octave down, the highest note

	/// A chord. `tension`: tension notes in all; `vel`: 0..1.
	void play(const theory::Scale& s, int root, const Step& step, const Settings& set, int octave, int tension, float vel, int64_t tick = -1) {
		const Step st = coloured(step, set);  // (corr melodie, M3)
		chordTick = tick;
		voicing.play(s, root, st, octave, tension, static_cast<int>(std::lround(set.spread)), set.tensionFill != 0, set.jazzVoicing);
		const Chord& led = voicing.sound;
		litDegree = st.degree;
		litFlavor = st.flavor;
		litRow = step.flavor;
		chordOn = true;
		bool again = gateMode(set.gate) != GateMode::Legato;
		for (int v = 0; v < kVoices; v++) {
			Line& l = line[v];
			if (v < led.size) {
				l.target = static_cast<float>(led.pitches[v]) / 12.f;
				if (!(l.gate || l.tail) || set.glide <= 0.f)
					l.pitch = l.target;
				l.vel = vel;
				if (arp.mode == Arp::Off) {
					l.wait = set.strum * static_cast<float>(v);
					if (again && l.gate) {
						// Struck again: the gate falls long enough to be seen.
						l.gate = false;
						if (l.wait < kRetrigSeconds)
							l.wait = kRetrigSeconds;
					}
					l.pending = true;
				}
			}
			else {
				l.gate = false;
				l.pending = false;
			}
		}
		if (led.size > 0) {
			bass = static_cast<float>(led.pitches[0]) / 12.f - 1.f;
			lead = static_cast<float>(led.pitches[led.size - 1]) / 12.f;
		}
		if (arp.mode != Arp::Off)
			arp.restart();
	}
	void release() {
		chordOn = false;
		for (Line& l : line) {
			l.gate = false;
			l.pending = false;
		}
		arpVoice = -1;
	}
	/// A scene button chose an arpeggio (0 = off).
	void setArp(int mode) {
		arp.mode = arp.mode == mode ? static_cast<int>(Arp::Off) : mode;
		if (arp.mode == Arp::Off) {
			arpVoice = -1;
			if (chordOn)
				for (int v = 0; v < voicing.sound.size; v++) {
					line[v].pending = true;
					line[v].wait = 0.f;
				}
		}
		else
			for (Line& l : line) {
				l.gate = false;
				l.pending = false;
			}
	}
	/// One tick of the clock: the arpeggio takes the chord that sounds.
	template <typename R>
	void arpTick(int64_t tick, const Settings& set, R&& below) {
		// Not on the tick of the chord itself: a pad lands after the step of its
		// tick, a loop or a progression before it. One rule for the three.
		if (tick == chordTick)
			return;
		int voice = arp.step(tick, chordOn ? voicing.sound.size : 0, below);
		if (voice < 0)
			return;
		for (Line& l : line) {
			l.gate = false;
			l.pending = false;
		}
		Line& l = line[voice];
		l.pitch = l.target;
		l.gate = true;
		l.left = gateMode(set.gate) == GateMode::Timed ? gateSeconds(set.gate) : -1.f;
		arpVoice = voice;
	}
	/// One sample: strum, gates struck again, timed gates, glide.
	void advance(float dt, const Settings& set) {
		bool timed = gateMode(set.gate) == GateMode::Timed;
		for (Line& l : line) {
			if (l.pending) {
				l.wait -= dt;
				if (l.wait <= 0.f) {
					l.pending = false;
					if (!l.gate || timed)
						l.left = timed ? gateSeconds(set.gate) : -1.f;
					l.gate = true;
				}
			}
			else if (l.gate && l.left >= 0.f) {
				l.left -= dt;
				if (l.left <= 0.f) {
					l.left = -1.f;
					l.gate = false;
				}
			}
			if (set.glide > 0.f) {
				float k = dt / set.glide;
				l.pitch += (l.target - l.pitch) * (k < 1.f ? k : 1.f);
			}
			else
				l.pitch = l.target;
		}
	}
	/// A voice of the chord has its gate up (the BASS GATE jack).
	bool anyGate() const {
		for (int v = 0; v < voicing.sound.size && v < kVoices; v++)
			if (line[v].gate)
				return true;
		return false;
	}
	/// The velocity sent (the VEL jack, the synths next door): as played, times
	/// the Velocity encoder.
	static float velOut(float vel, const Settings& set) {
		float v = vel * 2.f * set.velocity;
		return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
	}
	/// What a synth next door gets. `voices`: what it can take (1 = mono).
	/// `monoRole`: core::NoteLink::Bass or Lead, for a mono synth.
	void frame(const Settings& set, int voices, int monoRole, core::NoteFrame& f) const {
		f = core::NoteFrame();
		if (voices <= 0)
			return;
		if (voices == 1) {
			f.channels = 1;
			f.pitch[0] = monoRole == core::NoteLink::Lead ? lead : bass;
			f.gate[0] = anyGate() ? 10.f : 0.f;
			int n = voicing.sound.size;
			f.vel[0] = velOut(n > 0 ? line[monoRole == core::NoteLink::Lead ? n - 1 : 0].vel : 0.f, set);
			return;
		}
		f.channels = voices < kVoices ? voices : kVoices;
		for (int v = 0; v < f.channels; v++) {
			f.pitch[v] = line[v].pitch;
			f.gate[v] = line[v].gate ? 10.f : 0.f;
			f.vel[v] = velOut(line[v].vel, set);
		}
	}
};

// --- the quantizer ------------------------------------------------------------------

/// Bit n: pitch class n (0 = C) is allowed.
inline uint16_t chordMask(const Chord& c) {
	uint16_t m = 0;
	for (int i = 0; i < c.size; i++)
		m = static_cast<uint16_t>(m | (1u << theory::floorMod(c.pitches[i], 12)));
	return m;
}
inline uint16_t moodMask(const theory::Scale& s, int root) {
	uint16_t m = 0;
	for (int i = 0; i < s.size; i++)
		m = static_cast<uint16_t>(m | (1u << theory::floorMod(root + s.semis[i], 12)));
	return m;
}
/// The nearest allowed note (the lower one when two are as near).
inline float snapVolts(float volts, uint16_t mask) {
	if ((mask & 0xFFF) == 0)
		return volts;
	int n = static_cast<int>(std::lround(volts * 12.f));
	for (int d = 0; d <= 6; d++) {
		if ((mask >> theory::floorMod(n - d, 12)) & 1)
			return static_cast<float>(n - d) / 12.f;
		if ((mask >> theory::floorMod(n + d, 12)) & 1)
			return static_cast<float>(n + d) / 12.f;
	}
	return volts;
}
/// The quantizer input: a voltage snapped to the chord that sounds (or to the
/// mood). With a cable in TRIG the voltage is sampled on each rising edge;
/// what is held goes on following the chords.
struct Quantizer {
	float held = 0.f;
	bool high = false;
	float process(float in, bool trigPatched, float trig, uint16_t mask) {
		if (!trigPatched)
			held = in;
		else {
			bool was = high;
			high = high ? trig > 0.1f : trig >= 1.f;
			if (high && !was)
				held = in;
		}
		return snapVolts(held, mask);
	}
};

// --- the instrument -----------------------------------------------------------------

/// What Chords knows of the world when it is called.
struct World {
	const theory::Scale* scale = nullptr;
	int root = 0;
	bool running = false;
	int64_t tick = 0;
	bool shift = false;
	Settings set;
	chordsgen::Params gen;        // Drift, Density, Range
	core::PlayWrite* play = nullptr;  // the note loops of the instrument
	core::PlayHost* host = nullptr;
	int sideVoices[2] = {0, 0};   // what the synth on the left / right can take (0 = nobody, 1 = mono)
};

/// The voicing a passage was led from.
struct Anchor {
	bool set = false;  // false: nothing was kept (a patch of before): the chain goes on as it is
	Chord chain;       // may be empty: the passage was led from nothing
	int octave = 0;
};

struct Core {
	Performer perf;
	chordsgen::Player player;
	chordsgen::Rng rng;
	bool latch = true;
	float energy = 0.6f;
	int octaveShift = 0;
	int colours = 0;  // (corr melodie, M3) Settings::colours, saved ("jazzRows")
	int jazzVoicing = 0;  // (lot1512 son, 6) Settings::jazzVoicing, saved ("jazzVoicing") only when set
	int tensionFill = 0;  // (corr2 melodie, M17) Settings::tensionFill: 1 on a new module ("tensionFill"), absent 0
	// The hand.
	int heldDegree = -1, heldFlavor = -1;
	float pressure = 0.f;
	bool handOwns = false;   // the chord that sounds is the hand's
	bool deleteHeld = false;
	int64_t now = 0;         // the tick of what is being played
	// The loop that replays.
	int loopDegree = -1, loopFlavor = -1;
	Anchor progAnchor[chordsbank::kProgressions], loopAnchor[core::PlayWrite::kLoops];
	// The synths next door: [0] = left, [1] = right.
	bool sideOn[2] = {true, true};
	uint8_t sideMono[2] = {core::NoteLink::Bass, core::NoteLink::Bass};

	Core() { rng.seed(777); }

	/// Where the player's chords go: the same voices, as a pad would.
	struct Out : chordsgen::Sink {
		Core* c;
		const World* w;
		Out(Core* core, const World& world) : c(core), w(&world) {}
		void chord(const Step& s) override { c->playerChord(s, *w); }
		void release() override { c->perf.release(); }
	};

	chordsgen::Ctx context(const World& w) const {
		chordsgen::Ctx c;
		c.scale = w.scale;
		c.root = w.root;
		c.running = w.running;
		c.latch = latch;
		c.loopSlot = w.play ? w.play->loopPlaying() : -1;
		c.loop = c.loopSlot >= 0 ? &w.play->loops[c.loopSlot] : nullptr;
		return c;
	}
	/// The velocity of a chord from a pad hit (1..127).
	float padVelocity(int value) const { return 0.4f + 0.6f * (static_cast<float>(value) / 127.f) * (0.5f + energy); }
	int octave(const World& w) const { return static_cast<int>(std::lround(w.set.octave)) + octaveShift; }
	static int tensionOf(const World& w, float press) { return static_cast<int>(std::lround(w.set.tension + press * 2.f)); }

	void playChord(int degree, int flavor, const World& w, float vel, int tension) {
		if (!w.scale)
			return;
		Step plain;
		plain.degree = static_cast<int8_t>(degree);
		plain.flavor = static_cast<int8_t>(flavor);
		perf.play(*w.scale, w.root, plain, w.set, octave(w), tension, vel, now);
	}
	void applyAnchor(const Anchor& a) {
		if (!a.set)
			return;
		perf.voicing.chain = a.chain;
		perf.voicing.octave = a.octave;
	}
	Anchor anchorNow() const {
		Anchor a;
		a.set = true;
		a.chain = perf.voicing.chain;
		a.octave = perf.voicing.octave;
		return a;
	}
	/// A chord of the progression that plays, of the generative player, or of
	/// the loop it plays.
	void playerChord(const Step& s, const World& w) {
		if (!w.scale)
			return;
		// The first chord of a pass, in order: led from where the passage was, so
		// that every pass is the passage. That holds while the passes are the same
		// (a progression played straight, the generative player at Drift 0). A
		// path that wanders is not a passage played again: its chords are led one
		// from the other all along, the first of a pass like any other, and the
		// register of the chain (theory::Register) is what keeps it in place.
		if (player.effective().drift <= 0.f && player.cur.index == 0 && !(player.cur.flags & chordsgen::kOrder)) {
			if (player.source == chordsgen::Player::Prog && player.playing >= 0)
				applyAnchor(progAnchor[player.playing]);
			else if (player.source == chordsgen::Player::Loop && player.sourceKey >= 0 && player.sourceKey < core::PlayWrite::kLoops)
				applyAnchor(loopAnchor[player.sourceKey]);
		}
		handOwns = false;
		float vel = s.vel ? padVelocity(s.vel) : 0.5f + 0.5f * energy;
		// A chord pressure grew was struck plain first: led the same way.
		if (s.tens > 0)
			perf.voicing.play(*w.scale, w.root, coloured(s, w.set), octave(w), tensionOf(w, 0.f), static_cast<int>(std::lround(w.set.spread)), w.set.tensionFill != 0, w.set.jazzVoicing);
		perf.play(*w.scale, w.root, s, w.set, octave(w), tensionOf(w, 0.f) + s.tens, vel, now);
	}

	// --- the hand ---------------------------------------------------------------------
	void onPushEvent(const push::PushEvent& e, const World& w) {
		using T = push::PushEvent::Type;
		player.params = w.gen;
		now = w.tick;
		Out out(this, w);
		switch (e.type) {
			case T::PadDown: {
				heldDegree = e.col;
				heldFlavor = e.row;
				pressure = 0.f;
				handOwns = true;
				loopDegree = loopFlavor = -1;
				// The first chord of a new loop: what it is led from goes with the loop.
				if (w.play && w.play->recording && w.play->recNewLoop && w.play->recNotes == 1)
					loopAnchor[w.play->slot] = anchorNow();
				// A progression button is held: the chord is recorded. The first one
				// replaces what the progression held (Undo brings it back).
				chordsbank::Bank& bank = player.bank;
				if (bank.record(e.col, e.row, e.value, w.tick, w.running) && bank.recorded == 1)
					progAnchor[bank.recording] = anchorNow();
				if (player.genOn && bank.recording < 0)
					player.handPlayed();  // GEN goes on: its next chord takes over from the hand's
				else {
					player.playing = -1;
					player.sync(w.tick, context(w), out);
				}
				playChord(e.col, e.row, w, padVelocity(e.value), tensionOf(w, 0.f));
				break;
			}
			case T::PadUp:
				if (e.col == heldDegree && e.row == heldFlavor) {
					heldDegree = heldFlavor = -1;
					pressure = 0.f;
					if (!latch && handOwns) {
						perf.release();
						player.bank.released(w.tick);
					}
				}
				break;
			case T::PadPressure:
			case T::ChannelPressure:
				if (heldDegree >= 0) {
					float p = static_cast<float>(e.value) / 127.f;
					if (p > pressure + 0.25f && perf.chordOn) {
						pressure = p;
						// More tension: the chord is struck again, grown. Written down
						// where it is being recorded.
						int before = tensionOf(w, 0.f), grown = tensionOf(w, p);
						playChord(heldDegree, heldFlavor, w, perf.line[0].vel, grown);
						player.bank.grown(grown - before);
						if (w.play)
							w.play->recordAux(heldFlavor * push::kPadCols + heldDegree, e.value < 1 ? 1 : e.value, w.tick);
					}
					else
						pressure = p;
				}
				break;
			case T::SceneButton:
				if (!e.down)
					break;
				if (e.index == 0) {
					latch = !latch;
					if (!latch && heldDegree < 0)
						perf.release();
				}
				else if (e.index <= 4)
					perf.setArp(e.index);  // Arp::Up..Arp::Random
				else
					perf.arp.rate = e.index - 5;
				break;
			case T::LowerButton:
				// Shift + buttons 7 and 8: what the synth on the left / on the right gets.
				if (w.shift && e.index >= 6) {
					if (e.down)
						cycleSide(e.index - 6, w.sideVoices[e.index - 6]);
					break;
				}
				if (!w.play || !w.host)
					break;
				if (e.down)
					player.lowerDown(e.index, w.shift, deleteHeld, w.tick, context(w), *w.play, *w.host, out);
				else
					player.lowerUp(e.index, w.tick, context(w), out);
				break;
			case T::Button:
				if (e.button == push::Button::Delete)
					deleteHeld = e.down;
				if ((e.button == push::Button::OctaveUp || e.button == push::Button::OctaveDown) && e.down && w.shift) {
					// (corr melodie, M3) Shift + Octave: the rows of jazz, or back
					// (lot1512 son, 6) Shift + Octave Up again, the rows JAZZ on: the voicing, ROOTLESS, DROP 2, as before
					if (e.button == push::Button::OctaveUp && colours == 1) {
						jazzVoicing = (jazzVoicing + 1) % 3;
						static const char* const kV[3] = {"VOICING: as before", "VOICING: ROOTLESS", "VOICING: DROP 2"};
						player.sayf("%s", kV[jazzVoicing]);
					}
					else {
						colours = e.button == push::Button::OctaveUp ? 1 : 0;
						if (!colours)
							jazzVoicing = 0;
						player.sayf("%s", colours ? "ROWS: 7 9 6 m6 6/9 13 V7 alt" : "ROWS: as before (Shift+Oct Up)");
					}
				}
				else if (e.button == push::Button::OctaveUp && e.down)
					octaveShift = octaveShift < 3 ? octaveShift + 1 : 3;
				else if (e.button == push::Button::OctaveDown && e.down)
					octaveShift = octaveShift > -3 ? octaveShift - 1 : -3;
				else if (e.button == push::Button::Delete && e.down) {
					// Silence, now: a rest where something is being recorded.
					perf.release();
					handOwns = false;
					if (w.play)
						w.play->recordAux(0, 0, w.tick);
					player.bank.record(-1, 0, 0, w.tick, w.running);
					player.playing = -1;
					player.sync(w.tick, context(w), out);
				}
				else if (e.button == push::Button::Undo && e.down) {
					if (player.undo(w.tick, context(w), out))
						player.sayf("%s: %s", player.bank.undo.verb(), player.bank.undo.what);
					else
						player.sayf("UNDO: nothing to undo");
				}
				break;
			case T::Strip:
				energy = e.strip;
				break;
			default:
				break;
		}
	}
	/// The Push went to another instrument.
	void onFocusLost() {
		if (!latch && heldDegree >= 0 && handOwns)
			perf.release();
		heldDegree = heldFlavor = -1;
		pressure = 0.f;
		deleteHeld = false;
	}

	// --- the loop that replays -----------------------------------------------------------
	/// The tick of the first chord of a loop, -1 = it holds none.
	static int firstChord(const core::NoteLoop& l) {
		int first = -1;
		for (int i = 0; i < l.count; i++)
			if (l.ev[i].down() && (first < 0 || l.ev[i].t < first))
				first = l.ev[i].t;
		return first;
	}
	/// A pad of the note loop, played back. With GEN on the generative player
	/// plays the loop its own way: the pads the loop presses are not played as well.
	void onLoopEvent(const push::PushEvent& e, const World& w) {
		using T = push::PushEvent::Type;
		if (player.genOn)
			return;
		player.params = w.gen;
		now = w.tick;
		if (e.type == T::PadDown) {
			Out out(this, w);
			// Each pass is led from where the passage was led from.
			if (w.play && w.play->slot >= 0 && w.play->replayPos == firstChord(w.play->loops[w.play->slot]))
				applyAnchor(loopAnchor[w.play->slot]);
			loopDegree = e.col;
			loopFlavor = e.row;
			handOwns = false;
			chordsbank::Bank& bank = player.bank;
			if (bank.record(e.col, e.row, e.value, w.tick, w.running) && bank.recorded == 1)
				progAnchor[bank.recording] = anchorNow();
			player.playing = -1;
			player.sync(w.tick, context(w), out);
			playChord(e.col, e.row, w, padVelocity(e.value), tensionOf(w, 0.f));
		}
		else if (e.type == T::PadUp && e.col == loopDegree && e.row == loopFlavor) {
			loopDegree = loopFlavor = -1;
			if (!latch)
				perf.release();
		}
	}
	/// A mark of the loop: a rest (0), or the pressure that grew the chord.
	void onLoopAux(int pad, int value, const World& w) {
		if (player.genOn)
			return;
		if (value == 0) {
			perf.release();
			loopDegree = loopFlavor = -1;
			return;
		}
		if (!perf.chordOn)
			return;
		now = w.tick;
		playChord(pad % push::kPadCols, pad / push::kPadCols, w, perf.line[0].vel, tensionOf(w, static_cast<float>(value) / 127.f));
	}

	// --- clock ----------------------------------------------------------------------------
	void onTick(int64_t tick, const World& w) {
		player.params = w.gen;
		now = tick;
		Out out(this, w);
		player.onTick(tick, context(w), out);
		perf.arpTick(tick, w.set, [this](int n) { return n <= 0 ? 0 : static_cast<int>(rng.uniform() * static_cast<float>(n)); });
	}
	void select(int p, const World& w) {
		player.params = w.gen;
		now = w.tick;
		Out out(this, w);
		if (p >= 0 && p < chordsbank::kProgressions && player.bank.prog[p].len > 0 && player.playing != p)
			player.genStarted = false;  // chosen by hand: GEN off leaves it playing
		player.select(p, w.tick, context(w), out);
	}
	void stop(const World& w) {
		Out out(this, w);
		player.stop(w.tick, context(w), out);
	}

	// --- the synths next door ----------------------------------------------------------------
	/// Shift + button 7 / 8. A mono synth (or nobody yet): bass, lead, off. A
	/// poly synth takes the chord: on, off (what a mono would get there is kept).
	void cycleSide(int side, int voices) {
		if (side < 0 || side > 1)
			return;
		if (voices > 1)
			sideOn[side] = !sideOn[side];
		else if (!sideOn[side]) {
			sideOn[side] = true;
			sideMono[side] = core::NoteLink::Bass;
		}
		else if (sideMono[side] == core::NoteLink::Bass)
			sideMono[side] = core::NoteLink::Lead;
		else
			sideOn[side] = false;
	}
	/// What the synth on that side plays: core::NoteLink::Role.
	int sideRole(int side, int voices) const { return voices == 1 ? sideMono[side] : static_cast<int>(core::NoteLink::Chords); }
};

/// The row name of a Chords clipped to synths ("CH>JUNO", "JUN+MINI"), 8
/// characters at most. `left`, `right`: their short names, nullptr = none.
inline void rowName(const char* left, const char* right, char* out, size_t size) {
	if (left && right)
		std::snprintf(out, size, "%.3s+%.4s", left, right);
	else if (left || right)
		std::snprintf(out, size, "CH>%.5s", left ? left : right);
	else
		std::snprintf(out, size, "CHORDS");
}
/// What one side does, for the displays: "chords", "bass", "lead", or why not.
inline const char* sideText(bool on, int role, int state, bool refused) {
	if (!on)
		return "off";
	if (refused)
		return "busy";
	if (state == core::NoteLink::Cable)
		return "cable";
	if (state == core::NoteLink::Pads)
		return "pads";
	return core::NoteLink::roleName(role);
}
/// The block of the display that says what Chords is clipped to:
/// "> JUNO-106 chords" for one side ("<" = on its left), "<JUNO ch >MINI ba"
/// for both. Seventeen characters at most.
inline void clipText(const char* leftName, const char* leftTag, const char* leftDoes, const char* rightName, const char* rightTag,
                     const char* rightDoes, char* out, size_t size) {
	if (leftName && rightName)
		std::snprintf(out, size, "<%.4s %.2s >%.4s %.2s", leftTag, leftDoes, rightTag, rightDoes);
	else if (leftName)
		std::snprintf(out, size, "< %.8s %s", leftName, leftDoes);
	else if (rightName)
		std::snprintf(out, size, "> %.8s %s", rightName, rightDoes);
	else if (size)
		out[0] = 0;
}

}  // namespace chordscore
