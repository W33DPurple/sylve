// Push Session — the scene manager, on the screen. The Push shows the same
// page from anywhere with its Session button (Push Core holds it: core/
// Session.hpp), so this module takes no button of the instrument row any
// more; it stays what it was in Rack: the matrix drawn on its panel, live and
// clickable. A rack without this module loses nothing on the Push.
//
// The pad grid is a clip matrix: one column per instrument of the rack, in
// rack order, whether it holds patterns or not, and one row per pattern
// (top = 1). A pad sends that instrument to that pattern; a scene button sends
// every instrument to that row, on the next bar for everybody when EVERYBODY
// ON THE BAR is on (Shift + Session on the Push), else each one on its own
// boundary. Nothing to save: the view shows the live state of the instruments
// (what each scene asks of each machine is Push Core's, which saves it).
//
// The view is core/Session.hpp (Rack-free, tested), the columns come from
// core/SessionColumns.hpp: no call into the instruments, only their
// PatternLinks and a few atomics.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/PushDraw.hpp"
#include "../core/Session.hpp"
#include "../core/SessionColumns.hpp"
#include "../core/SpscQueue.hpp"
#include "../core/FbCache.hpp"
#include "../core/ScenePages.hpp"
#include "../core/TextWrap.hpp"
#include "../core/cernes/SessionGeom.hpp"  // (CERNES)
#include "../facades/Look.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppBridge.hpp"
#include "../core/AppSay.hpp"
#include "../core/AppSpot.hpp"
#endif

#include <string>
#include <vector>

using namespace push;

struct Session : Instrument {
	enum ParamId { NUM_PARAMS };
	enum InputId { NUM_INPUTS };
	enum OutputId { NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };

	session::View view_;
	/// Clicks on the panel's own pad grid (UI thread -> this module's process()).
	/// Not the instrument's `events` queue: Core's engine thread is the one
	/// producer of that one.
	SpscQueue<PushEvent, 64> uiEvents_;

	Session() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		// A scene clicked here asks what Push Core's scene map says (core/Session.hpp).
		view_.map = &session::sharedMap();
	}

	const char* pushName() const override { return "SESSION"; }
	PushColor pushColor() const override { return PushColor::White; }
	ButtonColor slotColor() const override { return ButtonColor::Green; }

	/// The Session button of the Push shows this page: no button of the row.
	bool takesSlot() const override { return false; }
	bool onBar() const { return core::Registry::get().sceneOnBar.load(std::memory_order_relaxed); }

	/// The columns, from the rack as it is right now.
	void findColumns() {
		session::fillColumns(view_, nullptr);
		// (2026-11-05) wave 4: the page of scenes Push Core shows (Shift + Up / Down).
		view_.scenePage = session::clampScenePage(session::sharedPage().load(std::memory_order_relaxed));
	}

	void onPushEvent(const PushEvent& e) override {
		// The rack may have changed since the last frame.
		if (e.type == PushEvent::Type::PadDown || e.type == PushEvent::Type::SceneButton)
			findColumns();
		view_.onEvent(e, onBar());
	}

	void processAudio(const ProcessArgs&) override {
		// A pad or a scene button clicked on the panel is the same event as the
		// one of the Push, taken here, on this module's own thread.
		PushEvent e;
		while (uiEvents_.pop(e))
			onPushEvent(e);
	}

	/// The names of the buttons, shown while Select is held.
	void legend(core::Legend& l, bool shiftLayer) const override { view_.legend(l, shiftLayer, onBar()); }

	void render(core::Canvas& c) override {
		findColumns();
		view_.render(c, running() ? currentTick() : 0, onBar());
		setStatus("%d column%s%s", view_.count, view_.count == 1 ? "" : "s", view_.count > session::kColumns ? " (8 shown)" : "");
	}
};

