#pragma once
// (2026-11-19, réanalyse 4, perf) facade::FbCache: a screen that moves, painted
// into a framebuffer only when what it shows changes (the logic of "dirty /
// clean" is core/PaintCache.hpp's PaintGate, tested without Rack).
#include "../plugin.hpp"
#include "PaintCache.hpp"

#include <functional>

namespace facade {

/// (2026-11-19, r4 perf, screens) A screen that moves, painted into a
/// framebuffer only when what it shows changes. The owner keeps its drawing in
/// paint(), sums up what paint() reads into a signature at each step(), and
/// shows the picture where it drew before: in draw(), or in drawLayer(1) for a
/// screen lit from inside (the picture then stays over the room's dimming, as
/// the drawing did). The framebuffer is a hidden child: stepped and told of
/// the GL context as any child, drawn only by the owner.
struct FbCache {
	struct Proxy : widget::Widget {
		std::function<void(const widget::Widget::DrawArgs&)> paint;
		/// (perf GPU, 2) the owner's origin in the proxy: the proxy covers the
		/// margin too (Rack sizes the picture on its children's box).
		float inset = 0.f;
		void draw(const DrawArgs& args) override {
			if (!paint)
				return;
			if (inset <= 0.f) {
				paint(args);
				return;
			}
			DrawArgs a = args;
			a.clipBox = math::Rect(args.clipBox.pos.minus(Vec(inset, inset)), args.clipBox.size);
			nvgSave(args.vg);
			nvgTranslate(args.vg, inset, inset);
			paint(a);
			nvgRestore(args.vg);
		}
	};
	widget::FramebufferWidget* fb = nullptr;
	Proxy* proxy = nullptr;
	core::PaintGate gate;
	/// (2026-11-20, perf GPU) > 0: the picture reaches that far round the box
	/// (a label whose letters or light may pass its box a little).
	float margin = 0.f;
	/// (2026-11-20, perf GPU, 2) What is painted when it is not the owner's
	/// paint() (an owner with several layers, each its own FbCache). Set before
	/// the first step().
	std::function<void(const widget::Widget::DrawArgs&)> painter;
	/// minGap: an oscilloscope at 30 Hz = 1/30 s (0: every change at once).
	explicit FbCache(float minGap = 0.f, float margin_ = 0.f) : margin(margin_) { gate.minGap = minGap; }
	template <typename W>
	void step(W* owner, uint32_t sig, bool force = false) {
		if (!fb) {
			fb = new widget::FramebufferWidget;
			fb->visible = false;
			proxy = new Proxy;
			if (painter)
				proxy->paint = painter;
			else
				proxy->paint = [owner](const widget::Widget::DrawArgs& a) { owner->paint(a); };
			fb->addChild(proxy);
			owner->addChild(fb);
		}
		Vec want = owner->box.size.plus(Vec(2.f * margin, 2.f * margin));
		if (proxy->box.size.x != want.x || proxy->box.size.y != want.y) {
			fb->box = math::Rect(Vec(-margin, -margin), want);
			proxy->box = math::Rect(Vec(0.f, 0.f), want);
			proxy->inset = margin;
			force = true;
		}
		if (gate.due(sig, APP->window->getLastFrameDuration(), force))
			fb->setDirty();
	}
	/// Where the owner drew: the picture (before the first step(): nothing).
	bool draw(const widget::Widget::DrawArgs& args) {
		if (!fb)
			return false;
		if (margin <= 0.f) {
			fb->draw(args);
			return true;
		}
		widget::Widget::DrawArgs a = args;
		a.clipBox = math::Rect(args.clipBox.pos.minus(fb->box.pos), args.clipBox.size);
		nvgSave(args.vg);
		nvgTranslate(args.vg, fb->box.pos.x, fb->box.pos.y);
		fb->draw(a);
		nvgRestore(args.vg);
		return true;
	}
};

}  // namespace facade
