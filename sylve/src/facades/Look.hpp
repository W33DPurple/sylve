#pragma once
// (2026-11-19, CERNES) The widgets of the CERNES look (src/core/CHARTE_CERNES.md),
// the language of the collection: the value is read in the rings of the wood.
// A knob is a cut trunk (its rings light from the heart to the bark, the slit is
// the angle), a step is a disc whose size is its velocity, an output carries
// two fine rings (an input none), a light is a small ring, full when lit; a
// warm brown-black wood, cream ink, one resin a machine.
//
// What the panels of phase 1 (FORET, CANOPEE) build with:
//   look::Scope        the look and the chrome while the module steps / draws
//   look::Knob         a knob (cut trunk) painted into its framebuffer, again
//                      only when its value moves
//   look::Jack         a jack, drawn once into its framebuffer
//   look::ModJack ...  the assignable jacks (core/ModIn.hpp) in CERNES
//   look::Tag          the PUSH tag: a light, the button, the status line
//   look::addEditor    the panel's editor (facades/Editor.hpp) magnified (its
//                      words at 10 px and more), in a ZoomWidget
//   look::makeRoom     an old patch: the module grown wider pushes its right
//                      neighbours away instead of covering them (and keeps a
//                      guest against its machine)
// The drawings themselves: facades/CernesDraw.hpp; the numbers: core/CernesGeom.hpp.
// (The maquette's styles A / B / C, and their menu "Panel style", are gone:
// CERNES is the look of these panels, on old patches as on new ones.)
#include "Facade.hpp"
#include "CernesDraw.hpp"
#include "Editor.hpp"
#include "ModMenu.hpp"

#include <functional>

