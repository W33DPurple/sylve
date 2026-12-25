#pragma once
// The clip-on note link: how a driver (Push Chords) plays the synth next to it
// with no cable. Pure C++17, no Rack dependency (tests/test_chordsclip.cpp).
//
// Every Instrument holds one NoteLink (Instrument::noteLink). The driver finds
// its neighbour through Rack's expander pointers at every sample and writes
// the notes it wants there; the synth reads its own link in its own process()
// and hands what it finds to the path its V/OCT and GATE jacks use. Nothing is
// called between the two modules and nothing is kept from one sample to the
// next: Rack may run them on two engine threads in the same frame.
//
// THE RULES (the same for every synth):
//   * a cable in the synth's own GATE jack holds the jack: the link is ignored
//     for as long as the cable is in, and the cable does what it always did;
//   * a polyphonic synth takes the notes as more keys: its own pads add;
//   * a monophonic synth has one voice: a pad of its own that is held wins,
//     and the driver has the voice again when the hand lets go;
//   * the driver stops writing (removed, moved away, its side switched off):
//     two samples later the synth is on its own again, its keys released.
//
// Threading: one writer at a time (the first driver that writes owns the link
// until it stops; a second one is refused), one reader (the synth). The frame
// is published through a sequence counter: the reader takes a whole frame or
// keeps the last one it took. Atomics only, nothing allocated, nothing locked.
#include "Quantum.hpp"
#include <atomic>
#include <cmath>
#include <cstdint>

namespace core {

constexpr int kLinkVoices = 8;

struct NoteFrame {
	int channels = 0;
	float pitch[kLinkVoices] = {};  // volts, 1 V/oct, 0 V = C4
	float gate[kLinkVoices] = {};   // 0 or 10 V
	float vel[kLinkVoices] = {};    // 0..1
	// Expression (the unified charter: the notes passed on keep their
	// velocity, bend, glide and pressure). A driver that leaves them at zero
	// is read exactly as before.
	float press[kLinkVoices] = {};    // 0..1, the pressure of the key
	uint8_t slide[kLinkVoices] = {};  // 1: the new note glides from the one before (legato)
	uint16_t serial[kLinkVoices] = {};  // which note: a new number = a new key; 0 = the driver does not say
	// (lot2012 canopee2) The instrument the driver asks for (CHANT's GEN: 1 sax, 2 trumpet,
	// 3 vibraphone, chant::GenInstr; 0 = none) and the number of its last GEN that asked
	// (a new number = take that sound now, once). A synth that ignores them plays as before.
	uint8_t instr = 0;
	uint16_t instrGen = 0;
	bool any() const {
		for (int i = 0; i < channels && i < kLinkVoices; i++)
			if (gate[i] >= 1.f)
				return true;
		return false;
	}
};

struct NoteLink {
	enum Role : uint8_t { Chords, Bass, Lead };
	/// What the synth does with the link (written by the synth, for the displays).
	enum State : uint8_t {
		Off,     // nobody writes
		Driven,  // the driver plays it
		Cable,   // a cable is in its GATE jack: the cable has it
		Pads,    // mono: a pad of its own is held and wins
	};
	/// A frame older than this many samples is nobody's.
	static constexpr int64_t kStale = 2;

	// --- the driver --------------------------------------------------------------
	/// Every sample the driver wants this synth. `who`: the driver's module id;
	/// `name`: a string literal ("CHORDS"). False: another driver has it.
	bool write(int64_t frame, int64_t who, const NoteFrame& f, int role, const char* name) {
		int64_t o = owner_.load(std::memory_order_relaxed);
		if (o != who) {
			if (o != -1 && (live(frame) || qt::justWritten(frame_, frame)))
				return false;
			if (!owner_.compare_exchange_strong(o, who))
				return false;
		}
		uint32_t s = seq_.load(std::memory_order_relaxed);
		seq_.store(s + 1);
		int n = f.channels < 0 ? 0 : (f.channels > kLinkVoices ? kLinkVoices : f.channels);
		channels_.store(n, std::memory_order_relaxed);
		for (int i = 0; i < n; i++) {
			pitch_[i].store(f.pitch[i], std::memory_order_relaxed);
			gate_[i].store(f.gate[i], std::memory_order_relaxed);
			vel_[i].store(f.vel[i], std::memory_order_relaxed);
			press_[i].store(f.press[i], std::memory_order_relaxed);
			slide_[i].store(f.slide[i], std::memory_order_relaxed);
			serial_[i].store(f.serial[i], std::memory_order_relaxed);
		}
		instr_.store(f.instr, std::memory_order_relaxed);
		instrGen_.store(f.instrGen, std::memory_order_relaxed);
		role_.store(static_cast<uint8_t>(role), std::memory_order_relaxed);
		name_.store(name, std::memory_order_relaxed);
		frame_.store(frame, std::memory_order_relaxed);
		seq_.store(s + 2);
		return true;
	}
	/// The driver lets go at once (its side was switched off).
	void drop(int64_t who) {
		int64_t o = who;
		if (owner_.compare_exchange_strong(o, -1))
			frame_.store(-1000, std::memory_order_relaxed);
	}
	State state() const { return static_cast<State>(state_.load(std::memory_order_relaxed)); }
	/// (2026-11-05) wave 3: twin row. The driver's module id, -1 = nobody
	/// (core/TwinRow.hpp: a synth a Push Chords plays takes no button).
	int64_t ownerId() const { return owner_.load(std::memory_order_relaxed); }

