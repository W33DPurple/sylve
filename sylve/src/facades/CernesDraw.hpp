#pragma once
// (2026-11-19, CERNES) What every CERNES panel is drawn with, in NanoVG: the
// type, the palette, the plate and its title band, the screens' wells, and the
// pieces (the knob as a cut trunk, the jacks, the keys, the lights, the steps
// as discs, the brand disc, the motifs of the band). The numbers are in
// core/CernesGeom.hpp, the rules in src/core/CHARTE_CERNES.md; the widgets
// that use these drawings (cached in framebuffers) are in facades/Look.hpp.
// facades/Editor.hpp includes this file for its knob in CERNES.
#include "LookState.hpp"
#include "../core/CernesGeom.hpp"

#include <algorithm>
#include <cmath>

namespace cernes {

// --- colours -----------------------------------------------------------------------------------
inline NVGcolor rgb(uint32_t c, float a = 1.f) {
	return nvgRGBAf(((c >> 16) & 0xFF) / 255.f, ((c >> 8) & 0xFF) / 255.f, (c & 0xFF) / 255.f, a);
}
inline NVGcolor alpha(NVGcolor c, float a) {
	c.a *= a;
	return c;
}
inline NVGcolor mix(NVGcolor a, NVGcolor b, float t) { return nvgLerpRGBA(a, b, t); }
inline NVGcolor ink(float a = 1.f) { return rgb(kInk, a); }
inline NVGcolor dim(float a = 1.f) { return rgb(kInkDim, a); }
inline NVGcolor faint(float a = 1.f) { return rgb(kInkFaint, a); }

inline const Identity& identity(int id) { return kIdentities[id < 0 || id >= kIdentityCount ? kIdForet : id]; }

// --- type ----------------------------------------------------------------------------------------
/// Text in the CERNES face (SemiBold, or Medium for a second word), never under kFontMin.
inline void text(NVGcontext* vg, float x, float y, const char* s, float size, NVGcolor color,
                 int align = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, float spacing = 0.f, bool medium = false) {
	if (!s || !*s)
		return;
	std::shared_ptr<window::Font> f = look::font(look::CERNES, medium);
	if (!f || f->handle < 0)
		return;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, std::max(size, kFontMin));
	nvgTextLetterSpacing(vg, spacing);
	nvgTextAlign(vg, align);
	nvgFillColor(vg, color);
	nvgText(vg, x, y, s, nullptr);
	nvgTextLetterSpacing(vg, 0.f);
}
inline float width(NVGcontext* vg, const char* s, float size, float spacing = 0.f, bool medium = false) {
	if (!s || !*s)
		return 0.f;
	std::shared_ptr<window::Font> f = look::font(look::CERNES, medium);
	if (!f || f->handle < 0)
		return 0.f;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, std::max(size, kFontMin));
	nvgTextLetterSpacing(vg, spacing);
	float w = nvgTextBounds(vg, 0.f, 0.f, s, nullptr, nullptr);
	nvgTextLetterSpacing(vg, 0.f);
	return w;
}
/// Text cut at `maxW` (the end hidden, never on the neighbour).
inline void textCut(NVGcontext* vg, float x, float y, const char* s, float size, NVGcolor color, float maxW,
                    int align = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, bool medium = false) {
	if (width(vg, s, size, 0.f, medium) <= maxW) {
		text(vg, x, y, s, size, color, align, 0.f, medium);
		return;
	}
	nvgSave(vg);
	float x0 = (align & NVG_ALIGN_RIGHT) ? x - maxW : (align & NVG_ALIGN_CENTER) ? x - maxW / 2.f : x;
	nvgIntersectScissor(vg, x0, y - size, maxW, 2.f * size);
	text(vg, x0, y, s, size, color, NVG_ALIGN_LEFT | (align & (NVG_ALIGN_TOP | NVG_ALIGN_MIDDLE | NVG_ALIGN_BOTTOM | NVG_ALIGN_BASELINE)), 0.f, medium);
	nvgRestore(vg);
}
/// A section's title: small capitals, spaced, in the dim ink; a hairline after it up to `x1` (0: none).
inline void section(NVGcontext* vg, float x, float y, const char* s, float x1 = 0.f, NVGcolor c = rgb(kInkDim)) {
	text(vg, x, y, s, kFontSection, c, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	if (x1 > x) {
		float w = width(vg, s, kFontSection, kSectionSpacing);
		if (x + w + 8.f < x1) {
			nvgBeginPath(vg);
			nvgRect(vg, x + w + 6.f, y - 0.5f, x1 - (x + w + 6.f), 1.f);
			nvgFillColor(vg, ink(0.10f));
			nvgFill(vg);
		}
	}
}
/// A centred section title over a group, the hairline on both sides.
inline void sectionCentered(NVGcontext* vg, float x0, float x1, float y, const char* s, NVGcolor c = rgb(kInkDim)) {
	float w = width(vg, s, kFontSection, kSectionSpacing);
	float cx = (x0 + x1) / 2.f;
	text(vg, cx, y, s, kFontSection, c, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, kSectionSpacing);
	for (int side = 0; side < 2; side++) {
		float a = side == 0 ? x0 : cx + w / 2.f + 6.f, b = side == 0 ? cx - w / 2.f - 6.f : x1;
		if (b - a > 4.f) {
			nvgBeginPath(vg);
			nvgRect(vg, a, y - 0.5f, b - a, 1.f);
			nvgFillColor(vg, ink(0.10f));
			nvgFill(vg);
		}
	}
}

// --- shapes --------------------------------------------------------------------------------------
inline void rrect(NVGcontext* vg, float x, float y, float w, float h, float r, NVGcolor c) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, x, y, w, h, r);
	nvgFillColor(vg, c);
	nvgFill(vg);
}
inline void rstroke(NVGcontext* vg, float x, float y, float w, float h, float r, NVGcolor c, float sw = 1.f) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, x + sw / 2.f, y + sw / 2.f, w - sw, h - sw, r);
	nvgStrokeColor(vg, c);
	nvgStrokeWidth(vg, sw);
	nvgStroke(vg);
}
inline void hline(NVGcontext* vg, float x0, float x1, float y, NVGcolor c) {
	nvgBeginPath(vg);
	nvgRect(vg, x0, y - 0.5f, x1 - x0, 1.f);
	nvgFillColor(vg, c);
	nvgFill(vg);
}
inline void vline(NVGcontext* vg, float x, float y0, float y1, NVGcolor c) {
	nvgBeginPath(vg);
	nvgRect(vg, x - 0.5f, y0, 1.f, y1 - y0);
	nvgFillColor(vg, c);
	nvgFill(vg);
}
inline void ring(NVGcontext* vg, float cx, float cy, float r, NVGcolor c, float sw = 1.f) {
	nvgBeginPath(vg);
	nvgCircle(vg, cx, cy, r);
	nvgStrokeColor(vg, c);
	nvgStrokeWidth(vg, sw);
	nvgStroke(vg);
}
inline void disc(NVGcontext* vg, float cx, float cy, float r, NVGcolor c) {
	nvgBeginPath(vg);
	nvgCircle(vg, cx, cy, r);
	nvgFillColor(vg, c);
	nvgFill(vg);
}

