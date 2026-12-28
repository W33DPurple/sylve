// (2026-11-19, CERNES phase 2, lot invites) The panel of the guests in the
// CERNES look: see InstrumentPanel.hpp. The numbers: core/cernes/GuestGeom.hpp;
// the drawings: facades/CernesDraw.hpp; the widgets: facades/Look.hpp. The
// band's motif of each guest is drawn here (cernes::header's `own`: no shared
// file touched): a seed with its sign.
#include "InstrumentPanel.hpp"
#include "BankMenu.hpp"
#include "FbCache.hpp"
#include "StepClipMenu.hpp"
#include "TextWrap.hpp"  // (2026-11-19, fix5 panneaux)
#include "../facades/Look.hpp"
#include "cernes/GuestGeom.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

namespace G = cernes::guestGeom;
using cernes::alpha;

// --- the motifs of the guests' bands: a seed with each one's sign --------------------------------

/// Chords: triads, three seeds stacked, rising and falling like a progression.
void motifChords(NVGcontext* vg, NVGcolor c, float x0, float x1, float h, cernes::Rand& r) {
	int k = 0;
	for (float x = x0 + 10.f; x < x1 - 4.f; x += 17.f, k++) {
		float base = h * 0.72f - 5.f * std::sin(k * 0.9f);
		for (int v = 0; v < 3; v++) {
			nvgSave(vg);
			nvgTranslate(vg, x, base - v * 7.f);
			nvgRotate(vg, -0.6f);
			nvgBeginPath(vg);
			nvgEllipse(vg, 0.f, 0.f, 2.2f, 3.4f);
			nvgFillColor(vg, alpha(c, r.in(0.10f, 0.18f)));
			nvgFill(vg);
			nvgRestore(vg);
		}
	}
}
/// Knobs: little cut trunks, each with its slit at another angle.
void motifKnobs(NVGcontext* vg, NVGcolor c, float x0, float x1, float h, cernes::Rand& r) {
	for (float x = x0 + 12.f; x < x1 - 6.f; x += 22.f) {
		float y = h * 0.5f + r.in(-3.f, 3.f), R = 7.f;
		cernes::ring(vg, x, y, R, alpha(c, 0.16f), 1.2f);
		cernes::ring(vg, x, y, R * 0.55f, alpha(c, 0.10f), 1.f);
		float a = r.in(-3.9f, 0.8f);
		nvgBeginPath(vg);
		nvgMoveTo(vg, x, y);
		nvgLineTo(vg, x + std::cos(a) * R, y + std::sin(a) * R);
		nvgStrokeColor(vg, alpha(c, 0.22f));
		nvgStrokeWidth(vg, 1.4f);
		nvgStroke(vg);
	}
}
/// Turing: the shift register, a row of bits (full = 1, a ring = 0) in two lines.
void motifTuring(NVGcontext* vg, NVGcolor c, float x0, float x1, float h, cernes::Rand& r) {
	for (int line = 0; line < 2; line++) {
		float y = h * 0.36f + line * 11.f;
		for (float x = x0 + 8.f + line * 4.f; x < x1 - 4.f; x += 9.f) {
			if (r.next() < 0.5f)
				cernes::rrect(vg, x - 2.5f, y - 2.5f, 5.f, 5.f, 1.f, alpha(c, 0.16f));
			else
				cernes::rstroke(vg, x - 2.5f, y - 2.5f, 5.f, 5.f, 1.f, alpha(c, 0.12f), 1.f);
		}
	}
}
/// Keys: a short keyboard, its black keys, seen from above.
void motifKeys(NVGcontext* vg, NVGcolor c, float x0, float x1, float h, cernes::Rand&) {
	const float kw = 8.f, top = 9.f, bottom = h - 6.f;
	int k = 0;
	for (float x = x0 + 6.f; x + kw < x1 - 2.f; x += kw, k++) {
		cernes::rstroke(vg, x, top, kw, bottom - top, 1.f, alpha(c, 0.12f), 1.f);
		int n = k % 7;
		if (n != 2 && n != 6 && x + kw + 3.f < x1 - 2.f)
			cernes::rrect(vg, x + kw - 2.5f, top, 5.f, (bottom - top) * 0.58f, 1.f, alpha(c, 0.16f));
	}
}
/// Grain: a sound cut into grains, scattered along its envelope.
void motifGrain(NVGcontext* vg, NVGcolor c, float x0, float x1, float h, cernes::Rand& r) {
	int n = static_cast<int>((x1 - x0) / 3.f);
	for (int i = 0; i < n; i++) {
		float x = r.in(x0 + 4.f, x1 - 4.f);
		float env = std::fabs(std::sin((x - x0) * 0.045f)) * (h * 0.32f) + 2.f;
		float y = h * 0.5f + r.in(-env, env);
		nvgSave(vg);
		nvgTranslate(vg, x, y);
		nvgRotate(vg, r.in(0.f, 3.14f));
		nvgBeginPath(vg);
		nvgEllipse(vg, 0.f, 0.f, 0.9f, r.in(1.4f, 2.6f));
		nvgFillColor(vg, alpha(c, r.in(0.10f, 0.20f)));
		nvgFill(vg);
		nvgRestore(vg);
	}
}
/// Keybed: a long keyboard along the foot of the band, thin keys.
void motifKeybed(NVGcontext* vg, NVGcolor c, float x0, float x1, float h, cernes::Rand&) {
	const float kw = 5.f, top = h * 0.40f, bottom = h - 3.f;
	cernes::hline(vg, x0 + 4.f, x1 - 2.f, top, alpha(c, 0.14f));
	int k = 0;
	for (float x = x0 + 4.f; x < x1 - 2.f; x += kw, k++) {
		cernes::vline(vg, x, top, bottom, alpha(c, 0.10f));
		int n = k % 7;
		if (n != 2 && n != 6)
			cernes::rrect(vg, x + kw - 1.6f, top, 3.2f, (bottom - top) * 0.55f, 0.8f, alpha(c, 0.16f));
	}
}
/// Steps: a staircase, the steps of a lane rising and falling.
void motifSteps(NVGcontext* vg, NVGcolor c, float x0, float x1, float h, cernes::Rand& r) {
	nvgBeginPath(vg);
	float y = h * 0.6f;
	nvgMoveTo(vg, x0 + 4.f, y);
	for (float x = x0 + 4.f; x < x1 - 4.f; x += 10.f) {
		nvgLineTo(vg, x, y);
		y = std::min(h - 6.f, std::max(8.f, y + r.in(-7.f, 7.f)));
		nvgLineTo(vg, x, y);
		cernes::disc(vg, x + 5.f, y, 1.6f, alpha(c, 0.18f));
	}
	nvgStrokeColor(vg, alpha(c, 0.14f));
	nvgStrokeWidth(vg, 1.3f);
	nvgStroke(vg);
}
/// Chance: dice, their pips, tumbling.
void motifChance(NVGcontext* vg, NVGcolor c, float x0, float x1, float h, cernes::Rand& r) {
	static const float kPip[7][6][2] = {
		{}, {{0, 0}}, {{-1, -1}, {1, 1}}, {{-1, -1}, {0, 0}, {1, 1}}, {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}},
		{{-1, -1}, {1, -1}, {0, 0}, {-1, 1}, {1, 1}}, {{-1, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {1, 1}}};
	for (float x = x0 + 14.f; x < x1 - 10.f; x += 26.f) {
		int face = 1 + static_cast<int>(r.next() * 6.f) % 6;
		float y = h * 0.5f + r.in(-3.f, 3.f), s = 7.f;
		nvgSave(vg);
		nvgTranslate(vg, x, y);
		nvgRotate(vg, r.in(-0.5f, 0.5f));
		cernes::rstroke(vg, -s, -s, 2.f * s, 2.f * s, 2.5f, alpha(c, 0.16f), 1.1f);
		for (int p = 0; p < face; p++)
			cernes::disc(vg, kPip[face][p][0] * s * 0.5f, kPip[face][p][1] * s * 0.5f, 1.2f, alpha(c, 0.22f));
		nvgRestore(vg);
	}
}
/// A house module: seeds.
void motifSeeds(NVGcontext* vg, NVGcolor c, float x0, float x1, float h, cernes::Rand& r) {
	for (float x = x0 + 10.f; x < x1 - 6.f; x += r.in(12.f, 20.f)) {
		nvgSave(vg);
		nvgTranslate(vg, x, r.in(10.f, h - 10.f));
		nvgRotate(vg, r.in(-1.2f, 0.2f));
		nvgBeginPath(vg);
		nvgEllipse(vg, 0.f, 0.f, 2.f, 3.4f);
		nvgFillColor(vg, alpha(c, 0.12f));
		nvgFill(vg);
		nvgRestore(vg);
	}
}

