// MIXER, the channel chosen: its EQ, its filter, its sends, its insert, its COMP and its DUCK, by the laws and the
// words of the Push's pages (core/AppBridge.hpp). Part of Shell.cpp. Three columns of rows: TONE, DUCK, and SENDS
// or INSERT.
struct MixerSide : widget::OpaqueWidget, appcore::Spots {
	struct Row {
		std::string label;
		int column, row;            // row -1: beside the title
		widget::Widget* w;
		widget::Widget* extra = nullptr;  // a small button at its end
		float room = 0.f;           // of `extra`
		int tab = -1;               // of the third column: 0 SENDS, 1 INSERT, -1 always
		bool wide = false;          // the whole column, its label not written: the button says it
		std::function<std::string()> name;  // in place of `label`; "" = the row is not there
	};
	std::vector<Row> rows;
	int tab = 0;
	std::vector<Btn*> tabs;
	engine::Module* core() const { return H().core ? H().core->m : nullptr; }
	Item* it() const { Item* i = cur(); return i && !i->core && i->ch.index >= 0 ? i : nullptr; }
	int ch() const { Item* i = it(); return i ? i->ch.index : -1; }

	bool spot(const char* word, Rect& out) override {  // "strip DUCK", "strip KILL LOW", "strip SENDS"
		if (std::strncmp(word, "strip ", 6)) return false;
		for (Btn* b : tabs) if (same(word + 6, b->label.c_str())) return place(b, b->box.zeroPos(), out);
		for (Row& r : rows) {
			if (!r.w->visible) continue;
			const std::string n = r.name ? r.name() : r.label;
			if (same(word + 6, n.c_str())) return place(r.w, r.w->box.zeroPos(), out);
			if (r.extra && same(word + 6, ("KILL " + n).c_str())) return place(r.extra, r.extra->box.zeroPos(), out);
		}
		return false;
	}
	bool says(const char* word, std::string& out) override {
		Rect r;
		if (std::strncmp(word, "strip ", 6) || !spot(word, r)) return false;
		for (Row& k : rows)
			if (k.w->visible && same(word + 6, (k.name ? k.name() : k.label).c_str())) {
				if (auto* f = dynamic_cast<Fader*>(k.w)) return out = f->value(), true;
				if (auto* b = dynamic_cast<Btn*>(k.w)) return out = b->dynamic(), out.resize(out.rfind("  ▾")), true;
			}
		return false;
	}