/// A small deterministic random (the grain, the motifs): the same each paint.
struct Rand {
	uint32_t s;
	explicit Rand(uint32_t seed) : s(seed) {}
	float next() {
		s = s * 1664525u + 1013904223u;
		return static_cast<float>((s >> 8) & 0xFFFFFF) / 16777216.f;
	}
	float in(float a, float b) { return a + (b - a) * next(); }
};

// --- the brand disc: N rings, the machine's age --------------------------------------------------
inline void brandDisc(NVGcontext* vg, float cx, float cy, float r, const Identity& id) {
	NVGcolor res = rgb(id.resin);
	if (id.full) {
		disc(vg, cx, cy, r, alpha(res, 0.18f));
	}
	if (id.rings == 0) {  // a guest: a seed
		nvgSave(vg);
		nvgTranslate(vg, cx, cy);
		nvgRotate(vg, -0.6f);
		nvgBeginPath(vg);
		nvgEllipse(vg, 0.f, 0.f, r * 0.55f, r * 0.85f);
		nvgFillColor(vg, res);
		nvgFill(vg);
		nvgRestore(vg);
		ring(vg, cx, cy, r, alpha(res, 0.45f), 1.f);
		return;
	}
	int n = id.rings;
	for (int k = 0; k < n; k++) {
		float rr = r * (k + 1) / static_cast<float>(n);
		ring(vg, cx, cy, rr, alpha(res, k == n - 1 ? 1.f : 0.75f), n > 5 ? 0.8f : 1.2f);
	}
	disc(vg, cx, cy, std::max(1.2f, r / (n * 2.2f)), res);
}

