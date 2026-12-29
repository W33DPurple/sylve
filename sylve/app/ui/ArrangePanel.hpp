// Under the tracks of the ARRANGEMENT (28/12): what is done to what is chosen, on six tabs, as on the pages of the
// machines. What was only in the right clicks is here. Included by Arrangement.cpp, after ArrangePage.
//   BLOCK       the block of a machine and its patterns, to drag onto its line; a piece of sound
//   NOTES       opens the notes of the block, in this place
//   CURVES      every setting of the machine: a click gives it a line; what is done to a curve
//   MIX         muted, solo and level over the zone; the channel
//   AUDIO       the audio tracks: record, input, gain
//   WHOLE SONG  its parts, its time, what a hand did tidied

/// Buttons side by side, as wide as their words; at the end, a line more.
struct ArrPen {
	ArrangePage& p;
	float x, y, end;
	float h = 23.f, from = 0.f;
	ArrPen(ArrangePage& page, float x0, float y0, float right) : p(page), x(x0), y(y0), end(right), from(x0) {}
	void line() { x = from, y += h + 4.f; }
	void b(const std::string& s, bool lit, Fn f, bool ok = true, NVGcolor tint = hex(kAccent), float w = 0.f) {
		if (w <= 0.f) w = textW(p.vg, s, 13.f, true) + 15.f;
		if (x + w > end + 0.5f && x > from) line();
		p.btn(Rect(Vec(x, y), Vec(w, h)), s, lit, std::move(f), ok, tint);
		x += w + 4.f;
	}
	void t(const std::string& s, NVGcolor c = hex(kDim)) {
		const float w = textW(p.vg, s, 12.f) + 7.f;
		if (x + w > end && x > from) line();
		text(p.vg, x, y + h / 2 + 0.5f, s, 12.f, c), x += w;
	}
	void gap(float w = 8.f) { x += w; }
};
/// A block of the panel with its name: the place in it.
static Rect arrGroup(ArrangePage& p, Rect r, const std::string& name, NVGcolor c = hex(kDim)) {
	kit::box(p.vg, r, hex(kGround, 0.75f), 6.f), frame(p.vg, r, hex(kLine), 6.f);
	text(p.vg, r.pos.x + 9.f, r.pos.y + 10.f, name, 11.5f, c, NVG_ALIGN_LEFT, true, r.size.x - 16.f);
	return Rect(r.pos.plus(Vec(8.f, 20.f)), r.size.minus(Vec(16.f, 25.f)));
}
/// An encoder with its ring, as on the machines: dragged up and down, or the wheel; a double click puts it back.
static void arrKnob(ArrangePage& p, Vec c, float r, const std::string& name, const std::string& says, float v, float home, bool ok, std::function<void(float, bool)> f) {
	NVGcontext* vg = p.vg;
	v = math::clamp(v, 0.f, 1.f);
	const float a0 = float(M_PI) * 0.75f, a1 = float(M_PI) * 2.25f, a = a0 + (a1 - a0) * v, dim = ok ? 1.f : 0.35f;
	auto arc = [&](float from, float to, NVGcolor k) {
		if (to - from < 0.01f) return;
		nvgBeginPath(vg), nvgArc(vg, c.x, c.y, r + 4.f, from, to, NVG_CW), nvgLineCap(vg, NVG_ROUND), nvgStrokeWidth(vg, 2.6f), nvgStrokeColor(vg, k), nvgStroke(vg);
	};
	arc(a0, a1, hex(kLine, dim)), arc(a0, a, hex(kAccent, dim));
	nvgBeginPath(vg), nvgCircle(vg, c.x, c.y, r);
	nvgFillPaint(vg, nvgRadialGradient(vg, c.x - r * 0.3f, c.y - r * 0.4f, r * 0.1f, r * 1.3f, hex(0x4A3C30, dim), hex(0x1B1510, dim))), nvgFill(vg);
	nvgStrokeWidth(vg, 1.f), nvgStrokeColor(vg, hex(0x000000, 0.6f)), nvgStroke(vg);
	nvgBeginPath(vg), nvgMoveTo(vg, c.x + std::cos(a) * r * 0.35f, c.y + std::sin(a) * r * 0.35f), nvgLineTo(vg, c.x + std::cos(a) * r * 0.88f, c.y + std::sin(a) * r * 0.88f);
	nvgStrokeWidth(vg, 2.2f), nvgStrokeColor(vg, hex(kText, dim)), nvgStroke(vg);
	text(vg, c.x, c.y - r - 12.f, name, 11.5f, hex(ok ? kDim : kFaint), NVG_ALIGN_CENTER, true);
	text(vg, c.x, c.y + r + 13.f, says, 12.f, hex(ok ? kText : kFaint), NVG_ALIGN_CENTER, true);
	const Rect at(c.minus(Vec(r + 8.f, r + 8.f)), Vec(2 * r + 16.f, 2 * r + 16.f));
	p.words.push_back({name + " knob", at});
	if (!ok) return;
	ArrangePage::Zone z;
	z.r = at, z.turn = std::move(f), z.from = v, z.home = home;
	p.zones.push_back(std::move(z));
}
/// A list that is longer than its place: the wheel, and a thin bar.
struct ArrList {
	ArrangePage& p;
	Rect r;
	float* down;
	ArrList(ArrangePage& page, Rect place, float* d) : p(page), r(place), down(d) {
		p.inside = &r;
		nvgSave(p.vg), nvgIntersectScissor(p.vg, r.pos.x, r.pos.y, r.size.x, r.size.y);
	}
	/// `bottom`: where the last line ends, as if nothing were hidden.
	void close(float bottom) {
		nvgRestore(p.vg);
		p.inside = nullptr;
		const float all = bottom + *down - r.pos.y, most = std::max(0.f, all - r.size.y);
		*down = std::min(*down, most);
		if (most <= 0.f) return;
		p.scrolls.push_back({r, down, most});
		const float h = std::max(14.f, r.size.y * r.size.y / all);
		kit::box(p.vg, Rect(Vec(r.pos.x + r.size.x - 3.f, r.pos.y + (r.size.y - h) * *down / most), Vec(3.f, h)), hex(kDim, 0.7f), 1.5f);
	}
};
static float arrDb(float v) { return -24.f + 36.f * v; }
static float arrOfDb(float db) { return (db + 24.f) / 36.f; }
static void arrField(ArrangePage& p, const std::string& now, std::function<void(std::string)> done) { ArrangePage::fieldIn(createMenu(), now, std::move(done)); (void) p; }

