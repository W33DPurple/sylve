// The key assigner of the Polysix: which of the six voices plays which key.
// On the instrument this is the 8049 of the KLM-366 board (IC6, mask "217"),
// which scans the keyboard and the KEY ASSIGN MODE and ARPEGGIATOR switches,
// and gives each voice a pitch and a gate. Its program is not reproduced
// instruction by instruction: what it does is taken from the owner's manual
// ([OM], "Key assign mode" and "Arpeggiator") and from the service manual
// ([SM p.1] specifications, [SM p.6] for what is done in hardware).
//
//   POLY      a new key takes the next free voice, turning round the six
//             ([OM]: the voices are assigned in rotation, so that releases
//             ring on); with six keys down the oldest voice gives way.
//   UNISON    the six voices play the last key struck. The UNISON line of the
//             processor also reaches the pitch circuits (IC26-IC28 and the
//             200k resistors R36-R48, [SM p.6]): each voice is pulled a few
//             cents away from the others. The amounts are not worked out from
//             the drawing (est.).
//   CHORD MEMORY  pressed while keys are down (or held by HOLD), it stores
//             their intervals, up to six notes; from then on one key plays the
//             whole chord, its lowest note on the key. Voices left over stay
//             silent ([OM]: a three-note chord uses three oscillators). Pressed
//             with no key down, it brings the stored chord back. The rear
//             CHORD MEMORY jack does what the button does.
//   HOLD      the keys struck go on sounding after they are let go, until
//             HOLD is switched off. It adds to the three modes above ([OM]
//             uses it to enter a chord one note at a time before pressing
//             CHORD MEMORY).
//
// The arpeggiator plays the keys held, one per step, in order of pitch:
//   RANGE     1 OCT: the keys themselves; 2 OCT: then the same an octave up;
//             FULL: then every octave up to the top of the keyboard.
//   MODE      UP, DOWN, UP/DOWN (the two ends are not played twice, est.).
//   LATCH     the keys stay in the pattern when they are let go. Keys struck
//             while another is still down are added; a key struck after all
//             were let go starts a new pattern.
//   SPEED     0.4 to 40 Hz [SM p.1]; the law in between is exponential
//             (est.). The note lasts half a step (est.).
//   ARPEGGIO TRIG IN  a plug in the rear jack disconnects the internal clock:
//             each pulse plays one step [OM].
// Each step goes through the key assign mode: one voice after the other in
// POLY, the six together in UNISON, the whole chord in CHORD MEMORY.
//
// What Rack adds: the six channels of the GATE and V/OCT cables are six more
// keys (61 to 66), whose pitch may move while they are down. They go through
// the same modes and the same arpeggiator as the keyboard.
#pragma once
#include "Voice.hpp"

namespace p6 {

static constexpr int kKeys = 61;
static constexpr int kCvKeys = kVoices;
static constexpr int kKeyIds = kKeys + kCvKeys;
static constexpr int kLowestNote = 36;      // the lowest C: C2 at 8', -2 V
static constexpr float kKeyboardTop = 3.f;  // volts: the highest C
static constexpr float kArpMinHz = 0.4f, kArpMaxHz = 40.f;
static constexpr float kArpGate = 0.5f;
// Unison spread, in cents (est.).
static constexpr float kUnisonCents[kVoices] = {-7.f, 4.f, -2.f, 8.f, -5.f, 2.f};

enum AssignMode { POLY, UNISON, CHORD };
enum ArpMode { ARP_UP, ARP_DOWN, ARP_UPDOWN };
enum ArpRange { RANGE_1OCT, RANGE_2OCT, RANGE_FULL };

/** Steps per second for the SPEED knob, 0..1. */
inline float arpRate(float knob) {
	return kArpMinHz * std::pow(kArpMaxHz / kArpMinHz, clampf(knob, 0.f, 1.f));
}

struct Assigner {
	// --- What the voices are told ---
	bool gate[kVoices] = {};
	bool trigger[kVoices] = {};    // restart the envelope; cleared by the engine
	float pitch[kVoices] = {};     // volts
	float spread[kVoices] = {};    // octaves, the unison detune
	int owner[kVoices];            // the key a voice plays, -1 none, -2 the arpeggiator
	uint64_t onTime[kVoices] = {};

	// --- The keys ---
	bool down[kKeyIds] = {};
	bool kept[kKeyIds] = {};       // let go, but held by HOLD or LATCH
	float keyPitch[kKeyIds] = {};
	uint64_t pressed[kKeyIds] = {};
	int downCount = 0;
	uint64_t clock = 1;

