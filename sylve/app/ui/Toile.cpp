// See Toile.hpp. The text is read in one pass, its shapes kept flat; nothing here knows what a page is about.
#include "Toile.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace toile {
typedef std::pair<float, float> P2;
typedef Drawing::Tf Tf;
static constexpr float kPi = 3.14159265f;

static Tf times(const Tf& a, const Tf& b) {  // b first, then a
	Tf o;
	const float *p = a.m, *q = b.m;
	o.m[0] = p[0] * q[0] + p[2] * q[1], o.m[1] = p[1] * q[0] + p[3] * q[1];
	o.m[2] = p[0] * q[2] + p[2] * q[3], o.m[3] = p[1] * q[2] + p[3] * q[3];
	o.m[4] = p[0] * q[4] + p[2] * q[5] + p[4], o.m[5] = p[1] * q[4] + p[3] * q[5] + p[5];
	return o;
}
static P2 back(const Tf& t, float x, float y) {
	const float *m = t.m, d = m[0] * m[3] - m[1] * m[2];
	if (std::fabs(d) < 1e-9f) return {1e9f, 1e9f};
	x -= m[4], y -= m[5];
	return {(m[3] * x - m[2] * y) / d, (m[0] * y - m[1] * x) / d};
}

struct View {  // a piece of the text
	const char* s = nullptr;
	size_t n = 0;
	bool is(const char* w) const { return n == std::strlen(w) && !std::memcmp(s, w, n); }
	bool starts(const char* w) const { const size_t l = std::strlen(w); return n >= l && !std::memcmp(s, w, l); }
	std::string str() const { return std::string(s, n); }
};
/// The next number at `p`, past its separators. False at the end, or at a letter.
static bool number(const char*& p, const char* e, float& out) {
	while (p < e && (*p == ' ' || *p == ',' || *p == '\n' || *p == '\t')) p++;
	const char* b = p;
	bool minus = false;
	if (p < e && (*p == '-' || *p == '+')) minus = *p++ == '-';
	double v = 0, f = 0.1;
	bool any = false;
	while (p < e && *p >= '0' && *p <= '9') v = v * 10 + (*p++ - '0'), any = true;
	if (p < e && *p == '.') {
		p++;
		while (p < e && *p >= '0' && *p <= '9') v += (*p++ - '0') * f, f *= 0.1, any = true;
	}
	if (!any) return p = b, false;
	if (p + 1 < e && (*p == 'e' || *p == 'E') && (p[1] == '-' || p[1] == '+' || (p[1] >= '0' && p[1] <= '9'))) {
		p++;
		const bool down = *p == '-';
		if (*p == '-' || *p == '+') p++;
		int x = 0;
		while (p < e && *p >= '0' && *p <= '9') x = std::min(60, x * 10 + (*p++ - '0'));
		v *= std::pow(10.0, down ? -x : x);
	}
	out = float(minus ? -v : v);
	return true;
}
static float num(View v, float by = 0.f) {
	const char* p = v.s;
	float o = by;
	return number(p, v.s + v.n, o) ? (p < v.s + v.n && *p == '%' ? o / 100.f : o) : by;
}
static int hexOf(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0; }
/// "#abc", "#aabbcc", "rgb()", "rgba()". False: another word.
static bool colorOf(View v, NVGcolor& c) {
	if (v.n && v.s[0] == '#') {
		if (v.n == 4 || v.n == 5) return c = nvgRGB(hexOf(v.s[1]) * 17, hexOf(v.s[2]) * 17, hexOf(v.s[3]) * 17), true;
		if (v.n >= 7) return c = nvgRGB(hexOf(v.s[1]) * 16 + hexOf(v.s[2]), hexOf(v.s[3]) * 16 + hexOf(v.s[4]), hexOf(v.s[5]) * 16 + hexOf(v.s[6])), true;
	}
	if (v.starts("rgb")) {
		const char *p = v.s, *e = v.s + v.n;
		while (p < e && *p != '(') p++;
		float q[4] = {0, 0, 0, 1};
		if (p < e) p++;
		for (float& x : q) if (!number(p, e, x)) break;
		return c = nvgRGBAf(q[0] / 255.f, q[1] / 255.f, q[2] / 255.f, q[3]), true;
	}
	return false;
}
static NVGcolor lit(NVGcolor c, float alpha, float light) {
	return nvgRGBAf(std::min(1.f, c.r * light), std::min(1.f, c.g * light), std::min(1.f, c.b * light), c.a * alpha);
}
static bool transformOf(View v, Tf& out) {
	const char *p = v.s, *e = v.s + v.n;
	bool ok = true;
	while (p < e) {
		while (p < e && (*p == ' ' || *p == ',')) p++;
		const char* b = p;
		while (p < e && *p != '(') p++;
		if (p >= e) break;
		const View name{b, size_t(p - b)};
		float a[6] = {};
		int n = 0;
		p++;
		while (n < 6 && number(p, e, a[n])) n++;
		while (p < e && *p != ')') p++;
		if (p < e) p++;
		Tf t;
		if (name.is("translate")) t.m[4] = a[0], t.m[5] = a[1];
		else if (name.is("rotate")) {
			const float r = a[0] * kPi / 180.f, c = std::cos(r), s = std::sin(r);
			t.m[0] = c, t.m[1] = s, t.m[2] = -s, t.m[3] = c;
			t.m[4] = a[1] - c * a[1] + s * a[2], t.m[5] = a[2] - s * a[1] - c * a[2];
		}
		else if (name.is("scale")) t.m[0] = a[0], t.m[3] = n > 1 ? a[1] : a[0];
		else ok = false;
		out = times(out, t);
	}
	return ok;
}

