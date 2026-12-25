#pragma once
// (corr2 surface, S18 / T12, 14/12) The Undo of a replica with none of its own (Minimoog, MS-20,
// SEM, Easel, Solina): one gesture back. A gesture begins when a finger lands on an encoder
// (or an encoder turns with no finger on any), or a lower button is pressed: the params are
// kept then. Undo puts them back; Undo again = the gesture again (Redo). Pure C++17, no Rack
// header (tests/test_corr2_surface_gestures.cpp); Instrument applies it (surfaceUndoHas()).
// Audio thread, no allocation.
#include "../push/Push1.hpp"

#include <cstdint>

namespace core {

struct SurfaceUndo {
	static constexpr int kMax = 256;  // the replicas have < 100 params
	float v[kMax] = {};
	int n = 0;
	bool armed = false;   // something to undo
	bool undone = false;  // the last Undo took it back (the next one = Redo)
	uint32_t touched = 0; // the encoders a finger is on

	/// Whether event `e` begins a gesture (the params to keep before it acts).
	bool begins(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		const int i = static_cast<int>(e.encoder);
		switch (e.type) {
			case T::EncoderTouch: {
				if (i < 0 || i >= 32)
					return false;
				const uint32_t bit = 1u << i;
				const bool first = e.down && touched == 0;
				touched = e.down ? (touched | bit) : (touched & ~bit);
				return first;
			}
			case T::Encoder: return touched == 0 && e.delta != 0;
			case T::LowerButton: return e.down;
			default: return false;
		}
	}
	/// The params now (`get(id)`, `count` of them) kept for Undo.
	template <typename Get>
	void keep(int count, Get get) {
		n = count < 0 ? 0 : (count > kMax ? kMax : count);
		for (int i = 0; i < n; i++)
			v[i] = get(i);
		armed = true;
		undone = false;
	}
	/// Undo (or Redo): the params kept back, the ones of now kept instead. False = nothing.
	template <typename Get, typename Set>
	bool swap(Get get, Set set) {
		if (!armed)
			return false;
		for (int i = 0; i < n; i++) {
			const float now = get(i);
			if (now != v[i])
				set(i, v[i]);
			v[i] = now;
		}
		undone = !undone;
		return true;
	}
};

}  // namespace core
