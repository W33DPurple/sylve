#pragma once
// (lot 0812C live, ANALYSE_0712 D1) A rack scene named in one tap: on the NAME
// page of a scene (scene held + User on Session), the eight buttons of the row
// above the pads are the eight roles SENTIER reads in the names of the scenes
// (machines/sentier/Song.hpp kRoleNames, same order): INTRO GROOVE BUILD DROP
// BREAK PEAK OUTRO AMBI. A tap = that name, numbered when another scene has
// it already ("DROP", then "DROP2", "DROP3"...), and the page closes. Before:
// 480 to 1 200 detents of the encoders for six names.
// Pure C++17, no Rack dependency, nothing allocated
// (tests/test_lot0812c_live_roles.cpp).

#include <cstdio>
#include <cstring>

namespace sceneroles {

constexpr int kRoles = 8;
constexpr const char* kNames[kRoles] = {"INTRO", "GROOVE", "BUILD", "DROP", "BREAK", "PEAK", "OUTRO", "AMBI"};
/// The labels of the row above the pads (8 columns of 8 characters).
constexpr const char* kLabels[kRoles] = {" INTRO", " GROOVE", " BUILD", " DROP", " BREAK", " PEAK", " OUTRO", " AMBI"};

/// Does `name` read as `base` + an optional number ("DROP", "DROP2")?
inline bool sameRole(const char* name, const char* base) {
	size_t b = std::strlen(base);
	if (std::strncmp(name, base, b) != 0)
		return false;
	for (const char* p = name + b; *p; p++)
		if (*p < '0' || *p > '9')
			return false;
	return true;
}

/// The name scene `self` gets for role `role`: the role's word, or the word
/// and the first number from 2 that no other scene of `names` (`count` of
/// them, 9 characters each) has. A scene that has that role already keeps its
/// own name (a second tap on DROP does not make DROP2 of DROP).
/// 8 characters at most ("GROOVE10" fits). False: no such role.
inline bool nameFor(int role, const char (*names)[9], int count, int self, char* out, size_t size) {
	if (role < 0 || role >= kRoles || !out || size == 0)
		return false;
	const char* base = kNames[role];
	if (self >= 0 && self < count && sameRole(names[self], base)) {
		std::snprintf(out, size, "%s", names[self]);
		return true;
	}
	auto taken = [&](const char* cand) {
		for (int n = 0; n < count; n++)
			if (n != self && std::strcmp(names[n], cand) == 0)
				return true;
		return false;
	};
	char cand[16];
	std::snprintf(cand, sizeof(cand), "%s", base);
	for (int k = 2; taken(cand) && k < 100; k++)
		std::snprintf(cand, sizeof(cand), "%s%d", base, k);
	std::snprintf(out, size, "%.8s", cand);
	return true;
}

// --- (lot 1212 jointures, ANALYSE_1212 genres manque 1) A scene derived for a role ---
// On the NAME page of a scene, Shift + a role = that scene becomes the scene
// that plays, as that role: a real copy (Duplicate + scene + scene), then the
// machines the role leaves out say "nothing" there (they stop; their tails
// ring). SENTIER's GEN asks the same of Core for a BREAK it lacks.
//   INTRO  without the bass and the leads      GROOVE  without the leads
//   BUILD  DROP  PEAK  all of it               BREAK   without the drums and the bass
//   OUTRO  without the bass and the leads      AMBI    the pads and textures only
enum Class : uint8_t { C_OTHER = 0, C_DRUMS, C_BASS, C_LEAD, C_FX };
/// (corrjeu) `name` is machine `key` (in capitals), whatever its case: the Push names are
/// "Racine", "Spore", "Liane", and compared to capitals no role ever took the bass out.
inline bool nameIs(const char* name, const char* key) {
	if (!name)
		return false;
	for (; *name && *key; name++, key++)
		if ((*name >= 'a' && *name <= 'z' ? static_cast<char>(*name - 32) : *name) != *key)
			return false;
	return !*name && !*key;
}
/// The class of a machine by its name (Instrument::rackKind). A machine with no class
/// (ATELIER, LISIERE, CANOPEE...) plays in every role.
inline Class classOf(const char* name) {
	if (nameIs(name, "FORET") || nameIs(name, "LIANE") || nameIs(name, "GRAINE"))  // (25/12) GRAINE: the breaks cut up
		return C_DRUMS;
	if (nameIs(name, "RACINE"))
		return C_BASS;
	if (nameIs(name, "SPORE") || nameIs(name, "CHANT"))
		return C_LEAD;
	if (nameIs(name, "EPINE"))
		return C_FX;  // (25/12) the lasers and the risers fill a BREAK; not an AMBI
	return C_OTHER;
}
/// The machines that make no sound of their own (a scene with only them is silent).
inline bool soundless(const char* name) { return nameIs(name, "ORAGE") || nameIs(name, "ECORCE") || nameIs(name, "SEVE") || nameIs(name, "SENTIER") || nameIs(name, "LUCIOLE"); }
/// The machines whose low end SENTIER's "Out = BASS" cuts and its GEN counts as bass:
/// the class BASS, and SPORE (a lead, but its bass styles sit in the same octave).
inline bool holdsBass(const char* name) { return classOf(name) == C_BASS || nameIs(name, "SPORE"); }
/// Does role `role` leave class `c` out?
inline bool leavesOut(int role, Class c) {
	switch (role) {
		case 0: return c == C_BASS || c == C_LEAD;                  // INTRO
		case 1: return c == C_LEAD;                                 // GROOVE
		case 4: return c == C_DRUMS || c == C_BASS;                 // BREAK
		case 6: return c == C_BASS || c == C_LEAD;                  // OUTRO
		case 7: return c == C_DRUMS || c == C_BASS || c == C_LEAD || c == C_FX;  // AMBI
		default: return false;                                      // BUILD DROP PEAK
	}
}

}  // namespace sceneroles