void Drawing::note(const std::string& s) {
	if (std::find(unknown.begin(), unknown.end(), s) == unknown.end()) unknown.push_back(s);
}
int Drawing::intern(const std::string& s) {
	auto i = nameOf_.find(s);
	if (i != nameOf_.end()) return i->second;
	name_.push_back(s);
	return nameOf_[s] = int(name_.size()) - 1;
}
/// "url(#x)" -> x
static View named(View v) {
	const char *b = v.s, *e = v.s + v.n;
	while (b < e && *b != '#') b++;
	const char* f = b;
	while (f < e && *f != ')') f++;
	return b < e ? View{b + 1, size_t(f - b - 1)} : View{};
}
Drawing::Paint Drawing::paint(const char* s, size_t n) {
	Paint p;
	const View v{s, n};
	if (v.is("none")) return p;
	if (v.is("transparent")) return p.from = FLAT, p.c = nvgRGBAf(0, 0, 0, 0), p;
	if (v.starts("url(")) return p.from = intern(named(v).str()), p;
	p.from = FLAT;
	if (!colorOf(v, p.c)) p.c = nvgRGB(0, 0, 0), note("colour " + v.str());
	return p;
}

/// An arc of SVG as curves, from (x0, y0).
template <class F> static void arc(float x0, float y0, float rx, float ry, float tilt, bool large, bool sweep, float x, float y, F curve) {
	if (rx == 0.f || ry == 0.f || (x0 == x && y0 == y)) return curve(x0, y0, x, y, x, y);
	const double f = tilt * kPi / 180.0, cs = std::cos(f), sn = std::sin(f);
	const double dx = (x0 - x) / 2.0, dy = (y0 - y) / 2.0, ux = cs * dx + sn * dy, uy = -sn * dx + cs * dy;
	double a = std::fabs(rx), b = std::fabs(ry);
	const double l = ux * ux / (a * a) + uy * uy / (b * b);
	if (l > 1) a *= std::sqrt(l), b *= std::sqrt(l);
	const double q = std::max(0.0, (a * a * b * b - a * a * uy * uy - b * b * ux * ux) / (a * a * uy * uy + b * b * ux * ux));
	const double k = (large == sweep ? -1 : 1) * std::sqrt(q), cx1 = k * a * uy / b, cy1 = -k * b * ux / a;
	const double cx = cs * cx1 - sn * cy1 + (x0 + x) / 2.0, cy = sn * cx1 + cs * cy1 + (y0 + y) / 2.0;
	const double t0 = std::atan2((uy - cy1) / b, (ux - cx1) / a);
	double d = std::atan2((-uy - cy1) / b, (-ux - cx1) / a) - t0;
	if (sweep && d < 0) d += 2 * kPi;
	if (!sweep && d > 0) d -= 2 * kPi;
	const int n = std::max(1, int(std::ceil(std::fabs(d) / (kPi / 2) - 1e-6)));
	const double s = d / n, h = 4.0 / 3.0 * std::tan(s / 4);
	auto at = [&](double px, double py, float& ox, float& oy) { ox = float(cx + cs * a * px - sn * b * py), oy = float(cy + sn * a * px + cs * b * py); };
	for (int i = 0; i < n; i++) {
		const double p = t0 + i * s, r = p + s;
		float v[6];
		at(std::cos(p) - h * std::sin(p), std::sin(p) + h * std::cos(p), v[0], v[1]);
		at(std::cos(r) + h * std::sin(r), std::sin(r) - h * std::cos(r), v[2], v[3]);
		at(std::cos(r), std::sin(r), v[4], v[5]);
		curve(v[0], v[1], v[2], v[3], v[4], v[5]);
	}
}
void Drawing::path(const char* s, size_t n, Shape& out) {
	const char *p = s, *e = s + n;
	float x = 0, y = 0, sx = 0, sy = 0, lx = 0, ly = 0;  // where it is, where the piece began, the last control point
	char c = 0, before = 0;
	out.from = int(cmd_.size());
	auto put = [&](char k, float a = 0, float b = 0, float d = 0, float f = 0, float g = 0, float h = 0) { cmd_.push_back({k, {a, b, d, f, g, h}}); };
	while (p < e) {
		while (p < e && (*p == ' ' || *p == ',' || *p == '\n' || *p == '\t')) p++;
		if (p >= e) break;
		if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')) c = *p++;
		const bool rel = c >= 'a';
		const char k = rel ? char(c - 32) : c;
		if (k == 'Z') { put('Z'), x = sx, y = sy, before = k; if (p < e && ((*p >= '0' && *p <= '9') || *p == '-')) break; continue; }
		const int want = k == 'H' || k == 'V' ? 1 : k == 'M' || k == 'L' || k == 'T' ? 2 : k == 'Q' || k == 'S' ? 4 : k == 'C' ? 6 : k == 'A' ? 7 : 0;
		float a[7] = {};
		if (!want) { note(std::string("path ") + c); break; }
		bool whole = true;
		for (int i = 0; i < want && whole; i++) {
			if (k == 'A' && (i == 3 || i == 4)) {  // the flags may be stuck to what follows
				while (p < e && (*p == ' ' || *p == ',')) p++;
				if (p < e && (*p == '0' || *p == '1')) a[i] = float(*p++ - '0');
				else whole = false;
			}
			else whole = number(p, e, a[i]);
		}
		if (!whole) break;
		if (rel) {
			if (k == 'H') a[0] += x;
			else if (k == 'V') a[0] += y;
			else if (k == 'A') a[5] += x, a[6] += y;
			else for (int i = 0; i < want; i += 2) a[i] += x, a[i + 1] += y;
		}
		if (k == 'M') put('M', a[0], a[1]), x = sx = a[0], y = sy = a[1], c = rel ? 'l' : 'L';
		else if (k == 'H') put('L', x = a[0], y);
		else if (k == 'V') put('L', x, y = a[0]);
		else if (k == 'L') put('L', x = a[0], y = a[1]);
		else if (k == 'C') put('C', a[0], a[1], a[2], a[3], a[4], a[5]), lx = a[2], ly = a[3], x = a[4], y = a[5];
		else if (k == 'S') {
			const bool on = before == 'C' || before == 'S';
			put('C', on ? 2 * x - lx : x, on ? 2 * y - ly : y, a[0], a[1], a[2], a[3]), lx = a[0], ly = a[1], x = a[2], y = a[3];
		}
		else if (k == 'Q' || k == 'T') {
			if (k == 'T') {
				const bool on = before == 'Q' || before == 'T';
				a[2] = a[0], a[3] = a[1], a[0] = on ? 2 * x - lx : x, a[1] = on ? 2 * y - ly : y;
			}
			put('C', x + (a[0] - x) * 2 / 3, y + (a[1] - y) * 2 / 3, a[2] + (a[0] - a[2]) * 2 / 3, a[3] + (a[1] - a[3]) * 2 / 3, a[2], a[3]);
			lx = a[0], ly = a[1], x = a[2], y = a[3];
		}
		else if (k == 'A') {
			arc(x, y, a[0], a[1], a[2], a[3] > 0.5f, a[4] > 0.5f, a[5], a[6], [&](float q, float r, float t, float u, float v, float w) { put('C', q, r, t, u, v, w); });
			x = a[5], y = a[6];
		}
		before = k;
	}
	out.count = int(cmd_.size()) - out.from;
}

