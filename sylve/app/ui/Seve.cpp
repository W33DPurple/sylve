// The page SÈVE: the sixteen sources that move the machines. Sixteen thumbnails
// with what each gives now; the one chosen large: its curve drawn with the
// mouse, its 64 steps, its settings, the dice; and what it moves. Drawn whole at
// each frame, as the page of the links. What is asked goes by the module's queue
// (machines/seve/SeveApp.hpp), taken on its audio thread with its Undo.
#include "Shell.hpp"
#include "Kit.hpp"
#include "../host/Host.hpp"
#include "../../src/machines/seve/SeveApp.hpp"
#include <map>

using namespace rack;
using namespace kit;
using namespace pushseve;  // its asks, its names (seve::)
using host::Item;

namespace shell {
static host::Host& H() { return host::get(); }
static AppPage* sap() { return H().seve.m ? dynamic_cast<AppPage*>(H().seve.m) : nullptr; }

static const char* const kTypesFr[seve::kTypes] = {"LFO", "FREE", "ENVELOPE", "RANDOM", "FOLLOWER", "STEPS", "CURVE", "TURING", "MIX", "WOGGLE", "LINKED", "DÉJÀ VU", "MUSE", "DELAY", "GRID", "SLOPE"};
static const char* const kSlidersFr[8] = {"Note A", "Note B", "Note C", "Note D", "Theme W", "Theme X", "Theme Y", "Theme Z"};
static const uint8_t kTypeOrder[seve::kTypes] = {T_LFO, T_FREE, T_FRIENDS, T_CURVE, T_SEQ, T_GRID, T_RANDOM, T_WOGGLE, T_TURING, T_DEJAVU, T_MUSE, T_ENV, T_FOLLOW, T_COMBO, T_SHIFT, T_SLOPE};
static const char* const kWogglesFr[WO_COUNT] = {"Chase", "Smooth", "Stepped", "Bursts", "Ring"};
static const char* const kPlaysFr[kFriendPlays] = {"Looping", "One shot: by hand", "One shot: 1/4", "One shot: 1/2", "One shot: 1 bar", "One shot: 2 bars", "One shot: 4 bars", "One shot: 8 bars", "One shot: scene", "One shot: kick", "One shot: TRIG input", "Hold: 1/2", "Hold: 1 bar", "Hold: 2 bars", "Hold: kick", "3 shots: 1/2", "6 shots: 1 bar", "6 shots: 2 bars", "6 shots: 4 bars", "6 shots: kick"};
static const char* const kDejasFr[kDejaRhythms] = {"Every step", "Every other step", "Bursts", "Late"};
static const char* const kShapesFr[kShapes] = {"Sine", "Triangle", "Ramp", "Fall", "Square", "Stairs"};
static const char* const kCombosFr[kCombos] = {"A × B", "A + B", "The highest", "A held by B"};
static const char* const kSlopesFr[kSlopes] = {"Follows, slopes apart", "Keeps the peaks", "What moves", "Gate"};
static const char* const kFillsFr[kFills] = {"Random", "Up", "Down", "Wave", "Rhythm", "Walk", "Invert", "Reverse", "Clear"};
static const char* const kStartsFr[kCurveStarts] = {"Plucked", "Bounce", "Swell", "Staircase", "Gate", "Wobble", "Straight"};
static const char* const kFormsFr[kCurveForms] = {"Straight", "Starts fast", "Starts slowly", "Step"};
static const char* const kTrigsFr[kTrigs] = {"By hand", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars", "Scene", "Kick", "TRIG input"};
static const char* const kGridsFr[kCurveGrids] = {"free", "1/8", "1/16", "1/8 T", "1/16 T"};
static std::string hears(int f) { return f == 0 ? "IN input" : f == 1 ? "Kick" : seve::kFollowNames[math::clamp(f, 0, kFollows - 1)]; }

static bool open_ = false;

struct Sap : widget::OpaqueWidget {
	struct Zone {
		Rect r;
		Fn click, menu, twice, end;
		std::function<void(float, bool)> drag;           // pixels to the right, the same drag goes on
		std::function<void(Vec, bool, bool)> draw;       // the mouse, the first time, the right button
		std::function<void(float)> wheel;
	};
	std::vector<Zone> zones;
	Zone held;
	bool holding = false, going = false, heldRight = false;
	Vec mouse{-1, -1}, pen;
	double pressAt = 0.0;
	Vec pressPos;
	Rect clip;
	NVGcontext* vg = nullptr;

	int cur = 0;
	enum Tool { POINTS, PEN, RUB } tool = PEN;
	int style = GS_PSYROLL;
	float amount = 0.3f;
	float scroll = 0.f, scrollMax = 0.f;
	Rect listBox;
	Beside b{};
	bool known = false;
	Curve shown;
	float trace[kSources][96] = {};
	int traceAt = 0;
	std::vector<SeveLink> links_;
	// a stroke
	int lastStep = -1;
	float lastValue = 0.f;
	int lastBin = -1, rubbed = -1;
	static constexpr int kBins = 128;
	float bins[kBins] = {};
	bool stroke = false;

	// --- the module
	engine::Module* m() const { return H().seve.m; }
	int type(int s) const { return m() ? seve::typeOf(m()->params[seve::pid(s, K_TYPE)].getValue()) : 0; }
	int lead(int s) const {  // LIÉES: the first of its run (Settings::friendLead)
		int n = 0;
		while (type(s) == T_FRIENDS && n < s && type(s - 1 - n) == T_FRIENDS) n++;
		return s - n % JustFriends::kN;
	}
	int run(int s) const {
		int n = 1;
		while (n < JustFriends::kN && s + n < kSources && type(s + n) == T_FRIENDS) n++;
		return n;
	}
	float at(int s, int k) const {
		if (k != K_TYPE && k != K_DEPTH && k != K_OFFSET) s = lead(s);
		return m() ? m()->params[seve::pid(s, k)].getValue() : 0.f;
	}
	int len(int s) const { if (type(s) == T_GRID) return kGridSteps; if (type(s) == T_MUSE) return muse::kSliders; const int n = seve::seqLenOf(at(s, K_PHASE)); return n < kSteps ? n : n + b.extra[s]; }
	float stepOf(int s, int i) const {
		if (type(s) == T_MUSE && m() && i < int(muse::kSliders)) {  // none set: the places that play
			bool unset = true;
			for (int k = 0; k < int(muse::kSliders); k++) unset = unset && m()->params[seve::stepPid(s, k)].getValue() == 0.f;
			if (unset) return seve::museStepOf(seve::Settings::kMuseFirst[i]);
		}
		return i < kSteps ? (m() ? m()->params[seve::stepPid(s, i)].getValue() : 0.f) : b.more[s][i - kSteps] / 32767.f;
	}
	static bool ask(int op, int s, int k = 0, int value = 0, float x = 0.f, float y = 0.f) {
		AppPage* p = sap();
		AppAsk a;
		a.op = uint8_t(op), a.source = uint8_t(s), a.k = uint8_t(k), a.value = uint8_t(value), a.x = x, a.y = y;
		return p && p->ask(a);
	}
	static void askCurve(int op, int s, int point = 0, int value = 0, Vec p = Vec(), bool fine = false) {
		CurveAsk a;
		a.op = uint8_t(op), a.source = uint8_t(s), a.point = uint8_t(point), a.value = uint8_t(value), a.x = p.x, a.y = p.y, a.fine = fine;
		if (AppPage* q = sap()) q->askCurve(a);
	}
	void knob(int k, float x, bool end = true) {
		ask(AP_KNOB, cur, k, 0, x);
		if (end) ask(AP_END, cur);
	}
	std::string words(int s, int k) const {
		char n[24] = {}, v[24] = {};
		if (AppPage* p = sap()) p->words(s, k, n, sizeof(n), v, sizeof(v));
		return v;
	}
	void choose(int s) {
		cur = math::clamp(s, 0, kSources - 1), scroll = 0.f, stroke = false;
		ask(AP_SELECT, cur);
	}

	// --- the zones
	bool over(Rect r) const { return r.contains(mouse) && clip.contains(mouse) && !holding; }
	Zone& zone(Rect r, Fn f) {
		Zone z;
		z.r = r.intersect(clip), z.click = std::move(f);
		if (r.pos.y > clip.pos.y + clip.size.y || r.pos.y + r.size.y < clip.pos.y) z.r = Rect(Vec(-9, -9), Vec());
		zones.push_back(std::move(z));
		return zones.back();
	}
	Zone& btn(Rect r, const std::string& s, bool lit, Fn f, NVGcolor tint = hex(kAccent), bool ok = true, float size = 13.f) {
		kit::box(vg, r, lit ? tint : hex(over(r) && ok ? kHover : kRaised), 5.f);
		text(vg, r.getCenter().x, r.getCenter().y + 0.5f, s, size, lit ? hex(kGround) : hex(ok ? kText : kFaint), NVG_ALIGN_CENTER, lit, r.size.x - 6.f);
		return zone(r, ok ? std::move(f) : Fn());
	}
	/// Labels one after the other, on as many rows as it takes. The y after them.
	struct Chip { std::string s; bool lit; Fn f; bool ok; };
	float chips(float x, float y, float w, const std::vector<Chip>& v, NVGcolor tint, float h = 24.f) {
		float cx = x;
		for (const Chip& c : v) {
			const float cw = std::min(w, textW(vg, c.s, 13.f, true) + 18.f);
			if (cx > x && cx + cw > x + w) cx = x, y += h + 4.f;
			btn(Rect(Vec(cx, y), Vec(cw, h)), c.s, c.lit, c.f, tint, c.ok);
			cx += cw + 4.f;
		}
		return v.empty() ? y : y + h + 8.f;
	}
	void arrow(Vec p, NVGcolor c) {
		nvgBeginPath(vg), nvgMoveTo(vg, p.x - 4.f, p.y - 2.f), nvgLineTo(vg, p.x + 4.f, p.y - 2.f), nvgLineTo(vg, p.x, p.y + 3.f), nvgClosePath(vg);
		nvgFillColor(vg, c), nvgFill(vg);
	}
	void pick(Rect r, const std::string& s, int n, int now, std::function<std::string(int)> name, std::function<void(int)> f, bool ok = true) {
		kit::box(vg, r, hex(over(r) && ok ? kHover : kRaised), 5.f);
		text(vg, r.pos.x + 8.f, r.getCenter().y + 0.5f, s, 13.f, hex(ok ? kText : kFaint), NVG_ALIGN_LEFT, false, r.size.x - 24.f);
		arrow(Vec(r.pos.x + r.size.x - 10.f, r.getCenter().y), hex(kDim));
		if (!ok) return;
		zone(r, [=] {
			ui::Menu* menu = createMenu();
			for (int k = 0; k < n; k++) {
				const std::string t = name(k);
				if (!t.empty()) menu->addChild(createMenuItem(t, CHECKMARK(k == now), [=] { f(k); }));
			}
		}).wheel = [=](float d) {
			const int k = math::clamp(now + core::wheelNotch(d), 0, n - 1);
			if (k != now && !name(k).empty()) f(k);
		};
	}
	void dose(Rect r, float v, bool centred, NVGcolor c, const std::string& say, std::function<void(float, bool)> f, float home, Fn end = nullptr) {
		kit::box(vg, r, hex(kGround), 4.f);
		const float mid = r.pos.x + r.size.x / 2.f, w = centred ? r.size.x / 2.f - 2.f : r.size.x - 4.f, l = std::fabs(math::clamp(v, -1.f, 1.f)) * w;
		kit::box(vg, Rect(Vec(centred ? (v < 0.f ? mid - l : mid) : r.pos.x + 2.f, r.pos.y + 2.f), Vec(l, r.size.y - 4.f)), alpha(c, 0.75f), 3.f);
		if (centred) kit::box(vg, Rect(Vec(mid - 0.5f, r.pos.y), Vec(1, r.size.y)), hex(kLine), 0.f);
		text(vg, mid, r.getCenter().y + 0.5f, say, 12.5f, hex(kText), NVG_ALIGN_CENTER, false, r.size.x - 4.f);
		auto now = std::make_shared<float>(v);
		const float lo = centred ? -1.f : 0.f;
		Zone& z = zone(r, nullptr);
		z.drag = [=](float dx, bool on) {
			*now = math::clamp(*now + dx / w * ((APP->window->getMods() & GLFW_MOD_SHIFT) ? 0.2f : 1.f), lo, 1.f);
			f(*now, on);
		};
		z.twice = [=] { f(home, false); if (end) end(); };
		z.wheel = [=](float d) { if (const int notch = core::wheelNotch(d)) f(math::clamp(v + 0.01f * notch, lo, 1.f), false); };
		z.end = std::move(end);
	}

	// --- the mouse
	void onHover(const HoverEvent& e) override { mouse = e.pos, OpaqueWidget::onHover(e); }
	void onLeave(const LeaveEvent&) override { mouse = Vec(-1, -1); }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!kit::mine(this, e) || e.action != GLFW_PRESS) return;
		APP->event->setSelectedWidget(nullptr);
		const bool right = e.button == GLFW_MOUSE_BUTTON_RIGHT;
		if (!right && e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		for (int k = int(zones.size()) - 1; k >= 0; k--) {
			if (!zones[k].r.contains(e.pos)) continue;
			held = zones[k], heldRight = right;
			if (right && held.menu) return held.menu();
			if (right && !held.draw) return;
			const double now = system::getTime();
			const bool twice = !right && held.twice && now - pressAt < 0.3 && e.pos.minus(pressPos).norm() < 6.f;
			pressAt = now, pressPos = pen = e.pos;
			if (twice) return held.twice();
			if (held.draw) held.draw(pen, true, right);
			if (held.draw || held.drag) holding = true, going = false;
			else if (held.click) Fn(held.click)();
			return;
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!holding || e.button != (heldRight ? GLFW_MOUSE_BUTTON_RIGHT : GLFW_MOUSE_BUTTON_LEFT)) return;
		pen = pen.plus(e.mouseDelta);
		if (held.draw) held.draw(pen, false, heldRight);
		else if (e.mouseDelta.x != 0.f) held.drag(e.mouseDelta.x, going), going = true;
	}
	void onDragEnd(const DragEndEvent&) override {
		if (!holding) return;
		holding = false;
		if (held.end) Fn(held.end)();
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		e.consume(this);
		if (listBox.contains(e.pos)) return void(scroll = math::clamp(scroll - e.scrollDelta.y, 0.f, scrollMax));
		for (int k = int(zones.size()) - 1; k >= 0; k--)
			if (zones[k].r.contains(e.pos)) {
				if (zones[k].wheel && e.scrollDelta.y != 0.f) Zone(zones[k]).wheel(e.scrollDelta.y);
				return;
			}
	}

	// --- the drawing
	static float yOf(Rect g, float v) { return g.pos.y + (1.f - v) * 0.5f * g.size.y; }
	static float vOf(Rect g, float y) { return math::clamp(1.f - 2.f * (y - g.pos.y) / g.size.y, -1.f, 1.f); }
	void line(Rect g, const std::function<float(float)>& f, int n, NVGcolor c, float w) {
		nvgBeginPath(vg);
		for (int i = 0; i < n; i++) {
			const float x = float(i) / (n - 1), y = yOf(g, math::clamp(f(x), -1.f, 1.f));
			i ? nvgLineTo(vg, g.pos.x + x * g.size.x, y) : nvgMoveTo(vg, g.pos.x, y);
		}
		nvgLineJoin(vg, NVG_ROUND), nvgStrokeWidth(vg, w), nvgStrokeColor(vg, c), nvgStroke(vg);
	}
	void traceOf(Rect g, int s, NVGcolor c, float w) {
		line(g, [&](float x) { return trace[s][(traceAt + 1 + int(x * 95.f + 0.5f)) % 96]; }, 96, c, w);
	}
	void grid(Rect g, int n, int strong) {
		kit::box(vg, g, hex(kGround), 6.f);
		for (int i = 1; i < n; i++) kit::box(vg, Rect(Vec(g.pos.x + g.size.x * i / n, g.pos.y), Vec(1, g.size.y)), hex(kLine, strong && i % strong == 0 ? 0.9f : 0.35f), 0.f);
		kit::box(vg, Rect(Vec(g.pos.x, yOf(g, 0.f)), Vec(g.size.x, 1)), hex(kLine), 0.f);
	}
	void head(Rect g, float x) {
		if (x >= 0.f) kit::box(vg, Rect(Vec(g.pos.x + math::clamp(x, 0.f, 1.f) * g.size.x - 0.75f, g.pos.y), Vec(1.5f, g.size.y)), hex(kText, 0.55f), 0.f);
	}
	float plays() const { return sap() ? sap()->playsAt(cur) : 0.f; }

	/// One stroke over the bars: every step the mouse went over takes its value.
	void penSteps(Rect g, Vec p, bool first, bool zero) {
		const int n = len(cur), i = math::clamp(int((p.x - g.pos.x) / g.size.x * n), 0, n - 1);
		float v = zero ? 0.f : vOf(g, p.y);
		if (std::fabs(v) < 0.03f) v = 0.f;
		if (first) lastStep = i, lastValue = v;
		const int d = std::abs(i - lastStep);
		for (int k = d ? 1 : 0; k <= d; k++) ask(AP_STEP, cur, lastStep + (i > lastStep ? k : -k), 0, d ? lastValue + (v - lastValue) * k / d : v);
		lastStep = i, lastValue = v;
	}
	void steps(Rect g, NVGcolor c) {
		const int n = len(cur);
		grid(g, n, 4);
		const float w = g.size.x / n, mid = yOf(g, 0.f);
		const int t = type(cur), now = t == T_MUSE ? -1 : int(plays());
		for (int i = 0; i < n; i++) {
			const float v = stepOf(cur, i), y = yOf(g, v), gap = w > 6.f ? 1.5f : 0.5f;
			const Rect r(Vec(g.pos.x + i * w + gap, std::min(mid, y) - (v == 0.f ? 1.f : 0.f)), Vec(w - 2 * gap, std::max(std::fabs(y - mid), 2.f)));
			kit::box(vg, r, i == now ? hex(kText) : alpha(c, 0.8f), std::min(2.f, w / 4.f));
			if (n <= 16) text(vg, r.getCenter().x, g.pos.y + g.size.y - 9.f, t == T_MUSE ? std::string(kSlidersFr[i & 7]) + " " + muse::kTapNames[museTapOf(v)] : string::f("%+.0f", v * 100.f), 11.f, hex(kFaint), NVG_ALIGN_CENTER);
			if (t == T_SEQ && i < kSteps && b.pulses[cur][i] > 1) text(vg, r.getCenter().x, g.pos.y + 10.f, string::f("x%d", b.pulses[cur][i]), 11.f, hex(kDim), NVG_ALIGN_CENTER);
		}
		Zone& z = zone(g, nullptr);
		z.draw = [this, g](Vec p, bool first, bool right) { penSteps(g, p, first, right); };
		z.end = [this] { ask(AP_END, cur); };
	}

	int hit(Rect g, Vec p) const {
		int best = -1;
		float far = 11.f;
		for (int i = 0; i < shown.n; i++) {
			const float d = Vec(g.pos.x + shown.x[i] * g.size.x, yOf(g, shown.y[i])).minus(p).norm();
			if (d < far) far = d, best = i;
		}
		return best;
	}
	/// A curve drawn by hand: what the mouse went over, the rest as it was; then
	/// the points that hold it best, sixteen at most.
	void penCurve(Rect g, Vec p, bool first) {
		if (first) {
			for (int i = 0; i < kBins; i++) bins[i] = shown.at(float(i) / (kBins - 1));
			stroke = true, lastBin = -1;
		}
		const int i = math::clamp(int(std::lround((p.x - g.pos.x) / g.size.x * (kBins - 1))), 0, kBins - 1);
		const float v = vOf(g, p.y);
		if (lastBin < 0) lastBin = i, lastValue = v;
		const int d = std::abs(i - lastBin);
		for (int k = 0; k <= d; k++) bins[lastBin + (i > lastBin ? k : -k)] = d ? lastValue + (v - lastValue) * k / d : v;
		lastBin = i, lastValue = v;
	}
	void penEnd() {
		if (!stroke) return;
		stroke = false;
		sendCurve(cur, bins);
	}
	static void sendCurve(int source, const float* bins) {
		bool in[kBins] = {};
		in[0] = in[kBins - 1] = true;
		for (int n = 2; n < kCurvePoints; n++) {
			int worst = -1, a = 0;
			float far = 0.02f;
			for (int e = 1; e < kBins; e++) {
				if (!in[e]) continue;
				for (int i = a + 1; i < e; i++) {
					const float d = std::fabs(bins[i] - (bins[a] + (bins[e] - bins[a]) * (i - a) / (e - a)));
					if (d > far) far = d, worst = i;
				}
				a = e;
			}
			if (worst < 0) break;
			in[worst] = true;
		}
		int n = 0;
		for (int i = 0; i < kBins; i++)
			if (in[i]) ask(AP_DRAFT, source, n++, CF_LINE, float(i) / (kBins - 1), bins[i]);
		ask(AP_DRAW, source, n);
	}
	void curve(Rect g, NVGcolor c) {
		const int ticks = kCurveDivTicks[curveDivOf(at(cur, K_RATE))];
		const float cell = shown.cell(ticks);
		grid(g, cell >= 1.f / 64.f ? int(1.f / cell + 0.5f) : 8, cell >= 1.f / 64.f ? 4 : 2);
		if (stroke) line(g, [&](float x) { return bins[math::clamp(int(x * (kBins - 1) + 0.5f), 0, kBins - 1)]; }, kBins, hex(kText), 2.f);
		else line(g, [&](float x) { return shown.at(x); }, int(math::clamp(g.size.x / 2.f, 64.f, 600.f)), c, 2.f);
		const int near = holding || tool == PEN ? -1 : hit(g, mouse);
		for (int i = 0; i < shown.n && !stroke; i++) dot(vg, Vec(g.pos.x + shown.x[i] * g.size.x, yOf(g, shown.y[i])), i == near ? 6.f : tool == PEN ? 3.f : 4.5f, i == near ? hex(kText) : c);
		head(g, plays());
		const Tool t = tool;
		const int s = cur;
		Zone& z = zone(g, nullptr);
		z.draw = [this, g, t](Vec p, bool first, bool right) {
			const Vec q((p.x - g.pos.x) / g.size.x, vOf(g, p.y));
			const bool fine = APP->window->getMods() & GLFW_MOD_SHIFT;
			if (t == RUB || right) {
				if (first) rubbed = -1;
				const int i = hit(g, p);
				if (i > 0 && i < shown.n - 1 && shown.n != rubbed) rubbed = shown.n, askCurve(CO_ERASE, cur, i);  // one a time: the numbers move
			}
			else if (t == PEN) penCurve(g, p, first);
			else if (first) {
				const int i = hit(g, p);
				askCurve(i >= 0 ? CO_GRAB : CO_ADD, cur, std::max(i, 0), 0, q, fine);
			}
			else askCurve(CO_MOVE, cur, 0, 0, Vec(math::clamp(q.x, 0.f, 1.f), q.y), fine);
		};
		z.end = [this, t, s] {
			if (heldRight || t == RUB) return;
			if (t == PEN) penEnd();
			else askCurve(CO_END, s);
		};
		if (t == POINTS) {
			const int i = hit(g, mouse);
			if (i > 0 && i < shown.n - 1) z.twice = [s, i] { askCurve(CO_ERASE, s, i); };
			z.menu = [this, g, s] { formMenu(g, s); };
		}
		z.wheel = [this, g, s](float d) {  // the segment under the mouse, bent another way
			const int i = segment(g), notch = core::wheelNotch(d);
			if (notch) askCurve(CO_SHAPE, s, i, (shown.form[i] + (notch > 0 ? 1 : kCurveForms - 1)) % kCurveForms);
		};
	}
	int segment(Rect g) const {
		const float x = (mouse.x - g.pos.x) / g.size.x;
		int i = 0;
		while (i + 2 < shown.n && x >= shown.x[i + 1]) i++;
		return i;
	}
	void formMenu(Rect g, int s) {
		const int i = segment(g), p = hit(g, mouse);
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel("This piece of the curve"));
		for (int f = 0; f < kCurveForms; f++) menu->addChild(createMenuItem(kFormsFr[f], CHECKMARK(shown.form[i] == f), [=] { askCurve(CO_SHAPE, s, i, f); }));
		if (p > 0 && p < shown.n - 1) menu->addChild(createMenuItem("Remove the point", "double click", [=] { askCurve(CO_ERASE, s, p); }));
	}
	/// The others: what they give, and for an LFO its cycle.
	void live(Rect g, int t, NVGcolor c) {
		grid(g, 8, 4);
		if (t == T_LFO || t == T_FREE) {
			const int shape = shapeOf(at(cur, K_SHAPE));
			const float ph = at(cur, K_PHASE);
			static const float stairs[9] = {0.4f, -0.7f, 0.9f, -0.2f, 0.6f, -0.9f, 0.1f, 0.8f, 0.8f};
			line(g, [&](float x) { return seve::Source::shapeAt(shape, x + ph, stairs[int(x * 8.f)]); }, 400, alpha(c, 0.35f), 1.5f);
		}
		if (t == T_COMBO) {
			const int a = comboSourceOf(at(cur, K_RATE)), d = comboSourceOf(at(cur, K_PHASE));
			traceOf(g, a, alpha(seveColor(a), 0.5f), 1.2f), traceOf(g, d, alpha(seveColor(d), 0.5f), 1.2f);
			text(vg, g.pos.x + 10, g.pos.y + 14, string::f("A : source %d", a + 1), 12.5f, seveColor(a));
			text(vg, g.pos.x + 10, g.pos.y + 32, string::f("B : source %d", d + 1), 12.5f, seveColor(d));
		}
		if (t == T_SLOPE) {
			const int a = comboSourceOf(at(cur, K_PHASE));
			traceOf(g, a, alpha(seveColor(a), 0.5f), 1.2f);
			text(vg, g.pos.x + 10, g.pos.y + 14, string::f("Source %d", a + 1), 12.5f, seveColor(a));
		}
		if (t == T_FRIENDS) {
			const int a = lead(cur), n = run(a);
			for (int r = 0; r < n; r++) {
				const float gap = std::min(18.f, (g.size.y - 16.f) / n);
				if (a + r != cur) traceOf(g, a + r, alpha(seveColor(a + r), 0.5f), 1.2f);
				text(vg, g.pos.x + 10, g.pos.y + 14 + r * gap, string::f("%d : source %d, x%.2f", r + 1, a + r + 1, JustFriends::ratio(r, friendIntone(at(cur, K_PHASE)))), 12.5f, seveColor(a + r), NVG_ALIGN_LEFT, a + r == cur);
			}
		}
		traceOf(g, cur, c, 2.f);
		text(vg, g.pos.x + g.size.x - 10, g.pos.y + 14, string::f("%+.0f %%", trace[cur][traceAt] * 100.f), 14.f, hex(kText), NVG_ALIGN_RIGHT, true);
		if (t == T_ENV || t == T_WOGGLE || t == T_FRIENDS || t == T_DEJAVU) zone(g, [this] { ask(AP_TRIG, cur, 0, 0, 1.f); });
	}