// ---------------------------------------------------------------------------
// Widget: the part of the Push that Session stands for. The pad grid and the
// scene buttons are drawn by the code that draws them on Push Core's panel
// (core/PushDraw), from the same measured layout, at the same scale and the
// same height: side by side, the two modules are one device.
// ---------------------------------------------------------------------------
namespace {

const char* const kTagline = "scene manager \u00b7 one press moves the whole rack to a section";
const char* const kNoJacks = "none: it finds the instruments of the rack by itself";
const std::vector<const char*> kShortHelp = {
	"On the Push: the Session button shows this page from any instrument.",
	"A column is an instrument, a row is a pattern: the top row is pattern 1.",
	"Pad: that instrument goes to that pattern.",
	"Scene button: the whole rack goes to that row.",
	"32 scenes, pages A-D: Shift + Up / Down on the Push (or Push Core's menu).",
	"Lit = playing, blinking = waiting, dim = holds something.",
	"Click the pads here, or play them on the Push.",
};
const std::vector<const char*> kHelp = {
	"On the Push, press Session: this page comes over the instrument you play (a short press "
	"keeps it, holding the button shows it while held; Note goes back). This module is the "
	"same page on the screen, and takes no button of the instrument row.",
	"Each pad column is an instrument of the rack, in rack order. With patterns: 303, TR-1000, FORET (its 32 patterns), "
	"Metropolis, CR-78 (its four memories), SH-101 (its sequence), Pro-One (its two sequences), Racine (its 32 scenes), Drums, Chords (progressions), Chant (phrases), "
	"Rosée (its 32 climates), "
	"Knobs (snapshots), Motion (scenes), Brume (its atmospheres), Ecorce (its 32 masters), Récolte (its 32 scenes); the note loops of Minimoog, Solina, Juno, Polysix, Easel, Taurus, DX7, Virus B, Nord Lead 2, Mono/Poly, CZ-101, Prophet-5, Jupiter-8, PPG Wave 2.2, PS-3100, JP-8000, ARP 2600, Odyssey, Wasp "
	"and Chords. An instrument without patterns is one pad: lit when it sounds. "
	"Each row is a pattern, the top row = 1. FORET, RACINE, CANOPEE, CHANT, ROSEE, BRUME, ORAGE, "
	"RECOLTE and ECORCE keep 32: their pads are their patterns of the page shown (B1-B8 on page B).",
	"Tap a pad: that instrument goes to that pattern. Its lit pad is the pattern playing, "
	"the blinking one is waiting, dim pads hold something. Red = that machine is muted.",
	"Scene buttons: the whole row at once, every instrument goes to that pattern, all on the "
	"next bar when EVERYBODY ON THE BAR is on (Shift + Session on the Push), else each one "
	"on its own boundary: the next bar, or the end of its pattern or pass.",
	"A scene can ask another pattern of a machine, or nothing (it stops): on the Push, hold "
	"a scene button and press a pad of that column (the same pad again = nothing). Delete + "
	"scene = back to the same row for everybody, Duplicate + scene + scene = copy. Push Core "
	"saves these choices with the patch.",
	"The eight encoders play a machine without leaving the page: its button on the row above "
	"the display chooses it (FORET, RACINE, CANOPEE, CHANT, ROSEE, BRUME, ORAGE: their LIVE page; "
	"the same button again, or Note, goes to it). Device = the rack: encoder n plays LIVE 1 of "
	"the machine on column n. A finger on an encoder keeps its control while you choose "
	"another machine; Shift + a tap on it (no turn) pins it there, again = free (saved with "
	"the patch, Undo takes it back).",
	"The pads and the scene buttons of this panel are those of the Push: click them. "
	"Muting a column and the columns beyond the eighth are on the Push only.",
	"32 SCENES (A1-D8): the scene buttons are the eight scenes of the page shown. On the Push, "
	"Shift + Up / Down on the Session page = the page before / after (PAGE B on the display), or "
	"Push Core's menu > Rack scenes: page shown. By default scene B3 asks each of the nine "
	"machines its pattern B3 (they keep 32, one per rack scene) and the other instruments their pattern 3 (they keep eight). The chain can go from one page to "
	"another; the page shown follows it.",
	"Nothing is stored here: the patterns belong to the instruments, the scenes to Push Core.",
};

// (2026-11-19, CERNES phase 2, lot invites) Push Session in the CERNES look
// (src/core/CHARTE_CERNES.md): the band (the brand disc of nine rings, its
// motif: a grid of rings, the clip matrix seen from above), the screen of
// the columns, then the matrix itself in keys of wood lit in the Push's
// colours, the scene buttons numbered at its right. The pads keep the
// millimetres of Core's device (core/cernes/SessionGeom.hpp): a click lands
// where it did. The strip of before (frames, help lines, "?") is gone: the
// help is in the menu ("How to play", "Show help on the panel").
namespace SG = cernes::sessionGeom;
const cernes::Identity& sessionId() { return cernes::identity(cernes::kIdSession); }

/// Session's motif: a grid of small rings (the clip matrix, each clip a cut
/// trunk), some lit like the patterns that play, the columns fading out.
void sessionMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	using namespace cernes;
	NVGcolor c = rgb(id.resin);
	Rand r(0x5E55u);
	const float pitch = 13.f;
	for (int row = 0; row < 3; row++)
		for (float x = x0 + 10.f; x < x1 - 4.f; x += pitch) {
			float y = 8.f + row * 10.f;
			float v = r.next();
			ring(vg, x, y, 3.6f, alpha(c, 0.10f), 1.f);
			if (v < 0.22f)
				disc(vg, x, y, 2.2f, alpha(c, 0.16f));
			else if (v < 0.5f)
				ring(vg, x, y, 1.6f, alpha(c, 0.10f), 0.9f);
		}
}

}  // namespace