/// The motif of guest `look` between x0 and x1 of the band, fading at its left end.
void guestMotif(NVGcontext* vg, int look, NVGcolor c, float x0, float x1, float h) {
	cernes::Rand r(0x5EEDu + static_cast<uint32_t>(look + 1) * 7919u);
	switch (look) {
		case cernes::kIdChords: motifChords(vg, c, x0, x1, h, r); break;
		case cernes::kIdKnobs: motifKnobs(vg, c, x0, x1, h, r); break;
		case cernes::kIdTuring: motifTuring(vg, c, x0, x1, h, r); break;
		case cernes::kIdKeys: motifKeys(vg, c, x0, x1, h, r); break;
		case cernes::kIdGrain: motifGrain(vg, c, x0, x1, h, r); break;
		case cernes::kIdKeybed: motifKeybed(vg, c, x0, x1, h, r); break;
		case cernes::kIdSteps: motifSteps(vg, c, x0, x1, h, r); break;
		case cernes::kIdChance: motifChance(vg, c, x0, x1, h, r); break;
		default: motifSeeds(vg, c, x0, x1, h, r); break;
	}
}

/// The identity of a panel: its guest's, or (a house module) its colour as the resin.
cernes::Identity identityOf(const PanelSpec& s) {
	if (s.look >= 0 && s.look < cernes::kIdentityCount)
		return cernes::kIdentities[s.look];
	return cernes::Identity{"", s.title, 0, false, s.rgb, 0x1A1612, 0x0F0C0A, cernes::M_SEED};
}

