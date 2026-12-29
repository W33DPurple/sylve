#pragma once
// (lot 9) The two screens of ECORCE's panel that are played with the mouse, included
// by EcorceFacade.hpp:
//   EcorceGraph   the spectrum of what comes in and of the master (each at its own
//                 loudness: the tone alone is compared), the reference's when there is
//                 one, under the curve the engines play now (machines/ecorce/
//                 Response.hpp). Its handles: the four bands of the EQ, the two cuts,
//                 the dynamic EQ, (lot 10) P1-P6 the precise bands: any frequency, a tenth of a
//                 dB, the wheel = Q, Alt held = the band alone. Beside: the reduction of the last seconds under the
//                 level, how the two sides go together, over everything and in the lows;
//   EcorceRef     the reference: its wave (a click goes there), HEAR, MATCH, how much.
// The sound is looked at 24 times a second, and only while the panel is on the screen
// (ScopeFeed::watch).
#include "../machines/ecorce/Response.hpp"
#include "../core/Wheel.hpp"

#include <osdialog.h>

namespace {

/// Nothing is worked out for a picture nobody sees: another machine is on the screen.
inline bool ecorceOffScreen(const widget::Widget* w) {
	for (; w; w = w->parent)
		if (!w->visible)
			return true;
	return false;
}

/// A setting of ECORCE set with the mouse outside the editor: the same road as its cells
/// (one gesture = one Undo), and the window knows which (LEARN, the arrangement).
struct EcorceHand {
	Ecorce* m = nullptr;
	int gesture = 0;
	struct Held { int ref = -1; float v = 0.f; double until = 0.0; } held[8];  // what was asked, until the machine says it back (a new band: five at once)
	static int next() {
		static int g = 0x5000;  // beside the editor's, which counts from 0
		return g = 0x5000 | ((g + 1) & 0x0FFF);
	}
	core::EditorLink* link() const { return m ? &m->surface_->editor : nullptr; }
	void begin() { gesture = next(); }
	float value(int ref) const {
		for (const Held& h : held)
			if (h.ref == ref && system::getTime() < h.until)
				return h.v;
		return m ? m->surface_->editor.shown(ref) : ecorce::param(ref).def;
	}
	void set(int ref, float v, bool now = true) {
		const float was = value(ref);
		if (!m || v == was)
			return;
#ifdef PUSHRACK_APP
		const core::ModTable& t = pushecorce::modTable();
		for (int k = 0; now && k < t.count; k++)
			if (t.t[k].ref == ref) {
				facade::AppLinks& a = facade::AppLinks::get();
				a.turned = t.t[k].autoId;
				a.turns++;
				if (a.touch)
					a.touch(m->id, t.t[k].autoId, was);
				break;
			}
#else
		(void) now;
#endif
		link()->set(ref, v, core::kEditGestureBase + (gesture & 0xFFFF));
		Held* to = &held[0];
		for (Held& h : held)
			if (h.ref == ref || (to->ref != ref && h.until < to->until))
				to = &h;
		to->ref = ref;
		to->v = v;
		to->until = system::getTime() + 0.25;
	}
	void end() {
		if (m)
			link()->end(core::kEditGestureBase + (gesture & 0xFFFF));
	}
};

#ifdef PUSHRACK_APP
struct EcorceGraph : widget::OpaqueWidget, appcore::Spots {
	appcore::Tip hoverTip;
#else
struct EcorceGraph : widget::OpaqueWidget {
#endif
	enum Handle { H_LO, H_B1, H_B2, H_B3, H_B4, H_HI, H_DYN, H_P1, H_COUNT = H_P1 + ecorce::kPeqBands };
	static constexpr float kSpan = 15.f;                    // dB, over and under the line
	static constexpr float kSpecTop = 0.f, kSpecDb = 48.f;  // the spectra: dB under the whole of each
	static constexpr int kPts = 168;
	Ecorce* m = nullptr;
	EcorceHand hand;
	facade::FbCache cache{1.f / 30.f};
	ecorce::Spectrum spec[2];  // what comes in, the master
	float whole[2] = {-20.f, -20.f};
	double lookAt = 0.0, warn = 0.0, warnAt = 0.0;
	int turn = 0;
	bool seen = false, heard = false;
	int hover = -1, drag = -1;
	Vec at, off;
	// the curve, worked out again when what the engines play moved
	ecorce::EngineParams of;
	float ofDyn = -1.f, ofSr = 0.f;
	float curve[2][kPts] = {};  // (lot 10) the middle, the sides
	float ofMove[ecorce::kPeqBands] = {};
	bool split = false;         // they are not the same
	Vec mouse;
	bool alone = false;         // Alt held on a band: heard alone until the button is up
	double wheelEnd = 0.0;      // a burst of the wheel = one Undo
	int wheelOn = -1;