/// The matrix: pads and scene buttons, live (what Session draws on its
/// canvas) and clickable, in CERNES keys; into a framebuffer, again only when
/// a pad, a button or a blink changes.
struct SessionGrid : widget::OpaqueWidget {
	Session* module = nullptr;
	pushdraw::View view;
	pushlayout::Hit held;
	facade::FbCache cache{1.f / 30.f};

	pushlayout::Hit hitTest(Vec pos) const {
		Vec mm = view.mm(pos);
		pushlayout::Hit h = pushlayout::hitTest(mm.x, mm.y);
		// The rest of the Push is not on this panel.
		if (h.kind != pushlayout::Kind::Pad && h.kind != pushlayout::Kind::Scene)
			h = pushlayout::Hit();
		return h;
	}

	void send(const PushEvent& e) {
		if (module)
			module->uiEvents_.push(e);
	}

	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || e.action != GLFW_PRESS)
			return;
		pushlayout::Hit h = hitTest(e.pos);
		if (h.kind == pushlayout::Kind::None) {
			e.unconsume();  // the module widget: dragging the module
			return;
		}
		e.consume(this);
		held = h;
		if (h.kind == pushlayout::Kind::Pad)
			send(PushEvent::padDown(h.a, h.b, 100));
		else
			send(PushEvent::sceneButton(h.a, true));
	}

	void onDragStart(const DragStartEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			e.consume(this);
	}

	void onDragEnd(const DragEndEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		if (held.kind == pushlayout::Kind::Pad)
			send(PushEvent::padUp(held.a, held.b));
		else if (held.kind == pushlayout::Kind::Scene)
			send(PushEvent::sceneButton(held.a, false));
		held = pushlayout::Hit();
	}

	void step() override {
		core::PaintSig g;
		if (module) {
			const core::Canvas& cv = module->frontCanvas();
			double t = system::getTime();
			bool anim = false;
			for (int i = 0; i < kPadRows * kPadCols; i++) {
				g.addBytes(&cv.pads[i], sizeof(PadState));
				anim = anim || cv.pads[i].anim != PadAnim::Steady;
			}
			for (int i = 0; i < kSceneButtons; i++) {
				g.addInt(static_cast<int>(cv.scene[i].color));
				g.addInt(static_cast<int>(cv.scene[i].led));
				anim = anim || (cv.scene[i].led == Led::Blink);
			}
			if (anim)
				g.addFloat(static_cast<float>(std::floor(t * 30.0)));  // a blink or a pulse: at the pace of the screen
		}
		g.addInt(static_cast<int>(held.kind) * 100 + held.a * 10 + held.b);
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
		OpaqueWidget::drawLayer(args, layer);
	}

	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		namespace pl = pushlayout;
		const core::Canvas* cv = module ? &module->frontCanvas() : nullptr;
		double t = system::getTime();
		Rand demo(0xC1A5u);
		for (int row = 0; row < kPadRows; row++)
			for (int col = 0; col < kPadCols; col++) {
				Rect r = view.rect(pl::padBox(row, col));
				bool down = held.kind == pl::Kind::Pad && held.a == row && held.b == col;
				PadState s = cv ? cv->pads[row * kPadCols + col] : PadState();
				bool off = pushdraw::padIsOff(s);
				NVGcolor c = off ? rgb(kKey) : pushdraw::padColorAt(s, t);
				if (!cv) {
					// The module browser: three columns with patterns, one playing in each.
					static const uint32_t kDemoCol[5] = {0xE89A3C, 0xD0704A, 0x5CCFA6, 0x9AD08A, 0xE8C25A};
					float v = demo.next();
					off = !(col < 5 && row >= 4 + (col % 3) - 1);
					NVGcolor dc = rgb(kDemoCol[col % 5]);
					c = off ? rgb(kKey) : (row == 7 - (col % 3) ? dc : mix(dc, rgb(kKey), 0.55f - 0.2f * v));
				}
				if (!off) {
					// A soft halo under a lit pad, as a lit key.
					nvgBeginPath(vg);
					nvgRoundedRect(vg, r.pos.x - 2.f, r.pos.y - 2.f, r.size.x + 4.f, r.size.y + 4.f, 6.f);
					nvgFillPaint(vg, nvgBoxGradient(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, 4.f, 6.f, alpha(c, 0.30f), alpha(c, 0.f)));
					nvgFill(vg);
				}
				key(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, !off, c);
				if (down)
					rstroke(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, 4.f, ink(0.8f), 1.5f);
			}
		// The scene buttons: keys numbered 1-8, lit in the Push's colour.
		for (int i = 0; i < kSceneButtons; i++) {
			Rect r = view.rect(pl::kScene[i]);
			TriState s = cv ? cv->scene[i] : TriState();
			float k = pushdraw::ledLevel(s.led, t);
			bool lit = k > 0.f;
			NVGcolor c = lit ? pushdraw::scale(rgb(pushdraw::triRgb(s.color)), 0.4f + 0.6f * k) : rgb(kKey);
			if (!cv && i == 1) {
				lit = true;
				c = rgb(0x6CD06C);
			}
			char num[4];
			std::snprintf(num, sizeof(num), "%d", i + 1);
			key(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, lit, c, num, kFontLabel);
			if (held.kind == pl::Kind::Scene && held.a == i)
				rstroke(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, 4.f, ink(0.8f), 1.5f);
		}
	}
};

