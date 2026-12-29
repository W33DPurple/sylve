// The page NOTES of the deck: the steps of the machine shown, big, for the mouse. FORÊT: its eight tracks
// together (src/core/AppSpot.hpp, Drums). The machines that play notes: a piano roll in the mood, over
// core/AppLink.hpp: a gesture = one edit of the steps = one entry of the machine's Undo.
#include "Kit.hpp"
#include "Shell.hpp"
#include "../host/Host.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Bars.hpp"
#include "../../src/core/ChordName.hpp"
#include "../../src/core/Instrument.hpp"

#include <cstring>
#include <set>

namespace shell {
using namespace kit;
using host::Host;
using core::ClipStep;
using core::StepClip;
using L = core::AppLink;

namespace {
Host& H() { return host::get(); }
bool open = false;

template <class T>
T* seek(widget::Widget* w) {
	if (auto* t = dynamic_cast<T*>(w)) return t;
	for (widget::Widget* c : w->children)
		if (T* t = seek<T>(c)) return t;
	return nullptr;
}
std::string noteName(int n) {
	static const char* const k[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
	return string::f("%s%d", k[((n % 12) + 12) % 12], n / 12 - 1);
}
int mods() { return APP->window->getMods() & RACK_MOD_MASK; }

/// What the two grids share: the steps across, a page of 16 to all of them, the ruler, the end.
struct Grid : widget::OpaqueWidget, appcore::Spots {
	static constexpr float kRuler = 17.f;
	int from = 0, span = 16, length = 16, playing = -1;
	float left = 48.f;  // the names of the rows
	bool endDrag = false;
	int hoverStep = -1;
	Vec mouse;
	float cw() const { return (box.size.x - left) / std::max(1, span); }
	float xOf(int i) const { return left + (i - from) * cw(); }
	int stepAt(float x) const { return x < left ? -1 : from + int((x - left) / cw()); }
	int pages() const { return std::max(1, (length + span - 1) / span); }
	float slide = 0.f;  // of the trackpad, not yet a whole step
	void go(int to) { from = math::clamp(to, 0, std::max(0, (std::max(length, 1) - 1) / span * span)); }
	virtual void setLength(int n) = 0;
	int rate = core::RATE_NORMAL, stepTicks = 6, stepPer = 1;  // how long a step is (core/Bars.hpp), 0 = not known
	/// A step said "1/16", "1/8T" (a triplet), "1/8." (dotted).
	void stepOf(const char* division) {
		const char* p = std::strchr(division, '/');
		const int d = p ? std::atoi(p + 1) : 0;
		stepPer = 1, stepTicks = d > 0 && 96 % d == 0 && division[0] == '1' ? 96 / d : 0;
		if (std::strchr(division, 'T')) stepTicks *= 2, stepPer = 3;
		else if (std::strchr(division, '.') || std::strchr(division, 'D')) stepTicks *= 3, stepPer = 2;
	}
	std::string bars() const { return stepTicks > 0 ? core::barsWord(length, rate, stepTicks, stepPer).t : ""; }
	virtual int most() const { return 128; }
	void drawSteps(NVGcontext* vg, float top, float bottom) {
		// The beats, the steps, the end.
		for (int pass = 0; pass < 3; pass++) {
			nvgBeginPath(vg);
			for (int i = from; i <= from + span; i++)
				if ((i % 16 == 0 ? 2 : i % 4 == 0 ? 1 : 0) == pass) nvgRect(vg, xOf(i) - (pass == 2 ? 1.f : 0.5f), top, pass == 2 ? 2.f : 1.f, bottom - top);
			nvgFillColor(vg, hex(pass == 0 ? kRaised : pass == 1 ? kLine : kFaint, pass == 0 ? 0.9f : 1.f));
			nvgFill(vg);
		}
		if (length < from + span) kit::box(vg, Rect(Vec(xOf(std::max(length, from)), top), Vec(box.size.x - xOf(std::max(length, from)), bottom - top)), hex(kGround, 0.72f), 0.f);
	}
	void drawRuler(NVGcontext* vg, bool endHot) {
		kit::box(vg, Rect(Vec(left, 0), Vec(box.size.x - left, kRuler - 1)), hex(kPanel), 0.f);
		const int every = cw() > 34.f ? 1 : cw() * 4 > 26.f ? 4 : 16;
		for (int i = from; i < from + span && i < length; i++)
			if (i % every == 0) text(vg, xOf(i) + 4, kRuler / 2, string::f("%d", i + 1), 11.f, hex(i % 16 == 0 ? kText : i % 4 == 0 ? kDim : kFaint));
		if (length > from && length <= from + span) {  // the last step: a flag to drag
			const float x = std::min(xOf(length), box.size.x);
			kit::box(vg, Rect(Vec(x - 34, 1), Vec(34, kRuler - 3)), hex(endHot ? kAccent : kFaint, endHot ? 1.f : 0.75f), 3.f);
			if (endHot && x - 34 - left > 150) {  // held or about to be: what it makes
				kit::box(vg, Rect(Vec(x - 188, 1), Vec(150, kRuler - 3)), hex(kGround, 0.92f), 3.f);
				text(vg, x - 40, kRuler / 2, bars().empty() ? string::f("%d steps", length) : string::f("%d steps = %s", length, bars().c_str()), 11.f, hex(kAccent), NVG_ALIGN_RIGHT, true);
			}
			text(vg, x - 17, kRuler / 2, "END", 11.f, hex(kGround), NVG_ALIGN_CENTER, true);
		}
	}
	/// A cell for the robot: "#3:5" the third track, step 5; "#C3:5" the note C3, step 5. "#END": the flag of the end.
	virtual Rect cellAt(const std::string& row, int i) const = 0;
	bool spot(const char* word, Rect& out) override {
		const std::string s = word;
		const size_t c = s.find(':');
		Rect r;
		if (s == "#END" && length > from && length <= from + span) r = Rect(Vec(std::min(xOf(length), box.size.x) - 30, 2), Vec(24, kRuler - 4));
		else if (s.size() > 3 && s[0] == '#' && c != std::string::npos) r = cellAt(s.substr(1, c - 1), std::atoi(s.c_str() + c + 1) - 1);
		if (r.size.x <= 0.f) return false;
		out = Rect(getAbsoluteOffset(r.pos), r.size);
		return true;
	}
	bool onEnd(Vec p) const { return p.y < kRuler && length > from && length <= from + span && std::fabs(p.x - (std::min(xOf(length), box.size.x) - 17)) < 19.f; }
	void drawPlaying(NVGcontext* vg, float top, float bottom) {
		if (playing >= from && playing < from + span) kit::box(vg, Rect(Vec(xOf(playing), top), Vec(cw(), bottom - top)), hex(kText, 0.13f), 0.f);
	}
	/// The end dragged: a whole number of steps under the mouse.
	void dragEnd(float x) {
		const int n = math::clamp(from + int(std::lround((x - left) / cw())), 1, most());
		if (n != length) length = n, setLength(n);
	}
	void onHover(const HoverEvent& e) override {
		mouse = e.pos, hoverStep = stepAt(e.pos.x);
		if (onEnd(e.pos)) cursor(2);
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override { hoverStep = -1, mouse = Vec(-1, -1); }
	Vec at() { return APP->scene->mousePos.minus(getAbsoluteOffset(Vec())); }
	/// Shift + wheel and Ctrl + wheel: along the steps, how many of them.
	bool turned(const HoverScrollEvent& e) {
		if (std::fabs(e.scrollDelta.x) > std::fabs(e.scrollDelta.y)) {  // two fingers sideways: the steps follow them
			slide -= e.scrollDelta.x;
			const int n = int(slide / std::max(4.f, cw()));
			if (n) slide -= n * cw(), go(from + n);
			return true;
		}
		slide = 0.f;
		if (!(mods() & (RACK_MOD_CTRL | GLFW_MOD_SHIFT))) return false;
		if (const int d = core::wheelNotch(e.scrollDelta.y)) mods() & RACK_MOD_CTRL ? zoom(d > 0 ? span / 2 : span * 2) : go(from - d * span);
		return true;
	}
	void zoom(int n) { span = math::clamp(n, 8, 128), go(from / span * span); }
};

// --------------------------------------------------------------- the piano roll

struct Roll : Grid {
	Instrument* m = nullptr;
	widget::Widget* mw = nullptr;  // its panel
	int64_t id = -1;
	NVGcolor hue = hex(kAccent);
	StepClip c;                 // the steps; while the mouse holds something, as they will be
	StepClip was;               // as they were when it was taken
	core::StepTarget target;
	bool has = false, asked = false, late = false, centred = false;
	std::string why;
	uint32_t seen = 0;
	int root = 0, tracks = 1, track = 0;
	uint16_t scale = 0xFFF, chord = 0;
	std::string trackName;
	bool chromatic = false;
	L::Pile pile[L::kPiles][12];  // the chords of the mood, on each of its notes
	bool chords = false;          // this machine takes several notes a step
	int kind = 0;                 // what a click writes: 0 a note, 1.. a chord (AppLink::pile)
	std::string name;
	std::vector<int> rows;      // the notes, from the lowest
	float low = 0.f;            // the row at the bottom
	double askAt = 0.0;

	enum Drag { NONE, PAINT, MOVE, LEN, RECT, VEL, END };
	Drag drag = NONE;
	bool moved = false, copy = false;
	int step0 = 0, row0 = 0, len0 = 1, lastStep = -1;
	Vec p0;
	std::set<int> sel;          // the notes chosen: where they start
	std::set<int> moving;
	int onePitch = -1;          // one note of a chord alone
	struct Bit { int at, len; ClipStep s; };
	static std::vector<Bit>& board() { static std::vector<Bit> b; return b; }

	Roll() { left = 50.f; }
	static constexpr float kVel = 46.f;
	float rowH() const { return math::clamp((box.size.y - kRuler - kVel) / 12.f, 16.f, 22.f); }
	float bodyB() const { return box.size.y - kVel; }
	Rect cellAt(const std::string& row, int i) const override {
		for (int r = 0; r < int(rows.size()); r++)
			if (noteName(rows[r]) == row && i >= from && i < from + span && r >= int(low) && r < int(low) + fit()) return Rect(Vec(xOf(i), yOf(r)), Vec(cw(), rowH() - 1));
		return Rect();
	}
	int fit() const { return std::max(1, int((bodyB() - kRuler) / rowH())); }
	float yOf(int row) const { return bodyB() - (row - low + 1.f) * rowH(); }
	int rowAt(float y) const { return y < kRuler || y >= bodyB() ? -1 : math::clamp(int(std::floor((bodyB() - y) / rowH() + low)), 0, int(rows.size()) - 1); }
	int most() const override { return std::min(target.maxSteps, StepClip::kMaxSteps); }

	// --- the steps
	static bool note(const ClipStep& s) { return s.kind == ClipStep::NOTE && s.count > 0; }
	int lenOf(const StepClip& k, int i) const {
		int n = 1;
		while (i + n < k.length && k.step[i + n].kind == ClipStep::TIE) n++;
		return n;
	}
	int startOf(int i) const {
		if (i < 0 || i >= c.length) return -1;
		while (i > 0 && c.step[i].kind == ClipStep::TIE) i--;
		return note(c.step[i]) ? i : -1;
	}
	static ClipStep fresh(uint8_t kind) {
		ClipStep s;
		s.kind = kind, s.touch = 0xFFFF;
		return s;
	}
	void erase(int i) {
		const int n = lenOf(c, i);
		for (int k = 0; k < n; k++) c.step[i + k] = fresh(ClipStep::REST);
	}
	void setLen(int i, int n) {
		const int old = lenOf(c, i);
		int end = i + 1;
		while (end < c.length && end < i + n && !(note(c.step[end]) && end >= i + old)) end++;
		for (int k = i + 1; k < end; k++)
			if (c.step[k].kind != ClipStep::TIE) c.step[k] = fresh(ClipStep::TIE);
		for (int k = end; k < i + old; k++) c.step[k] = fresh(ClipStep::REST);
	}
	/// A place made at step `i`: a note that goes through it stops before.
	void clearAt(int i) {
		if (c.step[i].kind == ClipStep::TIE)
			for (int k = i; k < c.length && c.step[k].kind == ClipStep::TIE; k++) c.step[k] = fresh(ClipStep::REST);
	}
	int pen() const { return chords ? kind : 0; }
	/// What a click on the row `pitch` writes: this note, or the chord of the mood it is the lowest of.
	std::vector<int> tones(int pitch) const {
		const L::Pile* p = pen() ? &pile[pen() - 1][pitch % 12] : nullptr;
		if (!p || !p->n) return {pitch};
		std::vector<int> r;
		for (int k = 0; k < p->n; k++) if (pitch + p->up[k] <= 127) r.push_back(pitch + p->up[k]);
		while (int(r.size()) > target.voices) r.erase(r.end() - 2);  // the lowest ones and the top, as a paste keeps
		return r;
	}
	void place(int i, int pitch, const ClipStep* like = nullptr) {
		if (i < 0 || i >= c.length) return;
		clearAt(i);
		ClipStep& s = c.step[i];
		if (pen() && !like) {  // the chord takes the place of what was there
			if (!note(s)) s = fresh(ClipStep::NOTE);
			s.count = 0, s.touch |= ClipStep::T_NOTE;
			for (int n : tones(pitch)) s.add(n);
			return;
		}
		if (note(s) && target.voices > 1) {
			if (s.count < target.voices) s.add(pitch), s.touch |= ClipStep::T_NOTE;
			else H().notice(string::f("Step %d is full: %s takes %d notes at a time. Click one of them to take it away.", i + 1, name.c_str(), target.voices));
			return;
		}
		if (note(s) && !like) {  // one voice: the note there takes this pitch
			s.count = 0, s.add(pitch), s.touch |= ClipStep::T_NOTE;
			return;
		}
		if (note(s)) erase(i);
		s = like ? *like : fresh(ClipStep::NOTE);
		s.kind = ClipStep::NOTE, s.count = 0, s.add(pitch), s.touch |= ClipStep::T_NOTE;
	}
	void takeOut(int i, int pitch) {
		ClipStep& s = c.step[i];
		if (s.count < 2) return erase(i);
		const ClipStep o = s;
		s.count = 0;
		for (int k = 0; k < o.count; k++)
			if (o.note[k] != pitch) s.add(o.note[k]);
		s.touch |= ClipStep::T_NOTE;
	}
	void send() {
		late = true;
		if (!m || !m->app.lock()) return;
		m->app.edit = c;
		m->app.edit.edit = true;
		seen = m->app.stepsSerial;
		m->app.unlock();
		m->app.ask(L::W_EDIT | L::W_STEPS);
		late = false;
	}
	void setLength(int n) override {
		n = math::clamp(n, 1, most());
		for (int i = c.length; i < n; i++) c.step[i] = ClipStep(), c.step[i].from = int16_t(i);
		c.length = n;
		if (drag != END) length = n, send(), go(from);
	}
	void twice() {
		const int n = c.length, to = std::min(2 * n, most());
		for (int i = n; i < to; i++) {
			c.step[i] = c.step[i - n];
			c.step[i].touch = 0xFFFF;  // written whole: what was hidden there goes
		}
		c.length = length = to;
		send();
	}
	void track_(int by) {
		if (!m || tracks < 2) return;
		m->app.trackTo = ((track + by) % tracks + tracks) % tracks;
		m->app.ask(L::W_TRACK | L::W_STEPS);
		sel.clear(), centred = false;
	}

	// --- what the machine says
	void of(host::Item* i) {
		const int64_t now = i ? i->id : -1;
		Instrument* const is = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
		if (now == id && is == m) return;
		id = now, m = is;
		mw = i ? i->mw : nullptr;
		hue = i ? i->color : hex(kAccent);
		name = i ? i->name : "";
		has = centred = late = chords = false, seen = 0, drag = NONE, from = 0;
		c.clear(), sel.clear(), why.clear();
		if (m && m->app.lock()) seen = m->app.stepsSerial, m->app.unlock();
	}
	void rebuild() {
		int lo = target.lo, hi = target.hi;
		bool out[12] = {};
		for (int i = 0; i < c.length; i++)
			for (int k = 0; k < c.step[i].count; k++) {
				const int n = c.step[i].note[k];
				lo = std::min(lo, n), hi = std::max(hi, n);
				if (!((scale >> (n % 12)) & 1)) out[n % 12] = true;  // a note out of the mood has its row too
			}
		std::vector<int> r;
		for (int n = lo; n <= hi; n++)
			if (chromatic || ((scale >> (n % 12)) & 1) || out[n % 12]) r.push_back(n);
		if (r == rows) return;
		const int keep = rows.empty() ? -1 : rows[math::clamp(int(low), 0, int(rows.size()) - 1)];
		rows = r;
		if (keep >= 0) low = float(std::lower_bound(rows.begin(), rows.end(), keep) - rows.begin());
		scroll(0.f);
	}
	void scroll(float by) { low = math::clamp(std::round(low + by), 0.f, float(std::max(0, int(rows.size()) - fit()))); }
	void centre() {
		int lo = 128, hi = -1;
		for (int i = 0; i < c.length; i++)
			if (note(c.step[i])) lo = std::min(lo, c.step[i].lowest()), hi = std::max(hi, c.step[i].highest());
		const bool empty = hi < 0;
		if (empty) lo = hi = (target.lo + target.hi) / 2;
		const float mid = float(std::lower_bound(rows.begin(), rows.end(), (lo + hi) / 2) - rows.begin());
		low = mid - (empty && chords ? 2.f : fit() / 2.f);  // a chord goes up from its note: the room is above
		scroll(0.f);
	}
	void step() override {
		Widget::step();
		if (!m || !open) return;
		if (late) send();
		if (drag != NONE || late) return;
		if (m->app.lock()) {
			if (m->app.stepsSerial != seen) {
				seen = m->app.stepsSerial;
				c = m->app.steps, target = m->app.target, has = m->app.has, why = m->app.why;
				playing = m->app.playing, root = m->app.root, scale = m->app.scale, chord = m->app.chord;
				tracks = m->app.tracks, track = m->app.track, trackName = m->app.trackName;
				std::memcpy(pile, m->app.pile, sizeof(pile));
				chords = false;
				for (const L::Pile& p : pile[0]) chords = chords || p.n > 1;
				for (int i = 0; i < StepClip::kMaxSteps; i++) c.step[i].from = int16_t(i), c.step[i].touch = 0;
				length = std::max(1, c.length);
				stepOf(c.division);
				if (from >= length) go(from);
				rebuild();
				if (!centred && has) centred = true, centre();
				for (auto it = sel.begin(); it != sel.end();) it = *it < c.length && note(c.step[*it]) ? std::next(it) : sel.erase(it);
			}
			m->app.unlock();
		}
		m->app.ask(L::W_STEPS);
	}

	// --- the mouse
	/// The note under `p`: where it starts and which row; `edge`: on its end.
	int noteAt(Vec p, int& pitch, bool& edge) const {
		const int s = stepAt(p.x), r = rowAt(p.y);
		edge = false;
		if (r < 0 || s < 0 || rows.empty()) return -1;
		const int i = startOf(s);
		if (i < 0) return -1;
		pitch = rows[r];
		for (int k = 0; k < c.step[i].count; k++)
			if (c.step[i].note[k] == pitch) {
				edge = p.x > xOf(i + lenOf(c, i)) - std::min(8.f, cw() * 0.3f);
				return i;
			}
		return -1;
	}
	void onHover(const HoverEvent& e) override {
		Grid::onHover(e);
		int pitch;
		bool edge;
		if (noteAt(e.pos, pitch, edge) >= 0 && edge) cursor(2);
		else if (e.pos.y >= bodyB() && startOf(stepAt(e.pos.x)) >= 0) cursor(1);
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || !has || drag != NONE) return;
		int pitch = 0;
		bool edge = false;
		const int s = stepAt(e.pos.x), hit = noteAt(e.pos, pitch, edge), md = e.mods & RACK_MOD_MASK;
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			const int i = startOf(s);
			appcore::StepMenu* own = i >= 0 ? seek<appcore::StepMenu>(mw) : nullptr;
			if (own) own->appStepMenu(i);
			else menu(i >= 0 ? i : s);
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		p0 = e.pos, moved = false, copy = false, was = c, lastStep = s, step0 = s;
		if (onEnd(e.pos)) return void(drag = END);
		if (e.pos.y >= bodyB()) {
			if (s < 0) return;
			drag = VEL;
			return velocity(e.pos);
		}
		row0 = rowAt(e.pos.y);
		if (row0 < 0 || s < 0) return;
		if (md & RACK_MOD_CTRL) {
			if (hit >= 0) { if (!sel.erase(hit)) sel.insert(hit); }
			else drag = RECT, sel.clear();
			return;
		}
		if (hit >= 0) {
			if (md == GLFW_MOD_SHIFT) {  // soft, and back
				c.step[hit].vel = c.step[hit].vel <= 50 ? 100 : 40, c.step[hit].touch |= ClipStep::T_VEL;
				return send();
			}
			len0 = lenOf(c, hit), step0 = hit;
			if (edge) return void(drag = LEN);
			drag = MOVE, copy = md & GLFW_MOD_ALT;
			moving.clear(), onePitch = -1;
			if (sel.count(hit)) moving = sel;
			else {
				sel.clear(), moving.insert(hit);
				if (c.step[hit].count > 1 && !pen()) onePitch = pitch;  // with a chord chosen, the whole step
			}
			lastStep = s, len0 = s - hit;
			return;
		}
		if (md & GLFW_MOD_ALT) return setLength(s + 1);
		if (s >= length) return;
		sel.clear();
		drag = PAINT;
		place(s, rows[row0]);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || drag == NONE) return;
		const Vec p = at();
		if (p.minus(p0).norm() > 3.f) moved = true;
		const int s = math::clamp(from + int(std::floor((p.x - left) / cw())), 0, std::max(0, length - 1));
		const int r = math::clamp(int(std::floor((bodyB() - p.y) / rowH() + low)), 0, std::max(0, int(rows.size()) - 1));
		switch (drag) {
			case END: dragEnd(p.x); break;
			case VEL: velocity(p); break;
			case LEN:
				if (moved) c = was, setLen(step0, std::max(1, from + int(std::lround((p.x - left) / cw())) - step0)), cursor(2);
				break;
			case PAINT:
				for (int k = lastStep; k != s; ) k += k < s ? 1 : -1, place(k, rows[r]);
				if (s == lastStep && (target.voices == 1 || pen())) place(s, rows[r]);
				lastStep = s;
				break;
			case RECT: {
				const int a = std::min(step0, s), b = std::max(step0, s), y0 = std::min(row0, r), y1 = std::max(row0, r);
				sel.clear();
				for (int i = a; i <= b; i++)
					if (note(c.step[i]))
						for (int k = 0; k < c.step[i].count; k++)
							if (c.step[i].note[k] >= rows[y0] && c.step[i].note[k] <= rows[y1]) sel.insert(i);
				row1 = r;
				lastStep = s;
				break;
			}
			case MOVE:
				if (moved) shift(s - len0 - step0, r - row0);
				break;
			default: break;
		}
	}
	int row1 = 0;
	/// What is held goes `by` steps and `up` rows from where it was.
	void shift(int by, int up) {
		c = was;
		const int first = *moving.begin();
		by = math::clamp(by, -first, std::max(0, int(c.length) - 1 - *moving.rbegin()));  // stops at the last step too
		if (!copy)
			for (int i : moving) onePitch >= 0 ? takeOut(i, onePitch) : erase(i);
		std::set<int> now;
		for (int i : moving) {
			const ClipStep& o = was.step[i];
			if (i + by >= c.length) continue;
			const ClipStep& like = o;
			bool one = true;
			for (int k = 0; k < o.count; k++) {
				if (onePitch >= 0 && o.note[k] != onePitch) continue;
				const int n = moveRow(o.note[k], up);
				if (one) {
					if (note(c.step[i + by]) && target.voices == 1) erase(i + by);
					place(i + by, n, &like);
				}
				else if (note(c.step[i + by])) c.step[i + by].add(n);
				one = false;
			}
			if (!up && onePitch < 0 && c.step[i + by].from == o.from) c.step[i + by].touch &= uint16_t(~ClipStep::T_NOTE);  // the very same note
			setLen(i + by, lenOf(was, i));
			now.insert(i + by);
		}
		if (sel.size()) sel = now;
	}
	int moveRow(int n, int up) const {
		if (!up) return n;
		const int r = int(std::lower_bound(rows.begin(), rows.end(), n) - rows.begin());
		return rows[math::clamp(r + up, 0, int(rows.size()) - 1)];
	}
	void velocity(Vec p) {
		const int s = math::clamp(stepAt(std::max(p.x, left)), 0, std::max(0, length - 1)), v = math::clamp(int(127.f * (box.size.y - p.y) / (kVel - 6.f)), 1, 127);
		for (int k = std::min(s, lastStep); k <= std::max(s, lastStep); k++)
			if (k >= 0 && k < c.length && note(c.step[k]) && (sel.empty() || sel.count(k))) c.step[k].vel = uint8_t(v), c.step[k].touch |= ClipStep::T_VEL;
		lastStep = s;
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || drag == NONE) return;
		const Drag d = drag;
		drag = NONE;
		if (d == MOVE && !moved) {  // a click on a note takes it away, as in the small grids
			if (copy || sel.size() > 1) return sel.clear();
			onePitch >= 0 ? takeOut(step0, onePitch) : erase(step0);
			sel.clear();
		}
		if (d == RECT || (d == LEN && !moved)) return;
		if (d == END) return setLength(length);
		send();
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (!e.scrollDelta.x && !e.scrollDelta.y) return;
		if (!turned(e)) scroll(2.f * core::wheelNotch(e.scrollDelta.y));
		e.consume(this);
	}
	void onHoverKey(const HoverKeyEvent& e) override {
		if ((e.action != GLFW_PRESS && e.action != GLFW_REPEAT) || !has || drag != NONE) return;
		auto is = [&](int key, int md = 0) { return e.isKeyCommand(key, md); };
		if (sel.empty() && (is(GLFW_KEY_DELETE) || is(GLFW_KEY_BACKSPACE) || is(GLFW_KEY_C, RACK_MOD_CTRL) || is(GLFW_KEY_X, RACK_MOD_CTRL))) {
			int pitch;  // nothing chosen: the note under the mouse
			bool edge;
			if (const int i = noteAt(mouse, pitch, edge); i >= 0) sel.insert(i);
		}
		if (is(GLFW_KEY_C, RACK_MOD_CTRL) || is(GLFW_KEY_X, RACK_MOD_CTRL)) {
			board().clear();
			for (int i : sel) {
				Bit b{i - *sel.begin(), lenOf(c, i), c.step[i]};
				b.s.from = -1, b.s.touch = 0xFFFF;
				board().push_back(b);
			}
			if (sel.size()) H().notice(string::f("%d note%s copied: Ctrl + V puts them under the mouse", int(sel.size()), sel.size() > 1 ? "s" : ""));
		}
		if (is(GLFW_KEY_DELETE) || is(GLFW_KEY_BACKSPACE) || is(GLFW_KEY_X, RACK_MOD_CTRL)) {
			if (sel.empty()) return e.consume(this);
			for (int i : sel) erase(i);
			sel.clear(), send();
		}
		else if (is(GLFW_KEY_A, RACK_MOD_CTRL)) {
			for (int i = 0; i < c.length; i++) if (note(c.step[i])) sel.insert(i);
		}
		else if (is(GLFW_KEY_V, RACK_MOD_CTRL)) {
			if (board().empty() || hoverStep < 0) return e.consume(this);
			sel.clear();
			for (const Bit& b : board()) {
				const int i = hoverStep + b.at;
				if (i >= c.length) continue;
				clearAt(i);
				if (note(c.step[i])) erase(i);
				c.step[i] = b.s;
				setLen(i, b.len), sel.insert(i);
			}
			send();
		}
		else if (!sel.empty() && (is(GLFW_KEY_UP) || is(GLFW_KEY_DOWN) || is(GLFW_KEY_LEFT) || is(GLFW_KEY_RIGHT))) {
			was = c, moving = sel, onePitch = -1, copy = false;
			shift(is(GLFW_KEY_RIGHT) - is(GLFW_KEY_LEFT), is(GLFW_KEY_UP) - is(GLFW_KEY_DOWN));
			send();
		}
		else if (is(GLFW_KEY_ESCAPE) && !sel.empty()) sel.clear();
		else if (!is(GLFW_KEY_C, RACK_MOD_CTRL)) return;
		e.consume(this);
	}
	/// A right click where the panel has no menu of its own for the step.
	void menu(int i) {
		if (i < 0) return;
		ui::Menu* mn = createMenu();
		if (i < c.length && note(c.step[i])) {
			const ClipStep s = c.step[i];
			std::string n;
			for (int k = 0; k < s.count; k++) n += (k ? " " : "") + noteName(s.note[k]);
			mn->addChild(createMenuLabel(string::f("Step %d: %s", i + 1, n.c_str())));
			auto list = [=](const char* name, std::string now, std::vector<int> v, const char* f, int bit, std::function<void(ClipStep&, int)> set, int is) {
				mn->addChild(createSubmenuItem(name, now, [=](ui::Menu* sub) {
					for (int x : v)
						sub->addChild(createMenuItem(string::f(f, x), CHECKMARK(x == is), [=] {
							if (i >= c.length || !note(c.step[i])) return;
							set(c.step[i], x), c.step[i].touch |= uint16_t(bit), send();
						}));
				}));
			};
			list("Velocity", string::f("%d", s.vel), {20, 40, 60, 80, 100, 127}, "%d", ClipStep::T_VEL, [](ClipStep& d, int x) { d.vel = uint8_t(x); }, s.vel);
			list("Chance to play", string::f("%d %%", s.prob), {100, 90, 75, 50, 25, 10}, "%d %%", ClipStep::T_PROB, [](ClipStep& d, int x) { d.prob = uint8_t(x); }, s.prob);
			list("Repeats in the step", string::f("x%d", s.ratch), {1, 2, 3, 4}, "x%d", ClipStep::T_RATCH, [](ClipStep& d, int x) { d.ratch = uint8_t(x); }, s.ratch);
			list("Length, in steps", string::f("%d", lenOf(c, i)), {1, 2, 3, 4, 6, 8, 12, 16}, "%d", 0, [this, i](ClipStep&, int x) { setLen(i, x); }, lenOf(c, i));
			mn->addChild(createMenuItem("Slide into the next note", CHECKMARK(s.slide), [=] {
				if (i < c.length) c.step[i].slide ^= 1, c.step[i].touch |= ClipStep::T_SLIDE, send();
			}));
			mn->addChild(createMenuItem("Erase", "click", [=] { if (i < c.length && note(c.step[i])) erase(i), send(); }));
			mn->addChild(new ui::MenuSeparator);
		}
		else mn->addChild(createMenuLabel(string::f("Step %d", i + 1)));
		mn->addChild(createMenuItem("The sequence ends here", "Alt + click", [=] { setLength(i + 1); }, i + 1 > most()));
		mn->addChild(createMenuItem("Choose every note", "Ctrl + A", [=] { for (int k = 0; k < c.length; k++) if (note(c.step[k])) sel.insert(k); }));
		mn->addChild(createMenuItem("Erase every note", "", [=] { for (int k = 0; k < c.length; k++) c.step[k] = fresh(ClipStep::REST); sel.clear(), send(); }));
	}

