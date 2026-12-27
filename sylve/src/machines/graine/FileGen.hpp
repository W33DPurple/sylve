#pragma once
// (lot 1212 graine3, point 9) GEN of the FILES: a file of his bank for a slot,
// by its role (a voice, a texture, a hit, a loop) and the style of the GEN (its
// genre), read from the names of the file and of its folders. The bank is
// classified once, on the thread that reads it (Folders.hpp); a pick runs on the
// UI thread, never the audio one (tests/test_lot1212_graine3_files.cpp). Pure C++17.
#include "Folders.hpp"
#include "Params.hpp"

#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

namespace graine {
namespace filegen {

inline bool hasWord(const std::string& low, const char* const* words) {
	for (int i = 0; words[i]; i++)
		if (low.find(words[i]) != std::string::npos)
			return true;
	return false;
}
/// The role of a file from its lowered path: RO_VOICE, RO_LOOP, RO_HIT, RO_TEXTURE, or RO_AUTO (unknown).
inline int roleOfText(const std::string& low) {
	static const char* const kVoice[] = {"vox", "vocal", "voice", "chant", "speech", "spoken", "choir", "singing", "singer", "sung", "mantra", "talk", nullptr};
	static const char* const kLoop[] = {"loop", "bpm", "break", "groove", "beat", nullptr};
	static const char* const kHit[] = {"kick", "snare", "hat", "clap", "perc", "tom", "rim", "shaker", "cymbal", "crash", "ride",
	                                   "hit", "shot", "stab", "drum", "bd_", "sd_", "hh_", nullptr};
	static const char* const kTexture[] = {"pad", "texture", "drone", "atmos", "ambien", "noise", "field", "scape", "fx", "sweep",
	                                       "rise", "riser", "wash", "cloud", nullptr};
	if (hasWord(low, kVoice))
		return RO_VOICE;
	if (hasWord(low, kLoop))
		return RO_LOOP;
	if (hasWord(low, kHit))
		return RO_HIT;
	if (hasWord(low, kTexture))
		return RO_TEXTURE;
	return RO_AUTO;
}
/// The styles (bit GS_) a lowered path speaks of.
inline uint32_t genresOfText(const std::string& low) {  // (corr2 rythme, R11) 32 bits: 18 styles
	static const char* const kWords[GS_COUNT][7] = {
	    {"forest", "dark", "night", "hitech", nullptr},
	    {"psy", "goa", "full on", "fullon", nullptr},
	    {"psychill", "chill", "psybient", nullptr},
	    {"dub", "reggae", "steppa", nullptr},
	    {"techno", "tekno", "tek", "industrial", "rave", nullptr},
	    {"ambient", "drone", "atmos", "space", nullptr},
	    {"downtempo", "trip", "lofi", "lo-fi", "hiphop", "hip hop", nullptr},
	    {"break", "jungle", "dnb", "amen", "drum and bass", nullptr},
	    // (lot 1212 fusion) the styles STYLES added after BREAKS; FREE speaks of none
	    {"darkpsy", "dark psy", "dark", "horror", "night", nullptr},
	    {"full on", "fullon", "full-on", "psy", "goa", nullptr},
	    {"techno", "industrial", "minimal", "warehouse", nullptr},
	    {"tribe", "tribal", "free party", "freeparty", "tekno", nullptr},
	    {"hardtek", "hard tek", "tekno", "hardtech", nullptr},
	    {"hardcore", "gabber", "frenchcore", "speedcore", nullptr},
	    {nullptr},
	    // (corr2 rythme, R11) FUNK, DNB, JAZZ
	    {"funk", "conga", "shaker", "disco", "soul", "bongo", nullptr},
	    {"dnb", "drum and bass", "jungle", "amen", "neuro", "liquid", nullptr},
	    {"jazz", "brush", "ride", "swing", "bebop", nullptr},
	    // (lot2012 graine3) HOUSE, DISCO, SWING, CLASSIC, LATIN, AFRO
	    {"house", "garage", "deephouse", "chord", "stab", nullptr},
	    {"disco", "nu disco", "nudisco", "string", "boogie", nullptr},
	    {"swing", "gypsy", "brass", "horn", "big band", "charleston", nullptr},
	    {"classic", "orchestra", "strings", "piano", "choir", "violin", nullptr},
	    {"latin", "salsa", "bossa", "clave", "conga", "timbal", nullptr},
	    {"afro", "african", "djembe", "kalimba", "shekere", "talking", nullptr},
	};
	static_assert(GS_COUNT <= 32, "the genres of a file are 32 bits");
	uint32_t m = 0;
	for (int g = 0; g < GS_COUNT; g++)
		if (hasWord(low, kWords[g]))
			m |= 1u << g;
	return m;
}
inline std::string lowered(const std::string& s) {
	std::string x = s;
	for (char& c : x)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return x;
}
/// The role and genres of every file of `lib` (its folder's path and its name).
inline void classify(FolderLib& lib) {
	lib.role.assign(lib.files.size(), static_cast<uint8_t>(RO_AUTO));
	lib.genres.assign(lib.files.size(), 0);
	for (const FolderLib::Folder& f : lib.folders) {
		const std::string dir = lowered(f.rel) + "/";
		for (int i = f.first; i < f.first + f.count && i < static_cast<int>(lib.files.size()); i++) {
			const std::string low = dir + lowered(lib.files[static_cast<size_t>(i)].name);
			lib.role[static_cast<size_t>(i)] = static_cast<uint8_t>(roleOfText(low));
			lib.genres[static_cast<size_t>(i)] = genresOfText(low);
		}
	}
}
/// A slot's role: its ROLE, else the one of its file's name, else by its place
/// (slots 1-4 hits, 5 a loop, 6 a texture, 7 a voice, 8 a texture).
inline int slotRole(int roleKnob, const char* fileName, int slot) {
	if (roleKnob > RO_AUTO && roleKnob < RO_COUNT)
		return roleKnob;
	if (fileName && fileName[0]) {
		const int r = roleOfText(lowered(fileName));
		if (r != RO_AUTO)
			return r;
	}
	static const int kBy[kSlots] = {RO_HIT, RO_HIT, RO_HIT, RO_HIT, RO_LOOP, RO_TEXTURE, RO_VOICE, RO_TEXTURE};
	return kBy[slot < 0 ? 0 : (slot >= kSlots ? kSlots - 1 : slot)];
}
inline uint32_t nextRng(uint32_t& r) {
	r ^= r << 13;
	r ^= r >> 17;
	r ^= r << 5;
	return r;
}
/// A file of `lib` for `role` in style `style` (three in four of the style when
/// some are), not `avoid`. -1: none of that role.
inline int pick(const FolderLib& lib, int role, int style, uint32_t& rng, int avoid = -1) {
	const int n = static_cast<int>(lib.files.size());
	if (n == 0 || static_cast<int>(lib.role.size()) != n)
		return -1;
	const uint32_t bit = style >= 0 && style < GS_COUNT ? 1u << style : 0u;  // (lot 1212 fusion) 16 bits: 15 styles; (corr2 rythme, R11) 32
	int all = 0, styled = 0;
	for (int i = 0; i < n; i++)
		if (lib.role[static_cast<size_t>(i)] == role && i != avoid) {
			all++;
			styled += (lib.genreMask(static_cast<size_t>(i)) & bit) ? 1 : 0;
		}
	if (all == 0)
		return -1;
	const bool inStyle = styled > 0 && nextRng(rng) % 4u != 0u;
	int k = static_cast<int>(nextRng(rng) % static_cast<uint32_t>(inStyle ? styled : all));
	for (int i = 0; i < n; i++) {
		if (lib.role[static_cast<size_t>(i)] != role || i == avoid)
			continue;
		if (inStyle && !(lib.genreMask(static_cast<size_t>(i)) & bit))
			continue;
		if (k-- == 0)
			return i;
	}
	return -1;
}

}  // namespace filegen
}  // namespace graine
