// The arrangement without the rack: its edits, its text, a false rack played,
// kept, played back and compared. g++ -std=c++17 app/tests/arrange_check.cpp
#include "../engine/ArrangePlay.hpp"
#include <map>
#include <random>
using namespace arr;

static int bad = 0, done = 0;
static void check(bool ok, int line, const char* what) {
	done++;
	if (!ok) bad++, std::printf("FAUX ligne %d : %s\n", line, what);
}
#define OK(x) check(bool(x), __LINE__, #x)

/// Two machines, a mute, a tempo: patterns asked land on the bar line, a scene n asks pattern n of both.
struct Fake : Port {
	float pat[2] = {0, 0}, held[2] = {kNone, kNone}, mute = 0, bpm = 140, knob = 0.5f;  // the knob: of machine 1, a sound a pattern
	int writes = 0;
	bool halted = false;
	int scene = 0, sceneHeld = -1;
	bool running = false, chain = false;
	std::vector<int> asks;
	float read(const PlayLane& l) override { return l.kind == PATTERN ? pat[l.id] : l.kind == SCENE ? float(scene) : l.kind == MUTE ? mute : l.kind == CONTROL ? knob : bpm; }
	void set(const PlayLane& l, float v) override { (l.kind == MUTE ? mute : l.kind == CONTROL ? knob : bpm) = v, writes += l.kind == CONTROL; }
	float patternOf(const PlayLane& l) override { return pat[l.id]; }
	void halt() override { halted = true; }
	void askPattern(const PlayLane& l, float v, bool onBar) override { onBar && running ? held[l.id] = v : pat[l.id] = v; }
	void askScene(int n, bool onBar) override {
		for (int k = 0; k < 2; k++) onBar && running ? held[k] = float(n) : pat[k] = float(n);
		onBar && running ? sceneHeld = n : scene = n;
	}
	int waiting(const PlayLane& l) override { return held[l.id] >= 0 ? int(held[l.id]) : -1; }
	bool chains(const PlayLane&) override { return chain; }
	void plays(bool) override {}
	void run() override { running = true; }
	bool bar() {
		for (int k = 0; k < 2; k++) if (held[k] != kNone) knob = k && held[k] != pat[k] ? 0.9f : knob, pat[k] = held[k], held[k] = kNone;
		if (sceneHeld < 0) return false;
		scene = sceneHeld, sceneHeld = -1;
		return true;
	}
};
struct Bench {
	Fake f;
	Player p;
	std::unique_ptr<PlayLane[]> lanes;
	Take take;
	int64_t tick = -1;
	void load(const Song& s) {
		lanes.reset(new PlayLane[s.lanes.size() + 1]);
		p.count = 0, p.lanes = &lanes;
		for (const Lane& l : s.lanes) lanes[p.count].kind = l.kind, lanes[p.count].id = l.id, lanes[p.count].key = l.key, lanes[p.count].lines = true, lanes[p.count++].ev = l.ev;
		p.len = s.len, p.loop = s.loop, p.loopA = s.loopA, p.loopB = s.loopB;
	}
	void start() { f.running = true, tick = -1, take.run(0, 0, 96); }
	void step(const std::function<void()>& hand = nullptr) {
		tick++;
		p.advance(tick, int(tick % 96), 96, f);
		const bool landed = tick % 96 == 0 && f.bar();
		if (hand) hand();
		p.observe(landed, f);
		take.set(SCENE, -1, "", tick, float(f.scene));
		for (int k = 0; k < 2; k++) take.set(PATTERN, k, "", tick, f.pat[k]);
		take.set(MUTE, 0, "", tick, f.mute), take.set(TEMPO, -1, "", tick, f.bpm);
	}
	PlayLane& lane(Kind k, int64_t id) { for (int i = 0; i < p.count; i++) if (lanes[i].kind == k && lanes[i].id == id) return lanes[i]; return lanes[0]; }
};
static std::string say(const Song& s, int32_t a, int32_t b) {
	std::string r;
	for (Kind k : {SCENE, PATTERN, MUTE, TEMPO})
		for (int64_t id = -1; id < 2; id++)
			if (const Lane* l = s.find(k, id)) {
				Lane q = *l;
				q.ev = l->read(a, b);
				r += toText(q.ev) + " / ";
			}
	return r;
}