/// The screen over the matrix: the line (the columns, the page of scenes,
/// ON THE BAR), and over each pad column its instrument and the pattern it
/// plays, read from the lines Session writes for the Push's display.
struct SessionScreen : widget::Widget {
	Session* module = nullptr;
	facade::FbCache cache{0.f};

	void step() override {
		core::PaintSig g;
		if (module) {
			const core::Canvas& cv = module->frontCanvas();
			g.addText(module->panelStatus());
			g.addBytes(cv.lines[1], sizeof(cv.lines[1]));
			g.addBytes(cv.lines[2], sizeof(cv.lines[2]));
			g.addBool(module->onBar());
			g.addBool(module->focused.load(std::memory_order_relaxed));
			g.addInt(session::clampScenePage(session::sharedPage().load(std::memory_order_relaxed)));
		}
		cache.step(this, g.h);
		widget::Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
		widget::Widget::drawLayer(args, layer);
	}

	/// Column `c` of a display line (8 characters), without its padding.
	static void column(const char* line, int c, char out[kDisplayColumnWidth + 1]) {
		int n = kDisplayColumnWidth;
		std::memcpy(out, line + displayColumnOffset(c), n);
		while (n > 0 && (out[n - 1] == ' ' || out[n - 1] == 0))
			n--;
		int s = 0;
		while (s < n && out[s] == ' ')
			s++;
		std::memmove(out, out + s, n - s);
		out[n - s] = 0;
	}

	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const NVGcolor res = rgb(sessionId().resin);
		const float ox = box.pos.x;  // the columns are placed in the panel's pixels
		const core::Canvas* cv = module ? &module->frontCanvas() : nullptr;
		bool focused = module && module->focused.load(std::memory_order_relaxed);
		int page = module ? session::clampScenePage(session::sharedPage().load(std::memory_order_relaxed)) : 0;
		bool onBar = module ? module->onBar() : true;

