#pragma once
// (lot 1212 jointures, ANALYSE_1212 synthèse § 10) A channel of Push Core as a
// source of RECOLTE (machines/recolte/Sources.hpp: CH n IN, CH n FX), for the
// guitar or the mic that comes in on Core without a second cable.
//   IN   the channel as it comes in (after IN GAIN), before its insert
//   FX   after its insert, its strip and WIDTH, before its fader and pan
// Core writes a tap only while somebody read it in the last second
// (AudioLink::otherReadAt): nothing at rest. The reader gets frame f - 1, as
// with MASTER-RECOLTE. Rack-free (tests/test_lot1212_jointures_chsrc.cpp).
#include "Shared.hpp"

namespace core {

constexpr int kTapChannels = 8;  // Core's channels with an input (kInChannels)
inline AudioLink& channelTap(int ch, bool post) {
	static AudioLink taps[kTapChannels][2];
	ch = ch < 0 ? 0 : (ch >= kTapChannels ? kTapChannels - 1 : ch);
	return taps[ch][post ? 1 : 0];
}
/// Core, at frame `frame`: is tap (ch, post) listened to?
inline bool channelTapWanted(int ch, bool post, int64_t frame) {
	return channelTap(ch, post).otherReadAt() > frame - 48000;
}

/// (lot1512 resample) Core's buses A-D as a source (RECOLTE BUS A-D, GRAINE
/// RES.SRC BUS A-D, the Octatrack's recorder on a bus): each return before its
/// fader and its duck (a return turned down is still taken), what the cable,
/// the bus's own effect or a module of the rack brings back. Written by Core
/// only while somebody read it in the last second: nothing at rest. The reader
/// gets frame f - 1.
constexpr int kTapBuses = 4;
inline AudioLink& busTap(int b) {
	static AudioLink taps[kTapBuses];
	b = b < 0 ? 0 : (b >= kTapBuses ? kTapBuses - 1 : b);
	return taps[b];
}
inline bool busTapWanted(int b, int64_t frame) { return busTap(b).otherReadAt() > frame - 48000; }
inline bool anyBusTapWanted(int64_t frame) {
	for (int b = 0; b < kTapBuses; b++)
		if (busTapWanted(b, frame))
			return true;
	return false;
}

/// (lot1512 resample) RECOLTE's tracks for the other machines (GRAINE RES.SRC
/// REC T1-T8): a track after its grains, filter and insert, before its level,
/// pan and mute (RECOLTE T n, Engine::tapL). The RECOLTE module writes it only
/// while somebody read it in the last second (a muted track is read too). With
/// two RECOLTE in the rack, the one on the lowest slot writes it.
constexpr int kTapTracks = 8;
inline AudioLink& recolteTrackTap(int t) {
	static AudioLink taps[kTapTracks];
	t = t < 0 ? 0 : (t >= kTapTracks ? kTapTracks - 1 : t);
	return taps[t];
}
inline bool recolteTrackTapWanted(int t, int64_t frame) { return recolteTrackTap(t).otherReadAt() > frame - 48000; }

}  // namespace core
