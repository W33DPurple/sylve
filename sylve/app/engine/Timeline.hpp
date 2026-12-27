#pragma once
// The arrangement as data: what was played, on a line of bars. Pure C++17
// (app/tests/arrange_check.cpp). UI thread only; the audio thread gets a copy
// (ArrangePlay.hpp).
//
// A lane is one setting (a machine's pattern, its mute, the scene of the rack,
// the tempo, any knob of a machine...): events at a tick, a value that holds until
// the next one, or goes to it in a line, bent or not.
// kNone = nothing asked from there: the rack is left as it is.
// Beside the lanes, the pieces of sound files on the audio tracks (AudioClips.hpp): what copies, moves, takes time out does it to both.
#include "AudioClips.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace arr {

enum Kind : uint8_t { SCENE = 0, TEMPO, MACRO, PATTERN, MUTE, SOLO, LEVEL, CONTROL, AUDIO, kKinds };  // AUDIO: no lane, a track for a Pick (audioRow)
constexpr float kNone = -1.f;
constexpr float kStop = -2.f;  // PATTERN: the machine is silent

constexpr int8_t kHold = -128;

struct Ev {
	int32_t t = 0;  // ticks from the start
	float v = 0.f;
	int8_t bend = kHold;  // how it goes to the next one: it does not (kHold), straight (0), slow then fast (> 0), fast then slow (< 0)
	bool operator==(const Ev& b) const { return t == b.t && v == b.v && bend == b.bend; }
};
/// A line leaves `a` for `b`.
inline bool goes(const Ev& a, const Ev& b) { return a.bend != kHold && a.v >= 0.f && b.v >= 0.f; }
inline float between(const Ev& a, const Ev& b, double t) {
	if (!goes(a, b) || b.t <= a.t) return a.v;
	float x = float(std::min(1.0, std::max(0.0, (t - a.t) / double(b.t - a.t))));
	if (a.bend) x = std::pow(x, std::exp2(a.bend / 33.f));
	return a.v + (b.v - a.v) * x;
}
/// The value at `t`, kNone before the first event.
inline float valueAt(const std::vector<Ev>& ev, double t) {
	auto it = std::upper_bound(ev.begin(), ev.end(), t, [](double x, const Ev& e) { return x < e.t; });
	if (it == ev.begin()) return kNone;
	const Ev& a = *std::prev(it);
	return it == ev.end() ? a.v : between(a, *it, t);
}
/// True when a line that moves passes at `t`: its value there.
inline bool slopeAt(const std::vector<Ev>& ev, double t, float& v) {
	auto it = std::upper_bound(ev.begin(), ev.end(), t, [](double x, const Ev& e) { return x < e.t; });
	if (it == ev.begin() || it == ev.end() || !goes(*std::prev(it), *it) || std::prev(it)->v == it->v) return false;
	return v = between(*std::prev(it), *it, t), true;
}
/// The event at `t` exactly, null = none.
inline const Ev* eventAt(const std::vector<Ev>& ev, int32_t t) {
	auto it = std::lower_bound(ev.begin(), ev.end(), t, [](const Ev& e, int32_t x) { return e.t < x; });
	return it != ev.end() && it->t == t ? &*it : nullptr;
}

