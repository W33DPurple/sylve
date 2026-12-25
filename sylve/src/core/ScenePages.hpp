#pragma once
// WAVE 4 (2026-11-05), zone SCENES32: 32 rack scenes, four pages of eight.
// Pure C++17, no Rack dependency, nothing allocated (tests/test_scenes32.cpp).
//
// The rack has 32 scenes, A1-A8, B1-B8, C1-C8, D1-D8. The eight scene buttons
// of the Session page are the scenes of the page shown; Shift + Up / Down on
// the Session page = the page before / after ("PAGE B" on the display). A
// scene of any page asks each machine one of its own eight patterns (a
// machine keeps its eight): by default the pattern of its button's row, so
// B3 asks pattern 3 of everybody until it is told otherwise, as A3 does.
// An old patch is page A, exactly as it was.
//
// The page shown is one number for Push Core and the Push Session module
// (sharedPage()): Core writes it (Shift + Up / Down, its menu, the chain or
// the crossfader landing on another page), the module reads it.
#include "../push/Push1.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>

namespace session {

constexpr int kScenePages = 4;
constexpr int kScenesPerPage = push::kSceneButtons;  // the eight scene buttons
constexpr int kScenes = kScenePages * kScenesPerPage;

inline bool validScene(int n) { return n >= 0 && n < kScenes; }
/// The page of scene `n` (0 = A), its button / pattern row (0..7).
inline int pageOfScene(int n) { return n < 0 ? 0 : n / kScenesPerPage; }
inline int rowOfScene(int n) { return n < 0 ? 0 : n % kScenesPerPage; }
inline int clampScenePage(int p) { return p < 0 ? 0 : (p >= kScenePages ? kScenePages - 1 : p); }
inline char pageLetter(int p) { return static_cast<char>('A' + clampScenePage(p)); }
/// "A1" ... "D8" ("-" for no scene). Static text: safe from any thread.
inline const char* sceneTag(int n) {
	static const char* const kTags[kScenes] = {
		"A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "B1", "B2", "B3", "B4", "B5", "B6", "B7", "B8",
		"C1", "C2", "C3", "C4", "C5", "C6", "C7", "C8", "D1", "D2", "D3", "D4", "D5", "D6", "D7", "D8",
	};
	return validScene(n) ? kTags[n] : "-";
}

/// The page of scenes shown (Push Core and the Push Session module).
inline std::atomic<int>& sharedPage() {
	static std::atomic<int> p{0};
	return p;
}

// --- (patterns32, 2026-11-22) a machine keeps 32 patterns, one per rack scene --------
// The nine machines (FORET ... ECORCE) hold a pattern / scene of their own for
// each scene of the rack: rack scene B3 asks each of them its pattern B3
// (index 10). Their eight scene buttons are the page of the rack shown
// (sharedPage(): Push Core's Shift + Up / Down on the Session page), as the
// Session page's are; the display names a pattern by its tag ("B3").
// A patch of before: its eight patterns are A1-A8, B-D empty.
constexpr int kMachinePatterns = kScenes;
/// The page shown, 0..3 (any thread).
inline int shownPage() { return clampScenePage(sharedPage().load(std::memory_order_relaxed)); }
/// The pattern under scene button `b` (0..7) of the page shown.
inline int buttonPattern(int b) { return shownPage() * kScenesPerPage + (b < 0 ? 0 : b % kScenesPerPage); }
/// The button of pattern `p` on the page shown, -1 = on another page.
inline int patternButton(int p) { return validScene(p) && pageOfScene(p) == shownPage() ? rowOfScene(p) : -1; }
/// A scene button let go: the pattern it was pressed on (`held`, when that
/// button's), else the one of the page shown (the page moved meanwhile).
inline int heldPattern(int held, int b) { return held >= 0 && rowOfScene(held) == b ? held : buttonPattern(b); }
/// The pattern `delta` scenes after `p`, within the 32 (no wrap: -1 below A1
/// stays allowed for "none" when `allowNone`).
inline int stepPattern(int p, int delta, bool allowNone = false) {
	int lo = allowNone ? -1 : 0;
	int n = p + delta;
	return n < lo ? lo : (n >= kScenes ? kScenes - 1 : n);
}

/// The chain of the scenes in the patch: "2x3,-,..." x 32 ("32x16," at most a
/// scene) with room.
constexpr int kRackChainTextMax = kScenes * 7 + 16;

/// The text of the chain trimmed of the scenes beyond page A that chain to
/// nothing ("2x3,-,-,-,-,-,-,-" for a patch that uses page A only, as before).
inline void trimChainText(char* text) {
	if (!text || !text[0])
		return;
	int items = 1;
	for (const char* p = text; *p; p++)
		items += *p == ',' ? 1 : 0;
	size_t len = 0;
	while (text[len])
		len++;
	while (items > kScenesPerPage && len >= 2 && text[len - 1] == '-' && text[len - 2] == ',') {
		len -= 2;
		text[len] = 0;
		items--;
	}
}

/// How many scenes a list saves: the eight of page A always (an old Core reads
/// them as before), more only up to the last one that says something.
/// `isDefault(n)`: scene n says nothing.
template <typename F>
int savedScenes(F&& isDefault) {
	int n = kScenesPerPage;
	for (int s = kScenesPerPage; s < kScenes; s++)
		if (!isDefault(s))
			n = s + 1;
	return n;
}

/// The page shown follows a scene launched by the chain or the crossfader
/// (2026-11-05, the owner's answer), unless the hand is busy on the page (a
/// scene held, Delete / Duplicate held, a NAME or KEY & TEMPO page up): then
/// it stays and the arrow towards the music blinks. The page to show.
inline int followPage(int shown, int launched, bool handBusy) {
	if (!validScene(launched) || handBusy)
		return clampScenePage(shown);
	return pageOfScene(launched);
}

/// The arrows on the Session page: -1 = Up blinks (the music is on a page
/// before), +1 = Down blinks (after), 0 = the music is on this page (or none).
inline int arrowTowards(int shown, int playing) {
	if (!validScene(playing))
		return 0;
	int p = pageOfScene(playing);
	return p < shown ? -1 : p > shown ? 1 : 0;
}

/// Shift + Up (-1) / Down (+1): the page before / after, no wrap. False: no
/// page that way.
inline bool stepPage(int& page, int dir) {
	int p = clampScenePage(page + (dir < 0 ? -1 : 1));
	if (p == page)
		return false;
	page = p;
	return true;
}

/// "PAGE B" (with the columns shown when there are more than eight: "PAGE B 9-16/20").
inline void pageTitle(int page, int first, int shown, int count, bool columnsPaged, char* out, size_t size) {
	if (columnsPaged)
		std::snprintf(out, size, "PAGE %c %d-%d/%d", pageLetter(page), first + 1, shown, count);
	else
		std::snprintf(out, size, "PAGE %c  SESSION", pageLetter(page));
}

}  // namespace session