	void draw(const DrawArgs& a) override {
		NVGcontext* vg = a.vg;
		if (!has) return;
		const float rh = rowH(), top = kRuler, bottom = bodyB();
		kit::box(vg, Rect(Vec(0, 0), box.size), hex(kGround), 0.f);
		const int n = std::min(int(rows.size()), int(low) + fit() + 1);
		nvgSave(vg);
		nvgIntersectScissor(vg, 0, top, box.size.x, bottom - top);
		for (int r = int(low); r < n; r++) {
			const int pc = rows[r] % 12;
			const bool rt = pc == root, ch = (chord >> pc) & 1, in = (scale >> pc) & 1;
			const float y = yOf(r);
			if (ch || rt || !in) kit::box(vg, Rect(Vec(left, y), Vec(box.size.x - left, rh - 1)), !in ? hex(0x000000, 0.45f) : ch ? kit::alpha(hue, rt ? 0.2f : 0.13f) : hex(kText, 0.07f), 0.f);
			kit::box(vg, Rect(Vec(0, y), Vec(left - 3, rh - 1)), hex(ch ? kHover : kPanel), 2.f);
			text(vg, left - 9, y + rh / 2, noteName(rows[r]), 12.f, rt ? hue : hex(ch ? kText : in ? kDim : kFaint), NVG_ALIGN_RIGHT, rt);
			kit::box(vg, Rect(Vec(left, y + rh - 1), Vec(box.size.x - left, 1)), hex(kRaised, 0.8f), 0.f);
		}
		drawSteps(vg, top, bottom);
		drawPlaying(vg, top, bottom);
		const int hs = hoverStep, hr = rowAt(mouse.y);
		int over;
		bool onEdge;
		if (drag == NONE && hs >= 0 && hs < length && hr >= 0 && (chords ? noteAt(mouse, over, onEdge) < 0 : startOf(hs) < 0))  // what a click would write
			for (int t : tones(rows[hr])) {
				const auto it = std::lower_bound(rows.begin(), rows.end(), t);
				if (it != rows.end() && *it == t) frame(vg, Rect(Vec(xOf(hs) + 1, yOf(int(it - rows.begin()))), Vec(cw() - 2, rh - 1)), hex(kText, 0.5f), 3.f);
			}
		for (int i = 0; i < c.length; i++) {
			const ClipStep& s = c.step[i];
			if (!note(s)) continue;
			const int len = lenOf(c, i);
			if (i >= from + span || i + len <= from) continue;
			const float x0 = std::max(xOf(i), left) + 1.f, x1 = std::min(xOf(i + len), box.size.x) - 1.f;
			const bool on = sel.count(i) > 0, now = playing >= i && playing < i + len;
			for (int k = 0; k < s.count; k++) {
				const auto it = std::lower_bound(rows.begin(), rows.end(), int(s.note[k]));
				if (it == rows.end()) continue;
				const Rect r(Vec(x0, yOf(int(it - rows.begin())) + 1), Vec(x1 - x0, rh - 3));
				kit::box(vg, r, now ? hex(kText) : kit::alpha(hue, 0.35f + 0.65f * s.vel / 127.f), 3.f);
				if (on) frame(vg, r, hex(kText), 3.f, 2.f);
				if (r.size.x > 30.f) text(vg, r.pos.x + 5, r.pos.y + r.size.y / 2, noteName(s.note[k]) + (s.slide ? " ~" : "") + (s.ratch > 1 ? string::f(" x%d", s.ratch) : "") + (s.prob < 100 ? string::f(" %d%%", s.prob) : ""), 11.f, hex(kGround), NVG_ALIGN_LEFT, true, r.size.x - 8);
			}
		}
		for (int i = from; i < from + span && i < c.length; i++) {  // the name of each chord, over its highest note
			const ClipStep& s = c.step[i];
			if (!note(s) || s.count < 2) continue;
			int n[ClipStep::kNotes], high = 0;
			for (int k = 0; k < s.count; k++) n[k] = s.note[k], high = std::max(high, n[k]);
			char name[16];
			if (!core::nameChord(n, s.count, false, name, sizeof(name))) continue;
			int next = i + 1;
			while (next < from + span && next < c.length && !note(c.step[next])) next++;
			const float room = xOf(next) - xOf(i) - 4.f;
			if (room < 14.f) continue;
			const auto it = std::lower_bound(rows.begin(), rows.end(), high);
			const float y = it == rows.end() ? top : yOf(int(it - rows.begin()));
			text(vg, xOf(i) + 3, math::clamp(y - 7.f, top + 8.f, bottom - 8.f), name, 13.f, hex(kText), NVG_ALIGN_LEFT, true, room);
		}
		if (drag == RECT && moved) {
			const float x0 = xOf(std::min(step0, lastStep)), x1 = xOf(std::max(step0, lastStep) + 1), y0 = yOf(std::max(row0, row1)), y1 = yOf(std::min(row0, row1)) + rh;
			kit::box(vg, Rect(Vec(x0, y0), Vec(x1 - x0, y1 - y0)), hex(kAccent, 0.15f), 0.f);
			frame(vg, Rect(Vec(x0, y0), Vec(x1 - x0, y1 - y0)), hex(kAccent), 0.f);
		}
		nvgRestore(vg);
		if (int(rows.size()) > fit()) {  // where the rows shown are
			const float h = bottom - top, f = fit() / float(rows.size());
			kit::box(vg, Rect(Vec(box.size.x - 4, bottom - h * (low / rows.size() + f)), Vec(4, h * f)), hex(kFaint, 0.8f), 2.f);
		}
		// how hard
		kit::box(vg, Rect(Vec(0, bottom), Vec(box.size.x, kVel)), hex(kPanel), 0.f);
		text(vg, 6, bottom + kVel / 2, "HOW", 11.f, hex(kDim), NVG_ALIGN_LEFT, true);
		text(vg, 6, bottom + kVel / 2 + 12, "HARD", 11.f, hex(kDim), NVG_ALIGN_LEFT, true);
		for (int i = from; i < from + span && i < c.length; i++)
			if (note(c.step[i])) {
				const float h = (kVel - 6.f) * c.step[i].vel / 127.f;
				kit::box(vg, Rect(Vec(xOf(i) + 2, box.size.y - h), Vec(std::min(cw() - 4.f, 18.f), h)), sel.count(i) ? hex(kText) : hue, 2.f);
			}
		if (drag == VEL && lastStep >= 0 && lastStep < c.length && note(c.step[lastStep])) text(vg, xOf(lastStep) + 24, bottom + 12, string::f("%d", c.step[lastStep].vel), 13.f, hex(kText), NVG_ALIGN_LEFT, true);
		drawRuler(vg, drag == END || (drag == NONE && onEnd(mouse)));
	}
};

// ----------------------------------------------------------- the eight tracks

struct Drum : Grid {
	using D = appcore::Drums;
	D* d = nullptr;
	int64_t id = -1;
	enum Drag { NONE, PAINT, MOVE, RECT, VEL, END };
	Drag drag = NONE;
	int value = 100, t0 = 0, s0 = 0, tl = 0, sl = 0, hoverTrack = -1;
	bool moved = false, copy = false;
	Vec p0;
	struct Area { int t0 = 0, t1 = -1, s0 = 0, s1 = -1; bool any() const { return t1 >= t0 && s1 >= s0; } bool in(int t, int i) const { return t >= t0 && t <= t1 && i >= s0 && i <= s1; } };
	Area sel, held;
	static Area& board() { static Area a; return a; }
	std::set<int> done;

