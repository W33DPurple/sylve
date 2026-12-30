// MIXER, the four buses of the sends: the strip of each return, and beside the faders what the bus is and its settings,
// those of the Push's Volume > Device > BUSES (core/AppBridge.hpp: busKnob, busPut). Part of Shell.cpp.

/// The return of a bus: its fader; its name opens its settings.
struct BusStrip : widget::OpaqueWidget, appcore::Spots {
	int bus = 0;
	Fader* fader;
	bool hover = false;
	int type() const { return ::core::busesLink().type(bus); }
	std::string name() const { return std::string(1, char('A' + bus)) + " " + appcore::busWord(type()); }
	bool spot(const char* word, Rect& out) override {  // "bus A": its name; "return A": its fader
		if (same(word, ("bus " + std::string(1, char('A' + bus))).c_str())) return place(this, Rect(Vec(), Vec(box.size.x, 26)), out);
		return same(word, ("return " + std::string(1, char('A' + bus))).c_str()) && place(fader, fader->box.zeroPos(), out);
	}
	BusStrip() {
		fader = put(this, new Fader, 0, 0, 26, 100);
		fader->vertical = true;
		fader->get = [this] { return param(appcore::returnParam(bus)); };
		fader->set = [this](float v) { turnParam(appcore::returnParam(bus), v, fader->gesture); };
		fader->enabled = [] { return H().core != nullptr; };
	}
	void step() override {
		fader->box = Rect(Vec(box.size.x / 2 - 13, 44), Vec(26, box.size.y - 74));
		if (H().core)
			if (engine::ParamQuantity* q = H().core->m->getParamQuantity(appcore::returnParam(bus))) fader->home = q->getDefaultValue();
		OpaqueWidget::step();
	}
	void onHover(const HoverEvent& e) override {
		OpaqueWidget::onHover(e);
		if ((hover = e.pos.y < 44)) shell::cursor(3);
	}
	void onLeave(const LeaveEvent&) override { hover = false; }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.isConsumed() && e.getTarget() != this) return;
		if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (mixSide && mixBus == bus) mixSide = false, mixBus = -1;
		else mixSide = true, mixBus = bus;
	}
	void draw(const DrawArgs& a) override {
		const bool shown = mixSide && mixBus == bus;
		kit::box(a.vg, box.zeroPos(), hex(shown || hover ? kHover : kPanel), 7.f);
		frame(a.vg, box.zeroPos(), hex(shown ? kAccent : kLine), 7.f);
		text(a.vg, box.size.x / 2, 17, name(), box.size.x < 60.f ? 10.5f : 12.f, hex(kText), NVG_ALIGN_CENTER, true, box.size.x - 4);
		text(a.vg, box.size.x / 2, 34, "settings", 10.5f, hex(shown || hover ? kAccent : kDim), NVG_ALIGN_CENTER, false, box.size.x - 4);
		char t[16] = "";
		::core::coreReturnText(param(appcore::returnParam(bus)), t, sizeof(t));
		text(a.vg, box.size.x / 2, box.size.y - 15, t, 11.f, hex(kDim), NVG_ALIGN_CENTER, false, box.size.x - 4);
		OpaqueWidget::draw(a);
	}
};

