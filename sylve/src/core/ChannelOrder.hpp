#pragma once
// (2026-11-19, REANALYSE4 console) Which of Push Core's eight channels a
// machine heard without a cable takes. Pure C++17, no Rack
// (tests/test_r4_console.cpp); Push Core's widget feeds it from the rack.
//
// BY PLACE (a patch of before, the menu): each machine takes the channel of
// its slot (its place in the rack: slot 1 = channel 1, slot 9 = channel 1
// again), or the next free one, as before.
//
// BY MACHINE (a new Core): each machine of the house has its own channel,
// whatever its place and however many machines there are, in the order of
// the rack bus (core::kRackMachineKeys):
//     1 FORET  2 RACINE  3 CANOPEE  4 CHANT  5 ROSEE  6 BRUME  7 ORAGE  8 RECOLTE
// (ORAGE only when it sends its sound to a channel of its own.) The same
// machine is on the same channel, the same DIRECT out and the same MixMaster
// track from one patch to the next. A second machine of the same kind, a
// replica or a guest takes, in rack order, the first channel whose machine is
// not in the rack, then any free one. A channel already taken by a cable in
// its input stays the cable's.
//
// (corrjeu, 24/12) A MACHINE KEEPS ITS CHANNEL: the two orders above only choose
// the channel of a machine that has none yet. Once heard, a machine stays on its
// channel (its module id, saved) when another one is added, removed or moved in
// the rack: its level, mute, sends, insert, DUCK, scene mutes stay with it. The
// channel of a machine gone is kept for it (Rack's Undo) while there is another
// free one. keep() chooses, moved() says which strips have to follow.
//
// (2026-11-20, volume2) Sixteen channels: the first eight are given exactly as
// before (a patch of before keeps every machine where it was); a machine that
// found none of them (a ninth, unheard before) takes the first free of 9-16.
#include <cstdint>