	Drum() { left = 252.f; }
	float rowH() const { return (box.size.y - kRuler) / D::kTracks; }
	float yOf(int t) const { return kRuler + t * rowH(); }
	Rect cellAt(const std::string& row, int i) const override {
		const int t = std::atoi(row.c_str()) - 1;
		return t >= 0 && t < D::kTracks && i >= from && i < from + span ? Rect(Vec(xOf(i), yOf(t)), Vec(cw(), rowH() - 1)) : Rect();
	}
	int trackAt(float y) const { return y < kRuler ? -1 : math::clamp(int((y - kRuler) / rowH()), 0, D::kTracks - 1); }
	void of(host::Item* i) {
		const int64_t now = i ? i->id : -1;
		d = i ? dynamic_cast<D*>(i->mw) : nullptr;
		if (now == id) return;
		if (drag == PAINT)  // the stroke ends on the machine it was made on
			if (host::Item* was = H().find(id))
				if (auto* w = dynamic_cast<D*>(was->mw)) w->drumAsk(D::GROUP, t0, -1, 0);
		id = now;
		sel = Area(), drag = NONE, from = 0;
	}
	void setLength(int n) override { if (drag != END) d->drumAsk(D::LAST, d->drumTrack(), n - 1); }
	void step() override {
		Widget::step();
		if (!d) return;
		D::Track k;
		d->drumInfo(d->drumTrack(), k);
		if (drag != END) length = k.length;
		playing = k.playing;
		stepTicks = 6 * k.den, stepPer = k.num;
	}
	Rect mute(int t) const { return Rect(Vec(4, yOf(t) + rowH() / 2 - 10), Vec(24, 20)); }
	Rect solo(int t) const { return Rect(Vec(31, yOf(t) + rowH() / 2 - 10), Vec(24, 20)); }
	Rect prev(int t) const { return Rect(Vec(60, yOf(t) + rowH() / 2 - 10), Vec(24, 20)); }
	Rect name(int t) const { return Rect(Vec(87, yOf(t) + 1), Vec(left - 87 - 34, rowH() - 2)); }
	Rect next(int t) const { return Rect(Vec(left - 31, yOf(t) + rowH() / 2 - 10), Vec(24, 20)); }
	uint8_t cell(int t, int i) const { return i >= 0 && i < 128 ? d->drumCell(t, i) : 0; }
	bool on(int t, int i) const { return cell(t, i) & 3; }
	void onHover(const HoverEvent& e) override {
		Grid::onHover(e);
		hoverTrack = trackAt(e.pos.y);
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || !d || drag != NONE) return;
		const int t = trackAt(e.pos.y), s = stepAt(e.pos.x), md = e.mods & RACK_MOD_MASK;
		const bool rightB = e.button == GLFW_MOUSE_BUTTON_RIGHT;
		if (!rightB && e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (!rightB && onEnd(e.pos)) return void(drag = END);
		if (t < 0) return;
		if (s < 0) {
			if (rightB) return d->drumSoundMenu(t);
			if (mute(t).contains(e.pos)) return d->drumAsk(D::MUTE, t);
			if (solo(t).contains(e.pos)) return d->drumAsk(D::SOLO, t);
			if (prev(t).contains(e.pos)) return d->drumAsk(D::SELECT, t), d->drumSound(t, -1);
			if (next(t).contains(e.pos)) return d->drumAsk(D::SELECT, t), d->drumSound(t, 1);
			if (d->drumTrack() == t && name(t).contains(e.pos)) return d->drumSoundMenu(t);
			return d->drumAsk(D::SELECT, t);
		}
		if (rightB) return d->drumStepMenu(t, s);
		p0 = e.pos, moved = false, t0 = tl = t, s0 = sl = s, copy = md & GLFW_MOD_ALT;
		if (md & RACK_MOD_CTRL) return drag = RECT, sel = Area(), void();
		if (sel.any() && sel.in(t, s)) return held = sel, void(drag = MOVE);
		if (copy) {
			if (!on(t, s)) return d->drumAsk(D::LAST, t, s);
			held.t0 = held.t1 = t, held.s0 = held.s1 = s;
			return void(drag = MOVE);
		}
		sel = Area();
		drag = PAINT, done.clear();
		const bool soft = md & GLFW_MOD_SHIFT;
		value = soft ? ((cell(t, s) & 3) == 1 ? 100 : 40) : on(t, s) ? 0 : 100;
		d->drumAsk(D::SELECT, t);
		d->drumAsk(D::GROUP, t, -1, 1);
		paint(t, s);
	}
	void paint(int t, int i) {
		if (i < 0 || i > 127 || !done.insert(t * 128 + i).second) return;
		d->drumAsk(D::PAINT, t, i, value);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || drag == NONE) return;
		const Vec p = at();
		if (p.minus(p0).norm() > 3.f) moved = true;
		if (drag == END) return dragEnd(p.x);
		const int s = math::clamp(from + int(std::floor((p.x - left) / cw())), 0, 127), t = math::clamp(int(std::floor((p.y - kRuler) / rowH())), 0, D::kTracks - 1);
		if (drag == PAINT) {
			const int n = std::max(std::abs(s - sl), std::abs(t - tl));
			for (int k = 1; k <= n; k++) paint(tl + int(std::lround(float(t - tl) * k / n)), sl + int(std::lround(float(s - sl) * k / n)));
		}
		if (drag == RECT) sel.t0 = std::min(t0, t), sel.t1 = std::max(t0, t), sel.s0 = std::min(s0, s), sel.s1 = std::max(s0, s);
		tl = t, sl = s;
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || drag == NONE) return;
		const Drag was = drag;
		drag = NONE;
		if (was == END) return setLength(length);
		if (was == PAINT) return d->drumAsk(D::GROUP, t0, -1, 0);
		if (was != MOVE) return;
		if (!moved) { sel = Area(); return; }
		drop(held, tl - t0, sl - s0, false);
	}
	/// `a` put down `dt` tracks and `ds` steps further, from the grid as it is or from what Ctrl + C kept.
	void drop(Area a, int dt, int ds, bool kept) {
		if (!dt && !ds && !kept) return;
		std::set<int> hits;  // read before anything is asked: the machine answers at once
		for (int t = a.t0; t <= a.t1; t++)
			for (int i = a.s0; i <= a.s1; i++)
				if (on(t, i)) hits.insert(t * 128 + i);
		d->drumAsk(D::GROUP, d->drumTrack(), -1, 1);
		if (!copy && !kept)
			for (int h : hits) d->drumAsk(D::PAINT, h / 128, h % 128, 0);
		Area n;
		n.t0 = 99, n.s0 = 999;
		for (int t = a.t0; t <= a.t1; t++)
			for (int i = a.s0; i <= a.s1; i++) {
				const int u = t + dt, v = i + ds;
				if (u < 0 || u >= D::kTracks || v < 0 || v > 127) continue;
				if (kept || hits.count(t * 128 + i)) d->drumAsk(D::PUT, u, v, t * 128 + i, kept);
				n.t0 = std::min(n.t0, u), n.t1 = std::max(n.t1, u), n.s0 = std::min(n.s0, v), n.s1 = std::max(n.s1, v);
			}
		d->drumAsk(D::GROUP, d->drumTrack(), -1, 0);
		if (sel.any() || kept) sel = n;
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if ((!e.scrollDelta.x && !e.scrollDelta.y) || !d) return;
		const bool sound = hoverStep < 0 && hoverTrack >= 0 && std::fabs(e.scrollDelta.x) <= std::fabs(e.scrollDelta.y);
		if (!sound && turned(e)) return e.consume(this);
		const bool hit = !sound && hoverTrack >= 0 && on(hoverTrack, hoverStep);
		if (const int up = hit ? core::stepNotch(this, hoverTrack * 256 + hoverStep, true, e.scrollDelta.y) : core::wheelNotch(e.scrollDelta.y)) {
			if (sound) d->drumAsk(D::SELECT, hoverTrack), d->drumSound(hoverTrack, -up);
			else if (hit) d->drumAsk(D::WHEEL, hoverTrack, hoverStep, 5 * up);
			else go(from - up * span);
		}
		e.consume(this);
	}
	void onHoverKey(const HoverKeyEvent& e) override {
		if (e.action != GLFW_PRESS || !d || drag != NONE) return;
		auto is = [&](int key, int md = 0) { return e.isKeyCommand(key, md); };
		Area a = sel;
		if (!a.any() && hoverTrack >= 0 && hoverStep >= 0) a.t0 = a.t1 = hoverTrack, a.s0 = a.s1 = hoverStep;
		if (is(GLFW_KEY_C, RACK_MOD_CTRL) || is(GLFW_KEY_X, RACK_MOD_CTRL)) {
			if (!a.any()) return;
			board() = a, d->drumAsk(D::GRAB, a.t0);
			H().notice("Copied: Ctrl + V puts it under the mouse");
		}
		if (is(GLFW_KEY_DELETE) || is(GLFW_KEY_BACKSPACE) || is(GLFW_KEY_X, RACK_MOD_CTRL)) {
			if (!a.any()) return;
			d->drumAsk(D::GROUP, d->drumTrack(), -1, 1);
			for (int t = a.t0; t <= a.t1; t++)
				for (int i = a.s0; i <= a.s1; i++)
					if (on(t, i)) d->drumAsk(D::PAINT, t, i, 0);
			d->drumAsk(D::GROUP, d->drumTrack(), -1, 0);
		}
		else if (is(GLFW_KEY_V, RACK_MOD_CTRL)) {
			if (!board().any() || hoverTrack < 0 || hoverStep < 0) return;
			copy = true;
			drop(board(), hoverTrack - board().t0, hoverStep - board().s0, true);
		}
		else if (is(GLFW_KEY_A, RACK_MOD_CTRL)) sel.t0 = 0, sel.t1 = D::kTracks - 1, sel.s0 = 0, sel.s1 = length - 1;
		else if (is(GLFW_KEY_ESCAPE) && sel.any()) sel = Area();
		else if (!is(GLFW_KEY_C, RACK_MOD_CTRL)) return;
		e.consume(this);
	}
	static void arrow(NVGcontext* vg, Rect r, bool right, bool hot) {
		kit::box(vg, r, hex(hot ? kHover : kRaised), 4.f);
		const Vec m = r.getCenter();
		const float s = right ? 1.f : -1.f;
		nvgBeginPath(vg);
		nvgMoveTo(vg, m.x - 3 * s, m.y - 5), nvgLineTo(vg, m.x + 4 * s, m.y), nvgLineTo(vg, m.x - 3 * s, m.y + 5);
		nvgClosePath(vg);
		nvgFillColor(vg, hex(kText));
		nvgFill(vg);
	}
	void draw(const DrawArgs& a) override {
		if (!d) return;
		NVGcontext* vg = a.vg;
		const float rh = rowH(), w = cw();
		kit::box(vg, Rect(Vec(0, 0), box.size), hex(kGround), 0.f);
		const int selT = d->drumTrack();
		D::Track k[D::kTracks];
		for (int t = 0; t < D::kTracks; t++) {
			d->drumInfo(t, k[t]);
			const float y = yOf(t);
			if (t == selT) kit::box(vg, Rect(Vec(0, y), Vec(box.size.x, rh - 1)), hex(kRaised), 0.f);
			kit::box(vg, Rect(Vec(0, y + rh - 1), Vec(box.size.x, 1)), hex(kLine, 0.6f), 0.f);
		}
		drawSteps(vg, kRuler, box.size.y);
		for (int t = 0; t < D::kTracks; t++) {
			const float y = yOf(t);
			const D::Track& q = k[t];
			const bool hush = q.muted;
			// the names, the sounds
			for (int b = 0; b < 2; b++) {
				const Rect r = b ? solo(t) : mute(t);
				const bool lit = b ? q.soloed : q.muted;
				kit::box(vg, r, lit ? hex(b ? kAccent : kRed) : hex(r.contains(mouse) ? kHover : kRaised), 4.f);
				text(vg, r.getCenter().x, r.getCenter().y + 0.5f, b ? "S" : "M", 12.f, lit ? hex(kGround) : hex(kDim), NVG_ALIGN_CENTER, true);
			}
			arrow(vg, prev(t), false, prev(t).contains(mouse));
			arrow(vg, next(t), true, next(t).contains(mouse));
			const Rect n = name(t);
			if (n.contains(mouse)) kit::box(vg, n, hex(kHover), 4.f);
			kit::box(vg, Rect(n.pos, Vec(3, n.size.y)), q.color, 1.f);
			const std::string snd = d->drumSoundName(t);
			text(vg, n.pos.x + 9, n.getCenter().y, q.name, 15.f, kit::alpha(t == selT ? hex(kText) : q.color, hush ? 0.4f : 1.f), NVG_ALIGN_LEFT, true, snd.empty() ? n.size.x - 12 : 66.f);
			if (!snd.empty()) text(vg, n.pos.x + 78, n.getCenter().y, snd, 11.f, hex(kDim), NVG_ALIGN_LEFT, false, n.size.x - 80);
			if (q.flash > 0.05f) kit::box(vg, Rect(Vec(n.pos.x, n.getBottom() - 3), Vec(n.size.x * std::min(1.f, q.flash), 3)), q.color, 1.f);
			// the steps
			for (int i = from; i < from + span && i < 128; i++) {
				const uint8_t v = d->drumCell(t, i);
				const bool past = i >= q.length;
				const float x = xOf(i);
				const int lv = v & 3;
				if (lv) {
					const float h = (rh - 5) * (lv == 1 ? 0.45f : lv == 2 ? 0.75f : 1.f);
					kit::box(vg, Rect(Vec(x + 1.5f, y + 2 + (rh - 5) - h), Vec(w - 3, h)), kit::alpha(q.color, (past || hush ? 0.25f : 1.f) * (lv == 1 ? 0.6f : 1.f)), 3.f);
					if (v & 4) kit::dot(vg, Vec(x + w - 6, y + 6), 2.f, hex(kText));
					if (v & 8) kit::dot(vg, Vec(x + 6, y + 6), 2.f, hex(kGround));
				}
				if (i == q.playing) kit::box(vg, Rect(Vec(x, y), Vec(w, rh - 1)), hex(kText, lv ? 0.55f : 0.16f), 2.f);
			}
			if (q.length < from + span && q.length > from) kit::box(vg, Rect(Vec(xOf(q.length) - 1, y), Vec(2, rh - 1)), hex(kAccent), 0.f);
		}
		if (drag == NONE && hoverTrack >= 0 && hoverStep >= 0) frame(vg, Rect(Vec(xOf(hoverStep) + 1, yOf(hoverTrack) + 1), Vec(w - 2, rh - 3)), hex(kText, 0.6f), 3.f);
		Area q = sel;
		if (drag == MOVE && moved) q = held, q.t0 += tl - t0, q.t1 += tl - t0, q.s0 += sl - s0, q.s1 += sl - s0;
		if (q.any() && q.s1 >= from && q.s0 < from + span) {
			const float x0 = std::max(xOf(q.s0), left), x1 = std::min(xOf(q.s1 + 1), box.size.x);
			kit::box(vg, Rect(Vec(x0, yOf(q.t0)), Vec(x1 - x0, (q.t1 - q.t0 + 1) * rh)), hex(kAccent, 0.15f), 3.f);
			frame(vg, Rect(Vec(x0, yOf(q.t0)), Vec(x1 - x0, (q.t1 - q.t0 + 1) * rh)), hex(kAccent), 3.f, 2.f);
		}
		drawRuler(vg, drag == END || (drag == NONE && onEnd(mouse)));
	}
};