/// What it is and its seven settings, two columns of four.
struct BusSide : widget::OpaqueWidget, appcore::Spots {
	static constexpr float kHead = 26.f, kGap = 16.f, kLabel = 78.f, kFootH = 20.f;
	Btn *type, *shut;
	Fader* f[7];
	std::string names[7];
	int over = -1;  // 0: the type, 1 to 7
	engine::Module* c() const { return H().core ? H().core->m : nullptr; }
	int now() const { return ::core::busesLink().type(std::max(0, mixBus)); }
	/// What a name says to who meets it for the first time.
	static const char* means(const std::string& n) {
		static const struct { const char *n, *s; } k[] = {
			{"PROGRAM", "The place it copies: a hall, a room, a plate"}, {"DECAY", "How long the sound goes on after the note"},
			{"PRE-DLY", "The silence before the reverb starts: more, the dry sound stays in front"}, {"TONE", "Darker to the left, brighter to the right"},
			{"BASS", "How long the lows go on, next to the rest"}, {"DIFFUSE", "Separate echoes, or a smooth cloud"},
			{"MOD", "The tail moves, as a light chorus"}, {"SIZE", "How big the place is"}, {"TIME", "The time between two echoes, on the tempo"},
			{"FEEDBACK", "How many echoes: near the end, they do not stop"}, {"FEEDBK", "How many echoes: near the end, they do not stop"},
			{"REPEATS", "How many echoes: near the end, they do not stop"}, {"LOW CUT", "The lows under this are left out: the mix stays clear"},
			{"HI CUT", "The highs over this are left out: darker echoes"}, {"WOW", "The pitch drifts, as an old tape"},
			{"PINGPONG", "The echoes go left, then right"}, {"MODE", "How it plays"}, {"SYNC", "On the tempo, or FREE"},
			{"RATE", "How fast it moves"}, {"DEPTH", "How far it moves"}, {"WIDTH", "Narrow, or wide between the two speakers"},
			{"DRIVE", "It distorts"}, {"HOLD", "What is in it goes on for ever"}, {"FREEZE", "What is in it goes on for ever"},
			{"DAMP", "The highs die sooner"}, {"PITCH", "The tail is played higher or lower"}, {"INTERVAL", "How far the tail is moved from the note"},
			{"DENSITY", "How many grains at once"}, {"SHIMMER", "How much of the octave climbs in the tail"}, {"LOW DCY", "How long the lows go on"}, {"HI DCY", "How long the highs go on"},
		};
		for (auto& x : k) if (n == x.n) return x.s;
		return "";
	}
	bool spot(const char* word, Rect& out) override {  // "bus TYPE", "bus DECAY"
		if (mixBus < 0 || std::strncmp(word, "bus ", 4)) return false;
		if (same(word + 4, "TYPE")) return place(type, type->box.zeroPos(), out);
		for (int k = 0; k < 7; k++) if (f[k]->visible && same(word + 4, names[k].c_str())) return place(f[k], f[k]->box.zeroPos(), out);
		return false;
	}
	bool says(const char* word, std::string& out) override {
		Rect r;
		if (std::strncmp(word, "bus ", 4) || !spot(word, r)) return false;
		if (same(word + 4, "TYPE")) return out = appcore::busWord(now()), true;
		for (int k = 0; k < 7; k++) if (f[k]->visible && same(word + 4, names[k].c_str())) return out = f[k]->value(), true;
		return false;
	}
	BusSide() {
		type = kit::button(this, 0, 0, 100, 20, "", [this] {
			ui::Menu* m = menuHere();
			const int b = mixBus, n = now();
			std::string group;
			for (const appcore::BusType& t : appcore::busTypes()) {
				if (t.group != group) group = t.group, m->addChild(createMenuLabel(group));
				m->addChild(createMenuItem(t.name, CHECKMARK(t.type == n), [=] { turnBus(b, 0, float(t.type)); }));
			}
		});
		type->size = 12.5f, type->left = true;
		type->dynamic = [this] { return appcore::busWord(now()) + "  ▾"; };
		shut = kit::button(this, 0, 0, 54, 18, "CLOSE", [] { mixSide = false, mixBus = -1; });
		shut->size = 11.f;
		for (int k = 0; k < 7; k++) {
			f[k] = new Fader;
			addChild(f[k]);
			f[k]->get = [=] { return appcore::busKnob(c(), mixBus, k + 1).place; };
			f[k]->set = [=](float v) { if (mixBus >= 0) turnBus(mixBus, k + 1, v); };
			f[k]->value = [=] { return appcore::busKnob(c(), mixBus, k + 1).text; };
		}
	}
	float columnW() const { return (box.size.x - 20.f - kGap) / 2.f; }
	/// The place of setting `k` (0: the type): down the first column, then the second.
	Rect cell(int k) const {
		const float p = (box.size.y - kHead - kFootH) / 4.f, h = std::min(p - 5.f, 24.f);
		return Rect(Vec(10.f + (k / 4) * (columnW() + kGap), kHead + (k % 4) * p + (p - h) / 2.f), Vec(columnW(), h));
	}
	void step() override {
		auto after = [&](int k) { const Rect r = cell(k); return Rect(r.pos.plus(Vec(kLabel, 0)), r.size.minus(Vec(kLabel, 0))); };
		type->box = after(0);
		shut->box = Rect(Vec(box.size.x - 62, 4), Vec(54, 18));
		for (int k = 0; k < 7 && visible; k++) {
			const appcore::InsertKnob n = appcore::busKnob(c(), mixBus, k + 1);
			names[k] = n.name;
			f[k]->visible = !n.name.empty() && now() > 0;
			f[k]->box = after(k + 1), f[k]->home = n.home, f[k]->notch = n.positions > 1 ? 1.f / (n.positions - 1) : 0.02f;
		}
		over = -1;
		const Vec m = APP->scene->mousePos.minus(getAbsoluteOffset(Vec()));
		for (int k = 0; k < 8 && visible; k++) if (cell(k).contains(m)) over = k;
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		if (mixBus < 0) return;
		kit::box(a.vg, box.zeroPos(), hex(kRaised), 7.f);
		const std::string who = std::string(1, char('A' + mixBus));
		text(a.vg, 10, 14, "BUS " + who + ", for the whole rack", 13.5f, hex(kText), NVG_ALIGN_LEFT, true, box.size.x - 80.f);
		auto label = [&](int k, const std::string& s) { const Rect r = cell(k); text(a.vg, r.pos.x, r.getCenter().y + 0.5f, s, 12.f, hex(over == k ? kText : kDim), NVG_ALIGN_LEFT, false, kLabel - 6.f); };
		label(0, "TYPE");
		bool any = false;
		for (int k = 0; k < 7; k++) if (f[k]->visible) any = true, label(k + 1, names[k]);
		std::string foot = over > 0 && f[over - 1]->visible ? means(names[over - 1]) : "";
		if (foot.empty()) foot = !any ? "Off: nothing comes back from this bus. Choose a type" : "What the SENDS of the machines give it (" + who + ") comes back here. Double click: as new";
		text(a.vg, 10, box.size.y - 11, foot, 12.f, hex(kDim), NVG_ALIGN_LEFT, false, box.size.x - 20.f);
		OpaqueWidget::draw(a);
	}
};