	// --- its settings
	void setting(Rect r, const char* name, const std::function<void(Rect)>& f) {
		text(vg, r.pos.x + 2, r.pos.y + 8, name, 12.f, hex(kDim), NVG_ALIGN_LEFT, false, r.size.x);
		f(Rect(r.pos.plus(Vec(0, 18)), Vec(r.size.x, 24)));
	}
	void plain(Rect r, const char* name, int k, bool centred, float home) {
		setting(r, name, [&](Rect q) { dose(q, at(cur, k), centred, seveColor(cur), words(cur, k), [this, k](float v, bool) { knob(k, v, false); }, home, [this] { ask(AP_END, cur); }); });
	}
	/// A setting that is a list: its place among `n`, read on 0..1.
	void among(Rect r, const char* name, int k, int n, int now, std::function<std::string(int)> say, std::function<float(int)> value) {
		setting(r, name, [&](Rect q) { pick(q, say(now), n, now, say, [this, k, value](int i) { knob(k, value(i)); }); });
	}
	/// The other source can move its speed (LIÉES: the first one's, for all).
	bool rated(int t) const { return t == T_LFO || t == T_FREE || t == T_WOGGLE || (t == T_FRIENDS && lead(cur) == cur); }
	float settings(float x, float y, float w) {
		const int t = type(cur), cols = w > 700.f ? 6 : 4;
		const float g = 10.f, cw = (w - g * (cols - 1)) / cols, ch = 48.f;
		int n = 0;
		auto cell = [&] { const Rect r(Vec(x + (n % cols) * (cw + g), y + (n / cols) * ch), Vec(cw, ch)); n++; return r; };
		auto source = [](int i) { return string::f("Source %d", i + 1); };
		const bool tempo = t == T_LFO || t == T_RANDOM || t == T_SEQ || t == T_TURING || (t >= T_WOGGLE && t != T_SLOPE);
		// the first two are the type's own
		if (t == T_SLOPE) {
			among(cell(), "Follows", K_PHASE, kSources, comboSourceOf(at(cur, K_PHASE)), [this, source](int i) { return i == cur ? std::string() : source(i); }, [](int i) { return comboSourceNorm(i); });
			plain(cell(), slopeOf(at(cur, K_AUX)) == SL_PEAK ? "Hold" : "Rise", K_RATE, false, 0.f), plain(cell(), "Fall", K_SHAPE, false, 0.f);
		}
		else if (t == T_COMBO) {
			among(cell(), "Source A", K_RATE, kSources, comboSourceOf(at(cur, K_RATE)), [this, source](int i) { return i == cur ? std::string() : source(i); }, [](int i) { return comboSourceNorm(i); });
			among(cell(), "Source B", K_PHASE, kSources, comboSourceOf(at(cur, K_PHASE)), [this, source](int i) { return i == cur ? std::string() : source(i); }, [](int i) { return comboSourceNorm(i); });
		}
		else if (tempo) {
			const int now = math::clamp(int(at(cur, K_RATE) * (kDivs - 1) + 0.5f), 0, kDivs - 1);
			static const char* const dv[kDivs] = {"4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/2 T", "1/4 T", "1/8 T", "1/4 dotted", "1/8 dotted"};
			among(cell(), t == T_SEQ || t == T_MUSE || t == T_SHIFT ? "Length of a step" : t == T_GRID ? "Columns" : t == T_FRIENDS ? "Length of the first" : "Rate", K_RATE, kDivs, now, [](int i) { return std::string(dv[kDivOrder[i]]); }, [](int i) { return float(i) / (kDivs - 1); });
		}
		else if (t == T_CURVE && !shown.freeTime) {
			static const char* const dv[kCurveDivs] = {"8 bars", "4 bars", "2 bars", "1 bar", "1/2", "1/4 dotted", "1/2 T", "1/4", "1/8 dotted", "1/4 T", "1/8", "1/8 T", "1/16"};
			among(cell(), "Length", K_RATE, kCurveDivs, curveDivOf(at(cur, K_RATE)), [](int i) { return std::string(dv[i]); }, [](int i) { return curveRateOf(i); });
		}
		else plain(cell(), t == T_ENV ? "Decay" : t == T_FOLLOW ? "Release" : t == T_CURVE ? "Length" : "Rate", K_RATE, false, 0.4f);
		if (t == T_ENV) plain(cell(), "Attack", K_SHAPE, false, 0.f);
		if (t == T_RANDOM) plain(cell(), "Spread", K_SHAPE, false, 0.5f);
		if (t == T_FOLLOW) plain(cell(), "Gain", K_SHAPE, false, 0.5f);
		if (t == T_SEQ) plain(cell(), "Glide", K_SHAPE, false, 0.f);
		if (t == T_MUSE) {
			among(cell(), "Air", K_SHAPE, 31, museTuneOf(at(cur, K_SHAPE)), [](int i) { return string::f("%d", i); }, [](int i) { return i / 30.f; });
			among(cell(), "Loop", K_PHASE, kMuseLoops, museLoopOf(at(cur, K_PHASE)), [](int i) { return i ? string::f("%d steps", kMuseLoopOf[i]) : std::string("none"); }, [](int i) { return float(i) / (kMuseLoops - 1); });
			static const char* const on[kMuseOuts] = {"16 levels", "Notes (1 V/oct)", "All or nothing"};
			among(cell(), "Output", K_AUX, kMuseOuts, museOutOf(at(cur, K_AUX)), [](int i) { return std::string(on[i]); }, [](int i) { return i * kFollowStep; });
		}
		if (t == T_SHIFT) {
			among(cell(), "Copy of", K_PHASE, kSources, comboSourceOf(at(cur, K_PHASE)), [this, source](int i) { return i == cur ? std::string() : source(i); }, [](int i) { return comboSourceNorm(i); });
			among(cell(), "Late copy of", K_SHAPE, kStages, stageOf(at(cur, K_SHAPE)) - 1, [](int i) { return string::f("%d steps", i + 1); }, [](int i) { return float(i) / (kStages - 1); });
		}
		if (t == T_GRID) {
			static const char* const rv[kDivs] = {"4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/2 T", "1/4 T", "1/8 T", "1/4 dotted", "1/8 dotted"};
			among(cell(), "Rows", K_SHAPE, kDivs, math::clamp(int(at(cur, K_SHAPE) * (kDivs - 1) + 0.5f), 0, kDivs - 1), [](int i) { return std::string(rv[kDivOrder[i]]); }, [](int i) { return float(i) / (kDivs - 1); });
			plain(cell(), "Glide", K_PHASE, false, 0.f);
			static const char* const pn[kGridPaths] = {"Crossed", "Snake", "Back and forth", "Diagonal"};
			among(cell(), "Path", K_AUX, kGridPaths, gridPathOf(at(cur, K_AUX)), [](int i) { return std::string(pn[i]); }, [](int i) { return i * kFollowStep; });
		}
		if (t == T_TURING) plain(cell(), "Change", K_SHAPE, false, 0.15f);
		if (t == T_WOGGLE) plain(cell(), "Nervousness", K_SHAPE, false, 0.f), plain(cell(), "Nearby values", K_PHASE, false, 0.f);
		if (t == T_DEJAVU) {
			plain(cell(), "New, loop, shuffle", K_SHAPE, false, 0.5f), plain(cell(), "Towards the edges", K_PHASE, false, 0.f);
			const int p = dejaPlayOf(at(cur, K_AUX)), l = p % kDejaLens, r = p / kDejaLens;
			among(cell(), "Length", K_AUX, kDejaLens, l, [](int i) { return string::f("%d", kDejaLen[i]); }, [r](int i) { return (r * kDejaLens + i) * kFollowStep; });
			among(cell(), "Rhythm", K_AUX, kDejaRhythms, r, [](int i) { return std::string(kDejasFr[i]); }, [l](int i) { return (i * kDejaLens + l) * kFollowStep; });
		}
		if (t == T_FRIENDS) {
			plain(cell(), "Spread of the rates", K_PHASE, false, 0.f), plain(cell(), "Shape", K_SHAPE, false, 0.f), plain(cell(), "Peak", K_SMOOTH, false, 0.f);
			among(cell(), "Play", K_AUX, kFriendPlays, friendPlayOf(at(cur, K_AUX)), [](int i) { return std::string(kPlaysFr[i]); }, [](int i) { return i * kFollowStep; });
		}
		if (t == T_LFO || t == T_FREE) plain(cell(), "Start", K_PHASE, false, 0.f);
		if (t == T_ENV) among(cell(), "Starts on", K_PHASE, kTrigs, trigOf(at(cur, K_PHASE)), [](int i) { return std::string(kTrigsFr[i]); }, [](int i) { return float(i) / (kTrigs - 1); });
		if (t == T_ENV) {
			const int f = followOf(at(cur, K_AUX));
			among(cell(), "And on the notes of", K_AUX, kFollowMachines - 1, f < 2 || f >= kFollowMachines ? 0 : f - 1, [](int i) { return i ? hears(i + 1) : std::string("no one"); }, [](int i) { return i ? (i + 1) * kFollowStep : 0.f; });
		}
		if (t == T_TURING) {
			among(cell(), "Length", K_PHASE, kTuringBits - 1, turingLenOf(at(cur, K_PHASE)) - 2, [](int i) { return string::f("%d", i + 2); }, [](int i) { return float(i) / (kTuringBits - 2); });
			const int l = turingLevelsOf(at(cur, K_AUX));
			among(cell(), "Stairs", K_AUX, kTuringSteps, l ? l - 1 : 0, [](int i) { return i ? string::f("%d levels", i + 1) : std::string("free"); }, [](int i) { return i * kFollowStep; });
		}
		if (t == T_FOLLOW) among(cell(), "Listens to", K_AUX, kFollows, followOf(at(cur, K_AUX)), hears, [](int i) { return i * kFollowStep; });
		if (pacesOf(t) > 1) {
			static const char* const pn[kPaces] = {"normal", "x2", "x4", "divided by 2", "divided by 4", "divided by 8"};
			setting(cell(), "Pace", [&](Rect q) {
				const int p = paceOf(b.pace[cur]);
				auto say = [t](int i) { return std::string(t == T_FREE && i ? "x10" : pn[i]); };
				pick(q, say(p), pacesOf(t), p, say, [this](int i) { ask(AP_PACE, cur, 0, i), ask(AP_END, cur); });
			});
		}
		plain(cell(), "Amplitude", K_DEPTH, false, 1.f);
		plain(cell(), "Offset", K_OFFSET, true, 0.f);
		if (t != T_FRIENDS) plain(cell(), "Smoothing", K_SMOOTH, false, 0.f);
		const int from = int(b.xFrom[cur] + 0.5f);
		setting(cell(), "It is moved by", [&](Rect q) {
			auto say = [this, source](int i) { return i ? (i == cur + 1 ? std::string() : source(i - 1)) : std::string("none"); };
			pick(q, say(from), kSources + 1, from, say, [this](int i) { ask(AP_CROSS, cur, 0, i); if (i && b.xRate[cur] == 0.f && b.xDepth[cur] == 0.f) ask(AP_CROSS, cur, 2, 0, 0.5f), ask(AP_END, cur); });
		});
		if (from) {
			const NVGcolor c = seveColor(from - 1);
			if (rated(t)) setting(cell(), t == T_WOGGLE ? "… on its draws" : "… on its rate", [&](Rect q) { dose(q, b.xRate[cur], true, c, string::f("%+.0f %%", b.xRate[cur] * 100.f), [this](float v, bool) { ask(AP_CROSS, cur, 1, 0, v); }, 0.f, [this] { ask(AP_END, cur); }); });
			setting(cell(), "… on its amplitude", [&](Rect q) { dose(q, b.xDepth[cur], true, c, string::f("%+.0f %%", b.xDepth[cur] * 100.f), [this](float v, bool) { ask(AP_CROSS, cur, 2, 0, v); }, 0.f, [this] { ask(AP_END, cur); }); });
		}
		return y + ((n + cols - 1) / cols) * ch;
	}
	float tools(float x, float y, float w) {  // over the drawing: what this type has
		const int t = type(cur);
		const NVGcolor c = seveColor(cur);
		std::vector<Chip> v;
		if (t == T_LFO || t == T_FREE)
			for (int k = 0; k < kShapes; k++) v.push_back({kShapesFr[k], shapeOf(at(cur, K_SHAPE)) == k, [this, k] { knob(K_SHAPE, float(k) / (kShapes - 1)); }, true});
		if (t == T_COMBO)
			for (int k = 0; k < kCombos; k++) v.push_back({kCombosFr[k], comboOf(at(cur, K_SHAPE)) == k, [this, k] { knob(K_SHAPE, float(k) / (kCombos - 1)); }, true});
		if (t == T_SLOPE)
			for (int k = 0; k < kSlopes; k++) v.push_back({kSlopesFr[k], slopeOf(at(cur, K_AUX)) == k, [this, k] { knob(K_AUX, k * kFollowStep); }, true});
		if (t == T_WOGGLE)
			for (int k = 0; k < WO_COUNT; k++) v.push_back({kWogglesFr[k], woggleIndex(at(cur, K_AUX)) == k, [this, k] { knob(K_AUX, k * kFollowStep); }, true});
		if (t == T_DEJAVU) {
			static const char* const dn[3] = {"Always new", "Looping", "Shuffled loop"};
			for (int k = 0; k < 3; k++) v.push_back({dn[k], std::fabs(at(cur, K_SHAPE) - 0.5f * k) < 0.02f, [this, k] { knob(K_SHAPE, 0.5f * k); }, true});
		}
		if (t == T_FRIENDS) {
			const int a = lead(cur), now = run(a);
			for (int n = 1; n <= JustFriends::kN; n++)
				v.push_back({n == 1 ? std::string("Alone") : string::f("%d linked", n), now == n, [this, n] { ask(AP_FRIENDS, cur, 0, n); }, a + n <= kSources});
			static const char* const fn[5] = {"Sine", "Hollow", "Straight", "Bulging", "Square"};
			for (int k = 0; k < 5; k++) v.push_back({fn[k], std::fabs(at(cur, K_SHAPE) - 0.25f * k) < 0.01f, [this, k] { knob(K_SHAPE, 0.25f * k); }, true});
		}
		if (t == T_SEQ) {
			const int n = len(cur);
			auto to = [this](int k) { ask(AP_LENGTH, cur, 0, k), ask(AP_END, cur); };
			v.push_back({"−", false, [=] { to(std::max(1, n - 1)); }, n > 1});
			for (int k : {8, 16, 32, 64}) v.push_back({string::f("%d steps", k), n == k, [=] { to(k); }, true});
			if (n != 8 && n != 16 && n != 32 && n != 64) v.push_back({string::f("%d steps", n), true, nullptr, true});
			v.push_back({"+", false, [=] { to(std::min(kMaxSteps, n + 1)); }, n < kMaxSteps});
			for (int k : {FI_RHYTHM, FI_RANDOM, FI_WALK, FI_WAVE, FI_UP, FI_DOWN, FI_INVERT, FI_REVERSE, FI_ZERO}) v.push_back({kFillsFr[k], false, [this, k] { ask(AP_FILL, cur, 0, k); }, true});
		}
		if (t == T_CURVE) {
			v.push_back({"Freehand", tool == PEN, [this] { tool = PEN; }, true});
			v.push_back({"Points", tool == POINTS, [this] { tool = POINTS; }, true});
			v.push_back({"Eraser", tool == RUB, [this] { tool = RUB; }, true});
			const int s = cur;
			v.push_back({"Start from…", false, [s] {
				ui::Menu* menu = createMenu();
				for (int k = 0; k < kCurveStarts; k++) menu->addChild(createMenuItem(kStartsFr[k], "", [=] { askCurve(CO_START, s, 0, k); }));
			}, true});
			v.push_back({shown.once ? "Once" : "Looping", shown.once != 0, [this, s] { askCurve(CO_PLAY, s, 0, !shown.once); }, true});
			if (shown.once) v.push_back({std::string("on: ") + kTrigsFr[shown.trig % kTrigs], false, [s] {
				ui::Menu* menu = createMenu();
				for (int k = 0; k < kTrigs; k++) menu->addChild(createMenuItem(kTrigsFr[k], "", [=] { askCurve(CO_TRIG, s, 0, k); }));
			}, true});
			v.push_back({shown.freeTime ? "In seconds" : "On the tempo", !shown.freeTime, [this, s] { askCurve(CO_SYNC, s, 0, !shown.freeTime); }, true});
			v.push_back({std::string("Grid ") + kGridsFr[shown.grid % kCurveGrids], false, [s] {
				ui::Menu* menu = createMenu();
				for (int k = 0; k < kCurveGrids; k++) menu->addChild(createMenuItem(kGridsFr[k], "", [=] { askCurve(CO_GRID, s, 0, k); }));
			}, true});
		}
		if (t != T_SEQ && t != T_CURVE && t != T_GRID && t != T_MUSE) {
			v.push_back({"Draw instead", false, [this] { knob(K_TYPE, T_CURVE), tool = PEN; }, true});
		}
		return chips(x, y, w, v, c);
	}
	void dice(float x, float y, float w) {
		const float g = 6.f, bw = (w - 7 * g) / 8.f;
		auto put = [&](int k, const std::string& s, Fn f, bool ok = true, bool strong = false) {
			const Rect r(Vec(x + k * (bw + g), y), Vec(bw, 30));
			btn(r, s, strong, std::move(f), hex(kAccent), ok, 14.f);
		};
		put(0, "Dice", [this] { ask(AP_ROLL, cur); }, true, true);
		put(1, "All new", [this] { ask(AP_OTHER, cur); });
		put(2, "Vary", [this] { ask(AP_VARY, cur, 0, 0, std::max(0.02f, amount)); });
		dose(Rect(Vec(x + 3 * (bw + g), y), Vec(bw, 30)), amount, false, hex(kAccent), string::f("by %.0f %%", amount * 100.f), [this](float v, bool) { amount = v; }, 0.3f);
		put(4, "Copy", [this] { ask(AP_COPY, cur); });
		put(5, "Paste", [this] { ask(AP_PASTE, cur); }, b.copied >= 0);
		put(6, "Clear", [this] { ask(AP_CLEAR, cur); });
		const int t = type(cur);
		put(7, "Trigger", [this] { ask(AP_TRIG, cur, 0, 0, 1.f); }, t == T_ENV || t == T_WOGGLE || t == T_FRIENDS || t == T_DEJAVU || (t == T_CURVE && shown.once));
	}