struct NotesPage : widget::Widget {
	Drum* drum;
	Roll* roll;
	Btn *zoomB[4], *less, *more, *lenLess, *lenMore, *twice, *mood, *tl, *tr, *all;
	Btn* octs[2];
	Btn *toBlock, *seq;
	std::string block, waits;  // under the arrangement: the block these notes are of; why they are not seen yet
	static constexpr int kKinds = 1 + L::kPiles;
	Btn* kinds[kKinds];
	std::string slug;
	Grid* g() const { return drum->visible ? static_cast<Grid*>(drum) : roll; }
	static constexpr float kHead = 32.f, kRow = 30.f;
	NotesPage() {
		drum = put(this, new Drum, 0, kHead, 10, 10);
		roll = put(this, new Roll, 0, kHead, 10, 10);
		tl = button(this, 0, 3, 26, 26, "<", [this] { roll->track_(-1); });
		tr = button(this, 0, 3, 26, 26, ">", [this] { roll->track_(1); });
		static const int kSpan[4] = {16, 32, 64, 128};
		for (int k = 0; k < 4; k++) {
			zoomB[k] = button(this, 0, 3, 34, 26, string::f("%d", kSpan[k]), [this, k] { g()->zoom(kSpan[k]); });
			zoomB[k]->lit = [this, k] { return g()->span == kSpan[k]; };
			zoomB[k]->tip = string::f("%d steps on the screen (Ctrl + wheel)", kSpan[k]);
		}
		less = button(this, 0, 3, 28, 26, "<", [this] { g()->go(g()->from - g()->span); });
		more = button(this, 0, 3, 28, 26, ">", [this] { g()->go(g()->from + g()->span); });
		less->enabled = [this] { return g()->from > 0; };
		more->enabled = [this] { return g()->from + g()->span < g()->length; };
		less->tip = "The steps before (Shift + wheel)", more->tip = "The steps after (Shift + wheel)";
		lenLess = button(this, 0, 3, 28, 26, "-", [this] { g()->setLength(std::max(1, g()->length - jump())); });
		lenMore = button(this, 0, 3, 28, 26, "+", [this] { g()->setLength(std::min(g()->most(), g()->length + jump())); });
		lenLess->tip = lenMore->tip = "Where the sequence ends. Shift: one step at a time. Or drag END";
		twice = button(this, 0, 3, 34, 26, "x2", [this] { roll->twice(); });
		twice->tip = "Twice as long, the same notes again";
		mood = button(this, 0, 3, 92, 26, "", [this] { roll->chromatic = !roll->chromatic, roll->rebuild(), roll->centre(); });
		mood->dynamic = [this] { return std::string(roll->chromatic ? "ALL NOTES" : "IN THE KEY"); };
		mood->lit = [this] { return !roll->chromatic; };
		mood->tip = "IN THE KEY: one row for each note of the key. ALL NOTES: the twelve";
		octs[0] = button(this, 0, 3, 28, 26, "-", [this] { roll->scroll(-7); });
		octs[1] = button(this, 0, 3, 28, 26, "+", [this] { roll->scroll(7); });
		octs[0]->tip = octs[1]->tip = "Lower or higher notes (wheel)";
		static const char* kKind[kKinds] = {"NOTE", "TRIAD", "WIDE", "7TH", "9TH"};
		static const char* kTip[kKinds] = {"A click writes one note. Another one on the same step: they sound together", "A click writes the chord of that note: three notes",
		                                   "A click writes the chord of that note, spread over two octaves", "A click writes the chord of that note, with its seventh", "A click writes the chord of that note, with its seventh and its ninth"};
		static const float kWide[kKinds] = {46, 50, 46, 38, 38};
		for (int k = 0; k < kKinds; k++) {
			kinds[k] = button(this, 0, 3, kWide[k], 26, kKind[k], [this, k] { roll->kind = k; });
			kinds[k]->lit = [this, k] { return roll->kind == k; };
			kinds[k]->tip = kTip[k];
		}
		all = button(this, 0, 3, 72, 26, "FULL ROW", [this] {
			if (drum->d) drum->d->drumAsk(appcore::Drums::GROUP, drum->d->drumTrack(), -1, 1), fill(), drum->d->drumAsk(appcore::Drums::GROUP, drum->d->drumTrack(), -1, 0);
		});
		all->tip = "One hit every two steps on the track chosen; again: every four, every step, none";
		toBlock = button(this, 16, 78, 200, 30, "PLAY FROM THIS BLOCK", [] { arrangementToBlock(); });
		seq = button(this, 8, kHead, 400, 34, "", [] { seqOn(played()); });
		seq->dynamic = [] { return std::string(seqOffSays(played())); };
		seq->lit = [] { return true; };
		seq->tint = hex(kRed), seq->size = 18.f;
		toBlock->tip = "The song plays from there: these notes are seen, and heard while you write them";
	}
	int jump() const { return (mods() & GLFW_MOD_SHIFT) || g()->length < 8 ? 1 : g()->length % 4 ? 1 : 4; }
	/// The track chosen, from one simple rhythm to the next.
	void fill() {
		appcore::Drums* d = drum->d;
		const int t = d->drumTrack(), n = drum->length;
		auto is = [&](int every) {
			for (int i = 0; i < n; i++) if (drum->on(t, i) != (every && i % every == 0)) return false;
			return true;
		};
		const int to = is(2) ? 4 : is(4) ? 1 : is(1) ? 0 : 2;
		for (int i = 0; i < n; i++) d->drumAsk(appcore::Drums::PAINT, t, i, to && i % to == 0 ? 100 : 0);
	}
	static bool rolls(const std::string& s) {
		for (const char* k : {"Racine", "Spore", "Canopee", "Pollen", "Source", "Chant", "Rosee", "Atelier", "Lisiere", "Graine"}) if (s == k) return true;
		return false;
	}
	void step() override {
		host::Item* i = H().find(played());
		slug = i ? i->m->model->slug : "";
		const bool isDrum = i && dynamic_cast<appcore::Drums*>(i->mw), isRoll = !isDrum && rolls(slug);
		waits.clear(), block = i ? arrangementBlock(waits) : "";
		toBlock->visible = !waits.empty() && core::Registry::get().transport.running.load();
		drum->visible = isDrum && waits.empty(), roll->visible = isRoll && roll->has && waits.empty();
		if (auto* inst = i ? dynamic_cast<Instrument*>(i->m) : nullptr)
			drum->rate = roll->rate = inst->rateParam() >= 0 ? core::clampRate(inst->ratePlaying()) : int(core::RATE_NORMAL);
		drum->of(isDrum ? i : nullptr);
		roll->of(isRoll ? i : nullptr);
		const bool any = drum->visible || roll->visible;
		float x = 178, y = 3;
		auto group = [&](float wide) { if (x + wide > box.size.x - 6.f && x > 14.f) x = 14, y += kRow; };  // a narrow window: a second row, nothing cut
		auto at = [&](Btn* b, float bx, bool shown) { b->visible = shown, b->box.pos = Vec(bx, y); };
		auto put = [&](Btn* b, bool shown, float gap = 3.f) { b->visible = shown; if (shown) b->box.pos = Vec(x, y), x += b->box.size.x + gap; };
		const bool pens = roll->visible && roll->chords;
		for (Btn* b : kinds) put(b, pens, 2.f);
		if (pens) x += 12;
		const bool tr2 = roll->visible && roll->tracks > 1;
		if (tr2) group(172);
		at(tl, x, tr2), at(tr, x + 146, tr2);
		if (tr2) x += 184;
		group(148);
		for (Btn* b : zoomB) put(b, any);
		x += 12;
		group(150), at(less, x, any), at(more, x + 122, any), x += 164;
		group(drum->visible ? 294 : 256), at(lenLess, x, any), at(lenMore, x + 190, any), x += 222;
		put(twice, roll->visible), put(all, drum->visible);
		x += 9;
		if (roll->visible) group(154);
		put(mood, roll->visible), put(octs[0], roll->visible), put(octs[1], roll->visible);
		end = Vec(x + 6, y);
		const float head = kHead + (any ? y - 3.f : 0.f);
		seq->visible = any && seqOff(played());
		seq->box = Rect(Vec(8, head), Vec(box.size.x - 16, 34));
		const float top = head + (seq->visible ? 38.f : 0.f);
		drum->box = roll->box = Rect(Vec(8, top), box.size.minus(Vec(16, top + 6)));
		Widget::step();
	}
	Vec end;  // after the last button
	void draw(const DrawArgs& a) override {
		host::Item* i = H().find(played());
		if (!i) return text(a.vg, 16, 30, "Choose a machine on the left: its notes are here.", 16.f, hex(kText));
		if (block.empty()) text(a.vg, 14, 16, i->name, 17.f, i->color, NVG_ALIGN_LEFT, true, 156);
		else text(a.vg, 14, 9, i->name, 14.f, i->color, NVG_ALIGN_LEFT, true, 156), text(a.vg, 14, 24, block, 13.f, hex(kText), NVG_ALIGN_LEFT, false, 160);
		if (!waits.empty()) return text(a.vg, 16, 60, waits, 16.f, hex(kText)), Widget::draw(a);
		if (!drum->visible && !roll->visible) {
			std::string s = roll->why.empty() || !rolls(slug) ? i->name + " has no notes to write here." : i->name + ": " + roll->why + ".";
			if (slug == "Epine" || slug == "Liane") s = i->name + " builds its rhythm from its own rows: click them on its panel.";
			text(a.vg, 16, 60, s, 16.f, hex(kText));
			text(a.vg, 16, 84, "FORÊT, RACINE, SPORE, CANOPÉE, POLLEN, SOURCE, CHANT, ROSÉE, ATELIER, LISIÈRE and GRAINE have a grid.", 14.f, hex(kDim));
			return;
		}
		const Grid* q = g();
		text(a.vg, (less->box.getRight() + more->box.pos.x) / 2, less->box.pos.y + 13, string::f("Steps %d-%d", q->from + 1, std::min(q->from + q->span, q->length)), 14.f, hex(kText), NVG_ALIGN_CENTER);
		text(a.vg, (lenLess->box.getRight() + lenMore->box.pos.x) / 2, lenLess->box.pos.y + 13, q->bars().empty() ? string::f("%d steps", q->length) : string::f("%d steps = %s", q->length, q->bars().c_str()), 14.f, hex(kText), NVG_ALIGN_CENTER, false, 160);
		if (tl->visible) text(a.vg, (tl->box.getRight() + tr->box.pos.x) / 2, tl->box.pos.y + 13, roll->trackName, 14.f, hex(kText), NVG_ALIGN_CENTER, true, 116);
		const char* say = drum->visible ? "Click or drag: write, erase. Shift: soft. Wheel: how hard. Alt + drag: copy. Ctrl + drag: choose, then Del, Ctrl+C, Ctrl+V. Right click: the step, the sound."
		                                : "Click: a note, again: none. Drag it: move, its end: longer. Alt + drag: copy. Ctrl + drag: choose, then Del, Ctrl+C, Ctrl+V. Right click: the step.";
		if (roll->visible && roll->chords)
			say = roll->pen() ? "Click a row: the chord of that note, all at once. Click the chord: it goes. Drag it: the whole chord moves. NOTE: one note at a time."
			                  : "Click: a note; another row, same step: they sound together. Click a note: it goes. TRIAD to 9TH: a whole chord in one click. Drag its end: longer.";
		if (box.size.x - end.x > 160) text(a.vg, end.x, end.y + 13, say, 13.f, hex(kFaint), NVG_ALIGN_LEFT, false, box.size.x - end.x - 12);
		Widget::draw(a);
	}
};
NotesPage* page_ = nullptr;
}  // namespace

widget::Widget* createNotes() { return page_ = new NotesPage; }
bool notesCan(int64_t id) {
	host::Item* i = H().find(id);
	return i && (dynamic_cast<appcore::Drums*>(i->mw) || NotesPage::rolls(i->m->model->slug));
}
void notesShown(bool on) { open = on; }
std::string notesOf(int step) {
	if (!page_ || !page_->roll->visible || step < 1 || step > page_->roll->c.length) return "?";
	const ClipStep& s = page_->roll->c.step[step - 1];
	std::vector<int> n(s.note, s.note + (Roll::note(s) ? s.count : 0));
	std::sort(n.begin(), n.end());
	std::string out;
	for (int k : n) out += (out.empty() ? "" : " ") + noteName(k);
	return out.empty() ? "-" : out;
}

}  // namespace shell