// --- BLOCK

/// The patterns of a machine, or the scenes: a click, the zone plays it; dragged onto the line, a block.
static void arrPatterns(ArrangePage& p, const Track& q, Rect r, float now) {
	const bool scenes = q.what == Track::SCENES;
	const int n = scenes ? session::kScenes : q.inst->patterns.count.load();
	uint32_t used = scenes ? 0u : q.inst->patterns.used.load(), inSong = 0;
	if (scenes)
		for (const Track& t : p.tracks) if (t.what == Track::MACHINE && t.inst) used |= t.inst->patterns.used.load();
	if (const Lane* l = p.song().find(q.main(), q.id))
		for (const arr::Ev& e : l->ev) if (e.v >= 0.f && e.v < 32.f) inSong |= 1u << int(e.v);
	const int across = n > 8 ? 16 : 8, rows = (n + across - 1) / across;
	const float w = std::min(78.f, (r.size.x + 4.f) / across), h = std::min(26.f, (r.size.y + 4.f) / std::max(1, rows));
	const int playing = scenes ? core::SongLink::get().playing.load() : q.inst->patterns.current.load();
	for (int k = 0; k < n; k++) {
		const Rect c(r.pos.plus(Vec((k % across) * w, (k / across) * h)), Vec(w - 4.f, h - 4.f));
		const bool full = (used >> k) & 1u, here = now == float(k);
		const NVGcolor col = scenes ? nvgHSL(std::fmod(0.08f + 0.13f * k, 1.f), 0.45f, 0.55f) : q.color;
		kit::box(p.vg, c, here ? col : full ? alpha(col, p.over(c) ? 0.55f : 0.36f) : hex(p.over(c) ? kHover : kRaised), 4.f);
		if (playing == k) frame(p.vg, c, hex(kGreen), 4.f, 1.4f);
		const std::string name = ArrangePage::valueName(q, float(k));
		text(p.vg, c.getCenter().x, c.getCenter().y + 0.5f, name, 12.5f, here ? hex(kGround) : hex(full ? kText : kFaint), NVG_ALIGN_CENTER, true, w - 8.f);
		if ((inSong >> k) & 1u) dot(p.vg, c.pos.plus(Vec(c.size.x - 5.f, 5.f)), 1.8f, here ? hex(kGround) : hex(kText));  // it is in the song
		ArrangePage::Zone z;
		z.r = c, z.click = [&p, q, k] { p.playHere(q, k); }, z.carry = Carry{scenes ? Carry::SCENE : Carry::PATTERN, q.id, k};
		p.zones.push_back(std::move(z));
		p.words.push_back({(scenes ? "scene " : q.name + " pattern ") + (scenes ? session::sceneTag(k) : ArrangePage::tagOf(q.inst, k)), c});
	}
}
static void arrBlock(ArrangePage& p, Rect r, int f) {
	const Track q = p.tracks[size_t(f)];
	int32_t a = p.selA, b = p.selB;
	float v = arr::kNone;
	const bool on = p.selOn && p.selected(q), block = on && p.blockAt(f, p.selA, a, b, v) && v >= 0.f && a == p.selA && b == p.selB;
	const int32_t one = std::max<int32_t>(1, int32_t(p.bar()));
	const std::string bars = !p.selOn ? "" : string::f(p.selB - p.selA > one ? "bars %d to %d" : "bar %d", p.selA / one + 1, (p.selB + one - 1) / one);
	const float left = 372.f;
	const Rect g = arrGroup(p, Rect(r.pos, Vec(left, r.size.y)), !p.selOn ? "NOTHING CHOSEN" : (p.sel.size() == 1 ? p.sel[0].name : string::f("%d LINES", int(p.sel.size()))) + (block ? "  " + ArrangePage::valueName(q, v) : "") + ",  " + bars, on ? q.color : hex(kDim));
	ArrPen w(p, g.pos.x, g.pos.y, g.pos.x + g.size.x);
	const int32_t at = block ? p.place > a && p.place < b ? p.place : p.song().floorBar(a + (b - a) / 2) > a ? p.song().floorBar(a + (b - a) / 2) : a + (b - a) / 2 : -1;
	if (q.what == Track::MACHINE) {
		w.b("Edit its notes", false, [&p, q, a, b, v] { p.openBlock(q, a, b, int(v), true); }, block && ArrangePage::writes(q));
		w.b("Make it its own copy", false, [&p, q, a, b, v] { p.ownCopy(q, a, b, int(v)); }, block && q.inst);
	}
	w.b("Cut it in two", false, [&p, q, at] { if (const int k = p.rowOf(q); k >= 0) p.cutBlocks(k, at); }, block && at > a && at < b);
	w.b("Repeat", false, [&p] { p.twice(); }, p.selOn);
	w.b("Loop here", false, [&p] { p.loopOn(p.selA, p.selB); }, p.selOn);
	w.b("Copy", false, [&p] { p.copy(); }, p.selOn);
	w.b("Cut", false, [&p] { p.cut(); }, p.selOn);
	w.b("Paste", false, [&p] { p.paste(p.place); }, bool(p.clip));
	w.b("Remove", false, [&p] { p.erase(); }, p.selOn);
	w.line(), w.t("A new block:");
	for (const int n : {1, 2, 4, 8, 16}) w.b(string::f("%d", n), p.newBars == n, [&p, n] { p.newBars = n; }, true, hex(kAccent), 26.f);
	w.t("bars");
	if (q.what == Track::MACHINE)
		w.b("+ Empty block", false, [&p, q] {
			const int32_t t = p.selOn && p.selected(q) ? p.selA : p.place;
			p.newBlock(q, t, std::min(t + p.newBars * int32_t(p.bar()), p.emptyTo(q, t)));
		}, ArrangePage::writes(q));

	const Rect h = arrGroup(p, Rect(r.pos.plus(Vec(left + 8.f, 0.f)), Vec(r.size.x - left - 8.f, r.size.y)),
		q.what == Track::SCENES ? "SCENES: drag one onto its line, every machine follows it" : q.what == Track::MACHINE ? "PATTERNS OF " + q.name + ": drag one onto its line, or press it for the zone" : "", q.what == Track::MACHINE ? q.color : hex(kDim));
	const bool can = q.what == Track::SCENES || (q.what == Track::MACHINE && q.inst && q.inst->patterns.count.load() > 0);
	if (!can) return text(p.vg, h.pos.x + 2.f, h.getCenter().y, "Click the line of a machine, or SCENES: what it can play comes here", 13.f, hex(kFaint), NVG_ALIGN_LEFT, false, h.size.x);
	arrPatterns(p, q, Rect(h.pos, h.size.minus(Vec(0.f, 27.f))), on ? v : arr::kNone);
	ArrPen u(p, h.pos.x, h.pos.y + h.size.y - 22.f, h.pos.x + h.size.x);
	u.h = 22.f;
	if (q.what == Track::MACHINE) {
		u.b("Silent here", v == arr::kStop && on, [&p] { p.paint(arr::PATTERN, arr::kStop); }, on && q.inst->patterns.stoppable.load());
		u.b("As the scene says", false, [&p] { p.paint(arr::PATTERN, arr::kNone); }, on);
	}
	else u.b("No scene here", false, [&p] { p.edit([&](Song& s) { s.paint(arr::SCENE, -1, "", p.selA, p.selB, arr::kNone); }); }, on);
	u.t("  bright: it holds something   dot: it is in the song   green: it plays now", hex(kFaint));
}
/// A piece of sound: what is done to it.
static void arrPiece(ArrangePage& p, Rect r, const Track& q) {
	const int k = int(q.id);
	const arr::AudioClip* now = p.selOn && p.selected(q) ? A().song.audio.at(k, p.selA) : nullptr;
	const Rect g = arrGroup(p, r, now ? system::getFilename(now->file) : q.name + ": no piece chosen", q.color);
	if (!now) {
		ArrPen w(p, g.pos.x, g.pos.y + 4.f, g.pos.x + g.size.x);
		w.b("Put a file here…", false, [&p, k] { if (const std::string f = ArrangePage::askFile(); !f.empty()) p.lay(k, p.place, {f}); });
		w.t("  or drop a WAV on its line; or its red dot, then Record", hex(kFaint));
		return;
	}
	const arr::AudioClip c = *now;
	const auto s = W().sound(c.file);
	arrKnob(p, Vec(g.pos.x + 30.f, g.pos.y + 44.f), 19.f, "GAIN", string::f("%+.1f dB", c.gain), arrOfDb(c.gain), arrOfDb(0.f), true, [&p, q](float v, bool fresh) {
		p.turned(fresh, [&](Song& song) { for (arr::AudioClip& x : song.audio.clips) if (x.track == int(q.id) && p.selA >= x.t && p.selA < x.end()) x.gain = std::round(arrDb(v) * 2.f) / 2.f; });
	});
	ArrPen w(p, g.pos.x + 74.f, g.pos.y, g.pos.x + g.size.x);
	const int32_t at = p.place > c.t && p.place < c.end() ? p.place : c.t + c.len / 2;
	w.b("Cut it in two", false, [&p, c, q, at] { p.select(c.t, c.end(), {q}), p.split(at); }, c.len > 6);
	w.b("Repeat", false, [&p] { p.twice(); });
	w.b("Copy", false, [&p] { p.copy(); }), w.b("Paste", false, [&p] { p.paste(p.place); }, bool(p.clip)), w.b("Remove", false, [&p] { p.erase(); });
	w.gap(), w.b("Muted", c.muted, [&p, c] { p.change(c, [](arr::AudioClip& x) { x.muted = !x.muted; }); });
	w.b("Loop", c.loop > 0, [&p, c, s] {
		p.change(c, [&](arr::AudioClip& x) {
			const int32_t n = s->ready() ? ArrangePage::ticksOf(*s, c.bpm) : c.len;
			if (!x.loop) return void(x.loop = n);
			x.loop = 0, x.in = std::min(x.in, n - 1), x.len = std::min(x.len, n - x.in);
		});
	});
	w.b("No fades", false, [&p, c] { p.change(c, [](arr::AudioClip& x) { x.fadeIn = x.fadeOut = 0; }); }, c.fadeIn || c.fadeOut);
	w.b("Another file…", false, [&p, c] { if (const std::string f = ArrangePage::askFile(); !f.empty()) p.change(c, [&](arr::AudioClip& x) { x.file = system::getAbsolute(f); }); });
	w.line(), w.t("ITS TEMPO");
	w.b("Follow the song", c.follow, [&p, c, s] { c.follow ? p.retimed(c, ArrangePage::tempoAt(A().song, c.t), false) : p.retimed(c, ArrangePage::tempoOf(*s, c.file, c.bpm), true); });
	if (!c.follow) return;
	w.b(string::f("%.5g bpm", c.bpm), false, [&p, c] { arrField(p, string::f("%.5g", c.bpm), [&p, c](std::string v) { if (const double b = std::atof(v.c_str()); b >= 20.0 && b <= 999.0) p.retimed(c, b, true); else p.say("A tempo from 20 to 999", true); }); });
	w.b("Half", false, [&p, c] { p.retimed(c, c.bpm / 2.0, true); }), w.b("Twice", false, [&p, c] { p.retimed(c, c.bpm * 2.0, true); });
	if (s->bpm > 0.f) w.b(string::f("As found: %.5g", s->bpm), std::fabs(c.bpm - s->bpm) < 0.01, [&p, c, s] { p.retimed(c, s->bpm, true); });
	w.b("The song's", false, [&p, c] { p.retimed(c, ArrangePage::tempoAt(A().song, c.t), true); });
	if (!s->ready()) return;
	w.line(), w.t("The whole file lasts");
	for (const int n : {1, 2, 4, 8, 16, 32})
		if (const double b = n * double(A().song.bar) / arr::kBeat * 60.0 / s->seconds(); b >= 40.0 && b <= 260.0) w.b(string::f("%d", n), std::fabs(b - c.bpm) < 0.05, [&p, c, b] { p.retimed(c, b, true); }, true, hex(kAccent), 30.f);
	w.t("bars");
}