void Drawing::read(const char* s, size_t n) {
	shape_.clear(), cmd_.clear(), text_.clear(), clip_.clear(), hands_.clear(), gradient_.clear(), window_.clear();
	tf_.assign(1, Tf());
	struct Level { int tf = 0, clip = -1, zone = -1; float alpha = 1; bool shadow = false, deaf = false; };
	std::vector<Level> up(1);
	const char *p = s, *e = s + n;
	int inClip = -1, inGradient = -1;
	bool shadow = false;  // of the group just opened: its first shape throws it
	struct Attr { View k, v; };
	Attr at[40];
	while (p < e) {
		if (*p != '<') { p++; continue; }
		if (++p < e && *p == '/') {
			const View t{p + 1, size_t(e - p - 1)};
			if (t.starts("g>")) { if (up.size() > 1) up.pop_back(); }
			else if (t.starts("clipPath")) inClip = -1;
			else if (t.starts("linearG") || t.starts("radialG")) inGradient = -1;
			while (p < e && *p != '>') p++;
			continue;
		}
		const char* b = p;
		while (p < e && *p != ' ' && *p != '>' && *p != '/' && *p != '\n') p++;
		const View tag{b, size_t(p - b)};
		int na = 0;
		while (p < e && *p != '>') {
			while (p < e && (*p == ' ' || *p == '\n' || *p == '\t' || *p == '/')) p++;
			if (p >= e || *p == '>') break;
			const char* k = p;
			while (p < e && *p != '=' && *p != '>' && *p != ' ') p++;
			const View key{k, size_t(p - k)};
			View v;
			if (p + 1 < e && *p == '=' && (p[1] == '"' || p[1] == '\'')) {
				const char q = p[1];
				const char* f = p += 2;
				while (p < e && *p != q) p++;
				v = View{f, size_t(p - f)};
				if (p < e) p++;
			}
			else if (p < e && *p == '=')  // no quotes, not from a page: passed over
				while (p < e && *p != '>' && *p != ' ') p++;
			if (na < 40) at[na++] = {key, v};
		}
		const bool alone = p > s && p[-1] == '/';
		if (p < e) p++;
		auto get = [&](const char* k) -> View {
			for (int i = 0; i < na; i++) if (at[i].k.is(k)) return at[i].v;
			return View{};
		};
		if (tag.is("defs") || tag.starts("fe") || tag.is("filter")) continue;
		if (tag.is("linearGradient") || tag.is("radialGradient")) {
			inGradient = intern(get("id").str());
			Gradient& g = gradient_[inGradient];
			g = Gradient();
			g.round = tag.s[0] == 'r';
			if (g.round) g.cx = num(get("cx"), 0.5f), g.cy = num(get("cy"), 0.5f), g.r = num(get("r"), 0.5f);
			else if (num(get("x2"), 1.f) != 0.f || num(get("y2"), 0.f) != 1.f) note("a gradient that is not vertical");
			g.key = g.round ? "r" + std::to_string(g.cx) + "," + std::to_string(g.cy) + "," + std::to_string(g.r) : "l";
			continue;
		}
		if (tag.is("stop")) {
			if (inGradient < 0) continue;
			Stop t{num(get("offset")), nvgRGB(0, 0, 0)};
			colorOf(get("stop-color"), t.c);
			const View o = get("stop-opacity");
			if (o.n) t.c.a *= num(o, 1.f);
			Gradient& g = gradient_[inGradient];
			g.stop.push_back(t);
			char w[64];
			std::snprintf(w, sizeof(w), "|%.3f:%02x%02x%02x%02x", t.at, int(t.c.r * 255 + 0.5f), int(t.c.g * 255 + 0.5f), int(t.c.b * 255 + 0.5f), int(t.c.a * 255 + 0.5f));
			g.key += w;
			continue;
		}
		if (tag.is("clipPath")) { inClip = intern(get("id").str()); continue; }
		const Level& top = up.back();
		if (inClip >= 0) {  // its rect, in the user's own units
			if (tag.is("rect")) window_[inClip] = Box{num(get("x")), num(get("y")), num(get("width")), num(get("height")), true};
			else note("a clipPath of " + tag.str());
			continue;
		}
		// what a group and a shape have in common
		int tf = top.tf, clip = top.clip;
		const View move = get("transform"), cut = get("clip-path"), filter = get("filter");
		if (move.n) {
			Tf t;
			if (!transformOf(move, t)) note("transform " + move.str());
			tf_.push_back(times(tf_[tf], t)), tf = int(tf_.size()) - 1;
		}
		if (cut.n && !cut.is("none")) {
			Clip c;
			c.up = clip, c.name = intern(named(cut).str()), c.tf = tf;
			clip_.push_back(c), clip = int(clip_.size()) - 1;
		}
		const float alpha = top.alpha * num(get("opacity"), 1.f);
		const bool deaf = top.deaf || get("pointer-events").is("none");
		if (tag.is("g")) {
			if (alone) continue;
			Level l = top;
			l.tf = tf, l.clip = clip, l.alpha = alpha, l.deaf = deaf;
			const View z = get("data-z"), c = get("class");
			if (z.n) {
				l.zone = std::max(0, int(num(z)));
				if (l.zone < 100000) {
					if (size_t(l.zone) >= hands_.size()) hands_.resize(l.zone + 1, HAND_NONE);
					hands_[l.zone] = c.is("b") || c.is("p") ? HAND_CLICK : c.is("n") || c.is("ns") ? HAND_UP_DOWN : c.is("ew") || c.is("e") ? HAND_SIDEWAYS : c.is("cross") ? HAND_CROSS : HAND_NONE;
				}
			}
			if (filter.n) {
				if (named(filter).is("om")) shadow = true;
				else note("filter of a group " + filter.str());
			}
			up.push_back(l);
			continue;
		}
		Shape h;
		h.tf = tf, h.clip = clip, h.zone = top.zone, h.alpha = alpha, h.deaf = deaf;
		h.fill.from = FLAT, h.fill.c = nvgRGB(0, 0, 0);
		if (tag.is("rect")) h.kind = RECT, h.x = num(get("x")), h.y = num(get("y")), h.w = num(get("width")), h.h = num(get("height")), h.r = num(get("rx"));
		else if (tag.is("circle")) h.kind = ELLIPSE, h.x = num(get("cx")), h.y = num(get("cy")), h.w = h.h = num(get("r"));
		else if (tag.is("ellipse")) h.kind = ELLIPSE, h.x = num(get("cx")), h.y = num(get("cy")), h.w = num(get("rx")), h.h = num(get("ry"));
		else if (tag.is("path")) h.kind = PATH;
		else if (tag.is("text")) h.kind = TEXT, h.x = num(get("x")), h.y = num(get("y")), h.h = num(get("font-size"), 16.f);
		else if (tag.is("image")) h.kind = IMAGE, h.x = num(get("x")), h.y = num(get("y")), h.w = num(get("width")), h.h = num(get("height")), h.r = num(get("rx")), h.slice = get("preserveAspectRatio").n > 5;
		else { note("element " + tag.str()); continue; }
		float fa = 1.f, sa = 1.f;
		for (int i = 0; i < na; i++) {
			const View k = at[i].k, v = at[i].v;
			if (k.is("fill")) h.fill = paint(v.s, v.n);
			else if (k.is("stroke")) h.stroke = paint(v.s, v.n);
			else if (k.is("stroke-width")) h.width = num(v, 1.f);
			else if (k.is("fill-opacity")) fa = num(v, 1.f);
			else if (k.is("stroke-opacity")) sa = num(v, 1.f);
			else if (k.is("stroke-linecap")) h.roundCap = v.is("round");
			else if (k.is("stroke-dasharray")) {
				const char* q = v.s;
				if (number(q, v.s + v.n, h.dash) && !number(q, v.s + v.n, h.gap)) h.gap = h.dash;
			}
			else if (k.is("filter")) { if (named(v).is("lu")) h.glow = true; else note("filter " + v.str()); }
			else if (k.is("text-anchor")) h.align = v.is("middle") ? 1 : v.is("end") ? 2 : 0;
			else if (k.is("letter-spacing")) h.letter = num(v);
			else if (k.is("word-spacing")) h.word = num(v);
			else if (k.is("d")) path(v.s, v.n, h);
			else if (k.is("href")) h.from = intern(v.str());
		}
		h.fill.c.a *= fa, h.stroke.c.a *= sa;
		if (h.kind == TEXT) {
			const char* q = p;
			while (q < e && *q != '<') q++;
			h.from = int(text_.size());
			bool space = true;  // as a browser: a run of spaces is one, none at the ends
			for (; p < q; p++) {
				char c = *p;
				if (c == '&') {
					static const struct { const char* w; char c; } kEnt[] = {{"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'}, {"&quot;", '"'}, {"&#39;", '\''}};
					for (const auto& x : kEnt) if (size_t(q - p) >= std::strlen(x.w) && !std::memcmp(p, x.w, std::strlen(x.w))) { c = x.c, p += std::strlen(x.w) - 1; break; }
				}
				if (c == ' ' || c == '\n' || c == '\t') { if (!space) text_ += ' '; space = true; }
				else text_ += c, space = false;
			}
			if (space && int(text_.size()) > h.from) text_.pop_back();
			h.count = int(text_.size()) - h.from;
			if (!h.count) continue;
		}
		h.shadow = shadow, shadow = false;
		if (h.kind == RECT && (h.w <= 0.f || h.h <= 0.f)) continue;
		if (h.kind == PATH) {  // its box, once: asked at each move of the mouse
			std::vector<std::vector<P2>> q;
			points(h, q);
			float a = 1e9f, b = 1e9f, c = -1e9f, d = -1e9f;
			for (auto& l : q) for (P2 z : l) a = std::min(a, z.first), b = std::min(b, z.second), c = std::max(c, z.first), d = std::max(d, z.second);
			h.x = a, h.y = b, h.w = std::max(0.f, c - a), h.h = std::max(0.f, d - b);
		}
		shape_.push_back(h);
	}
}