struct Lane {
	Kind kind = SCENE;
	int64_t id = -1;   // the machine (PATTERN..CONTROL), the number of the macro
	std::string name;  // of the machine, for when it is no longer there
	std::vector<Ev> ev;
	int32_t key = -1;  // CONTROL: which of its settings (a core::ModTarget::autoId, a param of Rack: `how`)
	uint8_t how = 0;   // CONTROL: a core::MacroKind
	std::string what;  // CONTROL: its name
	bool is(Kind k, int64_t i, int32_t q = -1, uint8_t h = 0) const { return kind == k && id == i && (k != CONTROL || (key == q && how == h)); }
	bool is(const Lane& l) const { return is(l.kind, l.id, l.key, l.how); }
	/// The same setting, with nothing said.
	Lane bare() const { return {kind, id, name, {}, key, how, what}; }
	float at(double t) const { return valueAt(ev, t); }
	/// What it says from `a` on, `a` first (a line cut there goes on).
	void after(int32_t a, std::vector<Ev>& r) const {
		auto it = std::upper_bound(ev.begin(), ev.end(), a, [](int32_t x, const Ev& e) { return x < e.t; });
		if (it == ev.begin()) r.push_back({a, kNone});
		else {
			const Ev p = *std::prev(it);
			if (p.t == a || it == ev.end() || !goes(p, *it)) r.push_back({a, p.v, p.bend});
			else {
				r.push_back({a, between(p, *it, a), 0});
				for (int k = 1; p.bend && k < 8; k++)  // the end of a bent line is no such line: a few straight ones
					if (const int32_t t = a + int32_t(int64_t(it->t - a) * k / 8); t > r.back().t && t < it->t) r.push_back({t, between(p, *it, t), 0});
			}
		}
		r.insert(r.end(), it, ev.end());
	}
	/// What it says before `b`: a line cut there keeps its slope up to the tick before.
	void before(int32_t b, std::vector<Ev>& r) const {
		auto it = std::lower_bound(ev.begin(), ev.end(), b, [](const Ev& e, int32_t x) { return e.t < x; });
		r.insert(r.end(), ev.begin(), it);
		if (it == ev.begin() || it == ev.end() || !goes(*std::prev(it), *it)) return;
		if (b - 1 > r.back().t) r.push_back({b - 1, between(*std::prev(it), *it, b - 1), kHold});
		else r.back().bend = kHold;
	}
	/// An event at the end of the lane (recording): the same tick replaces.
	void push(int32_t t, float v) {
		while (!ev.empty() && ev.back().t >= t) ev.pop_back();
		if ((ev.empty() ? kNone : ev.back().v) != v) ev.push_back({t, v});
	}
	/// Events that change nothing go.
	void tidy() {
		size_t n = 0;
		Ev was{0, kNone};
		for (const Ev e : ev)
			if (e.v != was.v || (e.v >= 0.f && (e.bend != kHold || was.bend != kHold))) ev[n++] = e, was = e;
		ev.resize(n);
	}
	/// The steps a hand wrote from `a` on, one a tick: the fewest straight lines that stay within `e` of them.
	void smooth(int32_t a, float e) {
		size_t i = 0;
		while (i < ev.size() && ev[i].t < a) i++;
		if (ev.size() - i < 3) return;
		std::vector<Ev> p;
		for (size_t k = i; k < ev.size(); k++) {
			if (!p.empty() && ev[k].t - p.back().t > 6) p.push_back({ev[k].t - 1, p.back().v});  // it stood still, then went
			p.push_back(ev[k]);
		}
		std::vector<char> keep(p.size(), 0);
		std::vector<std::pair<size_t, size_t>> todo{{0, p.size() - 1}};
		while (!todo.empty()) {
			const auto [x, y] = todo.back();
			todo.pop_back(), keep[x] = keep[y] = 1;
			Ev from = p[x];
			from.bend = 0;
			size_t worst = 0;
			float most = e;
			const bool dead = p[x].v < 0.f || p[y].v < 0.f;
			for (size_t k = x + 1; k < y; k++)
				if (const float d = dead || p[k].v < 0.f ? 1e9f : std::fabs(p[k].v - between(from, p[y], p[k].t)); d > most) most = d, worst = k;
			if (worst) todo.push_back({x, worst}), todo.push_back({worst, y});
		}
		ev.resize(i);
		for (size_t k = 0; k < p.size(); k++)
			if (keep[k]) p[k].bend = 0, ev.push_back(p[k]);
		ev.back().bend = kHold;
	}
	/// [a, b) becomes `in` (its ticks from a); after b as before.
	void write(int32_t a, int32_t b, const std::vector<Ev>& in) {
		if (b <= a) return;
		std::vector<Ev> r;
		r.reserve(ev.size() + in.size() + 2);
		before(a, r);
		if (in.empty() || in.front().t > 0) r.push_back({a, kNone});
		for (const Ev& e : in) if (e.t >= 0 && e.t < b - a) r.push_back({a + e.t, e.v, e.bend});
		if (r.back().t >= a) r.back().bend = kHold;  // it does not go on to what follows
		after(b, r);
		ev = std::move(r);
		tidy();
	}
	/// [a, b), its ticks from a, what held at a first.
	std::vector<Ev> read(int32_t a, int32_t b) const {
		Lane cut;
		after(a, cut.ev);
		std::vector<Ev> r;
		cut.before(b, r);
		if (!r.empty() && r.front().v == kNone) r.erase(r.begin());
		for (Ev& e : r) e.t -= a;
		return r;
	}
	/// The time [a, b) taken out: what follows comes earlier.
	void close(int32_t a, int32_t b) {
		std::vector<Ev> r;
		before(a, r);
		const size_t n = r.size();
		after(b, r);
		for (size_t k = n; k < r.size(); k++) r[k].t -= b - a;
		ev = std::move(r);
		tidy();
	}
	/// `n` empty ticks put in at `a`.
	void open(int32_t a, int32_t n) {
		std::vector<Ev> r;
		before(a, r);
		r.push_back({a, kNone});
		const size_t k0 = r.size();
		after(a, r);
		for (size_t k = k0; k < r.size(); k++) r[k].t += n;
		ev = std::move(r);
		tidy();
	}
};

