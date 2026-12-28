#pragma once
// ÉPINE's picture of the pad chosen (lot 16), beside the pads: its wave and its note as it was
// last heard (epine/Trace.hpp) and, over them, the line drawn on its pitch, its tone or its
// level, drawn with the mouse. Included by EpineFacade.hpp.
//
//   a point          drag: moved; double-click: taken away
//   the line         drag up and down between two points: bent; double-click: a point there
//   the right button the shapes to start from, how long the line is, how far it goes
//   the words above  KNOBS (the eight of before), PITCH, TONE, LEVEL

namespace {

struct EpineGraph : widget::OpaqueWidget {
	static constexpr float kTop = 14.f, kFoot = 3.f;  // the words; under the line
	Epine* m = nullptr;
	facade::FbCache cache{1.f / 30.f};
	bool knobs = false;          // the eight knobs instead (EpineDisplay draws them)
	int hover = -1, drag = -1;   // a point; kBend + i: the line after point i
	static constexpr int kBend = 32;
	epine::Drawn edit;           // what the hand holds, until the machine says it back
	double until = 0.0;
	int editLine = 0, gesture = 0;
	Vec at, off, press;
	int bent = 0;
#ifdef PUSHRACK_APP
	appcore::Tip tip;
#endif

	const pushepine::Surface::Shown* shown() const { return m ? &m->surface_->front() : nullptr; }
	int line() const { return m ? m->surface_->front().life.line : 0; }
	const epine::Drawn& drawn() const {
		static const epine::Drawn rest = epine::drawRest(epine::DR_PITCH);
		if (!m)
			return rest;
		return (drag >= 0 || system::getTime() < until) && editLine == line() ? edit : shown()->draw[line()];
	}
	bool full() const { return m && shown()->fam[shown()->sel] >= 0; }
	float h() const { return box.size.y - kTop - kFoot; }
	/// How much of the picture's width LENGTH takes (a tail goes on after it).
	float bodyWidth() const {
		if (!m)
			return box.size.x;
		const epine::Trace& t = shown()->trace;
		const float s = t.seconds();
		return box.size.x * (t.n && s > t.body && t.body > 0.f ? std::max(0.35f, t.body / s) : 1.f);
	}
	float xOf(float u) const { return bodyWidth() * u; }
	float yOf(float v) const {
		return line() == epine::DR_LEVEL ? kTop + h() * (1.f - v) : kTop + h() * (0.5f - 0.5f * v);
	}
	int valueAt(float y) const {
		const float v = line() == epine::DR_LEVEL ? 1.f - (y - kTop) / h() : 1.f - 2.f * (y - kTop) / h();
		return static_cast<int>(std::lround(100.f * math::clamp(v, line() == epine::DR_LEVEL ? 0.f : -1.f, 1.f)));
	}
	int timeAt(float x) const { return static_cast<int>(std::lround(255.f * math::clamp(x / bodyWidth(), 0.f, 1.f))); }
	Vec place(const epine::Drawn& d, int i) const { return Vec(xOf(d.x[i] / 255.f), yOf(0.01f * d.y[i])); }
	int under(Vec p) const {
		if (knobs || !full() || p.y < kTop - 4.f)
			return -1;
		const epine::Drawn& d = drawn();
		int best = -1;
		float far = 8.f;
		for (int i = 0; i < d.n; i++) {
			const float r = place(d, i).minus(p).norm();
			if (r < far)
				far = r, best = i;
		}
		if (best >= 0)
			return best;
		const float u = p.x / bodyWidth();
		if (u < 0.f || u > 1.f || std::fabs(yOf(d.at(u)) - p.y) > 7.f)
			return -1;
		int i = 0;
		while (i < d.n - 2 && 255.f * u >= d.x[i + 1])
			i++;
		return kBend + i;
	}
	void send(int what, float v) {
		m->surface_->editor.set(pushepine::kEditDraw + editLine * pushepine::kDrawRefs + what, v, core::kEditGestureBase + gesture);
		until = system::getTime() + 0.25;
	}
	void begin() {
		static int next = 0x6000;  // beside the editor's gestures, which count from 0
		next = 0x6000 | ((next + 1) & 0x0FFF);
		gesture = next;
		edit = drawn();
		editLine = line();
	}
	void end() { m->surface_->editor.end(core::kEditGestureBase + gesture); }
	/// One setting of the pad, in a gesture of its own.
	void once(int ref, float v) {
		begin();
		m->surface_->editor.set(ref, v, core::kEditGestureBase + gesture);
		end();
	}
	static uint32_t hash(const void* p, size_t n) {
		uint32_t x = 2166136261u;
		for (size_t i = 0; i < n; i++)
			x = (x ^ static_cast<const unsigned char*>(p)[i]) * 16777619u;
		return x;
	}
	void step() override {
		core::PaintSig g;
		g.addInt(knobs ? 1 : 0);
		if (m && !knobs) {
			const pushepine::Surface::Shown& s = *shown();
			g.addInt(s.sel);
			g.addInt(s.fam[s.sel]);
			g.addInt(s.life.line * 16 + s.life.pt);
			g.add(hash(&drawn(), sizeof(epine::Drawn)));
			g.add(hash(&s.trace, sizeof(s.trace)));
			for (int k = epine::K_DPITCH; k <= epine::K_DLEVEL; k++)
				g.addInt(static_cast<int>(std::lround(s.k[k] * 100.f)));
			g.addInt(hover * 64 + drag);
		}
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	static float tabX(int i, float w) { return w - (4 - i) * 38.f; }
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const float W = box.size.x;
		static const char* const kWords[4] = {"KNOBS", "PITCH", "TONE", "LEVEL"};
		const int now = knobs ? 0 : 1 + line();
		for (int i = 0; i < 4; i++) {
			const bool drawnThere = i > 0 && m && shown()->k[epine::K_DPITCH + i - 1] != 0.f;
			text(vg, tabX(i, W) + 38.f, 6.f, kWords[i], kFontMin, i == now ? eResin() : drawnThere ? ink() : dim(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		if (knobs)
			return;
		const float mid = kTop + 0.5f * h(), bw = bodyWidth();
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0.f, kTop, W, h(), 3.f);
		nvgFillColor(vg, nvgRGBA(0, 0, 0, 70));
		nvgFill(vg);
		if (!full()) {
			text(vg, W * 0.5f, mid, m ? "EMPTY" : "", kFontMin, faint(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			return;
		}
		const pushepine::Surface::Shown& s = *shown();
		const epine::Trace& t = s.trace;
		const NVGcolor c = famInk(s.fam[s.sel]);
		const float colW = t.n ? W / static_cast<float>(t.n) : 1.f;
		if (t.n) {
			// The wave.
			int top = 8;
			for (int i = 0; i < t.n; i++)
				top = std::max(top, std::max<int>(t.hi[i], -t.lo[i]));
			nvgBeginPath(vg);
			for (int i = 0; i < t.n; i++) {
				const float a = mid - 0.46f * h() * t.hi[i] / top, b = mid - 0.46f * h() * t.lo[i] / top;
				nvgRect(vg, i * colW, a, std::max(0.6f, colW - 0.5f), std::max(0.7f, b - a));
			}
			nvgFillColor(vg, alpha(c, 0.35f));
			nvgFill(vg);
			// The note, where there is one: 40 Hz at the foot, 10 kHz at the top.
			bool pen = false;
			nvgBeginPath(vg);
			for (int i = 0; i < t.n; i++) {
				const int q = t.note[i];
				if (q < 0 || (t.hi[i] <= 0 && t.lo[i] >= 0)) {
					pen = false;
					continue;
				}
				const float y = kTop + h() * (1.f - math::clamp((q - 12.f) / 96.f, 0.f, 1.f));
				pen ? nvgLineTo(vg, (i + 0.5f) * colW, y) : nvgMoveTo(vg, (i + 0.5f) * colW, y);
				pen = true;
			}
			nvgStrokeColor(vg, ink(0.45f));
			nvgStrokeWidth(vg, 1.f);
			nvgStroke(vg);
			if (t.now) {
				nvgBeginPath(vg);
				nvgRect(vg, (t.now - 0.5f) * colW, kTop, 1.f, h());
				nvgFillColor(vg, ink(0.6f));
				nvgFill(vg);
			}
			char b[24];
			std::snprintf(b, sizeof(b), "%.2f s", static_cast<double>(t.seconds()));
			text(vg, W - 3.f, kTop + h() - 5.f, b, kFontMin, faint(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		else
			text(vg, W * 0.5f, kTop + 8.f, "strike the pad to see its wave", kFontMin, faint(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		// The line drawn: bright when it is heard.
		const int of = line();
		const bool heard = s.k[epine::K_DPITCH + of] != 0.f || drag >= 0;
		const epine::Drawn& d = drawn();
		if (of != epine::DR_LEVEL) {
			nvgBeginPath(vg);
			nvgRect(vg, 0.f, mid - 0.25f, bw, 0.5f);
			nvgFillColor(vg, faint());
			nvgFill(vg);
		}
		nvgBeginPath(vg);
		for (int i = 0; i <= 120; i++) {
			const float u = static_cast<float>(i) / 120.f;
			i ? nvgLineTo(vg, xOf(u), yOf(d.at(u))) : nvgMoveTo(vg, xOf(u), yOf(d.at(u)));
		}
		nvgStrokeColor(vg, heard ? eResin() : eResin(0.35f));
		nvgStrokeWidth(vg, heard ? 1.6f : 1.f);
		nvgLineJoin(vg, NVG_ROUND);
		nvgStroke(vg);
		for (int i = 0; i < d.n; i++) {
			const Vec p = place(d, i);
			const bool lit = i == hover || i == drag;
			disc(vg, p.x, p.y, lit ? 3.6f : 2.6f, lit ? ink() : heard ? eResin() : eResin(0.5f));
			if (i == s.life.pt)
				ring(vg, p.x, p.y, 4.6f, ink(0.7f), 0.8f);
		}
		char v[24], b[48];
		epine::knobText(epine::K_DPITCH + of, s.k[epine::K_DPITCH + of], v, sizeof(v));
		char cycle[16] = "";
		if (d.cycle)
			epine::listName(epine::kDrawCycles, d.cycle, cycle, sizeof(cycle));
		std::snprintf(b, sizeof(b), "%s%s%s", s.k[epine::K_DPITCH + of] != 0.f ? v : "not heard yet: drag a point", d.cycle ? "  every " : "", cycle);
		text(vg, 3.f, kTop + h() - 5.f, b, kFontMin, heard ? ink(0.7f) : faint());
	}

	// --- the mouse ---------------------------------------------------------------------------
	std::string says() const {
		if (knobs || !m)
			return "";
		if (!full())
			return "An empty pad: GEN, or a FAMILY in the editor below";
		if (hover < 0)
			return "Double-click = a point here; right button = shapes, length, depth";
		const epine::Drawn& d = drawn();
		if (hover >= kBend)
			return "The line: drag up or down to bend it; double-click = a point here";
		char v[24], s[96];
		epine::lifeText(shownSound(m->surface_.get()), epine::LifeCursor{line(), hover, {}}, epine::LF_VALUE, d.y[hover], v, sizeof(v));
		std::snprintf(s, sizeof(s), "Point %d: %s at %d%%\ndrag = moved, double-click = taken away", hover + 1, v, static_cast<int>(std::lround(d.x[hover] / 2.55f)));
		return s;
	}
	void onHover(const HoverEvent& e) override {
		hover = drag >= 0 ? drag : under(e.pos);
#ifdef PUSHRACK_APP
		tip.say(drag >= 0 || e.pos.y < kTop - 2.f ? "" : says());
#endif
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		if (drag < 0)
			hover = -1;
#ifdef PUSHRACK_APP
		tip.say("");
#endif
		OpaqueWidget::onLeave(e);
	}
	void onButton(const ButtonEvent& e) override {
		press = e.pos;
		if (e.action != GLFW_PRESS || !m) {
			OpaqueWidget::onButton(e);
			return;
		}
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && e.pos.y < kTop - 2.f) {
			for (int i = 0; i < 4; i++)
				if (e.pos.x >= tabX(i, box.size.x) + 2.f && e.pos.x < tabX(i, box.size.x) + 40.f) {
					knobs = i == 0;
					if (i)
						m->surface_->editor.act(pushepine::PA_LINE + i - 1);
					until = 0.0;
					e.consume(this);
				}
			return;
		}
		if (knobs || !full())
			return;  // the panel's own menu
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			menu();
			e.consume(this);
			return;
		}
		const int u = under(e.pos);
		if (u >= 0) {
			begin();
			drag = hover = u;
			at = e.pos;
			off = u < kBend ? place(edit, u).minus(e.pos) : Vec();
			bent = u >= kBend ? edit.bend[u - kBend] : 0;
#ifdef PUSHRACK_APP
			tip.say("");
#endif
		}
		e.consume(this);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || drag < 0 || (e.mouseDelta.x == 0.f && e.mouseDelta.y == 0.f))
			return;
		at = at.plus(e.mouseDelta.div(getAbsoluteZoom()));
		int i = drag;
		if (drag >= kBend) {
			i = drag - kBend;
			// The line follows the hand: a rise bends the other way than a fall.
			const int up = edit.y[i + 1] >= edit.y[i] ? 1 : -1;
			edit.bend[i] = static_cast<int8_t>(math::clamp(bent + static_cast<int>(up * 2.5f * (press.y - at.y)), -100, 100));
		}
		else {
			const Vec p = at.plus(off);
			edit.put(i, timeAt(p.x), valueAt(p.y), editLine == epine::DR_LEVEL);
		}
		send(i, pushepine::drawPack(edit.x[i], edit.y[i], edit.bend[i]));
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag >= 0) {
			drag = -1;
			end();
		}
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		(void) e;
		if (!m || knobs || !full() || press.y < kTop - 2.f)
			return;
		const int u = under(press);
		begin();
		if (u >= 0 && u < kBend) {
			if (edit.remove(u))
				send(pushepine::kDrawDel, static_cast<float>(u));
		}
		else {
			const int x = timeAt(press.x), y = valueAt(press.y);
			if (edit.add(x, y) > 0)
				send(pushepine::kDrawAdd, pushepine::drawPack(x, y, 0));
		}
		end();
		drag = hover = -1;  // the second press had taken hold of what was there
	}
	void menu() {
		using namespace epine;
		ui::Menu* menu = createMenu();
		const int of = line(), k = K_DPITCH + of;
		menu->addChild(createMenuLabel(string::f("%s drawn along the sound", kDrawNames[of])));
		menu->addChild(createSubmenuItem("Shape", "", [this, of](ui::Menu* sub) {
			for (int i = 0; i < kDrawForms; i++)
				sub->addChild(createCheckMenuItem(drawForm(of, i).name, "", [this, of, i]() { return drawFormOf(of, shown()->draw[of]) == i; },
				                                  [this, i]() { once(pushepine::kEditLife + LF_FORM, static_cast<float>(i)); }));
		}));
		menu->addChild(createSubmenuItem("It lasts", "", [this, of](ui::Menu* sub) {
			for (int i = 0; i < kDrawCycleN; i++) {
				char name[16];
				listName(kDrawCycles, i, name, sizeof(name));
				sub->addChild(createCheckMenuItem(i ? name : "the sound", i ? "again and again" : "", [this, of, i]() { return shown()->draw[of].cycle == i; },
				                                  [this, i]() { once(pushepine::kEditLife + LF_CYCLE, static_cast<float>(i)); }));
			}
		}));
		static const float kFar[DR_COUNT][8] = {{0.f, 2.f, 7.f, 12.f, 24.f, 48.f, -12.f, -24.f}, {0.f, 0.15f, 0.3f, 0.6f, 1.f, -0.3f, -0.6f, -1.f}, {0.f, 0.25f, 0.5f, 0.75f, 1.f, 1.f, 1.f, 1.f}};
		menu->addChild(createSubmenuItem("How far", "", [this, of, k](ui::Menu* sub) {
			for (int i = 0; i < (of == DR_LEVEL ? 5 : 8); i++) {
				char name[24];
				knobText(k, kFar[of][i], name, sizeof(name));
				const float v = kFar[of][i];
				sub->addChild(createCheckMenuItem(i ? name : "not at all", "", [this, k, v]() { return std::fabs(shown()->k[k] - v) < 0.005f; },
				                                  [this, k, v]() { once(pushepine::kEditPad + k, v); }));
			}
		}));
	}
};

}  // namespace
