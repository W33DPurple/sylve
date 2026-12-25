// The key assigner and the arpeggiator of the Korg Mono/Poly: on the machine a
// uPD8049 (KLM-356) that scans the keyboard and hands four voltages and four
// gates to the VCOs. Its program is not documented and was not looked for:
// what follows is written from the description of each mode in the owner's
// manual, and says so where the manual is silent. Free of <rack.hpp>.
//
//   [OM] Korg, "Mono/Poly owner's manual" (ref/docs/MonoPoly_Owners_Manual.pdf):
//       KEY ASSIGN MODE p.16-22 (charts of UNISON/SHARE p.21 and POLY p.22),
//       AUTO DAMP p.15, ARPEGGIATOR p.23-26.
//
// A "key" here is a channel of the GATE input with its V/OCT voltage. A key
// is followed while it is held: its pitch may move under the gate.
#pragma once
#include "Voice.hpp"

namespace monopoly {

static constexpr int kMaxKeys = 16;

enum KeyMode { MODE_CHORD, MODE_UNISON, MODE_SHARE, MODE_POLY };
enum ArpSwitch { ARP_OFF, ARP_ON, ARP_LATCH };
enum ArpMode { ARP_UPDOWN, ARP_DOWN, ARP_UP };
enum ArpRange { ARP_1OCT, ARP_2OCT, ARP_FULL };

// FULL: "the notes held, plus the same notes in all higher octaves" inside
// the 56 notes of "the 44 keys plus one octave" [OM p.24]. The top key, C5 on
// the machine, is 2 V here: nothing is repeated above 3 V.
static constexpr float kArpTop = 3.f;
// What part of a step the note is held by the internal clock. Not documented:
// half of it (est.).
static constexpr float kArpGate = 0.5f;

/** A key that is down, or kept by HOLD or by the latch of the arpeggiator. */
struct Key {
	bool used = false;
	int chan = -1;       // the channel holding it; -1 once it is let go
	float pitch = 0.f;   // V/oct
	uint32_t stamp = 0;  // order of arrival
};

/** What one VCO plays. */
struct Slot {
	int key = -1;        // index of its key, or -1: `pitch` alone
	float pitch = 0.f;   // the pitch it keeps once the key is gone
	float offset = 0.f;  // chord memory, octave of the arpeggio
	bool on = false;     // its gate
};

struct AssignControl {
	int mode = MODE_UNISON;
	bool hold = false;
	bool autoDamp = true;
	bool multiple = true;
	int arp = ARP_OFF;
	int arpMode = ARP_UP;
	int arpRange = ARP_1OCT;
};

struct AssignEvents {
	bool gate = false;             // the envelopes are held
	bool trigger = false;          // a new attack, this sample
	bool restart[kVcos] = {};      // these VCOs took a new note, this sample
	bool restartClock = false;     // "ARPEGGIO RESET": MG2 starts again
};

struct Assigner {
	Key key[kMaxKeys];
	Slot slot[kVcos];
	bool chanDown[kMaxKeys] = {};
	uint32_t stamp = 0;
	int pointer = 0;  // the next VCO, in POLY

	// CHORD MEMORY: which VCOs play, and how far above the key. Nothing is
	// memorised at power-on: the four at the key itself (est.).
	bool chordOn[kVcos] = {true, true, true, true};
	float chordOffset[kVcos] = {};
	// The chord as it is held in POLY or UNISON/SHARE: see watchChord().
	bool heldChord = false, heldOn[kVcos] = {};
	float heldOffset[kVcos] = {};

	// Arpeggiator.
	bool arpPlaying = false, arpGate = false, extHigh = false;
	int arpIndex = -1, arpDir = 1, arpSlot = -1;

	bool gate = false;
	int lastMode = -1, lastArp = -1;
	bool lastHold = false;

	void reset() {
		for (Key& k : key)
			k = Key();
		for (Slot& s : slot)
			s = Slot();
		for (bool& c : chanDown)
			c = false;
		stamp = 0;
		pointer = 0;
		arpPlaying = arpGate = extHigh = false;
		arpIndex = -1;
		arpDir = 1;
		arpSlot = -1;
		gate = false;
		lastMode = lastArp = -1;
		lastHold = false;
		heldChord = false;
	}

	void clearChord() {
		for (int i = 0; i < kVcos; i++) {
			chordOn[i] = true;
			chordOffset[i] = 0.f;
		}
	}

