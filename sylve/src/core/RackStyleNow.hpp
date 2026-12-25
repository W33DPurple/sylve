#pragma once
// (lot 0812F gensons) THE STYLE OF THE RACK, as it is chosen now (Session,
// Shift + New held + a pad of rows 1-3), for a machine that has no column on
// Session and so never takes the rack's GEN: SENTIER. Push Core tells each
// choice of the hand (styleChosen: the genre, kOwn = OFF, and a serial); the
// machine sees the serial move and takes the genre as its own style by name
// (core/RackGen.hpp localStyle). A patch loaded tells nothing: a SENTIER
// loaded keeps the style it was saved with. Pure C++17, nothing allocated.
#include "Quantum.hpp"
#include "RackGen.hpp"

#include <atomic>
#include <cstdint>

namespace core {
namespace rackgen {

struct StyleNow {
	qt::Timed<int> genre{kOwn};
	qt::Timed<uint32_t> serial{0};
	// (corr genres, G34 / T43) SENTIER's song of a style started: Push Core
	// takes that genre as the style of the rack (songSerial moved).
	qt::Timed<int> songGenre{kOwn};
	qt::Timed<uint32_t> songSerial{0};
};
inline StyleNow& styleNow() {
	static StyleNow s;
	return s;
}
/// Push Core: the hand chose genre `g` (kOwn = OFF).
inline void styleChosen(int g) {
	styleNow().genre.store(g, std::memory_order_relaxed);
	styleNow().serial.fetch_add(1u, std::memory_order_release);
}
/// A follower: true (and the genre) when the hand chose since `seen` (updated).
inline bool styleSince(uint32_t& seen, int& genre) {
	const uint32_t s = styleNow().serial.load(std::memory_order_acquire);
	if (s == seen)
		return false;
	seen = s;
	genre = styleNow().genre.load(std::memory_order_relaxed);
	return true;
}

/// (corr genres, G34 / T43) SENTIER: its song of genre `g` started.
inline void styleOfSong(int g) {
	styleNow().songGenre.store(g, std::memory_order_relaxed);
	styleNow().songSerial.fetch_add(1u, std::memory_order_release);
}
/// Push Core: true (and the genre) when a song of a style started since `seen`.
inline bool songStyleSince(uint32_t& seen, int& genre) {
	const uint32_t s = styleNow().songSerial.load(std::memory_order_acquire);
	if (s == seen)
		return false;
	seen = s;
	genre = styleNow().songGenre.load(std::memory_order_relaxed);
	return true;
}

}  // namespace rackgen
}  // namespace core