// --- CURVES

static void arrCurves(ArrangePage& p, Rect r, int f) {
	const Track q = p.tracks[size_t(f)];
	Panel& s = p.panel;
	Instrument* inst = q.inst;
	const std::string owner = q.what == Track::CURVE ? q.owner : q.name;
	const bool machine = (q.what == Track::MACHINE || q.what == Track::CURVE) && q.id >= 0;
	if (s.of != q.id || system::getTime() - s.asked > 1.0) {
		if (s.of != q.id) s.pagesDown = s.setsDown = 0.f, s.page.clear();
		s.of = q.id, s.asked = system::getTime(), s.sets = machine && inst ? appeng::settingsOf(inst) : std::vector<appeng::Setting>();
	}
	// what is done to the curve chosen
	const Lane* l = q.lines() ? p.song().find(q.main(), q.id, q.set.key, q.set.how) : nullptr;
	const int n = l ? int(l->ev.size()) : 0;
	const float left = 372.f;
	const Rect g = arrGroup(p, Rect(r.pos, Vec(left, r.size.y)), q.lines() ? (q.what == Track::CURVE ? owner + ", " : "") + q.name : "NO CURVE CHOSEN: click one, or a setting on the right", q.lines() ? q.color : hex(kDim));
	ArrPen w(p, g.pos.x, g.pos.y, g.pos.x + g.size.x);
	w.b("Lines", !p.drawing, [&p] { p.drawing = false; }), w.b("Steps", p.drawing, [&p] { p.drawing = true; });
	w.gap(4.f);
	const struct { int32_t t; const char* name; } grids[] = {{24, "1/4"}, {12, "1/8"}, {6, "1/16"}, {3, "1/32"}};
	for (const auto& k : grids) w.b(k.name, p.grid == k.t, [&p, t = k.t] { p.grid = t; }, true, hex(kAccent), 36.f);
	w.line();
	const bool on = q.lines(), zone = on && p.selOn;
	const float v = on ? ArrangePage::nowOf(q) : arr::kNone;
	w.t("THE ZONE");
	w.b("Rise", false, [&p, q] { p.ramp(q, true); }, zone), w.b("Fall", false, [&p, q] { p.ramp(q, false); }, zone);
	w.b(on && v >= 0.f ? "Hold " + ArrangePage::says(q, v) : "Hold the value", false, [&p, q, v] { p.edit([&](Song& o) { p.start(o), o.lane(q.bare()).write(p.selA, p.selB, {{0, v, arr::kHold}}); }); }, zone && v >= 0.f);
	w.b("Fewer points", false, [&p, q] { p.fewer(q); }, zone && n);
	w.line();
	const int pt = p.hit.point, seg = p.hit.seg;
	const bool part = on && seg >= 0 && seg + 1 < n && l->ev[size_t(seg)].v >= 0.f && l->ev[size_t(seg) + 1].v >= 0.f;
	const int8_t bend = part ? l->ev[size_t(seg)].bend : arr::kHold;
	w.t("TO THE NEXT POINT");
	const struct { const char* name; int8_t to; bool lit; } ways[] = {{"Straight", 0, part && bend == 0}, {"Slow, fast", 45, part && bend > 0}, {"Fast, slow", -45, part && bend < 0 && bend != arr::kHold}, {"Held", arr::kHold, part && bend == arr::kHold}};
	for (const auto& k : ways) w.b(k.name, k.lit, [&p, q, seg, to = k.to] { p.shape(q, seg, to); }, part);
	w.line();
	w.b("Remove this point", false, [&p, q, pt] { p.removePoint(q, pt), p.hit = {}; }, on && pt >= 0 && pt < n);
	w.b("Remove this curve", false, [&p, q] {
		p.levels.erase(q.id);
		if (q.what == Track::MACRO) p.macros.erase(q.id);
		p.edit([&](Song& o) { o.lane(q.bare()).ev.clear(); });
	}, on && n);
	if (q.what == Track::CURVE && q.kind == arr::CONTROL && inst) {
		auto loop = std::make_unique<core::AutoLane>();
		w.b("Copy the Push loop here", false, [&p, q] { p.loopHere(q); }, inst->appLane(q.set.key, *loop));
	}

	// every setting: its page, then itself
	const Rect h = arrGroup(p, Rect(r.pos.plus(Vec(left + 8.f, 0.f)), Vec(r.size.x - left - 8.f, r.size.y)), machine ? "SETTINGS OF " + owner + ": press one, it gets its line in the song" : "MACROS: press one, it gets its line in the song", machine ? q.color : hex(kDim));
	auto macros = [&](ArrPen& u) {
		if (!H().core) return;
		for (int k = 0; k < appcore::kMacros; k++) {
			const appcore::Macro c = appcore::macro(H().core->m, k);
			u.b(string::f("%s  %.0f %%", c.name.c_str(), c.value * 100.f), A().song.find(arr::MACRO, k) != nullptr, [&p, k, v = c.value] {
				p.addCurve(Lane{arr::MACRO, k, "", {}, -1, 0, ""}, false, v);
				Track t{Track::MACRO, k, "", hex(kText)};
				p.aimAt(t);
			});
		}
	};
	if (!machine) {
		ArrPen u(p, h.pos.x, h.pos.y, h.pos.x + h.size.x);
		return macros(u);
	}
	std::vector<std::string> pages;
	const appeng::Setting last = inst && A().turned.module == q.id ? appeng::settingOf(inst, A().turned.how, A().turned.key) : appeng::Setting();
	if (last) pages.push_back("LAST TURNED");
	pages.push_back("LEVEL, MACROS");
	for (const appeng::Setting& c : s.sets) if (std::find(pages.begin(), pages.end(), c.where) == pages.end()) pages.push_back(c.where);
	if (std::find(pages.begin(), pages.end(), s.page) == pages.end()) s.page = pages.size() > 1 ? pages[last ? 0 : 1] : pages[0];
	const float wide = 176.f;
	{
		ArrList list(p, Rect(h.pos, Vec(wide, h.size.y)), &s.pagesDown);
		float y = h.pos.y - s.pagesDown;
		for (const std::string& name : pages) p.btn(Rect(Vec(h.pos.x, y), Vec(wide - 8.f, 21.f)), name, s.page == name, [&s, name] { s.page = name, s.setsDown = 0.f; }), y += 24.f;
		list.close(y);
	}
	const Rect in(h.pos.plus(Vec(wide + 6.f, 0.f)), h.size.minus(Vec(wide + 6.f, 0.f)));
	ArrList list(p, in, &s.setsDown);
	ArrPen u(p, in.pos.x, in.pos.y - s.setsDown, in.pos.x + in.size.x - 8.f);
	auto one = [&](const appeng::Setting& c) {
		const float now = appeng::settingNow(inst, c.how, c.key);
		u.b(c.name + "  " + appeng::settingSays(inst, c, now), A().song.find(arr::CONTROL, q.id, c.key, c.how) != nullptr, [&p, c, now, id = q.id, owner, inst] {
			p.addCurve(Lane{arr::CONTROL, id, owner, {}, c.key, c.how, c.name}, c.steps > 0, now);
			Track t{Track::CURVE, id, c.name, hex(kText)};
			t.inst = inst, t.kind = arr::CONTROL, t.set = c, t.owner = owner;
			p.aimAt(t);
		}, now >= 0.f);
	};
	if (s.page == "LAST TURNED") one(last);
	else if (s.page == "LEVEL, MACROS") {
		const Item* i = H().find(q.id);
		const int level = !i ? -1 : i->core ? appcore::coreParams().master : i->ch.level;
		if (H().core && level >= 0) {
			const float now = H().core->m->params[level].getValue();
			u.b(string::f("Level  %.0f %%", now * 100.f), p.leveled(q.id), [&p, now, owner, id = q.id] {
				p.addCurve(Lane{arr::LEVEL, id, owner, {}, -1, 0, ""}, false, now);
				Track t{Track::CURVE, id, "Level", hex(kText)};
				t.kind = arr::LEVEL, t.owner = owner;
				p.aimAt(t);
			});
		}
		macros(u);
	}
	else for (const appeng::Setting& c : s.sets) if (c.where == s.page) one(c);
	list.close(u.y + u.h);
}