	// --- the synth ---------------------------------------------------------------
	/// Every sample, from the synth's own process(). `cable`: a real cable is in
	/// its GATE jack. `padHeld`: a mono synth has a pad of its own down (a poly
	/// synth passes false: its pads add). True: `out` is to be played exactly as
	/// a cable in the jacks would be. False: `out` is silent (no channel).
	bool take(int64_t frame, bool cable, bool padHeld, NoteFrame& out) {
		bool on = live(frame);
		if (on) {
			for (int tries = 0; tries < 4; tries++) {
				uint32_t s1 = seq_.load();
				if (s1 & 1u)
					continue;
				NoteFrame f;
				f.channels = channels_.load(std::memory_order_relaxed);
				if (f.channels < 0 || f.channels > kLinkVoices)
					f.channels = 0;
				for (int i = 0; i < f.channels; i++) {
					f.pitch[i] = pitch_[i].load(std::memory_order_relaxed);
					f.gate[i] = gate_[i].load(std::memory_order_relaxed);
					f.vel[i] = vel_[i].load(std::memory_order_relaxed);
					f.press[i] = press_[i].load(std::memory_order_relaxed);
					f.slide[i] = slide_[i].load(std::memory_order_relaxed);
					f.serial[i] = serial_[i].load(std::memory_order_relaxed);
				}
				f.instr = instr_.load(std::memory_order_relaxed);
				f.instrGen = instrGen_.load(std::memory_order_relaxed);
				if (seq_.load() == s1) {
					last_ = f;
					break;
				}
			}
		}
		State st = !on ? Off : cable ? Cable : padHeld ? Pads : Driven;
		state_.store(static_cast<uint8_t>(st), std::memory_order_relaxed);
		shown_ = on;
		if (st != Driven) {
			out = NoteFrame();
			return false;
		}
		out = last_;
		return true;
	}
	/// For the synth's status line (its own thread, after take()): who drives it
	/// and with what, nullptr = nobody.
	const char* driver() const { return shown_ ? name_.load(std::memory_order_relaxed) : nullptr; }
	int role() const { return role_.load(std::memory_order_relaxed); }
	static const char* roleName(int role) { return role == Bass ? "bass" : role == Lead ? "lead" : "chords"; }