namespace look {

using cernes::alpha;

/// Every framebuffer under `w` painted again.
inline void dirtyAll(widget::Widget* w) {
	if (widget::FramebufferWidget* fb = dynamic_cast<widget::FramebufferWidget*>(w))
		fb->setDirty();
	for (widget::Widget* c : w->children)
		dirtyAll(c);
}

/// The chrome of a machine: its resin for the shared widgets, its inks.
inline Chrome chromeOf(const cernes::Identity& id) {
	Chrome c;
	c.tagInk = cernes::ink();
	c.tagFill = cernes::rgb(id.resin);
	c.tagOnInk = cernes::rgb(0x15100B);
	c.statusInk = cernes::dim();
	c.labelInk = cernes::ink();
	c.labelDim = cernes::faint();
	c.accent = cernes::rgb(id.resin);
	c.labelSize = cernes::kFontSection;
	return c;
}

/// CERNES and the machine's chrome while it steps or draws; back as it was
/// after (every other module is drawn as before).
struct Scope {
	State saved;
	explicit Scope(const Chrome& c) : saved(state()) {
		state().style = CERNES;
		state().chrome = c;
	}
	~Scope() { state() = saved; }
};

/// What paints into a framebuffer: the owner's paint().
struct Painter : widget::Widget {
	std::function<void(NVGcontext*)> paint;
	void draw(const DrawArgs& args) override {
		if (paint)
			paint(args.vg);
	}
};

/// A drawing that does not move, once into a framebuffer (the plate).
inline widget::FramebufferWidget* addPlate(ModuleWidget* w, std::function<void(NVGcontext*)> paint, Vec pos = Vec(0.f, 0.f), Vec size = Vec(0.f, 0.f)) {
	widget::FramebufferWidget* fb = new widget::FramebufferWidget;
	fb->box.pos = pos;
	fb->box.size = size.x > 0.f ? size : w->box.size;
	Painter* p = new Painter;
	p->box.size = fb->box.size;
	p->paint = paint;
	fb->addChild(p);
	w->addChild(fb);
	return fb;
}

// --- the knob ----------------------------------------------------------------------------------

/// A knob painted into its own framebuffer, again only when its value moves.
struct CachedKnob : app::Knob {
	widget::FramebufferWidget* kfb = nullptr;
	Painter* kp = nullptr;
	CachedKnob() {
		kfb = new widget::FramebufferWidget;
		kp = new Painter;
		kp->paint = [this](NVGcontext* vg) { paintKnob(vg); };
		kfb->addChild(kp);
		addChild(kfb);
	}
	virtual void paintKnob(NVGcontext* vg) = 0;
	void step() override {
		if (kfb->box.size.x != box.size.x || kfb->box.size.y != box.size.y) {
			kfb->box = math::Rect(Vec(0.f, 0.f), box.size);
			kp->box = kfb->box;
			kfb->setDirty();
		}
		app::Knob::step();
	}
	void onChange(const ChangeEvent& e) override {
		kfb->setDirty();
		app::Knob::onChange(e);
	}
};

/// The CERNES knob: a cut trunk of radius `radius`, its rings in `resin`
/// (a track's colour, the machine's resin). `bipolar`: the rings start at the top.
struct Knob : CachedKnob {
	float radius = cernes::kKnobMid;
	bool bipolar = false;
	NVGcolor resin = nvgRGB(0xE8, 0x9A, 0x3C);
	Knob() {
		minAngle = -0.75f * static_cast<float>(M_PI);
		maxAngle = 0.75f * static_cast<float>(M_PI);
		setRadius(radius);
	}
	void setRadius(float r) {
		radius = r;
		box.size = Vec(2.f * r + 4.f, 2.f * r + 4.f);
	}
	void paintKnob(NVGcontext* vg) override {
		float v = 0.f;
		if (engine::ParamQuantity* pq = getParamQuantity())
			v = pq->getScaledValue();
		else
			v = bipolar ? 0.5f : 0.7f;
		cernes::trunk(vg, box.size.x / 2.f, box.size.y / 2.f, radius, v, resin, bipolar ? 0.5f : 0.f);
	}
};

/// A knob of `r`, centred at `c`, on param `id` (the resin of the machine unless given).
template <class K = Knob>
inline K* addKnob(ModuleWidget* w, Vec c, int id, float r, NVGcolor resin, bool bipolar = false) {
	K* k = new K;
	k->setRadius(r);
	k->resin = resin;
	k->bipolar = bipolar;
	k->box.pos = c.minus(k->box.size.div(2.f));
	k->module = w->module;
	k->paramId = id;
	k->initParamQuantity();
	w->addParam(k);
	return k;
}

// --- the jack ----------------------------------------------------------------------------------

/// A jack: a warm steel nut (facades/CernesDraw.hpp), an output's two rings in
/// `ring` (else the machine's resin); drawn once into its framebuffer.
struct Jack : app::PortWidget {
	widget::FramebufferWidget* jfb = nullptr;
	Painter* jp = nullptr;
	NVGcolor ring = nvgRGBA(0, 0, 0, 0);
	Jack() {
		box.size = Vec(2.f * cernes::kJackR + 2.f, 2.f * cernes::kJackR + 2.f);
		jfb = new widget::FramebufferWidget;
		jfb->box.size = box.size;
		jp = new Painter;
		jp->box.size = box.size;
		jp->paint = [this](NVGcontext* vg) {
			NVGcolor rc = ring.a > 0.f ? ring : chrome().accent;
			cernes::jack(vg, box.size.x / 2.f, box.size.y / 2.f, cernes::kJackR, type == engine::Port::OUTPUT, rc);
		};
		jfb->addChild(jp);
		addChild(jfb);
	}
};

template <class J = Jack>
inline J* addJack(ModuleWidget* w, Vec c, int id, bool output, NVGcolor ring = nvgRGBA(0, 0, 0, 0)) {
	J* j = output ? createOutputCentered<J>(c, w->module, id) : createInputCentered<J>(c, w->module, id);
	j->ring = ring;
	if (output)
		w->addOutput(j);
	else
		w->addInput(j);
	return j;
}

/// The target / source under an assignable jack, at the CERNES size (facades/ModMenu.hpp ModLabel).
inline facade::ModLabel* addModLabel(ModuleWidget* w, core::ModIn* mod, const core::ModTable* table, int slot, Vec center, float width = 48.f) {
	facade::ModLabel* l = facade::addModLabel(w, mod, table, slot, center, cernes::ink());
	l->dimInk = cernes::faint();
	l->box.size = Vec(width, 13.f);
	l->box.pos = center.minus(l->box.size.div(2.f));
	return l;
}

// --- the tag -----------------------------------------------------------------------------------

/// The PUSH tag in CERNES: a light (full in the resin when the module has the
/// pads), "PUSH 3", then the status line (dim, cut at the tag's width).
struct Tag : widget::Widget {
	Instrument* inst = nullptr;
	float statusW = 170.f;
	Tag() { box.size = Vec(240.f, 16.f); }
	// (2026-11-20, perf GPU) painted into a framebuffer, again only when what it
	// shows changes (the slot, the focus, the status line, the look).
	facade::FbCache cache{0.f, 4.f};
	void step() override {
		core::PaintSig g;
		if (inst) {
			g.addInt(inst->rowSlot.load(std::memory_order_relaxed));
			g.addBool(inst->focused.load(std::memory_order_relaxed));
			g.addInt(inst->twinHost.load(std::memory_order_relaxed));
			g.addText(inst->panelStatus());
			g.addInt(inst->freeze_.shownState.load(std::memory_order_relaxed));  // (freeze, 22/11)
			g.addInt(inst->freeze_.shownBar.load(std::memory_order_relaxed));
		}
		g.addFloat(box.size.x), g.addFloat(box.size.y);
		facade::addLookSig(g);
		cache.step(this, g.h);
		widget::Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		NVGcontext* vg = args.vg;
		int slot = inst ? inst->rowSlot.load(std::memory_order_relaxed) : 0;
		bool focused = inst && inst->focused.load(std::memory_order_relaxed);
		char tag[24];
		if (inst && inst->twinHost.load(std::memory_order_relaxed) >= 0)
			std::snprintf(tag, sizeof(tag), "PUSH In/Out");
		else if (slot < 0)
			std::snprintf(tag, sizeof(tag), "PUSH -");
		else
			std::snprintf(tag, sizeof(tag), "PUSH %d%s", slot % core::kSlotPage + 1, slot >= core::kSlotPage ? " (2)" : "");
		float h = box.size.y;
		cernes::light(vg, 5.f, h / 2.f, focused, chrome().accent, 4.f);
		cernes::text(vg, 15.f, h / 2.f + 0.5f, tag, cernes::kFontLabel, focused ? chrome().accent : cernes::ink());
		float tw = cernes::width(vg, tag, cernes::kFontLabel);
		float x = 15.f + tw + 10.f;
		// (freeze, 22/11) FROZEN (core/MachineFreeze.hpp): a badge in ice blue before the status.
		int fz = inst ? inst->freeze_.shownState.load(std::memory_order_relaxed) : core::FZ_OFF;
		if (fz != core::FZ_OFF && fz != core::FZ_FADE) {
			char b[24];
			if (fz == core::FZ_PLAY)
				std::snprintf(b, sizeof(b), "BOUNCED");
			else if (fz == core::FZ_REC)
				std::snprintf(b, sizeof(b), "BOUNCE %d/%d", inst->freeze_.shownBar.load(std::memory_order_relaxed),
				              inst->freeze_.shownBars.load(std::memory_order_relaxed));
			else
				std::snprintf(b, sizeof(b), "BOUNCE...");
			float bw = cernes::width(vg, b, cernes::kFontLabel) + 10.f;
			const NVGcolor ice = nvgRGB(0x7F, 0xD4, 0xF5);
			nvgBeginPath(vg);
			nvgRoundedRect(vg, x, 1.f, bw, h - 2.f, 3.f);
			if (fz == core::FZ_PLAY) {
				nvgFillColor(vg, ice);
				nvgFill(vg);
			}
			else {
				nvgStrokeColor(vg, ice);
				nvgStrokeWidth(vg, 1.2f);
				nvgStroke(vg);
			}
			cernes::text(vg, x + bw / 2.f, h / 2.f + 0.5f, b, cernes::kFontLabel, fz == core::FZ_PLAY ? nvgRGB(0x0A, 0x1E, 0x2A) : ice,
			             NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			x += bw + 8.f;
		}
		const char* status = inst ? inst->panelStatus() : "";
		cernes::textCut(vg, x, h / 2.f + 0.5f, status, cernes::kFontSection, cernes::dim(), box.size.x - x, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
	}
};
inline Tag* addTag(ModuleWidget* w, Instrument* inst, Vec pos, float width) {
	Tag* t = new Tag;
	t->inst = inst;
	t->box.pos = pos;
	t->box.size.x = width;
	w->addChild(t);
	return t;
}

// --- the editor, magnified ---------------------------------------------------------------------

/// facades/Editor.hpp's editor at `pos`, `size` on the panel, drawn at `zoom`
/// (its own geometry and its 8 pt words at size / zoom: 10.4 px at 1.3). The
/// ZoomWidget passes the mouse in the editor's own coordinates; its
/// framebuffer renders at the zoom (sharp).
inline facade::EditorWidget* addEditor(ModuleWidget* w, const facade::EditorConfig& cfg, Vec pos, Vec size, float zoom) {
	widget::ZoomWidget* zw = new widget::ZoomWidget;
	zw->box.pos = pos;
	zw->box.size = size;
	zw->setZoom(zoom);
	facade::EditorWidget* e = new facade::EditorWidget;
	e->cfg = cfg;
	e->inst = dynamic_cast<Instrument*>(w->module);
	e->coreFxPage.show();
	e->box.pos = Vec(0.f, 0.f);
	e->box.size = size.div(zoom);
	e->rebuild();
	if (cfg.link) {
		e->tab = cfg.link->panelTab.load();
		e->element = cfg.link->panelElement.load();
	}
	zw->addChild(e);
	w->addChild(zw);
	return e;
}

// --- an old patch: room for the wider module ---------------------------------------------------

/// Rack 2 loads a module at its saved place whatever its width: a module that
/// grew (FORET 80 -> 98 HP, CANOPEE 70 -> 84 HP) would cover its right
/// neighbours, and a guest put against it would no longer touch it (no
/// expander: no guest). Once, at the first step in the rack: if the module
/// overlaps another one, the module stays at its place and the modules of its
/// row on its right are pushed to the right, each against the one before
/// (checked on an old patch: tools/look_makeroom_check.py).
inline void makeRoom(ModuleWidget* mw, bool& done) {
	if (done)
		return;
	done = true;
	if (!mw->module || !APP || !APP->scene || !APP->scene->rack)
		return;
	app::RackWidget* rack = APP->scene->rack;
	if (rack->getModule(mw->module->id) != mw)
		return;
	// (Rack's setModulePosForce was tried: it moved the grown module itself to
	// the left, out of its place. Here the module stays; only its row moves.)
	std::vector<ModuleWidget*> row;
	bool overlap = false;
	for (ModuleWidget* o : rack->getModules()) {
		if (o == mw || o->box.pos.y != mw->box.pos.y || o->box.pos.x < mw->box.pos.x)
			continue;
		row.push_back(o);
		overlap = overlap || o->box.intersects(mw->box);
	}
	if (!overlap)
		return;
	std::sort(row.begin(), row.end(), [](ModuleWidget* a, ModuleWidget* b) { return a->box.pos.x < b->box.pos.x; });
	float right = mw->box.getRight();
	for (ModuleWidget* o : row) {
		if (o->box.pos.x < right)
			o->box.pos.x = right;  // against the one before: a guest touches its machine again
		right = std::max(right, o->box.getRight());
	}
}

}  // namespace look