	// --- The switches ---
	AssignMode mode = POLY;
	bool hold = false;
	bool arp = false;
	bool latch = false;
	int range = RANGE_1OCT;
	int arpMode = ARP_UP;

	// --- Chord memory ---
	float chord[kVoices] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};  // volts above the key
	int chordSize = 1;

	int current = -1;              // the key the six voices play, UNISON and CHORD
	int next = 0;                  // where the rotation of POLY stands

	// --- Arpeggiator ---
	bool running = false;
	int step = -1;
	float phase = 0.f;             // internal clock, in steps
	bool stepGate = false;
	float sinceStep = 0.f, sinceEdge = 0.f, interval = 0.25f;
	bool extWas = false, resetWas = false;
	int arpVoice = -1;
	bool tempo = false;            // the LED next to SPEED

	Assigner() {
		reset();
	}

	void reset() {
		for (int v = 0; v < kVoices; v++) {
			gate[v] = trigger[v] = false;
			pitch[v] = spread[v] = 0.f;
			owner[v] = -1;
			onTime[v] = 0;
		}
		for (int i = 0; i < kKeyIds; i++)
			down[i] = kept[i] = false;
		downCount = 0;
		current = -1;
		next = 0;
		running = false;
		step = -1;
		phase = 0.f;
		stepGate = false;
		sinceStep = sinceEdge = 0.f;
		arpVoice = -1;
		tempo = false;
	}

	bool member(int id) const {
		return down[id] || kept[id];
	}

	bool anyMember() const {
		for (int i = 0; i < kKeyIds; i++)
			if (member(i))
				return true;
		return false;
	}

	int gatedVoices() const {
		int n = 0;
		for (int v = 0; v < kVoices; v++)
			n += gate[v];
		return n;
	}

	// --- Voices -------------------------------------------------------------

	void gatesOff() {
		for (int v = 0; v < kVoices; v++)
			gate[v] = false;
		stepGate = false;
	}

	/** The next voice of the rotation that is free; the oldest one if none is. */
	int allocate() {
		for (int i = 0; i < kVoices; i++) {
			int v = (next + i) % kVoices;
			if (!gate[v]) {
				next = (v + 1) % kVoices;
				return v;
			}
		}
		int v = 0;
		for (int i = 1; i < kVoices; i++)
			if (onTime[i] < onTime[v])
				v = i;
		next = (v + 1) % kVoices;
		return v;
	}

	void start(int v, int key, float volts, float detune) {
		owner[v] = key;
		pitch[v] = volts;
		spread[v] = detune;
		gate[v] = true;
		trigger[v] = true;
		onTime[v] = clock++;
	}

	/** One note of POLY. A key struck again keeps its voice. */
	int startPoly(int key, float volts) {
		int v = -1;
		if (key >= 0) {
			for (int i = 0; i < kVoices; i++)
				if (owner[i] == key)
					v = i;
		}
		if (v < 0)
			v = allocate();
		start(v, key, volts, 0.f);
		return v;
	}

	/** The six voices on one key: UNISON, or the chord of CHORD MEMORY. */
	void setMono(int key, float volts, bool strike) {
		for (int v = 0; v < kVoices; v++) {
			bool sounds = mode == UNISON || v < chordSize;
			float p = volts + (mode == CHORD ? chord[v] : 0.f);
			float detune = mode == UNISON ? kUnisonCents[v] * (1.f / 1200.f) : 0.f;
			if (sounds && strike) {
				start(v, key, p, detune);
			}
			else {
				owner[v] = key;
				pitch[v] = p;
				spread[v] = detune;
				if (!sounds)
					gate[v] = false;
			}
		}
	}

	void strike(int id) {
		if (mode == POLY) {
			startPoly(id, keyPitch[id]);
		}
		else {
			current = id;
			setMono(id, keyPitch[id], true);
		}
	}

	/** The key struck last among those that still count, -1 if none. */
	int latest() const {
		int best = -1;
		for (int i = 0; i < kKeyIds; i++)
			if (member(i) && (best < 0 || pressed[i] > pressed[best]))
				best = i;
		return best;
	}

