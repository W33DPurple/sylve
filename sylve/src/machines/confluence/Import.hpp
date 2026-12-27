#pragma once
// What other programs know: Traktor's collection.nml, rekordbox's XML, M3U lists. Read here into
// plain lists; Library.cpp finds the files among its own.
#include "Track.hpp"

namespace confluence {

struct Imported {
	struct Piece {
		Facts facts;            // its path, its tags; grid.bpm > 0: a grid, set there
		bool cues = false;      // it has some
	};
	struct List {
		std::string name;       // "Folder / Name"
		std::vector<int> pieces;  // of `pieces`
	};
	std::string from;         // "Traktor", "rekordbox", "M3U"
	std::vector<Piece> pieces;
	std::vector<List> lists;
};

/// False: `why` in a few words.
bool readCollection(const std::string& path, Imported& out, std::string& why);

}  // namespace confluence