	// --- the sixteen
	void thumbs(Rect r) {
		const float g = 6.f, w = (r.size.x - 7 * g) / 8.f, h = (r.size.y - g) / 2.f;
		int count[kSources] = {};
		for (const SeveLink& l : links_) count[l.source]++;
		for (int k = 0; k < kTargets; k++) {
			int s = 0;
			float d = 0.f;
			char n[24];
			if (sap() && sap()->target(k, s, d, n, sizeof(n)) && s >= 0 && s < kSources) count[s]++;
		}
		for (int s = 0; s < kSources; s++) {
			const Rect q(r.pos.plus(Vec((s % 8) * (w + g), (s / 8) * (h + g))), Vec(w, h));
			const NVGcolor c = seveColor(s);
			kit::box(vg, q, hex(s == cur || over(q) ? kHover : kRaised), 6.f);
			const Rect t(q.pos.plus(Vec(5, 20)), Vec(w - 10, h - 25));
			kit::box(vg, t, hex(kGround), 3.f);
			traceOf(t.grow(Vec(-1, -2)), s, count[s] || s == cur ? c : alpha(c, 0.45f), 1.4f);
			if (s == cur) frame(vg, q, c, 6.f, 1.8f);
			text(vg, q.pos.x + 8, q.pos.y + 11, string::f("%d", s + 1), 14.f, c, NVG_ALIGN_LEFT, true);
			text(vg, q.pos.x + 27, q.pos.y + 11, type(s) == T_FRIENDS ? string::f("LINKED %d", s - lead(s) + 1) : std::string(kTypesFr[type(s)]), 11.5f, hex(kDim), NVG_ALIGN_LEFT, false, w - 52.f);
			if (count[s]) text(vg, q.pos.x + w - 8, q.pos.y + 11, string::f("%d", count[s]), 12.f, hex(kText), NVG_ALIGN_RIGHT, true);
			zone(q, [this, s] { choose(s); }).menu = [this, s] {
				choose(s);
				ui::Menu* menu = createMenu();
				menu->addChild(createMenuLabel(string::f("Source %d", s + 1)));
				menu->addChild(createMenuItem("Dice", "", [s] { ask(AP_ROLL, s); }));
				menu->addChild(createMenuItem("Copy", "", [s] { ask(AP_COPY, s); }));
				menu->addChild(createMenuItem("Paste", "", [s] { ask(AP_PASTE, s); }, b.copied < 0));
				menu->addChild(createMenuItem("Clear", "", [s] { ask(AP_CLEAR, s); }));
				menu->addChild(createMenuItem("See in LINKS", "", [s] { linksOnSeve(s); }));
			};
		}
	}