		// The line: the light (the page on the Push), the columns, the page, ON THE BAR.
		light(vg, 13.5f, SG::kLineY, focused, res, 3.5f);
		const char* st = module ? module->panelStatus() : "5 columns";
		text(vg, 24.f, SG::kLineY + 0.5f, focused ? "ON THE PUSH" : "SESSION BUTTON", kFontLabel, focused ? res : dim());
		float sx = 24.f + width(vg, focused ? "ON THE PUSH" : "SESSION BUTTON", kFontLabel) + 10.f;
		textCut(vg, sx, SG::kLineY + 0.5f, st, kFontLabel, ink(), box.size.x - sx - 150.f);
		char right[40];
		std::snprintf(right, sizeof(right), "PAGE %c%s", 'A' + page, onBar ? "  \xC2\xB7  ON THE BAR" : "");
		text(vg, box.size.x - 10.f, SG::kLineY + 0.5f, right, kFontSection, onBar ? res : dim(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, kSectionSpacing);
		hline(vg, 8.f, box.size.x - 8.f, 24.f, ink(0.06f));

		// A head over each column: the instrument, the pattern it plays.
		static const char* const kDemo[5][2] = {{"FORET", "P2"}, {"RACINE", "SC 3"}, {"CANOPEE", "LOOP"}, {"CHORDS", "PROG 1"}, {"SH-101", "SEQ"}};
		float cw = SG::padW() + 2.f;
		bool any = false;
		for (int c = 0; c < kPadCols; c++) {
			char name[kDisplayColumnWidth + 1] = "", state[kDisplayColumnWidth + 1] = "";
			if (cv) {
				column(cv->lines[1], c, name);
				column(cv->lines[2], c, state);
			}
			else if (c < 5) {
				std::snprintf(name, sizeof(name), "%s", kDemo[c][0]);
				std::snprintf(state, sizeof(state), "%s", kDemo[c][1]);
			}
			float x = SG::colX(c) - ox;
			if (c > 0)
				vline(vg, x - cw / 2.f, 30.f, box.size.y - 6.f, ink(0.05f));
			if (!name[0])
				continue;
			any = true;
			textCut(vg, x, SG::kNameY, name, kFontLabel, ink(), cw - 2.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			textCut(vg, x, SG::kStateY, state, kFontScreen, res, cw - 2.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, true);
		}
		float scx = SG::sceneX() - ox;
		text(vg, scx, SG::kNameY, "SCENE", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		char pg[4];
		std::snprintf(pg, sizeof(pg), "%c", 'A' + page);
		text(vg, scx, SG::kStateY, pg, kFontBig, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		if (!any)
			text(vg, (SG::colX(0) + SG::colX(7)) / 2.f - ox, (SG::kNameY + SG::kStateY) / 2.f, "no instrument in the rack yet", kFontScreen, faint(),
			     NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.f, true);
	}
};

#ifdef PUSHRACK_APP
struct SessionWidget : ModuleWidget, appcore::Does {
	int copied_ = -1;  // the scene that Paste copies, 0..31
	/// The columns of the rack as they are now (UI thread; large: one for all).
	static session::View& rackOf(Instrument** (&owners)) {
		static session::View columns;
		static Instrument* who[session::kMaxColumns];
		columns.map = &session::sharedMap();
		session::fillColumns(columns, who);
		owners = who;
		return columns;
	}
	/// What its page shows (res/pages/session.js, etat_): the machines, what each has and plays, the 32 scenes, what the ones of
	/// the page shown ask of each machine, the macros.
	std::string pageState() const {
		Instrument** who = nullptr;
		const session::View& v = rackOf(who);
		const session::SceneMap& m = session::sharedMap();
		const appcore::RackNow now = appcore::rackNow();
		std::string o = string::f("{\"plays\":%d,\"waits\":%d,\"page\":%d,\"all\":[%d,%d,%d,%d],\"pass\":%d,\"to\":%d,\"fade\":%d,\"cols\":[", now.plays, now.waits, now.page, now.onBar, now.mutesBack, now.fxBack, now.soft,
			m.barsPerPass(), now.to, static_cast<int>(now.fade * 100.f + 0.5f));
		for (int i = 0; i < v.count; i++) {
			const session::Column& c = v.columns[i];
			const core::PatternLink* l = c.link;
			const auto get = [](const auto& a) { return static_cast<int>(a.load(std::memory_order_relaxed)); };
			const bool there = l && c.patterns() > 0;
			// name, channel, muted, it sounds, how many patterns, those that hold something, the one that plays (-1 silent), the one that waits, it can be silent, it copies, 32 of them, note loops
			o += string::f("%s[%s,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%d]", i ? "," : "", appcore::quoted(c.name).c_str(), who[i] ? appcore::channelOf(who[i]) : -1, c.muted, c.sounds, c.patterns(),
				there ? l->used.load(std::memory_order_relaxed) : 0u, there && !get(l->silent) ? get(l->current) : -1, there ? get(l->queued) : -1, there && get(l->stoppable), there && get(l->copiesFrom), c.paged(), c.loops);
		}
		o += "],\"scenes\":[";
		session::RackChain t;
		m.chainTable(t);
		for (int n = 0; n < session::kScenes; n++) {
			const scenemood::SceneMood& k = m.moods[n];
			o += string::f("%s[%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]", n ? "," : "", appcore::quoted(m.name(n)).c_str(), k.root, k.mood, static_cast<int>(k.bpm * 10.f + 0.5f), k.ramp, k.meter, m.hasMutes(n),
				t.next(n), t.isAny(n), t.alt(n), t.times(n), t.chance(n));
		}
		o += "],\"cells\":[";
		for (int s = 0; s < session::kScenesPerPage; s++) {
			o += s ? ",[" : "[";
			for (int i = 0; i < v.count; i++)
				o += string::f(i ? ",%d" : "%d", v.cell(i, now.page * session::kScenesPerPage + s));
			o += "]";
		}
		o += "],\"macros\":[";
		for (int k = 0; k < appcore::kMacros; k++) {
			const appcore::Macro a = appcore::macro(appcore::theCore(), k);
			o += string::f("%s[%s,%d]", k ? "," : "", appcore::quoted(a.name.c_str()).c_str(), static_cast<int>(a.value * 100.f + 0.5f));
		}
		return o + "]}";
	}
	/// The hands on what it draws. `n` is a scene (0..31) or a value, `word` a column of the page ("3") or what is said there.
	bool pageHand(const char* verb, const char* word, int n, bool& done, std::string& said) {
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		using namespace appcore;
		int a = 0, b = 0;
		const int words = std::sscanf(word, "%d %d", &a, &b);
		done = true;
		if (is("state"))
			return said = pageState(), true;
		if (is("launch"))
			return done = sceneTell(TELL_LAUNCH, n), true;
		if (is("stopall"))
			return done = sceneTell(TELL_STOP, 0), true;
		if (is("keepnow"))
			return done = sceneTell(TELL_KEEP, n), true;
		if (is("stored"))
			return done = sceneTell(TELL_RELOAD, n), true;
		if (is("keepnew") || is("makefrom")) {  // what plays, or scene `n` as role `a`, in the first empty one: this page first
			Instrument** who = nullptr;
			const session::View& v = rackOf(who);
			const int page = is("makefrom") ? session::pageOfScene(n) : rackNow().page;
			int to = -1;
			for (int k = 0; k < session::kScenes && to < 0; k++) {
				const int at = (page * session::kScenesPerPage + k) % session::kScenes;
				if (v.sceneState(at) == session::SceneState::Empty && session::sharedMap().sceneBlank(at))
					to = at;
			}
			if (to < 0)
				return done = false, said = "The 32 scenes are taken", true;
			done = is("makefrom") ? sceneTell(TELL_DERIVE, n, to, static_cast<float>(a)) : sceneTell(TELL_KEEP, to);
			return said = "In scene " + std::string(session::sceneTag(to)), true;
		}
		if (is("called") && session::validScene(n)) {  // its name, typed
			appcore::typeWord("The name of scene " + std::string(session::sceneTag(n)), session::sharedMap().name(n), 8, true, [n](const std::string& t) {
				sceneTell(TELL_NAME, n, 0, 0.f, -1, t.c_str());
				return std::string();
			});
			return true;
		}
		if (is("setting")) {  // "scene which", n = the value; `which`: SceneTell from TELL_ROLE, the tempo in tenths
			const int k = TELL_ROLE + b;
			if (words == 2 && k <= TELL_PASS)
				done = sceneTell(static_cast<SceneTell>(k), a, n, k == TELL_BPM ? n * 0.1f : static_cast<float>(n));
			return true;
		}
		if (is("switch"))  // `a`: together on the bar, the mutes, the effects back, the macros softly
			return done = a >= 0 && a < 4 && sceneTell(static_cast<SceneTell>(TELL_ON_BAR + a), 0, n), true;
		if (is("fade"))  // towards scene `a`, n in thousandths; "end"
			return done = std::strcmp(word, "end") ? sceneTell(TELL_FADE, a, 0, n * 0.001f) : sceneTell(TELL_FADE_END, 0), true;
		if (is("page"))
			return done = sceneTell(TELL_PAGE, 0, n), true;
		if (is("macro"))
			return macroValue(theCore(), math::clamp(a, 0, kMacros - 1), n * 0.01f), true;
		done = false;
		if (!is("pattern") && !is("cell") && !is("copyto") && !is("clearit") && !is("mute") && !is("channel") && !is("machine"))
			return false;
		Instrument** who = nullptr;
		const session::View& v = rackOf(who);
		if (words < 1 || a < 0 || a >= v.count || !who[a])
			return true;
		const int64_t key = v.columns[a].key;
		if (is("pattern"))  // column `a` to pattern `n`, -1 = it stops
			done = (!v.columns[a].loops && who[a]->appOpenBlank(n)) || sceneTell(TELL_PATTERN, 0, n, 0.f, key);
		else if (is("cell"))  // in scene `b`: pattern `n`, -1 its own row, -2 nothing
			done = words == 2 && sceneTell(TELL_CELL, b, n, 0.f, key);
		else if (is("copyto"))  // its pattern `b` into `n`
			done = words == 2 && sceneTell(TELL_COPY, b, n, 0.f, key);
		else if (is("clearit"))
			done = sceneTell(TELL_CLEAR, n, 0, 0.f, key);
		else if (is("mute"))
			muteMachine(who[a], !machineMuted(who[a])), done = true;
		else if (is("channel"))
			done = channelMenu() && (channelMenu()(who[a]->id), true);
		else
			done = openMachine() && (openMachine()(who[a]->id), true);
		return true;
	}
	/// The buttons of its page. `word` = the scene, "B3".
	bool appDo(const char* verb, const char* word, int value, std::string& said) override {
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		bool done = false;
		if (inst && pageHand(verb, word, value, done, said))
			return done;
		if (is("keepset")) {
			const int k = appcore::rackSetKeep();
			return said = k ? string::f("Kept as SET %02d", k) : "No room: 32 sets", k > 0;
		}
		const std::string tag = word;
		const int n = tag.size() == 2 ? (tag[0] - 'A') * 8 + tag[1] - '1' : -1;
		if (!inst || !session::validScene(n))
			return false;
		if (is("copy"))
			return copied_ = n, said = "Scene " + tag + " copied", true;
		if (is("paste")) {
			if (copied_ < 0 || copied_ == n)
				return said = copied_ < 0 ? "Copy a scene first" : "It is the same scene", false;
			return said = "Pasted", appcore::sceneChange(appcore::SCENE_COPY, n, copied_);
		}
		if (is("samerow"))
			return said = "All on row " + std::string(1, tag[1]), appcore::sceneChange(appcore::SCENE_ROW, n);
		if (is("empty"))
			return said = "Nobody plays in it", appcore::sceneChange(appcore::SCENE_EMPTY, n);
		if (is("double")) {  // the pattern each machine plays in it, twice as long: an Undo a machine
			static session::View columns;  // (UI thread; large)
			static Instrument* owners[session::kMaxColumns];
			columns.map = &session::sharedMap();
			session::fillColumns(columns, owners);
			int done = 0;
			for (int i = 0; i < columns.count; i++) {
				const session::View::Target t = columns.target(i, n);
				if (columns.columns[i].loops || !owners[i] || t.kind != session::View::Target::Play || !(owners[i]->patternCan() & core::PC_PATTERN)
				    || !columns.columns[i].link->holds(t.pattern))
					continue;
				owners[i]->askPattern(core::PT_DOUBLE, t.pattern);
				done++;
			}
			return said = done ? string::f("%d patterns doubled", done) : "No pattern in it", done > 0;
		}
		return false;
	}
#else
struct SessionWidget : ModuleWidget {
#endif
	Session* inst = nullptr;
	SessionGrid* grid = nullptr;
	bool showHelp = false;
	bool roomMade = false;

	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(sessionId());
		return c;
	}

	SessionWidget(Session* module) : inst(module) {
		setModule(module);
		box.size = Vec(SG::kW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) {
			using namespace cernes;
			const Identity& id = sessionId();
			plate(vg, SG::kW, kPanelH, id);
			header(vg, SG::kW, id, "scene manager", -1.f, sessionMotif);
			well(vg, SG::kScreenX, SG::kScreenY, SG::kScreenW, SG::screenH());
			// The matrix sits in a shallow tray of the wood.
			zone(vg, SG::colX(0) - SG::padW() / 2.f - 6.f, SG::padTop() - 6.f,
			     SG::sceneRight() - (SG::colX(0) - SG::padW() / 2.f) + 12.f, SG::padBottom() - SG::padTop() + 12.f, 7.f, 0.03f);
		});
		auto* screen = new SessionScreen;
		screen->module = module;
		screen->box.pos = Vec(SG::kScreenX, SG::kScreenY);
		screen->box.size = Vec(SG::kScreenW, SG::screenH());
		addChild(screen);
		grid = new SessionGrid;
		grid->module = module;
		grid->box.pos = Vec(0.f, 0.f);
		grid->box.size = Vec(SG::kW, RACK_GRID_HEIGHT);
		grid->view.origin = Vec(SG::kOriginX, 0.f);
		addChild(grid);
	}

	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		ModuleWidget::step();
	}
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
		if (layer == 1 && showHelp)
			drawHelp(args.vg);
	}

