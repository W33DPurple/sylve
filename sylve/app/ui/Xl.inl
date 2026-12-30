// The Launch Control XL and the rack macros: a page of the deck (Shell.cpp).

static engine::Module* coreM() { return H().core ? H().core->m : nullptr; }

/// LEARN with the mouse: while the XL or a macro learns, the param of a machine
/// that a drag moved goes to it, when the button is let go.
struct MouseLearn {
	int64_t module = -1;
	std::vector<float> was;     // the params when the drag began
	std::vector<float> seen;    // ... of the machine shown, the frame before
	std::vector<double> moved;  // when each last moved by itself (a lane, a macro)
	int64_t seenId = -1;
	unsigned turns = 0;  // facade::AppLinks::turns before the drag

	static bool on() { return coreM() && (appcore::xl(coreM()).learn || appcore::macroLearning(coreM()) >= 0); }
	static void stop() {  // the one that is open only: the Push says which one ended
		if (appcore::xl(coreM()).learn) appcore::xlLearn(coreM(), false);
		if (appcore::macroLearning(coreM()) >= 0) appcore::macroLearn(coreM(), -1);
	}
	static void read(engine::Module* m, std::vector<float>& v) {
		v.resize(m->params.size());
		for (size_t k = 0; k < v.size(); k++) v[k] = m->params[k].getValue();
	}
	void step() {
		if (!on()) return void((module = seenId = -1, turns = facade::AppLinks::get().turns));
		widget::Widget* d = APP->event->getDraggedWidget();
		auto* mw = d ? d->getAncestorOfType<app::ModuleWidget>() : nullptr;
		const double now = system::getTime();
		if (mw && mw->module && module < 0) {
			module = mw->module->id;
			if (seenId == module && seen.size() == mw->module->params.size()) was = seen;
			else read(mw->module, was), moved.assign(was.size(), -10.0);
			return;
		}
		if (module >= 0 && !d) {
			Item* i = H().find(module);
			module = seenId = -1;
			if (i && i->m->params.size() == was.size()) give(i->m, now);
			turns = facade::AppLinks::get().turns;
			return;
		}
		if (module >= 0) return;
		turns = facade::AppLinks::get().turns;
		Item* i = cur();
		if (!i) return;
		if (seenId != i->id) seenId = i->id, read(i->m, seen), moved.assign(seen.size(), -10.0);
		for (size_t k = 0; k < seen.size() && k < i->m->params.size(); k++) {
			const float v = i->m->params[k].getValue();
			if (v != seen[k]) seen[k] = v, moved[k] = now;
		}
	}
	void give(engine::Module* m, double now) {
		int best = -1;
		float most = 0.f;
		for (int k = 0; k < int(was.size()); k++) {
			engine::ParamQuantity* q = m->getParamQuantity(k);
			if (!q || now - moved[k] < 10.0) continue;
			const float span = q->getMaxValue() - q->getMinValue(), d = span > 0.f ? std::fabs(m->params[k].getValue() - was[k]) / span : 0.f;
			if (d > most) most = d, best = k;
		}
		const facade::AppLinks& panel = facade::AppLinks::get();
		if (best < 0 && panel.turns == turns) return;  // a click, or a drawing: nothing turned
		engine::Module* c = coreM();
		const int n = appcore::macroLearning(c);
		if (n < 0 && appcore::xl(c).picked < 0) return H().notice("Choose a control of the XL first", true);
		std::string name = "This setting";
		appcore::Take did;
		if (best < 0) did = appcore::settingTake(c, n, m, panel.turned, name);  // CANOPÉE, ATELIER: no param of Rack
		else {
			name = m->getParamQuantity(best)->getLabel();
			did = n >= 0 ? appcore::macroTake(c, n, m, best) : appcore::xlTake(c, m, best) ? appcore::TAKE_DONE : appcore::TAKE_NO;
		}
		if (did == appcore::TAKE_DONE) H().notice("Learnt: " + name);
		else H().notice(did == appcore::TAKE_FULL ? "This macro is full (8 settings): take one out first" : name + " cannot be learnt", true);
	}
};
static MouseLearn& mouseLearn() {
	static MouseLearn m;
	return m;
}