	// --- what it moves
	void moved(Rect r) {
		text(vg, r.pos.x, r.pos.y + 9, string::f("What source %d moves", cur + 1), 13.5f, hex(kDim));
		const float half = (r.size.x - 6.f) / 2.f;
		btn(Rect(r.pos.plus(Vec(0, 24)), Vec(half, 28)), "Link", true, [this] { seve(false), armSeve(cur); }, seveColor(cur));
		btn(Rect(r.pos.plus(Vec(half + 6.f, 24)), Vec(half, 28)), "See in LINKS", false, [this] { linksOnSeve(cur); });
		listBox = Rect(r.pos.plus(Vec(0, 62)), r.size.minus(Vec(0, 62)));
		clip = listBox;
		nvgSave(vg);
		nvgIntersectScissor(vg, listBox.pos.x, listBox.pos.y, listBox.size.x, listBox.size.y);
		float y = listBox.pos.y - scroll;
		const float top = y, w = listBox.size.x - 8.f, x = listBox.pos.x;
		const NVGcolor c = seveColor(cur);
		auto row = [&](const std::string& name, const std::string& where, NVGcolor tint, float v, bool off, std::function<void(float, bool)> set, Fn cut, Fn gone) {
			const Rect q(Vec(x, y), Vec(w, 62));
			kit::box(vg, q, hex(kRaised, off ? 0.5f : 1.f), 6.f);
			text(vg, x + 10, y + 13, name, 13.5f, hex(off ? kDim : kText), NVG_ALIGN_LEFT, true, w - 40.f);
			text(vg, x + 10, y + 28, where, 11.5f, tint, NVG_ALIGN_LEFT, false, w - 40.f);
			dose(Rect(Vec(x + 10, y + 37), Vec(w - (cut ? 84.f : 20.f), 19)), v, true, c, string::f("%+.0f %%", v * 100.f), std::move(set), 0.5f);
			if (cut) btn(Rect(Vec(x + w - 68, y + 37), Vec(60, 19)), off ? "off" : "cut", off, std::move(cut), hex(kDim), true, 11.5f);
			btn(Rect(Vec(x + w - 26, y + 6), Vec(18, 18)), "×", false, std::move(gone));
			y += 67.f;
		};
		for (const SeveLink& l : links_) {
			if (l.source != cur) continue;
			row(l.name, l.machine + " · " + l.where, l.color, l.amount, l.off, [l](float v, bool on) { seveLinkSet(l, std::fabs(v) < 0.005f ? 0.005f : v, l.off, on); },
			    [l] { seveLinkSet(l, l.amount, !l.off, false); }, [l] { seveLinkSet(l, 0.f, false, false); });
		}
		for (int k = 0; k < kTargets; k++) {
			int s = 0;
			float d = 0.f;
			char n[24] = {};
			if (!sap() || !sap()->target(k, s, d, n, sizeof(n)) || s != cur) continue;
			row(n, "setting taken with the mouse", hex(kDim), d, false, [k, d, last = std::make_shared<float>(d)](float v, bool) { if (AppPage* p = sap()) p->targetTurn(k, v - *last), *last = v; }, nullptr,
			    [k] { if (AppPage* p = sap()) p->targetOff(k); });
		}
		if (y == top) {
			text(vg, x, y + 12, "Nothing yet.", 14.f, hex(kText));
			text(vg, x, y + 32, "“Link”, then drag a knob of a machine:", 12.5f, hex(kDim), NVG_ALIGN_LEFT, false, w);
			text(vg, x, y + 49, "up or down, that is the amount.", 12.5f, hex(kDim), NVG_ALIGN_LEFT, false, w);
		}
		scrollMax = std::max(0.f, y - top - listBox.size.y), scroll = math::clamp(scroll, 0.f, scrollMax);
		if (scrollMax > 0.f) {
			const float hh = y - top, l = listBox.size.y * listBox.size.y / hh;
			kit::box(vg, Rect(Vec(x + listBox.size.x - 4.f, listBox.pos.y + (listBox.size.y - l) * scroll / scrollMax), Vec(3, l)), hex(kLine), 1.5f);
		}
		nvgRestore(vg);
		clip = box.zeroPos();
	}