	/// How to play, over the screen and the matrix (the menu's "Show help on the panel").
	void drawHelp(NVGcontext* vg) {
		using namespace cernes;
		const NVGcolor res = rgb(sessionId().resin);
		const float x = kMargin, y = kTop, w = box.size.x - 2.f * kMargin, h = kBottom - kTop;
		rrect(vg, x - 1.f, y - 1.f, w + 2.f, h + 2.f, 7.f, alpha(res, 0.6f));
		rrect(vg, x, y, w, h, 6.f, rgb(kWell, 0.97f));
		section(vg, x + 10.f, y + 14.f, "HOW TO PLAY", x + w - 10.f, res);
		std::shared_ptr<window::Font> f = look::font(look::CERNES, true);
		if (!f || f->handle < 0)
			return;
		nvgSave(vg);
		nvgIntersectScissor(vg, x, y + 24.f, w, h - 44.f);
		nvgFontFaceId(vg, f->handle);
		nvgFontSize(vg, kFontLabel);
		nvgTextLineHeight(vg, 1.18f);
		nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
		float ty = y + 28.f;
		for (const char* para : kShortHelp) {
			float b[4];
			nvgTextBoxBounds(vg, x + 20.f, ty, w - 30.f, para, nullptr, b);
			disc(vg, x + 12.f, ty + 6.5f, 2.f, res);
			nvgFontFaceId(vg, f->handle);
			nvgFontSize(vg, kFontLabel);
			nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
			nvgFillColor(vg, ink());
			nvgTextBox(vg, x + 20.f, ty, w - 30.f, para, nullptr);
			ty += b[3] - b[1] + 6.f;
		}
		nvgRestore(vg);
		text(vg, x + w / 2.f, y + h - 10.f, "a click closes  \xC2\xB7  all of it: right-click, How to play", kFontSection, faint(),
		     NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	}

	void onButton(const ButtonEvent& e) override {
		// The help covers the matrix: a click on it closes it, never launches a pattern.
		if (showHelp && e.button == GLFW_MOUSE_BUTTON_LEFT && e.pos.y >= cernes::kTop) {
			if (e.action == GLFW_PRESS)
				showHelp = false;
			e.consume(this);
			return;
		}
#ifdef PUSHRACK_APP
		// (voies) The head of a column: the channel its machine is heard on, alone or with others.
		if (inst && e.action == GLFW_PRESS && (e.button == GLFW_MOUSE_BUTTON_LEFT || e.button == GLFW_MOUSE_BUTTON_RIGHT) && appcore::channelMenu())
			if (const int64_t id = headAt(e.pos); id >= 0) {
				e.consume(this);
				appcore::channelMenu()(id);
				return;
			}
#endif
		ModuleWidget::onButton(e);
	}

#ifdef PUSHRACK_APP
	/// The machine whose name and pattern are at `p`, over the pads; -1 = none.
	int64_t headAt(Vec p) const {
		const float y = p.y - SG::kScreenY;
		if (y < SG::kNameY - 10.f || y > SG::kStateY + 10.f)
			return -1;
		for (int c = 0; c < kPadCols; c++)
			if (std::fabs(p.x - SG::colX(c)) <= SG::padW() / 2.f) {
				static session::View columns;  // (UI thread; large)
				static Instrument* owners[session::kMaxColumns];
				session::fillColumns(columns, owners);
				const int at = inst->view_.first + c;
				return at >= 0 && at < columns.count && owners[at] ? owners[at]->id : -1;
			}
		return -1;
	}
#endif

	void appendContextMenu(Menu* menu) override {
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("How to play", "", [](Menu* sub) {
			sub->addChild(createMenuLabel(kTagline));
			for (const char* para : kHelp)
				for (const std::string& line : core::wrapText(para))
					sub->addChild(createMenuLabel(line));
			sub->addChild(new MenuSeparator);
			sub->addChild(createMenuLabel("no cable: it finds the instruments of the rack"));
		}));
		menu->addChild(createBoolPtrMenuItem("Show help on the panel", "", &showHelp));
#ifdef PUSHRACK_APP
		menu->addChild(createSubmenuItem("Sets of the whole rack", "", [](Menu* sub) {
			const std::vector<appcore::RackSet> l = appcore::rackSets();
			for (const appcore::RackSet& s : l) {
				const int slot = s.slot;
				sub->addChild(createMenuItem(s.name, s.info + CHECKMARK(s.plays), [slot]() { appcore::rackSetGo(slot); }));
			}
			if (l.empty())
				sub->addChild(createMenuItem("No set kept yet", "", []() {}));
		}));
#endif
	}
};

Model* modelSession = createModel<Session, SessionWidget>("Session");