	/** After keys have left: silence the voices that have lost theirs. */
	void settle() {
		if (arp) {
			if (!anyMember())
				stopArp();
			return;
		}
		if (mode == POLY) {
			for (int v = 0; v < kVoices; v++)
				if (gate[v] && !(owner[v] >= 0 && member(owner[v])))
					gate[v] = false;
			return;
		}
		if (current >= 0 && member(current))
			return;
		int back = latest();
		if (back >= 0) {
			// Another key is still down: the voices go to it without a new attack.
			current = back;
			setMono(back, keyPitch[back], false);
		}
		else {
			for (int v = 0; v < kVoices; v++)
				gate[v] = false;
		}
	}

	/** Play again the keys that count, after a change of mode. */
	void restrike() {
		for (int v = 0; v < kVoices; v++) {
			gate[v] = false;
			owner[v] = -1;
		}
		current = -1;
		if (arp)
			return;
		if (mode != POLY) {
			int id = latest();
			if (id >= 0)
				strike(id);
			return;
		}
		// In the order they were struck; the rotation keeps the last six.
		uint64_t after = 0;
		for (;;) {
			int best = -1;
			for (int i = 0; i < kKeyIds; i++)
				if (member(i) && pressed[i] > after && (best < 0 || pressed[i] < pressed[best]))
					best = i;
			if (best < 0)
				break;
			after = pressed[best];
			strike(best);
		}
	}

	// --- Keys ---------------------------------------------------------------

	void keyDown(int id, float volts) {
		if (id < 0 || id >= kKeyIds || down[id])
			return;
		bool first = downCount == 0;
		if (arp && latch && first && !hold) {
			// A key struck after all were let go starts a new pattern.
			for (int i = 0; i < kKeyIds; i++)
				kept[i] = false;
		}
		bool empty = !anyMember();
		down[id] = true;
		kept[id] = false;
		downCount++;
		keyPitch[id] = volts;
		pressed[id] = clock++;
		if (arp) {
			if (empty)
				startArp();
			return;
		}
		strike(id);
	}

	void keyUp(int id) {
		if (id < 0 || id >= kKeyIds || !down[id])
			return;
		down[id] = false;
		downCount--;
		if (hold || (arp && latch))
			kept[id] = true;
		else
			settle();
	}

	/** The pitch of a key that is down has moved (the V/OCT cable). */
	void setPitch(int id, float volts) {
		if (id < 0 || id >= kKeyIds || keyPitch[id] == volts)
			return;
		keyPitch[id] = volts;
		if (arp || !member(id))
			return;
		if (mode == POLY) {
			for (int v = 0; v < kVoices; v++)
				if (owner[v] == id)
					pitch[v] = volts;
		}
		else if (current == id) {
			setMono(id, volts, false);
		}
	}

	void releaseAll() {
		for (int i = 0; i < kKeyIds; i++)
			down[i] = kept[i] = false;
		downCount = 0;
		gatesOff();
		running = false;
		tempo = false;
	}

	// --- Switches -----------------------------------------------------------

	void dropKept() {
		for (int i = 0; i < kKeyIds; i++)
			kept[i] = false;
	}

	void setMode(AssignMode m) {
		if (m == mode)
			return;
		mode = m;
		restrike();
	}

	void setHold(bool on) {
		if (on == hold)
			return;
		hold = on;
		if (!on && !(arp && latch)) {
			dropKept();
			settle();
		}
	}

	void setLatch(bool on) {
		if (on == latch)
			return;
		latch = on;
		if (!on && arp && !hold) {
			dropKept();
			settle();
		}
	}

	void setArp(bool on) {
		if (on == arp)
			return;
		arp = on;
		stopArp();
		if (!hold)
			dropKept();
		if (on) {
			for (int v = 0; v < kVoices; v++)
				gate[v] = false;
			if (anyMember())
				startArp();
		}
		else {
			restrike();
		}
	}