/// The band of a guest: the seed and the name (22 px, smaller only when the
/// panel is too narrow for it), the motif after it, the resin's hairline.
void guestBand(NVGcontext* vg, float w, const cernes::Identity& id, int look) {
	using namespace cernes;
	const float H = kHeaderH;
	nvgBeginPath(vg);
	nvgRect(vg, 0.f, 0.f, w, H);
	nvgFillColor(vg, nvgRGBA(0, 0, 0, 60));
	nvgFill(vg);
	const float nameX = kMargin + 30.f;
	float size = kFontTitle, spacing = kTitleSpacing;
	while (size > 14.f && nameX + width(vg, id.name, size, spacing) > w - 10.f) {
		size -= 1.f;
		spacing = std::max(0.8f, spacing - 0.3f);
	}
	float nw = width(vg, id.name, size, spacing);
	float m0 = nameX + nw + 12.f, m1 = w - 6.f;
	if (m1 > m0 + 24.f) {
		nvgSave(vg);
		nvgIntersectScissor(vg, m0, 0.f, m1 - m0, H);
		guestMotif(vg, look, rgb(id.resin), m0, m1, H);
		// The motif fades in after the name.
		nvgBeginPath(vg);
		nvgRect(vg, m0, 0.f, 18.f, H);
		nvgFillPaint(vg, nvgLinearGradient(vg, m0, 0.f, m0 + 18.f, 0.f, rgb(id.wood0), alpha(rgb(id.wood0), 0.f)));
		nvgFill(vg);
		nvgRestore(vg);
	}
	brandDisc(vg, kMargin + 11.f, H / 2.f, 10.f, id);
	text(vg, nameX, H / 2.f + 1.f, id.name, size, ink(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, spacing);
	hline(vg, 0.f, w, H - 0.5f, alpha(rgb(id.resin), 0.55f));
}

/// Words wrapped in the CERNES face (Medium), from (x, y) top, `w` wide; returns the height.
float paragraph(NVGcontext* vg, float x, float y, float w, const char* s, float size, NVGcolor c) {
	std::shared_ptr<window::Font> f = look::font(look::CERNES, true);
	if (!f || f->handle < 0 || !s)
		return 0.f;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, 0.f);
	nvgTextLineHeight(vg, 1.18f);
	nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
	float b[4];
	nvgTextBoxBounds(vg, x, y, w, s, nullptr, b);
	nvgFillColor(vg, c);
	nvgTextBox(vg, x, y, w, s, nullptr);
	return b[3] - b[1];
}

