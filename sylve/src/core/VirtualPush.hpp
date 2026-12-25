#pragma once
// Software Push 1 drawn on the Core panel. It reads the same PushSurface the
// hardware output uses (single source of truth) and injects the same
// PushEvents when clicked, so the plugin can be played with no device.
//
// It is the top panel of the real device, to scale: every control sits where
// PushLayout.hpp (generated from the measured reference, ref/push1) says, the
// device taking the whole height of the module. Nothing is enlarged to be
// easier to read: the text is vector text sized to its real cell, and Rack's
// zoom does the rest.
#include "../plugin.hpp"
#include "../push/Push1.hpp"
#include "PushDraw.hpp"
#include "PaintCache.hpp"  // (r4 perf) drawn into a framebuffer, again only when it changed

/// What the widget needs from the module. Implemented by PushCore.
struct VirtualPushHost {
	virtual ~VirtualPushHost() = default;
	virtual const push::PushSurface& surface() const = 0;
	/// UI thread -> engine thread. Must not block.
	virtual void virtualEvent(const push::PushEvent& e) = 0;
	// Feedback drawn on top of the LED state.
	virtual float padPressure(int row, int col) const = 0;  // 0..1
	virtual bool encoderTouched(push::Encoder e) const = 0;
	virtual float stripValue() const = 0;                   // 0..1
	virtual const char* statusText() const = 0;
	virtual bool connected() const = 0;
};

struct VirtualPush : widget::OpaqueWidget {
	VirtualPushHost* host = nullptr;
	/// (CERNES) false: the body without its maker's wordmark (Core in CERNES).
	bool wordmark = true;

	VirtualPush();
	void draw(const DrawArgs& args) override;
	void step() override;
	/// (r4 perf) everything drawn, into the framebuffer (draw() shows it).
	void paint(const DrawArgs& args);
	void onButton(const ButtonEvent& e) override;
	void onDragStart(const DragStartEvent& e) override;
	void onDragMove(const DragMoveEvent& e) override;
	void onDragEnd(const DragEndEvent& e) override;
	void onHoverScroll(const HoverScrollEvent& e) override;

	/// Where a control is, in this widget's pixels (Core lays the widgets of
	/// its own params over some of them).
	math::Rect buttonRect(push::Button b) const;
	math::Rect encoderRect(push::Encoder e) const;

private:
	using Kind = pushlayout::Kind;
	using Hit = pushlayout::Hit;
	Hit hitTest(math::Vec pos) const;
	void send(const push::PushEvent& e);

	void drawBody(NVGcontext* vg);
	void drawPads(NVGcontext* vg, double t);
	void drawRows(NVGcontext* vg, double t);
	void drawButtons(NVGcontext* vg, double t);
	void drawEncoders(NVGcontext* vg);
	void drawDisplay(NVGcontext* vg);
	void drawStrip(NVGcontext* vg);

	pushdraw::View view_;
	Hit held_;
	float dragAccum_ = 0.f;
	math::Vec dragPos_;
	int pressure_ = 0;
	std::shared_ptr<window::Font> mono_;
	std::shared_ptr<window::Font> sans_;
	// Size of each cap's legend (same order as pushlayout::kButtons), measured
	// once: the largest that fits the cap.
	float legendSize_[push::kButtonCount] = {};
	bool legendsMeasured_ = false;
	// (2026-11-19, r4 perf) The Push (64 pads, 120 caps and legends, 272
	// characters) was drawn at every frame: now into a framebuffer, painted
	// again when the surface, a touch, a pressure or a blink changed (core/PaintCache.hpp).
	struct Paint;
	widget::FramebufferWidget* fb_ = nullptr;
	Paint* paint_ = nullptr;
	core::PaintGate gate_;
};