using Pick = std::function<bool(const Lane&)>;
/// An audio track, as a Pick is asked about it.
inline Lane audioRow(int track) { return {AUDIO, track, "", {}, -1, 0, ""}; }

struct Clip {
	int32_t len = 0;
	std::vector<Lane> lanes;
	AudioLanes audio;  // the tracks copied, and their pieces from 0
	explicit operator bool() const { return len > 0 && (!lanes.empty() || !audio.empty()); }
};

struct Song {
	int32_t bar = 96;  // ticks in a bar
	int32_t len = 0;
	int32_t loopA = 0, loopB = 0;  // a zone, on bar lines
	bool loop = false;
	std::vector<Lane> lanes;
	AudioLanes audio;

	bool empty() const { return len <= 0; }
	int bars() const { return (len + bar - 1) / bar; }
	size_t events() const {
		size_t n = 0;
		for (const Lane& l : lanes) n += l.ev.size();
		return n;
	}
	const Lane* find(Kind k, int64_t id, int32_t key = -1, uint8_t how = 0) const {
		for (const Lane& l : lanes) if (l.is(k, id, key, how)) return &l;
		return nullptr;
	}
	Lane& lane(const Lane& like) {
		for (Lane& l : lanes) if (l.is(like)) return l;
		lanes.push_back(like.bare());
		return lanes.back();
	}
	Lane& lane(Kind k, int64_t id, const std::string& name) {
		for (Lane& l : lanes) if (l.is(k, id)) return l;
		lanes.push_back({k, id, name, {}, -1, 0, ""});
		return lanes.back();
	}
	int32_t floorBar(int32_t t) const { return t < 0 ? 0 : t / bar * bar; }
	int32_t ceilBar(int32_t t) const { return t <= 0 ? 0 : (t + bar - 1) / bar * bar; }

	Clip copy(int32_t a, int32_t b, const Pick& sel) const {
		Clip c;
		if (b <= a) return c;
		c.len = b - a;
		for (const Lane& l : lanes)
			if (sel(l)) c.lanes.push_back(l.bare()), c.lanes.back().ev = l.read(a, b);
		for (int k = 0; k < kAudioTracks; k++) if (audio.tracks[k].on && sel(audioRow(k))) c.audio.tracks[k] = audio.tracks[k];
		c.audio.clips = audio.copy(a, b, [&](int k) { return c.audio.tracks[k].on; });
		return c;
	}
	void erase(int32_t a, int32_t b, const Pick& sel) {
		for (Lane& l : lanes) if (sel(l)) l.write(a, b, {});
		audio.erase(a, b, [&](int k) { return sel(audioRow(k)); });
	}
	void paste(int32_t t, const Clip& c) {
		if (!c || t < 0) return;
		for (const Lane& l : c.lanes) lane(l).write(t, t + c.len, l.ev);
		for (int k = 0; k < kAudioTracks; k++) if (c.audio.tracks[k].on && !audio.tracks[k].on) audio.tracks[k] = c.audio.tracks[k];
		audio.paste(t, c.len, c.audio.clips, [&](int k) { return c.audio.tracks[k].on; });
		len = std::max(len, t + c.len);
	}
	/// [a, b) of the lanes chosen goes to `to` (stays too when `keep`).
	void move(int32_t a, int32_t b, int32_t to, const Pick& sel, bool keep) {
		const Clip c = copy(a, b, sel);
		if (!keep) erase(a, b, sel);
		paste(std::max(0, to), c);
	}
	void paint(Kind k, int64_t id, const std::string& name, int32_t a, int32_t b, float v) { lane(k, id, name).write(a, b, {{0, v}}); }
	/// A piece of sound laid down; the song goes on to the bar it ends in.
	void put(const AudioClip& c) {
		audio.put(c);
		if (c.end() > len) len = ceilBar(c.end());
	}
	/// Bars taken out of every lane.
	void removeTime(int32_t a, int32_t b) {
		a = std::max(0, a), b = std::min(b, len);
		if (b <= a) return;
		for (Lane& l : lanes) l.close(a, b);
		audio.close(a, b);
		auto back = [&](int32_t& x) { x = x <= a ? x : x <= b ? a : x - (b - a); };
		back(loopA), back(loopB);
		if (loopB <= loopA) loop = false, loopA = loopB = 0;
		len -= b - a;
	}
	void insertTime(int32_t a, int32_t n) {
		if (n <= 0) return;
		a = std::max(0, std::min(a, len));
		for (Lane& l : lanes) l.open(a, n);
		audio.open(a, n);
		if (loopA >= a) loopA += n;
		if (loopB > a) loopB += n;
		len += n;
	}
	/// `c`, whole bars, after the end.
	void append(const Clip& c) { paste(ceilBar(len), c); }
	/// Lanes that say nothing go.
	void tidy() {
		lanes.erase(std::remove_if(lanes.begin(), lanes.end(), [](const Lane& l) { return l.ev.empty(); }), lanes.end());
	}
	/// The last tick anything is said at (what is saved of a take: an idle clock changes nothing).
	int32_t lastEvent() const {
		int32_t t = 0;
		for (const Lane& l : lanes) if (!l.ev.empty()) t = std::max(t, l.ev.back().t);
		return t;
	}
};