// --- the motifs of the title band (silhouettes, faint) ---------------------------------------------
inline void pines(NVGcontext* vg, float x0, float x1, float baseY, float hMin, float hMax, NVGcolor c, uint32_t seed, float pitch) {
	Rand r(seed);
	nvgBeginPath(vg);
	for (float x = x0 + r.in(0.f, pitch); x < x1; x += pitch * r.in(0.6f, 1.2f)) {
		float h = r.in(hMin, hMax), w = h * r.in(0.34f, 0.42f);
		for (int t = 0; t < 3; t++) {
			float ty = baseY - h * (t * 0.27f), tw = w * (1.f - t * 0.25f), th = h * 0.48f;
			nvgMoveTo(vg, x - tw / 2.f, ty);
			nvgLineTo(vg, x, ty - th);
			nvgLineTo(vg, x + tw / 2.f, ty);
			nvgClosePath(vg);
		}
	}
	nvgFillColor(vg, c);
	nvgFill(vg);
}
inline void leaf(NVGcontext* vg, float x, float y, float len, float angle, NVGcolor c, float wid = 0.4f) {
	nvgSave(vg);
	nvgTranslate(vg, x, y);
	nvgRotate(vg, angle);
	nvgBeginPath(vg);
	nvgMoveTo(vg, 0.f, 0.f);
	nvgBezierTo(vg, len * 0.25f, -len * wid, len * 0.75f, -len * wid * 0.8f, len, 0.f);
	nvgBezierTo(vg, len * 0.75f, len * wid * 0.8f, len * 0.25f, len * wid, 0.f, 0.f);
	nvgFillColor(vg, c);
	nvgFill(vg);
	nvgRestore(vg);
}
/// The motif of a module across its band, from x0 to x1 (the name is left clear).
inline void motif(NVGcontext* vg, const Identity& id, float x0, float x1, float h) {
	NVGcolor res = rgb(id.resin);
	Rand r(0xC3E5u + id.rings * 977u + id.motif * 131u);
	switch (id.motif) {
		case M_PINES:
			pines(vg, x0, x1, h + 1.f, 20.f, 30.f, alpha(res, 0.07f), 0xF0E2u, 95.f);
			break;
		case M_LEAVES:
			for (int i = 0; i < static_cast<int>((x1 - x0) / 7.f); i++)
				leaf(vg, r.in(x0, x1), r.in(-4.f, h + 2.f), r.in(8.f, 17.f), r.in(0.f, 6.28f), alpha(res, r.in(0.03f, 0.08f)));
			break;
		case M_ROOTS:
			for (int i = 0; i < 14; i++) {
				float x = r.in(x0, x1);
				nvgBeginPath(vg);
				nvgMoveTo(vg, x, h);
				nvgBezierTo(vg, x + r.in(-20.f, 20.f), h - 10.f, x + r.in(-30.f, 30.f), h - 18.f, x + r.in(-40.f, 40.f), r.in(2.f, 12.f));
				nvgStrokeColor(vg, alpha(res, 0.10f));
				nvgStrokeWidth(vg, r.in(0.8f, 2.f));
				nvgStroke(vg);
			}
			break;
		case M_DROPS:
			for (int i = 0; i < static_cast<int>((x1 - x0) / 22.f); i++) {
				float x = r.in(x0, x1), y = r.in(6.f, h - 6.f), s = r.in(1.5f, 3.5f);
				disc(vg, x, y, s, alpha(res, 0.10f));
			}
			break;
		case M_MIST:
			for (int k = 0; k < 4; k++) {
				nvgBeginPath(vg);
				float y = 8.f + k * 7.f;
				nvgMoveTo(vg, x0, y);
				for (float x = x0; x <= x1; x += 12.f)
					nvgLineTo(vg, x, y + 2.5f * std::sin(x * 0.02f + k));
				nvgStrokeColor(vg, alpha(res, 0.07f));
				nvgStrokeWidth(vg, 3.f);
				nvgStroke(vg);
			}
			break;
		case M_BOLT:
			for (int i = 0; i < 5; i++) {
				float x = r.in(x0, x1);
				nvgBeginPath(vg);
				nvgMoveTo(vg, x, 2.f);
				nvgLineTo(vg, x - 5.f, h * 0.5f);
				nvgLineTo(vg, x + 2.f, h * 0.5f);
				nvgLineTo(vg, x - 4.f, h - 2.f);
				nvgStrokeColor(vg, alpha(res, 0.12f));
				nvgStrokeWidth(vg, 1.4f);
				nvgStroke(vg);
			}
			break;
		case M_BIRDS:
			for (int i = 0; i < 9; i++) {
				float x = r.in(x0, x1), y = r.in(8.f, h - 8.f), s = r.in(4.f, 7.f);
				nvgBeginPath(vg);
				nvgMoveTo(vg, x - s, y);
				nvgQuadTo(vg, x - s / 2.f, y - s / 2.f, x, y);
				nvgQuadTo(vg, x + s / 2.f, y - s / 2.f, x + s, y);
				nvgStrokeColor(vg, alpha(res, 0.14f));
				nvgStrokeWidth(vg, 1.2f);
				nvgStroke(vg);
			}
			break;
		case M_WHEAT:
			for (float x = x0 + 8.f; x < x1; x += r.in(18.f, 30.f)) {
				vline(vg, x, h - 22.f, h, alpha(res, 0.08f));
				for (int k = 0; k < 4; k++)
					leaf(vg, x, h - 20.f + k * 4.f, 5.f, k % 2 ? -0.6f : -2.5f, alpha(res, 0.09f));
			}
			break;
		case M_BARK:
			for (int i = 0; i < static_cast<int>((x1 - x0) / 9.f); i++) {
				float x = r.in(x0, x1);
				vline(vg, x, r.in(0.f, h * 0.5f), r.in(h * 0.5f, h), alpha(res, 0.06f));
			}
			break;
		case M_SPORE:  // (v2-spore) spores bursting out of a few heads, the cry spreading
			for (int i = 0; i < 6; i++) {
				float cx = r.in(x0 + 20.f, x1 - 20.f), cy = r.in(h * 0.3f, h * 0.8f);
				disc(vg, cx, cy, r.in(2.5f, 4.f), alpha(res, 0.13f));
				for (int k = 0; k < 9; k++) {
					float a = r.in(0.f, 6.28f), d = r.in(6.f, 26.f);
					disc(vg, cx + d * std::cos(a), cy + d * 0.6f * std::sin(a), r.in(0.6f, 1.6f), alpha(res, 0.10f));
				}
			}
			break;
		case M_GIRDERS:  // (v2 FRICHE) saw-tooth roofs, a chimney, girders
			for (float x = x0 + 10.f; x < x1 - 30.f; x += r.in(60.f, 90.f)) {
				nvgBeginPath(vg);
				nvgMoveTo(vg, x, h - 2.f);
				for (int k = 0; k < 3; k++) {
					nvgLineTo(vg, x + k * 14.f + 14.f, h - 16.f);
					nvgLineTo(vg, x + k * 14.f + 14.f, h - 2.f);
				}
				nvgStrokeColor(vg, alpha(res, 0.10f));
				nvgStrokeWidth(vg, 1.2f);
				nvgStroke(vg);
				if (r.in(0.f, 1.f) < 0.4f)
					vline(vg, x + 50.f, r.in(2.f, 10.f), h - 2.f, alpha(res, 0.09f));
			}
			break;
		case M_POLLEN:  // (v3 POLLEN) grains of pollen drifting in a stream, a few spiked
			for (int i = 0; i < static_cast<int>((x1 - x0) / 9.f); i++) {
				float t = r.in(0.f, 1.f);
				float x = x0 + t * (x1 - x0), y = h * 0.5f + 0.32f * h * std::sin(t * 9.f + r.in(-0.4f, 0.4f)) + r.in(-5.f, 5.f);
				float s = r.in(0.8f, 2.6f);
				disc(vg, x, y, s, alpha(res, r.in(0.07f, 0.14f)));
				if (s > 2.1f)
					for (int k = 0; k < 6; k++) {
						float a = k * 1.047f;
						disc(vg, x + (s + 1.2f) * std::cos(a), y + (s + 1.2f) * std::sin(a), 0.5f, alpha(res, 0.10f));
					}
			}
			break;
		case M_VOICE:  // (v3 SOURCE) arcs of a voice from a few mouths
			for (int i = 0; i < 4; i++) {
				float cx = r.in(x0 + 10.f, x1 - 60.f), cy = r.in(h * 0.35f, h * 0.65f);
				for (int k = 1; k <= 5; k++) {
					nvgBeginPath(vg);
					nvgArc(vg, cx, cy, k * 6.f, -0.7f, 0.7f, NVG_CW);
					nvgStrokeColor(vg, alpha(res, 0.13f - 0.018f * k));
					nvgStrokeWidth(vg, 1.3f);
					nvgStroke(vg);
				}
			}
			break;
		case M_VINES:  // (v3 LIANE) two vines twisting across the band, a leaf here and there
			for (int v = 0; v < 2; v++) {
				float ph = r.in(0.f, 6.28f), amp = r.in(5.f, 9.f), per = r.in(46.f, 70.f);
				nvgBeginPath(vg);
				for (float x = x0; x <= x1; x += 4.f) {
					float y = h * 0.5f + amp * std::sin(ph + 6.283f * (x - x0) / per) * (v ? -1.f : 1.f);
					if (x == x0)
						nvgMoveTo(vg, x, y);
					else
						nvgLineTo(vg, x, y);
				}
				nvgStrokeColor(vg, alpha(res, 0.11f));
				nvgStrokeWidth(vg, 1.4f);
				nvgStroke(vg);
			}
			for (float x = x0 + 12.f; x < x1 - 8.f; x += r.in(30.f, 55.f))
				disc(vg, x, h * 0.5f + r.in(-8.f, 8.f), r.in(1.6f, 2.8f), alpha(res, 0.12f));
			break;
		case M_THORNS:  // (lot 0312 EPINE) bramble stems across the band, their thorns, a spark at a tip
			for (int v = 0; v < 3; v++) {
				float ph = r.in(0.f, 6.28f), amp = r.in(4.f, 8.f), per = r.in(60.f, 110.f), y0 = h * r.in(0.3f, 0.7f);
				nvgBeginPath(vg);
				for (float x = x0; x <= x1; x += 4.f) {
					float y = y0 + amp * std::sin(ph + 6.283f * (x - x0) / per);
					if (x == x0)
						nvgMoveTo(vg, x, y);
					else
						nvgLineTo(vg, x, y);
				}
				nvgStrokeColor(vg, alpha(res, 0.10f));
				nvgStrokeWidth(vg, 1.3f);
				nvgStroke(vg);
				for (float x = x0 + r.in(8.f, 20.f); x < x1 - 6.f; x += r.in(18.f, 34.f)) {
					float y = y0 + amp * std::sin(ph + 6.283f * (x - x0) / per);
					float side = r.in(0.f, 1.f) < 0.5f ? -1.f : 1.f;
					nvgBeginPath(vg);
					nvgMoveTo(vg, x - 2.f, y);
					nvgLineTo(vg, x + 2.f, y);
					nvgLineTo(vg, x + 1.f, y + side * 5.f);
					nvgClosePath(vg);
					nvgFillColor(vg, alpha(res, 0.12f));
					nvgFill(vg);
				}
			}
			for (float x = x0 + 30.f; x < x1 - 8.f; x += r.in(70.f, 120.f))
				disc(vg, x, h * r.in(0.25f, 0.75f), r.in(1.4f, 2.4f), alpha(res, 0.16f));
			break;
		case M_TRUNK:
		case M_GRID:
		case M_SEED:
		default:
			for (int k = 1; k <= 6; k++)
				ring(vg, x1 - 40.f, h * 0.5f, k * 9.f, alpha(res, 0.05f), 1.f);
			break;
	}
}