// --- MIX

static void arrMix(ArrangePage& p, Rect r, int f) {
	Track q = p.tracks[size_t(f)];
	if (q.what == Track::CURVE) for (const Track& t : p.tracks) if (t.what == Track::MACHINE && t.id == q.id) { q = t; break; }
	const Item* i = q.what == Track::MACHINE ? H().find(q.id) : nullptr;
	if (!i) {
		const Rect g = arrGroup(p, r, q.name);
		return text(p.vg, g.pos.x + 2.f, g.getCenter().y, q.what == Track::AUDIO ? "The channel and the gain of an audio track are in AUDIO" : "Click the line of a machine: muted here, its level, its channel", 13.f, hex(kFaint), NVG_ALIGN_LEFT, false, g.size.x);
	}
	const bool zone = p.selOn && p.selected(q);
	const float left = 372.f;
	const Rect g = arrGroup(p, Rect(r.pos, Vec(left, r.size.y)), q.name + (zone ? string::f(", bars %d to %d", int(p.selA / p.bar()) + 1, int(std::ceil(p.selB / p.bar()))) : ": drag a zone on its line first"), q.color);
	auto now = [&](arr::Kind k) { const Lane* l = p.song().find(k, q.id); return l && zone ? l->at(p.selA) : arr::kNone; };
	const int level = i->core ? appcore::coreParams().master : i->ch.level;
	const float mix = H().core && level >= 0 ? H().core->m->params[level].getValue() : 0.7f, lv = now(arr::LEVEL) >= 0.f ? now(arr::LEVEL) : mix;
	arrKnob(p, Vec(g.pos.x + 30.f, g.pos.y + 44.f), 19.f, "LEVEL", string::f("%.0f %%", lv * 100.f), lv, mix, zone && level >= 0, [&p, q](float v, bool fresh) {
		p.turned(fresh, [&](Song& s) { s.paint(arr::LEVEL, q.id, q.name, p.selA, p.selB, v); });
	});
	ArrPen w(p, g.pos.x + 74.f, g.pos.y, g.pos.x + g.size.x);
	const float m = now(arr::MUTE), o = now(arr::SOLO);
	if (i->ch.mute >= 0) {
		w.b("Muted here", m > 0.5f, [&p] { p.paint(arr::MUTE, 1.f); }, zone, hex(kRed)), w.b("Heard here", m >= 0.f && m <= 0.5f, [&p] { p.paint(arr::MUTE, 0.f); }, zone);
		w.b("As the mixer", false, [&p] { p.paint(arr::MUTE, arr::kNone); }, zone && m >= 0.f), w.line();
		w.b("Solo here", o > 0.5f, [&p] { p.paint(arr::SOLO, 1.f); }, zone), w.b("No solo here", o >= 0.f && o <= 0.5f, [&p] { p.paint(arr::SOLO, 0.f); }, zone), w.line();
	}
	w.b("The mixer's level now", false, [&p, mix] { p.paint(arr::LEVEL, mix); }, zone && level >= 0);
	w.b("Draw its level", p.leveled(q.id), [&p, q, mix] {
		p.addCurve(Lane{arr::LEVEL, q.id, q.name, {}, -1, 0, ""}, false, mix);
		Track t{Track::CURVE, q.id, "Level", hex(kText)};
		t.kind = arr::LEVEL, t.owner = q.name;
		p.aimAt(t), p.panel.tab = Panel::CURVES;
	}, level >= 0);

	const Rect h = arrGroup(p, Rect(r.pos.plus(Vec(left + 8.f, 0.f)), Vec(r.size.x - left - 8.f, r.size.y)), "ITS CHANNEL OF THE MIXER: machines on the same one take turns there, or play together", q.color);
	if (i->core || i->ch.index < 0) return text(p.vg, h.pos.x + 2.f, h.getCenter().y, i->core ? "This is the master" : "It has no channel", 13.f, hex(kFaint));
	const float cw = (h.size.x + 4.f) / 8.f, ch = 27.f;
	for (int c = 0; c < 16; c++) {
		int n = 0;
		const std::string who = onThatChannel(c, &n);
		p.btn(Rect(h.pos.plus(Vec((c % 8) * cw, (c / 8) * ch)), Vec(cw - 4.f, ch - 4.f)), string::f("%d", c + 1) + (who.empty() ? "" : "  " + who), c == i->ch.index, [id = q.id, c] { putOnChannel(id, c); }, c == i->ch.index || n < appcore::kOnChannel);
	}
	ArrPen u(p, h.pos.x, h.pos.y + 2 * ch + 2.f, h.pos.x + h.size.x);
	u.b("A channel of its own", !appcore::channelByHand(i->m), [id = q.id] { putOnChannel(id, -1); });
	u.t("  They share its fader, EQ, sends and insert; up to four", hex(kFaint));
}

