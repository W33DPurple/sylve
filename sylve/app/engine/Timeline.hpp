#pragma once
// The arrangement as data: what was played, on a line of bars. Pure C++17
// (app/tests/arrange_check.cpp). UI thread only; the audio thread gets a copy
// (ArrangePlay.hpp).
//
// A lane is one setting (a machine's pattern, its mute, the scene of the rack,
// the tempo...): events at a tick, a value that holds until the next one.
// kNone = nothing asked from there: the rack is left as it is.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace arr {

enum Kind : uint8_t { SCENE = 0, TEMPO, MACRO, PATTERN, MUTE, SOLO, LEVEL, kKinds };  // saved: new ones at the end
constexpr float kNone = -1.f;
constexpr float kStop = -2.f;  // PATTERN: the machine is silent
constexpr int kBeat = 24;      // ticks (core::kPPQN)

struct Ev {
	int32_t t = 0;  // ticks from the start
	float v = 0.f;
	bool operator==(const Ev& b) const { return t == b.t && v == b.v; }
};
/// The value at `t`, kNone before the first event.
inline float valueAt(const std::vector<Ev>& ev, int32_t t) {
	auto it = std::upper_bound(ev.begin(), ev.end(), t, [](int32_t x, const Ev& e) { return x < e.t; });
	return it == ev.begin() ? kNone : std::prev(it)->v;
}
/// The event at `t` exactly, null = none.
inline const Ev* eventAt(const std::vector<Ev>& ev, int32_t t) {
	auto it = std::lower_bound(ev.begin(), ev.end(), t, [](const Ev& e, int32_t x) { return e.t < x; });
	return it != ev.end() && it->t == t ? &*it : nullptr;
}

struct Lane {
	Kind kind = SCENE;
	int64_t id = -1;   // the machine (PATTERN..LEVEL), the number of the macro
	std::string name;  // of the machine, for when it is no longer there
	std::vector<Ev> ev;
	bool is(Kind k, int64_t i) const { return kind == k && id == i; }
	float at(int32_t t) const { return valueAt(ev, t); }
	/// An event at the end of the lane (recording): the same tick replaces.
	void push(int32_t t, float v) {
		while (!ev.empty() && ev.back().t >= t) ev.pop_back();
		if ((ev.empty() ? kNone : ev.back().v) != v) ev.push_back({t, v});
	}
	/// Events that change nothing go.
	void tidy() {
		size_t n = 0;
		float v = kNone;
		for (const Ev& e : ev)
			if (e.v != v) ev[n++] = e, v = e.v;
		ev.resize(n);
	}
	/// [a, b) becomes `in` (its ticks from a); after b as before.
	void write(int32_t a, int32_t b, const std::vector<Ev>& in) {
		if (b <= a) return;
		const float after = at(b);
		std::vector<Ev> r;
		r.reserve(ev.size() + in.size() + 2);
		for (const Ev& e : ev) if (e.t < a) r.push_back(e);
		if (in.empty() || in.front().t > 0) r.push_back({a, kNone});
		for (const Ev& e : in) if (e.t >= 0 && e.t < b - a) r.push_back({a + e.t, e.v});
		r.push_back({b, after});
		for (const Ev& e : ev) if (e.t > b) r.push_back(e);
		ev = std::move(r);
		tidy();
	}
	/// [a, b), its ticks from a, what held at a first.
	std::vector<Ev> read(int32_t a, int32_t b) const {
		std::vector<Ev> r;
		if (at(a) != kNone) r.push_back({0, at(a)});
		for (const Ev& e : ev) if (e.t > a && e.t < b) r.push_back({e.t - a, e.v});
		return r;
	}
	/// The time [a, b) taken out: what follows comes earlier.
	void close(int32_t a, int32_t b) {
		const float after = at(b);
		std::vector<Ev> r;
		for (const Ev& e : ev) if (e.t < a) r.push_back(e);
		r.push_back({a, after});
		for (const Ev& e : ev) if (e.t > b) r.push_back({e.t - (b - a), e.v});
		ev = std::move(r);
		tidy();
	}
	/// `n` empty ticks put in at `a`.
	void open(int32_t a, int32_t n) {
		const float now = at(a);
		std::vector<Ev> r;
		for (const Ev& e : ev) if (e.t < a) r.push_back(e);
		r.push_back({a, kNone}), r.push_back({a + n, now});
		for (const Ev& e : ev) if (e.t > a) r.push_back({e.t + n, e.v});
		ev = std::move(r);
		tidy();
	}
};