// --- the plate and its band -------------------------------------------------------------------------
/// The plate: the machine's wood, darker at the foot, a very faint grain.
inline void plate(NVGcontext* vg, float w, float h, const Identity& id) {
	nvgBeginPath(vg);
	nvgRect(vg, 0.f, 0.f, w, h);
	nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, 0.f, 0.f, h, rgb(id.wood0), rgb(id.wood1)));
	nvgFill(vg);
	Rand r(0x51EDu + id.rings);
	for (int i = 0; i < static_cast<int>(w / 9.f); i++) {
		float x = r.in(0.f, w), y0 = r.in(0.f, h), len = r.in(30.f, 120.f);
		vline(vg, x, y0, std::min(h, y0 + len), ink(r.in(0.012f, 0.025f)));
	}
}
/// The title band: the brand disc and the name, the tagline, the motif, a
/// hairline of resin under it. Returns where the band is free again (x).
/// `own`: a motif of the module's own, drawn instead of cernes::motif() (phase 2:
/// a module draws its motif in its own facade, no shared file touched).
inline float header(NVGcontext* vg, float w, const Identity& id, const char* tagline, float motifFrom = -1.f,
                    void (*own)(NVGcontext*, const Identity&, float x0, float x1, float h) = nullptr) {
	const float H = kHeaderH;
	nvgBeginPath(vg);
	nvgRect(vg, 0.f, 0.f, w, H);
	nvgFillColor(vg, nvgRGBA(0, 0, 0, 60));
	nvgFill(vg);
	float nameX = kMargin + 30.f;
	float nw = width(vg, id.name, kFontTitle, kTitleSpacing);
	float tagX = nameX + nw + 14.f;
	float tw = width(vg, tagline, kFontLabel, 0.4f, true);
	float free = tagX + tw + 18.f;
	nvgSave(vg);
	nvgIntersectScissor(vg, 0.f, 0.f, w, H);
	// The motif between the tagline and the tag (the right 300 px stay calm), fading at both ends.
	float m0 = motifFrom >= 0.f ? motifFrom : free, m1 = w - 300.f;
	if (m1 > m0 + 40.f) {
		nvgIntersectScissor(vg, m0, 0.f, m1 - m0, H);
		if (own)
			own(vg, id, m0, m1, H);
		else
			motif(vg, id, m0, m1, H);
	}
	nvgRestore(vg);
	brandDisc(vg, kMargin + 11.f, H / 2.f, 10.f, id);
	text(vg, nameX, H / 2.f + 1.f, id.name, kFontTitle, ink(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kTitleSpacing);
	text(vg, tagX, H / 2.f + 1.5f, tagline, kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.4f, true);
	hline(vg, 0.f, w, H - 0.5f, alpha(rgb(id.resin), 0.55f));
	return free;
}
/// A screen set in the plate: black-brown, a rim, a soft shade at its top.
inline void well(NVGcontext* vg, float x, float y, float w, float h, float r = 6.f) {
	rrect(vg, x - 1.f, y - 1.f, w + 2.f, h + 2.f, r + 1.f, rgb(kWellRim, 0.9f));
	rrect(vg, x, y, w, h, r, rgb(kWell));
	nvgBeginPath(vg);
	nvgRoundedRect(vg, x, y, w, h, r);
	nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, y, 0.f, y + 10.f, nvgRGBA(0, 0, 0, 90), nvgRGBA(0, 0, 0, 0)));
	nvgFill(vg);
}
/// A panel of the plate a little lighter (a strip, a group): no frame, a tint.
inline void zone(NVGcontext* vg, float x, float y, float w, float h, float r = 6.f, float a = 0.035f) {
	rrect(vg, x, y, w, h, r, ink(a));
}