	static float xOf(double hz) { return G::kPlotX + G::kPlotW * static_cast<float>(std::log(hz / 20.0) / std::log(1000.0)); }
	static double hzOf(float x) { return 20.0 * std::pow(1000.0, static_cast<double>((x - G::kPlotX) / G::kPlotW)); }
	static float yOf(float db) { return G::kPlotY + G::kPlotH * (0.5f - db / (2.f * kSpan)); }
	static float dbOf(float y) { return 2.f * kSpan * (0.5f - (y - G::kPlotY) / G::kPlotH); }
	int step(int ref) const { return static_cast<int>(std::lround(hand.value(ref))); }
	static int nearest(const float* hz, int n, double to) {
		int best = 0;
		for (int i = 1; i < n; i++)
			if (std::fabs(std::log(hz[i] / to)) < std::fabs(std::log(hz[best] / to)))
				best = i;
		return best;
	}
	// --- (lot 10) the precise bands
	static bool precise(int h) { return h >= H_P1; }
	static int at_(int h, int field) { return ecorce::peqParam(h - H_P1, field); }
	int kind(int h) const { return step(at_(h, ecorce::PQ_TYPE)); }
	bool shown(int h) const { return !precise(h) || kind(h) != ecorce::PQT_OFF; }
	/// The first one that is off, -1 = the six are there.
	int freeBand() const {
		for (int h = H_P1; h < H_COUNT; h++)
			if (!shown(h))
				return h;
		return -1;
	}
	Vec place(int h) const {
		using namespace ecorce;
		const float foot = G::kPlotY + G::kPlotH - 10.f;
		if (precise(h))
			return Vec(math::clamp(xOf(hzOfKnob(hand.value(at_(h, PQ_FREQ)))), G::kPlotX + 6.f, G::kPlotX + G::kPlotW - 6.f), yOf(kind(h) == PQT_NOTCH ? 0.f : hand.value(at_(h, PQ_GAIN))));
		if (h == H_LO) {
			const int s = clampStep(step(P_CUT_LO), cf9067::kSteps);
			return Vec(s == 0 ? G::kPlotX + 9.f : std::max(G::kPlotX + 9.f, xOf(cf9067::kLoHz[s - 1])), foot);
		}
		if (h == H_HI) {
			const int s = clampStep(step(P_CUT_HI), cf9067::kSteps);
			return Vec(s >= cf9067::kSteps ? G::kPlotX + G::kPlotW - 9.f : xOf(cf9067::kHiHz[s]), foot);
		}
		if (h == H_DYN)  // a little under the line, off the bands
			return Vec(xOf(kDeqHz[clampStep(step(P_DEQ_FREQ), 4)]), yOf(-hand.value(P_DEQ_DEPTH)) + 15.f);
		const int b = h - H_B1;
		return Vec(std::min(xOf(api550::kFrequency[b][clampStep(step(P_EQ_F1 + 2 * b), api550::kFreqSteps - 1)]), G::kPlotX + G::kPlotW - 6.f),
		           yOf(api550::kGainDb[clampStep(step(P_EQ_G1 + 2 * b), api550::kGainSteps - 1)]));
	}
	int under(Vec p) const {
		int best = -1;
		float away = 13.f;
		for (int h = 0; h < H_COUNT; h++) {
			const float d = place(h).minus(p).norm();
			if (shown(h) && d < away)
				away = d, best = h;
		}
		return best;
	}
	/// What handle `h` says: "EQ 1  50 Hz  +2 dB".
	std::string says(int h) const {
		using namespace ecorce;
		char f[24], g[24];
		if (precise(h)) {
			char q[24];
			static const char* const kKinds[5] = {"off", "bell", "low shelf", "high shelf", "notch"};
			static const char* const kWhere[3] = {"", "  mid", "  sides"};
			const int k = clampStep(kind(h), 4);
			if (k == PQT_OFF)
				return string::f("P%d  off", h - H_P1 + 1);
			valueText(at_(h, PQ_FREQ), hand.value(at_(h, PQ_FREQ)), f, sizeof(f));
			valueText(at_(h, PQ_Q), hand.value(at_(h, PQ_Q)), q, sizeof(q));
			std::string s = string::f("P%d %s  %s", h - H_P1 + 1, kKinds[k], f);
			if (k != PQT_NOTCH)
				s += string::f("  %+.1f dB", static_cast<double>(hand.value(at_(h, PQ_GAIN))));
			s += string::f("  Q %s%s", q, kWhere[clampStep(step(at_(h, PQ_PART)), 2)]);
			const float d = hand.value(at_(h, PQ_DYN));
			if (d != 0.f && k != PQT_NOTCH)
				s += string::f("  dyn %+.1f dB over %.0f", static_cast<double>(d), static_cast<double>(hand.value(at_(h, PQ_THR))));
			return s;
		}
		if (h == H_LO || h == H_HI) {
			valueText(h == H_LO ? P_CUT_LO : P_CUT_HI, hand.value(h == H_LO ? P_CUT_LO : P_CUT_HI), f, sizeof(f));
			return std::string(h == H_LO ? "Low cut  " : "High cut  ") + f;
		}
		if (h == H_DYN) {
			valueText(P_DEQ_FREQ, hand.value(P_DEQ_FREQ), f, sizeof(f));
			const float d = hand.value(P_DEQ_DEPTH);
			return d <= 0.f ? string::f("Dynamic EQ  %s  off", f) : string::f("Dynamic EQ  %s  -%.1f dB at most", f, static_cast<double>(d));
		}
		const int b = h - H_B1;
		valueText(P_EQ_F1 + 2 * b, hand.value(P_EQ_F1 + 2 * b), f, sizeof(f));
		valueText(P_EQ_G1 + 2 * b, hand.value(P_EQ_G1 + 2 * b), g, sizeof(g));
		return string::f("EQ %d  %s  %s", b + 1, f, g);
	}
	static const char* way(int h) {
		return precise(h) ? "drag = the frequency and the gain; the wheel = Q; Alt + drag = this band alone; double-click = 0 dB; right click = the rest"
		     : h == H_LO || h == H_HI ? "drag sideways; double-click = off"
		     : h == H_DYN ? "drag down = how far it may dip when this band shouts (its threshold: EQ 2/8); double-click = off"
		                  : "drag sideways = the frequency, up and down = the gain; double-click = 0 dB; right click = the rest";
	}