using Pick = std::function<bool(const Lane&)>;

struct Clip {
	int32_t len = 0;
	std::vector<Lane> lanes;
	explicit operator bool() const { return len > 0 && !lanes.empty(); }
};

struct Song {
	int32_t bar = 96;  // ticks in a bar
	int32_t len = 0;
	int32_t loopA = 0, loopB = 0;  // a zone, on bar lines
	bool loop = false;
	std::vector<Lane> lanes;

	bool empty() const { return len <= 0; }
	int bars() const { return (len + bar - 1) / bar; }
	size_t events() const {
		size_t n = 0;
		for (const Lane& l : lanes) n += l.ev.size();
		return n;
	}
	const Lane* find(Kind k, int64_t id) const {
		for (const Lane& l : lanes) if (l.is(k, id)) return &l;
		return nullptr;
	}
	Lane& lane(Kind k, int64_t id, const std::string& name) {
		for (Lane& l : lanes) if (l.is(k, id)) return l;
		lanes.push_back({k, id, name, {}});
		return lanes.back();
	}
	int32_t floorBar(int32_t t) const { return t < 0 ? 0 : t / bar * bar; }
	int32_t ceilBar(int32_t t) const { return t <= 0 ? 0 : (t + bar - 1) / bar * bar; }

	Clip copy(int32_t a, int32_t b, const Pick& sel) const {
		Clip c;
		if (b <= a) return c;
		c.len = b - a;
		for (const Lane& l : lanes)
			if (sel(l)) c.lanes.push_back({l.kind, l.id, l.name, l.read(a, b)});
		return c;
	}
	void erase(int32_t a, int32_t b, const Pick& sel) {
		for (Lane& l : lanes) if (sel(l)) l.write(a, b, {});
	}
	void paste(int32_t t, const Clip& c) {
		if (!c || t < 0) return;
		for (const Lane& l : c.lanes) lane(l.kind, l.id, l.name).write(t, t + c.len, l.ev);
		len = std::max(len, t + c.len);
	}
	/// [a, b) of the lanes chosen goes to `to` (stays too when `keep`).
	void move(int32_t a, int32_t b, int32_t to, const Pick& sel, bool keep) {
		const Clip c = copy(a, b, sel);
		if (!keep) erase(a, b, sel);
		paste(std::max(0, to), c);
	}
	void paint(Kind k, int64_t id, const std::string& name, int32_t a, int32_t b, float v) { lane(k, id, name).write(a, b, {{0, v}}); }
	/// Bars taken out of every lane.
	void removeTime(int32_t a, int32_t b) {
		a = std::max(0, a), b = std::min(b, len);
		if (b <= a) return;
		for (Lane& l : lanes) l.close(a, b);
		auto back = [&](int32_t& x) { x = x <= a ? x : x <= b ? a : x - (b - a); };
		back(loopA), back(loopB);
		if (loopB <= loopA) loop = false, loopA = loopB = 0;
		len -= b - a;
	}
	void insertTime(int32_t a, int32_t n) {
		if (n <= 0) return;
		a = std::max(0, std::min(a, len));
		for (Lane& l : lanes) l.open(a, n);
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

/// "96:3,120:-1": the ticks from the event before.
inline std::string toText(const std::vector<Ev>& ev) {
	std::string s;
	char b[48];
	int32_t was = 0;
	for (const Ev& e : ev) {
		std::snprintf(b, sizeof(b), "%s%d:%.5g", s.empty() ? "" : ",", int(e.t - was), double(e.v));
		s += b, was = e.t;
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
	void set(Kind k, int64_t id, const std::string& name, int64_t tick, float v) {
		if (!on) return;
		const int32_t t = int32_t(std::max<int64_t>(0, tick - zero));
		s.lane(k, id, name).push(t, v);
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
