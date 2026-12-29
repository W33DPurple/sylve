#pragma once
// GEN that does not come back on itself (lot 24): how long a new line is, the rhythms just drawn,
// the attack a strong MUTATE moves. One law for the machines that write lines (RACINE and SPORE use
// it; it knows no Pattern: a machine tells it what a step is). Pure C++17, nothing allocated.
//
//   length    genfresh::bars(style): the bars of a line written in an EMPTY pattern whose length
//             nobody chose: 2, or 4 in the slow styles. One bar looped was 1520 lines of 1520.
//   rhythm    a genfresh::Recent a machine (the last four), then
//                 seed = recent.draw(seed, write, kindOf)
//             in place of write(seed): `write(s)` writes the line of seed s, `kindOf(i)` says what
//             its step i is (0 a rest, 1 a note, 2 a tie; -1 past its end). The first seed whose first
//             bar is none of the last four rhythms is kept, and returned: with a seed asked (a replay),
//             call write(seed) and recent.add(kindOf): the seed is the line.
//   mutate    genfresh::attackToMove(...): the note a MUTATE of 40 % and over moves when it left
//             every attack where it was.
#include <cstdint>
#include <cstring>

namespace core {
namespace genfresh {

/// The slow styles, by the names of GEN (kGenStyleNames of RACINE and SPORE; "BS": SPORE's basses).
inline bool slowStyle(const char* style) {
	static constexpr const char* kSlow[] = {"DUB", "REESE", "WALKING", "AMBIENT", "PSYCHILL", "DOWNTMPO", "DOWNTEMPO", "PSYCH BS", "DOWNT BS"};
	for (const char* s : kSlow)
		if (style && !std::strcmp(style, s))
			return true;
	return false;
}
/// The bars a new line takes in an empty pattern.
inline int bars(const char* style) { return slowStyle(style) ? 4 : 2; }

inline uint32_t mix(uint32_t h, uint32_t v) {
	h = (h ^ v) * 16777619u;
	return h ^ (h >> 13);
}
/// The rhythm of the steps [0, n): where the notes start; not which notes, nor how long they are held.
template <class Kind>
inline uint32_t rhythm(Kind&& kindOf, int n) {
	uint32_t h = 2166136261u;
	for (int i = 0; i < n; i++) {
		const int k = kindOf(i);
		if (k < 0)
			break;
		h = mix(h, k == 1 ? 2u : 1u);
	}
	return h;
}

/// The rhythms of the last draws of a machine.
struct Recent {
	static constexpr int kLast = 4;   // never one of these again...
	static constexpr int kTries = 16;  // ...when that many seeds find another
	uint32_t bar[kLast] = {}, whole[kLast] = {};
	int count = 0, at = 0;
	void clear() { count = at = 0; }
	static bool in(const uint32_t* a, int n, uint32_t h) {
		for (int i = 0; i < n; i++)
			if (a[i] == h)
				return true;
		return false;
	}
	/// The line as it stands is one of the last.
	template <class Kind>
	void add(Kind&& kindOf) {
		bar[at] = rhythm(kindOf, 16);
		whole[at] = rhythm(kindOf, 1 << 16);
		at = (at + 1) % kLast;
		if (count < kLast)
			count++;
	}
	/// Writes a line by write(seed), from `seed` on, whose first bar has a rhythm of its own; else whose
	/// whole has; else the first. Returns the seed of the line written.
	template <class Write, class Kind>
	uint32_t draw(uint32_t seed, Write&& write, Kind&& kindOf) {
		uint32_t s = seed, second = seed;
		bool found = false;
		for (int t = 0; t < kTries; t++) {
			write(s);
			if (!in(bar, count, rhythm(kindOf, 16))) {
				add(kindOf);
				return s;
			}
			if (!found && !in(whole, count, rhythm(kindOf, 1 << 16))) {
				second = s;
				found = true;
			}
			s = mix(s + 0x9E3779B9u, 0x47454E46u);
			if (!s)
				s = 1u;
		}
		write(second);
		add(kindOf);
		return second;
	}
};

/// The dose from which a MUTATE moves an attack at least.
constexpr float kMoves = 0.395f;
/// The note to move: -1 when the attacks of `now` are not those of `was` (it moved some already) or
/// when none can. `to` = the rest or the tie beside it that takes it. Never off a bar line, a beat only when no
/// other can; `blocked(i)`: a step it may not go to (a kick the line avoids).
template <class Now, class Was, class Blocked>
inline int attackToMove(Now&& now, Was&& was, int n, uint32_t seed, Blocked&& blocked, int& to) {
	for (int i = 0; i < n; i++)
		if ((now(i) == 1) != (was(i) == 1))
			return -1;
	uint32_t h = mix(seed ^ 0x4D4F5645u, static_cast<uint32_t>(n));
	for (int pass = 0; pass < 2; pass++) {
		// the last half first: the idea holds, its answer moves
		for (int k = 0; k < n; k++) {
			const int half = n / 2;
			const int i = k < n - half ? half + static_cast<int>((h + static_cast<uint32_t>(k)) % static_cast<uint32_t>(n - half))
			                           : static_cast<int>((h + static_cast<uint32_t>(k)) % static_cast<uint32_t>(half > 0 ? half : 1));
			if (i % 16 == 0 || now(i) != 1 || (pass == 0 && i % 4 == 0))
				continue;
			const int first = (h >> 7) & 1u ? 1 : -1;
			for (int way : {first, -first}) {
				const int j = i + way;
				if (j > 0 && j < n && j % 16 != 0 && (now(j) == 0 || now(j) == 2) && !blocked(j)) {
					to = j;
					return i;
				}
			}
		}
	}
	return -1;
}

}  // namespace genfresh
}  // namespace core