	// --- what it looks at
	void step() override {
		ecorce::ScopeFeed* f = m ? &m->surface_->scope : nullptr;
		const bool on = !ecorceOffScreen(this);
#ifdef PUSHRACK_APP
		const bool watch = on || pageAsks();
#else
		const bool watch = on;
#endif
		if (f && f->watch.load(std::memory_order_relaxed) != watch)
			f->watch.store(watch, std::memory_order_relaxed);
		if (wheelOn >= 0 && (!on || system::getTime() > wheelEnd)) {
			hand.end();
			wheelOn = -1;
		}
		if (!on) {
			seen = false;
			return;
		}
		const double t = system::getTime();
		if (!seen) {
			seen = true;
			lookAt = t + 0.2;  // the ring fills first
			warn = 0.0;
			spec[0].clear();
			spec[1].clear();
		}
		core::PaintSig g;
		if (f) {
			const pushecorce::Surface::Shown& s = m->surface_->front();
			if (t >= lookAt) {
				lookAt = t + 1.0 / 24.0;
				look(*f, s.sampleRate, t);
			}
			bend(s.engine, s.dynCut, s.sampleRate, s.peqMove);
			g.addInt(s.listen);
			g.addInt(static_cast<int>(f->histW.load(std::memory_order_relaxed)));
			g.addInt(s.engine.eqMs);
			for (int h = 0; h < H_COUNT; h++) {
				const Vec p = place(h);
				g.addFloat(p.x), g.addFloat(p.y);
				if (precise(h))
					for (int k : {ecorce::PQ_TYPE, ecorce::PQ_Q, ecorce::PQ_PART, ecorce::PQ_DYN, ecorce::PQ_THR})
						g.addFloat(hand.value(at_(h, k)));
			}
			g.addBool(hand.value(ecorce::P_EQ_IN) > 0.5f), g.addBool(hand.value(ecorce::P_CUT_IN) > 0.5f);
			g.addBool(warn > 0.5);
			if (const ecorce::RefSound* r = m->surface_->ref.shown())
				g.addText(r->path.c_str());
		}
		else if (ofDyn < 0.f) {  // the module browser: CLUB
			ecorce::Settings s;
			ecorce::presetInto(0, s);
			ecorce::EngineParams p;
			ecorce::engineParams(s, 0.f, p);
			bend(p, 0.f, 48000.f);
		}
		g.addBytes(curve, sizeof(curve));
		g.addInt(hover), g.addInt(drag);
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
#ifdef PUSHRACK_APP
	// --- its page (res/pages/ecorce.js) draws the same, whether the panel is on the screen or not
	double paged = 0.0;  // it asked, until then
	bool pageAsks() const { return system::getTime() < paged; }
	/// All that moves, in tenths (-9999: nothing to say). "a": the peaks IN, L, R, what GLUE and LIMIT take; "l": momentary,
	/// short term, integrated, true peak, range, PLR, PSR; "h": the last seconds, a point = glue, limit, peak; "s": the stereo,
	/// the lows (hundredths); "b", "f": the spectra before and after, under the whole of each; "c": the curve, middle and sides.
	std::string pageCurves() {
		ecorce::ScopeFeed& f = m->surface_->scope;
		const pushecorce::Surface::Shown& s = m->surface_->front();
		const double t = system::getTime();
		if (!pageAsks() && !seen) {
			lookAt = t + 0.2;  // the ring fills first
			warn = 0.0;
			spec[0].clear();
			spec[1].clear();
		}
		paged = t + 1.0;
		f.watch.store(true, std::memory_order_relaxed);
		if (t >= lookAt) {
			lookAt = t + 1.0 / 24.0;
			look(f, s.sampleRate, t);
		}
		bend(s.engine, s.dynCut, s.sampleRate, s.peqMove);
		const auto ten = [](float v) { return static_cast<int>(std::lround(10.f * math::clamp(v, -99.f, 99.f))); };
		const auto peak = [&](float volts) { return ten(ecorce::TruePeak::dbtp(volts)); };
		const auto loud = [&](float v) { return v <= ecorce::kNoLoudness + 1.f ? -9999 : ten(v); };
		std::string o = string::f("{\"a\":[%d,%d,%d,%d,%d],\"l\":[%d,%d,%d,%d,%d,%d,%d],\"h\":[", peak(s.in), peak(s.out[0]), peak(s.out[1]), ten(s.glueGr), ten(s.limGr + s.ceilGr), loud(s.mom),
		                          loud(s.shortTerm), loud(s.integrated), loud(s.tpMost), ten(s.range), ten(s.plr), ten(s.psr));
		uint32_t first = 0;
		const int n = f.points(first);
		for (int i = 0; i < n; i++) {
			const ecorce::ScopeFeed::Point& p = f.hist[(first + static_cast<uint32_t>(i)) % ecorce::ScopeFeed::kHist];
			o += string::f(i ? ",%d,%d,%d" : "%d,%d,%d", ten(p.glue), ten(p.limit), peak(p.peak));
		}
		bool wide = false, low = false;
		const float all = heard ? spec[1].stereo(wide) : 0.f, lows = heard ? spec[1].stereoLow(low) : 0.f;
		o += string::f("],\"s\":[%d,%d],\"b\":[", wide ? static_cast<int>(std::lround(100.f * all)) : -9999, low ? static_cast<int>(std::lround(100.f * lows)) : -9999);
		for (int k = 0; k < 2; k++) {
			for (int i = 0; heard && i < ecorce::kSpecBands; i++)
				o += string::f(i ? ",%d" : "%d", ten(spec[k].db(i) - whole[k]));
			o += k ? "],\"c\":[[" : "],\"f\":[";
		}
		for (int part = 0; part < (split ? 2 : 1); part++) {
			o += part ? "],[" : "";
			for (int i = 0; i < kPts; i++)
				o += string::f(i ? ",%d" : "%d", ten(curve[part][i]));
		}
		return o + string::f("]],\"pos\":%d}", static_cast<int>(1000.f * m->surface_->ref.posShown.load(std::memory_order_relaxed)));
	}
#endif
	void look(const ecorce::ScopeFeed& f, float sr, double t) {
		turn ^= 1;
		const std::vector<float>& ring = turn ? f.out : f.in;
		const uint32_t from = f.w.load(std::memory_order_acquire) - ecorce::Spectrum::kFft;
		spec[turn].look([&](int i, float& l, float& r) {
			const uint32_t k = 2 * ((from + static_cast<uint32_t>(i)) & (ecorce::ScopeFeed::kRing - 1));
			l = ring[k] / ecorce::kFullScaleVolts, r = ring[k + 1] / ecorce::kFullScaleVolts;
		}, sr, 0.5, 0.2);
		const float db = static_cast<float>(10.0 * std::log10(0.5 * spec[turn].both + 1e-12));
		whole[turn] = std::fabs(db - whole[turn]) > 12.f ? db : whole[turn] + 0.1f * (db - whole[turn]);
		if (turn) {
			heard = spec[1].both > 1e-7;
			bool low = false;
			const float c = spec[1].stereoLow(low);
			const double dt = std::max(0.0, std::min(0.2, t - warnAt));
			warnAt = t;
			warn = std::max(0.0, std::min(1.2, warn + (low && c < -0.1f ? dt : -dt)));
		}
	}
	void bend(const ecorce::EngineParams& p, float dyn, float sr, const float* moved = nullptr) {
		bool same = true;  // (lot 10) a dynamic band moves the curve as it works
		for (int k = 0; k < ecorce::kPeqBands; k++) {
			const float v = moved ? std::round(20.f * moved[k]) / 20.f : 0.f;
			same = same && v == ofMove[k];
			ofMove[k] = v;
		}
		if (same && dyn == ofDyn && sr == ofSr && !std::memcmp(&p, &of, sizeof(p)))
			return;
		std::memcpy(static_cast<void*>(&of), &p, sizeof(p));
		ofDyn = dyn, ofSr = sr;
		ecorce::Response r;
		r.set(p, dyn, sr, ofMove);
		split = p.eqMs != ecorce::EQ_STEREO;
		for (int part : r.peqPart)
			split = split || part == ecorce::EQ_MID || part == ecorce::EQ_SIDE;
		for (int i = 0; i < kPts; i++) {
			const double hz = hzOf(G::kPlotX + G::kPlotW * i / (kPts - 1));
			curve[0][i] = static_cast<float>(r.db(hz, p.eqMs != ecorce::EQ_SIDE, false));
			curve[1][i] = split ? static_cast<float>(r.db(hz, p.eqMs != ecorce::EQ_MID, true)) : curve[0][i];
		}
	}

	// --- the picture
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	template <class Y>
	static void trace(NVGcontext* vg, int n, Y y, NVGcolor c, float w, bool filled = false) {
		nvgBeginPath(vg);
		for (int i = 0; i < n; i++) {
			const float x = G::kPlotX + G::kPlotW * i / (n - 1), v = y(i);
			i == 0 ? nvgMoveTo(vg, x, v) : nvgLineTo(vg, x, v);
		}
		if (filled) {
			nvgLineTo(vg, G::kPlotX + G::kPlotW, G::kPlotY + G::kPlotH);
			nvgLineTo(vg, G::kPlotX, G::kPlotY + G::kPlotH);
			nvgClosePath(vg);
			nvgFillColor(vg, c);
			nvgFill(vg);
			return;
		}
		nvgStrokeColor(vg, c);
		nvgStrokeWidth(vg, w);
		nvgLineJoin(vg, NVG_ROUND);
		nvgStroke(vg);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const float x0 = G::kPlotX, x1 = G::kPlotX + G::kPlotW, y0 = G::kPlotY, y1 = G::kPlotY + G::kPlotH;
		// The grid: the decades and their halves, 6 dB a line.
		static const struct { float hz; const char* name; } kMarks[10] = {
			{20.f, "20"}, {50.f, "50"}, {100.f, "100"}, {200.f, "200"}, {500.f, "500"}, {1000.f, "1k"}, {2000.f, "2k"}, {5000.f, "5k"}, {10000.f, "10k"}, {20000.f, "20k"}};
		for (const auto& k : kMarks) {
			vline(vg, xOf(k.hz), y0, y1, ink(0.05f));
			text(vg, math::clamp(xOf(k.hz), x0 + 6.f, x1 - 8.f), y1 + 10.f, k.name, kFontSection, faint(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		for (int db = -12; db <= 12; db += 6) {
			hline(vg, x0, x1, yOf(static_cast<float>(db)), ink(db == 0 ? 0.16f : 0.05f));
			text(vg, x0 - 5.f, yOf(static_cast<float>(db)), string::f(db ? "%+d" : "%d", db).c_str(), kFontSection, faint(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
		nvgSave(vg);
		nvgIntersectScissor(vg, x0, y0, G::kPlotW, G::kPlotH);
		auto specY = [&](float db) { return y0 + G::kPlotH * math::clamp((kSpecTop - db) / kSpecDb, 0.f, 1.2f); };
		const NVGcolor refInk = rgb(0x8FB8C8);
		const ecorce::RefSound* ref = m ? m->surface_->ref.shown() : nullptr;
		if (heard) {
			trace(vg, ecorce::kSpecBands, [&](int i) { return specY(spec[1].db(i) - whole[1]); }, resin(0.20f), 0.f, true);
			trace(vg, ecorce::kSpecBands, [&](int i) { return specY(spec[0].db(i) - whole[0]); }, ink(0.38f), 1.f);
			trace(vg, ecorce::kSpecBands, [&](int i) { return specY(spec[1].db(i) - whole[1]); }, resin(0.65f), 1.f);
		}
		if (ref) {
			double all = 0.0;  // its bands cover each sound twice: 3 dB over the whole of it
			for (float db : ref->spectrum)
				all += std::pow(10.0, 0.1 * db);
			const float lift = 3.f - static_cast<float>(10.0 * std::log10(std::max(all, 1e-12)));
			trace(vg, ecorce::kSpecBands, [&](int i) { return specY(ref->spectrum[i] + lift); }, alpha(refInk, 0.8f), 1.2f);
		}
		// The curve: the middle, and the sides when something is for one of the two (EQ M/S, the part of a precise band).
		if (split)
			trace(vg, kPts, [&](int i) { return yOf(curve[1][i]); }, rgb(kSolo, 0.85f), 1.4f);
		trace(vg, kPts, [&](int i) { return yOf(curve[0][i]); }, ink(0.95f), 2.f);
		nvgRestore(vg);
		// What is what.
		float lx = x0 + 6.f;
		auto legend = [&](const char* w, NVGcolor c) {
			text(vg, lx, y0 + 7.f, w, kFontSection, c, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			lx += width(vg, w, kFontSection) + 12.f;
		};
		legend("BEFORE", ink(0.55f));
		legend("AFTER", resin());
		if (ref)
			legend("REFERENCE", refInk);
		if (split) {
			legend("MIDDLE", ink());
			legend("SIDES", rgb(kSolo));
		}
		const int only = m ? m->surface_->front().listen : -1;
		if (only >= 0)
			legend(string::f("YOU HEAR P%d ALONE", only + 1).c_str(), rgb(kMute));
		if (m && hand.value(ecorce::P_EQ_IN) <= 0.5f)
			legend("EQ OFF", rgb(kMute));
		// The handles.
		static const char* const kNames[H_COUNT] = {"LO", "1", "2", "3", "4", "HI", "D", "P1", "P2", "P3", "P4", "P5", "P6"};
		for (int h = 0; h < H_COUNT; h++) {
			if (!shown(h))
				continue;
			const Vec p = place(h);
			const bool lit = h == hover || h == drag;
			const bool cut = h == H_LO || h == H_HI;
			const bool out = cut ? hand.value(ecorce::P_CUT_IN) <= 0.5f || (h == H_LO ? step(ecorce::P_CUT_LO) == 0 : step(ecorce::P_CUT_HI) >= cf9067::kSteps)
			                     : h == H_DYN ? hand.value(ecorce::P_DEQ_DEPTH) <= 0.f : hand.value(ecorce::P_EQ_IN) <= 0.5f;
			const NVGcolor c = h == H_DYN ? rgb(kSolo) : precise(h) ? rgb(0xE9DCC4) : resin();
			const float round = precise(h) ? 9.f : 8.f;
			if (precise(h) && hand.value(at_(h, ecorce::PQ_DYN)) != 0.f && kind(h) != ecorce::PQT_NOTCH) {  // how far it may go, where it is
				const float g0 = hand.value(at_(h, ecorce::PQ_GAIN)), far = g0 + hand.value(at_(h, ecorce::PQ_DYN)), now = g0 + ofMove[h - H_P1];
				auto y = [&](float db) { return math::clamp(yOf(db), y0, y1); };
				vline(vg, p.x, std::min(y(g0), y(far)), std::max(y(g0), y(far)), alpha(c, 0.45f));
				hline(vg, p.x - 5.f, p.x + 5.f, y(far), alpha(c, 0.7f));
				if (std::fabs(ofMove[h - H_P1]) > 0.1f)
					disc(vg, p.x, y(now), 3.f, rgb(kSolo));
			}
			if (cut && !out)
				vline(vg, p.x, y0, y1, resin(0.35f));
			if (cut || h == H_DYN)
				rrect(vg, p.x - 9.f, p.y - 7.f, 18.f, 14.f, 4.f, out ? rgb(kKey) : c);
			else
				disc(vg, p.x, p.y, round, out ? rgb(kKey) : c);
			if (lit || out) {
				if (cut || h == H_DYN)
					rstroke(vg, p.x - 9.f, p.y - 7.f, 18.f, 14.f, 4.f, lit ? ink() : alpha(c, 0.6f), lit ? 1.6f : 1.f);
				else
					ring(vg, p.x, p.y, round, lit ? ink() : alpha(c, 0.6f), lit ? 1.6f : 1.f);
			}
			text(vg, p.x, p.y + 0.5f, kNames[h], kFontSection, out ? dim() : rgb(0x15100B), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		const int say = drag >= 0 ? drag : hover;
		if (say >= 0) {
			const std::string s = says(say);
			const float w = width(vg, s.c_str(), kFontLabel) + 12.f;
			const float bx = x1 - w - 2.f;
			rrect(vg, bx, y0 + 1.f, w, 15.f, 3.f, nvgRGBA(0, 0, 0, 190));
			text(vg, bx + 6.f, y0 + 9.f, s.c_str(), kFontLabel, ink());
		}
		paintSide(vg);
	}
	/// The last eight seconds: the level, what GLUE and LIMIT take away from it. The stereo.
	void paintSide(NVGcontext* vg) {
		using namespace cernes;
		const float x = G::kSideX, w = G::kSideW, y = G::kHistY, h = G::kHistH;
		vline(vg, x - 10.f, 10.f, G::kGraphH - 10.f, ink(0.08f));
		section(vg, x, 12.f, "REDUCTION");
		text(vg, x + w, 12.f, "LIMIT", kFontSection, rgb(kMute), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		text(vg, x + w - 32.f, 12.f, "GLUE", kFontSection, resin(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		rrect(vg, x, y, w, h, 3.f, nvgRGBA(0, 0, 0, 110));
		for (int k = 1; k < 4; k++)
			hline(vg, x, x + w, y + h * k / 4.f, ink(0.06f));
		text(vg, x + 3.f, y + h * 0.5f + 6.f, "-6", kFontSection, faint());
		if (m) {
			const ecorce::ScopeFeed& f = m->surface_->scope;
			uint32_t first = 0;
			const int n = f.points(first), all = ecorce::ScopeFeed::kHist - 1;
			auto px = [&](int i) { return x + w * static_cast<float>(all - n + i) / static_cast<float>(all - 1); };
			auto line = [&](int what, NVGcolor c, bool fill) {
				if (n < 2)
					return;
				nvgBeginPath(vg);
				for (int i = 0; i < n; i++) {
					const ecorce::ScopeFeed::Point& p = f.hist[(first + static_cast<uint32_t>(i)) % ecorce::ScopeFeed::kHist];
					// the level from the foot (36 dB), the reductions from the top (12 dB)
					const float v = what == 0 ? 1.f - math::clamp((20.f * std::log10(std::max(p.peak, 1e-4f) / ecorce::kFullScaleVolts) + 36.f) / 36.f, 0.f, 1.f)
					                          : math::clamp((what == 1 ? p.glue : p.limit) / 12.f, 0.f, 1.f);
					i == 0 ? nvgMoveTo(vg, px(i), y + h * v) : nvgLineTo(vg, px(i), y + h * v);
				}
				if (fill) {
					const float edge = what == 0 ? y + h : y;
					nvgLineTo(vg, px(n - 1), edge);
					nvgLineTo(vg, px(0), edge);
					nvgClosePath(vg);
					nvgFillColor(vg, c);
					nvgFill(vg);
				}
				else {
					nvgStrokeColor(vg, c);
					nvgStrokeWidth(vg, 1.4f);
					nvgStroke(vg);
				}
			};
			line(0, ink(0.13f), true);
			line(1, resin(0.30f), true);
			line(1, resin(), false);
			line(2, rgb(kMute), false);
		}
		// -1 (against each other) .. +1 (the same): the middle = nothing in common.
		bool on = false, low = false;
		const float c = heard ? spec[1].stereo(on) : 0.f, cl = heard ? spec[1].stereoLow(low) : 0.f;
		auto bar = [&](float by, const char* name, bool there, float v) {
			const float bx = x + 48.f, bw = w - 48.f;
			text(vg, x, by, name, kFontSection, dim());
			rrect(vg, bx, by - 3.f, bw, 6.f, 3.f, nvgRGBA(0, 0, 0, 130));
			vline(vg, bx + bw / 2.f, by - 5.f, by + 5.f, ink(0.25f));
			if (there)
				rrect(vg, bx + (bw - 6.f) * 0.5f * (v + 1.f), by - 5.f, 6.f, 10.f, 2.f, v < -0.1f ? rgb(kMute) : resin());
		};
		bar(G::kStereoY, "STEREO", on, c);
		bar(G::kLowsY, "LOWS", low, cl);
		if (warn > 0.5) {
			rrect(vg, x, G::kWarnY - 9.f, w, 18.f, 4.f, rgb(kMute));
			text(vg, x + w / 2.f, G::kWarnY + 0.5f, "LOWS OUT OF PHASE", kFontLabel, rgb(0x15100B), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		else {
			text(vg, x + 48.f, G::kWarnY - 6.f, "OPPOSED", kFontSection, faint());
			text(vg, x + w, G::kWarnY - 6.f, "MONO", kFontSection, faint(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		}
	}

	// --- the mouse
	bool inPlot(Vec p) const { return p.x >= G::kPlotX && p.x <= G::kPlotX + G::kPlotW && p.y >= G::kPlotY && p.y <= G::kPlotY + G::kPlotH; }
	void onHover(const HoverEvent& e) override {
		hover = under(e.pos);
		mouse = e.pos;
#ifdef PUSHRACK_APP
		const float sx = G::kSideX - 6.f;
		hoverTip.say(drag >= 0 ? "" : hover >= 0 ? says(hover) + "\n" + way(hover)
		             : e.pos.x < sx ? (inPlot(e.pos) && freeBand() >= 0 ? "double-click = a precise band here" : "")
		             : e.pos.y < G::kHistY + G::kHistH + 6.f ? "The last 8 seconds: the level (grey), what GLUE and LIMIT take away (12 dB from top to foot)"
		                                                      : "How the left and the right go together: MONO = the same, OPPOSED = they cancel each other in mono\nLOWS: under 150 Hz. Out of phase, a club loses them: Bass in mono (INPUT) brings them back");
#endif
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		if (drag < 0)
			hover = -1;
#ifdef PUSHRACK_APP
		hoverTip.say("");
#endif
		OpaqueWidget::onLeave(e);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action != GLFW_PRESS || !m) {
			OpaqueWidget::onButton(e);
			return;
		}
		const int h = under(e.pos);
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && h >= 0) {
			drag = hover = h;
			at = e.pos;
			off = place(h).minus(e.pos);
			hand.begin();
			wheelOn = -1;
			if (precise(h) && (e.mods & RACK_MOD_MASK) == GLFW_MOD_ALT) {
				alone = true;
				m->surface_->editor.act(pushecorce::PA_LISTEN + h - H_P1);
			}
#ifdef PUSHRACK_APP
			hoverTip.say("");
#endif
			e.consume(this);
			return;
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT && e.pos.x < G::kSideX - 10.f) {
			mouse = e.pos;
			menu(h);
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || drag < 0 || (e.mouseDelta.x == 0.f && e.mouseDelta.y == 0.f))
			return;
		using namespace ecorce;
		at = at.plus(e.mouseDelta.div(getAbsoluteZoom()));
		const Vec p = at.plus(off);
		const double hz = hzOf(math::clamp(p.x, G::kPlotX, G::kPlotX + G::kPlotW));
		if (precise(drag)) {
			hand.set(at_(drag, PQ_FREQ), knobOfHz(static_cast<float>(hz)));
			if (kind(drag) != PQT_NOTCH)
				hand.set(at_(drag, PQ_GAIN), gainAt(p.y));
			engage(P_EQ_IN, true);
		}
		else if (drag == H_LO) {
			// off under 58 Hz: there is no step there
			hand.set(P_CUT_LO, hz < 58.0 ? 0.f : 1.f + nearest(cf9067::kLoHz, cf9067::kSteps, hz));
			engage(P_CUT_IN, step(P_CUT_LO) > 0);
		}
		else if (drag == H_HI) {
			hand.set(P_CUT_HI, hz > 12000.0 ? static_cast<float>(cf9067::kSteps) : static_cast<float>(nearest(cf9067::kHiHz, cf9067::kSteps, hz)));
			engage(P_CUT_IN, step(P_CUT_HI) < cf9067::kSteps);
		}
		else if (drag == H_DYN) {
			hand.set(P_DEQ_FREQ, static_cast<float>(nearest(kDeqHz, 5, hz)));
			hand.set(P_DEQ_DEPTH, std::round(10.f * math::clamp(-dbOf(p.y - 15.f), 0.f, param(P_DEQ_DEPTH).max)) / 10.f);
		}
		else {
			const int b = drag - H_B1;
			const float db = dbOf(p.y);
			int s = 0;
			for (int i = 1; i < api550::kGainSteps; i++)
				if (std::fabs(api550::kGainDb[i] - db) < std::fabs(api550::kGainDb[s] - db))
					s = i;
			hand.set(P_EQ_F1 + 2 * b, static_cast<float>(nearest(api550::kFrequency[b], api550::kFreqSteps, hz)));
			hand.set(P_EQ_G1 + 2 * b, static_cast<float>(s));
			engage(P_EQ_IN, s != api550::kFlatStep);
		}
	}
	/// A stage that is out comes in with the setting of it one drags.
	void engage(int ref, bool wanted) {
		if (wanted && hand.value(ref) <= 0.5f)
			hand.set(ref, 1.f, false);
	}
	static float gainAt(float y) { return std::round(10.f * math::clamp(dbOf(y), -12.f, 12.f)) / 10.f; }
	void letGo() {
		if (drag >= 0)
			hand.end();
		drag = -1;
		if (alone && m)
			m->surface_->editor.act(pushecorce::PA_LISTEN_OFF);
		alone = false;
	}
	/// A new precise band at `p`, in the gesture that runs: `type` a PeqKind.
	void add(int h, Vec p, int type) {
		using namespace ecorce;
		static const float kNew[kPqFields] = {0.f, 0.f, 0.f, 1.f, 0.f, 0.f, -30.f};
		for (int k : {PQ_PART, PQ_DYN, PQ_THR})
			hand.set(at_(h, k), kNew[k], false);
		hand.set(at_(h, PQ_FREQ), knobOfHz(static_cast<float>(hzOf(p.x))), false);
		hand.set(at_(h, PQ_GAIN), type == PQT_NOTCH ? 0.f : gainAt(p.y), false);
		hand.set(at_(h, PQ_Q), knobOfQ(type == PQT_NOTCH ? 6.f : type == PQT_BELL ? 1.f : 0.7f), false);
		hand.set(at_(h, PQ_TYPE), static_cast<float>(type));
		engage(P_EQ_IN, true);
	}
	/// The wheel over a precise band: its Q, a sixth of an octave a notch (Shift: a thirtieth).
	void onHoverScroll(const HoverScrollEvent& e) override {
		using namespace ecorce;
		const int h = drag >= 0 ? drag : under(e.pos);
		if (!m || h < 0 || !precise(h) || e.scrollDelta.y == 0.f) {
			OpaqueWidget::onHoverScroll(e);
			return;
		}
		const int notch = core::wheelNotch(e.scrollDelta.y);
		if (!notch)
			return e.consume(this);
		if (drag < 0 && wheelOn != h) {
			if (wheelOn >= 0)
				hand.end();
			hand.begin();
			wheelOn = h;
		}
		wheelEnd = system::getTime() + 0.6;
		const bool fine = (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
		const int id = at_(h, PQ_Q);
		const ParamDef& d = param(id);
		hand.set(id, math::clamp(hand.value(id) + static_cast<float>(notch) / (fine ? 30.f : 6.f), d.min, d.max));
		e.consume(this);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			letGo();
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		if (!m)
			return;
		if (hover < 0) {  // (lot 10) an empty place of the graph: a precise band there
			const int h = freeBand();
			if (h < 0 || !inPlot(mouse))
				return;
			hand.begin();
			add(h, mouse, ecorce::PQT_BELL);
			hand.end();
			hover = h;
			e.consume(this);
			return;
		}
		if (drag < 0)
			hand.begin();
		reset(hover);
		hand.end();
		drag = -1;  // the button may still be down: the handle does not follow it any more
		e.consume(this);
	}
	void reset(int h) {
		using namespace ecorce;
		if (precise(h))
			kind(h) == PQT_NOTCH ? hand.set(at_(h, PQ_TYPE), static_cast<float>(PQT_OFF)) : hand.set(at_(h, PQ_GAIN), 0.f);
		else if (h == H_LO)
			hand.set(P_CUT_LO, 0.f);
		else if (h == H_HI)
			hand.set(P_CUT_HI, static_cast<float>(cf9067::kSteps));
		else if (h == H_DYN)
			hand.set(P_DEQ_DEPTH, 0.f);
		else
			hand.set(P_EQ_G1 + 2 * (h - H_B1), static_cast<float>(api550::kFlatStep));
	}
	void once(int ref, float v) {
		hand.begin();
		hand.set(ref, v);
		hand.end();
	}
	static constexpr const char* kKindSays[5] = {"Off", "Bell", "Low shelf", "High shelf", "Notch"};
	/// (lot 10) The rest of a precise band: its kind, its part, its dynamics, alone, away.
	void preciseMenu(ui::Menu* menu, int h) {
		using namespace ecorce;
		menu->addChild(createCheckMenuItem("Hear it alone", "Alt + drag", [this, h]() { return m->surface_->front().listen == h - H_P1; },
		                                   [this, h]() { m->surface_->editor.act(m->surface_->front().listen == h - H_P1 ? pushecorce::PA_LISTEN_OFF : pushecorce::PA_LISTEN + h - H_P1); }));
		menu->addChild(createMenuItem("Take it away", "", [this, h]() { once(at_(h, PQ_TYPE), static_cast<float>(PQT_OFF)); }));
		menu->addChild(new ui::MenuSeparator);
		for (int k = PQT_BELL; k <= PQT_NOTCH; k++)
			menu->addChild(createCheckMenuItem(kKindSays[k], "", [this, h, k]() { return kind(h) == k; }, [this, h, k]() { once(at_(h, PQ_TYPE), static_cast<float>(k)); }));
		menu->addChild(new ui::MenuSeparator);
		static const char* const kParts[3] = {"The whole sound", "The middle", "The sides"};
		for (int i = 0; i < 3; i++)
			menu->addChild(createCheckMenuItem(kParts[i], "", [this, h, i]() { return step(at_(h, PQ_PART)) == i; }, [this, h, i]() { once(at_(h, PQ_PART), static_cast<float>(i)); }));
		if (kind(h) == PQT_NOTCH)
			return;
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createSubmenuItem("Dynamic: over its threshold", "", [this, h](ui::Menu* sub) {
			for (int db : {0, -3, -6, -9, -12, 3, 6})
				sub->addChild(createCheckMenuItem(db ? string::f("%+d dB more", db) : "still (off)", "", [this, h, db]() { return std::lround(hand.value(at_(h, PQ_DYN))) == db; },
				                                  [this, h, db]() { once(at_(h, PQ_DYN), static_cast<float>(db)); }));
		}));
		menu->addChild(createSubmenuItem("Threshold", "", [this, h](ui::Menu* sub) {
			for (int db = -50; db <= -10; db += 5)
				sub->addChild(createCheckMenuItem(string::f("%d dBFS in the band", db), "", [this, h, db]() { return std::lround(hand.value(at_(h, PQ_THR))) == db; },
				                                  [this, h, db]() { once(at_(h, PQ_THR), static_cast<float>(db)); }));
		}));
	}
	void menu(int h) {
		using namespace ecorce;
		ui::Menu* menu = createMenu();
		if (h >= 0) {
			menu->addChild(createMenuLabel(says(h)));
			menu->addChild(createMenuItem(h == H_LO || h == H_HI || h == H_DYN || (precise(h) && kind(h) == PQT_NOTCH) ? "Off" : "0 dB", "double-click", [this, h]() {
				hand.begin();
				reset(h);
				hand.end();
			}));
		}
		if (h >= 0 && precise(h)) {
			preciseMenu(menu, h);
			return;
		}
		if (h == H_B1 || h == H_B4) {
			const int shape = h == H_B1 ? P_EQ_LOSHELF : P_EQ_HISHELF;
			menu->addChild(createCheckMenuItem("Shelf (all that is beyond its frequency)", "", [this, shape]() { return hand.value(shape) > 0.5f; },
			                                   [this, shape]() { once(shape, hand.value(shape) > 0.5f ? 0.f : 1.f); }));
		}
		if (h == H_DYN)
			menu->addChild(createSubmenuItem("Threshold", "", [this](ui::Menu* sub) {
				for (int db = -36; db <= -6; db += 6)
					sub->addChild(createCheckMenuItem(string::f("%d dBFS", db), "", [this, db]() { return std::lround(hand.value(P_DEQ_THR)) == db; },
					                                  [this, db]() { once(P_DEQ_THR, static_cast<float>(db)); }));
			}));
		const int spare = freeBand();
		if (h < 0 && spare >= 0 && inPlot(mouse)) {  // (lot 10)
			const Vec p = mouse;
			menu->addChild(createMenuLabel(string::f("A precise band here: P%d", spare - H_P1 + 1)));
			for (int k = PQT_BELL; k <= PQT_NOTCH; k++)
				menu->addChild(createMenuItem(kKindSays[k], k == PQT_BELL ? "double-click" : "", [this, spare, p, k]() {
					hand.begin();
					add(spare, p, k);
					hand.end();
				}));
		}
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createMenuLabel("The four bands 1 to 4 work on"));
		static const char* const kParts[3] = {"the whole sound", "the middle (kick, bass, voice)", "the sides (width, reverbs)"};
		for (int i = 0; i < 3; i++)
			menu->addChild(createCheckMenuItem(kParts[i], "", [this, i]() { return step(P_EQ_MS) == i; }, [this, i]() { once(P_EQ_MS, static_cast<float>(i)); }));
	}
#ifdef PUSHRACK_APP
	bool spot(const char* word, math::Rect& out) override {
		static const char* const kWords[H_COUNT] = {"Low cut", "Band 1", "Band 2", "Band 3", "Band 4", "High cut", "Dyn band", "P1", "P2", "P3", "P4", "P5", "P6"};
		if (same(word, "Graph"))
			return Spots::place(this, box.zeroPos(), out);
		for (int h = 0; h < H_COUNT; h++)
			if ((same(word, kWords[h]) && shown(h)) || (h == H_LO && same(word, "LO")) || (h == H_HI && same(word, "HI")) || (h == H_DYN && same(word, "D")))
				return Spots::place(this, math::Rect(place(h).minus(Vec(8.f, 7.f)), Vec(16.f, 14.f)), out);
		if (same(word, "REDUCTION"))
			return Spots::place(this, math::Rect(Vec(G::kSideX, G::kHistY), Vec(G::kSideW, G::kHistH)), out);
		if (same(word, "STEREO") || same(word, "LOWS OUT OF PHASE"))
			return Spots::place(this, math::Rect(Vec(G::kSideX, (same(word, "STEREO") ? G::kStereoY : G::kLowsY) - 7.f), Vec(G::kSideW, 14.f)), out);
		return false;
	}
	bool says(const char* word, std::string& out) override {
		static const char* const kWords[H_COUNT] = {"Low cut", "Band 1", "Band 2", "Band 3", "Band 4", "High cut", "Dyn band", "P1", "P2", "P3", "P4", "P5", "P6"};
		for (int h = 0; h < H_COUNT; h++)
			if (same(word, kWords[h]))
				return out = says(h), true;
		return false;
	}
	int grip() const override { return hover < 0 ? 0 : hover == H_LO || hover == H_HI ? 2 : 1; }
#endif
};

// --- the reference --------------------------------------------------------------------------
inline void ecorceOpenRef(Ecorce* m) {
	osdialog_filters* filters = osdialog_filters_parse("Audio:wav,WAV,aif,aiff,aifc,AIF,AIFF");
	char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
	osdialog_filters_free(filters);
	if (path) {
		m->surface_->ref.ask(path);
		std::free(path);
	}
}

#ifdef PUSHRACK_APP
struct EcorceRef : widget::OpaqueWidget, appcore::Spots {
	appcore::Tip hoverTip;
#else
struct EcorceRef : widget::OpaqueWidget {
#endif
	enum Part { R_NONE, R_FILE, R_WAVE, R_HEAR, R_MATCH, R_AMOUNT };
	Ecorce* m = nullptr;
	EcorceHand hand;
	facade::FbCache cache{1.f / 30.f};
	int hover = R_NONE;
	bool drag = false;
	Vec at;
	math::Rect rect(int p) const {
		const float in = G::kRefW - 2.f * G::kRefPad;
		switch (p) {
			case R_FILE: return math::Rect(Vec(0.f, 0.f), Vec(G::kRefW, G::kWaveY - 1.f));
			case R_WAVE: return math::Rect(Vec(G::kRefPad, G::kWaveY), Vec(in, G::kWaveH));
			case R_HEAR: return math::Rect(Vec(G::kRefPad, G::kRefKeyY), Vec(G::kRefKeyW, G::kRefKeyH));
			case R_MATCH: return math::Rect(Vec(G::kRefPad + G::kRefKeyW + 5.f, G::kRefKeyY), Vec(G::kRefKeyW, G::kRefKeyH));
			case R_AMOUNT: return math::Rect(Vec(G::kAmountX - 6.f, G::kRefKeyY), Vec(G::kAmountW + 12.f, G::kRefKeyH));
			default: return math::Rect();
		}
	}
	const ecorce::RefSound* sound() const { return m ? m->surface_->ref.shown() : nullptr; }
	int under(Vec p) const {
		if (!sound())
			return R_FILE;  // the whole of it opens a file
		for (int k = R_FILE; k <= R_AMOUNT; k++)
			if (rect(k).contains(p))
				return k;
		return R_NONE;
	}
	void step() override {
		if (ecorceOffScreen(this))
			return;
		core::PaintSig g;
		g.addInt(hover);
		if (m) {
			const pushecorce::Surface::Shown& s = m->surface_->front();
			ecorce::Reference& r = m->surface_->ref;
			g.addBool(r.loading()), g.addText(r.lost().c_str());
			if (const ecorce::RefSound* b = r.shown()) {
				g.addText(b->path.c_str());
				g.addInt(static_cast<int>(600.f * r.posShown.load(std::memory_order_relaxed)));
				g.addBool(s.ref), g.addBool(s.refBars), g.addInt(static_cast<int>(std::lround(10.f * s.ours)));
				g.addInt(static_cast<int>(10.f * s.toneFor));
				g.addFloat(hand.value(ecorce::P_RM_AMT));
				g.addInt(m->surface_->editor.actionState(pushecorce::PA_REF_MATCH));
			}
		}
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const NVGcolor refInk = rgb(0x8FB8C8);
		const float x0 = G::kRefPad, x1 = G::kRefW - G::kRefPad;
		const ecorce::RefSound* r = sound();
		const std::string lost = m ? m->surface_->ref.lost() : "";
		const bool loading = m && m->surface_->ref.loading();
		if (!r) {
			section(vg, x0, 12.f, "REFERENCE");
			text(vg, G::kRefW / 2.f, 34.f, loading ? "READING..." : "CLICK TO OPEN A WAV OR AIFF, OR DROP IT HERE", kFontLabel, hover ? ink() : dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			if (!lost.empty())
				textCut(vg, G::kRefW / 2.f, 54.f, ("NOT FOUND, OR NOT READ:  " + lost).c_str(), kFontLabel, rgb(kMute), x1 - x0, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			else
				text(vg, G::kRefW / 2.f, 54.f, "a finished track, heard beside yours at the same loudness", kFontLabel, faint(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.f, true);
			return;
		}
		const pushecorce::Surface::Shown& s = m->surface_->front();
		// Its name, its loudness beside ours, its tempo.
		char buf[96], ours[16] = "--", bpm[24] = "";
		if (s.ours > ecorce::kNoLoudness + 1.f)
			std::snprintf(ours, sizeof(ours), "%.1f", static_cast<double>(s.ours));
		if (r->tempo.bpm > 0.0)
			std::snprintf(bpm, sizeof(bpm), "  \xC2\xB7  %.4g BPM", r->tempo.bpm);
		if (r->lufs > ecorce::kNoLoudness + 1.f)
			std::snprintf(buf, sizeof(buf), "%.1f LUFS  \xC2\xB7  OURS %s%s", static_cast<double>(r->lufs), ours, bpm);
		else
			std::snprintf(buf, sizeof(buf), "SILENT");
		const float fw = width(vg, buf, kFontSection);
		text(vg, x1, 10.f, buf, kFontSection, dim(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		const std::string name = loading ? "READING..." : !lost.empty() ? "NOT READ: " + lost : r->cut ? "CUT AT 10 MIN: " + r->name : r->name;
		textCut(vg, x0, 10.f, name.c_str(), kFontLabel, !lost.empty() && !loading ? rgb(kMute) : hover == R_FILE ? ink() : refInk, x1 - x0 - fw - 10.f);
		// The wave, where it is.
		const float mid = G::kWaveY + G::kWaveH / 2.f, bw = (x1 - x0) / ecorce::RefSound::kWave;
		const float pos = m->surface_->ref.posShown.load(std::memory_order_relaxed);
		rrect(vg, x0, G::kWaveY, x1 - x0, G::kWaveH, 3.f, nvgRGBA(0, 0, 0, 120));
		for (int part = 0; part < 2; part++) {  // what was played, what comes
			nvgBeginPath(vg);
			for (int i = 0; i < ecorce::RefSound::kWave; i++) {
				const bool done = (i + 0.5f) / ecorce::RefSound::kWave < pos;
				if (done != (part == 0))
					continue;
				const float h = std::max(0.6f, r->wave[i] / 255.f * (G::kWaveH / 2.f - 1.f));
				nvgRect(vg, x0 + i * bw, mid - h, std::max(0.8f, bw - 0.4f), 2.f * h);
			}
			nvgFillColor(vg, alpha(refInk, part == 0 ? 0.95f : 0.45f));
			nvgFill(vg);
		}
		vline(vg, x0 + pos * (x1 - x0), G::kWaveY, G::kWaveY + G::kWaveH, ink());
		// HEAR, MATCH, how much.
		const math::Rect h = rect(R_HEAR), k = rect(R_MATCH);
		const bool measured = m->surface_->editor.actionState(pushecorce::PA_REF_MATCH) != 0;
		key(vg, h.pos.x, h.pos.y, h.size.x, h.size.y, s.ref, refInk, s.ref ? (s.refBars ? "ON THE BAR" : "REFERENCE") : "HEAR IT");
		key(vg, k.pos.x, k.pos.y, k.size.x, k.size.y, measured, resin(), "MATCH", kFontLabel, s.toneFor < 2.f);
		const float a = math::clamp(hand.value(ecorce::P_RM_AMT), 0.f, 1.f), ay = G::kRefKeyY + G::kRefKeyH / 2.f;
		rrect(vg, G::kAmountX, ay - 3.f, G::kAmountW, 6.f, 3.f, nvgRGBA(0, 0, 0, 150));
		if (a > 0.f)
			rrect(vg, G::kAmountX, ay - 3.f, std::max(6.f, a * G::kAmountW), 6.f, 3.f, resin(0.8f));
		disc(vg, G::kAmountX + a * G::kAmountW, ay, 6.f, hover == R_AMOUNT || drag ? ink() : dim());
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::lround(100.f * a)));
		text(vg, x1, ay + 0.5f, buf, kFontLabel, a > 0.f ? resin() : dim(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
	}
	void press(int p) {
		core::EditorLink* l = &m->surface_->editor;
		if (p == R_FILE)
			ecorceOpenRef(m);
		else if (p == R_HEAR)
			l->act(pushecorce::PA_REF_HEAR);
		else if (p == R_MATCH)
			l->act(pushecorce::PA_REF_MATCH);
	}
	void amountTo(float x) { hand.set(ecorce::P_RM_AMT, std::round(100.f * math::clamp((x - G::kAmountX) / G::kAmountW, 0.f, 1.f)) / 100.f); }
	void onButton(const ButtonEvent& e) override {
		if (e.action != GLFW_PRESS || !m) {
			OpaqueWidget::onButton(e);
			return;
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			menu();
			e.consume(this);
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		const int p = under(e.pos);
		e.consume(this);
		if (p == R_WAVE) {
			const math::Rect w = rect(R_WAVE);
			m->surface_->seekAsk.store(math::clamp((e.pos.x - w.pos.x) / w.size.x, 0.f, 0.999f), std::memory_order_release);
		}
		else if (p == R_AMOUNT) {
			drag = true;
			at = e.pos;
			hand.begin();
			amountTo(at.x);
		}
		else if (p != R_NONE)
			press(p);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || !drag || e.mouseDelta.x == 0.f)
			return;
		at = at.plus(e.mouseDelta.div(getAbsoluteZoom()));
		amountTo(at.x);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && drag) {
			hand.end();
			drag = false;
		}
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		if (hover == R_AMOUNT && m && sound()) {
			hand.set(ecorce::P_RM_AMT, 0.f);
			hand.end();
			drag = false;
			e.consume(this);
		}
	}
	void menu() {
		ui::Menu* menu = createMenu();
		Ecorce* mod = m;
		menu->addChild(createMenuLabel("The reference"));
		menu->addChild(createMenuItem("Open a WAV or AIFF...", "or drop it here", [mod]() { ecorceOpenRef(mod); }));
		if (!sound())
			return;
		core::EditorLink* l = &m->surface_->editor;
		menu->addChild(createCheckMenuItem("Hear it in the place of the master", "", [mod]() { return mod->surface_->front().ref; }, [l]() { l->act(pushecorce::PA_REF_HEAR); }));
		menu->addChild(createMenuItem("MATCH: measure again, from what played since", "", [l]() { l->act(pushecorce::PA_REF_MATCH); }));
		menu->addChild(createMenuItem("MATCH off (0 %)", "double-click", [this]() {
			hand.begin();
			hand.set(ecorce::P_RM_AMT, 0.f);
			hand.end();
		}));
		menu->addChild(createMenuItem("Take the reference away", "", [mod]() { mod->surface_->ref.ask(""); }));
	}
	void onHover(const HoverEvent& e) override {
		hover = under(e.pos);
#ifdef PUSHRACK_APP
		static const char* const kTips[6] = {
			"", "Open a finished track, WAV or AIFF (10 minutes at most). Dropped anywhere on ECORCE, it comes here too", "The reference: a click goes there (on the bar, when its tempo is yours)",
			"The reference in the place of your master, at the same loudness, on the bar when its tempo is yours\nagain = your master; Play and leaving ECORCE bring it back too",
			"Brings your tone towards the reference's: nine wide bands, 4 dB at most\nIt listens to your mix while it plays (2 s at least, a whole loop is better); again = measured again", "How much of MATCH: 0 % = nothing, double-click = 0 %"};
		hoverTip.say(drag ? "" : kTips[hover]);
#endif
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		hover = R_NONE;
#ifdef PUSHRACK_APP
		hoverTip.say("");
#endif
		OpaqueWidget::onLeave(e);
	}
#ifdef PUSHRACK_APP
	int part(const char* word) const {
		static const char* const kWords[6] = {"", "Reference", "Ref wave", "Hear it", "Match", "Ref amount"};
		for (int p = R_FILE; p <= R_AMOUNT; p++)
			if (same(word, kWords[p]) && (p == R_FILE || sound()))
				return p;
		return R_NONE;
	}
	bool spot(const char* word, math::Rect& out) override {
		const int p = part(word);
		return p != R_NONE && Spots::place(this, p == R_FILE && !sound() ? box.zeroPos() : rect(p), out);
	}
	int grip() const override { return hover == R_AMOUNT ? 2 : 0; }
#endif
};

}  // namespace