	// --- The pool of keys -----------------------------------------------------

	int count() const {
		int n = 0;
		for (const Key& k : key)
			n += k.used ? 1 : 0;
		return n;
	}
	int countHeld() const {
		int n = 0;
		for (const Key& k : key)
			n += (k.used && k.chan >= 0) ? 1 : 0;
		return n;
	}
	int find(int chan) const {
		for (int i = 0; i < kMaxKeys; i++)
			if (key[i].used && key[i].chan == chan)
				return i;
		return -1;
	}
	/** The most recent key (`newest`) or the oldest one, -1 if none. */
	int pick(bool newest) const {
		int best = -1;
		for (int i = 0; i < kMaxKeys; i++) {
			if (!key[i].used)
				continue;
			if (best < 0 || (newest ? key[i].stamp > key[best].stamp : key[i].stamp < key[best].stamp))
				best = i;
		}
		return best;
	}
	/** The keys in order of arrival. */
	int ordered(int* list) const {
		int n = 0;
		for (int i = 0; i < kMaxKeys; i++)
			if (key[i].used)
				list[n++] = i;
		std::sort(list, list + n, [&](int a, int b) { return key[a].stamp < key[b].stamp; });
		return n;
	}
	/** Forget a key: the VCOs that played it keep its pitch. */
	void drop(int k) {
		if (k < 0 || !key[k].used)
			return;
		for (Slot& s : slot) {
			if (s.key == k) {
				s.pitch = key[k].pitch;
				s.key = -1;
			}
		}
		key[k].used = false;
	}
	bool played(int k) const {
		for (const Slot& s : slot)
			if (s.key == k)
				return true;
		return false;
	}
	int add(int chan, float pitch) {
		int k = -1;
		for (int i = 0; i < kMaxKeys && k < 0; i++)
			if (!key[i].used)
				k = i;
		if (k < 0) {
			// Full: the oldest key that nobody holds any more, or the oldest.
			for (int i = 0; i < kMaxKeys; i++)
				if (key[i].chan < 0 && (k < 0 || key[i].stamp < key[k].stamp))
					k = i;
			if (k < 0)
				k = pick(false);
			drop(k);
		}
		key[k].used = true;
		key[k].chan = chan;
		key[k].pitch = pitch;
		key[k].stamp = ++stamp;
		return k;
	}

	float pitchOf(int vco) const {
		const Slot& s = slot[vco];
		return (s.key >= 0 ? key[s.key].pitch : s.pitch) + s.offset;
	}
	/** "The Mono/Poly's VCF always tracks the highest note played" [OM p.11]. */
	float highest() const {
		float top = -100.f;
		for (int i = 0; i < kVcos; i++)
			if (slot[i].on)
				top = std::max(top, pitchOf(i));
		return top;
	}

	// --- A note goes to the VCOs ----------------------------------------------

	void give(int vco, int k, float offset, AssignEvents* ev) {
		Slot& s = slot[vco];
		s.key = k;
		s.pitch = key[k].pitch;
		s.offset = offset;
		s.on = true;
		if (ev)
			ev->restart[vco] = true;
	}

	/** UNISON/SHARE, the chart of [OM p.21]: one key, the four VCOs; two keys,
	VCO 1 and 2 on the new one, 3 and 4 on the first; three keys, VCO 1, 2, 3 on
	the third, second and first, VCO 4 silent; a fourth key brings VCO 4 back;
	beyond four, "VCO 1 will always sound the latest note". */
	void share(int k, AssignEvents* ev) {
		int list[kMaxKeys];
		int n = ordered(list);
		if (n <= 1) {
			for (int i = 0; i < kVcos; i++)
				give(i, k, 0.f, ev);
		}
		else if (n == 2) {
			give(0, list[1], 0.f, ev);
			give(1, list[1], 0.f, ev);
			give(2, list[0], 0.f, NULL);
			give(3, list[0], 0.f, NULL);
		}
		else if (n == 3) {
			give(0, list[2], 0.f, ev);
			give(1, list[1], 0.f, NULL);
			give(2, list[0], 0.f, NULL);
			slot[3].on = false;
		}
		else if (n == 4) {
			give(0, list[2], 0.f, NULL);
			give(1, list[1], 0.f, NULL);
			give(2, list[0], 0.f, NULL);
			give(3, list[3], 0.f, ev);
		}
		else
			give(0, k, 0.f, ev);
	}

