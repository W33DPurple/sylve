#pragma once
// The front panel of a hardware machine on its Push instrument module.
//
// The machines (303, TR-1000, Metropolis, Minimoog, Juno-106) do not use
// InstrumentPanel: their module shows the façade of the replica they are built
// from, with its knobs, switches, buttons, LEDs and displays at the same
// places, so that one sees the machine while playing it from the Push. The
// widgets of each façade are copied from the replica's module
// (src/facades/<X>Facade.hpp says from which file); this header is what the
// five façades share and the replicas do not have:
//   * the background picture (res/facade_<machine>.png, the replica's
//     res/panel.png under another name);
//   * the Push tag: which upper-row button selects the module, lit when it is
//     focused, and the status line of the instrument;
//   * the context menu (how to play, built-in voice);
//   * text on the "added for Rack" strip, drawn here because the strip of a
//     Push machine does not hold the same jacks as the replica's.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/BankMenu.hpp"
#include "../core/Families.hpp"  // (2026-12-24, familles) the long lists by families
#include "../core/StepClipMenu.hpp"
#include "../core/JeuRack.hpp"  // (2026-11-17, SONS3 jeu) HUMAN
#include "../core/TextWrap.hpp"  // (2026-11-19, fix5 panneaux) the help in lines
#include "../core/FbCache.hpp"  // (r4 perf) the screens painted again only when they change
#include "../core/CharteGeom.hpp"  // (2026-11-19, REANALYSE4 panneaux) the chart's numbers
#ifdef PUSHRACK_APP
#include "../core/AppHelp.hpp"
#endif
#include "LookState.hpp"  // (2026-11-19, look maquette) the style a panel is drawn in

#include <functional>
#include <string>
#include <vector>

namespace facade {

/// (2026-12-24, familles) A long list in a menu: a submenu a family, the one that holds
/// `current()` says it on its right. `name(i)`, `pick(i)` by the number of the choice.
inline void familyMenu(ui::Menu* menu, const core::families::List& l, std::function<int()> current, std::function<std::string(int)> name, std::function<void(int)> pick) {
	const int now = current();
	const std::vector<uint8_t> fam(l.fam, l.fam + l.count);  // the list may point into the caller
	for (int f = 0; f < l.families; f++) {
		if (core::families::firstOf(l, f) < 0)
			continue;
		menu->addChild(createSubmenuItem(l.names[f], l.valid(now) && l.fam[now] == f ? name(now) : "", [=](ui::Menu* sub) {
			for (int i = 0; i < static_cast<int>(fam.size()); i++)
				if (fam[i] == f)
					sub->addChild(createCheckMenuItem(name(i), "", [=]() { return current() == i; }, [=]() { pick(i); }));
		}));
	}
}

const NVGcolor kStripInk = nvgRGB(0xEE, 0xEE, 0xEB);    // labels of the hardware's own jacks
const NVGcolor kAddedInk = nvgRGB(0xF2, 0xB2, 0x3A);    // labels of what was added for Rack
const NVGcolor kFocus = nvgRGB(0x50, 0xE0, 0x60);       // the focus green of InstrumentPanel
constexpr float kMinPanelFont = charte::kMinFont;

/// (2026-11-20, perf GPU) The look a cached label is painted in, for its
/// signature (the style and the chrome of the panel while it steps).
inline void addLookSig(core::PaintSig& g) {
	g.addBool(look::styled());
	g.addBytes(&look::chrome(), sizeof(look::Chrome));
}  // (2026-11-19, REANALYSE4 panneaux) the least size of a text on a panel (7.5 pt)

inline std::shared_ptr<window::Font> boldFont() {
	// (CERNES) Barlow Semi Condensed on a CERNES panel, Nunito everywhere else
	return look::font(look::current());
}

inline void text(NVGcontext* vg, Vec p, const char* s, float size, NVGcolor color,
                 int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE) {
	std::shared_ptr<window::Font> f = boldFont();
	if (!f || f->handle < 0 || !s)
		return;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, size);  // (the nine machines draw with charte::text: never under 7.5 pt; the replicas as before)
	nvgTextAlign(vg, align);
	nvgFillColor(vg, color);
	nvgText(vg, p.x, p.y, s, nullptr);
}

/// The background picture, rendered once into a framebuffer (the replicas'
/// PanelImage, with the file as a member).
struct Image : widget::Widget {
	std::string file;
	NVGcolor fallback = nvgRGB(0xC4, 0xC4, 0xC0);

	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		// (2026-11-19, fix5 panneaux) no file: the fallback only (CANOPEE asked for a
		// picture that never existed, a warning in the log at each opening)
		std::shared_ptr<window::Image> image = file.empty() ? nullptr : APP->window->loadImage(asset::plugin(pluginInstance, file));
		nvgBeginPath(vg);
		nvgRect(vg, 0.f, 0.f, box.size.x, box.size.y);
		if (image && image->handle >= 0)
			nvgFillPaint(vg, nvgImagePattern(vg, 0.f, 0.f, box.size.x, box.size.y, 0.f, image->handle, 1.f));
		else
			nvgFillColor(vg, fallback);
		nvgFill(vg);
	}
};