// --- the pieces ------------------------------------------------------------------------------------
/// The knob: a cut trunk, seen from above. The bark (a dark edge), the cap
/// (wood, lit from above), the rings inside it: they light in `resin` from the
/// heart to the bark as the value grows, the last one lit in part (so the
/// value reads finely); the slit (cream) is the angle. `zero` (bipolar: 0.5)
/// is where the lit rings start: below it they light the other way.
inline void trunk(NVGcontext* vg, float cx, float cy, float r, float v, NVGcolor resin, float zero = 0.f, bool dimmed = false) {
	const float a0 = 0.75f * static_cast<float>(M_PI), a1 = 2.25f * static_cast<float>(M_PI);
	v = std::min(1.f, std::max(0.f, v));
	// A soft shadow under it, the bark.
	nvgBeginPath(vg);
	nvgCircle(vg, cx, cy + 1.2f, r + 0.6f);
	nvgFillColor(vg, nvgRGBA(0, 0, 0, 90));
	nvgFill(vg);
	disc(vg, cx, cy, r, rgb(kBark));
	// The cap.
	float cr = r - std::max(1.4f, r * 0.09f);
	nvgBeginPath(vg);
	nvgCircle(vg, cx, cy, cr);
	nvgFillPaint(vg, nvgRadialGradient(vg, cx - cr * 0.3f, cy - cr * 0.45f, cr * 0.1f, cr * 1.15f, rgb(kCapHi), rgb(kCapLo)));
	nvgFill(vg);
	// The rings: n of them, the heart free.
	int n = ringsOf(r);
	float inner = cr * 0.30f, outer = cr * 0.86f;
	float sw = std::max(1.2f, (outer - inner) / n * 0.42f);
	NVGcolor off = ink(dimmed ? 0.05f : 0.09f);
	NVGcolor on = dimmed ? alpha(resin, 0.45f) : resin;
	float span = std::fabs(v - zero);
	bool down = v < zero;
	float zeroAngle = a0 + (a1 - a0) * zero;
	for (int k = 0; k < n; k++) {
		float rr = inner + (outer - inner) * (k + 0.5f) / n;
		ring(vg, cx, cy, rr, off, sw);
		// The share of the value this ring holds (the inner ones first).
		float full = zero > 0.f ? 0.5f : 1.f;
		float lo = full * k / n, hi = full * (k + 1) / n;
		float part = span <= lo ? 0.f : span >= hi ? 1.f : (span - lo) / (hi - lo);
		if (part <= 0.001f)
			continue;
		nvgBeginPath(vg);
		if (part >= 0.999f && zero <= 0.f) {
			// A whole ring: the travel's arc only (the gap at the foot stays dark).
			nvgArc(vg, cx, cy, rr, a0, a1, NVG_CW);
		}
		else {
			float travel = (a1 - a0) * (zero > 0.f ? 0.5f : 1.f) * part;
			if (down)
				nvgArc(vg, cx, cy, rr, zeroAngle - travel, zeroAngle, NVG_CW);
			else
				nvgArc(vg, cx, cy, rr, zeroAngle, zeroAngle + travel, NVG_CW);
		}
		nvgStrokeColor(vg, on);
		nvgStrokeWidth(vg, sw);
		nvgLineCap(vg, NVG_ROUND);
		nvgStroke(vg);
		nvgLineCap(vg, NVG_BUTT);
	}
	// The slit: from the heart to the bark, cream on a dark line.
	float a = a0 + (a1 - a0) * v;
	float ca = std::cos(a), sa = std::sin(a);
	for (int pass = 0; pass < 2; pass++) {
		nvgBeginPath(vg);
		nvgMoveTo(vg, cx + ca * cr * 0.12f, cy + sa * cr * 0.12f);
		nvgLineTo(vg, cx + ca * (r - 0.5f), cy + sa * (r - 0.5f));
		nvgStrokeColor(vg, pass == 0 ? nvgRGBA(0, 0, 0, 170) : ink(dimmed ? 0.5f : 1.f));
		nvgStrokeWidth(vg, pass == 0 ? std::max(3.f, r * 0.2f) : std::max(1.5f, r * 0.1f));
		nvgLineCap(vg, NVG_ROUND);
		nvgStroke(vg);
	}
	nvgLineCap(vg, NVG_BUTT);
	disc(vg, cx, cy, std::max(1.4f, cr * 0.13f), rgb(kCapLo));
}