	/** A key goes down, the arpeggiator off. `first`: no other key was down. */
	void noteOn(const AssignControl& c, int k, bool first, AssignEvents* ev) {
		switch (c.mode) {
			case MODE_POLY: {
				// "Reset" assignment [OM p.16]: the first key always goes to
				// VCO 1, the next ones to the following VCOs; beyond four "the
				// oldest notes sounding are reassigned to the latest notes
				// played, in rotating order". A VCO whose key was let go is
				// taken before one that is still held (est.).
				if (first) {
					pointer = 0;
					for (Slot& s : slot)
						s.on = false;
				}
				int vco = pointer;
				for (int i = 0; i < kVcos; i++) {
					int v = (pointer + i) % kVcos;
					if (slot[v].key < 0) {
						vco = v;
						break;
					}
				}
				int old = slot[vco].key;
				give(vco, k, 0.f, ev);
				// A key kept by HOLD that no VCO plays any more is gone.
				if (old >= 0 && key[old].chan < 0 && !played(old))
					drop(old);
				pointer = (vco + 1) % kVcos;
				break;
			}
			case MODE_SHARE:
				share(k, ev);
				break;
			case MODE_CHORD:
				// "The lowest note of the chord will always be the same as the
				// last key" [OM p.18].
				for (int i = 0; i < kVcos; i++) {
					if (chordOn[i])
						give(i, k, chordOffset[i], ev);
					else
						slot[i].on = false;
				}
				break;
			default:
				for (int i = 0; i < kVcos; i++)
					give(i, k, 0.f, ev);
				break;
		}
	}

	/** Keys are let go, the arpeggiator off: `list` holds them. */
	void notesOff(const AssignControl& c, const int* list, int n) {
		int left = count() - n;
		bool mono = c.mode == MODE_UNISON || c.mode == MODE_CHORD;
		for (int i = 0; i < n; i++) {
			int k = list[i];
			bool sounding = played(k);
			// The VCOs keep the pitch; AUTO DAMP shuts them if other keys
			// remain, "leaving only the depressed key(s) sounding" [OM p.15].
			// When the last key goes they stay open, for the release (est.:
			// the manual only describes partial releases).
			for (Slot& s : slot)
				if (s.key == k && left > 0 && !mono && c.autoDamp)
					s.on = false;
			drop(k);
			if (mono && sounding && left > 0) {
				// Last-note priority, "return to previous note" [OM p.18]:
				// the pitch goes back to the latest key still down, without a
				// new attack (est.).
				int back = -1;
				for (int j = 0; j < kMaxKeys; j++) {
					bool leaving = false;
					for (int m = i + 1; m < n; m++)
						leaving = leaving || list[m] == j;
					if (key[j].used && !leaving && (back < 0 || key[j].stamp > key[back].stamp))
						back = j;
				}
				if (back >= 0) {
					for (Slot& s : slot) {
						s.key = back;
						s.pitch = key[back].pitch;
					}
				}
			}
		}
	}

	/** Hands the keys that are down to the VCOs again, silently. */
	void reassign(const AssignControl& c) {
		for (int i = 0; i < kVcos; i++) {
			Slot& s = slot[i];
			s.pitch = pitchOf(i) - s.offset;
			s.key = -1;
			s.on = false;
		}
		int list[kMaxKeys];
		int n = ordered(list);
		// Each key in the order it came, as if the later ones were not there yet.
		uint32_t stamps[kMaxKeys];
		for (int i = 0; i < n; i++) {
			stamps[i] = key[list[i]].stamp;
			key[list[i]].used = false;
		}
		for (int i = 0; i < n; i++) {
			key[list[i]].used = true;
			key[list[i]].stamp = stamps[i];
			noteOn(c, list[i], i == 0, NULL);
		}
	}

	// --- CHORD MEMORY -----------------------------------------------------------