/// "96:3,120:-1": the ticks from the event before. "96:0.5~0": it goes to the next one, with that bend.
inline std::string toText(const std::vector<Ev>& ev) {
	std::string s;
	char b[48];
	int32_t was = 0;
	for (const Ev& e : ev) {
		std::snprintf(b, sizeof(b), "%s%d:%.5g", s.empty() ? "" : ",", int(e.t - was), double(e.v));
		s += b, was = e.t;
		if (e.bend != kHold) s += "~" + std::to_string(int(e.bend));
	}
	return s;
}
/// A text that is not one gives what was read before the fault.
inline std::vector<Ev> fromText(const char* p) {
	std::vector<Ev> r;
	int64_t t = 0;
	while (p && *p) {
		char* end = nullptr;
		const long d = std::strtol(p, &end, 10);
		if (end == p || *end != ':' || d < 0) break;
		p = end + 1;
		const float v = std::strtof(p, &end);
		if (end == p || !std::isfinite(v) || (d == 0 && !r.empty())) break;
		t += d;
		if (t > 100000000 || r.size() > 200000) break;
		r.push_back({int32_t(t), v});
		p = end;
		if (*p == '~') {
			const long k = std::strtol(p + 1, &end, 10);
			if (end == p + 1) break;
			r.back().bend = int8_t(std::max(-100L, std::min(100L, k)));
			p = end;
		}
		if (*p == ',') p++;
	}
	return r;
}

/// The take: what is played, always. Bounded: the oldest bars go.
struct Take {
	static constexpr size_t kMaxEvents = 20000;
	static constexpr int32_t kMinutes = 20;
	Song s;
	int64_t zero = 0;  // the clock's tick of its start
	bool on = false;   // the clock runs
	uint32_t serial = 0;   // one more at each start again from nothing
	int32_t gone = 0;      // ticks dropped at the front since then
	/// The clock starts (or was put elsewhere) at `tick`, `inBar` ticks after a bar line: a new bar of the take.
	void run(int64_t tick, int inBar, int bar) {
		if (s.bar != bar && s.len > 0) clear();
		s.bar = std::max(1, bar);
		const int32_t at = s.ceilBar(s.len);
		zero = tick - inBar - at;
		on = true;
	}
	void clear() {
		const int bar = s.bar;
		const int64_t now = zero + s.len;
		s = Song(), s.bar = bar;
		zero = now, gone = 0, serial++;
	}
	void set(Kind k, int64_t id, const std::string& name, int64_t tick, float v) { set(Lane{k, id, name, {}, -1, 0, ""}, tick, v); }
	void set(const Lane& like, int64_t tick, float v) {
		if (!on) return;
		const int32_t t = int32_t(std::max<int64_t>(0, tick - zero));
		s.lane(like).push(t, v);
		s.len = std::max(s.len, t + 1);
	}
	void reach(int64_t tick) {
		if (on && tick >= zero) s.len = std::max<int32_t>(s.len, int32_t(std::min<int64_t>(tick - zero + 1, 1 << 30)));
	}
	/// The oldest bars go when there is too much of it.
	void trim(float bpm) {
		const int32_t most = int32_t(kMinutes * std::max(20.f, bpm) * kBeat);
		while (s.len > most + 8 * s.bar || s.events() > kMaxEvents) {
			const int32_t n = std::min(s.floorBar(s.len), std::max<int32_t>(8, s.bars() / 16) * s.bar);
			if (n <= 0) return;
			s.removeTime(0, n);
			zero += n, gone += n;
		}
	}
};

}  // namespace arr