	/** The CHORD MEMORY button, or the pedal on the rear jack. */
	void chordButton() {
		int ids[kVoices];
		int n = 0;
		// The six lowest keys that count, in order of pitch.
		for (;;) {
			int best = -1;
			for (int i = 0; i < kKeyIds; i++) {
				if (!member(i))
					continue;
				bool taken = false;
				for (int k = 0; k < n; k++)
					taken = taken || ids[k] == i;
				if (!taken && (best < 0 || keyPitch[i] < keyPitch[best]))
					best = i;
			}
			if (best < 0 || n >= kVoices)
				break;
			ids[n++] = best;
		}
		if (n == 0) {
			// No key: the chord in memory comes back.
			setMode(CHORD);
			return;
		}
		chordSize = n;
		for (int v = 0; v < kVoices; v++)
			chord[v] = v < n ? clampf(keyPitch[ids[v]] - keyPitch[ids[0]], 0.f, 10.f) : 0.f;
		// Only the lowest key remains: it now plays the whole chord, so what
		// is heard does not change.
		for (int i = 0; i < kKeyIds; i++)
			if (i != ids[0])
				kept[i] = false;
		mode = CHORD;
		for (int v = 0; v < kVoices; v++) {
			gate[v] = false;
			owner[v] = -1;
		}
		pressed[ids[0]] = clock++;
		if (arp) {
			startArp();
		}
		else {
			current = ids[0];
			setMono(current, keyPitch[current], true);
		}
	}

	// --- Arpeggiator --------------------------------------------------------

	void startArp() {
		running = true;
		step = -1;
		phase = 1.f;  // the first step at once
	}

	void stopArp() {
		if (running || stepGate) {
			for (int v = 0; v < kVoices; v++)
				gate[v] = false;
		}
		running = false;
		stepGate = false;
		tempo = false;
		arpVoice = -1;
	}

	/** The notes of the pattern, in volts, lowest first. Returns their number. */
	int pattern(float* notes, int capacity) const {
		float base[kKeyIds];
		int n = 0;
		for (int i = 0; i < kKeyIds; i++) {
			if (!member(i))
				continue;
			// Insertion keeps the list sorted.
			int k = n++;
			while (k > 0 && base[k - 1] > keyPitch[i]) {
				base[k] = base[k - 1];
				k--;
			}
			base[k] = keyPitch[i];
		}
		int octaves = range == RANGE_1OCT ? 1 : (range == RANGE_2OCT ? 2 : 6);
		int count = 0;
		for (int o = 0; o < octaves; o++) {
			for (int i = 0; i < n && count < capacity; i++) {
				// FULL stops at the top of the keyboard.
				if (o >= 1 && range == RANGE_FULL && base[i] + (float) o > kKeyboardTop + 0.01f)
					continue;
				notes[count++] = base[i] + (float) o;
			}
		}
		return count;
	}

	void stepOff() {
		if (!stepGate)
			return;
		if (mode == POLY) {
			if (arpVoice >= 0 && owner[arpVoice] == -2)
				gate[arpVoice] = false;
		}
		else {
			for (int v = 0; v < kVoices; v++)
				gate[v] = false;
		}
		stepGate = false;
	}

	void stepOn() {
		float notes[128];
		int n = pattern(notes, 128);
		if (n == 0) {
			stopArp();
			return;
		}
		stepOff();
		step++;
		int i;
		if (arpMode == ARP_UP || n == 1) {
			i = step % n;
		}
		else if (arpMode == ARP_DOWN) {
			i = n - 1 - step % n;
		}
		else {
			int period = 2 * n - 2;
			int k = step % period;
			i = k < n ? k : period - k;
		}
		if (mode == POLY)
			arpVoice = startPoly(-2, notes[i]);
		else
			setMono(-2, notes[i], true);
		stepGate = true;
		sinceStep = 0.f;
	}

	/** Once per sample. `rate` is the internal clock in steps per second;
	`external` says that ARPEGGIO TRIG IN is patched, `pulse` that it is high. */
	void process(float dt, float rate, bool external, bool pulse, bool resetHigh) {
		bool edge = pulse && !extWas;
		extWas = pulse;
		bool again = resetHigh && !resetWas;
		resetWas = resetHigh;
		sinceEdge += dt;
		if (external && edge) {
			interval = clampf(sinceEdge, 0.002f, 4.f);
			sinceEdge = 0.f;
		}
		if (!arp || !running) {
			tempo = false;
			return;
		}
		if (again) {
			// RESET: the pattern starts over from its first note.
			step = -1;
			if (!external)
				phase = 1.f;
		}
		sinceStep += dt;
		if (external) {
			tempo = false;
			if (edge)
				stepOn();
			else if (stepGate && !pulse && sinceStep >= kArpGate * interval)
				stepOff();
			return;
		}
		phase += dt * rate;
		if (phase >= 1.f) {
			phase -= std::floor(phase);
			stepOn();
		}
		else if (stepGate && phase >= kArpGate) {
			stepOff();
		}
		tempo = running && phase < kArpGate;
	}
};

}  // namespace p6