// --- AUDIO

static void arrAudio(ArrangePage& p, Rect r, int f) {
	const Song& s = A().song;
	const Track& q = p.tracks[size_t(f)];
	int k = q.what == Track::AUDIO ? int(q.id) : -1;
	for (int t = 0; k < 0 && t < arr::kAudioTracks; t++) if (s.audio.tracks[t].on) k = t;
	const float left = 236.f;
	const Rect g = arrGroup(p, Rect(r.pos, Vec(left, r.size.y)), "AUDIO TRACKS");
	ArrPen w(p, g.pos.x, g.pos.y, g.pos.x + g.size.x);
	const auto rec = W().recording();
	w.b("+ Audio track", false, [&p] { p.addTrack(); });
	w.b(rec == appeng::AudioTracks::NO ? "● Record" : rec == appeng::AudioTracks::WAITING ? "● Waits…" : rec == appeng::AudioTracks::ROLLING ? "● End" : "Writing…", rec != appeng::AudioTracks::NO, [&p] { p.recordPressed(); }, k >= 0, hex(kRed));
	w.line();
	for (int t = 0; t < arr::kAudioTracks; t++)
		if (const arr::AudioTrack& a = s.audio.tracks[t]; a.on)
			w.b((((W().armed >> t) & 1u) ? "● " : "") + a.name, t == k, [&p, t, name = a.name] { p.aimAt(Track{Track::AUDIO, t, name, hex(kText)}); }, true, hex(kAccent), 70.f);
	const Rect h = arrGroup(p, Rect(r.pos.plus(Vec(left + 8.f, 0.f)), Vec(r.size.x - left - 8.f, r.size.y)), k >= 0 ? s.audio.tracks[k].name : "NO AUDIO TRACK YET");
	if (k < 0) return text(p.vg, h.pos.x + 2.f, h.getCenter().y, "Drop a WAV on the song, or add a track to record a voice, a guitar, another synth", 13.f, hex(kFaint), NVG_ALIGN_LEFT, false, h.size.x);
	const arr::AudioTrack t = s.audio.tracks[k];
	arrKnob(p, Vec(h.pos.x + 30.f, h.pos.y + 44.f), 19.f, "GAIN", string::f("%+.1f dB", t.gain), arrOfDb(t.gain), arrOfDb(0.f), true, [&p, k](float v, bool fresh) { p.turned(fresh, [&](Song& o) { o.audio.tracks[k].gain = std::round(arrDb(v) * 2.f) / 2.f; }); });
	ArrPen u(p, h.pos.x + 74.f, h.pos.y, h.pos.x + h.size.x);
	u.b("● Its red dot", (W().armed >> k) & 1u, [&p, k] { p.arm(k); }, true, hex(kRed));
	u.b("Muted", t.muted, [&p, k] { p.edit([&](Song& o) { o.audio.tracks[k].muted = !o.audio.tracks[k].muted; }); });
	u.b("Hear the input", (W().hear >> k) & 1u, [k] { W().hear ^= 1u << k; });
	const int n = H().audio ? std::min(8, H().audio->getNumInputs()) : 0;
	auto set = [&p, k](int in, bool two) { p.edit([&](Song& o) { o.audio.tracks[k].input = in, o.audio.tracks[k].stereo = two; }); };
	u.gap(), u.t(n ? "INPUT" : "This sound card has no input: another one in SETTINGS", hex(n ? kDim : kFaint));
	for (int i = 0; i < n; i++) u.b(string::f("%d", i + 1), t.input == i && !t.stereo, [set, i] { set(i, false); }, true, hex(kAccent), 24.f);
	for (int i = 0; i + 1 < n; i += 2) u.b(string::f("%d+%d", i + 1, i + 2), t.input == i && t.stereo, [set, i] { set(i, true); });
	u.line(), u.t("CHANNEL");
	for (int c = 0; c < 16; c++) u.b(string::f("%d", c + 1), t.channel == c, [&p, k, c] { p.edit([&](Song& o) { o.audio.tracks[k].channel = c; }); }, true, hex(kAccent), 25.f);
	u.line(), u.t("WHAT IS RECORDED COMES");
	const float rate = std::max(8000.f, APP->engine->getSampleRate());
	auto late = [rate](float ms) { W().trim = math::clamp(W().trim.load() + int(std::lround(ms * 0.001f * rate)), -20000, 20000); };
	u.b("10 ms later", false, [late] { late(-10.f); }), u.b("1", false, [late] { late(-1.f); }, true, hex(kAccent), 24.f);
	u.b(string::f("%+.1f ms", 1000.0 * W().trim.load() / rate), W().trim.load() == 0, [] { W().trim = 0; });
	u.b("1", false, [late] { late(1.f); }, true, hex(kAccent), 24.f), u.b("10 ms earlier", false, [late] { late(10.f); });
	u.line();
	u.b("Put a file here…", false, [&p, k] { if (const std::string f_ = ArrangePage::askFile(); !f_.empty()) p.lay(k, p.place, {f_}); });
	u.b("Name…", false, [&p, k, name = t.name] {
		arrField(p, name, [&p, k](std::string v) {
			size_t e = std::min<size_t>(v.size(), 40);
			while (e < v.size() && e > 0 && (v[e] & 0xC0) == 0x80) e--;  // not in the middle of a letter
			p.edit([&](Song& o) { o.audio.tracks[k].name = v.substr(0, e); });
		});
	});
	u.b("Remove this track", false, [&p, k] { W().armed &= ~(1u << k), p.selOn = false, p.edit([&](Song& o) { o.audio.remove(k); }); });
}