/// A jack: a warm steel nut and its hole. An output: two fine rings of resin round it (CERNES's only sign).
inline void jack(NVGcontext* vg, float cx, float cy, float R, bool output, NVGcolor resin) {
	if (output) {
		ring(vg, cx, cy, R + 0.2f, alpha(resin, 0.95f), 1.2f);
		ring(vg, cx, cy, R - 2.6f, alpha(resin, 0.55f), 1.f);
	}
	float nr = output ? R - 4.4f : R - 1.5f;
	nvgBeginPath(vg);
	nvgCircle(vg, cx, cy + 0.8f, nr + 0.4f);
	nvgFillColor(vg, nvgRGBA(0, 0, 0, 110));
	nvgFill(vg);
	nvgBeginPath(vg);
	nvgCircle(vg, cx, cy, nr);
	nvgFillPaint(vg, nvgLinearGradient(vg, cx, cy - nr, cx, cy + nr, nvgRGB(0xCF, 0xC6, 0xB6), nvgRGB(0x6E, 0x66, 0x5A)));
	nvgFill(vg);
	disc(vg, cx, cy, nr * 0.72f, nvgRGB(0x3A, 0x34, 0x2C));
	disc(vg, cx, cy, nr * 0.52f, nvgRGB(0x07, 0x06, 0x05));
}