struct XlPage : widget::Widget {
	static constexpr float kX = 256.f, kHead = 40.f, kRow = 27.5f;

	/// The 48 controls, as they are on the XL.
	struct Surface : widget::OpaqueWidget {
		int hover = -1;
		float w() const { return box.size.x / 8.f; }
		int at(Vec p) const {
			const int c = int(p.x / w()), r = int((p.y - 18.f) / kRow);
			return p.y >= 18.f && c >= 0 && c < 8 && r >= 0 && r < 6 ? r * 8 + c : -1;
		}
		static Item* column(int ch) {
			if (engine::Module* front = appcore::frontOf(ch))  // (voies) the one its knobs play
				if (Item* i = H().find(front->id); i && i->ch.index == ch) return i;
			for (Item& i : H().items)
				if (i.ch.index == ch) return &i;
			return nullptr;
		}
		void onHover(const HoverEvent& e) override { hover = at(e.pos), OpaqueWidget::onHover(e); }
		void onLeave(const LeaveEvent&) override { hover = -1; }
		void onButton(const ButtonEvent& e) override {
			OpaqueWidget::onButton(e);
			const int k = at(e.pos);
			if (e.action != GLFW_PRESS || k < 0 || !coreM()) return;
			if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
				const appcore::Xl x = appcore::xl(coreM());
				if (x.learn && x.picked == k) appcore::xlLearn(coreM(), false);
				else appcore::xlLearn(coreM(), true), appcore::xlPick(coreM(), k);
			}
			if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
				ui::Menu* m = menuHere();
				m->addChild(createMenuItem("LEARN: give it a setting", "", [k] { appcore::xlLearn(coreM(), true), appcore::xlPick(coreM(), k); }));
				m->addChild(createMenuItem("Forget what it learnt", "", [k] { appcore::xlForget(coreM(), k); }, !appcore::xlCell(coreM(), k, "").learnt));
			}
		}
		void draw(const DrawArgs& a) override {
			engine::Module* c = coreM();
			if (!c) return;
			const appcore::Xl x = appcore::xl(c);
			for (int col = 0; col < 8; col++) {
				Item* i = column(x.base + col);
				const float cx = (col + 0.5f) * w();
				text(a.vg, cx, 8, i ? i->name : string::f("%d", x.base + col + 1), 11.5f, i ? i->color : hex(kFaint), NVG_ALIGN_CENTER, bool(i), w() - 4.f);
				for (int r = 0; r < 6; r++) {
					const int k = r * 8 + col;
					const appcore::XlCell cell = appcore::xlCell(c, k, i ? i->m->model->slug : "");
					const Rect q(Vec(col * w() + 2, 18 + r * kRow + 1.5f), Vec(w() - 4, kRow - 3));
					const bool picked = x.learn && x.picked == k, dead = cell.text.empty() || (cell.channel && !i && !cell.learnt);
					kit::box(a.vg, q, hex(picked ? kAccent : k == hover ? kHover : kRaised), r < 3 ? 11.f : 4.f);
					if (cell.learnt) frame(a.vg, q, hex(kAccent), r < 3 ? 11.f : 4.f, 1.3f);
					text(a.vg, cx, q.pos.y + q.size.y / 2 + 0.5f, cell.text.empty() ? "–" : cell.text, 11.5f, hex(picked ? kGround : cell.learnt ? kAccent : dead ? kFaint : kText), NVG_ALIGN_CENTER, cell.learnt || picked, q.size.x - 8.f);
				}
			}
		}
	};

	/// One rack macro: LEARN, its name, its value, what it moves.
	struct Row : widget::OpaqueWidget {
		int n;
		Btn *learn, *more;
		Fader* value;
		static appcore::Macro get(int n) { return appcore::macro(coreM(), n); }
		Row(int n) : n(n) {
			learn = button(this, 0, 0, 72, 22, "LEARN", [n] { appcore::macroLearn(coreM(), appcore::macroLearning(coreM()) == n ? -1 : n); });
			learn->lit = [n] { return appcore::macroLearning(coreM()) == n; };
			learn->size = 12.f;
			value = put(this, new Fader, 78, 0, 100, 22);
			value->home = 0.f;
			value->get = [n] { return get(n).value; };
			value->set = [this, n](float v) { appcore::macroValue(coreM(), n, v, value->gesture); };
			value->value = [n] { const auto m = get(n); return string::f("%s  %.0f %%", m.name.c_str(), pct(m.value)); };
			more = button(this, 0, 0, 90, 22, "", [n] { menu(n); });
			more->dynamic = [n] { const int k = int(get(n).targets.size()); return (k ? string::f("%d setting%s", k, k > 1 ? "s" : "") : std::string("empty")) + "  ▾"; };
			more->size = 12.f, more->left = true;
		}
		static void menu(int n) {
			const appcore::Macro m = get(n);
			ui::Menu* u = menuHere();
			u->addChild(createMenuLabel("Name (8 letters, then Enter)"));
			Field* f = put(u, new Field, 0, 0, 190, 28);
			f->text = m.named ? m.name : "";
			f->placeholder = m.name;
			f->enter = [n, f] {
				appcore::macroName(coreM(), n, string::uppercase(f->text));
				if (auto* o = f->getAncestorOfType<ui::MenuOverlay>()) o->requestDelete();
			};
			u->addChild(new ui::MenuSeparator);
			for (const auto& t : m.targets)
				u->addChild(createSubmenuItem(t.text, "", [n, t](ui::Menu* s) {
					for (int p : {100, 75, 50, 25, -25, -50, -75, -100})
						s->addChild(createMenuItem(string::f("Range %+d %%", p), "", [=] { appcore::macroDepth(coreM(), n, t.index, p / 100.f); }));
					s->addChild(createMenuItem("Take it out of the macro", "", [=] { appcore::macroRemove(coreM(), n, t.index); }));
				}));
			if (m.targets.empty()) u->addChild(createMenuLabel("Nothing yet: LEARN, then turn a setting"));
			else u->addChild(createMenuItem("Empty the macro", "", [n] { appcore::macroClear(coreM(), n); }));
		}
		void step() override {
			more->box.pos.x = box.size.x - 90.f;
			value->box.size.x = box.size.x - 174.f;
			OpaqueWidget::step();
		}
	};

	Surface* surface;
	Row* rows[8];
	Btn *learn, *forget, *bank[2];
	XlPage() {
		auto is = [](std::function<bool(const appcore::Xl&)> f) { return [f] { return coreM() && f(appcore::xl(coreM())); }; };
		Btn* s = button(this, 170, 10, 70, 24, "Search", [] { appcore::xlSearch(coreM()); });
		s->size = 12.f;
		for (int k = 0; k < 2; k++) {
			bank[k] = button(this, 82 + k * 80, 39, 78, 19, k ? "9-16" : "1-8", [k] { appcore::xlBank(coreM(), k); });
			bank[k]->lit = is([k](const appcore::Xl& x) { return (x.base >= 8) == (k == 1); });
			bank[k]->tip = "The channels the eight columns play";
			bank[k]->size = 12.f, bank[k]->visible = false;
		}
		for (int k = 0; k < 9; k++) {
			Btn* b = button(this, 16 + (k % 3) * 76, 62 + (k / 3) * 30, 73, 26, string::f("%d  %s", k + 1, appcore::xlModeName(k)), [k] { appcore::xlMode(coreM(), k); });
			b->lit = is([k](const appcore::Xl& x) { return x.mode == k; });
			b->size = 12.f, b->left = true;
			if (k == 8) b->tip = "The mixer of the table CONFLUENCE: its volumes, its three bands, its crossfader";
		}
		auto pair = [&](float y, int side, const char* n, Fn f, std::function<bool(const appcore::Xl&)> lit) {
			Btn* b = button(this, 82 + side * 80, y, 78, 21, n, std::move(f));
			b->lit = is(std::move(lit)), b->size = 12.f;
			return b;
		};
		for (int k = 0; k < 2; k++) {
			pair(173, k, k ? "2" : "1", [k] { appcore::xlPlane(coreM(), k); }, [k](const appcore::Xl& x) { return x.plane == k; });
			pair(196, k, k ? "C / D" : "A / B", [k] { appcore::xlPair(coreM(), k); }, [k](const appcore::Xl& x) { return x.pair == k; })->enabled = is([](const appcore::Xl& x) { return x.mode == 1; });
		}
		learn = button(this, kX, 10, 74, 24, "LEARN", [] { appcore::xlLearn(coreM(), !appcore::xl(coreM()).learn); });
		learn->lit = is([](const appcore::Xl& x) { return x.learn; });
		forget = button(this, 0, 10, 96, 24, "Forget all", [] {
			ui::Menu* m = menuHere();
			m->addChild(createMenuItem(string::f("Forget the %d controls learnt, in every mode", appcore::xl(coreM()).learnt), "", [] { appcore::xlForgetAll(coreM()); }));
		});
		forget->enabled = is([](const appcore::Xl& x) { return x.learnt > 0; });
		forget->size = 12.f;
		surface = put(this, new Surface, kX, kHead, 480, 18 + 6 * kRow);
		for (int k = 0; k < 8; k++) rows[k] = new Row(k), addChild(rows[k]);
	}
	float macrosX() const { return kX + surface->box.size.x + 24.f; }
	void step() override {
		const float room = box.size.x - kX - 24.f - 16.f;
		surface->box.size.x = math::clamp(room * 0.62f, 400.f, 760.f);
		forget->box.pos.x = kX + surface->box.size.x - 98.f;
		bank[0]->visible = bank[1]->visible = visible && coreM() && appcore::xl(coreM()).more;
		for (int k = 0; k < 8; k++)
			rows[k]->box = Rect(Vec(macrosX(), 32.f + k * 24.f), Vec(std::min(520.f, box.size.x - macrosX() - 16.f), 22));
		Widget::step();
	}
	void draw(const DrawArgs& a) override {
		engine::Module* c = coreM();
		if (!c) return text(a.vg, 16, 22, "PUSH CORE is missing: add it to use the macros and the XL", 14.f, hex(kDim));
		const appcore::Xl x = appcore::xl(c);
		using X = appcore::Xl;
		const char* st = x.state == X::FOUND ? x.model.c_str() : x.state == X::BUSY ? "Port taken by another program" : x.state == X::ASKING ? "Searching…" : "No XL plugged in";
		dot(a.vg, Vec(22, 22), 4.f, hex(x.state == X::FOUND ? kGreen : x.state == X::BUSY ? kRed : kFaint));
		text(a.vg, 33, 22, st, 13.f, hex(kText), NVG_ALIGN_LEFT, false, 132.f);
		text(a.vg, 16, 50, "Mode", 12.f, hex(kDim));
		text(a.vg, 16, 184, "Plane", 12.f, hex(kDim));
		text(a.vg, 16, 207, "Sends", 12.f, hex(kDim));
		std::string s;
		if (!x.learn) s = "Click a control, then turn a setting: it learns it";
		else if (x.picked < 0) s = "Move or click a control of the XL";
		else s = "Turn a setting, or click again to cancel";
		text(a.vg, kX + 84, 22, s, 13.f, hex(x.learn ? kAccent : kDim), NVG_ALIGN_LEFT, false, surface->box.size.x - 190.f);
		const int m = appcore::macroLearning(c);
		text(a.vg, macrosX(), 18, m >= 0 ? "Turn the settings this macro must move" : "Macros: one knob for several settings. LEARN, then turn them", 13.f, hex(m >= 0 ? kAccent : kDim), NVG_ALIGN_LEFT, false, box.size.x - macrosX() - 16.f);
		Widget::draw(a);
	}
};
