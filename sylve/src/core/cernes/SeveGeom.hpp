#pragma once
// (v3 SEVE) The panel of SEVE in CERNES, without Rack: the tag, then a column
// a source (its type, a little screen of what it gives, RATE / SHAPE / DEPTH,
// LEARN, its CV out), the inputs at the foot. instruments/Seve.cpp draws with
// these numbers; tests/test_seve.cpp checks they hold together.
#include "../CernesGeom.hpp"

namespace cernes {
namespace seveGeom {

constexpr int kHpWide = 30;
constexpr float kW = kHpWide * kHp;  // 450
constexpr float kTagX = kMargin, kTagY = 40.f, kTagW = kW - 2.f * kMargin;
constexpr int kCols = 8;
constexpr float kColW = (kW - 2.f * kMargin) / kCols;  // 52.5
constexpr float colX(int c) { return kMargin + c * kColW; }
constexpr float colCx(int c) { return colX(c) + kColW / 2.f; }
constexpr float kTypeY = 60.f, kTypeH = 18.f, kTypeW = kColW - 6.f;
constexpr float kScopeY = 84.f, kScopeH = 50.f, kScopeW = kColW - 6.f;
constexpr int kKnobs = 3;  // RATE SHAPE DEPTH
constexpr float kKnobY0 = 162.f, kKnobPitch = 38.f, kKnobLabelUp = 19.f;
constexpr float knobY(int k) { return kKnobY0 + k * kKnobPitch; }
constexpr float kLearnY = 258.f, kLearnH = 16.f;
constexpr float kOutY = 298.f;
constexpr float kRuleY = 318.f;
constexpr int kIns = 3;  // IN, TRIG, RESET
constexpr float kInY = 346.f;
constexpr float inX(int i) { return kMargin + 30.f + i * 120.f; }

// (02/12) The drawing of a CURVE source, opened by a click on its little
// screen: over the knobs, its keys on top (SHAPES ... X), the plot under them.
// The plot's numbers are local to that box.
constexpr float kCurveX = kMargin, kCurveY = 138.f, kCurveW = kW - 2.f * kMargin, kCurveH = 118.f;
constexpr int kCurveKeys = 8;
constexpr float kCurveTitleW = 60.f, kCurveKeyY = 2.f, kCurveKeyH = 16.f;
constexpr float kCurveKeyPitch = (kCurveW - kCurveTitleW) / kCurveKeys;  // 45
constexpr float curveKeyX(int k) { return kCurveTitleW + k * kCurveKeyPitch; }
constexpr float kPlotX = 8.f, kPlotY = 27.f, kPlotW = kCurveW - 16.f, kPlotH = kCurveH - kPlotY - 8.f;
constexpr float kPointHit = 7.f;  // how near the mouse takes a point
constexpr float plotX(float x) { return kPlotX + x * kPlotW; }
constexpr float plotY(float y) { return kPlotY + (1.f - y) * 0.5f * kPlotH; }
constexpr float plotToX(float px) { return (px - kPlotX) / kPlotW; }
constexpr float plotToY(float py) { return 1.f - 2.f * (py - kPlotY) / kPlotH; }
/// The point under the mouse (the nearest one within kPointHit), -1 = none.
inline int curveHit(const float* x, const float* y, int n, float px, float py) {
	int best = -1;
	float near = kPointHit * kPointHit;
	for (int i = 0; i < n; i++) {
		float dx = plotX(x[i]) - px, dy = plotY(y[i]) - py, d = dx * dx + dy * dy;
		if (d <= near) {
			near = d;
			best = i;
		}
	}
	return best;
}

}  // namespace seveGeom
}  // namespace cernes