	void read() {
		AppPage* p = sap();
		if (!p) return void(known = false);
		if (open_) known = p->beside(b) || known, p->curve(cur, shown);
		traceAt = (traceAt + 1) % 96;
		for (int s = 0; s < kSources; s++) trace[s][traceAt] = math::clamp(core::RackMod::get().seve[s].latest(), -1.f, 1.f);
	}
	void step() override {
		read();
		if (visible) links_ = seveLinks();
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		vg = a.vg, zones.clear(), clip = box.zeroPos();
		kit::box(vg, box.zeroPos(), hex(kPanel), 0.f);
		text(vg, 16, 23.5f, "SÈVE", 17.f, hex(kText), NVG_ALIGN_LEFT, true);
		btn(Rect(Vec(box.size.x - 80, 9), Vec(66, 28)), "Close", false, [] { seve(false); });
		if (!m()) return text(vg, 16, 70, "SÈVE comes with the first machine", 15.f, hex(kText)), void();
		float x = 74.f;
		pick(Rect(Vec(x, 9), Vec(118, 28)), kStyleNames[style], kStyles, style, [](int k) { return std::string(kStyleNames[k]); }, [this](int k) { style = k; });
		btn(Rect(Vec(x + 124, 9), Vec(118, 28)), "Randomize all", false, [this] { ask(AP_GEN, 0, 0, style); });
		btn(Rect(Vec(x + 248, 9), Vec(88, 28)), "Vary all", false, [] { ask(AP_MUTATE, 0); });
		btn(Rect(Vec(x + 342, 9), Vec(56, 28)), "Hold", b.frozen, [] { ask(AP_HOLD, 0); });
		btn(Rect(Vec(x + 404, 9), Vec(70, 28)), "Resync", false, [] { ask(AP_SYNC, 0); });
		btn(Rect(Vec(box.size.x - 232, 9), Vec(70, 28)), "Undo", false, [] { seveUndo(false); }, hex(kAccent), b.canUndo || seveRemovalNext(false));
		btn(Rect(Vec(box.size.x - 156, 9), Vec(70, 28)), "Redo", false, [] { seveUndo(true); }, hex(kAccent), b.canRedo || seveRemovalNext(true));
		const Rect r(Vec(16, 48), box.size.minus(Vec(32, 58)));
		const float th = math::clamp(r.size.y * 0.24f, 104.f, 168.f);
		thumbs(Rect(r.pos, Vec(r.size.x, th)));
		const float side = math::clamp(r.size.x * 0.24f, 220.f, 320.f), w = r.size.x - side - 24.f;
		float y = r.pos.y + th + 12.f;
		const int t = type(cur);
		std::vector<Chip> types;
		for (int k : kTypeOrder) types.push_back({kTypesFr[k], t == k, [this, k] { knob(K_TYPE, float(k)); }, true});
		y = chips(r.pos.x, y, w, types, seveColor(cur));
		y = tools(r.pos.x, y, w);
		// the drawing takes what the settings leave
		const int cols = w > 700.f ? 6 : 4, cells = t == T_COMBO ? 6 : t == T_ENV ? 8 : t == T_CURVE ? 5 : t == T_TURING || t == T_FRIENDS || t == T_MUSE || t == T_GRID ? 8 : t == T_DEJAVU ? 9 : 7;
		const bool cross = b.xFrom[cur] > 0.5f;
		const int rows = (cells + (cross ? (rated(t) ? 2 : 1) : 0) + cols - 1) / cols;
		const float foot = rows * 48.f + 44.f, bottom = r.pos.y + r.size.y;
		const Rect g(Vec(r.pos.x, y), Vec(w, std::max(90.f, bottom - y - foot - 8.f)));
		if (t == T_SEQ || t == T_GRID || t == T_MUSE) steps(g, seveColor(cur));
		else if (t == T_CURVE) curve(g, seveColor(cur));
		else live(g, t, seveColor(cur));
		y = settings(r.pos.x, g.pos.y + g.size.y + 8.f, w);
		dice(r.pos.x, y + 6.f, w);
		const float sx = r.pos.x + w + 24.f, sy = r.pos.y + th + 12.f;
		kit::box(vg, Rect(Vec(sx - 12.f, sy), Vec(1, bottom - sy)), hex(kLine), 0.f);
		moved(Rect(Vec(sx, sy), Vec(side, bottom - sy)));
		OpaqueWidget::draw(a);
	}
};
static Sap* page_ = nullptr;

