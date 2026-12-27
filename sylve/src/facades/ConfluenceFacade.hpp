#pragma once
// The panel of CONFLUENCE in the rack (instruments/Confluence.cpp includes this file after the
// module): what is on each deck, where it is, and the jacks. In Sylve the machine is played on its
// own page (app/ui/Decks.cpp), which takes the place of this panel. CERNES look (facades/Look.hpp).
#include "Facade.hpp"
#include "Look.hpp"

namespace {

constexpr float kCfW = 36.f * 15.f;
inline const cernes::Identity& confluenceId() { return cernes::identity(cernes::identityOf("Confluence")); }

struct ConfluenceView : widget::Widget {
	Confluence* module = nullptr;
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module) paint(args.vg);
	}
	void draw(const DrawArgs& args) override {
		if (!module) paint(args.vg);
	}
	void paint(NVGcontext* vg) {
		using namespace cernes;
		static const uint32_t hue[confluence::kDecks] = {0x60D0E0, 0xE8B050, 0x70D890, 0xE070C0};
		const confluence::View v = module ? module->table.look() : confluence::View();
		const float h = box.size.y / confluence::kDecks;
		for (int d = 0; d < confluence::kDecks; d++) {
			const confluence::DeckView& k = v.deck[d];
			const float y = h * d;
			const NVGcolor c = rgb(hue[d], k.playing || !module ? 1.f : 0.55f);
			text(vg, 14.f, y + h * 0.5f, d == 0 ? "A" : d == 1 ? "B" : d == 2 ? "C" : "D", 26.f, c, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			const std::string name = module && k.loaded ? module->title(d) : "";
			text(vg, 44.f, y + h * 0.36f, name.empty() ? "empty" : name.c_str(), 13.f, name.empty() ? dim() : c, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			if (!k.loaded) continue;
			text(vg, 44.f, y + h * 0.68f, string::f("%.2f BPM   %d:%02d%s%s", k.bpm, int(k.pos) / 60, std::max(0, int(k.pos) % 60), k.loop ? "   LOOP" : "", k.leads ? "   LEADS" : "").c_str(), 11.f, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			const float w = box.size.x - 330.f, x = 316.f, m = std::min(1.f, k.peak);
			nvgBeginPath(vg), nvgRect(vg, x, y + h * 0.42f, w, h * 0.16f), nvgFillColor(vg, rgb(hue[d], 0.15f)), nvgFill(vg);
			nvgBeginPath(vg), nvgRect(vg, x, y + h * 0.42f, w * m, h * 0.16f), nvgFillColor(vg, c), nvgFill(vg);
		}
	}
};

struct ConfluenceWidget : ModuleWidget {
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(confluenceId());
		return c;
	}
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
	}
	ConfluenceWidget(Confluence* module) {
		setModule(module);
		box.size = Vec(kCfW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		static constexpr float kY = 326.f, kLabel = 304.f;
		auto at = [](int i) { return cernes::kMargin + 26.f + i * (kCfW - 2.f * cernes::kMargin - 52.f) / 11.f; };
		look::addPlate(this, [at](NVGcontext* vg) {
			using namespace cernes;
			plate(vg, kCfW, kPanelH, confluenceId());
			header(vg, kCfW, confluenceId(), "four decks and their mixer");
			well(vg, kMargin, kTop, kCfW - 2.f * kMargin, 240.f, 8.f);
			static const char* const n[12] = {"OUT L", "OUT R", "CUE L", "CUE R", "A L", "A R", "B L", "B R", "C L", "C R", "D L", "D R"};
			for (int i = 0; i < 12; i++) text(vg, at(i), kLabel, n[i], kFontSection, i < 2 ? rgb(confluenceId().resin) : dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		});
		ConfluenceView* v = new ConfluenceView;
		v->module = module;
		v->box = math::Rect(Vec(cernes::kMargin, cernes::kTop), Vec(kCfW - 2.f * cernes::kMargin, 240.f));
		addChild(v);
		look::addTag(this, module, Vec(kCfW - cernes::kMargin - 200.f, 10.f), 200.f);
		for (int i = 0; i < 12; i++) look::addJack(this, Vec(at(i), kY), Confluence::L_OUTPUT + i, true);
	}
};

}  // namespace