	/** Pressing CHORD MEMORY with a chord held in POLY or UNISON/SHARE
	memorises it [OM p.18]: each VCO keeps the distance of its key above the
	lowest one, and a VCO without a key is silent in this mode. A memorised
	chord "will be erased if CHORD MEMORY is depressed while in the POLY (or
	UNISON/SHARE) mode and keys are held down", and not otherwise.

	Here the gesture is to turn KEY ASSIGN to CHORD MEMORY while the chord is
	held. An encoder goes through the other modes on its way there: so what
	is memorised is the chord as it stood when its last key went down in POLY
	or UNISON/SHARE, as long as the keys have not all been let go since. */
	void watchChord(const AssignControl& c) {
		if (c.mode != MODE_POLY && c.mode != MODE_SHARE)
			return;
		float low = 100.f;
		for (int i = 0; i < kVcos; i++)
			if (slot[i].on && slot[i].key >= 0)
				low = std::min(low, key[slot[i].key].pitch);
		if (low > 50.f)
			return;
		for (int i = 0; i < kVcos; i++) {
			heldOn[i] = slot[i].on && slot[i].key >= 0;
			heldOffset[i] = heldOn[i] ? key[slot[i].key].pitch - low : 0.f;
		}
		heldChord = true;
	}
	void memorise() {
		if (!heldChord)
			return;
		for (int i = 0; i < kVcos; i++) {
			chordOn[i] = heldOn[i];
			chordOffset[i] = heldOffset[i];
		}
	}

	// --- Arpeggiator ------------------------------------------------------------

	/** One step: the next note of the pattern goes to the VCOs. */
	void arpStep(const AssignControl& c, AssignEvents& ev) {
		// The pattern: the keys, and their octaves above for 2 OCT and FULL.
		struct Note {
			int key;
			float octave, pitch;
		};
		Note notes[kMaxKeys * 5];
		int n = 0;
		for (int k = 0; k < kMaxKeys; k++) {
			if (!key[k].used)
				continue;
			int octaves = c.arpRange == ARP_1OCT ? 1 : (c.arpRange == ARP_2OCT ? 2 : 5);
			for (int o = 0; o < octaves; o++) {
				float pitch = key[k].pitch + o;
				if (o > 0 && c.arpRange == ARP_FULL && pitch > kArpTop + 1e-3f)
					break;
				notes[n++] = {k, (float) o, pitch};
			}
		}
		if (n == 0) {
			arpPlaying = false;
			return;
		}
		std::sort(notes, notes + n, [](const Note& a, const Note& b) { return a.pitch < b.pitch; });

		if (c.arpMode == ARP_UP)
			arpIndex = arpIndex + 1 >= n ? 0 : arpIndex + 1;
		else if (c.arpMode == ARP_DOWN)
			arpIndex = (arpIndex <= 0 || arpIndex > n) ? n - 1 : arpIndex - 1;
		else if (n == 1)
			arpIndex = 0;
		else {
			// Up, then down, the two ends played once (est.).
			arpIndex += arpDir;
			if (arpIndex >= n) {
				arpIndex = n - 2;
				arpDir = -1;
			}
			else if (arpIndex < 0) {
				arpIndex = 1;
				arpDir = 1;
			}
		}
		const Note& note = notes[std::max(0, std::min(arpIndex, n - 1))];

		switch (c.mode) {
			case MODE_POLY:
				// "The VCOs are played sequentially, one after another, using
				// a continuous assign system" [OM p.26]: the VCO changes at
				// each step and never starts again from VCO 1.
				if (arpSlot >= 0 && c.autoDamp)
					slot[arpSlot].on = false;
				arpSlot = pointer;
				give(pointer, note.key, note.octave, &ev);
				pointer = (pointer + 1) % kVcos;
				break;
			case MODE_CHORD:
				for (int i = 0; i < kVcos; i++) {
					if (chordOn[i])
						give(i, note.key, note.octave + chordOffset[i], &ev);
					else
						slot[i].on = false;
				}
				break;
			default:
				// UNISON and UNISON/SHARE: "all four VCOs play the arpeggiation
				// pattern together" [OM p.26].
				for (int i = 0; i < kVcos; i++)
					give(i, note.key, note.octave, &ev);
				break;
		}
		arpGate = true;
		ev.trigger = true;
	}

	void arpStart(const AssignControl& c, AssignEvents& ev) {
		// "MG-2 is designed to reset every time a new arpeggiator pattern is
		// played on the keyboard (i.e. the first key depression)" [OM p.25].
		arpPlaying = true;
		arpIndex = -1;
		arpDir = 1;
		ev.restartClock = true;
		arpStep(c, ev);
	}

	// --- One sample -----------------------------------------------------------

