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
constexpr int8_t kCut = -127;  // SCENE, PATTERN: held too, and a block of its own starts there, even with the pattern of the one before

struct Ev {
	int32_t t = 0;  // ticks from the start
	float v = 0.f;
	int8_t bend = kHold;  // how it goes to the next one: it does not (kHold, kCut), straight (0), slow then fast (> 0), fast then slow (< 0)
	bool operator==(const Ev& b) const { return t == b.t && v == b.v && bend == b.bend; }
};
/// A line leaves `a` for `b`.
inline bool goes(const Ev& a, const Ev& b) { return a.bend > kCut && a.v >= 0.f && b.v >= 0.f; }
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
			if (p.t == a || it == ev.end() || !goes(p, *it)) r.push_back({a, p.v, p.t < a && p.bend == kCut ? kHold : p.bend});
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
			if (e.v != was.v || (e.v >= 0.f && (e.bend != kHold || was.bend > kCut))) ev[n++] = e, was = e;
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
		if (r.back().t >= a && r.back().bend > kCut) r.back().bend = kHold;  // it does not go on to what follows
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
	/// Two blocks from `t` on where there was one, the same pattern in both. False: nothing held there, or they are two already.
	bool cut(int32_t t) {
		auto it = std::lower_bound(ev.begin(), ev.end(), t, [](const Ev& e, int32_t x) { return e.t < x; });
		if (it == ev.begin() || std::prev(it)->v < 0.f) return false;
		if (it != ev.end() && it->t == t) return false;
		const float v = std::prev(it)->v;
		ev.insert(it, {t, v, kCut});
		return true;
	}
	/// The changes in [a, b) put on the nearest line of `u` ticks; two on the same one: the last.
	void onLines(int32_t a, int32_t b, int32_t u) {
		std::vector<Ev> r;
		for (Ev e : ev) {
			if (e.t >= a && e.t < b && u > 1)
				if (const int32_t q = (e.t + u / 2) / u * u; q >= a && q < b) e.t = q;  // a line out of the zone: it stays, what is there is not its
			while (!r.empty() && r.back().t >= e.t) r.pop_back();
			r.push_back(e);
		}
		ev = std::move(r);
		tidy();
	}
	/// Another thing is said than `now` over [a, a + n): more than `e` away, and not only a tick late.
	/// Where this one says nothing, a value that stays is not another thing.
	bool other(const Lane& now, int32_t a, int32_t n, float e) const {
		bool any = false;
		float rests = kNone;  // where it was as this one stopped speaking
		float first = kNone;  // where it was before this one said a word
		for (int32_t t = 2; t + 2 < n; t += 3) {
			const float v = now.at(t);
			if (v == kNone) continue;
			if (at(a + t) == kNone) {
				if (any ? std::fabs(v - rests) > e : first != kNone && std::fabs(v - first) > e) return true;
				if (first == kNone) first = v;
				continue;
			}
			any = true, rests = v;
			bool far = true;
			for (const int32_t d : {-2, 0, 2}) far &= std::fabs(at(a + t + d) - v) > e;
			if (far) return true;
		}
		return !any && now.ev.size() > 1;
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

/// A part of the song, "DROP": from its tick, a bar line, to the next one's.
struct Part {
	int32_t t = 0;
	std::string name;
	bool operator==(const Part& b) const { return t == b.t && name == b.name; }
};

struct Song {
	int32_t bar = 96;  // ticks in a bar
	int32_t len = 0;
	int32_t loopA = 0, loopB = 0;  // a zone, on bar lines
	bool loop = false;
	std::vector<Lane> lanes;
	AudioLanes audio;
	std::vector<Part> parts;  // in order, one a tick at most; what is before the first one has no name

	bool empty() const { return len <= 0; }
	/// The part `t` is in, -1: before the first.
	int partAt(int32_t t) const {
		int n = -1;
		for (const Part& p : parts) n += p.t <= t;
		return n;
	}
	int32_t partEnd(int i) const { return i + 1 < int(parts.size()) ? parts[size_t(i) + 1].t : std::max(ceilBar(len), i >= 0 && i < int(parts.size()) ? parts[size_t(i)].t + bar : 0); }
	/// A part from `t` on, or the name of the one that starts there. "": it is one with the part before.
	void part(int32_t t, const std::string& name) {
		auto it = std::lower_bound(parts.begin(), parts.end(), t, [](const Part& p, int32_t x) { return p.t < x; });
		const bool there = it != parts.end() && it->t == t;
		if (name.empty()) { if (there) parts.erase(it); }
		else if (there) it->name = name;
		else parts.insert(it, {t, name});
	}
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
	/// The blocks chosen cut in two at `t`. False: there was none to cut.
	bool cut(int32_t t, const Pick& sel) {
		bool any = false;
		if (t > 0 && t < len)
			for (Lane& l : lanes) if ((l.kind == SCENE || l.kind == PATTERN) && sel(l)) any |= l.cut(t);
		return any;
	}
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
		std::vector<Part> r;
		for (size_t i = 0; i < parts.size(); i++) {
			const int32_t t = parts[i].t, e = partEnd(int(i));
			if (t >= a && e <= b && t < b) continue;  // gone with its bars
			const int32_t to = t < a ? t : t < b ? a : t - (b - a);
			if (!r.empty() && r.back().t == to) r.pop_back();
			r.push_back({to, parts[i].name});
		}
		parts = std::move(r);
		len -= b - a;
	}
	void insertTime(int32_t a, int32_t n) {
		if (n <= 0) return;
		a = std::max(0, std::min(a, len));
		for (Lane& l : lanes) l.open(a, n);
		audio.open(a, n);
		if (loopA >= a) loopA += n;
		if (loopB > a) loopB += n;
		for (Part& p : parts) if (p.t >= a) p.t += n;
		len += n;
	}
	/// The bars [a, b) of every track, their parts with them, go before what is at `to`; `keep`: they stay where they are too.
	/// Gives back where they start now.
	int32_t moveBars(int32_t a, int32_t b, int32_t to, bool keep) {
		len = ceilBar(len), a = std::max(0, a), b = std::min(b, len), to = std::max(0, std::min(to, len));
		if (b <= a || (!keep && to >= a && to <= b)) return a;
		const int32_t n = b - a;
		const Clip c = copy(a, b, [](const Lane&) { return true; });
		std::vector<Part> in;
		if (const int i = partAt(a); i >= 0 && parts[size_t(i)].t < a) in.push_back({0, parts[size_t(i)].name});
		for (const Part& p : parts) if (p.t >= a && p.t < b) in.push_back({p.t - a, p.name});
		const auto split = [&](int32_t t) { cut(t, [](const Lane&) { return true; }); };  // a block that went on over there is two
		if (!keep) {
			removeTime(a, b), split(a);
			if (to > a) to -= n;
		}
		const int at = partAt(to);
		const std::string rest = at >= 0 && parts[size_t(at)].t < to && to < len ? parts[size_t(at)].name : "";
		insertTime(to, n), paste(to, c);
		if (!rest.empty()) part(to + n, rest);
		for (const Part& p : in) part(to + p.t, p.name);
		split(to), split(to + n);
		return to;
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
		if (e.bend > kCut) s += "~" + std::to_string(int(e.bend));  // a cut is saved beside (Arrangement.cpp): an older Sylve reads the same song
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
