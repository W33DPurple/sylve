#pragma once
// (2026-11-19, CERNES phase 2, lot invites) The numbers of the eight guests
// in CERNES (src/core/CHARTE_CERNES.md), without Rack: their widths, and where
// their jacks go. A guest is a screen (what it plays: its status in big, the
// mirror of its pads) over its jacks, the jacks in titled groups at the foot,
// groups side by side when they fit, each guest its own arrangement (Steps and
// Chance: lanes and channels in columns; Chords: the voices, then the
// lines and the quantizer). core/InstrumentPanel.cpp draws with them;
// tests/test_cernes_invites.cpp checks them.
#include "../CernesGeom.hpp"

#include <vector>

namespace cernes {

// The guests in kIdentities (core/CernesGeom.hpp), after Core and Session.
constexpr int kIdChords = 11, kIdKnobs = 12, kIdTuring = 13, kIdKeys = 14, kIdGrain = 15, kIdKeybed = 16,
              kIdSteps = 17, kIdChance = 18;

namespace guestGeom {

// The widths (HP; before CERNES: 8, 10, 8, 8, 12, 10, 16, 10). The name in
// 22 px, the jacks 38 px apart at least, the groups side by side.
constexpr int kHpChords = 18, kHpKnobs = 16, kHpTuring = 14, kHpKeys = 14, kHpGrain = 18, kHpKeybed = 14,
              kHpSteps = 24, kHpChance = 24;

constexpr float kPitchMin = kJackPitchMin;  // 38: two jacks side by side
constexpr float kPitchMax = 52.f;           // a group alone on its line spreads up to this
constexpr float kGroupGap = 12.f;           // two groups on one line
constexpr float kTitleH = 16.f;             // a group's title (10 px, spaced) over its jacks
constexpr float kJackRowH = 42.f;           // a row of jacks: the label (11 px), the jack
constexpr float kLabelDy = 20.f;            // the label's centre above the jack's
constexpr float kJackDy = 28.f;             // the jack's centre under the row's top
constexpr float kScreenGap = 8.f;           // between the screen and the first group's title
constexpr float kScreenMinH = 48.f;         // a screen always shows something (its line, its status; 96 covered the first jacks)

// Inside the screen: the line of the Push (11 px), the status in big (18 px),
// its second part (13 px), the mirror of the pads.
constexpr float kPad = 10.f;
constexpr float kLineY = 14.f, kBigY = 38.f, kSmallY = 58.f, kMirrorTop = 70.f;
constexpr float kCellMax = 14.f, kCellMin = 5.f;
constexpr float kWideScreen = 300.f;  // from this width the mirror sits at the right of the words

struct GroupIn {
	int n;     // jacks
	int cols;  // 0: as many as the width holds
};
struct JackAt {
	float x, y;
};
struct GroupAt {
	float x0, x1, titleY;
	int cols, rows;
};
struct Layout {
	std::vector<JackAt> jacks;    // in the order of the groups, then of their jacks
	std::vector<GroupAt> groups;
	float pitchMin = 0.f;         // the closest two jacks of a row
	float jacksTop = 0.f;         // the first group's title line
	float screenX = kMargin, screenY = kTop, screenW = 0.f, screenH = 0.f;
};

inline int colsOf(const GroupIn& g, float inner) {
	int fit = static_cast<int>(inner / kPitchMin);
	int c = g.cols > 0 ? g.cols : fit;
	if (c > g.n)
		c = g.n;
	return c < 1 ? 1 : c;
}

/// The jacks at the foot of a guest `w` wide: lines of groups (side by side
/// when they fit), the last line's jacks ending at kBottom; the screen over them.
inline Layout layout(float w, const std::vector<GroupIn>& groups) {
	Layout L;
	const float inner = w - 2.f * kMargin;
	struct Line {
		int first = 0, count = 0, cols = 0, rows = 0;
	};
	std::vector<Line> lines;
	std::vector<int> cols(groups.size()), rows(groups.size());
	for (size_t i = 0; i < groups.size(); i++) {
		cols[i] = colsOf(groups[i], inner);
		rows[i] = (groups[i].n + cols[i] - 1) / cols[i];
		bool fits = false;
		if (!lines.empty()) {
			const Line& l = lines.back();
			fits = (l.cols + cols[i]) * kPitchMin + l.count * kGroupGap <= inner + 0.01f;
		}
		if (!fits)
			lines.push_back(Line{static_cast<int>(i), 0, 0, 0});
		Line& l = lines.back();
		l.count++;
		l.cols += cols[i];
		if (rows[i] > l.rows)
			l.rows = rows[i];
	}
	float total = 0.f;
	for (const Line& l : lines)
		total += kTitleH + l.rows * kJackRowH;
	float y = kBottom - total;
	L.jacksTop = y;
	L.pitchMin = 1e9f;
	for (const Line& l : lines) {
		float gaps = (l.count - 1) * kGroupGap;
		float pitch = (inner - gaps) / l.cols;
		if (pitch > kPitchMax)
			pitch = kPitchMax;
		if (pitch < L.pitchMin)
			L.pitchMin = pitch;
		float lineW = l.cols * pitch + gaps;
		float x = kMargin + (inner - lineW) / 2.f;
		for (int gi = l.first; gi < l.first + l.count; gi++) {
			int c = cols[gi], n = groups[gi].n;
			GroupAt g{x, x + c * pitch, y + kTitleH / 2.f, c, rows[gi]};
			L.groups.push_back(g);
			for (int k = 0; k < n; k++) {
				int r = k / c, col = k % c;
				int inRow = n - r * c < c ? n - r * c : c;  // a last row not full: centred
				float jx = x + pitch * (col + 0.5f) + (c - inRow) * pitch / 2.f;
				float jy = y + kTitleH + r * kJackRowH + kJackDy;
				L.jacks.push_back(JackAt{jx, jy});
			}
			x += c * pitch + kGroupGap;
		}
		y += kTitleH + l.rows * kJackRowH;
	}
	L.screenW = inner;
	L.screenH = L.jacksTop - kScreenGap - kTop;
	return L;
}

/// The mirror of the pads inside a screen `w` x `h`: its cell and where it
/// starts (local). Wide: at the right of the words; else under them.
struct Mirror {
	float x = 0.f, y = 0.f, cell = 0.f;
	float textW = 0.f;  // the room of the words
	bool shown() const { return cell >= kCellMin; }
};
inline Mirror mirrorIn(float w, float h) {
	Mirror m;
	if (w >= kWideScreen) {
		float c = (h - 2.f * kPad) / 8.f;
		m.cell = c > kCellMax ? kCellMax : c;
		m.x = w - kPad - 8.f * m.cell;
		m.y = (h - 8.f * m.cell) / 2.f;
		m.textW = m.x - 2.f * kPad - 6.f;
	}
	else {
		float avail = h - kMirrorTop - kPad;
		float c = avail / 8.f;
		float cw = (w - 2.f * kPad) / 8.f;
		if (cw < c)
			c = cw;
		m.cell = c > kCellMax ? kCellMax : c;
		m.x = (w - 8.f * m.cell) / 2.f;
		m.y = kMirrorTop + (avail - 8.f * m.cell) / 2.f;
		m.textW = w - 2.f * kPad;
	}
	return m;
}

}  // namespace guestGeom
}  // namespace cernes