int main() {
	const Pick all = [](const Lane&) { return true; };
	{  // edits
		Song s;
		s.len = 960;
		Lane& a = s.lane(PATTERN, 1, "A");
		a.ev = {{0, 0}, {192, 1}, {384, 2}};
		s.lane(SCENE, -1, "").ev = {{0, 0}, {384, 3}};
		const Song was = s;
		s.move(192, 384, 576, [](const Lane& l) { return l.kind == PATTERN; }, false);
		OK(toText(s.find(PATTERN, 1)->ev) == "0:0,192:-1,192:2,192:1,192:2");
		OK(toText(s.find(SCENE, -1)->ev) == "0:0,384:3");
		s = was, s.move(192, 384, 960, all, true);
		OK(s.len == 1152 && s.find(PATTERN, 1)->at(1000) == 1.f && s.find(SCENE, -1)->at(1000) == 0.f && s.find(PATTERN, 1)->at(200) == 1.f);
		s = was, s.move(192, 384, 96, all, false);  // over itself
		OK(toText(s.find(PATTERN, 1)->ev) == "0:0,96:1,192:-1,96:2");
		s = was, s.loopA = 384, s.loopB = 576, s.loop = true, s.removeTime(192, 384);
		OK(s.len == 768 && s.loopA == 192 && s.loopB == 384 && toText(s.find(PATTERN, 1)->ev) == "0:0,192:2");
		s.insertTime(192, 192);
		OK(s.len == 960 && toText(s.find(PATTERN, 1)->ev) == "0:0,192:-1,192:2");
		s = was, s.removeTime(100, 200), s.erase(0, 960, all);
		OK(s.find(PATTERN, 1)->ev.empty() || s.find(PATTERN, 1)->at(500) == kNone);
		s = was, s.paint(PATTERN, 1, "A", 96, 120, kStop);
		OK(toText(s.find(PATTERN, 1)->ev) == "0:0,96:-2,24:0,72:1,192:2");
		s = was, s.append(was.copy(0, 192, all));
		OK(s.len == 1152 && s.find(SCENE, -1)->at(960) == 0.f);
	}
	{  // a block cut in two: two blocks of the same pattern, that stay two
		Song s;
		s.len = 768;
		s.lane(PATTERN, 1, "A").ev = {{0, 1}, {384, 2}};
		const Lane& l = *s.find(PATTERN, 1);
		OK(s.cut(192, all) && l.ev.size() == 3 && l.ev[1].v == 1.f && l.ev[1].bend == kCut && l.at(200) == 1.f && l.at(300) == 1.f);
		OK(!s.cut(192, all) && !s.cut(384, all) && !s.cut(0, all) && !s.cut(768, all));
		s.lane(PATTERN, 1, "A").tidy();
		OK(l.ev.size() == 3 && toText(l.ev) == "0:1,192:1,192:2");
		const Song was = s;
		s.move(192, 384, 384, all, true);  // the second one again after itself: its own block, the end goes
		OK(toText(l.ev) == "0:1,192:1,192:1,192:2" || toText(l.ev) == "0:1,192:1,192:1");
		s = was, s.paint(PATTERN, 1, "A", 192, 384, 5);
		OK(toText(s.find(PATTERN, 1)->ev) == "0:1,192:5,192:2");
		s = was, s.removeTime(200, 300);  // bars out of the second one: no third
		OK(s.find(PATTERN, 1)->ev.size() == 3);
		s = was, s.paint(PATTERN, 1, "A", 96, 384, 1);  // the first one pulled over it: one again
		OK(s.find(PATTERN, 1)->ev.size() == 2);
	}
	{  // the text
		OK(toText(fromText("0:1,96:-2,1:0.5")) == "0:1,96:-2,1:0.5");
		OK(fromText("0:1,96:x").size() == 1 && fromText("abc").empty() && fromText("").empty() && fromText(nullptr).empty() && fromText("-5:1").empty() && fromText("0:nan").empty());
	}
	{  // edits at random: ordered, nothing said twice, never past what was copied
		std::mt19937 g(5);
		auto r = [&](int n) { return int32_t(g() % uint32_t(n)); };
		Song s;
		s.len = 96 * 16;
		for (int k = 0; k < 20000; k++) {
			const int32_t a = r(20) * 48, b = a + (1 + r(6)) * 48;
			switch (r(6)) {
				case 0: s.paint(PATTERN, r(4), "", a, b, float(r(8))); break;
				case 1: s.move(a, b, r(24) * 48, [&](const Lane& l) { return l.id % 2 == 0; }, r(2)); break;
				case 2: s.removeTime(a, b); break;
				case 3: s.insertTime(a, 96); break;
				case 4: s.erase(a, b, all); break;
				case 5: s.paste(a, s.copy(b, b + 96, all)); break;
			}
			if (s.len > 96 * 64) s.removeTime(0, 96 * 40);
			for (const Lane& l : s.lanes)
				for (size_t i = 1; i < l.ev.size(); i++)
					if (l.ev[i].t <= l.ev[i - 1].t || l.ev[i].v == l.ev[i - 1].v) { OK(!"ordre"); k = 1 << 30; }
		}
		done++;
	}
	{  // lines: cut, moved, opened, closed, they say the same at every tick
		Lane l;
		l.kind = CONTROL, l.id = 1, l.key = 7;
		l.ev = {{0, 0.2f, 0}, {96, 1.f, 50}, {192, 0.f, kHold}, {300, 0.4f, -70}, {500, 0.8f, kHold}, {600, kNone}};
		OK(l.at(48) > 0.59f && l.at(48) < 0.61f && l.at(200) == 0.f && l.at(700) == kNone);
		OK(fromText(toText(l.ev).c_str()) == l.ev && toText(l.ev) == "0:0.2~0,96:1~50,96:0,108:0.4~-70,200:0.8,100:-1");
		float worst = 0.f;
		auto near = [&](float a, float b) { worst = std::max(worst, std::fabs(a - b)); };
		for (int a = 0; a < 640; a += 13)
			for (int n : {1, 2, 50, 96, 311}) {
				Lane q = l, c = l.bare(), o = l, w = l;
				c.ev = l.read(a, a + n);
				for (int t = 0; t < n; t++) near(c.at(t), l.at(a + t));
				q.close(a, a + n), o.open(a, n);
				w.write(a, a + n, {{0, 0.5f, 0}});
				for (int t = 0; t < 800; t++) {
					near(q.at(t), l.at(t < a ? t : t + n));
					near(o.at(t), t < a ? l.at(t) : t < a + n ? kNone : l.at(t - n));
					near(w.at(t), t >= a && t < a + n ? 0.5f : l.at(t));
				}
				for (const Lane* x : {&c, &q, &o, &w})
					for (size_t i = 1; i < x->ev.size(); i++) if (x->ev[i].t <= x->ev[i - 1].t) OK(!"ordre");
			}
		OK(worst < 0.06f);  // a bent line cut: a few straight ones
		std::printf("  lignes coupées : écart au pire %.3f\n", worst);
	}
	{  // a knob turned for ten seconds: a few points, within a half per cent
		Lane l;
		l.kind = CONTROL;
		l.push(10, 0.3f);
		for (int t = 100; t < 660; t++) l.push(t, 0.3f + 0.25f * float(std::sin((t - 100) * 0.011)));
		l.push(900, 0.1f);
		const Lane was = l;
		l.smooth(100, 0.004f);
		float worst = 0.f;
		for (int t = 0; t < 1000; t++) worst = std::max(worst, std::fabs(l.at(t) - was.at(t)));
		std::printf("  bouton tourné : %d valeurs, %d points, écart %.4f\n", int(was.ev.size()), int(l.ev.size()), worst);
		OK(l.ev.size() < 40 && worst < 0.0045f && l.ev.front().bend == kHold && l.ev.back().bend == kHold);
	}
	{  // played: the line goes on between the ticks, a pattern's sound does not take the knob, a hand does
		Song s;
		s.len = 96 * 6;
		s.lane(PATTERN, 1, "A").ev = {{0, 0}, {96 * 2, 3}};
		Lane k;
		k.kind = CONTROL, k.id = 1, k.key = 7;
		s.lane(k).ev = {{0, 0.f, 0}, {96 * 4, 1.f, kHold}};
		Bench b;
		b.load(s), b.p.stops = true, b.p.play(0, false, b.f);
		while (!b.f.running) b.p.idle(b.f);
		b.start();
		PlayLane& l = b.lane(CONTROL, 1);
		float worst = 0.f;
		while (b.tick < 96 * 3) {
			b.step();
			if (b.tick % 96 > 14 || b.tick < 96) worst = std::max(worst, std::fabs(b.f.knob - b.tick / 384.f));
			b.p.glide(0.5, b.f), worst = std::max(worst, std::fabs(b.f.knob - (b.tick + 0.5f) / 384.f));
		}
		OK(worst < 1e-4f && !l.hand && b.f.pat[1] == 3);
		b.f.knob = 0.1f, b.step();
		OK(l.hand);
		const int n = b.f.writes;
		b.p.glide(0.7, b.f), b.step(), b.p.glide(0.7, b.f);
		OK(b.f.writes == n && b.f.knob == 0.1f);
		b.p.resume(b.f), OK(std::fabs(b.f.knob - valueAt(s.find(CONTROL, 1, 7)->ev, b.p.pos())) < 1e-4f);
		b.step(), b.p.touched(1, 7, 0), b.p.glide(0.3, b.f), b.step();
		OK(!l.hand);  // a finger that moves nothing
		b.p.touched(1, 7, 0), b.f.knob += 0.0004f, b.p.glide(0.3, b.f);
		OK(l.hand && b.p.says(l) == kNone);  // the least notch
		b.p.resume(b.f), b.step();
		OK(!l.hand && b.p.says(l) >= 0.f);
		while (b.p.on()) b.step();
		OK(b.f.halted && b.tick == 96 * 6 - 1);
	}
	Song first;
	{  // played by hand, kept
		Bench b;
		b.start();
		while (b.tick < 96 * 12 - 1)
			b.step([&] {
				const int t = int(b.tick);
				if (t == 96 * 2 - 40) b.f.askScene(1, true);
				if (t == 96 * 3 + 10) b.f.mute = 1;
				if (t == 96 * 4) b.f.mute = 0;
				if (t == 96 * 5 - 5) b.f.held[1] = 6;
				if (t == 96 * 6 + 7) b.f.bpm = 151.5f;
				if (t == 96 * 7 - 9) b.f.askScene(3, true);
				if (t == 96 * 9 - 20) b.f.held[0] = kStop;
			});
		first = b.take.s;
		OK(first.len == 96 * 12 && first.find(SCENE, -1)->at(96 * 2) == 1.f && first.find(SCENE, -1)->at(96 * 2 - 1) == 0.f);
	}
	{  // from the start, the clock stopped: the same, to the tick
		Bench b;
		b.f.pat[0] = 5, b.f.mute = 1, b.f.scene = 4;
		b.load(first), b.p.play(0, false, b.f);
		for (int k = 0; k < 100 && !b.f.running; k++) b.p.idle(b.f);
		OK(b.f.running);
		b.start();
		while (b.tick < 96 * 12 - 1) b.step();
		OK(say(b.take.s, 0, 96 * 12) == say(first, 0, 96 * 12));
		if (say(b.take.s, 0, 96 * 12) != say(first, 0, 96 * 12)) std::printf("  %s\n  %s\n", say(first, 0, 96 * 12).c_str(), say(b.take.s, 0, 96 * 12).c_str());
		for (int i = 0; i < b.p.count; i++) OK(!b.lanes[i].hand);
		b.step();
		OK(b.p.ended && !b.p.on());
	}
	{  // from bar 5 while the clock runs: on the next bar line, all that holds there
		Bench b;
		b.load(first), b.start();
		for (int k = 0; k < 150; k++) b.step();
		b.p.play(96 * 5, true, b.f);
		while (b.tick < 96 * 9 - 1) b.step();
		OK(say(b.take.s, 96 * 2, 96 * 9) == say(first, 96 * 5, 96 * 12));
		if (say(b.take.s, 96 * 2, 96 * 9) != say(first, 96 * 5, 96 * 12)) std::printf("  %s\n  %s\n", say(first, 96 * 5, 96 * 12).c_str(), say(b.take.s, 96 * 2, 96 * 9).c_str());
	}
	{  // a zone turns
		Bench b;
		Song s = first;
		s.loop = true, s.loopA = 96 * 4, s.loopB = 96 * 7;
		b.load(s), b.f.running = true, b.start(), b.p.play(96 * 3, true, b.f);
		while (b.tick < 96 * 11 - 1) b.step();  // [0, 1) before, 1 = bar 3, 2-4 the zone, 5-7 again
		OK(b.p.mode == Player::ON);
		const int64_t s0 = b.p.pos();
		OK(s0 >= s.loopA && s0 < s.loopB);
		OK(say(b.take.s, 96 * 5, 96 * 8) == say(b.take.s, 96 * 8, 96 * 11));
	}
	{  // the hand, then "Reprendre"
		Bench b;
		b.load(first), b.p.play(0, false, b.f);
		while (!b.f.running) b.p.idle(b.f);
		b.start();
		while (b.tick < 96 * 11) b.step([&] {
			if (b.tick == 96 * 2 + 5) b.f.mute = 1;
			if (b.tick == 96 * 5 + 50) OK(b.lane(MUTE, 0).hand && b.f.mute == 1 && !b.lane(PATTERN, 0).hand), b.p.resume(b.f), OK(b.f.mute == 0);
			if (b.tick == 96 * 7 + 20) b.f.askScene(2, true);
			if (b.tick == 96 * 8 + 5) OK(b.lane(SCENE, -1).hand && b.lane(PATTERN, 0).hand && b.f.scene == 2), b.p.resume(b.f);
			if (b.tick == 96 * 9 + 5) OK(b.f.scene == 3 && b.f.pat[0] == kStop && b.f.pat[1] == 3);
		});
	}
	{  // the parts of the song: named, moved with their bars, copied, taken out
		Song s;
		s.len = 96 * 12;
		for (int k = 0; k < 3; k++) s.paint(PATTERN, 1, "", 96 * 4 * k, 96 * 4 * (k + 1), float(k));
		s.part(0, "INTRO"), s.part(96 * 4, "BUILD"), s.part(96 * 8, "DROP");
		auto says = [&] { std::string r; for (const Part& p : s.parts) r += p.name + std::to_string(p.t / 96) + " "; return r; };
		OK(s.partAt(96 * 5) == 1 && s.partEnd(1) == 96 * 8 && s.partEnd(2) == 96 * 12);
		Song t = s;
		OK(s.moveBars(96 * 8, 96 * 12, 96 * 4, false) == 96 * 4);
		OK(says() == "INTRO0 DROP4 BUILD8 " && s.len == 96 * 12 && s.find(PATTERN, 1)->at(96 * 5) == 2.f && s.find(PATTERN, 1)->at(96 * 9) == 1.f);
		s = t, OK(s.moveBars(0, 96 * 4, 96 * 12, false) == 96 * 8 && says() == "BUILD0 DROP4 INTRO8 " && s.len == 96 * 12);
		s = t, OK(s.moveBars(96 * 4, 96 * 8, 96 * 8, true) == 96 * 8 && says() == "INTRO0 BUILD4 BUILD8 DROP12 " && s.len == 96 * 16 && s.find(PATTERN, 1)->at(96 * 13) == 2.f);
		s = t, s.moveBars(96 * 8, 96 * 10, 96 * 2, false);
		OK(says() == "INTRO0 DROP2 INTRO4 BUILD6 DROP10 ");
		s = t, s.removeTime(96 * 2, 96 * 9), OK(says() == "INTRO0 DROP2 " && s.len == 96 * 5);
		s = t, s.insertTime(96 * 4, 96 * 2), OK(says() == "INTRO0 BUILD6 DROP10 ");
		s.part(96 * 6, ""), OK(says() == "INTRO0 DROP10 ");
	}
	{  // a hand a little late put on the lines; what a passage played again changes
		Lane l;
		l.ev = {{0, 0.f}, {101, 1.f}, {190, 0.f}, {194, 1.f}, {400, 0.f}};
		l.onLines(0, 384, 96);
		OK(toText(l.ev) == "0:0,96:1,304:0");
		Lane was, now;
		was.ev = {{0, 0.f}, {96, 1.f}};
		now.ev = {{0, 0.f}, {97, 1.f}};
		OK(!was.other(now, 0, 192, 0.02f));
		now.ev = {{0, 0.f}, {60, 1.f}};
		OK(was.other(now, 0, 192, 0.02f) && !was.other(now, 0, 48, 0.02f));
		was.ev = {{96, 0.f}}, now.ev = {{0, 0.f}, {24, 1.f}, {72, 0.f}};
		OK(was.other(now, 0, 192, 0.02f));  // played before the first word of the old line
		now.ev = {{0, 0.f}, {60, 1.f}};
		OK(!Lane().other(Lane{MUTE, 1, "", {{0, 1.f}}, -1, 0, ""}, 0, 192, 0.02f) && Lane().other(now, 0, 192, 0.02f));
	}
	{  // the take stays bounded
		Take t;
		t.run(0, 0, 96);
		for (int k = 0; k < 400000; k++) { t.set(LEVEL, 1, "", k, float(k % 100)); if (k % 40 == 0) t.trim(140.f); }
		t.trim(140.f);
		OK(t.s.events() <= Take::kMaxEvents && t.s.len <= 20 * 140 * 24 + 9 * 96 && t.zero + t.s.len == 400000 && t.gone % 96 == 0);
		OK(t.s.find(LEVEL, 1)->at(t.s.len - 1) == 99.f);
	}
	std::printf("arrangement : %d vérifications, %d fausses\n", done, bad);
	return bad != 0;
}