// --- WHOLE SONG

static void arrWhole(ArrangePage& p, Rect r) {
	const Song& s = A().song;
	const int32_t at = p.selOn ? p.selA : p.place;
	const int i = p.partNow();
	const std::string now = i >= 0 ? s.parts[size_t(i)].name : "";
	const float third = (r.size.x - 16.f) / 5.f;
	const Rect g = arrGroup(p, Rect(r.pos, Vec(third * 3.f, r.size.y)), string::f("PARTS: the name of %s", p.selOn ? "the zone" : string::f("what starts at bar %d", int(at / p.bar()) + 1).c_str()));
	ArrPen w(p, g.pos.x, g.pos.y, g.pos.x + g.size.x);
	for (const std::string& name : ArrangePage::partNames()) w.b(name, name == now, [&p, name] { p.namePart(name); }, true, ArrangePage::partColor(name));
	w.b("Another name…", false, [&p, now] { arrField(p, now, [&p](std::string v) { p.namePart(v); }); });
	w.line(), w.t(now.empty() ? "THIS PART" : now);
	const bool on = i >= 0 && !s.empty();
	const int32_t a = on ? s.parts[size_t(i)].t : 0, b = on ? std::min(s.partEnd(i), s.ceilBar(s.len)) : 0;
	w.b("Select it", p.selOn && p.selA == a && p.selB == b && on, [&p, i] { p.selectPart(i); }, on);
	w.b("Earlier", false, [&p] { p.partBy(-1); }, on && a > 0), w.b("Later", false, [&p] { p.partBy(1); }, on && i + 1 < int(s.parts.size()));
	w.b("Twice", false, [&p, a, b] { p.moveBars(a, b, b, true); }, on);
	w.b("Loop it", s.loop && s.loopA == a && s.loopB == b && on, [&p, a, b] { p.loopOn(a, b); }, on);
	w.b("No name", false, [&p, a] { p.edit([&](Song& o) { o.part(a, ""); }); }, on);
	w.b("Remove it, bars and all", false, [&p, a, b] { p.edit([&](Song& o) { o.removeTime(a, b); }), p.selOn = false, p.place = std::min(p.place, a); }, on);
	w.line(), w.t("Drag a part over the bars to move it, Ctrl: a copy", hex(kFaint));

	const Rect h = arrGroup(p, Rect(r.pos.plus(Vec(third * 3.f + 8.f, 0.f)), Vec(third, r.size.y)), "TIME, THE WHOLE SONG");
	ArrPen u(p, h.pos.x, h.pos.y, h.pos.x + h.size.x);
	u.b("Insert empty bars", false, [&p] { p.edit([&](Song& o) { p.selOn ? o.insertTime(p.selA, p.selB - p.selA) : o.insertTime(p.place, p.newBars * o.bar); }); }, !s.empty());
	u.b("Remove the bars", false, [&p] { p.takeOut(); }, p.selOn);
	u.b("Export", false, [&p] { exportMenu(true, p.selOn ? p.selA : 0, p.selOn ? p.selB : 0); }, !s.empty());
	u.b("Clear", false, [&p] { p.edit([](Song& o) { const int32_t bar = o.bar; o = Song(), o.bar = bar; }), p.selOn = false, p.place = 0; }, !s.empty());

	const Rect k = arrGroup(p, Rect(r.pos.plus(Vec(third * 4.f + 16.f, 0.f)), Vec(third, r.size.y)), p.selOn ? "TIDY WHAT I PLAYED: the zone" : "TIDY WHAT I PLAYED");
	ArrPen v(p, k.pos.x, k.pos.y, k.pos.x + k.size.x);
	v.b("Changes on the bars", false, [&p] { p.tidyHand(A().song.bar); }, !s.empty());
	v.b("On the beats", false, [&p] { p.tidyHand(arr::kBeat); }, !s.empty());
	v.b("Curves: fewer points", false, [&p] { p.fewerAll(); }, !s.empty());
}

