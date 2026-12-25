#pragma once
// (corr2 melodie, M1, 14/12) CHANT under Core's musical mute (COMMUN contract 1,
// Instrument::notesOff): CHANT plays no NEW note to its guests (the synths it
// drives through core::NoteLink, its GATE jacks, the CHOIR's vowel) while the
// flag is set. The notes sounding when the mute was taken go on until their own
// gate falls (their release plays in the guest); a new note (a new serial, or a
// new pitch when the driver gives no serial) is held low; a voice that fell is
// not raised again before the flag is down. Pure C++17, no allocation.
#include <cstdint>
#include "../core/NoteLink.hpp"

namespace chant {

/// One lane (a gate jack, or one voice of a frame): what it may still sound.
struct MuteLane {
	bool keep = false;     // the note sounding when the mute came, still allowed
	uint16_t serial = 0;
	float pitch = 0.f;
	/// `gate`: the lane's gate now, `serial` / `pitch`: its note; `off`: the flag.
	/// Gives the gate to send.
	bool pass(bool gate, uint16_t s, float p, bool off) {
		if (!off) {
			keep = gate;
			serial = s;
			pitch = p;
			return gate;
		}
		if (!gate) {
			keep = false;
			return false;
		}
		if (!keep)
			return false;
		const bool same = s != 0 || serial != 0 ? s == serial : p == pitch;
		if (!same)
			keep = false;
		return keep;
	}
};

/// A whole frame (a guest's link): voice by voice.
struct MuteFrame {
	MuteLane lane[core::kLinkVoices];
	void filter(core::NoteFrame& f, bool off) {
		for (int i = 0; i < core::kLinkVoices; i++) {
			const bool on = i < f.channels && f.gate[i] >= 1.f;
			const bool g = lane[i].pass(on, f.serial[i], f.pitch[i], off);
			if (i < f.channels && !g)
				f.gate[i] = 0.f;
		}
	}
};

}  // namespace chant
