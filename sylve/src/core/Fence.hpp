#pragma once
// (corr2 surface, S2 / S14 / G23, 14/12) The Push 1 display is four blocks of 17 characters
// with a slot between them: a word with letters on both sides of a slot reads as two
// ("S1+S2  P|AS", "Brws=STYLES|Shift+New=GEN"). fenceFit() moves such a word past the
// slot, or breaks it after a ':' '/' '>' that ends left of the slot, as long as the text
// stays within `room`; a text that touches no slot is left as it is, to the character.
#include "../push/Push1.hpp"

#include <cstdio>
#include <cstring>

namespace core {

/// `buf` starts at a block's left edge; the slots it may cross are every 17 characters.
/// True when it ends within `room` with no word on a slot (it may still be cut by the
/// caller when false: nothing is changed then).
inline bool fenceFit(char* buf, size_t size, int room) {
	constexpr int B = push::kDisplayBlockWidth;
	char work[160];
	std::snprintf(work, sizeof(work), "%s", buf);
	int n = static_cast<int>(std::strlen(work));
	for (int f = B; f < n && f < room; f += B) {
		if (work[f - 1] == ' ' || work[f] == ' ')
			continue;
		int ws = f - 1;
		while (ws > f - B && work[ws - 1] != ' ')
			ws--;
		int at = -1;
		if (ws > f - B && work[ws - 1] == ' ' && n + (f - ws) <= room)
			at = ws;  // the whole word past the slot
		else
			for (int p = f - 1; p > ws; p--)  // a break after ':' '/' '>' left of the slot
				if (std::strchr(":/>", work[p - 1]) && n + (f - p) <= room) {
					at = p;
					break;
				}
		if (at < 0)
			return false;
		char out[160];
		std::snprintf(out, sizeof(out), "%.*s%*s%s", at, work, f - at, "", work + at);
		std::snprintf(work, sizeof(work), "%s", out);
		n = static_cast<int>(std::strlen(work));
	}
	if (n > room)
		return false;
	std::snprintf(buf, size, "%s", work);
	return true;
}

}  // namespace core