// ------------------------------------------------------------------ geometry

void Drawing::points(const Shape& s, std::vector<std::vector<P2>>& out) const {
	out.clear();
	if (s.kind == RECT) {
		const float r = std::min(s.r, std::min(s.w, s.h) / 2);
		out.emplace_back();
		const float c[4][2] = {{s.x + s.w - r, s.y + r}, {s.x + s.w - r, s.y + s.h - r}, {s.x + r, s.y + s.h - r}, {s.x + r, s.y + r}};
		for (int k = 0; k < 4; k++)
			for (int i = 0; i <= (r > 0 ? 6 : 0); i++) {
				const float a = (k - 1) * kPi / 2 + i * kPi / 12;
				out[0].push_back({c[k][0] + r * std::cos(a), c[k][1] + r * std::sin(a)});
			}
		out[0].push_back(out[0][0]);
	}
	else if (s.kind == ELLIPSE) {
		out.emplace_back();
		for (int i = 0; i <= 64; i++) out[0].push_back({s.x + s.w * std::cos(i * kPi / 32), s.y + s.h * std::sin(i * kPi / 32)});
	}
	else if (s.kind == PATH) {
		float x = 0, y = 0, sx = 0, sy = 0;
		for (int i = s.from; i < s.from + s.count; i++) {
			const Cmd& c = cmd_[i];
			if (c.c == 'M' || out.empty()) { out.emplace_back(); if (c.c != 'M') out.back().push_back({x, y}); }
			if (c.c == 'M') out.back().push_back({x = sx = c.v[0], y = sy = c.v[1]});
			else if (c.c == 'L') out.back().push_back({x = c.v[0], y = c.v[1]});
			else if (c.c == 'C') {
				for (int k = 1; k <= 8; k++) {
					const float t = k / 8.f, u = 1 - t, a = u * u * u, b = 3 * u * u * t, d = 3 * u * t * t, f = t * t * t;
					out.back().push_back({a * x + b * c.v[0] + d * c.v[2] + f * c.v[4], a * y + b * c.v[1] + d * c.v[3] + f * c.v[5]});
				}
				x = c.v[4], y = c.v[5];
			}
			else if (c.c == 'Z') out.back().push_back({x = sx, y = sy});
		}
	}
}
void Drawing::bounds(const Shape& s, float o[4]) const {
	if (s.kind == ELLIPSE) o[0] = s.x - s.w, o[1] = s.y - s.h, o[2] = 2 * s.w, o[3] = 2 * s.h;
	else o[0] = s.x, o[1] = s.y, o[2] = s.w, o[3] = s.h;
}
bool Drawing::clipped(int c, float x, float y) const {
	for (; c >= 0; c = clip_[c].up) {
		const auto w = window_.find(clip_[c].name);
		if (w == window_.end()) continue;
		const P2 q = back(tf_[clip_[c].tf], x, y);
		const Box& b = w->second;
		if (q.first < b.x || q.second < b.y || q.first > b.x + b.w || q.second > b.y + b.h) return true;
	}
	return false;
}
bool Drawing::holds(const Shape& s, float px, float py) const {
	const P2 q = back(tf_[s.tf], px, py);
	const float x = q.first, y = q.second, half = s.stroke.from == NO_PAINT ? 0.f : s.width / 2;
	const bool full = s.fill.from != NO_PAINT;
	if (s.kind == IMAGE) return x >= s.x && y >= s.y && x <= s.x + s.w && y <= s.y + s.h;
	if (s.kind == TEXT) return false;
	if (s.kind == RECT) {
		if (x < s.x - half || y < s.y - half || x > s.x + s.w + half || y > s.y + s.h + half) return false;
		return full || x < s.x + half || y < s.y + half || x > s.x + s.w - half || y > s.y + s.h - half;
	}
	if (s.kind == ELLIPSE) {
		const float a = s.w + half, b = s.h + half, dx = x - s.x, dy = y - s.y;
		if (a <= 0 || b <= 0 || dx * dx / (a * a) + dy * dy / (b * b) > 1) return false;
		const float c = s.w - half, d = s.h - half;
		return full || c <= 0 || d <= 0 || dx * dx / (c * c) + dy * dy / (d * d) >= 1;
	}
	if (x < s.x - half || y < s.y - half || x > s.x + s.w + half || y > s.y + s.h + half) return false;
	std::vector<std::vector<P2>> l;
	points(s, l);
	int wind = 0;
	for (auto& v : l) {
		for (size_t i = 0; i + 1 < v.size() + (full ? 1 : 0); i++) {
			const P2 a = v[i], b = v[(i + 1) % v.size()];
			if (half > 0 && i + 1 < v.size()) {
				const float dx = b.first - a.first, dy = b.second - a.second, n = dx * dx + dy * dy;
				const float t = n > 0 ? std::max(0.f, std::min(1.f, ((x - a.first) * dx + (y - a.second) * dy) / n)) : 0.f;
				if (std::hypot(x - a.first - t * dx, y - a.second - t * dy) <= half) return true;
			}
			if (full && (a.second <= y) != (b.second <= y)) {
				const float t = (y - a.second) / (b.second - a.second);
				if (x < a.first + t * (b.first - a.first)) wind += b.second > a.second ? 1 : -1;
			}
		}
	}
	return wind != 0;
}
int Drawing::at(float x, float y) const {
	for (size_t i = shape_.size(); i-- > 0;) {
		const Shape& s = shape_[i];
		if (!s.deaf && holds(s, x, y) && !clipped(s.clip, x, y)) return s.zone;  // what is on top hides what is under, zone or not
	}
	return -1;
}
std::vector<int> Drawing::under(float x, float y) const {
	std::vector<int> o;
	for (size_t i = shape_.size(); i-- > 0;) {
		const Shape& s = shape_[i];
		if (s.zone >= 0 && !s.deaf && std::find(o.begin(), o.end(), s.zone) == o.end() && holds(s, x, y) && !clipped(s.clip, x, y)) o.push_back(s.zone);
	}
	return o;
}
bool Drawing::find(const std::string& word, float o[4], int nth) const {
	for (const Shape& s : shape_)
		if (s.kind == TEXT && size_t(s.count) == word.size() && !text_.compare(s.from, s.count, word) && !--nth) {
			const float w = s.count * s.h * 0.5f, x = s.x - (s.align == 1 ? w / 2 : s.align == 2 ? w : 0), *m = tf_[s.tf].m;
			o[0] = m[0] * x + m[2] * s.y + m[4], o[1] = m[1] * x + m[3] * s.y + m[5] - s.h * 0.8f, o[2] = w, o[3] = s.h;
			return true;
		}
	return false;
}
bool Drawing::box(int zone, float o[4]) const {
	float a = 1e9f, b = 1e9f, c = -1e9f, d = -1e9f;
	for (const Shape& s : shape_) {
		if (s.zone != zone || s.kind == TEXT) continue;
		float q[4];
		bounds(s, q);
		const float* m = tf_[s.tf].m;
		for (int k = 0; k < 4; k++) {
			const float x = q[0] + (k & 1 ? q[2] : 0.f), y = q[1] + (k & 2 ? q[3] : 0.f), u = m[0] * x + m[2] * y + m[4], v = m[1] * x + m[3] * y + m[5];
			a = std::min(a, u), b = std::min(b, v), c = std::max(c, u), d = std::max(d, v);
		}
	}
	return o[0] = a, o[1] = b, o[2] = c - a, o[3] = d - b, c > a && d > b;
}
bool Drawing::picture(const std::string& name, float o[4]) const {
	for (const Shape& s : shape_) {
		if (s.kind != IMAGE || name_[s.from] != name) continue;
		const float *m = tf_[s.tf].m, a = m[0] * s.x + m[2] * s.y + m[4], b = m[1] * s.x + m[3] * s.y + m[5];
		const float c = m[0] * (s.x + s.w) + m[2] * (s.y + s.h) + m[4], d = m[1] * (s.x + s.w) + m[3] * (s.y + s.h) + m[5];
		return o[0] = std::min(a, c), o[1] = std::min(b, d), o[2] = std::fabs(c - a), o[3] = std::fabs(d - b), o[2] > 0.f && o[3] > 0.f;
	}
	return false;
}
int Drawing::saying(const std::string& word) const {
	for (const Shape& s : shape_)
		if (s.kind == TEXT && size_t(s.count) == word.size() && !text_.compare(s.from, s.count, word)) return s.zone;
	return -1;
}