	/** `clockTick`: MG2 starts a cycle; `clockPhase`: where it is in it.
	`extOn`: a cable in ARPEGGIO TRIG IN, which then replaces MG2 ("the use of
	the jack disconnects the Arpeggiator from MG-2", and the reset no longer
	happens [OM p.26]); `ext`: its state. */
	void process(const AssignControl& c, int channels, const float* pitch, const bool* gates,
		bool clockTick, float clockPhase, bool extOn, bool ext, AssignEvents& ev) {
		ev = AssignEvents();
		channels = std::max(0, std::min(channels, kMaxKeys));
		bool arp = c.arp != ARP_OFF;

		// The switches.
		if (c.arp != lastArp) {
			if (lastArp >= 0) {
				// HOLD does not go with the arpeggiator, and "the latched note
				// pattern is erased when Latch mode is turned off" [OM p.24]:
				// only the keys that are down go across.
				if (!(lastArp == ARP_ON && c.arp == ARP_LATCH))
					for (int k = 0; k < kMaxKeys; k++)
						if (key[k].used && key[k].chan < 0)
							drop(k);
				arpSlot = -1;
				if (arp) {
					if (!arpPlaying && count() > 0)
						arpStart(c, ev);
				}
				else {
					arpPlaying = arpGate = false;
					reassign(c);
				}
			}
			lastArp = c.arp;
		}
		if (c.mode != lastMode) {
			if (lastMode >= 0) {
				if (c.mode == MODE_CHORD)
					memorise();
				if (!arp)
					reassign(c);
			}
			lastMode = c.mode;
		}
		if (c.hold != lastHold) {
			if (!c.hold && !arp) {
				// HOLD off: what it kept is let go.
				int list[kMaxKeys], n = 0;
				for (int k = 0; k < kMaxKeys; k++)
					if (key[k].used && key[k].chan < 0)
						list[n++] = k;
				if (n > 0)
					notesOff(c, list, n);
			}
			lastHold = c.hold;
		}

		// Keys let go, then keys pressed.
		int released[kMaxKeys], nReleased = 0;
		for (int ch = 0; ch < kMaxKeys; ch++) {
			bool down = ch < channels && gates[ch];
			int k = find(ch);
			if (down && k >= 0)
				key[k].pitch = pitch[ch];
			if (!down && chanDown[ch]) {
				chanDown[ch] = false;
				if (k < 0)
					continue;
				if (arp) {
					if (c.arp == ARP_LATCH)
						key[k].chan = -1;
					else
						drop(k);
				}
				else if (c.hold)
					key[k].chan = -1;
				else
					released[nReleased++] = k;
			}
		}
		if (nReleased > 0)
			notesOff(c, released, nReleased);
		// Keys that go down in the same sample are one chord: the arpeggio
		// starts once they are all in.
		bool first = countHeld() == 0, start = false;
		for (int ch = 0; ch < channels; ch++) {
			if (!gates[ch] || chanDown[ch])
				continue;
			chanDown[ch] = true;
			if (arp) {
				// Latch: a key played after all were let go starts a new
				// pattern; a key added while one is held joins it [OM p.24].
				if (first && !start && c.arp == ARP_LATCH)
					for (int k = 0; k < kMaxKeys; k++)
						drop(k);
				add(ch, pitch[ch]);
				start = start || first || !arpPlaying;
			}
			else {
				bool alone = count() == 0;
				int k = add(ch, pitch[ch]);
				noteOn(c, k, alone, &ev);
				watchChord(c);
				// SINGLE: "a new attack is produced only when all keys are
				// released and a new key or keys depressed"; MULTIPLE: "every
				// time a new key is depressed" [OM p.14].
				if (alone || c.multiple)
					ev.trigger = true;
			}
		}
		if (start)
			arpStart(c, ev);

		// The clock of the arpeggio.
		if (arp) {
			if (count() == 0)
				arpPlaying = arpGate = false;
			bool rising = extOn && ext && !extHigh;
			extHigh = ext;
			if (arpPlaying && !ev.restartClock) {
				if (extOn ? rising : clockTick)
					arpStep(c, ev);
				if (extOn ? !ext : clockPhase >= kArpGate)
					arpGate = false;
			}
			gate = arpPlaying && arpGate;
		}
		else {
			extHigh = ext;
			gate = count() > 0;
		}
		if (count() == 0)
			heldChord = false;
		ev.gate = gate;
	}
};

}  // namespace monopoly