// --- the six

static void panelDraw(ArrangePage& p, Rect r) {
	static const char* const names[] = {"BLOCK", "NOTES", "CURVES", "MIX", "AUDIO", "WHOLE SONG"};
	Panel& s = p.panel;
	const int f = p.focus();
	auto open = [&p](int t) {
		if (t != Panel::NOTES) return void((p.panel.tab == Panel::Tab(t) && !p.panel.shut ? p.panel.shut = true : (p.panel.tab = Panel::Tab(t), p.panel.shut = false)));
		const int k = p.focus();
		int32_t a, b;
		float v;
		if (k < 0 || p.tracks[size_t(k)].what != Track::MACHINE || !p.selOn || !p.blockAt(k, p.selA, a, b, v) || v < 0.f) return p.say("First click a block of a machine: its notes open here", true);
		p.openBlock(Track(p.tracks[size_t(k)]), a, b, int(v), true);
	};
	if (s.shut) {  // only the names, on a line
		ArrPen w(p, r.pos.x, r.pos.y + 1.f, r.pos.x + r.size.x);
		w.h = 21.f;
		for (int t = 0; t < Panel::kTabs; t++) w.b(names[t], false, [open, t] { open(t); });
		return;
	}
	constexpr float kCol = 92.f;
	const float h = (r.size.y + 3.f) / Panel::kTabs;
	for (int t = 0; t < Panel::kTabs; t++) p.btn(Rect(r.pos.plus(Vec(0.f, t * h)), Vec(kCol, h - 3.f)), names[t], s.tab == t, [open, t] { open(t); });
	const Rect in(r.pos.plus(Vec(kCol + 8.f, 0.f)), r.size.minus(Vec(kCol + 8.f, 0.f)));
	if (f < 0) return;
	const Track q = p.tracks[size_t(f)];
	switch (s.tab) {
		case Panel::CURVES: return arrCurves(p, in, f);
		case Panel::MIX: return arrMix(p, in, f);
		case Panel::AUDIO: return arrAudio(p, in, f);
		case Panel::WHOLE: return arrWhole(p, in);
		default: break;
	}
	if (q.what == Track::AUDIO) return arrPiece(p, in, q);
	if (q.what != Track::CURVE) return arrBlock(p, in, f);
	for (size_t k = 0; k < p.tracks.size(); k++) if (p.tracks[k].what == Track::MACHINE && p.tracks[k].id == q.id) return arrBlock(p, in, int(k));
}