namespace chorder {

constexpr int kChannels = 16;
constexpr int kFirstBank = 8;  // the channels given as before
enum Mode { BY_PLACE = 0, BY_MACHINE = 1 };

struct Want {
	int slot = -1;  // its place (0..), rack order; -1 = none
	int kind = -1;  // its machine of the house (core::rackMachineSlot), -1 = another
	int64_t id = -1;  // (corrjeu) its module
};

/// The home channel of a machine of the house (its place on the rack bus).
inline int homeOf(int kind) { return kind >= 0 && kind < kFirstBank ? kind : -1; }

/// (volume2) The machines left without one of the first eight: channels 9-16, in rack order.
inline void spill(const Want* w, int n, bool* taken, int* out);

/// `w`: the machines that want a channel, in rack order (slot ascending).
/// `taken`: the channels a cable already has (updated). `presentKinds`: a bit
/// per machine of the house in the rack, wanting a channel or not. `out[i]`:
/// the channel of w[i], -1 = none (it stays unheard).
inline void assign(const Want* w, int n, bool taken[kChannels], int mode, uint32_t presentKinds, int* out) {
	for (int i = 0; i < n; i++)
		out[i] = -1;
	if (mode == BY_PLACE) {
		for (int i = 0; i < n; i++) {
			if (w[i].slot < 0)
				continue;
			for (int k = 0; k < kFirstBank; k++) {
				int ch = (w[i].slot + k) % kFirstBank;
				if (!taken[ch]) {
					taken[ch] = true;
					out[i] = ch;
					break;
				}
			}
		}
		spill(w, n, taken, out);
		return;
	}
	// Each machine of the house on its own channel (the first of its kind).
	uint32_t homed = 0;
	for (int i = 0; i < n; i++) {
		int h = homeOf(w[i].kind);
		if (h < 0 || (homed & (1u << h)) || taken[h])
			continue;
		homed |= 1u << h;
		taken[h] = true;
		out[i] = h;
	}
	// The others: a channel whose machine is not here first, then any.
	for (int i = 0; i < n; i++) {
		if (out[i] >= 0 || w[i].slot < 0)
			continue;
		for (int pass = 0; pass < 2 && out[i] < 0; pass++)
			for (int ch = 0; ch < kFirstBank; ch++) {
				if (taken[ch] || (pass == 0 && (presentKinds & (1u << ch))))
					continue;
				taken[ch] = true;
				out[i] = ch;
				break;
			}
	}
	spill(w, n, taken, out);
}

inline void spill(const Want* w, int n, bool* taken, int* out) {
	for (int i = 0; i < n; i++) {
		if (out[i] >= 0 || w[i].slot < 0)
			continue;
		for (int ch = kFirstBank; ch < kChannels; ch++)
			if (!taken[ch]) {
				taken[ch] = true;
				out[i] = ch;
				break;
			}
	}
}

/// (corrjeu) assign(), the machines that have a channel (`own`: the module id of each
/// channel, -1 = nobody) staying on it. Nobody owns anything: exactly assign().
inline void keep(const Want* w, int n, bool taken[kChannels], int mode, uint32_t presentKinds, const int64_t own[kChannels], int* out) {
	Want rest[kChannels];
	int at[kChannels], to[kChannels], nr = 0;
	bool held[kChannels];
	for (int i = 0; i < n; i++) {
		out[i] = -1;
		for (int ch = 0; ch < kChannels && w[i].slot >= 0; ch++)
			if (own[ch] == w[i].id && w[i].id >= 0 && !taken[ch]) {
				taken[ch] = true;
				out[i] = ch;
				break;
			}
		if (out[i] < 0 && nr < kChannels) {
			at[nr] = i;
			rest[nr++] = w[i];
		}
	}
	for (int ch = 0; ch < kChannels; ch++)
		held[ch] = taken[ch] || own[ch] >= 0;
	assign(rest, nr, held, mode, presentKinds, to);
	for (int k = 0; k < nr; k++) {
		int ch = to[k];
		// None of the first eight free but one a machine gone (or cabled) kept: that one.
		if (rest[k].slot >= 0 && (ch < 0 || ch >= kFirstBank))
			for (int c = 0; c < kFirstBank; c++)
				if (!taken[c]) {
					bool given = false;
					for (int j = 0; j < nr; j++)
						given = given || (j != k && to[j] == c);
					if (given)
						continue;
					ch = c;
					break;
				}
		to[k] = ch;
		out[at[k]] = ch;
		if (ch >= 0)
			taken[ch] = true;
	}
}

/// (corrjeu) The owners once `out` is in place, and where the strip of each channel
/// comes from: from[ch] = ch (stays), another channel (its machine moved), -1 (a
/// machine new here: a strip at rest). The first time (nobody owned anything: a
/// patch of before) every strip stays. False: nothing changed.
inline bool moved(const Want* w, int n, const int* out, int64_t own[kChannels], int8_t from[kChannels]) {
	int64_t was[kChannels];
	bool first = true, changed = false;
	for (int ch = 0; ch < kChannels; ch++) {
		was[ch] = own[ch];
		from[ch] = static_cast<int8_t>(ch);
		first = first && own[ch] < 0;
	}
	for (int i = 0; i < n; i++)
		if (out[i] >= 0)
			for (int ch = 0; ch < kChannels; ch++)
				if (ch != out[i] && was[ch] == w[i].id) {
					own[ch] = -1;
					from[ch] = -1;
				}
	for (int i = 0; i < n; i++) {
		if (out[i] < 0)
			continue;
		int src = -1;
		for (int ch = 0; ch < kChannels; ch++)
			if (was[ch] == w[i].id)
				src = ch;
		own[out[i]] = w[i].id;
		from[out[i]] = static_cast<int8_t>(src >= 0 || !first ? src : out[i]);
	}
	for (int ch = 0; ch < kChannels; ch++)
		changed = changed || own[ch] != was[ch];
	return changed;
}

}  // namespace chorder