	Row& add(std::string label, int column, int row, widget::Widget* w, int onTab = -1) {
		addChild(w);
		Row r;
		r.label = std::move(label), r.column = column, r.row = row, r.w = w, r.tab = onTab;
		rows.push_back(r);
		return rows.back();
	}
	/// A setting that slides.
	Row& slide(std::string label, int column, int row, int set, bool centred = false, uint32_t tint = kAccent) {
		auto* f = new Fader;
		f->home = appcore::stripHome(set), f->centred = centred, f->tint = hex(tint);
		f->get = [=] { return appcore::stripPlace(core(), ch(), set); };
		f->set = [=](float v) { if (ch() >= 0) turnStrip(ch(), set, v); };
		f->value = [=] { return appcore::stripSays(core(), ch(), set); };
		f->enabled = [=] { return ch() >= 0; };
		return add(std::move(label), column, row, f);
	}
	/// A setting chosen in a list.
	static void setTo(int c, int set, int position) { turnStrip(c, set, position / float(std::max(1, appcore::stripPositions(set) - 1))); }
	int positionOf(int set) const { return int(std::lround(appcore::stripPlace(core(), ch(), set) * std::max(0, appcore::stripPositions(set) - 1))); }
	void initializeButton(Btn* b, int set, std::function<std::string(int)> word = {}) {
		if (!b->tip.empty()) b->tip += ". ";
		b->tip += "Right click: Initialize";
		b->right = [=] {
			const int c = ch();
			if (c < 0) return;
			const float v = appcore::stripHome(set);
			const int i = int(std::lround(v * std::max(0, appcore::stripPositions(set) - 1)));
			const std::string name = word ? word(i) : (appcore::stripPositions(set) ? appcore::stripPosition(set, i) : (v > 0.5f ? "ON" : "OFF"));
			menuHere()->addChild(createMenuItem("Initialize (" + name + ")", "",
				[=] { turnStrip(c, set, v); }, std::fabs(appcore::stripPlace(core(), c, set) - v) < 1e-6f));
		};
	}
	Btn* listButton(int set, std::function<std::string()> says, std::function<std::string(int)> word) {
		auto* b = new Btn;
		b->size = 12.5f, b->left = true;
		b->enabled = [=] { return ch() >= 0; };
		initializeButton(b, set, word);
		b->dynamic = [=] { return says() + "  ▾"; };
		b->action = [=] {
			ui::Menu* m = menuHere();
			const int c = ch(), now = positionOf(set);
			for (int k = 0; k < appcore::stripPositions(set); k++)
				m->addChild(createMenuItem(word(k), CHECKMARK(k == now), [=] { setTo(c, set, k); }));
		};
		return b;
	}
	/// The machines, by their channel, then what else can be listened to.
	Btn* listenButton(int set, std::function<std::string()> says, std::vector<std::pair<int, std::string>> others) {
		auto* b = new Btn;
		b->size = 12.5f, b->left = true;
		b->enabled = [=] { return ch() >= 0; };
		initializeButton(b, set);
		b->dynamic = [=] { return says() + "  ▾"; };
		b->action = [=] {
			ui::Menu* m = menuHere();
			const int c = ch(), now = positionOf(set);
			for (auto& o : others) m->addChild(createMenuItem(o.second, CHECKMARK(o.first == now), [=] { setTo(c, set, o.first); }));
			m->addChild(new ui::MenuSeparator);
			for (Item& i : H().items)
				if (i.ch.index >= 0 && (set == clairiere::ST_KEY || i.ch.index != c)) {
					const int p = clairiere::keyPosition(i.ch.index);
					m->addChild(createMenuItem(i.name, CHECKMARK(p == now), [=] { setTo(c, set, p); }));
				}
		};
		return b;
	}
	void kill(Row& r, int set) {
		auto* b = new Btn;
		addChild(b);
		b->label = "K", b->size = 11.f, b->bold = true, b->tint = hex(kRed), b->tip = "Kill: the band is gone";
		b->lit = [=] { return appcore::stripPlace(core(), ch(), set) > 0.5f; };
		b->action = [=] { if (ch() >= 0) turnStrip(ch(), set, b->lit() ? 0.f : 1.f); };
		initializeButton(b, set);
		r.extra = b, r.room = 21.f;
	}
	MixerSide() {
		using namespace clairiere;
		rows.reserve(40);
		// TONE
		kill(slide("HIGH", 0, 0, ST_HIGH, true), ST_KILL_HIGH);
		kill(slide("MID", 0, 1, ST_MID, true), ST_KILL_MID);
		kill(slide("LOW", 0, 2, ST_LOW, true), ST_KILL_LOW);
		slide("FILTER", 0, 3, ST_FILTER, true);
		slide("DRIVE", 0, 4, ST_DRIVE);
		{
			Row& r = slide("COMP", 0, 5, ST_COMP);
			Btn* b = listButton(ST_RATIO, [=] { return appcore::stripSays(core(), ch(), ST_RATIO); },
			                    [](int k) { return k ? appcore::stripPosition(ST_RATIO, k) : std::string("2A: the slow, soft one"); });
			addChild(b);
			b->dynamic = [=] { return appcore::stripSays(core(), ch(), ST_RATIO); };
			b->size = 11.f, b->left = false, b->tip = "How it holds the sound: 2A, or a ratio", r.extra = b, r.room = 34.f;
		}
		slide("GATE", 0, 6, ST_GATE);
		slide("WIDTH", 0, 7, ST_WIDTH, true);
		// DUCK
		slide("DEPTH", 1, 0, ST_DUCK, false, kDips);
		add("UNDER", 1, 1, listenButton(ST_UNDER, [=] {
			const int p = positionOf(ST_UNDER);
			return p == 0 ? (keyNow() ? std::string("The key") : std::string("The kick")) : p == 9 ? std::string("Its hits") : onChannel(p);
		}, {{0, "The key of the rack (the kick)"}, {9, "Its hits alone: a dip as short as RELEASE"}}));
		add("SHAPE", 1, 2, listButton(ST_SHAPE, [=] { return appcore::stripSays(core(), ch(), ST_SHAPE); }, [](int k) {
			static const char* const say[] = {"as turned", "a slow breath", "the classic pump", "tight, gone before the next kick"};
			return appcore::stripPosition(ST_SHAPE, k) + "   " + say[k & 3];
		}));
		slide("ATTACK", 1, 3, ST_ATTACK, false, kDips);
		slide("HOLD", 1, 4, ST_HOLD, false, kDips);
		slide("RELEASE", 1, 5, ST_RELEASE, false, kDips);
		add("BAND", 1, 6, listButton(ST_BAND, [=] { return appcore::stripSays(core(), ch(), ST_BAND); }, [](int k) {
			static const char* const say[] = {"all of the sound", "under 250 Hz", "under 120 Hz", "250 Hz to 2.5 kHz"};
			return appcore::stripPosition(ST_BAND, k) + "   " + say[k & 3];
		}));
		// SENDS, the key of the rack
		static const char* const kSend[] = {"A", "B", "C", "D"};
		for (int k = 0; k < 4; k++) {
			auto* f = new Fader;
			f->home = 0.f;
			f->get = [=] { return param(appcore::sendParam(k, ch())); };
			f->set = [=](float v) { if (ch() >= 0) turnParam(appcore::sendParam(k, ch()), v, f->gesture); };
			f->value = [=] { const float v = f->get(); return v < 0.001f ? std::string("off") : string::f("%.0f%%", v * 100.f); };
			f->enabled = [=] { return ch() >= 0; };
			add(kSend[k], 2, k, f, 0).name = [k] { return std::string(1, char('A' + k)) + " " + appcore::busName(::core::busesLink().type(k)); };
		}
		add("KEY", 2, 6, listenButton(ST_KEY, [=] {
			const int p = keyNow();
			return p == 0 ? std::string("FORÊT's kick") : p == 9 ? std::string("The clock") : onChannel(p);
		}, {{0, "FORÊT's kick"}, {9, "The clock: every beat"}}), 0).wide = true;
		add("LENGTH", 2, 7, listButton(ST_LENGTH, [=] { return appcore::stripSays(core(), ch(), ST_LENGTH); }, [](int k) {
			return k == 0 ? std::string("KEY   as long as the kick") : k == 5 ? std::string("OWN   each machine's own RELEASE") : appcore::stripPosition(ST_LENGTH, k) + "   on the tempo, back in time for the next one";
		}), 0);
		// INSERT
		{
			auto* b = new Btn;
			b->size = 12.5f, b->left = true;
			b->enabled = [=] { return ch() >= 0; };
			b->dynamic = [=] { const std::string n = appcore::insertName(core(), ch()); return (n.empty() ? "No effect" : n) + "  ▾"; };
			b->action = [=] { appcore::insertMenu(core(), ch(), menuHere()); };
			add("EFFECT", 2, 0, b, 1).wide = true;
		}
		for (int k = -1; k < 8; k++) {
			const int n = k < 0 ? -2 : k;
			auto* f = new Fader;
			f->get = [=] { return appcore::insertKnob(core(), ch(), n).place; };
			f->set = [=](float v) { if (ch() >= 0) turnInsert(ch(), n, v); };
			f->value = [=] { return appcore::insertKnob(core(), ch(), n).text; };
			f->enabled = [=] { return ch() >= 0; };
			add("", 2, 2 + k, f, 1).name = [=] { return appcore::insertKnob(core(), ch(), n).name; };
		}
		for (int k : {0, 1}) {
			Btn* b = kit::button(this, 0, 0, 60, 18, k ? "INSERT" : "SENDS", [=] { tab = k; });
			b->lit = [=] { return tab == k; };
			b->flat = true, b->size = 12.f;
			tabs.push_back(b);
		}
	}
	static constexpr float kHead = 24.f, kGap = 14.f;
	float columnW() const { return (box.size.x - 20.f - 2.f * kGap) / 3.f; }
	float columnX(int c) const { return 10.f + c * (columnW() + kGap); }
	static float labelW(const Row& r) { return r.wide ? 0.f : r.column == 2 ? 62.f : 52.f; }
	void step() override {
		const float w = columnW(), high = box.size.y - kHead - 5.f, pitch = high / 8.f;
		const bool there = it();
		int inserts = 1;
		for (Row& r : rows) if (r.tab == 1 && r.name && !r.name().empty()) inserts++;
		for (Row& r : rows) {
			r.w->visible = there && (r.tab < 0 || r.tab == tab);
			if (r.extra) r.extra->visible = there;
			if (r.w->visible && r.tab == 1 && r.name) r.w->visible = !r.name().empty();
			const float p = r.tab == 1 ? std::min(pitch, high / std::max(1, inserts)) : pitch, h = std::min(p - 4.f, 20.f), label = labelW(r);
			r.w->box = Rect(Vec(columnX(r.column) + label, kHead + r.row * p + (p - h) / 2.f), Vec(w - label - (r.extra ? r.room + 3.f : 0.f), h));
			if (r.extra) r.extra->box = Rect(Vec(r.w->box.pos.x + r.w->box.size.x + 3.f, r.w->box.pos.y), Vec(r.room, h));
			if (auto* f = dynamic_cast<Fader*>(r.w); f && r.tab == 1 && r.w->visible) {
				const auto n = appcore::insertKnob(core(), ch(), r.row == 1 ? -2 : r.row - 2);
				f->home = n.home, f->notch = n.positions > 1 ? 1.f / (n.positions - 1) : 0.02f;
			}
		}
		for (int k : {0, 1}) tabs[k]->box = Rect(Vec(columnX(2) + k * 62.f, 4), Vec(58, 18)), tabs[k]->visible = there;
		OpaqueWidget::step();
	}
	/// The name of a send under the mouse: its bus, -1 = none. A click opens it.
	int busAt(Vec p) const {
		if (tab || !it()) return -1;
		for (const Row& r : rows)
			if (r.tab == 0 && !r.wide && r.row < 4 && Rect(Vec(columnX(2), r.w->box.pos.y), Vec(labelW(r), r.w->box.size.y)).contains(p)) return r.row;
		return -1;
	}
	int over = -1;
	void onHover(const HoverEvent& e) override {
		OpaqueWidget::onHover(e);
		if ((over = busAt(e.pos)) >= 0) shell::cursor(3);
	}
	void onLeave(const LeaveEvent&) override { over = -1; }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.isConsumed() && e.getTarget() != this) return;
		if (const int b = busAt(e.pos); b >= 0 && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) mixBus = b;
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kRaised), 7.f);
		Item* i = it();
		if (!i) {
			text(a.vg, 16, box.size.y / 2, "Click the name of a machine, above its fader", 14.f, hex(kDim), NVG_ALIGN_LEFT, false, box.size.x - 32.f);
			return;
		}
		kit::box(a.vg, Rect(Vec(8, 3), Vec(box.size.x - 16, 2)), i->color, 1.f);
		const appcore::StripLook l = appcore::stripLook(core(), ch());
		auto db = [](float v) { return v > 1e-3f ? string::f("%.0f", 20.f * std::log10(v * 0.1f)) : std::string("–"); };
		const float w = columnW();
		text(a.vg, columnX(0), 14, i->name, 13.5f, i->color, NVG_ALIGN_LEFT, true, w - 76.f);
		text(a.vg, columnX(0) + w, 14, "peak " + db(l.peak) + "  avg " + db(l.mean), 11.f, hex(kDim), NVG_ALIGN_RIGHT);
		text(a.vg, columnX(1), 14, "DUCK", 12.f, hex(kText), NVG_ALIGN_LEFT, true);
		text(a.vg, columnX(1) + w, 14, l.self ? "it is the key itself" : l.twice ? "its machine ducks too" : "", 11.f, hex(kDips), NVG_ALIGN_RIGHT, false, w - 40.f);
		for (Row& r : rows)
			if (r.w->visible && !r.wide) text(a.vg, columnX(r.column), r.w->box.getCenter().y + 0.5f, r.name ? r.name() : r.label, 11.5f, hex(r.tab == 0 && !r.wide && r.row < 4 ? (over == r.row ? kAccent : kText) : kDim), NVG_ALIGN_LEFT, false, labelW(r) - 4.f);
		// What COMP and DUCK take now, on the last row of DUCK.
		const float pitch = (box.size.y - kHead - 5.f) / 8.f, y = kHead + 7.5f * pitch;
		text(a.vg, columnX(1), y + 0.5f, "TAKES", 11.5f, hex(kDim));
		const Rect bar(Vec(columnX(1) + 52.f, y - 3.f), Vec(w - 52.f - 44.f, 6));
		kit::box(a.vg, bar, hex(kGround), 2.f);
		if (l.taken > 0.05f) kit::box(a.vg, Rect(bar.pos, Vec(bar.size.x * std::min(l.taken / 24.f, 1.f), 6)), hex(kDips), 2.f);
		text(a.vg, columnX(1) + w, y + 0.5f, l.taken > 0.05f ? string::f("-%.1f dB", l.taken) : "0 dB", 11.5f, hex(l.taken > 0.05f ? kText : kDim), NVG_ALIGN_RIGHT);
		if (tab == 0) {
			const float t = kHead + 5.f * pitch;
			text(a.vg, columnX(2), t + pitch / 2, "What every duck listens to", 11.5f, hex(kText), NVG_ALIGN_LEFT, false, w);
		}
		else if (rows.empty() || appcore::insertName(core(), ch()).empty())
			text(a.vg, columnX(2), kHead + 1.5f * pitch, "One effect on this channel alone", 11.5f, hex(kDim), NVG_ALIGN_LEFT, false, w);
		OpaqueWidget::draw(a);
	}
};