	bool live(int64_t frame) const {
		int64_t d = frame - frame_.load(std::memory_order_relaxed);
		return d >= -kStale && d <= kStale;
	}

private:
	std::atomic<int64_t> owner_{-1};
	qt::Timed<uint32_t> seq_{0};
	qt::Stamp frame_{-1000};
	qt::Timed<int> channels_{0};
	qt::Timed<float> pitch_[kLinkVoices] = {};
	qt::Timed<float> gate_[kLinkVoices] = {};
	qt::Timed<float> vel_[kLinkVoices] = {};
	qt::Timed<float> press_[kLinkVoices] = {};
	qt::Timed<uint8_t> slide_[kLinkVoices] = {};
	qt::Timed<uint16_t> serial_[kLinkVoices] = {};
	qt::Timed<uint8_t> instr_{0};
	qt::Timed<uint16_t> instrGen_{0};
	qt::Timed<uint8_t> role_{0};
	qt::Timed<const char*> name_{nullptr};
	qt::Timed<uint8_t> state_{0};
	// The synth's own (its thread only).
	NoteFrame last_;
	bool shown_ = false;
};

/// Two drivers on one polyphonic synth (Instrument::melodyLink: Push Chant's
/// melody beside Push Chords' chords): the melody on the first channels (they
/// stay its own whatever the size of the chord), the chords after it in the
/// voices left (`voices`: the synth's, at most kLinkVoices). `out` may be `chords`.
inline void mergeLanes(const NoteFrame& melody, const NoteFrame& chords, int voices, NoteFrame& out) {
	int room = voices < kLinkVoices ? voices : kLinkVoices;
	room = room < 0 ? 0 : room;
	int m = melody.channels < room ? melody.channels : room;
	int keep = chords.channels < room - m ? chords.channels : room - m;
	NoteFrame both = melody;
	for (int i = 0; i < keep; i++) {
		both.pitch[m + i] = chords.pitch[i];
		both.gate[m + i] = chords.gate[i];
		both.vel[m + i] = chords.vel[i];
		both.press[m + i] = chords.press[i];
		both.slide[m + i] = chords.slide[i];
		both.serial[m + i] = chords.serial[i];
	}
	both.channels = m + keep;
	out = both;
}

/// The frames of a link as key presses, for a synth whose jacks cannot add keys
/// to its pads (the Juno-106: a cable in GATE takes the six voices). A channel
/// whose pitch changes under a held gate is a new key.
struct NoteKeys {
	int note[kLinkVoices] = {};
	bool down[kLinkVoices] = {};
	/// `on(note, velocity)`, `off(note)`: semitones from C4.
	template <typename On, typename Off>
	void feed(bool driven, const NoteFrame& f, On&& on, Off&& off) {
		for (int ch = 0; ch < kLinkVoices; ch++) {
			bool g = driven && ch < f.channels && f.gate[ch] >= 1.f;
			int n = g ? static_cast<int>(std::lround(f.pitch[ch] * 12.f)) : 0;
			if (down[ch] && (!g || n != note[ch])) {
				down[ch] = false;
				off(note[ch]);
			}
			if (g && !down[ch]) {
				down[ch] = true;
				note[ch] = n;
				on(n, f.vel[ch]);
			}
		}
	}

	/// The same with the expression kept, for a synth that can bend a key, take
	/// its pressure and glide (the unified charter). Callbacks:
	///   on(ch, note, velocity)   a new key (semitones from C4, velocity 0..1);
	///   off(ch, note)            that key let go;
	///   bend(ch, semitones)      the key's pitch now, as an offset from its note
	///                            (a bend, a vibrato, a glide in progress);
	///   press(ch, amount)        its pressure, 0..1, when it changes.
	/// A driver that numbers its notes (NoteFrame::serial): a new key only for a
	/// new number (or a gate that rises), everything else under a held gate is a
	/// bend; a new number with `slide` keeps the key and glides to it. A driver
	/// that does not (serial 0): the keys of feed() (a semitone crossed = a new
	/// key), plus the bend of the rest and the pressure.
	template <typename On, typename Off, typename Bend, typename Press>
	void feedExpressive(bool driven, const NoteFrame& f, On&& on, Off&& off, Bend&& bend, Press&& press) {
		for (int ch = 0; ch < kLinkVoices; ch++) {
			bool g = driven && ch < f.channels && f.gate[ch] >= 1.f;
			float semis = g ? f.pitch[ch] * 12.f : 0.f;
			int n = g ? static_cast<int>(std::lround(semis)) : 0;
			uint16_t id = g ? f.serial[ch] : 0;
			bool numbered = id != 0;
			bool newKey = numbered ? id != serial_[ch] : n != note[ch];
			if (down[ch] && (!g || (newKey && !(numbered && f.slide[ch])))) {
				down[ch] = false;
				off(ch, note[ch]);
			}
			if (g && !down[ch]) {
				down[ch] = true;
				note[ch] = n;
				serial_[ch] = id;
				pressed_[ch] = -1.f;
				on(ch, n, f.vel[ch]);
			}
			if (g && down[ch]) {
				serial_[ch] = id;
				bend(ch, semis - static_cast<float>(note[ch]));
				if (f.press[ch] != pressed_[ch]) {
					pressed_[ch] = f.press[ch];
					press(ch, f.press[ch]);
				}
			}
		}
	}

private:
	uint16_t serial_[kLinkVoices] = {};
	float pressed_[kLinkVoices] = {};
};

}  // namespace core
