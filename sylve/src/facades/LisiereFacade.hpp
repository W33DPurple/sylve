#pragma once
// The panel of Push LISIERE (instruments/Lisiere.cpp includes this file after
// the module). Drawn in code (NanoVG), in the CERNES look (facades/Look.hpp).
// 72 HP, from left to right:
//
//   the well    the four tracks: the sound (its family, its style, its effects),
//               its level over the last seconds, its steps (a click = written or
//               erased) and the one that plays; the eight scenes under them
//   the strips  a track each: volume, pan, M, S, its meter, its jacks (V/OCT,
//               GATE, its two outputs); then the master, then MOD IN and CV OUT
//   the editor  (charter § 10) every tab of Device, LIVE; its element = the track
// An empty track is drawn empty: a seed in a dashed circle, and what fills it.
#include "Editor.hpp"
#include "Facade.hpp"
#include "Look.hpp"
#include "NoteWays.hpp"
#include "PatternButton.hpp"
#include "../core/AppSay.hpp"
#include "../core/Bars.hpp"
#include "StepCopy.hpp"
#include "StepDrag.hpp"

namespace {

constexpr float kLisiereW = 72.f * 15.f;
const float kLwX = cernes::kMargin, kLwY = cernes::kTop, kLwW = 562.f, kLwH = 180.f;
constexpr float kLRowH = 36.f, kLRow0 = 4.f, kLSceneY = 152.f, kLSceneH = 22.f;  // in the well
const float kLsY = cernes::kTop + 186.f, kLsH = cernes::kBottom - cernes::kTop - 186.f;  // the strips
constexpr float kLStrip = 86.f, kLGap = 4.f;
inline float lStrip(int t) { return cernes::kMargin + (kLStrip + kLGap) * static_cast<float>(t); }
constexpr float kLJackLabel1 = 70.f, kLJack1 = 88.f, kLJackLabel2 = 108.f, kLJack2 = 126.f;  // in a strip
const float kLBayX = cernes::kMargin + 5.f * (kLStrip + kLGap), kLBayW = 562.f - 5.f * (kLStrip + kLGap);
inline float lBay(int c) { return kLBayX + kLBayW * (static_cast<float>(c) + 0.5f) / 3.f; }
const float kLEdX = cernes::kMargin + kLwW + cernes::kMargin, kLEdW = kLisiereW - cernes::kMargin - kLEdX, kLEdY = cernes::kTop, kLEdH = cernes::kBottom - cernes::kTop;
constexpr float kLEdZoom = 1.2f;

inline const cernes::Identity& lisiereId() { return cernes::identity(cernes::kIdLisiere); }
inline NVGcolor lResin(float a = 1.f) { return cernes::rgb(lisiereId().resin, a); }
inline NVGcolor lTrack(int t, float a = 1.f) {
	static const uint32_t c[lisiere::kTracks] = {0xC890E8, 0x60D0E0, 0xA8D860, 0xE8B050};
	return cernes::rgb(c[t & 3], a);
}

void paintLisierePanel(NVGcontext* vg) {
	using namespace cernes;
	plate(vg, kLisiereW, kPanelH, lisiereId());
	header(vg, kLisiereW, lisiereId(), "four sounds of ATELIER  \xC2\xB7  32 scenes");
	well(vg, kLwX, kLwY, kLwW, kLwH, 8.f);
	well(vg, kLEdX, kLEdY, kLEdW, kLEdH, 8.f);
	auto label = [&](float x, float y, const char* t, NVGcolor k) { text(vg, x, y, t, kFontSection, k, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE); };
	const float a = kLStrip * 0.27f, b = kLStrip * 0.73f;
	for (int t = 0; t < lisiere::kTracks; t++) {
		const float x = lStrip(t);
		zone(vg, x, kLsY, kLStrip, kLsH, 6.f, 0.045f);
		hline(vg, x + 6.f, x + kLStrip - 6.f, kLsY + 0.5f, lTrack(t, 0.7f));
		label(x + a, kLsY + kLJackLabel1, "V/OCT", dim());
		label(x + b, kLsY + kLJackLabel1, "GATE", dim());
		label(x + a, kLsY + kLJackLabel2, "OUT L", lTrack(t));
		label(x + b, kLsY + kLJackLabel2, "OUT R", lTrack(t));
	}
	const float mx = lStrip(4);
	zone(vg, mx, kLsY, kLStrip, kLsH, 6.f, 0.07f);
	hline(vg, mx + 6.f, mx + kLStrip - 6.f, kLsY + 0.5f, lResin(0.8f));
	text(vg, mx + 8.f, kLsY + 11.f, "MASTER", kFontSection, lResin(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
	label(mx + a, kLsY + kLJackLabel2, "MIX L", lResin());
	label(mx + b, kLsY + kLJackLabel2, "MIX R", lResin());
	static const char* const bay[6] = {"MOD 1", "MOD 2", "CV 1", "MOD 3", "MOD 4", "CV 2"};
	for (int i = 0; i < 6; i++)
		label(lBay(i % 3), kLsY + 7.f + 71.f * static_cast<float>(i / 3), bay[i], i % 3 == 2 ? lResin() : dim());
}

/// What the panel shows of a machine; without one (the browser), a set of a small piece.
struct LShown {
	Lisiere* m = nullptr;
	bool full(int t) const { return m ? m->m_->slot(t).full != 0 : t < 3; }
	int receiver() const { return m ? clamp(m->surface_->receiver(), 0, lisiere::kTracks - 1) : -1; }  // (souris) the notes of another machine play it
	bool selected(int t) const { return (m ? m->surface_->track : 0) == t; }
	void name(int t, char* out, size_t n) const {
		static const char* const demo[4] = {"BASS Dub", "PAD Ambient", "PLUCK Techno", ""};
		if (m) {
			char b[17];
			std::memcpy(b, m->m_->slot(t).name, sizeof(b));
			b[16] = 0;
			std::snprintf(out, n, "%s", b);
		}
		else
			std::snprintf(out, n, "%s", demo[t]);
	}
	void kind(int t, char* out, size_t n) const {
		if (!m) {
			std::snprintf(out, n, "3 effects");
			return;
		}
		const lisiere::Slot& s = m->m_->slot(t);
		int fx = 0;
		for (int k = 0; k < onde::kFxSlots; k++)
			fx += s.s.fx.slot[k].fx != core::IFX_NONE ? 1 : 0;
		std::snprintf(out, n, "%s %s", atelier::kFamilyNames[s.family < atelier::kFamilies ? s.family : 0], atelier::kStyleNames[s.style < atelier::kStyles ? s.style : 0]);
		char nm[17];
		name(t, nm, sizeof(nm));
		if (!strcasecmp(nm, out))  // a sound of GEN bears them already
			std::snprintf(out, n, "%d steps = %s", len(t), core::barsWord(len(t), core::RATE_NORMAL, atelier::kRateTicks[clamp(m->m_->seq[t].rate, 0, atelier::kRates - 1)]).t);
		if (fx)
			std::snprintf(out + std::strlen(out), n - std::strlen(out), "  \xC2\xB7  %d FX", fx);
	}
	int len(int t) const { return m ? std::max(1, std::min(atelier::kSeqSteps, m->m_->seq[t].now().len)) : 16; }
	int pos(int t) const { return m ? (m->surface_->running && !m->m_->play.halted ? m->m_->seq[t].readStep() : -1) : -1; }
	int step(int t, int i, float& vel) const {
		if (!m) {
			vel = 0.8f;
			return t < 3 && i % (t == 0 ? 4 : t == 1 ? 8 : 3) == 0 ? 1 : 0;
		}
		const atelier::SeqStep& s = m->m_->seq[t].now().s[i];
		vel = s.tie ? 0.3f : static_cast<float>(s.vel) / 127.f;
		return s.on() || s.tie ? 1 : 0;
	}
	int prob(int t, int i) const { return m && m->m_->seq[t].now().s[i].on() ? m->m_->seq[t].now().s[i].prob : 100; }
	float level(int t) const { return m ? std::sqrt(clamp(m->m_->tr[t].peak / 10.f, 0.f, 1.f)) : t < 3 ? 0.6f - 0.12f * static_cast<float>(t) : 0.f; }
	bool muted(int t) const { return m && m->m_->muted(t); }
	bool solo(int t) const { return m && ((m->m_->play.solo >> t) & 1u); }
	bool waits(int t, bool s) const { return m && (((s ? m->m_->play.soloWait : m->m_->muteWait) >> t) & 1u); }
	/// It makes no sound: muted, or another plays alone.
	bool off(int t) const { return m && (m->m_->muted(t) || m->m_->play.shut(t)); }
};

/// (souris) Which track the notes of another machine play: the menu of the panel, and a click on
/// their name in the well.
inline void receiveMenu(Lisiere* m, ui::Menu* menu) {
	auto choose = [m](int to) {
		static int n = 0;
		n = (n + 1) % 100000;
		const int g = 3 * core::kEditGestureBase + n;  // each choice: an entry of Undo
		core::EditorLink& link = m->surface_->editor;
		const int t = clamp(m->surface_->track, 0, lisiere::kTracks - 1);
		link.set(t * pushlisiere::kRefs + pushlisiere::R_RECV, static_cast<float>(to), g, t);
		link.end(g);
	};
	LShown sh;
	sh.m = m;
	const int now = m->m_->play.recv;
	for (int i = 0; i <= lisiere::kTracks; i++) {
		char b[20] = "no sound";
		if (i > 0 && sh.full(i - 1))
			sh.name(i - 1, b, sizeof(b));
		menu->addChild(createCheckMenuItem(i ? string::f("Track %d", i) : "The track shown", i ? b : "", [now, i]() { return now == i; }, [choose, i]() { choose(i); }));
	}
}

/// The well: the four tracks and the eight scenes.
struct LisiereDisplay : widget::OpaqueWidget APP_SPOTS {
#ifdef PUSHRACK_APP
	bool spot(const char* word, math::Rect& out) override {
		return same(word, "#notes in") && !giver.empty() && place(this, math::Rect(kNameX + 18.f, kLRow0 + kLRowH * static_cast<float>(sh.receiver()) + 18.f, kWaveX - kNameX - 26.f, 16.f), out);
	}
	bool says(const char* word, std::string& out) override { return same(word, "#notes in") && (out = giver.empty() ? "NOBODY" : string::f("%d %s", sh.receiver() + 1, giver.c_str()), true); }
#endif
	std::string giver;  // (souris) whose notes it plays now
	double giverAt = 0.0;
	static constexpr int kHist = 60;
	static constexpr float kNameX = 14.f, kWaveX = 158.f, kWaveW = 96.f, kStepX = 266.f, kStepW = 278.f, kMeterX = 550.f;
	Lisiere* module = nullptr;
	LShown sh;
	facade::FbCache cache{1.f / 30.f};
	float hist[lisiere::kTracks][kHist] = {};  // the level, newest last
	double at = 0.0;
	void step() override {
		sh.m = module;
		if (module) {
			const double now = system::getTime();
			if (now - at > 1.0 / 20.0) {
				at = now;
				for (int t = 0; t < lisiere::kTracks; t++) {
					std::memmove(hist[t], hist[t] + 1, sizeof(float) * (kHist - 1));
					const float lv = sh.level(t);
					hist[t][kHist - 1] = lv < 0.02f ? 0.f : lv;
				}
			}
			if (now - giverAt > 0.25) {
				giverAt = now;
				giver = noteway::giver(module);
			}
			core::PaintSig g;
			g.addText(giver.c_str());
			g.addInt(sh.receiver());
			char b[48];
			for (int t = 0; t < lisiere::kTracks; t++) {
				g.addBool(sh.full(t)), g.addBool(sh.selected(t)), g.addBool(sh.off(t));
				sh.name(t, b, sizeof(b));
				g.addText(b);
				sh.kind(t, b, sizeof(b));
				g.addText(b);
				g.addInt(sh.len(t)), g.addInt(sh.pos(t)), g.addInt(module->m_->seq[t].rate);
				for (int i = 0; i < sh.len(t); i++) {
					float v;
					g.addInt(sh.step(t, i, v) + 2 * sh.prob(t, i));
					g.addFloat(v);
				}
				for (float x : hist[t])
					g.addFloat(x);
			}
			g.addInt(drag.sign()), g.addInt(copy.sign()), g.addInt(core::meter::ticksPerBar());
			const lisiere::Lisiere& m = *module->m_;
			g.addInt(m.cur), g.addInt(m.queued);
			g.addBool(m.queued >= 0 && blink());
			g.addInt(session::shownPage());
			for (int i = 0; i < lisiere::kScenes; i++) {
				g.addInt(m.filled(i)), g.addBool(m.sceneUsed(i));
				g.addInt(module->surface_->editor.chainShown(i));
			}
			cache.step(this, g.h);
		}
		OpaqueWidget::step();
	}
	static bool blink() { return std::fmod(system::getTime(), 0.5) < 0.25; }
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
	}
	static int rowsOf(int len) { return (len + 15) / 16; }
	void row(NVGcontext* vg, int t) {
		using namespace cernes;
		const float y = kLRow0 + kLRowH * static_cast<float>(t), h = kLRowH, mid = y + h / 2.f;
		const bool full = sh.full(t), sel = sh.selected(t), off = sh.off(t);
		if (sel) {
			rrect(vg, 4.f, y + 1.f, box.size.x - 8.f, h - 2.f, 5.f, lTrack(t, 0.12f));
			rstroke(vg, 4.f, y + 1.f, box.size.x - 8.f, h - 2.f, 5.f, lTrack(t, 0.6f));
		}
		char b[48], n[4];
		std::snprintf(n, sizeof(n), "%d", t + 1);
		text(vg, kNameX, mid, n, kFontBig, lTrack(t, full && !off ? 1.f : 0.5f));
		const float x = kNameX + 18.f, w = kWaveX - x - 8.f;
		if (!full) {
			// The seed that waits, the way in, the steps it will have.
			text(vg, x, y + 12.f, "EMPTY", kFontScreen, dim());
			const bool given = !giver.empty() && t == sh.receiver();
			textCut(vg, x, y + 26.f, given ? (giver + " plays it: silent").c_str() : sel ? "the track chosen" : "no sound, no notes", kFontSection,
			        given ? rgb(kRec) : sel ? lTrack(t, 0.8f) : faint(), w, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
			const float cx = kWaveX + 16.f;
			for (int k = 0; k < 12; k++) {
				const float a0 = static_cast<float>(k) * 0.5236f;
				nvgBeginPath(vg);
				nvgArc(vg, cx, mid, 11.f, a0, a0 + 0.28f, NVG_CW);
				nvgStrokeColor(vg, lTrack(t, 0.55f));
				nvgStrokeWidth(vg, 1.2f);
				nvgStroke(vg);
			}
			leaf(vg, cx - 5.f, mid + 4.f, 13.f, -0.72f, lTrack(t, 0.5f));
			text(vg, cx + 22.f, mid, "SEND from ATELIER, or BROWSE", kFontLabel, sel ? dim() : faint(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f, true);
			return;
		}
		sh.name(t, b, sizeof(b));
		textCut(vg, x, y + 12.f, b, kFontScreen, off ? faint() : sel ? lTrack(t) : ink(), w);
		sh.kind(t, b, sizeof(b));
		if (!giver.empty() && t == sh.receiver())  // a click there: which track plays them
			textCut(vg, x, y + 26.f, ("notes of " + giver).c_str(), kFontSection, lTrack(t), w, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
		else
			textCut(vg, x, y + 26.f, b, kFontSection, dim(), w, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
		// Its level over the last three seconds, newest on the right.
		const float wy = y + 5.f, wh = h - 10.f;
		rrect(vg, kWaveX, wy, kWaveW, wh, 3.f, nvgRGBA(0, 0, 0, 90));
		hline(vg, kWaveX + 3.f, kWaveX + kWaveW - 3.f, mid, lTrack(t, 0.3f));
		nvgBeginPath(vg);
		auto at = [&](int i) {
			return module ? hist[t][i] : 0.75f * sh.level(t) * std::fabs(std::sin(static_cast<float>(i) * (0.21f + 0.07f * static_cast<float>(t)))) + 0.05f;
		};
		for (int k = 0; k < 2 * kHist; k++) {
			const int i = k < kHist ? k : 2 * kHist - 1 - k;
			const float px = kWaveX + 2.f + (kWaveW - 4.f) * static_cast<float>(i) / (kHist - 1), a = at(i) * (wh / 2.f - 2.f);
			if (k == 0)
				nvgMoveTo(vg, px, mid - a);
			else
				nvgLineTo(vg, px, k < kHist ? mid - a : mid + a);
		}
		nvgClosePath(vg);
		nvgFillColor(vg, lTrack(t, off ? 0.25f : 0.8f));
		nvgFill(vg);
		// Its steps, sixteen a line.
		const int len = sh.len(t), pos = sh.pos(t), lines = rowsOf(len);
		const float cw = kStepW / 16.f, ch = (h - 4.f) / static_cast<float>(lines), r = std::min(7.f, ch / 2.f - 0.4f);
		for (int i = 0; i < lines * 16; i++) {
			const float cx = kStepX + cw * (static_cast<float>(i % 16) + 0.5f), cy = y + 2.f + ch * (static_cast<float>(i / 16) + 0.5f);
			float v = 0.f;
			const int st = i < len ? sh.step(t, i, v) : 0;
			const int prob = i < len ? sh.prob(t, i) : 100;
			stepDisc(vg, cx, cy, r, st, v, lTrack(t, off ? 0.4f : 0.9f * facade::probFade(prob)), i % 4 == 0, i < len);
			if (ch >= 11.f)  // over its disc: the lines are close; three or four of them: paler alone
				facade::probMark(vg, cx + facade::kProbMarkW / 2.f, ch >= 30.f ? cy - r - 5.f : cy, prob);
			if (i == pos)
				ring(vg, cx, cy, r + 0.6f, ink(), 1.4f);
		}
		meterV(vg, kMeterX, y + 5.f, 5.f, h - 10.f, sh.level(t), lTrack(t, off ? 0.4f : 1.f));
		if (const int i = drag.step; drag.on(i, t))
			facade::stepBubble(vg, drag, Vec(kStepX + cw * (static_cast<float>(i % 16) + 0.5f), y + 2.f + ch * (static_cast<float>(i / 16) + 0.5f)), box.size.x, ink(), lTrack(t));
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		for (int t = 0; t < lisiere::kTracks; t++)
			row(vg, t);
		hline(vg, 8.f, box.size.x - 8.f, kLSceneY - 3.f, ink(0.08f));
		copy.draw(vg, ink(), [this](int at, math::Rect& r) {
			const int t = at >> 8, i = at & 0xFF;
			const float cw = kStepW / 16.f, ch = (kLRowH - 4.f) / rowsOf(sh.len(t));
			r = math::Rect(Vec(kStepX + cw * (i % 16), kLRow0 + kLRowH * t + 2.f + ch * (i / 16)), Vec(cw, ch));
			return i < sh.len(t);
		});
		const float pitch = (box.size.x - 16.f) / push::kSceneButtons;
		for (int n = 0; n < push::kSceneButtons; n++) {
			const int i = module ? session::buttonPattern(n) : n;  // (corrlis) the page of the rack shown
			const float x = 8.f + pitch * static_cast<float>(n) + 2.f, w = pitch - 4.f;
			const bool cur = module ? i == module->m_->cur : i == 0, wait = module && i == module->m_->queued, used = module ? module->m_->sceneUsed(i) : i < 3;
			if (cur)
				rrect(vg, x, kLSceneY, w, kLSceneH, 4.f, lResin(0.9f));
			else {
				rrect(vg, x, kLSceneY, w, kLSceneH, 4.f, wait && blink() ? lResin(0.5f) : rgb(kKey, used ? 1.f : 0.45f));
				rstroke(vg, x, kLSceneY, w, kLSceneH, 4.f, used ? lResin(0.45f) : rgb(kKeyLine, 0.7f));
			}
			const NVGcolor c = cur ? rgb(kWell) : used ? ink() : faint();
			char b[8];
			std::snprintf(b, sizeof(b), "%s", session::sceneTag(i));
			const float my = kLSceneY + kLSceneH / 2.f + 0.5f;
			text(vg, x + 7.f, my, b, kFontScreen, c);
			const int mask = module ? (used || cur ? module->m_->filled(i) : 0) : i < 3 ? 7 : 0;
			for (int t = 0; t < lisiere::kTracks; t++) {
				if ((mask >> t) & 1)
					disc(vg, x + 22.f + 6.f * static_cast<float>(t), my, 2.4f, cur ? rgb(kWell) : lTrack(t));
				else if (used)
					disc(vg, x + 22.f + 6.f * static_cast<float>(t), my, 1.f, cur ? rgb(kWell, 0.5f) : faint());
			}
			const int next = module ? module->surface_->editor.chainShown(i) : -1;
			if (next >= 0) {
				std::snprintf(b, sizeof(b), ">%s", session::sceneTag(next));  // (corr3) as the buttons are named
				text(vg, x + w - 4.f, my, b, kFontSection, c, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			}
		}
	}
	/// The step under the mouse: its track * 256 + its number; -1 = none.
	int stepAt(Vec p) const {
		if (!module || p.y < kLRow0 || p.y >= kLRow0 + kLRowH * lisiere::kTracks || p.x < kStepX || p.x >= kStepX + kStepW)
			return -1;
		const int t = clamp(static_cast<int>((p.y - kLRow0) / kLRowH), 0, lisiere::kTracks - 1);
		if (!sh.full(t))
			return -1;
		const int lines = rowsOf(sh.len(t)), line = clamp(static_cast<int>((p.y - kLRow0 - kLRowH * t - 2.f) / ((kLRowH - 4.f) / lines)), 0, lines - 1);
		const int st = 16 * line + clamp(static_cast<int>((p.x - kStepX) / (kStepW / 16.f)), 0, 15);
		return st < sh.len(t) ? t * 256 + st : -1;
	}
	void onButton(const ButtonEvent& e) override {
		if (!module || e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT || e.pos.y >= kLRow0 + kLRowH * lisiere::kTracks) {
			if (e.button == GLFW_MOUSE_BUTTON_LEFT)
				OpaqueWidget::onButton(e);
			return;  // a right click: the module's menu
		}
		const int t = clamp(static_cast<int>((e.pos.y - kLRow0) / kLRowH), 0, lisiere::kTracks - 1);
		core::EditorLink& link = module->surface_->editor;
		if (const int at = stepAt(e.pos); at >= 0) {
			const int st = at & 0xFF;
			{
				// (souris) Alt on a note: dragged, its velocity (+ Shift: its probability); let go at once, a click.
				const atelier::SeqStep& s = module->m_->seq[t].now().s[st];
				if (copy.press(e.mods & RACK_MOD_MASK, at, e.pos, s.on())) {
				}
				else if (!s.on() || !drag.press(e.mods & RACK_MOD_MASK, st, t, s.vel, s.prob))
					link.act(pushlisiere::Surface::PA_STEP, (t << 8) | st);
				e.consume(this);
				return;
			}
		}
		if (!giver.empty() && t == sh.receiver() && e.pos.x >= kNameX + 18.f && e.pos.x < kWaveX - 8.f && e.pos.y >= kLRow0 + kLRowH * static_cast<float>(t) + 18.f) {
			ui::Menu* menu = createMenu();
			menu->addChild(createMenuLabel("The notes of " + giver + " play"));
			receiveMenu(module, menu);
			e.consume(this);
			return;
		}
		link.act(pushlisiere::Surface::PA_TRACK, t);
		e.consume(this);
	}
	facade::StepDrag drag;
	facade::StepCopy copy;  // (28/12) Ctrl + drag a step onto another, of its track or not
	void onDragMove(const DragMoveEvent& e) override {
		using S = pushlisiere::Surface;
		if (module && e.button == GLFW_MOUSE_BUTTON_LEFT && drag.move(e.mouseDelta.y))
			module->surface_->editor.act(drag.what == facade::StepDrag::VEL ? S::PA_VEL : S::PA_PROB, S::stepArg(drag.track, drag.step, drag.now, drag.seq() == facade::StepDrag::DS_NEXT));
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			copy.move(e.mouseDelta.div(getAbsoluteZoom()), [this](Vec p) { return stepAt(p); });
		OpaqueWidget::onDragMove(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (module && e.button == GLFW_MOUSE_BUTTON_LEFT && drag.release())
			module->surface_->editor.act(pushlisiere::Surface::PA_STEP, (drag.track << 8) | drag.step);
		int a, b;
		if (module && e.button == GLFW_MOUSE_BUTTON_LEFT)
			if (const facade::StepCopy::End end = copy.release(a, b))
				module->surface_->editor.act(end == facade::StepCopy::COPY ? pushlisiere::Surface::PA_STEPCOPY : pushlisiere::Surface::PA_STEP,
				                             end == facade::StepCopy::COPY ? a << 16 | b : b);
		OpaqueWidget::onDragEnd(e);
	}
};

/// A track's strip: its number, volume, pan, M, S, meter (they belong to the scene: no Rack param).
struct LisiereStrip : widget::OpaqueWidget {
	static constexpr float kVolX = 22.f, kPanX = 55.f, kKnobY = 38.f, kVolR = 14.f, kPanR = 9.f, kMeterX = 76.f, kKeyY = 4.f, kKeyW = 15.f, kKeyH = 14.f, kMX = 40.f, kSX = 57.f;
	Lisiere* module = nullptr;
	int track = 0;
	LShown sh;
	facade::FbCache cache{1.f / 30.f};
	int turning = 0;  // 1 the volume, 2 the pan
	float value = 0.f;
	int gesture = 0;
	int ref(int what) const { return track * pushlisiere::kRefs + (what == 2 ? pushlisiere::R_PAN : pushlisiere::R_VOL); }
	float at(int what) const { return module ? turning == what ? value : module->surface_->editor.shown(ref(what)) : what == 2 ? 0.f : 1.f; }
	static bool lit(bool on, bool wait) { return wait ? LisiereDisplay::blink() : on; }
	void step() override {
		sh.m = module;
		if (module) {
			core::PaintSig g;
			g.addInt(track);
			g.addFloat(at(1)), g.addFloat(at(2)), g.addFloat(sh.level(track));
			g.addBool(sh.full(track)), g.addBool(sh.selected(track)), g.addBool(sh.off(track));
			g.addBool(lit(sh.muted(track), sh.waits(track, false))), g.addBool(lit(sh.solo(track), sh.waits(track, true)));
			cache.step(this, g.h);
		}
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const bool full = sh.full(track), off = sh.off(track);
		char b[8];
		std::snprintf(b, sizeof(b), "%d", track + 1);
		if (sh.selected(track))
			disc(vg, 14.f, 11.5f, 8.f, lTrack(track, 0.95f));
		text(vg, 14.f, 12.f, b, kFontScreen, sh.selected(track) ? rgb(kWell) : lTrack(track, full ? 1.f : 0.5f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		key(vg, kMX, kKeyY, kKeyW, kKeyH, lit(sh.muted(track), sh.waits(track, false)), rgb(kMute), "M", kFontSection, !full);
		key(vg, kSX, kKeyY, kKeyW, kKeyH, lit(sh.solo(track), sh.waits(track, true)), rgb(kSolo), "S", kFontSection, !full);
		trunk(vg, kVolX, kKnobY, kVolR, at(1) / lisiere::kVolMax, lTrack(track), 0.f, !full || off);
		trunk(vg, kPanX, kKnobY + 2.f, kPanR, 0.5f + 0.5f * at(2), lTrack(track), 0.5f, !full || off);
		text(vg, kVolX, 58.f, "VOL", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		text(vg, kPanX, 58.f, "PAN", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		meterV(vg, kMeterX, 5.f, 5.f, 56.f, sh.level(track), lTrack(track, off ? 0.4f : 1.f));
	}
	static bool near(Vec p, float x, float y, float r) { return (p.x - x) * (p.x - x) + (p.y - y) * (p.y - y) <= r * r; }
	int over(Vec p) const { return near(p, kVolX, kKnobY, kVolR + 3.f) ? 1 : near(p, kPanX, kKnobY + 2.f, kPanR + 4.f) ? 2 : 0; }
	void send(int what, float v) {
		value = what == 2 ? clamp(v, -1.f, 1.f) : clamp(v, 0.f, lisiere::kVolMax);
		module->surface_->editor.set(ref(what), value, gesture, track);
	}
	static int newGesture() {
		static int n = 0;
		n = (n + 1) % 100000;
		return 2 * core::kEditGestureBase + n;
	}
	void onButton(const ButtonEvent& e) override {
		if (!module || e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT) {
			if (e.button == GLFW_MOUSE_BUTTON_LEFT)
				OpaqueWidget::onButton(e);
			return;
		}
		core::EditorLink& link = module->surface_->editor;
		const int now = (e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT ? 4 : 0;
		pending = over(e.pos);
		if (!pending) {
			if (e.pos.y < 20.f && e.pos.x >= kMX && e.pos.x < kMX + kKeyW)
				link.act(pushlisiere::Surface::PA_MUTE, track | now);
			else if (e.pos.y < 20.f && e.pos.x >= kSX && e.pos.x < kSX + kKeyW)
				link.act(pushlisiere::Surface::PA_SOLO, track | now);
			else
				link.act(pushlisiere::Surface::PA_TRACK, track);
		}
		e.consume(this);
	}
	int pending = 0;
	void onDragStart(const DragStartEvent& e) override {
		if (!module || e.button != GLFW_MOUSE_BUTTON_LEFT || !pending)
			return;
		value = at(pending);
		turning = pending;
		gesture = newGesture();
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!turning || e.mouseDelta.y == 0.f)  // (corr3) the mouse still: nothing turned, no entry of Undo
			return;
		const float k = (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT ? 0.0012f : 0.008f;
		send(turning, value - k * (turning == 2 ? 2.f : 1.f) * e.mouseDelta.y / getAbsoluteZoom());
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (turning && module)
			module->surface_->editor.end(gesture);
		turning = 0;
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		if (!module || !pending)
			return;
		gesture = newGesture();
		send(pending, pending == 2 ? 0.f : 1.f);
		module->surface_->editor.end(gesture);
		turning = 0;  // (corr3) the drag this press began is over
	}
};

/// The master's meter: the mix.
struct LisiereMaster : widget::Widget {
	Lisiere* module = nullptr;
	facade::FbCache cache{1.f / 30.f};
	float level() const {
		float p = 0.f;
		LShown sh;
		sh.m = module;
		for (int t = 0; t < lisiere::kTracks; t++)
			p = std::max(p, sh.level(t));
		return p;
	}
	void step() override {
		core::PaintSig g;
		g.addFloat(level());
		cache.step(this, g.h);
		Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) { cernes::meterV(args.vg, 0.f, 0.f, box.size.x, box.size.y, level(), lResin()); }
};

const facade::Help kLisiereHelp = {
	"LISIERE: four tracks, each a whole sound of ATELIER (its links, its tables, its six effects), a sequence of 1-64 steps a track, 32 scenes (A1-D8, the page the rack shows). "
	"New, it is EMPTY: no sound, no notes; it waits for your sounds.",
	"Push Core hears it with no cable; MIX L / R, or the outputs of each track, for a mixer.",
	{
		"To fill it: in ATELIER, choose this LISIERE and its track beside SEND (+ATELIER, encoder 5), or its first empty one: the sound lands there, over "
		"the one it had (one Undo brings it back). With ALL: on the track selected here, or, +LISIERE encoder 8 SEND to EMPTY, on the first empty one from it. Or Browse: the sounds saved in ATELIER. "
		"GEN and MUTATE never fill an empty track.",
		"Lower row (no page up): 1-4 = the track selected; 5-8 = the mutes, on the bar (Shift: now; again while it blinks: cancelled). "
		"Solo or Mute held + 1-4 = that track's solo, its mute, on the bar too. Shift + 1-4 = RETURN: the sound goes back into ATELIER to be edited. "
		"Delete + 1-4, or Delete + Browse for the one selected = INIT: the track emptied, sound and notes, one Undo. Duplicate + a track + another = copied.",
		"PLAY, the first page of Device > MACHINE: the four tracks at once. 1 Filter (left low-pass, right high-pass), 2 Space, 3 Drive, "
		"4 Density (left: the weak steps go; right: the last note again on the empty ones), 5 Length of the notes, 6 Bright, 7 Tail (the releases), 8 Octave. "
		"All at rest at first; Delete + an encoder = back at rest. The sounds of the scenes do not move. Page 2 MIX: the volumes and pans.",
		"The scene buttons: a scene = the four sounds, the four sequences, the mutes, the volumes and pans, the rates. A short tap launches it on the bar "
		"(Shift or clock stopped: now; again: cancelled). An empty one goes on with the same sounds and no notes. Delete + scene = emptied; "
		"Duplicate + scene = the one that plays copied there. A scene held + another = the chain (again: off); held + encoders 1-2 = its next scene, its bars.",
		"Note = the keyboard (Left / Right: the track). Note again = the FOUR TRACKS: two rows of pads each, in its colour, track 1 on top, the upper row an octave higher; again = back. "
		"SEQ 2/2 ARP: the arpeggiator of the track, HOLD (encoder 6), its Chord (encoder 8). Shift + Delete = ALL OFF. Shift + Accent held = FILL.",
		"Clip = the steps on rows 8-5: a tap = the last key played there; a step held + keys = its notes; + the encoders = NOTE VEL GATE PROB COND SLIDE, "
		"with a page up = its locks; + a step further = TIE. Record = the keys into the steps. Double = twice as long.",
		"Encoders with no page up, for the track selected: Volume, Cutoff, Reso, Decay, Release, Snd M1, FX MIX, Pan (LIVE changes them). Device: ATELIER's settings. "
		"In / Out = the oscillator (OSC, UNI), the VLFO pair, the effect slot of the page; elsewhere the track before / after.",
		"New = MUTATE, Shift + New = GEN, Delete + New = the track as it was last sent, browsed or drawn. What New touches is chosen on SEQ, encoder 4: "
		"NOTES (as it comes), SOUND or ALL. Undo: 16 levels, sounds, notes, PLAY, ARP and chain; Shift + Undo = Redo.",
		"The jacks: V/OCT and GATE play a track (four voices, through its chord and arpeggiator). MOD IN 1-4 move the setting chosen of any track, or of PLAY (right click, or MOD:CV IN); "
		"CV OUT 1-2: the envelope, pitch, gate, velocity of a track, the LFO or a setting. ECO (+LISIERE, encoder 1): 4 voices and 3 effects a track, filters in mono.",
		"CHANT, CHORDS beside it, or a machine it follows (LINKS) play it too: the track shown, or the one chosen on SEQ, Notes in. The panel says whose notes, under the name of the track; "
		"a click there = which track plays them.",
		"The panel: a click on a track = selected; on a step = written with the last key played, or erased; " RACK_MOD_CTRL_NAME " + drag a step = copied where it is let go, on another track too. A scene: click = on the bar, Shift = now, right click = its menu.",
		facade::kLiveHelp,
		facade::kEditorHelp,
	},
	true,
};

// --- the panel's editor (charter § 10) -----------------------------------------------------------
const facade::EditorButton kLisiereButtons[] = {
	{"GEN", "New notes, a new sound or both (SEQ > Target) for the track selected (Shift + New)", pushlisiere::PA_GEN, facade::EB_BUTTON, -1, 0, false},
	{"MUTATE", "The same, moved by SEQ > Amount (New)", pushlisiere::PA_MUTATE, facade::EB_BUTTON, -1, 0, false},
	{"BACK", "The track as it was last sent, browsed or drawn (Delete + New)", pushlisiere::PA_BACK, facade::EB_BUTTON, -1, 0, false},
	{"RETURN", "The sound back into ATELIER (Shift + its button)", pushlisiere::PA_RETURN, facade::EB_BUTTON, -1, 0, false},
	{"BROWSE", "The sounds saved in ATELIER, for the track selected", pushlisiere::PA_COUNT, facade::EB_MENU, -1, 0, false},
	{"INIT", "The track emptied, its sound and its notes: one Undo (Delete + Browse)", pushlisiere::PA_INIT, facade::EB_BUTTON, -1, 0, false},
	{"UNDO", "Undo (16 levels)", 0, facade::EB_UNDO, -1, 0, false},
	{"REDO", "Redo (Shift + Undo)", 0, facade::EB_REDO, -1, 0, false},
};
/// The effect of the slot shown, on each track; the choices the pages follow.
struct LChoices {
	int osc = 0, lfo = 0, slot = 0, fx[lisiere::kTracks] = {};
	explicit LChoices(Lisiere* m) {
		if (!m)
			return;
		osc = clamp(m->surface_->osc, 0, 2);
		lfo = clamp(m->surface_->lfoPair, 0, 3);
		slot = clamp(m->surface_->fxSlot, 0, onde::kFxSlots - 1);
		for (int t = 0; t < lisiere::kTracks; t++) {
			const int w = static_cast<int>(std::lround(m->surface_->editor.shown(t * pushlisiere::kRefs + pushlisiere::R_FXFAM)));
			fx[t] = core::insertWalk().order[w < 0 || w >= core::IFX_COUNT ? 0 : w];
		}
	}
	uint32_t key() const {
		uint32_t h = static_cast<uint32_t>(1 + osc + 3 * lfo + 12 * slot);
		for (int f : fx)
			h = h * 131u + static_cast<uint32_t>(f);
		return h;
	}
};
inline facade::EditorConfig lisiereEditor(Lisiere* module) {
	facade::EditorConfig c;
	c.elementWord = "Track";
	pushlisiere::Surface* s = module ? module->surface_.get() : nullptr;
	c.link = s ? &s->editor : nullptr;
#ifdef PUSHRACK_APP
	if (s)
		c.more = [s, module](appcore::MoreList& l) {
			s->appMore(l);
			facade::outputLevel(l, module->getParamQuantity(Lisiere::LEVEL_PARAM));
		};
#endif
	c.mod = s ? &s->mod : nullptr;
	c.mods = &pushlisiere::modTable();
	c.withLive(s ? &s->liveSet : nullptr, module);
	for (int t = 0; t < lisiere::kTracks; t++)
		c.element[t] = lTrack(t);
	c.bg = cernes::rgb(cernes::kWell);
	c.plate = cernes::rgb(cernes::kKey);
	c.ink = cernes::ink();
	c.dim = cernes::dim();
	c.off = cernes::rgb(0x20281C);
	c.tabDim = cernes::rgb(0x5A4C28);
	c.liveInk = cernes::rgb(0xD8C890);
	c.metrics.cellW = std::floor(((kLEdW - 10.f) / kLEdZoom - 14.f) / core::kEditCols);
	c.metrics.gapX = 16.f;
	c.build = [module](core::EditorTable& t) {
		const LChoices k(module);
		pushlisiere::Surface::editorBuild(t, k.osc, k.lfo, k.slot, k.fx);
#ifdef PUSHRACK_APP  // its three oscillators and its eight VLFO, one and two at a time on the panel: all of them for the page of the window
		auto o = std::make_unique<core::EditorTable>();
		for (int n = 0; n < 4; n++) {
			pushlisiere::Surface::editorBuild(*o, std::min(n, 2), n, k.slot, k.fx);
			t.also(*o);
		}
#endif
	};
	c.key = [module]() { return LChoices(module).key(); };
	c.familyList = [](const core::EditCell& cell) { return onde::menuList(cell.positions()); };  // (familles) the MATRIX
	c.format = [module](const core::EditCell& cell, float v, char* out, size_t size) {
		if (module)
			module->surface_->editorText(cell.t.ref, v, out, size);
		else
			std::snprintf(out, size, "--");
	};
	c.buttons = kLisiereButtons;
	c.buttonCount = static_cast<int>(sizeof(kLisiereButtons) / sizeof(kLisiereButtons[0]));
	c.buttonMenu = [module](int, ui::Menu* menu) {
		if (!module)
			return;
		menu->addChild(createMenuLabel(string::f("The sounds saved in ATELIER, for track %d", module->surface_->track + 1)));
		for (int i = 0; i < module->userBank_.count(); i++)
			menu->addChild(createMenuItem(module->userBank_.name(i), "", [module, i]() { module->userBank_.askLoad(i); }));
		if (module->userBank_.count() == 0)
			menu->addChild(createMenuLabel("none yet: User in ATELIER saves one"));
	};
	return c;
}

/// Over the editor's pages of a sound when the track has none: what to do, not knobs of nothing.
struct LisiereNoSound : widget::OpaqueWidget {
	Lisiere* module = nullptr;
	facade::EditorWidget* editor = nullptr;
	int track() const { return clamp(editor->element, 0, lisiere::kTracks - 1); }
	bool wanted() const {
		LShown sh;
		sh.m = module;
		const int t = editor->tab;
		return module && !sh.full(track()) && (t == core::TAB_SOURCE || t == core::TAB_FILTRE || t == core::TAB_AMPLI || t == core::TAB_FX);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1)
			return;
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const int t = track();
		rrect(vg, 0.f, 0.f, box.size.x, box.size.y, 6.f, rgb(kWell));
		const float cx = box.size.x / 2.f, cy = box.size.y * 0.38f;
		for (int k = 0; k < 24; k++) {
			const float a0 = static_cast<float>(k) * 0.2618f;
			nvgBeginPath(vg);
			nvgArc(vg, cx, cy, 34.f, a0, a0 + 0.15f, NVG_CW);
			nvgStrokeColor(vg, lTrack(t, 0.6f));
			nvgStrokeWidth(vg, 1.4f);
			nvgStroke(vg);
		}
		leaf(vg, cx - 16.f, cy + 14.f, 43.f, -0.72f, lTrack(t, 0.55f));
		char b[40];
		std::snprintf(b, sizeof(b), "Track %d is empty", t + 1);
		text(vg, cx, cy + 58.f, b, kFontBig, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		text(vg, cx, cy + 80.f, "In ATELIER, SEND puts its sound here.", kFontScreen, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.f, true);
		text(vg, cx, cy + 97.f, "Or BROWSE above: the sounds saved in ATELIER.", kFontScreen, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.f, true);
	}
};

#ifdef PUSHRACK_APP
struct LisiereWidget : ModuleWidget, appcore::Does {
	/// (app) What its page (res/pages/lisiere.js) draws that is no setting: "bank", the sounds saved in ATELIER; "fx", how many
	/// effects each track has; "sc", for each scene 0 (empty) or the names of its four sounds ("": none), how many times it
	/// plays before the next one, and 1 if that one is drawn at random.
	std::string pageState(Lisiere* m) {
		const lisiere::Lisiere& q = *m->m_;
		std::string o = "{\"bank\":[";
		for (int i = 0, n = m->userBank_.count(); i < n; i++)
			o += (i ? "," : "") + appcore::quoted(m->userBank_.name(i));
		o += "],\"fx\":[";
		for (int t = 0; t < lisiere::kTracks; t++) {
			int n = 0;
			for (int k = 0; k < onde::kFxSlots; k++)
				n += q.slot(t).s.fx.slot[k].fx != core::IFX_NONE ? 1 : 0;
			o += string::f(t ? ",%d" : "%d", n);
		}
		o += "],\"sc\":[";
		for (int i = 0; i < lisiere::kScenes; i++) {
			o += i ? "," : "";
			if (!q.sceneUsed(i)) {
				o += "0";
				continue;
			}
			o += "[";
			for (int t = 0; t < lisiere::kTracks; t++) {
				char b[17];
				std::memcpy(b, q.scenes[i].s[t].name, sizeof(b));
				b[16] = 0;
				o += appcore::quoted(q.scenes[i].s[t].full ? b : "") + ",";
			}
			o += string::f("%d,%d]", q.play.chain.times(i), int(q.play.chain.isAny(i)));
		}
		return o + "]}";
	}
	/// "load", "return", "back", "init": on the track `n` & 3, the sound `n` >> 2 of the bank. "make": GEN there, which gives an
	/// empty track a sound and its notes. "after": Surface::afterArg.
	bool appDo(const char* verb, const char*, int n, std::string& said) override {
		using U = pushlisiere::Surface;
		Lisiere* m = dynamic_cast<Lisiere*>(module);
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		if (!m)
			return false;
		if (is("state"))
			return said = pageState(m), true;
		core::EditorLink& link = m->surface_->editor;
		if (is("after"))
			return link.act(U::PA_AFTER, n);
		if (is("make")) {
			link.act(U::PA_TRACK, n & 3);
			return link.act(pushlisiere::PA_GEN, 0);
		}
		const int does = is("return") ? int(pushlisiere::PA_RETURN) : is("back") ? int(pushlisiere::PA_BACK) : is("init") ? int(pushlisiere::PA_INIT) : is("load") ? 0 : -1;
		if (does < 0)
			return false;
		link.act(U::PA_TRACK, n & 3);
		if (does)
			return link.act(does, 0);
		if (n >> 2 >= m->userBank_.count())
			return false;
		m->userBank_.askLoad(n >> 2, n & 3);
		return true;
	}
#else
struct LisiereWidget : ModuleWidget {
#endif
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(lisiereId());
		return c;
	}
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
	}
	bool roomMade = false;
	facade::EditorWidget* editor = nullptr;
	LisiereNoSound* noSound = nullptr;
	int trackSeen = -1, elementSeen = -1;
	LisiereWidget(Lisiere* module) {
		setModule(module);
		box.size = Vec(kLisiereW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) { paintLisierePanel(vg); });
		LisiereDisplay* d = new LisiereDisplay;
		d->module = module;
		d->box.pos = Vec(kLwX, kLwY);
		d->box.size = Vec(kLwW, kLwH);
		addChild(d);
		facade::addPatternScenes(this, module ? &module->surface_->editor : nullptr, Vec(kLwX, kLwY + kLSceneY - 2.f), Vec(kLwW, kLSceneH + 4.f), 8.f, (kLwW - 16.f) / push::kSceneButtons);
		facade::addPatternButton(this, Vec(kLwX + kLwW - facade::kPatternButtonW, kLwY - 20.f), cernes::ink(), lResin());
		look::addTag(this, module, Vec(kLisiereW - cernes::kMargin - 240.f, 10.f), 240.f);
		editor = look::addEditor(this, lisiereEditor(module), Vec(kLEdX + 5.f, kLEdY + 5.f), Vec(kLEdW - 10.f, kLEdH - 10.f), kLEdZoom);
		noSound = new LisiereNoSound;
		noSound->module = module;
		noSound->editor = editor;
		noSound->box.pos = Vec(kLEdX + 3.f, kLEdY + 40.f);
		noSound->box.size = Vec(kLEdW - 6.f, kLEdH - 43.f);
		noSound->visible = noSound->wanted();
		addChild(noSound);
		const float a = kLStrip * 0.27f, b = kLStrip * 0.73f;
		for (int t = 0; t < lisiere::kTracks; t++) {
			LisiereStrip* s = new LisiereStrip;
			s->module = module;
			s->track = t;
			s->box.pos = Vec(lStrip(t), kLsY);
			s->box.size = Vec(kLStrip, 64.f);
			addChild(s);
			look::addJack(this, Vec(lStrip(t) + a, kLsY + kLJack1), Lisiere::VOCT_INPUT + t, false);
			look::addJack(this, Vec(lStrip(t) + b, kLsY + kLJack1), Lisiere::GATE_INPUT + t, false);
			look::addJack(this, Vec(lStrip(t) + a, kLsY + kLJack2), Lisiere::TRACK_OUTPUT + 2 * t, true, lTrack(t));
			look::addJack(this, Vec(lStrip(t) + b, kLsY + kLJack2), Lisiere::TRACK_OUTPUT + 2 * t + 1, true, lTrack(t));
		}
		look::addKnob(this, Vec(lStrip(4) + 38.f, kLsY + 48.f), Lisiere::LEVEL_PARAM, cernes::kKnobBig, lResin());
		LisiereMaster* mm = new LisiereMaster;
		mm->module = module;
		mm->box.pos = Vec(lStrip(4) + 74.f, kLsY + 8.f);
		mm->box.size = Vec(5.f, 84.f);
		addChild(mm);
		look::addJack(this, Vec(lStrip(4) + a, kLsY + kLJack2), Lisiere::OUT_L_OUTPUT, true);
		look::addJack(this, Vec(lStrip(4) + b, kLsY + kLJack2), Lisiere::OUT_R_OUTPUT, true);
		core::ModIn* mod = module ? &module->surface_->mod : nullptr;
		const core::ModTable* table = &pushlisiere::modTable();
		for (int i = 0; i < core::kModIns + core::kCvOuts; i++) {
			const bool out = i >= core::kModIns;
			const int col = out ? 2 : i % 2, line = out ? i - core::kModIns : i / 2;
			const Vec c(lBay(col), kLsY + 71.f * static_cast<float>(line) + 24.f);
			facade::ModJack<look::Jack>* j = out ? createOutputCentered<facade::ModJack<look::Jack>>(c, module, Lisiere::CVOUT_OUTPUT + line)
			                                     : createInputCentered<facade::ModJack<look::Jack>>(c, module, Lisiere::MOD_INPUT + i);
			j->mod = mod;
			j->table = table;
			j->slot = i;
			if (out)
				addOutput(j);
			else
				addInput(j);
			look::addModLabel(this, mod, table, i, Vec(c.x, c.y + 18.f), kLBayW / 3.f - 1.f);
			if (!out)
				look::addKnob(this, Vec(c.x, c.y + 33.f), Lisiere::MODAMT_PARAM + i, 7.f, lResin(), true);
		}
	}
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		if (Lisiere* m = dynamic_cast<Lisiere*>(module)) {
			// One track chosen: on the Push, in the well, in the editor.
			const int t = m->surface_->track;
			if (t != trackSeen) {
				editor->element = t;
				m->surface_->editor.panelElement.store(t);
			}
			else if (editor->element != elementSeen)
				m->surface_->editor.act(pushlisiere::Surface::PA_TRACK, editor->element);
			trackSeen = t;
			elementSeen = editor->element;
			noSound->visible = noSound->wanted();
			m->serviceUser();
		}
		ModuleWidget::step();
	}
	void appendContextMenu(ui::Menu* menu) override {
		Lisiere* mod = dynamic_cast<Lisiere*>(module);
		if (!mod)
			return;
		facade::appendMenu(menu, mod, kLisiereHelp);
		facade::addLiveMenu(menu, &mod->surface_->liveSet, &pushlisiere::modTable(), mod);
		menu->addChild(createSubmenuItem("Notes of another machine play", "", [mod](ui::Menu* sub) { receiveMenu(mod, sub); }));
		core::EditorLink* link = &mod->surface_->editor;
		menu->addChild(createBoolMenuItem("Editor: follow the Push", "", [link]() { return link->follow.load(); },
		                                  [link](bool on) { link->follow.store(on); }));
	}
};

}  // namespace