/// A light: a small ring, full when lit (with a faint halo).
inline void light(NVGcontext* vg, float cx, float cy, bool on, NVGcolor c, float r = 3.5f) {
	if (on) {
		nvgBeginPath(vg);
		nvgCircle(vg, cx, cy, r * 2.4f);
		nvgFillPaint(vg, nvgRadialGradient(vg, cx, cy, r * 0.6f, r * 2.4f, alpha(c, 0.45f), alpha(c, 0.f)));
		nvgFill(vg);
		disc(vg, cx, cy, r, c);
	}
	else
		ring(vg, cx, cy, r - 0.5f, ink(0.30f), 1.f);
}

/// A key: rounded, a key of wood at rest, the colour when lit. Its word (or
/// nothing) inside, in cream / the dark wood when lit.
inline void key(NVGcontext* vg, float x, float y, float w, float h, bool lit, NVGcolor litColor, const char* word = nullptr,
                float size = kFontLabel, bool off = false) {
	rrect(vg, x, y + 1.f, w, h, 4.f, nvgRGBA(0, 0, 0, 80));
	if (lit)
		rrect(vg, x, y, w, h, 4.f, litColor);
	else {
		nvgBeginPath(vg);
		nvgRoundedRect(vg, x, y, w, h, 4.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, y, 0.f, y + h, rgb(0x342A20), rgb(kKey)));
		nvgFill(vg);
		rstroke(vg, x, y, w, h, 4.f, rgb(kKeyLine, off ? 0.5f : 1.f), 1.f);
	}
	if (word)
		text(vg, x + w / 2.f, y + h / 2.f + 0.5f, word, size, lit ? rgb(0x15100B) : (off ? faint() : ink()), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

/// A step as a disc: its size the velocity, its colour the track's; an empty
/// step a fine circle (a beat a little brighter); past the length, a dot.
inline void stepDisc(NVGcontext* vg, float cx, float cy, float maxR, int state, float vel01, NVGcolor c, bool beat, bool in) {
	if (!in) {
		disc(vg, cx, cy, 1.4f, ink(0.10f));
		return;
	}
	if (state == 0) {
		ring(vg, cx, cy, maxR * 0.55f, ink(beat ? 0.20f : 0.10f), 1.f);
		return;
	}
	float r = maxR * (0.42f + 0.58f * std::min(1.f, std::max(0.f, vel01)));
	disc(vg, cx, cy, r, c);
}

/// A meter: a slot, the level from the foot, the resin turning cream near the top.
inline void meterV(NVGcontext* vg, float x, float y, float w, float h, float level01, NVGcolor c) {
	rrect(vg, x, y, w, h, w / 2.f, nvgRGBA(0, 0, 0, 120));
	float lv = std::min(1.f, std::max(0.f, level01));
	if (lv <= 0.001f)
		return;
	nvgBeginPath(vg);
	nvgRoundedRect(vg, x, y + h * (1.f - lv), w, h * lv, w / 2.f);
	nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, y + h, 0.f, y, alpha(c, 0.75f), lv > 0.85f ? ink() : c));
	nvgFill(vg);
}

}  // namespace cernes