// ------------------------------------------------------------------ to NanoVG

void Drawing::outline(NVGcontext* vg, const Shape& s) const {
	nvgBeginPath(vg);
	if (s.kind == RECT) {
		if (s.r > 0) nvgRoundedRect(vg, s.x, s.y, s.w, s.h, std::min(s.r, std::min(s.w, s.h) / 2));
		else nvgRect(vg, s.x, s.y, s.w, s.h);
	}
	else if (s.kind == ELLIPSE) nvgEllipse(vg, s.x, s.y, s.w, s.h);
	else if (s.kind == PATH) {
		if (s.count && cmd_[s.from].c != 'M') nvgMoveTo(vg, 0, 0);
		for (int i = s.from; i < s.from + s.count; i++) {
			const Cmd& c = cmd_[i];
			if (c.c == 'M') nvgMoveTo(vg, c.v[0], c.v[1]);
			else if (c.c == 'L') nvgLineTo(vg, c.v[0], c.v[1]);
			else if (c.c == 'C') nvgBezierTo(vg, c.v[0], c.v[1], c.v[2], c.v[3], c.v[4], c.v[5]);
			else nvgClosePath(vg);
		}
	}
}
static NVGcolor mixed(NVGcolor a, NVGcolor b, float t) {
	return nvgRGBAf(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
}
template <class S> static NVGcolor shadeAt(const std::vector<S>& s, float t) {
	if (s.empty()) return nvgRGB(0, 0, 0);
	if (t <= s[0].at) return s[0].c;
	for (size_t i = 1; i < s.size(); i++) if (t <= s[i].at) return mixed(s[i - 1].c, s[i].c, s[i].at > s[i - 1].at ? (t - s[i - 1].at) / (s[i].at - s[i - 1].at) : 1.f);
	return s.back().c;
}
/// The paint of a gradient over the box of what it fills, as SVG has it.
void Drawing::fillWith(NVGcontext* vg, const Shape& s, const Paint& p, float alpha, float light, Shades& shades) const {
	if (p.from == FLAT) return nvgFillColor(vg, lit(p.c, alpha, light)), void();
	const auto f = gradient_.find(p.from);
	if (f == gradient_.end() || f->second.stop.empty()) return nvgFillColor(vg, nvgRGBAf(0, 0, 0, 0)), void();
	const Gradient& g = f->second;
	float b[4];
	bounds(s, b);
	b[2] = std::max(b[2], 0.01f), b[3] = std::max(b[3], 0.01f);
	if (!g.round && g.stop.size() == 2 && g.stop[0].at <= 0.f && g.stop[1].at >= 1.f)
		return nvgFillPaint(vg, nvgLinearGradient(vg, 0, b[1], 0, b[1] + b[3], lit(g.stop[0].c, alpha, light), lit(g.stop[1].c, alpha, light))), void();
	int& img = shades.image[g.key];
	if (img <= 0) {
		const int w = g.round ? 64 : 2, h = g.round ? 64 : 256;
		std::vector<uint8_t> px(size_t(w) * h * 4);
		for (int y = 0; y < h; y++)
			for (int x = 0; x < w; x++) {
				const float u = (x + 0.5f) / w, v = (y + 0.5f) / h;
				const NVGcolor c = shadeAt(g.stop, g.round ? std::hypot(u - g.cx, v - g.cy) / std::max(g.r, 0.001f) : v);
				const float q[4] = {c.r, c.g, c.b, c.a};
				for (int k = 0; k < 4; k++) px[(size_t(y) * w + x) * 4 + k] = uint8_t(std::max(0.f, std::min(1.f, q[k])) * 255.f + 0.5f);
			}
		img = nvgCreateImageRGBA(vg, w, h, 0, px.data());
	}
	NVGpaint q = nvgImagePattern(vg, b[0], b[1], b[2], b[3], 0.f, img, 1.f);
	q.innerColor = q.outerColor = nvgRGBAf(light, light, light, alpha);
	nvgFillPaint(vg, q);
}
void Drawing::dashed(NVGcontext* vg, const Shape& s) const {
	std::vector<std::vector<P2>> l;
	points(s, l);
	nvgBeginPath(vg);
	if (s.dash <= 0.f) return;
	for (auto& v : l) {
		float left = s.dash;
		bool on = true;
		if (!v.empty()) nvgMoveTo(vg, v[0].first, v[0].second);
		for (size_t i = 1; i < v.size(); i++) {
			P2 a = v[i - 1];
			const P2 b = v[i];
			float n = std::hypot(b.first - a.first, b.second - a.second);
			while (n > left) {
				const float t = left / n;
				a = {a.first + (b.first - a.first) * t, a.second + (b.second - a.second) * t}, n -= left;
				on ? nvgLineTo(vg, a.first, a.second) : nvgMoveTo(vg, a.first, a.second);
				on = !on, left = std::max(0.1f, on ? s.dash : s.gap);
			}
			left -= n;
			if (on) nvgLineTo(vg, b.first, b.second);
		}
	}
}
void Drawing::words(NVGcontext* vg, const Shape& s) const {
	const char *b = text_.data() + s.from, *e = b + s.count;
	nvgTextAlign(vg, (s.align == 1 ? NVG_ALIGN_CENTER : s.align == 2 ? NVG_ALIGN_RIGHT : NVG_ALIGN_LEFT) | NVG_ALIGN_BASELINE);
	if (s.word == 0.f) return nvgText(vg, s.x, s.y, b, e), void();
	// words apart: each laid down on its own
	nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
	const float space = nvgTextBounds(vg, 0, 0, "a a", nullptr, nullptr) - nvgTextBounds(vg, 0, 0, "aa", nullptr, nullptr) + s.word;
	float x = 0.f;
	for (int pass = 0; pass < 2; pass++) {
		for (const char* q = b; q < e;) {
			const char* f = std::find(q, e, ' ');
			if (pass) nvgText(vg, x, s.y, q, f);
			x += nvgTextBounds(vg, 0, 0, q, f, nullptr) + (f < e ? space : 0.f), q = f < e ? f + 1 : e;
		}
		if (!pass) x = s.x - (s.align == 1 ? x / 2 : s.align == 2 ? x : 0.f);
	}
}

void Drawing::draw(NVGcontext* vg, int font, Shades& shades, int over, const std::function<int(const std::string&)>& picture) const {
	const float light = over >= 0 && hand(over) == HAND_CLICK ? 1.2f : 1.f;
	int clip = -1;
	nvgSave(vg);
	for (const Shape& s : shape_) {
		if (s.clip != clip) {
			nvgRestore(vg), nvgSave(vg);
			int chain[16], n = 0;
			for (int c = clip = s.clip; c >= 0 && n < 16; c = clip_[c].up) chain[n++] = c;
			while (n-- > 0) {
				const auto w = window_.find(clip_[chain[n]].name);
				if (w == window_.end()) continue;
				const float* m = tf_[clip_[chain[n]].tf].m;
				float now[6];
				nvgCurrentTransform(vg, now);
				nvgTransform(vg, m[0], m[1], m[2], m[3], m[4], m[5]);
				nvgIntersectScissor(vg, w->second.x, w->second.y, w->second.w, w->second.h);
				nvgResetTransform(vg), nvgTransform(vg, now[0], now[1], now[2], now[3], now[4], now[5]);
			}
		}
		float now[6];
		if (s.tf) {
			const float* m = tf_[s.tf].m;
			nvgCurrentTransform(vg, now);
			nvgTransform(vg, m[0], m[1], m[2], m[3], m[4], m[5]);
		}
		const float l = s.zone >= 0 && s.zone == over ? light : 1.f;
		if (s.shadow) {
			float b[4];
			bounds(s, b);
			nvgBeginPath(vg), nvgRect(vg, b[0] - 34, b[1] - 26, b[2] + 68, b[3] + 68);
			nvgFillPaint(vg, nvgBoxGradient(vg, b[0], b[1] + 8, b[2], b[3], s.r + 8, 30.f, nvgRGBAf(0, 0, 0, 0.7f), nvgRGBAf(0, 0, 0, 0))), nvgFill(vg);
		}
		if (s.kind == TEXT) {
			nvgFontFaceId(vg, font);
			nvgFontSize(vg, s.h * 1.2f);  // SVG's size is the em; NanoVG's goes from the ascent to the descent (Barlow: 1.2 em)
			nvgTextLetterSpacing(vg, s.letter);
			if (s.stroke.from == FLAT && s.stroke.c.a > 0.f) {  // paint-order: stroke. Around the letters
				nvgFillColor(vg, lit(s.stroke.c, s.alpha, l));
				for (int k = 0; k < 8; k++) {
					Shape o = s;
					o.x += std::cos(k * kPi / 4) * s.width / 2, o.y += std::sin(k * kPi / 4) * s.width / 2;
					words(vg, o);
				}
			}
			if (s.fill.from == FLAT) nvgFillColor(vg, lit(s.fill.c, s.alpha, l)), words(vg, s);
		}
		else if (s.kind == IMAGE) {
			const int img = picture ? picture(name_[s.from]) : 0;
			const auto place = [&] {
				nvgBeginPath(vg);
				if (s.r > 0.f) nvgRoundedRect(vg, s.x, s.y, s.w, s.h, std::min(s.r, std::min(s.w, s.h) / 2));
				else nvgRect(vg, s.x, s.y, s.w, s.h);
			};
			if (img == OPEN) {
				nvgGlobalCompositeOperation(vg, NVG_DESTINATION_OUT);
				place(), nvgFillColor(vg, nvgRGB(0, 0, 0)), nvgFill(vg);
				nvgGlobalCompositeOperation(vg, NVG_SOURCE_OVER);
			}
			else if (img > 0) {
				int w = 1, h = 1;
				nvgImageSize(vg, img, &w, &h);
				float x = s.x, y = s.y, W = s.w, H = s.h;
				if (s.slice && w > 0 && h > 0) {
					const float k = std::max(s.w / w, s.h / h);
					W = w * k, H = h * k, x += (s.w - W) / 2, y += (s.h - H) / 2;
				}
				place(), nvgFillPaint(vg, nvgImagePattern(vg, x, y, W, H, 0.f, img, s.alpha)), nvgFill(vg);
			}
		}
		else {
			if (s.glow) {  // a blur of 9: the shape, soft, and nothing of its own
				NVGcolor c = s.fill.c;
				const auto g = gradient_.find(s.fill.from);
				if (g != gradient_.end()) c = shadeAt(g->second.stop, 0.5f);
				c = lit(c, s.alpha, l);
				const NVGcolor none = nvgRGBAf(c.r, c.g, c.b, 0);
				float b[4];
				bounds(s, b);
				nvgBeginPath(vg), nvgRect(vg, b[0] - 24, b[1] - 24, b[2] + 48, b[3] + 48);
				if (s.kind == ELLIPSE) c.a *= std::min(1.f, s.w / 11.f), nvgFillPaint(vg, nvgRadialGradient(vg, s.x, s.y, std::max(0.f, s.w - 13), s.w + 17, c, none));
				else nvgFillPaint(vg, nvgBoxGradient(vg, s.x, s.y, s.w, s.h, s.r + 6, 26.f, c, none));
				nvgFill(vg);
			}
			else if (s.fill.from != NO_PAINT && (s.fill.from != FLAT || s.fill.c.a > 0.f)) outline(vg, s), fillWith(vg, s, s.fill, s.alpha, l, shades), nvgFill(vg);
			if (s.stroke.from != NO_PAINT && s.width > 0.f && !s.glow) {
				if (s.dash > 0.f) dashed(vg, s);
				else outline(vg, s);
				NVGcolor c = s.stroke.c;
				const auto g = gradient_.find(s.stroke.from);
				if (g != gradient_.end()) c = shadeAt(g->second.stop, 0.5f);
				nvgStrokeColor(vg, lit(c, s.alpha, l)), nvgStrokeWidth(vg, s.width);
				nvgLineCap(vg, s.roundCap && s.dash <= 0.f ? NVG_ROUND : NVG_BUTT), nvgLineJoin(vg, s.roundCap ? NVG_ROUND : NVG_MITER);
				nvgStroke(vg);
			}
		}
		if (s.tf) nvgResetTransform(vg), nvgTransform(vg, now[0], now[1], now[2], now[3], now[4], now[5]);
	}
	nvgRestore(vg);
}

}  // namespace toile