/// Something drawn once over the picture, in the same framebuffer (a strip
/// repainted, labels).
struct Overlay : widget::Widget {
	std::function<void(NVGcontext*)> paint;
	void draw(const DrawArgs& args) override {
		if (paint)
			paint(args.vg);
	}
};

/// Fills the module with the picture; `overlay` is drawn over it, once.
inline void addBackground(ModuleWidget* w, const char* file, std::function<void(NVGcontext*)> overlay = nullptr) {
	widget::FramebufferWidget* fb = new widget::FramebufferWidget;
	fb->box.size = w->box.size;
	Image* image = new Image;
	image->file = file;
	image->box.size = w->box.size;
	fb->addChild(image);
	if (overlay) {
		Overlay* o = new Overlay;
		o->box.size = w->box.size;
		o->paint = overlay;
		fb->addChild(o);
	}
	w->addChild(fb);
}

/// (2026-11-19, r4 perf) A drawing that never changes (a plate, the labels of
/// a strip) into a framebuffer of its own, at the widget's place: drawn once,
/// not at every frame. `w` keeps its box (its position becomes the buffer's).
inline widget::FramebufferWidget* addStatic(ModuleWidget* mw, widget::Widget* w) {
	widget::FramebufferWidget* fb = new widget::FramebufferWidget;
	fb->box = w->box;
	w->box.pos = Vec(0.f, 0.f);
	fb->addChild(w);
	mw->addChild(fb);
	return fb;
}

/// The Push tag: "PUSH 3" (the upper-row button that selects the module,
/// "(2)" on the second page), green when the module has the pads, and the
/// status line of the instrument next to it or under it.
struct PushTag : widget::Widget {
	Instrument* inst = nullptr;
	bool statusBelow = false;  // status under the tag instead of right of it
	float statusWidth = 0.f;   // > 0: the status is cut there (a jack follows)
	float zoom = 1.f;          // < 1: the whole tag drawn smaller (a narrow place)

	PushTag() { box.size = Vec(150.f, 14.f); }

	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		nvgScale(vg, zoom, zoom);
		int slot = inst ? inst->rowSlot.load(std::memory_order_relaxed) : 0;  // (2026-11-05) wave 3: twin row (was `slot`)
		bool focused = inst && inst->focused.load(std::memory_order_relaxed);
		char tag[24];
		if (inst && inst->twinHost.load(std::memory_order_relaxed) >= 0)
			std::snprintf(tag, sizeof(tag), "PUSH In/Out");  // (2026-11-05) wave 3: reached from CHANT / Chords
		else if (slot < 0)
			std::snprintf(tag, sizeof(tag), "PUSH -");
		else
			std::snprintf(tag, sizeof(tag), "PUSH %d%s", slot % core::kSlotPage + 1, slot >= core::kSlotPage ? " (2)" : "");
		float h = 14.f, w = 50.f;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0.f, 0.f, w, h, 3.f);
		// (CERNES) a CERNES panel gives its colours (look::chrome()); else as before
		const bool styled = look::styled();
		const NVGcolor tagInk = styled ? look::chrome().tagInk : kAddedInk;
		const NVGcolor statusInk = styled ? look::chrome().statusInk : kStripInk;
		if (focused) {
			nvgFillColor(vg, styled ? look::chrome().tagFill : kFocus);
			nvgFill(vg);
		}
		else {
			nvgStrokeColor(vg, tagInk);
			nvgStrokeWidth(vg, 1.f);
			nvgStroke(vg);
		}
		text(vg, Vec(w / 2, h / 2 + 0.5f), tag, 9.5f, focused ? (styled ? look::chrome().tagOnInk : nvgRGB(0x12, 0x12, 0x15)) : tagInk);
		const char* status = inst ? inst->panelStatus() : "";
		if (statusWidth > 0.f)
			nvgScissor(vg, 0.f, 0.f, statusBelow ? statusWidth : w + 6.f + statusWidth, h + 14.f);
		if (statusBelow)
			text(vg, Vec(0.f, h + 8.f), status, 9.f, statusInk, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		else
			text(vg, Vec(w + 6.f, h / 2 + 0.5f), status, 9.f, statusInk, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		if (statusWidth > 0.f)
			nvgResetScissor(vg);
	}
};

inline PushTag* addPushTag(ModuleWidget* w, Instrument* inst, Vec pos, bool statusBelow = false, float statusWidth = 0.f) {
	PushTag* t = new PushTag;
	t->inst = inst;
	t->statusBelow = statusBelow;
	t->statusWidth = statusWidth;
	t->box.pos = pos;
	w->addChild(t);
	return t;
}

