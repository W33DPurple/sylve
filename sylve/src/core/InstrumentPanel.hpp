#pragma once
// Panel shared by every Push instrument module.
//
// (2026-11-19, CERNES phase 2, lot invites) Drawn in the CERNES look
// (src/core/CHARTE_CERNES.md) for the GUEST MACHINES (core/Guests.hpp:
// Chords, Knobs, Turing, Keys, Grain, Keybed, Steps, Chance; the six hidden
// house modules share it). Each guest is known by its identity (charte § 6:
// its wood, its resin, the seed before its name, the motif of its band) and
// by its arrangement:
//   the band     the seed and the name (22 px), the guest's own motif
//   the screen   what it plays, large: the line of the Push (whose guest it
//                is, its button, ON THE PUSH; the voice), its status in big
//                (18 px) and its second part (13 px), the live mirror of
//                the pads it lights on the Push (a demo in the browser)
//   the foot     the jacks in titled groups, side by side when they fit
//                (core/cernes/GuestGeom.hpp), an output with its two rings
// No help line on the panel: "How to play" in the context menu, and "Show
// help on the panel" lays it over the screen. What does not move is painted
// once (the plate's framebuffer); the screen in its own (facade::FbCache),
// again only when what it shows changes.
#include "../plugin.hpp"
#include "Instrument.hpp"

#include <string>
#include <vector>

enum class JackKind : uint8_t {
	Cv,     // plain CV / gate / trigger
	Audio,  // audio output
	Poly,   // polyphonic bus
};

struct JackSpec {
	int id;
	const char* label;
	JackKind kind = JackKind::Cv;
	bool input = false;
};

struct JackGroup {
	const char* title;
	std::vector<JackSpec> jacks;
	int cols = 0;  // (CERNES) the columns of the group, 0: as many as fit
};

struct PanelSpec {
	const char* title;                  // header, upper case
	uint32_t rgb;                       // instrument colour (the resin of a house module)
	const char* tagline;                // what it is, in a few words (the menu "How to play")
	bool voiced;                        // has a built-in voice
	const char* patchHint;              // where the cables go
	std::vector<const char*> help;      // how to play, short paragraphs
	std::vector<JackGroup> groups;      // jacks, in panel order
	int look = -1;                      // (CERNES) its identity in cernes::kIdentities, -1: a house module
	const char* demo = nullptr;         // (CERNES) the status shown in the module browser
};

struct InstrumentPanel : ModuleWidget {
	InstrumentPanel(Instrument* module, int hp, PanelSpec spec);

	void draw(const DrawArgs& args) override;
	void drawLayer(const DrawArgs& args, int layer) override;
	void step() override;
	void appendContextMenu(Menu* menu) override;

	/// What the screen says in big and under it. By default the status cut
	/// at its first double space ("lane 2  5/16": "lane 2", "5/16").
	virtual void screenLines(const std::string& status, std::string& big, std::string& small) const;

	Instrument* inst = nullptr;
	PanelSpec spec;
	bool showHelp = false;

protected:
	bool roomMade_ = false;  // look::makeRoom, once (the guests grew wider)
};