/// The screen of a guest: the line of the Push, the status in big and its
/// second part, the mirror of the pads (a demo in the browser). Painted into
/// its framebuffer again only when one of these changes; lit from inside
/// (drawLayer 1).
struct GuestScreen : widget::Widget {
	InstrumentPanel* panel = nullptr;
	cernes::Identity id{};
	facade::FbCache cache{1.f / 30.f};
	char host[16] = "";

	Instrument* inst() const { return panel ? panel->inst : nullptr; }

	void step() override {
		core::PaintSig g;
		if (Instrument* in = inst()) {
			const std::memory_order r = std::memory_order_relaxed;
			g.addBool(in->focused.load(r));
			g.addInt(in->rowSlot.load(r));
			g.add(static_cast<uint32_t>(in->guestOf.load(r)));
			g.add(static_cast<uint32_t>(in->twinHost.load(r)));
			g.addBool(in->voiceOn());
			g.addText(in->panelStatus());
			const core::Canvas& cv = in->frontCanvas();
			for (int i = 0; i < push::kPadRows * push::kPadCols; i++)
				g.addInt(static_cast<int>(cv.pads[i].color));
		}
		cache.step(this, g.h);
		widget::Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!inst())
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && inst() && !cache.draw(args))
			paint(args);
		widget::Widget::drawLayer(args, layer);
	}

	/// The line of the Push: whose guest it is, its button, the pads.
	void pushLine(char* out, size_t n, bool& lit, bool& hosted) const {
		Instrument* in = inst();
		lit = in && in->focused.load(std::memory_order_relaxed);
		hosted = false;
		if (!in) {
			std::snprintf(out, n, "PUSH");
			return;
		}
		int64_t h = in->guestOf.load(std::memory_order_relaxed);
		if (h < 0)
			h = in->twinHost.load(std::memory_order_relaxed);
		if (h >= 0) {
			// A guest (core/Guests.hpp), a twin or a Knobs: In / Out of its machine, named.
			const char* hostName = nullptr;
			core::Registry::get().forEach([&](Instrument* o) {
				if (o->id == h)
					hostName = o->pushName();
			});
			std::snprintf(out, n, "GUEST OF %.8s", hostName ? hostName : "?");
			hosted = true;
			return;
		}
		int slot = in->rowSlot.load(std::memory_order_relaxed);
		if (lit)
			std::snprintf(out, n, "ON THE PUSH");
		else if (slot < 0)
			std::snprintf(out, n, "ADD PUSH CORE");
		else if (slot < core::kSlotPage)
			std::snprintf(out, n, "PUSH %d", slot + 1);
		else
			std::snprintf(out, n, "PUSH %d  \xC2\xB7  PAGE 2", slot - core::kSlotPage + 1);
	}

	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const float w = box.size.x, h = box.size.y;
		const NVGcolor res = rgb(id.resin);
		Instrument* in = inst();
		G::Mirror mr = G::mirrorIn(w, h);

		// The line of the Push, and the voice (or CV) at its right.
		char line[48];
		bool lit = false, hosted = false;
		pushLine(line, sizeof(line), lit, hosted);
		light(vg, G::kPad + 3.5f, G::kLineY, lit || hosted, res, 3.5f);
		float rightW = 0.f;
		if (panel && panel->spec.voiced) {
			bool on = !in || in->voiceOn();
			const char* v = on ? "VOICE" : "VOICE OFF";
			rightW = width(vg, v, kFontSection, kSectionSpacing) + 16.f;
			float vx = (mr.shown() && w >= G::kWideScreen ? mr.x - 10.f : w - G::kPad);
			text(vg, vx, G::kLineY + 0.5f, v, kFontSection, on ? res : faint(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, kSectionSpacing);
			light(vg, vx - rightW + 8.f, G::kLineY, on, res, 3.f);
		}
		float lineMax = (w >= G::kWideScreen && mr.shown() ? mr.textW : w - 2.f * G::kPad) - rightW - 14.f;
		textCut(vg, G::kPad + 12.f, G::kLineY + 0.5f, line, kFontLabel, lit || hosted ? res : dim(), lineMax);

		// The status: in big, then its second part.
		std::string status = in ? in->panelStatus() : (panel && panel->spec.demo ? panel->spec.demo : "");
		std::string big, small;
		if (panel)
			panel->screenLines(status, big, small);
		if (in && panel && panel->spec.voiced && !in->voiceOn())
			small = "voice off: CV and gates only";
		float tw = mr.shown() ? mr.textW : w - 2.f * G::kPad;
		textCut(vg, G::kPad, G::kBigY, big.c_str(), kFontBig, ink(), tw);
		textCut(vg, G::kPad, G::kSmallY, small.c_str(), kFontScreen, dim(), tw, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);

		// The mirror of the pads: what it lights on the Push (row 0 at the bottom, as on the device).
		if (!mr.shown())
			return;
		const core::Canvas* cv = in ? &in->frontCanvas() : nullptr;
		Rand demo(0xD3A0u + static_cast<uint32_t>(id.resin & 0xFFFF));
		const float s = mr.cell, gap = std::max(1.f, s * 0.14f);
		rrect(vg, mr.x - 4.f, mr.y - 4.f, 8.f * s + 8.f - gap, 8.f * s + 8.f - gap, 4.f, ink(0.03f));
		for (int r = 0; r < push::kPadRows; r++)
			for (int c = 0; c < push::kPadCols; c++) {
				NVGcolor col = ink(0.06f);
				if (cv) {
					const push::PadState& p = cv->pads[r * push::kPadCols + c];
					if (p.color != push::PushColor::Off) {
						col = rgb(push::paletteRgb(p.color));
						if (!lit)
							col = mix(col, rgb(kWell), 0.35f);
					}
				}
				else {
					float v = demo.next();
					if (v < 0.42f)
						col = alpha(res, 0.35f + v);
				}
				rrect(vg, mr.x + c * s, mr.y + (7 - r) * s, s - gap, s - gap, std::min(2.f, s * 0.2f), col);
			}
	}
};

}  // namespace

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------
InstrumentPanel::InstrumentPanel(Instrument* module, int hp, PanelSpec s)
	: inst(module), spec(std::move(s)) {
	setModule(module);
	const float w = RACK_GRID_WIDTH * hp;
	box.size = Vec(w, RACK_GRID_HEIGHT);
	const cernes::Identity id = identityOf(spec);
	look::Scope scope(look::chromeOf(id));

	std::vector<G::GroupIn> in;
	for (const JackGroup& g : spec.groups)
		in.push_back(G::GroupIn{static_cast<int>(g.jacks.size()), g.cols});
	const G::Layout L = G::layout(w, in);

	// What does not move, once: the wood, the band, the screen's well, the
	// groups' titles, the jacks' labels.
	look::addPlate(this, [this, id, L, w](NVGcontext* vg) {
		using namespace cernes;
		plate(vg, w, kPanelH, id);
		guestBand(vg, w, id, spec.look);
		well(vg, L.screenX, L.screenY, L.screenW, std::max(G::kScreenMinH, L.screenH));
		size_t k = 0;
		for (size_t gi = 0; gi < spec.groups.size() && gi < L.groups.size(); gi++) {
			const G::GroupAt& g = L.groups[gi];
			sectionCentered(vg, g.x0, g.x1, g.titleY, spec.groups[gi].title);
			float room = (g.x1 - g.x0) / g.cols + 2.f;
			for (const JackSpec& j : spec.groups[gi].jacks) {
				if (k >= L.jacks.size())
					break;
				const G::JackAt& p = L.jacks[k++];
				textCut(vg, p.x, p.y - G::kLabelDy, j.label, kFontLabel, j.input ? ink() : dim(), room,
				        NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			}
		}
	});

	auto* screen = new GuestScreen;
	screen->panel = this;
	screen->id = id;
	screen->box.pos = Vec(L.screenX, L.screenY);
	screen->box.size = Vec(L.screenW, std::max(G::kScreenMinH, L.screenH));
	addChild(screen);

	size_t k = 0;
	const NVGcolor res = cernes::rgb(id.resin);
	for (const JackGroup& g : spec.groups)
		for (const JackSpec& j : g.jacks) {
			if (k >= L.jacks.size())
				break;
			const G::JackAt& p = L.jacks[k++];
			look::addJack(this, Vec(p.x, p.y), j.id, !j.input, res);
		}
}

void InstrumentPanel::screenLines(const std::string& status, std::string& big, std::string& small) const {
	// At the first double space, else after "name: " ("SH-101: 8/8 mapped": "SH-101", "8/8 mapped").
	size_t cut = status.find("  ");
	size_t skip = 2;
	if (cut == std::string::npos) {
		cut = status.find(": ");
		if (cut != std::string::npos && cut + 2 < status.size()) {
			big = status.substr(0, cut);
			small = status.substr(cut + 2);
			return;
		}
		big = status;
		small.clear();
		return;
	}
	big = status.substr(0, cut);
	size_t from = status.find_first_not_of(' ', cut + skip - 1);
	small = from == std::string::npos ? std::string() : status.substr(from);
}

// ---------------------------------------------------------------------------
// Step and drawing: in CERNES, with the guest's chrome (look::Scope)
// ---------------------------------------------------------------------------
void InstrumentPanel::step() {
	look::Scope scope(look::chromeOf(identityOf(spec)));
	look::makeRoom(this, roomMade_);
	ModuleWidget::step();
}

void InstrumentPanel::draw(const DrawArgs& args) {
	look::Scope scope(look::chromeOf(identityOf(spec)));
	ModuleWidget::draw(args);
}

void InstrumentPanel::drawLayer(const DrawArgs& args, int layer) {
	look::Scope scope(look::chromeOf(identityOf(spec)));
	ModuleWidget::drawLayer(args, layer);
	if (layer != 1 || !showHelp)
		return;
	// How to play, laid over the screen and the jacks (the menu's "Show help on the panel").
	using namespace cernes;
	NVGcontext* vg = args.vg;
	const cernes::Identity id = identityOf(spec);
	const float w = box.size.x, x = kMargin, y = kTop, ww = w - 2.f * kMargin, hh = kBottom - kTop;
	rrect(vg, x - 1.f, y - 1.f, ww + 2.f, hh + 2.f, 7.f, rgb(id.resin, 0.7f));
	rrect(vg, x, y, ww, hh, 6.f, rgb(kWell, 0.97f));
	section(vg, x + 10.f, y + 14.f, "HOW TO PLAY", x + ww - 10.f, rgb(id.resin));
	nvgSave(vg);
	nvgIntersectScissor(vg, x, y + 24.f, ww, hh - 44.f);
	float ty = y + 28.f;
	for (const char* para : spec.help) {
		disc(vg, x + 12.f, ty + 6.5f, 2.f, rgb(id.resin));
		ty += paragraph(vg, x + 20.f, ty, ww - 30.f, para, kFontLabel, ink()) + 6.f;
	}
	nvgRestore(vg);
	text(vg, x + ww / 2.f, y + hh - 10.f, "right-click \xC2\xB7 Show help on the panel: closes", kFontSection, faint(),
	     NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

// ---------------------------------------------------------------------------
// The menu
// ---------------------------------------------------------------------------
void InstrumentPanel::appendContextMenu(Menu* menu) {
	menu->addChild(new MenuSeparator);
#ifndef PUSHRACK_APP  // the application: the same words on the panel, below, not in a menu
	menu->addChild(createSubmenuItem("How to play", "", [this](Menu* sub) {
		// (2026-11-19, fix5 panneaux) in lines: a MenuLabel never wraps
		auto wrapped = [sub](const char* t) {
			for (const std::string& line : core::wrapText(t))
				sub->addChild(createMenuLabel(line));
		};
		wrapped(spec.tagline);
		for (const char* para : spec.help) {
			sub->addChild(new MenuSeparator);
			wrapped(para);
		}
		sub->addChild(new MenuSeparator);
		wrapped(spec.patchHint);
	}));
#endif
	menu->addChild(createBoolPtrMenuItem("Show help on the panel", "", &showHelp));
	if (inst && spec.voiced) {
		Instrument* m = inst;
		menu->addChild(createBoolMenuItem("Built-in voice", "",
			[m]() { return m->voiceOn(); },
			[m](bool v) { m->voiceEnabled.store(v, std::memory_order_relaxed); }));
	}
	bankmenu::appendBankMenu(menu, inst);  // (2026-11-04) save with a name, rename, delete
	stepclipmenu::appendStepClipMenu(menu, inst);  // (2026-11-04) the steps into another machine
}