static std::vector<SeveLink> linksSaid_;
widget::Widget* createSeve() {
	LinksDoor& d = linksDoor();  // the links, for its page (src/facades/SeveSheet.hpp)
	d.undo = seveUndo;
	d.links = [] {
		linksSaid_ = seveLinks();
		std::vector<LinksDoor::Link> v;
		for (const SeveLink& l : linksSaid_) {
			const auto part = [](float x) { return uint32_t(math::clamp(x, 0.f, 1.f) * 255.f + 0.5f); };
			const size_t of = l.where.find(" · ");  // "3 · FX": which one of its tracks, of its sounds
			v.push_back({l.source, l.machine, of == std::string::npos ? l.name : l.where.substr(0, of) + " " + l.name, part(l.color.r) << 16 | part(l.color.g) << 8 | part(l.color.b), l.amount, l.off, l.dev, l.target});
		}
		return v;
	};
	d.set = [](int n, float amount, bool off, bool going) { if (n >= 0 && n < int(linksSaid_.size())) seveLinkSet(linksSaid_[n], amount, off, going); };
	d.arm = [](int source, int64_t machine) {
		seve(false);
		if (machine >= 0) select(machine);
		armSeve(source);
	};
	d.machines = seveMachines, d.goals = seveGoals, d.make = seveLinkMake;
	return page_ = new Sap;
}
bool seveOpen() { return open_; }
void seveShown(bool on, int source) {
	open_ = on;
	if (!on && page_ && page_->holding) page_->holding = false, page_->stroke = false, Sap::ask(AP_END, 0), Sap::askCurve(CO_END, page_->cur);
	if (on && page_ && source >= 0) page_->choose(source);
}
std::vector<float> seveCurve(int source) {
	Curve c;
	std::vector<float> v;
	if (source < 0 || source >= kSources || !sap() || !page_ || page_->type(source) != T_CURVE || !sap()->curve(source, c)) return v;
	for (int i = 0; i < Sap::kBins; i++) v.push_back(c.at(float(i) / (Sap::kBins - 1)));
	return v;
}
void seveDraw(int source, const std::vector<float>& v) {
	if (source < 0 || source >= kSources || !sap() || !page_ || v.size() < 2) return;
	float bins[Sap::kBins];
	for (int i = 0; i < Sap::kBins; i++) {
		const float x = float(i) / (Sap::kBins - 1) * (v.size() - 1);
		const size_t a = std::min(size_t(x), v.size() - 2);
		bins[i] = math::clamp(v[a] + (v[a + 1] - v[a]) * (x - a), -1.f, 1.f);
	}
	if (page_->type(source) != T_CURVE) Sap::ask(AP_KNOB, source, K_TYPE, 0, float(T_CURVE));
	Sap::sendCurve(source, bins);
}
void seveUndo(bool redo) {
	undoLook();
	if (seveRemovalNext(redo)) return undoLast(redo);
	Sap::ask(redo ? AP_REDO : AP_UNDO, 0);
}
void seveShake(int a, int c, int d) {
	if (!page_ || !sap()) return;
	const int s = c % kSources;
	switch (a % 9) {
		case 8: Sap::ask(AP_KNOB, s, K_TYPE, 0, float(T_FRIENDS)), Sap::ask(AP_FRIENDS, s, 0, 1 + d % 6), Sap::ask(AP_TRIG, s, 0, 0, 1.f); break;
		case 0: seve(!open_, s); break;
		case 1: page_->choose(s), page_->tool = Sap::Tool(d % 3); break;
		case 2: Sap::ask(AP_KNOB, s, d % kKnobs, 0, d % kKnobs == K_TYPE ? float(d / 8 % seve::kTypes) : (d % 1000) / 500.f - 1.f); break;
		case 3: Sap::ask(AP_LENGTH, s, 0, 1 + d % kMaxSteps), Sap::ask(AP_FILL, s, 0, d % kFills); break;
		case 4: Sap::ask(AP_SELECT + d % (AP_END - AP_SELECT), s, 0, c / 16 % kStyles, (d % 100) / 100.f); break;
		case 5: for (int k = 0; k < kMaxSteps; k++) Sap::ask(AP_STEP, s, k, 0, std::sin(k * 0.1f * (d % 9))); Sap::ask(AP_END, s); break;
		case 6: Sap::askCurve(d % (CO_VARY + 1), s, d / 13 % kCurvePoints, d / 7 % 8, Vec((d % 1000) / 1000.f, (c % 2000) / 1000.f - 1.f)); break;
		case 7: Sap::ask(AP_CROSS, s, d % 3, c / 16 % (kSources + 1), (d % 2000) / 1000.f - 1.f); break;
	}
}