/// (2026-11-19, fix5 panneaux) A paragraph as several lines of a menu: a
/// MenuLabel of Rack never wraps (a paragraph of 900 characters made a menu
/// wider than the screen).
inline void addWrapped(Menu* menu, const char* text, size_t width = 95) {
	for (const std::string& line : core::wrapText(text, width))
		menu->addChild(createMenuLabel(line));
}

/// What InstrumentPanel puts in the context menu of an instrument.
struct Help {
	const char* tagline;
	const char* patchHint;
	std::vector<const char*> paragraphs;
	bool voiced;
};

inline void appendMenu(Menu* menu, Instrument* inst, const Help& help) {
	menu->addChild(new MenuSeparator);
#ifdef PUSHRACK_APP
	// The page of help (H), with examples to try: not 40 lines of text in a menu.
	if (inst && appcore::openHelp)
		menu->addChild(createMenuItem("Help, with examples to try", "H", [inst] { appcore::openHelp(inst->id); }));
#else
	const Help* h = &help;  // lives as long as the widget's class (a static)
	menu->addChild(createSubmenuItem("How to play", "", [h, inst](Menu* sub) {
		addWrapped(sub, h->tagline);
		for (const char* para : h->paragraphs) {
			sub->addChild(new MenuSeparator);  // (fix5 panneaux) a paragraph, then a thin line
			addWrapped(sub, para);
		}
		sub->addChild(new MenuSeparator);
		// The same on every machine (core/Guide.hpp, and the surface's own undo).
		addWrapped(sub, ("Hold Select: the display names the row above the pads and the scene buttons. "
		                              "Hold Shift: what Shift adds."));
		addWrapped(sub, ("Undo: the last thing erased or overwritten comes back (again: redo)."));
		// RATE (core/Rate.hpp): the same gesture on every original machine.
		if (inst && inst->rateParam() >= 0)
			addWrapped(sub, ("Hold Double + a scene button: RATE, the machine's own clock (1/4 TIME ... NORMAL ... QUAD, "
			                              "slow at the top), taken on Core's next bar. Double stays lit while it is not NORMAL; "
			                              "a scene stored by holding its button keeps its RATE."));
		else if (inst && inst->rateAbsent())
			addWrapped(sub, ("RATE: none on this machine (hold Double: the display says why)."));
		// (2026-11-04) The steps into another machine (core/StepClip.hpp).
		if (inst && inst->stepsHas())
			addWrapped(sub, ("Hold Duplicate + Clip: the steps copied (\"COPIED RACINE 16 steps\"); on another machine "
			                              "the same gesture pastes them into its sequence, moved by octaves into its range "
			                              "(Undo takes it back). Shift + Duplicate + Clip: the other one. Or this menu: Copy steps / Paste steps."));
		// (freeze, 22/11) FREEZE (core/MachineFreeze.hpp): the same on every machine that has it.
		if (inst && inst->freezeHas())
			addWrapped(sub, ("Select + Record held 1 s: BOUNCE. From Core's next bar the machine records its loop (the pattern of its scene, "
			                 "whole bars, 16 at most) of all it gives out: its outputs, its mix and its sends to Core's buses; then "
			                 "it plays that tape back on Core's beat and no longer computes its voices nor its effects (BOUNCED on the "
			                 "display and the panel: the processor is free for the others). Any change brings it back live at once, without a "
			                 "click: a pad, an encoder, a scene, a knob, the tempo, Play / Stop, a cable, a CV that moves, notes "
			                 "from a driver; Select + Record held 1 s again too. Kept in the loop, repeating with it: the side-chain it "
			                 "receives, the drift of ANALOG character, chance and the free LFOs. The tails start again from the "
			                 "engine when it goes live. Not saved with the patch: a patch loaded plays live."));
		sub->addChild(new MenuSeparator);
		addWrapped(sub, h->patchHint);
	}));
#endif
	// (freeze, 22/11) FREEZE: the mouse's way (the Push's: Select + Record).
	if (inst && inst->freezeHas()) {
		int st = inst->freeze_.shownState.load(std::memory_order_relaxed);
		const char* label = st == core::FZ_PLAY ? "BOUNCED: back live"
		                    : st == core::FZ_OFF || st == core::FZ_FADE ? "BOUNCE (record the loop, then play the tape: less CPU)"
		                                                                 : "BOUNCE: recording... (cancel)";
		menu->addChild(createMenuItem(label, "Select + Record 1 s", [inst]() { inst->askFreeze(); }));
	}
	if (inst && help.voiced)
		menu->addChild(createBoolMenuItem("Built-in voice", "",
			[inst]() { return inst->voiceOn(); },
			[inst](bool v) { inst->voiceEnabled.store(v, std::memory_order_relaxed); }));
	bankmenu::appendBankMenu(menu, inst);  // (2026-11-04) save with a name, rename, delete
	stepclipmenu::appendStepClipMenu(menu, inst);  // (2026-11-04) the steps into another machine
	if (inst && inst->feelUsed.load())  // (2026-11-17, SONS3 jeu) its own HUMAN
		jeurack::appendMachineMenu(menu, &inst->feelSet);
}

}  // namespace facade