/// --seve: every tool, checked on what the module really holds.
bool seveTest() {
	static int f = 0, bad = 0;
	static json_t* kept = nullptr;
	Sap* p = page_;
	engine::Module* m = H().seve.m;
	auto say = [&](const char* what, bool ok) {
		bad += !ok;
		std::printf("sève : %-46s %s\n", what, ok ? "bon" : "<<< FAUX"), std::fflush(stdout);
	};
	if (!p || !m || !sap()) return say("elle est là", false), true;
	const Rect g(Vec(0, 0), Vec(640, 200));
	auto alike = [](json_t* x, json_t* y) { return (!x && !y) || json_equal(x, y); };  // absent on both sides: nothing was set
	auto same = [&](json_t* a, bool said = false) {  // the module writes what it was given
		json_t* now = APP->engine->moduleToJson(m);
		bool ok = json_equal(json_object_get(a, "params"), json_object_get(now, "params"));
		for (const char* k : {"steps", "sceneSteps", "curves", "cross", "pace", "pulses", "scenes"})  // (a TURING goes on turning: not compared)
			ok = ok && alike(json_object_get(json_object_get(a, "data"), k), json_object_get(json_object_get(now, "data"), k));
		if (said && !ok) {
			for (const char* k : {"steps", "sceneSteps", "curves", "cross", "pace", "pulses", "scenes"}) {
				json_t *x = json_object_get(json_object_get(a, "data"), k), *y = json_object_get(json_object_get(now, "data"), k);
				if (!alike(x, y)) {
					char *c = x ? json_dumps(x, JSON_COMPACT | JSON_ENCODE_ANY) : nullptr, *d = y ? json_dumps(y, JSON_COMPACT | JSON_ENCODE_ANY) : nullptr;
					std::printf("sève :   %s : %.300s\nsève :     relu %.300s\n", k, c ? c : "absent", d ? d : "absent"), std::free(c), std::free(d);
				}
			}
			json_t *x = json_object_get(a, "params"), *y = json_object_get(now, "params");
			for (size_t i = 0; i < json_array_size(x); i++) {
				const double u = json_number_value(json_object_get(json_array_get(x, i), "value")), v = json_number_value(json_object_get(json_array_get(y, i), "value"));
				if (u != v) std::printf("sève :   réglage %d : %.9g, relu %.9g\n", int(i), u, v);
			}
		}
		return json_decref(now), ok;
	};
	static float low = 9.f, high = -9.f;  // WOGGLE, watched while the others are tried
	if (f > 92 && f < 113) low = std::min(low, core::RackMod::get().seve[3].latest()), high = std::max(high, core::RackMod::get().seve[3].latest());
	switch (f++) {
		case 0: {
			bool listed = false;
			for (Item& i : H().items) listed = listed || i.id == m->id;
			say("là sans être dans la liste des machines", !listed);
			seve(true, 9);
			say("sa page ouverte, celle des liens fermée", seveOpen() && !linksOpen());
			p->knob(K_TYPE, T_SEQ), Sap::ask(AP_LENGTH, 9, 0, 64), Sap::ask(AP_END, 9);
			break;
		}
		case 10:
			say("64 pas", p->type(9) == T_SEQ && p->len(9) == 64);
			p->penSteps(g, Vec(0, 200), true, false), p->penSteps(g, Vec(639, 0), false, false), Sap::ask(AP_END, 9);
			break;
		case 20: {
			bool up = true;
			for (int i = 1; i < 64; i++) up = up && p->stepOf(9, i) > p->stepOf(9, i - 1);
			say("un trait d'un bout à l'autre remplit les 64 pas", up && p->stepOf(9, 0) < -0.95f && p->stepOf(9, 63) > 0.95f);
			seveUndo(false);
			break;
		}
		case 30:
			say("annulé d'un coup", p->stepOf(9, 63) < 0.5f && std::fabs(p->stepOf(9, 0)) < 0.7f);
			seveUndo(true), Sap::ask(AP_COPY, 9), Sap::ask(AP_PASTE, 12);
			break;
		case 40:
			say("copié sur la 13", p->len(12) == 64 && p->stepOf(12, 50) == p->stepOf(9, 50) && p->type(12) == T_SEQ);
			p->choose(2), p->knob(K_TYPE, T_CURVE), Sap::askCurve(CO_START, 2, 0, CS_LINE);
			break;
		case 50:
			p->penCurve(g, Vec(0, 100), true);
			for (int x = 10; x <= 640; x += 10) p->penCurve(g, Vec(x, 100.f - 90.f * std::sin(x * 6.2831853f / 640.f)), false);
			p->penEnd();
			break;
		case 60: {
			float far = 0.f;
			for (int i = 0; i <= 50; i++) far = std::max(far, std::fabs(p->shown.at(i / 50.f) - 0.9f * std::sin(i * 6.2831853f / 50.f)));
			say(string::f("dessinée à main levée : %d points, écart %.3f", p->shown.n, far).c_str(), far < 0.08f && p->shown.n > 4);
			Sap::askCurve(CO_START, 2, 0, CS_LINE), Sap::askCurve(CO_GRID, 2, 0, CG_FREE), Sap::askCurve(CO_ADD, 2, 0, 0, Vec(0.5f, 0.6f)), Sap::askCurve(CO_MOVE, 2, 0, 0, Vec(0.4f, -0.5f)), Sap::askCurve(CO_END, 2);
			break;
		}
		case 70:
			say("un point ajouté et tiré", p->shown.n == 3 && std::fabs(p->shown.x[1] - 0.4f) < 0.01f && std::fabs(p->shown.y[1] + 0.5f) < 0.01f);
			Sap::askCurve(CO_SHAPE, 2, 1, CF_SLOW);
			break;
		case 80:
			say("un morceau courbé", p->shown.form[1] == CF_SLOW);
			Sap::askCurve(CO_ERASE, 2, 1);
			break;
		case 90:
			say("un point gommé", p->shown.n == 2);
			p->choose(3), p->knob(K_TYPE, T_WOGGLE), p->knob(K_RATE, 1.f), p->knob(K_SHAPE, 1.f), p->knob(K_PHASE, 0.f), p->knob(K_AUX, 0.f), p->knob(K_SMOOTH, 0.f), p->knob(K_DEPTH, 1.f), p->knob(K_OFFSET, 0.f);
			p->choose(15), p->knob(K_TYPE, T_COMBO), p->knob(K_RATE, comboSourceNorm(0)), p->knob(K_PHASE, comboSourceNorm(9)), p->knob(K_SHAPE, 1.f / 3.f), p->knob(K_SMOOTH, 0.f), p->knob(K_DEPTH, 1.f), p->knob(K_OFFSET, 0.f);
			break;
		case 95: Sap::ask(AP_HOLD, 0); break;  // the mix has run by now: held with the two it mixes
		case 100: {
			const auto& r = core::RackMod::get();
			const float want = math::clamp(r.seve[0].latest() + r.seve[9].latest(), -1.f, 1.f);
			say(string::f("somme de deux sources : %+.2f (attendu %+.2f%s)", r.seve[15].latest(), want, p->b.frozen ? "" : ", pas figée").c_str(), std::fabs(want - r.seve[15].latest()) < 0.05f && p->b.frozen);
			Sap::ask(AP_HOLD, 0);
			p->choose(8), p->knob(K_TYPE, T_FRIENDS), Sap::ask(AP_FRIENDS, 8, 0, 6);
			for (int s = 8; s < 14; s++) p->choose(s), p->knob(K_DEPTH, 1.f), p->knob(K_OFFSET, 0.f);
			p->choose(11), p->knob(K_RATE, 0.f), p->knob(K_SHAPE, 0.5f), p->knob(K_PHASE, 0.f), p->knob(K_SMOOTH, 0.f), p->knob(K_AUX, 0.f);  // from the fourth: all of them
			break;
		}
		case 110: Sap::ask(AP_HOLD, 0); break;
		case 117: {
			say(string::f("WOGGLE bouge : %+.2f à %+.2f", low, high).c_str(), p->type(3) == T_WOGGLE && high - low > 0.01f && low >= -1.f && high <= 1.f);
			say("six liées, réglées depuis la quatrième", p->lead(13) == 8 && p->run(8) == 6 && m->params[seve::pid(8, K_SHAPE)].getValue() == 0.5f && p->b.frozen);
			const float ph = sap()->playsAt(8);
			float far = 0.f;
			for (int r = 0; r < 6; r++) {
				const float x = ph * (r + 1) - std::floor(ph * (r + 1)), want = 2.f * (x < 0.5f ? 2.f * x : 2.f - 2.f * x) - 1.f;
				far = std::max(far, std::fabs(want - core::RackMod::get().seve[8 + r].latest()));
			}
			say(string::f("chacune 1 à 6 fois plus vite : écart %.3f", far).c_str(), far < 0.02f);
			Sap::ask(AP_HOLD, 0);
			kept = APP->engine->moduleToJson(m);
			Sap::ask(AP_GEN, 0, 0, GS_GOA);
			break;
		}
		case 120: say("tirées au sort", !same(kept)), Sap::ask(AP_ROLL, 3), Sap::ask(AP_VARY, 9, 0, 0, 0.5f); break;
		case 130: APP->engine->moduleFromJson(m, kept); break;
		case 140: {
			say("enregistrée et relue à l'identique", same(kept, true));
			// a session of before: eight sources, no key of the new
			json_t* ps = json_object_get(kept, "params");
			for (int i = int(json_array_size(ps)) - 1; i >= 0; i--)
				if (json_integer_value(json_object_get(json_array_get(ps, i), "id")) >= 128) json_array_remove(ps, i);
			json_t* d = json_object_get(kept, "data");
			for (const char* k : {"steps", "sceneSteps", "anchorSteps"}) json_object_del(d, k);
			for (int i = 0; i < 128; i++) m->params[i].setValue(m->paramQuantities[i]->getDefaultValue());
			APP->engine->moduleFromJson(m, kept);
			break;
		}
		case 150: {
			json_t* ps = json_object_get(kept, "params");
			bool ok = json_array_size(ps) == 128;
			for (size_t i = 0; i < json_array_size(ps); i++) {
				json_t* o = json_array_get(ps, i);
				ok = ok && std::fabs(m->params[json_integer_value(json_object_get(o, "id"))].getValue() - json_number_value(json_object_get(o, "value"))) < 1e-5;
			}
			for (int s = 0; s < 8; s++) ok = ok && p->len(s) <= 8;
			say("une session d'avant (8 sources, 8 pas) relue", ok);
			json_decref(kept), kept = nullptr;
			const auto links = seveLinks();
			std::printf("sève : %d liens sur ses sources dans la session\n", int(links.size()));
			linksOnSeve(11);
			break;
		}
		case 160: {
			say("LIENS ouverte dessus, SÈVE fermée", linksOpen() && !seveOpen());
			seve(true, 9);
			std::printf("sève : %d essai%s raté%s\n", bad, bad > 1 ? "s" : "", bad > 1 ? "s" : ""), std::fflush(stdout);
			return true;
		}
	}
	return false;
}
}  // namespace shell
