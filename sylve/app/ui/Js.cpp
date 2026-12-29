// See Js.hpp. The nodes: JsOps.inl. The way each is walked is that of tests/pages/juge.js, which has drawn every page the
// same as a browser does: change one, change the other.
#include "Js.hpp"
#include "JsRegex.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <random>
#include <unordered_map>

namespace js {
namespace {
enum Op : uint8_t {
#define OP(name, carries) X_##name,
#include "JsOps.inl"
#undef OP
	X_COUNT
};
const char* const kCarries[] = {
#define OP(name, carries) carries,
#include "JsOps.inl"
#undef OP
};
constexpr double kPatience = 2.0;       // seconds
constexpr size_t kMost = 256u << 20;    // bytes a page may take while it is called
constexpr size_t kSweep = 16u << 20;    // more than that since the last time: what nothing holds any more goes
constexpr int kDeep = 2000;             // calls inside calls
constexpr size_t kStack = 1100u << 10;  // of the thread's own stack (the window has 2 MB, app/Makefile)
constexpr int kPlaces = 1 << 16;        // values of all the calls under way

double seconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// ------------------------------------------------------------------ values
enum Tag : uint8_t { T_UNDEF, T_NULL, T_BOOL, T_NUM, T_STR, T_OBJ, T_ACC, T_FREE };  // ACC: a property that is a pair of functions; FREE: no such name
struct Str;
struct Obj;
struct Cell {
	enum What : uint8_t { STR, OBJ, ARR, FUN, NAT, COLL, REX, ENV, PAIR } what;
	bool seen = false;
	Cell* next = nullptr;
	explicit Cell(What w) : what(w) {}
};
struct Pair;
struct Val {
	Tag t = T_UNDEF;
	union { double n; bool b; Str* s; Obj* o; Pair* p; };
	Val() : n(0.0) {}
	Val(double v) : t(T_NUM), n(v) {}
	Val(Str* v) : t(T_STR), s(v) {}
	Val(Obj* v) : t(T_OBJ), o(v) {}
	static Val yes(bool v) { Val r; r.t = T_BOOL, r.b = v; return r; }
	static Val nil() { Val r; r.t = T_NULL; return r; }
	bool none() const { return t <= T_NULL; }
};
/// A text. Two put together are only joined when they are read: a drawing is thousands of them.
struct Str : Cell {
	std::string s;
	Str *a = nullptr, *b = nullptr;
	size_t size = 0;
	int atom = -1;
	int8_t plain = -1;  // 1: a byte a character
	explicit Str(std::string v) : Cell(STR), s(std::move(v)), size(s.size()) {}
	Str(Str* x, Str* y) : Cell(STR), a(x), b(y), size(x->size + y->size) {}
	const std::string& text() {
		if (!a) return s;
		std::string out(size, '\0');
		size_t end = size;  // from the end: what is joined grows on the left
		std::vector<Str*> left{this};
		while (!left.empty()) {
			Str* q = left.back();
			left.pop_back();
			if (q->a) left.push_back(q->a), left.push_back(q->b);
			else end -= q->s.size(), std::memcpy(&out[end], q->s.data(), q->s.size());
		}
		s = std::move(out), a = b = nullptr;
		return s;
	}
	bool ascii() {
		if (plain < 0) {
			plain = 1;
			for (const char c : text()) if (static_cast<unsigned char>(c) & 0x80) { plain = 0; break; }
		}
		return plain == 1;
	}
};
struct Pair : Cell {
	Val get, set;
	Pair() : Cell(PAIR) {}
};
struct Prop {
	int key;
	bool hidden;  // not among the keys
	bool kept;    // `delete` leaves it: defined without "configurable" (a step of BRUME is tied to its note that way)
	bool still;   // nothing written goes in: defined with a value, without "writable"
	Val v;
};
struct Obj : Cell {
	std::vector<Prop> list;
	std::unordered_map<int, int>* at = nullptr;  // when they are many
	bool error = false;
	explicit Obj(What w = OBJ) : Cell(w) {}
	~Obj() { delete at; }
	int find(int key) const {
		if (at) {
			const auto i = at->find(key);
			return i == at->end() ? -1 : i->second;
		}
		for (int i = 0; i < int(list.size()); i++) if (list[size_t(i)].key == key) return i;
		return -1;
	}
	Prop& put(int key) {
		const int i = find(key);
		if (i >= 0) return list[size_t(i)];
		list.push_back({key, false, false, false, Val()});
		if (at) (*at)[key] = int(list.size()) - 1;
		else if (list.size() > 12) {
			at = new std::unordered_map<int, int>;
			for (int k = 0; k < int(list.size()); k++) (*at)[list[size_t(k)].key] = k;
		}
		return list.back();
	}
	void drop(int key) {
		const int i = find(key);
		if (i < 0 || list[size_t(i)].kept) return;
		list.erase(list.begin() + i);
		if (at) {
			at->clear();
			for (int k = 0; k < int(list.size()); k++) (*at)[list[size_t(k)].key] = k;
		}
	}
};
struct Arr : Obj {
	std::vector<Val> v;
	Arr() : Obj(ARR) {}
};
struct Env : Cell {
	Env* up;
	std::vector<Val> v;
	Env(Env* u, int n) : Cell(ENV), up(u), v(size_t(n)) {}
};
struct Node {
	uint8_t op = 0;
	int a = 0, b = 0;
	mutable int guess = 0;  // where that property was the last time
	Node *x = nullptr, *y = nullptr, *z = nullptr;
	Node** l = nullptr;
	int n = 0;
	Val v;  // NUM, STR
};
struct Proto {
	int np = 0, rest = -1, locals = 0, env = 0, line = 0;
	std::string name;
	const Node* body = nullptr;
};
struct Fun : Obj {
	const Proto* p;
	Env* env;
	Fun(const Proto* q, Env* e) : Obj(FUN), p(q), env(e) {}
};
struct Nat : Obj {
	int id;       // N_..., or of the window when it is negative
	Nat(int i) : Obj(NAT), id(i) {}
};
/// A Map, a Set: in the order they were filled.
struct Coll : Obj {
	bool map;
	std::vector<Val> k, v;
	std::vector<char> live;
	std::unordered_map<std::string, int> at;
	int count = 0;
	explicit Coll(bool m) : Obj(COLL), map(m) {}
};
struct Rex : Obj {
	std::shared_ptr<Regex> r;
	int last = 0;
	explicit Rex(std::shared_ptr<Regex> q) : Obj(REX), r(std::move(q)) {}
};
struct Thrown { Val v; };

// ------------------------------------------------------------------ characters
std::u32string wide(const std::string& s) {
	std::u32string o;
	o.reserve(s.size());
	for (size_t i = 0; i < s.size();) {
		const unsigned char c = static_cast<unsigned char>(s[i]);
		const int more = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
		char32_t v = more == 0 ? c : more == 1 ? c & 0x1F : more == 2 ? c & 0x0F : c & 0x07;
		for (int k = 1; k <= more && i + size_t(k) < s.size(); k++) v = v << 6 | (static_cast<unsigned char>(s[i + size_t(k)]) & 0x3F);
		o += v, i += size_t(more) + 1;
	}
	return o;
}
void put8(std::string& o, char32_t c) {
	if (c < 0x80) o += char(c);
	else if (c < 0x800) o += char(0xC0 | c >> 6), o += char(0x80 | (c & 0x3F));
	else if (c < 0x10000) o += char(0xE0 | c >> 12), o += char(0x80 | (c >> 6 & 0x3F)), o += char(0x80 | (c & 0x3F));
	else o += char(0xF0 | c >> 18), o += char(0x80 | (c >> 12 & 0x3F)), o += char(0x80 | (c >> 6 & 0x3F)), o += char(0x80 | (c & 0x3F));
}
std::string narrow(const std::u32string& s, size_t from = 0, size_t n = std::u32string::npos) {
	std::string o;
	const size_t end = n == std::u32string::npos ? s.size() : std::min(s.size(), from + n);
	for (size_t i = from; i < end; i++) put8(o, s[i]);
	return o;
}
bool blank(char c) { return c == ' ' || (c >= 9 && c <= 13); }

// ------------------------------------------------------------------ numbers
/// As JavaScript writes them: the shortest that reads back the same.
std::string numText(double v) {
	if (std::isnan(v)) return "NaN";
	if (std::isinf(v)) return v < 0 ? "-Infinity" : "Infinity";
	if (v == 0.0) return "0";
	char c[40];
	const double most = std::fabs(v);
	if (most < 1e15 && v == std::floor(v)) return std::snprintf(c, sizeof c, "%.0f", v), c;
	if (most < 1e9 && most > 1e-3) {
		volatile const double k = std::round(v * 1e4), back = k / 1e4;
		if (back == v) {  // four decimals say it whole
			int n = std::snprintf(c, sizeof c, "%.4f", v);
			while (c[n - 1] == '0') n--;
			return std::string(c, size_t(n));
		}
	}
	for (int digits = most < 2.3e-308 ? 1 : 15; digits <= 17; digits++) {  // the smallest there are have fewer
		std::snprintf(c, sizeof c, "%.*e", digits - 1, v);
		if (std::strtod(c, nullptr) == v) break;
	}
	// "-d.ddde+xx": the digits, the exponent
	std::string d;
	const char* q = c;
	const bool minus = *q == '-';
	if (minus) q++;
	for (; *q && *q != 'e'; q++) if (*q != '.') d += *q;
	const int e = *q ? std::atoi(q + 1) : 0;
	while (d.size() > 1 && d.back() == '0') d.pop_back();
	const int n = int(d.size());
	std::string o;
	if (e >= 0 && e < 21) o = n <= e + 1 ? d + std::string(size_t(e + 1 - n), '0') : d.substr(0, size_t(e) + 1) + "." + d.substr(size_t(e) + 1);
	else if (e < 0 && e >= -6) o = "0." + std::string(size_t(-e - 1), '0') + d;
	else o = d.substr(0, 1) + (n > 1 ? "." + d.substr(1) : "") + "e" + (e < 0 ? "-" : "+") + std::to_string(std::abs(e));
	return minus ? "-" + o : o;
}
std::string fixed(double v, int digits) {
	if (std::isnan(v)) return "NaN";
	if (std::fabs(v) >= 1e21) return numText(v);
	digits = std::max(0, std::min(100, digits));
	char c[160];
	// halves go away from zero, where the C library takes the even one: only when they are exact
	volatile const double p = std::pow(10.0, digits), big = std::fabs(v) * p;
	if (digits < 16 && big < 1e15 && big - std::floor(big) == 0.5 && std::fma(std::fabs(v), p, -big) == 0.0) v = std::copysign(std::nextafter(std::fabs(v), INFINITY), v);
	std::snprintf(c, sizeof c, "%.*f", digits, v);
	if (c[0] == '-') {  // no "-0.00"
		const char* q = c + 1;
		while (*q == '0' || *q == '.') q++;
		if (!*q && v == 0.0) return c + 1;
	}
	return c;
}
double readNumber(const std::string& s, bool all) {
	size_t a = 0, b = s.size();
	while (a < b && blank(s[a])) a++;
	while (b > a && blank(s[b - 1])) b--;
	if (a == b) return all ? 0.0 : NAN;
	size_t i = a;
	if (all && b - a > 2 && s[a] == '0' && (s[a + 1] | 32) == 'x') return double(std::strtoull(s.substr(a + 2, b - a - 2).c_str(), nullptr, 16));
	if (s[i] == '-' || s[i] == '+') i++;
	if (!s.compare(i, 8, "Infinity")) return all && i + 8 != b ? NAN : s[a] == '-' ? -INFINITY : INFINITY;
	const size_t from = i;
	size_t digits = 0;
	while (i < b && s[i] >= '0' && s[i] <= '9') i++, digits++;
	if (i < b && s[i] == '.') { i++; while (i < b && s[i] >= '0' && s[i] <= '9') i++, digits++; }
	if (!digits) return NAN;
	(void)from;
	if (i < b && (s[i] | 32) == 'e') {
		size_t j = i + 1;
		if (j < b && (s[j] == '-' || s[j] == '+')) j++;
		if (j < b && s[j] >= '0' && s[j] <= '9') { while (j < b && s[j] >= '0' && s[j] <= '9') j++; i = j; }
	}
	if (all && i != b) return NAN;
	return std::strtod(s.substr(a, i - a).c_str(), nullptr);
}
/// A place, a count: whatever it is given, NaN is 0 and what has no end stops at the most an int holds.
int whole(double v) { return std::isnan(v) ? 0 : int(std::max(-2147483647.0, std::min(2147483647.0, v))); }
int32_t bits(double v) {
	if (!std::isfinite(v)) return 0;
	const double m = std::fmod(std::trunc(v), 4294967296.0);
	return static_cast<int32_t>(static_cast<uint32_t>(static_cast<int64_t>(m)));
}

// ------------------------------------------------------------------ the names of what is built in
#define WORDS(W) \
	W(length) W(map) W(forEach) W(join) W(slice) W(filter) W(indexOf) W(includes) W(fill) W(push) W(some) W(findIndex) W(every) W(reduce) W(sort) W(find) W(splice) W(pop) W(flatMap) W(concat) \
	W(keys) W(values) W(entries) W(reverse) W(shift) W(unshift) W(flat) W(at) W(findLast) W(findLastIndex) W(lastIndexOf) W(test) W(exec) W(toFixed) W(replace) W(replaceAll) W(split) \
	W(toLowerCase) W(toUpperCase) W(startsWith) W(endsWith) W(padStart) W(padEnd) W(charCodeAt) W(codePointAt) W(charAt) W(match) W(matchAll) W(substr) W(substring) W(trim) W(trimStart) W(trimEnd) W(repeat) \
	W(toString) W(has) W(get) W(set) W(add) W(clear) W(size) W(call) W(apply) W(bind) W(hasOwnProperty) W(index) W(message) W(name) W(stack) W(value) W(enumerable) W(localeCompare) W(valueOf) W(lastIndex) W(prototype)
enum Word {
#define W(w) W_##w,
	WORDS(W)
#undef W
	W_delete,
	W_COUNT
};
#define NATIVES(N) \
	N(Math, round) N(Math, min) N(Math, max) N(Math, sin) N(Math, floor) N(Math, abs) N(Math, exp) N(Math, random) N(Math, cos) N(Math, pow) N(Math, tanh) N(Math, sqrt) N(Math, hypot) N(Math, log10) N(Math, atan2) \
	N(Math, ceil) N(Math, log) N(Math, log2) N(Math, sign) N(Math, imul) N(Math, acos) N(Math, asin) N(Math, atan) N(Math, tan) N(Math, sinh) N(Math, cosh) N(Math, trunc) N(Math, cbrt) N(Math, log1p) N(Math, expm1) N(Math, fround) \
	N(Object, keys) N(Object, values) N(Object, entries) N(Object, assign) N(Object, fromEntries) N(Object, defineProperty) N(Object, freeze) \
	N(JSON, stringify) N(JSON, parse) N(Array, from) N(Array, isArray) N(Array, of) N(Date, now) N(Number, isInteger) N(Number, isFinite) N(Number, isNaN) N(Number, parseFloat) N(Number, parseInt) N(String, fromCharCode)
enum Native {
#define N(o, f) N_##o##_##f,
	NATIVES(N)
#undef N
	N_Number, N_String, N_Boolean, N_Array, N_Object, N_Set, N_Map, N_Error, N_RegExp, N_Floats, N_Proxy, N_parseFloat, N_parseInt, N_isNaN, N_isFinite, N_Symbol, N_Date, N_hollow, N_bound,
	N_COUNT
};
}  // namespace

// ------------------------------------------------------------------ the engine
struct Engine::Machine {
	struct Frame {
		Val* r;
		Env* env;
		Val self;
		Obj* callee;
		Val ret;
	};
	enum Stop { GOES, BREAK, CONTINUE, RETURN };
	Engine& e;
	Cell* cells = nullptr;
	size_t bytes = 0, sweptAt = 0;
	std::unordered_map<std::string, int> atoms;
	std::vector<Str*> atomStr;
	std::vector<int> atomInt;         // the number a name is, "12", else -1
	std::unordered_map<int, int> globalAt;
	std::vector<Val> globals;
	std::vector<int> globalName;
	std::vector<std::unique_ptr<Node[]>> nodes;
	std::vector<std::unique_ptr<Node*[]>> lists;
	std::vector<std::unique_ptr<Proto>> protos;
	std::unordered_map<std::string, std::shared_ptr<Regex>> regexes;
	std::vector<Fn> given;
	std::vector<Val> places;
	Val* top;
	int deep = 0;
	const char* bottom = nullptr;     // of the stack, when the window called
	uint32_t turns = 0;
	double stopAt = 0.0;
	Obj* hollow = nullptr;            // whatever is asked of it, it is there and does nothing
	std::string way;                  // the functions an error came through
	std::mt19937 dice{std::random_device{}()};
	const Str* chars_[128] = {};

	explicit Machine(Engine& q) : e(q), places(size_t(kPlaces)) {
		top = places.data();
#define W(w) atom(#w);
		WORDS(W)
#undef W
		atom("delete");
		hollow = own(new Nat(N_hollow));
		auto object = [&](const char* n) -> Obj* { Val& g = global(n); if (g.t != T_OBJ) g = Val(own(new Obj)); return g.o; };
		auto maker = [&](const char* n, int id) { global(n) = Val(static_cast<Obj*>(own(new Nat(id)))); };
		maker("Number", N_Number), maker("String", N_String), maker("Boolean", N_Boolean), maker("Array", N_Array), maker("Object", N_Object), maker("Set", N_Set), maker("Map", N_Map), maker("Error", N_Error), maker("TypeError", N_Error);
		maker("RegExp", N_RegExp), maker("Float32Array", N_Floats), maker("Float64Array", N_Floats), maker("Uint8Array", N_Floats), maker("Uint8ClampedArray", N_Floats), maker("Proxy", N_Proxy), maker("Date", N_Date), maker("Symbol", N_Symbol);
		maker("parseFloat", N_parseFloat), maker("parseInt", N_parseInt), maker("isNaN", N_isNaN), maker("isFinite", N_isFinite);
#define N(o, f) object(#o)->put(atom(#f)).v = Val(static_cast<Obj*>(own(new Nat(N_##o##_##f))));
		NATIVES(N)
#undef N
		Obj* m = object("Math");
		m->put(atom("PI")).v = Val(3.14159265358979323846), m->put(atom("E")).v = Val(2.71828182845904523536), m->put(atom("SQRT2")).v = Val(1.41421356237309504880), m->put(atom("LN2")).v = Val(0.69314718055994530942);
		m->put(atom("SQRT1_2")).v = Val(0.70710678118654752440), m->put(atom("LN10")).v = Val(2.30258509299404568402);
		object("Symbol")->put(atom("toPrimitive")).v = Val(text("@@toPrimitive")), object("Symbol")->put(atom("iterator")).v = Val(text("@@iterator"));
		global("Infinity") = Val(double(INFINITY)), global("NaN") = Val(double(NAN)), global("console") = Val(hollow), global("undefined") = Val();
	}
	~Machine() {
		while (cells) { Cell* c = cells; cells = c->next; release(c); }
	}

	// --- memory
	static void release(Cell* c) {
		switch (c->what) {
			case Cell::STR: delete static_cast<Str*>(c); break;
			case Cell::OBJ: delete static_cast<Obj*>(c); break;
			case Cell::ARR: delete static_cast<Arr*>(c); break;
			case Cell::FUN: delete static_cast<Fun*>(c); break;
			case Cell::NAT: delete static_cast<Nat*>(c); break;
			case Cell::COLL: delete static_cast<Coll*>(c); break;
			case Cell::REX: delete static_cast<Rex*>(c); break;
			case Cell::ENV: delete static_cast<Env*>(c); break;
			case Cell::PAIR: delete static_cast<Pair*>(c); break;
		}
	}
	static size_t weight(const Cell* c) {
		switch (c->what) {
			case Cell::STR: return sizeof(Str) + (static_cast<const Str*>(c)->a ? 0 : static_cast<const Str*>(c)->s.capacity());
			case Cell::ARR: return sizeof(Arr) + static_cast<const Arr*>(c)->v.capacity() * sizeof(Val) + static_cast<const Obj*>(c)->list.capacity() * sizeof(Prop);
			case Cell::ENV: return sizeof(Env) + static_cast<const Env*>(c)->v.capacity() * sizeof(Val);
			case Cell::PAIR: return sizeof(Pair);
			case Cell::COLL: return sizeof(Coll) + static_cast<const Coll*>(c)->k.capacity() * 3 * sizeof(Val);
			default: return sizeof(Fun) + static_cast<const Obj*>(c)->list.capacity() * sizeof(Prop);
		}
	}
	template <class C> C* own(C* c) {
		c->next = cells, cells = c;
		bytes += weight(c) + 16;
		if (bytes > sweptAt + kMost) fail("this page takes too much memory");
		return c;
	}
	/// Between two calls of the window: nothing is held but what the page's own names lead to.
	void sweep() {
		std::vector<Cell*> left;
		auto see = [&](Cell* c) { if (c && !c->seen) c->seen = true, left.push_back(c); };
		auto val = [&](const Val& v) { if (v.t == T_STR) see(v.s); else if (v.t == T_OBJ) see(v.o); else if (v.t == T_ACC) see(v.p); };
		for (const Val& v : globals) val(v);
		for (Str* s : atomStr) see(s);
		for (const auto& n : constants) see(n);
		for (const Str* s : chars_) see(const_cast<Str*>(s));
		see(hollow);
		while (!left.empty()) {
			Cell* c = left.back();
			left.pop_back();
			switch (c->what) {
				case Cell::STR: see(static_cast<Str*>(c)->a), see(static_cast<Str*>(c)->b); continue;
				case Cell::ENV: see(static_cast<Env*>(c)->up); for (const Val& v : static_cast<Env*>(c)->v) val(v); continue;
				case Cell::PAIR: val(static_cast<Pair*>(c)->get), val(static_cast<Pair*>(c)->set); continue;
				case Cell::ARR: for (const Val& v : static_cast<Arr*>(c)->v) val(v); break;
				case Cell::FUN: see(static_cast<Fun*>(c)->env); break;
				case Cell::COLL: for (const Val& v : static_cast<Coll*>(c)->k) val(v); for (const Val& v : static_cast<Coll*>(c)->v) val(v); break;
				default: break;
			}
			for (const Prop& p : static_cast<Obj*>(c)->list) val(p.v);
		}
		bytes = 0;
		for (Cell** c = &cells; *c;) {
			Cell* q = *c;
			if (q->seen) q->seen = false, bytes += weight(q) + 16, c = &q->next;
			else *c = q->next, release(q);
		}
		sweptAt = bytes;
	}
	std::vector<Str*> constants;

	// --- texts and names
	Str* text(std::string s) {
		if (s.size() == 1 && !(s[0] & 0x80)) {  // the letters, once
			const Str*& c = chars_[size_t(s[0])];
			if (!c) c = own(new Str(std::move(s)));
			return const_cast<Str*>(c);
		}
		return own(new Str(std::move(s)));
	}
	int atom(const std::string& s) {
		const auto i = atoms.find(s);
		if (i != atoms.end()) return i->second;
		const int n = int(atomStr.size());
		Str* t = own(new Str(s));  // no more room: it is not in `atoms` either
		atoms.emplace(s, n);
		t->atom = n, atomStr.push_back(t);
		int v = -1;
		if (!s.empty() && s.size() < 10 && (s[0] != '0' || s.size() == 1)) {
			v = 0;
			for (const char c : s) { if (c < '0' || c > '9') { v = -1; break; } v = v * 10 + (c - '0'); }
		}
		atomInt.push_back(v);
		return n;
	}
	int atom(Str* s) { return s->atom >= 0 ? s->atom : (s->atom = atom(s->text())); }
	std::vector<int> small_;
	int atom(double n) {
		const int k = n >= 0.0 && n < 512.0 && n == std::floor(n) ? int(n) : -1;
		if (k < 0) return atom(numText(n));
		if (small_.empty()) small_.assign(512, -1);
		int& a = small_[size_t(k)];
		return a >= 0 ? a : a = atom(std::to_string(k));
	}
	int keyOf(const Val& k) { return k.t == T_STR ? atom(k.s) : k.t == T_NUM ? atom(k.n) : atom(str(k)); }
	int globalSlot(int name) {
		const auto i = globalAt.find(name);
		if (i != globalAt.end()) return i->second;
		Val none;
		none.t = T_FREE;
		globals.push_back(none), globalName.push_back(name);
		return globalAt[name] = int(globals.size()) - 1;
	}
	Val& global(const char* n) { return globals[size_t(globalSlot(atom(std::string(n))))]; }

	// --- errors
	[[noreturn]] void fail(const std::string& s) {
		Obj* o = new Obj;
		o->next = cells, cells = o, o->error = true;
		Str* t = new Str(s);
		t->next = cells, cells = t;
		Prop& p = o->put(W_message);
		p.v = Val(t), p.hidden = true;
		throw Thrown{Val(o)};
	}
	void tick() {
		if ((++turns & 0x3FFF) == 0 && seconds() > stopAt) fail("this page does not come back");
	}

	// --- from one kind to another
	static bool truth(const Val& v) {
		switch (v.t) {
			case T_BOOL: return v.b;
			case T_NUM: return v.n != 0.0 && !std::isnan(v.n);
			case T_STR: return v.s->size > 0;
			case T_OBJ: return true;
			default: return false;
		}
	}
	double num(const Val& v) {
		switch (v.t) {
			case T_NUM: return v.n;
			case T_NULL: return 0.0;
			case T_BOOL: return v.b ? 1.0 : 0.0;
			case T_STR: return readNumber(v.s->text(), true);
			case T_OBJ: return v.o == hollow ? 0.0 : readNumber(str(v), true);
			default: return NAN;
		}
	}
	std::string str(const Val& v) {
		switch (v.t) {
			case T_STR: return v.s->text();
			case T_NUM: return numText(v.n);
			case T_BOOL: return v.b ? "true" : "false";
			case T_NULL: return "null";
			case T_OBJ:
				if (v.o == hollow) return "0";
				if (v.o->what == Cell::ARR) return join(static_cast<Arr*>(v.o), ",");
				if (v.o->what == Cell::FUN || v.o->what == Cell::NAT) return "function";
				if (v.o->error) { const int i = v.o->find(W_message); return "Error" + (i >= 0 ? ": " + str(v.o->list[size_t(i)].v) : std::string()); }
				if (v.o->what == Cell::REX) return "/pattern/";
				return "[object Object]";
			default: return "undefined";
		}
	}
	Str* asText(const Val& v) {
		if (v.t == T_STR) return v.s;
		if (v.t == T_NUM && v.n >= 0.0 && v.n < 512.0 && v.n == std::floor(v.n)) return atomStr[size_t(atom(v.n))];
		return text(str(v));
	}
	Str* add(Str* a, Str* b) {
		if (!a->size) return b;
		if (!b->size) return a;
		if (a->size + b->size > 256) return own(new Str(a, b));
		std::string s;
		s.reserve(a->size + b->size), s += a->text(), s += b->text();
		return text(std::move(s));
	}
	std::string join(Arr* a, const std::string& by) {
		std::string o;
		if (deep > kDeep) return o;
		deep++;
		for (size_t i = 0; i < a->v.size(); i++) {
			if (i) o += by;
			const Val& q = a->v[i];
			if (q.t == T_STR) o += q.s->text(); else if (!q.none()) o += str(q);
		}
		deep--;
		return o;
	}
	static bool same(const Val& a, const Val& b) {
		if (a.t != b.t) return false;
		switch (a.t) {
			case T_NUM: return a.n == b.n;
			case T_BOOL: return a.b == b.b;
			case T_STR: return a.s == b.s || (a.s->size == b.s->size && a.s->text() == b.s->text());
			case T_OBJ: return a.o == b.o;
			default: return true;
		}
	}
	bool alike(const Val& a, const Val& b) {  // ==
		if (a.t == b.t) return same(a, b);
		if (a.none() || b.none()) return a.none() && b.none();
		if (a.t == T_OBJ) return b.t == T_STR ? str(a) == b.s->text() : num(a) == num(b);
		if (b.t == T_OBJ) return a.t == T_STR ? str(b) == a.s->text() : num(a) == num(b);
		return num(a) == num(b);
	}
	Val list(std::vector<Val> v = {}) { Arr* a = new Arr; a->v = std::move(v); return Val(static_cast<Obj*>(own(a))); }
	/// What can be gone through, as a list.
	Arr* iter(const Val& v) {
		if (v.t == T_OBJ && v.o->what == Cell::ARR) return static_cast<Arr*>(v.o);
		std::vector<Val> o;
		if (v.t == T_STR) {
			if (v.s->ascii()) for (const char c : v.s->text()) o.push_back(Val(text(std::string(1, c))));
			else for (const char32_t c : wide(v.s->text())) { std::string q; put8(q, c); o.push_back(Val(text(q))); }
		}
		else if (v.t == T_OBJ && v.o->what == Cell::COLL) {
			Coll* c = static_cast<Coll*>(v.o);
			for (size_t i = 0; i < c->k.size(); i++) if (c->live[i]) o.push_back(c->map ? list({c->k[i], c->v[i]}) : c->k[i]);
		}
		else if (v.t != T_OBJ || v.o != hollow) fail(str(v).substr(0, 40) + " is not iterable");
		return static_cast<Arr*>(list(std::move(o)).o);
	}

	// --- properties
	Val got(const Val& v, const Val& self) { return v.t != T_ACC ? v : v.p->get.t == T_OBJ ? call(v.p->get, self, nullptr, 0) : Val(); }
	Val get(const Val& o, int key, int* guess = nullptr) {
		if (o.t == T_OBJ) {
			Obj* q = o.o;
			if (guess && *guess < int(q->list.size()) && q->list[size_t(*guess)].key == key) return got(q->list[size_t(*guess)].v, o);
			if (key == W_length) {
				if (q->what == Cell::ARR) return Val(double(static_cast<Arr*>(q)->v.size()));
				if (q->what == Cell::FUN) return Val(double(static_cast<Fun*>(q)->p->np));
			}
			if (key == W_size && q->what == Cell::COLL) return Val(double(static_cast<Coll*>(q)->count));
			if (key == W_lastIndex && q->what == Cell::REX) return Val(double(static_cast<Rex*>(q)->last));
			if (q == hollow) return o;
			if (q->what == Cell::ARR && atomInt[size_t(key)] >= 0) { const auto& v = static_cast<Arr*>(q)->v; const size_t i = size_t(atomInt[size_t(key)]); return i < v.size() ? v[i] : Val(); }
			const int i = q->find(key);
			if (i < 0) return Val();
			if (guess) *guess = i;
			return got(q->list[size_t(i)].v, o);
		}
		if (o.t == T_STR) {
			if (key == W_length) return Val(o.s->ascii() ? double(o.s->size) : double(wide(o.s->text()).size()));
			if (atomInt[size_t(key)] >= 0) return letter(o.s, atomInt[size_t(key)]);
			return Val();
		}
		if (o.none()) fail("nothing has no \"" + atomStr[size_t(key)]->text() + "\"");
		return Val();
	}
	Val letter(Str* s, int i) {
		if (i < 0) return Val();
		if (s->ascii()) return i < int(s->size) ? Val(text(std::string(1, s->text()[size_t(i)]))) : Val();
		const std::u32string w = wide(s->text());
		return i < int(w.size()) ? Val(text(narrow(w, size_t(i), 1))) : Val();
	}
	Val at(const Val& o, const Val& k) {
		if (k.t == T_NUM && k.n >= 0.0 && k.n == std::floor(k.n) && k.n < 1e9) {
			if (o.t == T_OBJ && o.o->what == Cell::ARR) { const auto& v = static_cast<Arr*>(o.o)->v; return k.n < double(v.size()) ? v[size_t(k.n)] : Val(); }
			if (o.t == T_STR) return letter(o.s, int(k.n));
		}
		if (o.none()) fail("nothing has no \"" + str(k) + "\"");
		return get(o, keyOf(k));
	}
	void put(const Val& o, int key, const Val& v, int* guess = nullptr) {
		if (o.t != T_OBJ) { if (o.none()) fail("nothing takes no \"" + atomStr[size_t(key)]->text() + "\""); return; }
		Obj* q = o.o;
		if (q == hollow) return;
		if (q->what == Cell::ARR) {
			if (atomInt[size_t(key)] >= 0) return putAt(static_cast<Arr*>(q), size_t(atomInt[size_t(key)]), v);
			if (key == W_length) return void(static_cast<Arr*>(q)->v.resize(size_t(std::max(0.0, num(v)))));
		}
		if (key == W_lastIndex && q->what == Cell::REX) return void(static_cast<Rex*>(q)->last = int(num(v)));
		Prop* p = guess && *guess < int(q->list.size()) && q->list[size_t(*guess)].key == key ? &q->list[size_t(*guess)] : nullptr;
		if (!p) {
			p = &q->put(key);
			if (guess) *guess = int(p - q->list.data());
		}
		if (p->v.t == T_ACC) {
			Val a = v;
			const Val f = p->v.p->set;
			if (f.t == T_OBJ) call(f, o, &a, 1);
		}
		else if (!p->still) p->v = v;
	}
	void putAt(Arr* a, size_t i, const Val& v) {
		if (i >= a->v.size()) {
			if (i > 20000000) fail("a list too long");
			bytes += (i + 1 - a->v.size()) * sizeof(Val);
			if (bytes > sweptAt + kMost) fail("this page takes too much memory");
			a->v.resize(i + 1);
		}
		a->v[i] = v;
	}
	void putAt(const Val& o, const Val& k, const Val& v) {
		if (o.t == T_OBJ && o.o->what == Cell::ARR && k.t == T_NUM && k.n >= 0.0 && k.n == std::floor(k.n)) return putAt(static_cast<Arr*>(o.o), size_t(k.n), v);
		put(o, keyOf(k), v);
	}
	bool has(const Val& o, int key) {
		if (o.t != T_OBJ) return false;
		if (o.o == hollow) return true;
		if (o.o->what == Cell::ARR && atomInt[size_t(key)] >= 0) return size_t(atomInt[size_t(key)]) < static_cast<Arr*>(o.o)->v.size();
		return o.o->find(key) >= 0;
	}
	/// The names in it, those that are numbers first.
	std::vector<int> keys(const Val& o) {
		std::vector<int> r;
		if (o.t == T_STR) { const size_t n = size_t(num(get(o, W_length))); for (size_t i = 0; i < n; i++) r.push_back(atom(double(i))); }
		if (o.t != T_OBJ) return r;
		if (o.o->what == Cell::ARR) for (size_t i = 0; i < static_cast<Arr*>(o.o)->v.size(); i++) r.push_back(atom(double(i)));
		bool numbers = false;
		const size_t from = r.size();
		for (const Prop& p : o.o->list) if (!p.hidden) r.push_back(p.key), numbers = numbers || atomInt[size_t(p.key)] >= 0;
		if (numbers) std::stable_sort(r.begin() + long(from), r.end(), [&](int a, int b) { const unsigned x = unsigned(atomInt[size_t(a)]), y = unsigned(atomInt[size_t(b)]); return x < y; });  // -1: after them all, as they came
		return r;
	}
	Val object() { return Val(own(new Obj)); }
	void copy(const Val& to, const Val& from) {
		if (from.t != T_OBJ && from.t != T_STR) return;
		for (const int k : keys(from)) put(to, k, get(from, k));
	}

	// --- calls
	Val call(const Val& f, const Val& self, const Val* args, int n) {
		if (f.t != T_OBJ || (f.o->what != Cell::FUN && f.o->what != Cell::NAT)) fail("not a function");
		if (top + n + 8 >= places.data() + places.size()) fail("too many calls");
		Val* base = top;
		for (int i = 0; i < n; i++) base[i] = args[i];
		top += n;
		return enter(f.o, self, base, n);
	}
	/// The arguments are the last on the places, from `base`: they go when it comes back.
	Val enter(Obj* f, const Val& self, Val* base, int n) {
		if (f->what == Cell::NAT) {
			const Val r = native(static_cast<Nat*>(f), self, base, n, false);
			top = base;
			return r;
		}
		const Fun* fn = static_cast<Fun*>(f);
		const Proto& p = *fn->p;
		if (base + p.locals + 64 >= places.data() + places.size() || deep > kDeep) fail("too many calls");
		const char here = 0;
		if (std::abs(bottom - &here) > std::ptrdiff_t(kStack)) fail("too many calls");
		tick();
		Val rest;
		if (p.rest >= 0) rest = list(n > p.rest ? std::vector<Val>(base + p.rest, base + n) : std::vector<Val>());
		for (int i = n; i < p.locals; i++) base[i] = Val();
		if (n > p.np) for (int i = p.np; i < std::min(n, p.locals); i++) base[i] = Val();
		if (p.rest >= 0) base[p.rest] = rest;
		top = base + p.locals;
		Frame q{base, p.env ? own(new Env(fn->env, p.env)) : fn->env, self, f, Val()};
		deep++;
		try { run(p.body, q); }
		catch (const Thrown&) {
			if (way.size() < 300) way += " < " + (p.name.empty() ? std::string("?") : p.name) + ":" + std::to_string(p.line);
			throw;
		}
		deep--, top = base;
		return q.ret;
	}
	int arguments(const Node* n, bool spread, Frame& f) {
		int k = 0;
		for (int i = 0; i < n->n; i++) {
			const Node* q = n->l[i];
			if (spread && q->op == X_SPREAD) {
				const Arr* a = iter(ev(q->x, f));
				if (top + a->v.size() + 64 >= places.data() + places.size()) fail("too many arguments");
				for (const Val& v : a->v) *top++ = v, k++;
			}
			else {
				const Val v = ev(q, f);
				if (top + 64 >= places.data() + places.size()) fail("too many calls");
				*top++ = v, k++;
			}
		}
		return k;
	}

	// --- signs
	Val sign(int op, const Val& a, const Val& b) {
		switch (op) {
			case X_ADD:
				if (a.t == T_NUM && b.t == T_NUM) return Val(a.n + b.n);
				if (a.t == T_STR || b.t == T_STR || a.t == T_OBJ || b.t == T_OBJ) {
					if ((a.t == T_OBJ && a.o == hollow) || (b.t == T_OBJ && b.o == hollow)) if (a.t != T_STR && b.t != T_STR) return Val(num(a) + num(b));
					return Val(add(asText(a), asText(b)));
				}
				return Val(num(a) + num(b));
			case X_SUB: return Val(num(a) - num(b));
			case X_MUL: return Val(num(a) * num(b));
			case X_DIV: return Val(num(a) / num(b));
			case X_MOD: return Val(std::fmod(num(a), num(b)));
			case X_POW: return Val(power(num(a), num(b)));
			case X_EQ: return Val::yes(alike(a, b));
			case X_NE: return Val::yes(!alike(a, b));
			case X_SAME: return Val::yes(same(a, b));
			case X_DIFF: return Val::yes(!same(a, b));
			case X_LT: return a.t == T_STR && b.t == T_STR ? Val::yes(a.s->text() < b.s->text()) : Val::yes(num(a) < num(b));
			case X_GT: return a.t == T_STR && b.t == T_STR ? Val::yes(a.s->text() > b.s->text()) : Val::yes(num(a) > num(b));
			case X_LE: return a.t == T_STR && b.t == T_STR ? Val::yes(a.s->text() <= b.s->text()) : Val::yes(num(a) <= num(b));
			case X_GE: return a.t == T_STR && b.t == T_STR ? Val::yes(a.s->text() >= b.s->text()) : Val::yes(num(a) >= num(b));
			case X_BAND: return Val(double(bits(num(a)) & bits(num(b))));
			case X_BOR: return Val(double(bits(num(a)) | bits(num(b))));
			case X_BXOR: return Val(double(bits(num(a)) ^ bits(num(b))));
			case X_SHL: return Val(double(static_cast<int32_t>(static_cast<uint32_t>(bits(num(a))) << (bits(num(b)) & 31))));
			case X_SHR: return Val(double(bits(num(a)) >> (bits(num(b)) & 31)));
			case X_USHR: return Val(double(static_cast<uint32_t>(bits(num(a))) >> (bits(num(b)) & 31)));
			case X_IN: return Val::yes(has(b, keyOf(a)));
		}
		return Val();
	}
	static double power(double a, double b) { return std::isnan(b) || (std::isinf(b) && std::fabs(a) == 1.0) ? NAN : std::pow(a, b); }  // C says 1

	// --- the tree
	static Env* far(Env* q, int n) { while (n--) q = q->up; return q; }
	Val ev(const Node* n, Frame& f) {
		switch (n->op) {
			case X_NONE: case X_UNDEF: return Val();
			case X_NUM: case X_STR: return n->v;
			case X_NIL: return Val::nil();
			case X_YES: return Val::yes(true);
			case X_NO: return Val::yes(false);
			case X_REGEX: return Val(static_cast<Obj*>(own(new Rex(pattern(protoStr[size_t(n->a)]->text(), protoStr[size_t(n->b)]->text())))));
			case X_LOC: return f.r[n->a];
			case X_ENV: return far(f.env, n->a)->v[size_t(n->b)];
			case X_GLO: {
				const Val& v = globals[size_t(n->a)];
				if (v.t == T_FREE) fail(atomStr[size_t(globalName[size_t(n->a)])]->text() + " is not defined");
				return v;
			}
			case X_SETLOC: return f.r[n->a] = ev(n->x, f);
			case X_SETENV: { const Val v = ev(n->x, f); return far(f.env, n->a)->v[size_t(n->b)] = v; }
			case X_SETGLO: {
				const Val v = ev(n->x, f);
				if (globals[size_t(n->a)].t == T_FREE) fail(atomStr[size_t(globalName[size_t(n->a)])]->text() + " is not defined");
				return globals[size_t(n->a)] = v;
			}
			case X_DEFGLO: { const Val v = ev(n->x, f); return globals[size_t(n->a)] = v; }
			case X_SELF: return f.self;
			case X_CALLEE: return Val(f.callee);
			case X_TEXT: return written(n, f);
			case X_LIST: {
				Val* const base = top;
				const int k = arguments(n, true, f);
				Arr* a = new Arr;
				a->v.assign(base, base + k), top = base;
				return Val(static_cast<Obj*>(own(a)));
			}
			case X_OBJ: return make(n, f);
			case X_GET: { const Val o = ev(n->x, f); return get(o, n->a, &n->guess); }
			case X_AT: { const Val o = ev(n->x, f), k = ev(n->y, f); return at(o, k); }
			case X_PUT: { const Val o = ev(n->x, f), v = ev(n->y, f); put(o, n->a, v, &n->guess); return v; }
			case X_PUTAT: { const Val o = ev(n->x, f), k = ev(n->y, f), v = ev(n->z, f); putAt(o, k, v); return v; }
			case X_UPD: return update(n, f);
			case X_DEL: { const Val o = ev(n->x, f); if (o.t == T_OBJ) o.o->drop(n->a); return Val::yes(true); }
			case X_DELAT: {
				const Val o = ev(n->x, f);
				const int key = keyOf(ev(n->y, f));
				if (o.t != T_OBJ) return Val::yes(true);
				if (o.o->what == Cell::ARR && atomInt[size_t(key)] >= 0) {  // nothing is left there; the list stays as long
					std::vector<Val>& v = static_cast<Arr*>(o.o)->v;
					if (size_t(atomInt[size_t(key)]) < v.size()) v[size_t(atomInt[size_t(key)])] = Val();
				}
				else o.o->drop(key);
				return Val::yes(true);
			}
			case X_ADD: {
				const Val a = ev(n->x, f), b = ev(n->y, f);
				return a.t == T_NUM && b.t == T_NUM ? Val(a.n + b.n) : sign(X_ADD, a, b);
			}
			case X_SUB: { const Val a = ev(n->x, f), b = ev(n->y, f); return Val(num(a) - num(b)); }
			case X_MUL: { const Val a = ev(n->x, f), b = ev(n->y, f); return Val(num(a) * num(b)); }
			case X_DIV: { const Val a = ev(n->x, f), b = ev(n->y, f); return Val(num(a) / num(b)); }
			case X_AND: { const Val v = ev(n->x, f); return truth(v) ? ev(n->y, f) : v; }
			case X_OR: { const Val v = ev(n->x, f); return truth(v) ? v : ev(n->y, f); }
			case X_ELSE: { const Val v = ev(n->x, f); return v.none() ? ev(n->y, f) : v; }
			case X_COND: return truth(ev(n->x, f)) ? ev(n->y, f) : ev(n->z, f);
			case X_NOT: return Val::yes(!truth(ev(n->x, f)));
			case X_NEG: return Val(-num(ev(n->x, f)));
			case X_POS: return Val(num(ev(n->x, f)));
			case X_BNOT: return Val(double(~bits(num(ev(n->x, f)))));
			case X_TYPEOF: return Val(text(kindOf(ev(n->x, f))));
			case X_TYPEOFGLO: return Val(text(kindOf(globals[size_t(n->a)])));
			case X_VOID: ev(n->x, f); return Val();
			case X_SEQ: { Val v; for (int i = 0; i < n->n; i++) v = ev(n->l[i], f); return v; }
			case X_FUN: return Val(static_cast<Obj*>(own(new Fun(unit[size_t(n->a)], f.env))));
			case X_CALL: {
				const Val g = ev(n->x, f);
				Val* const base = top;
				const int k = arguments(n, n->a != 0, f);
				if (g.t != T_OBJ || (g.o->what != Cell::FUN && g.o->what != Cell::NAT)) fail((n->x->op == X_GLO ? atomStr[size_t(globalName[size_t(n->x->a)])]->text() : n->x->op == X_GET ? atomStr[size_t(n->x->a)]->text() : std::string("this")) + " is not a function");
				return enter(g.o, Val(), base, k);
			}
			case X_METH: case X_METHAT: {
				const Val o = ev(n->x, f);
				const int key = n->op == X_METH ? n->b : keyOf(ev(n->y, f));
				Val* const base = top;
				Val g;
				const bool own_ = o.t == T_OBJ && (o.o->what == Cell::OBJ || o.o->what == Cell::FUN || o.o->what == Cell::NAT || (key >= W_COUNT));
				if (o.none()) fail("nothing has no \"" + atomStr[size_t(key)]->text() + "\"");
				if (own_) g = get(o, key, &n->guess);
				const int k = arguments(n, n->a != 0, f);
				if (g.t == T_OBJ && (g.o->what == Cell::FUN || g.o->what == Cell::NAT)) return enter(g.o, o, base, k);
				if (key >= W_COUNT) fail("." + atomStr[size_t(key)]->text() + " is not a function");
				const Val r = method(o, key, base, k);
				top = base;
				return r;
			}
			case X_NEW: {
				const Val g = ev(n->x, f);
				Val* const base = top;
				const int k = arguments(n, n->a != 0, f);
				if (g.t != T_OBJ || (g.o->what != Cell::FUN && g.o->what != Cell::NAT)) fail("not something that can be made");
				if (g.o->what == Cell::NAT) { const Val r = native(static_cast<Nat*>(g.o), Val(), base, k, true); top = base; return r; }
				const Val self = object(), r = enter(g.o, self, base, k);
				return r.t == T_OBJ ? r : self;
			}
			case X_ITER: return Val(static_cast<Obj*>(iter(ev(n->x, f))));
			case X_DEFV: { const Val v = ev(n->x, f); return v.t == T_UNDEF ? ev(n->y, f) : v; }
			case X_TAIL: { const Arr* a = iter(ev(n->x, f)); return list(size_t(n->a) < a->v.size() ? std::vector<Val>(a->v.begin() + n->a, a->v.end()) : std::vector<Val>()); }
			case X_OTHERS: {
				const Val o = ev(n->x, f), r = object();
				copy(r, o);
				for (int i = 0; i < n->n; i++) r.o->drop(atom(n->l[i]->v.s));
				return r;
			}
			default:
				if (n->op >= X_ADD && n->op <= X_IN) { const Val a = ev(n->x, f), b = ev(n->y, f); return sign(n->op, a, b); }
				fail("a node that is not known");
		}
	}
	__attribute__((noinline)) Val written(const Node* n, Frame& f) {  // apart: ev() calls itself, and has to stay small
		Str* s = nullptr;
		std::string small;
		for (int i = 0; i < n->n; i++) {
			const Val v = ev(n->l[i], f);
			if (v.t == T_STR && v.s->size > 256) {
				if (!small.empty()) { Str* q = text(std::move(small)); s = s ? add(s, q) : q, small.clear(); }
				s = s ? add(s, v.s) : v.s;
			}
			else if (v.t == T_STR) small += v.s->text();
			else small += str(v);
		}
		if (small.empty() && s) return Val(s);
		Str* q = text(std::move(small));
		return Val(s ? add(s, q) : q);
	}
	__attribute__((noinline)) Val make(const Node* n, Frame& f) {
		const Val o = object();
		o.o->list.reserve(size_t(n->n));
		for (int i = 0; i < n->n; i++) {
			const Node* q = n->l[i];
			switch (q->op) {
				case X_PROP: { const Val v = ev(q->x, f); o.o->put(q->a).v = v; break; }
				case X_PROPAT: { const Val k = ev(q->x, f), v = ev(q->y, f); o.o->put(keyOf(k)).v = v; break; }
				case X_SPREAD: copy(o, ev(q->x, f)); break;
				default: {
					const Val g = ev(q->x, f);
					Prop& p = o.o->put(q->a);
					if (p.v.t != T_ACC) { Pair* c = own(new Pair); p.v.t = T_ACC, p.v.p = c; }
					(q->op == X_GETTER ? p.v.p->get : p.v.p->set) = g;
				}
			}
		}
		bytes += size_t(n->n) * sizeof(Prop);
		return o;
	}
	Val update(const Node* n, Frame& f) {
		const Node* t = n->x;
		Val o, k, a;
		if (t->op == X_GET) o = ev(t->x, f), a = get(o, t->a, &t->guess);
		else if (t->op == X_AT) o = ev(t->x, f), k = ev(t->y, f), a = at(o, k);
		else a = ev(t, f);
		const Val v = ev(n->y, f), r = sign(n->a, a, v);
		switch (t->op) {
			case X_GET: put(o, t->a, r, &t->guess); break;
			case X_AT: putAt(o, k, r); break;
			case X_LOC: f.r[t->a] = r; break;
			case X_ENV: far(f.env, t->a)->v[size_t(t->b)] = r; break;
			case X_GLO: globals[size_t(t->a)] = r; break;
			default: fail("nothing to change there");
		}
		return n->b ? Val(num(a)) : r;
	}
	static const char* kindOf(const Val& v) {
		switch (v.t) {
			case T_BOOL: return "boolean";
			case T_NUM: return "number";
			case T_STR: return "string";
			case T_NULL: return "object";
			case T_OBJ: return v.o->what == Cell::FUN || v.o->what == Cell::NAT ? "function" : "object";
			default: return "undefined";
		}
	}
	/// A statement: why it stops.
	Stop run(const Node* n, Frame& f) {
		switch (n->op) {
			case X_NONE: return GOES;
			case X_BLOCK:
				for (int i = 0; i < n->n; i++) if (const Stop s = run(n->l[i], f)) return s;
				return GOES;
			case X_IF: return run(truth(ev(n->x, f)) ? n->y : n->z, f);
			case X_FOR:
				while (n->x->op == X_NONE || truth(ev(n->x, f))) {
					tick();
					const Stop s = run(n->z, f);
					if (s == BREAK) break;
					if (s == RETURN) return s;
					if (n->a) { Env* q = own(new Env(f.env->up, 0)); q->v = f.env->v, f.env = q; }  // each turn keeps its own
					ev(n->y, f);
				}
				return GOES;
			case X_DO:
				do {
					tick();
					const Stop s = run(n->x, f);
					if (s == BREAK) break;
					if (s == RETURN) return s;
				} while (truth(ev(n->y, f)));
				return GOES;
			case X_FOROF: {
				Arr* a = iter(ev(n->x, f));
				for (size_t i = 0; i < a->v.size(); i++) {
					tick(), f.r[n->a] = a->v[i];
					const Stop s = run(n->y, f);
					if (s == BREAK) break;
					if (s == RETURN) return s;
				}
				return GOES;
			}
			case X_FORIN: {
				const Val o = ev(n->x, f);
				for (const int k : keys(o)) {
					if (o.t == T_OBJ && !has(o, k)) continue;
					tick(), f.r[n->a] = Val(atomStr[size_t(k)]);
					const Stop s = run(n->y, f);
					if (s == BREAK) break;
					if (s == RETURN) return s;
				}
				return GOES;
			}
			case X_RET: f.ret = ev(n->x, f); return RETURN;
			case X_BRK: return BREAK;
			case X_CONT: return CONTINUE;
			case X_THROW: throw Thrown{ev(n->x, f)};
			case X_TRY: {
				Env* const env = f.env;
				Val* const was = top;
				const int d = deep;
				Stop s = GOES;
				bool bad = false;
				Thrown out;
				try { s = run(n->x, f); }
				catch (const Thrown& t) { bad = true, out = t; }
				f.env = env;
				if (bad) {
					top = was, deep = d;
					if (n->y->op != X_NONE) {
						bad = false, way.clear(), f.r[n->a] = out.v;
						try { s = run(n->y, f); }
						catch (const Thrown& t) { bad = true, out = t, top = was, deep = d; }
						f.env = env;
					}
				}
				if (const Stop q = run(n->z, f)) return q;
				if (bad) throw out;
				return s;
			}
			case X_SWITCH: {
				const Val v = ev(n->x, f);
				int from = -1;
				for (int i = 0; i < n->n && from < 0; i++) if (n->l[i]->x->op != X_NONE && same(ev(n->l[i]->x, f), v)) from = i;
				for (int i = 0; i < n->n && from < 0; i++) if (n->l[i]->x->op == X_NONE) from = i;
				for (int i = from; i >= 0 && i < n->n; i++)
					for (int k = 0; k < n->l[i]->n; k++)
						if (const Stop s = run(n->l[i]->l[k], f)) return s == BREAK ? GOES : s;
				return GOES;
			}
			case X_SCOPE: {
				Env* const env = f.env;
				f.env = own(new Env(env, n->a));
				const Stop s = run(n->x, f);
				f.env = env;
				return s;
			}
			default: ev(n, f); return GOES;
		}
	}

	// --- built in
	std::shared_ptr<Regex> pattern(const std::string& p, const std::string& flags) {
		std::shared_ptr<Regex>& r = regexes[flags + "/" + p];
		if (!r) {
			r = std::make_shared<Regex>(wide(p), flags);
			if (!r->bad.empty()) fail("pattern /" + p + "/ : " + r->bad);
		}
		return r;
	}
	/// A text ready to be searched, and its parts as texts.
	struct Look {
		Str* s;
		std::u32string w;
		Chars c;
		explicit Look(Str* q) : s(q) {
			const std::string& t = s->text();
			if (s->ascii()) c.b = t.data(), c.n = int(t.size());
			else w = wide(t), c.w = w.data(), c.n = int(w.size());
		}
		std::string part(int a, int b) const { return b <= a ? std::string() : c.w ? narrow(w, size_t(a), size_t(b - a)) : s->text().substr(size_t(a), size_t(b - a)); }
	};
	Val matched(const Look& q, const std::vector<int>& cap) {
		std::vector<Val> v;
		for (size_t g = 0; g + 1 < cap.size(); g += 2) v.push_back(cap[g] < 0 || cap[g + 1] < 0 ? Val() : Val(text(q.part(cap[g], cap[g + 1]))));
		const Val r = list(std::move(v));
		r.o->put(W_index).v = Val(double(cap[0]));
		return r;
	}
	Val exec(Rex* x, Str* s) {
		const Look q(s);
		std::vector<int> cap;
		const int from = x->r->global ? x->last : 0;
		if (from > q.c.n || !x->r->search(q.c, from, cap)) return x->last = 0, Val::nil();
		if (x->r->global) x->last = cap[1] > cap[0] ? cap[1] : cap[1] + 1;
		return matched(q, cap);
	}
	Rex* rexOf(const Val& v) { return v.t == T_OBJ && v.o->what == Cell::REX ? static_cast<Rex*>(v.o) : nullptr; }
	std::string replaced(Str* s, const Val& what, const Val& by, bool all) {
		const Look q(s);
		std::shared_ptr<Regex> r;
		std::u32string word;
		if (Rex* x = rexOf(what)) r = x->r, all = r->global;
		else word = wide(str(what));
		std::string o, with = by.t == T_OBJ ? std::string() : str(by);
		std::vector<int> cap;
		int at = 0;
		for (int from = 0; from <= q.c.n;) {
			if (r) { if (!r->search(q.c, from, cap)) break; }
			else {
				int i = from;
				const int n = int(word.size());
				for (; i + n <= q.c.n; i++) { int k = 0; while (k < n && q.c.at(i + k) == word[size_t(k)]) k++; if (k == n) break; }
				if (i + n > q.c.n) break;
				cap = {i, i + n};
			}
			o += q.part(at, cap[0]);
			if (by.t == T_OBJ) {
				std::vector<Val> a;
				for (size_t g = 0; g + 1 < cap.size(); g += 2) a.push_back(cap[g] < 0 ? Val() : Val(text(q.part(cap[g], cap[g + 1]))));
				a.push_back(Val(double(cap[0]))), a.push_back(Val(s));
				o += str(call(by, Val(), a.data(), int(a.size())));
			}
			else for (size_t i = 0; i < with.size(); i++) {
				if (with[i] != '$' || i + 1 >= with.size()) { o += with[i]; continue; }
				const char c = with[i + 1];
				if (c == '$') o += '$', i++;
				else if (c == '&') o += q.part(cap[0], cap[1]), i++;
				else if (c == '`') o += q.part(0, cap[0]), i++;
				else if (c == '\'') o += q.part(cap[1], q.c.n), i++;
				else if (c >= '1' && c <= '9' && size_t(c - '0') * 2 + 1 < cap.size()) { const size_t g = size_t(c - '0') * 2; if (cap[g] >= 0) o += q.part(cap[g], cap[g + 1]); i++; }
				else o += '$';
			}
			at = cap[1];
			if (cap[1] > cap[0]) from = cap[1];
			else { if (cap[1] < q.c.n) o += q.part(cap[1], cap[1] + 1), at = cap[1] + 1; from = cap[1] + 1; }
			if (!all) break;
		}
		return o + q.part(std::min(at, q.c.n), q.c.n);
	}
	static int place(double v, int n, int none) { return std::isnan(v) ? none : v < 0 ? int(std::max(0.0, n + std::trunc(v))) : int(std::min(double(n), std::trunc(v))); }
	int placeOf(const Val* a, int n, int i, int size, int none) { return i < n && a[i].t != T_UNDEF ? place(num(a[i]), size, 0) : none; }

	Val method(const Val& o, int key, const Val* a, int n) {
		const Val a0 = n > 0 ? a[0] : Val();
		if (key == W_toString || key == W_valueOf) {
			if (key == W_valueOf) return o;
			if (o.t == T_NUM && n && num(a0) != 10.0) {  // in another base: whole numbers
				const int by = int(num(a0));
				if (by < 2 || by > 36) fail("base");
				uint64_t v = uint64_t(std::fabs(o.n));
				std::string s;
				do s.insert(s.begin(), "0123456789abcdefghijklmnopqrstuvwxyz"[v % uint64_t(by)]), v /= uint64_t(by); while (v);
				return Val(text((o.n < 0 ? "-" : "") + s));
			}
			return Val(asText(o));
		}
		if (o.t == T_STR) return ofText(o.s, key, a, n, a0);
		if (o.t == T_NUM && key == W_toFixed) return Val(text(fixed(o.n, n ? int(num(a0)) : 0)));
		if (o.t == T_OBJ) {
			if (o.o == hollow) return o;
			if (key == W_hasOwnProperty) return Val::yes(has(o, keyOf(a0)));
			switch (o.o->what) {
				case Cell::ARR: return ofList(static_cast<Arr*>(o.o), o, key, a, n, a0);
				case Cell::COLL: return ofColl(static_cast<Coll*>(o.o), o, key, a, n, a0);
				case Cell::REX:
					if (key == W_test) return Val::yes(!exec(static_cast<Rex*>(o.o), asText(a0)).none());
					if (key == W_exec) return exec(static_cast<Rex*>(o.o), asText(a0));
					break;
				case Cell::FUN: case Cell::NAT:
					if (key == W_call) return call(o, a0, a + 1, std::max(0, n - 1));
					if (key == W_apply) { const std::vector<Val> v = n > 1 && !a[1].none() ? iter(a[1])->v : std::vector<Val>(); return call(o, a0, v.data(), int(v.size())); }
					break;
				default: break;
			}
		}
		fail("." + atomStr[size_t(key)]->text() + " is not a function");
	}
	Val ofText(Str* s, int key, const Val* a, int n, const Val& a0) {
		const std::string& t = s->text();
		const bool plain = s->ascii();
		auto wideOne = [&] { return wide(t); };
		const int len = plain ? int(t.size()) : int(num(get(Val(s), W_length)));
		auto part = [&](int from, int to) -> Val { return to <= from ? Val(text("")) : Val(text(plain ? t.substr(size_t(from), size_t(to - from)) : narrow(wideOne(), size_t(from), size_t(to - from)))); };
		auto byteOf = [&](int i, int none) -> size_t { const int k = i < n && a[i].t != T_UNDEF ? std::max(0, std::min(len, whole(num(a[i])))) : none; return plain ? size_t(k) : narrow(wideOne(), 0, size_t(k)).size(); };  // the place asked for, in bytes
		switch (key) {
			case W_slice: return part(placeOf(a, n, 0, len, 0), placeOf(a, n, 1, len, len));
			case W_substring: { const int x = std::max(0, std::min(len, n ? whole(num(a0)) : 0)), y = n > 1 && a[1].t != T_UNDEF ? std::max(0, std::min(len, whole(num(a[1])))) : len; return x <= y ? part(x, y) : part(y, x); }
			case W_substr: { const int x = placeOf(a, n, 0, len, 0); return part(x, n > 1 && a[1].t != T_UNDEF ? x + std::max(0, std::min(len - x, whole(num(a[1])))) : len); }
			case W_charAt: { const Val v = letter(s, whole(num(a0))); return v.t == T_STR ? v : Val(text("")); }
			case W_at: { const int i = whole(num(a0)); return letter(s, i < 0 ? len + i : i); }
			case W_charCodeAt: case W_codePointAt: { const int i = n ? whole(num(a0)) : 0; if (i < 0 || i >= len) return key == W_charCodeAt ? Val(double(NAN)) : Val(); return Val(double(plain ? char32_t(static_cast<unsigned char>(t[size_t(i)])) : wideOne()[size_t(i)])); }
			case W_includes: return Val::yes(t.find(str(a0), byteOf(1, 0)) != std::string::npos);
			case W_startsWith: { const std::string q = str(a0); return Val::yes(!t.compare(byteOf(1, 0), q.size(), q)); }
			case W_endsWith: { const std::string q = str(a0); const size_t end = byteOf(1, len); return Val::yes(end >= q.size() && !t.compare(end - q.size(), q.size(), q)); }
			case W_indexOf: case W_lastIndexOf: {
				const std::string q = str(a0);
				const size_t i = key == W_indexOf ? t.find(q, byteOf(1, 0)) : t.rfind(q, n > 1 && !std::isnan(num(a[1])) ? byteOf(1, 0) : std::string::npos);
				if (i == std::string::npos) return Val(-1.0);
				return Val(double(plain ? i : wide(t.substr(0, i)).size()));
			}
			case W_toLowerCase: case W_toUpperCase: {
				std::string o;
				if (plain) { o = t; for (char& c : o) c = char(key == W_toLowerCase ? lowOf(char32_t(c)) : highOf(char32_t(c))); }
				else for (const char32_t c : wideOne()) put8(o, key == W_toLowerCase ? lowOf(c) : highOf(c));
				return Val(text(std::move(o)));
			}
			case W_trim: case W_trimStart: case W_trimEnd: {
				size_t x = 0, y = t.size();
				if (key != W_trimEnd) while (x < y && blank(t[x])) x++;
				if (key != W_trimStart) while (y > x && blank(t[y - 1])) y--;
				return Val(text(t.substr(x, y - x)));
			}
			case W_padStart: case W_padEnd: {
				const int want = std::min(whole(num(a0)), 50000000);
				const std::u32string by = n > 1 ? wide(str(a[1])) : U" ";
				std::string pad;
				if (!by.empty()) for (int i = 0; i < want - len; i++) put8(pad, by[size_t(i) % by.size()]);
				return Val(text(key == W_padStart ? pad + t : t + pad));
			}
			case W_repeat: { std::string o; const int k = whole(num(a0)); if (k < 0 || double(k) * double(t.size()) > 5e7) fail("repeat"); for (int i = 0; i < k; i++) o += t; return Val(text(std::move(o))); }
			case W_concat: { std::string o = t; for (int i = 0; i < n; i++) o += str(a[i]); return Val(text(std::move(o))); }
			case W_localeCompare: { const std::string q = str(a0); return Val(t < q ? -1.0 : t > q ? 1.0 : 0.0); }
			case W_split: {
				std::vector<Val> v;
				if (a0.t == T_UNDEF) return list({Val(s)});
				if (Rex* x = rexOf(a0)) {
					const Look q(s);
					std::vector<int> cap;
					int at = 0;
					for (int from = 0; from < q.c.n && x->r->search(q.c, from, cap);) {
						if (cap[1] == cap[0] && cap[0] >= q.c.n) break;
						if (cap[1] == cap[0] && cap[0] == at) { from = cap[0] + 1; if (from > q.c.n) break; if (!x->r->search(q.c, from, cap) || cap[0] >= q.c.n) break; }
						v.push_back(Val(text(q.part(at, cap[0]))));
						for (size_t g = 2; g + 1 < cap.size(); g += 2) v.push_back(cap[g] < 0 ? Val() : Val(text(q.part(cap[g], cap[g + 1]))));
						at = cap[1], from = std::max(cap[1], cap[0] + 1);
					}
					v.push_back(Val(text(q.part(at, q.c.n))));
				}
				else {
					const std::string q = str(a0);
					if (q.empty()) return Val(static_cast<Obj*>(iter(Val(s))));
					size_t from = 0;
					for (size_t y; (y = t.find(q, from)) != std::string::npos; from = y + q.size()) v.push_back(Val(text(t.substr(from, y - from))));
					v.push_back(Val(text(t.substr(from))));
				}
				if (n > 1 && a[1].t == T_NUM && double(v.size()) > a[1].n) v.resize(size_t(std::max(0.0, a[1].n)));
				return list(std::move(v));
			}
			case W_replace: case W_replaceAll: return Val(text(replaced(s, a0, n > 1 ? a[1] : Val(), key == W_replaceAll)));
			case W_match: case W_matchAll: {
				Rex* x = rexOf(a0);
				Rex own_(x ? x->r : pattern(str(a0), ""));
				if (key == W_match && !own_.r->global) return exec(&own_, s);
				const Look q(s);
				std::vector<Val> v;
				std::vector<int> cap;
				for (int from = 0; from <= q.c.n && own_.r->search(q.c, from, cap); from = cap[1] > cap[0] ? cap[1] : cap[1] + 1) v.push_back(key == W_match ? Val(text(q.part(cap[0], cap[1]))) : matched(q, cap));
				return v.empty() && key == W_match ? Val::nil() : list(std::move(v));
			}
			default: fail("." + atomStr[size_t(key)]->text() + " is not a function of a text");
		}
	}
	/// `f` of an element, its place, the list.
	Val each(const Val& f, const Val& v, size_t i, const Val& o) {
		const Val q[3] = {v, Val(double(i)), o};
		return call(f, Val(), q, 3);
	}
	void order(std::vector<Val>& v, const Val& by) {
		auto after = [&](const Val& x, const Val& y) -> bool {  // is x to be after y
			if (x.t == T_UNDEF || y.t == T_UNDEF) return x.t == T_UNDEF && y.t != T_UNDEF;
			if (by.t != T_OBJ) return str(x) > str(y);
			const Val q[2] = {x, y};
			return num(call(by, Val(), q, 2)) > 0.0;
		};
		std::vector<Val> o(v.size());
		for (size_t w1 = 1; w1 < v.size(); w1 *= 2) {  // two by two: those that are the same stay in their order
			for (size_t a = 0; a < v.size(); a += 2 * w1) {
				size_t i = a, m = std::min(a + w1, v.size()), j = m, e2 = std::min(a + 2 * w1, v.size()), k = a;
				while (i < m && j < e2) o[k++] = after(v[i], v[j]) ? v[j++] : v[i++];
				while (i < m) o[k++] = v[i++];
				while (j < e2) o[k++] = v[j++];
			}
			v.swap(o);
		}
	}
	void flatten(const std::vector<Val>& from, std::vector<Val>& to, int deepness) {
		for (const Val& v : from)
			if (v.t == T_OBJ && v.o->what == Cell::ARR && deepness > 0) flatten(static_cast<Arr*>(v.o)->v, to, deepness - 1);
			else to.push_back(v);
	}
	Val ofList(Arr* l, const Val& o, int key, const Val* a, int n, const Val& a0) {
		std::vector<Val>& v = l->v;
		const int len = int(v.size());
		const auto still = [&](size_t i) { return i < size_t(len) && i < v.size(); };  // gone through as long as it was: what the function adds is not seen
		const auto grown = [&] { bytes += 16 * sizeof(Val); };
		switch (key) {
			case W_map: { std::vector<Val> r; r.reserve(v.size()); for (size_t i = 0; still(i); i++) r.push_back(each(a0, v[i], i, o)); r.resize(size_t(len)); return list(std::move(r)); }
			case W_forEach: for (size_t i = 0; still(i); i++) each(a0, v[i], i, o); return Val();
			case W_filter: { std::vector<Val> r; for (size_t i = 0; still(i); i++) { const Val q = v[i]; if (truth(each(a0, q, i, o))) r.push_back(q); } return list(std::move(r)); }
			case W_some: for (size_t i = 0; still(i); i++) if (truth(each(a0, v[i], i, o))) return Val::yes(true); return Val::yes(false);
			case W_every: for (size_t i = 0; still(i); i++) if (!truth(each(a0, v[i], i, o))) return Val::yes(false); return Val::yes(true);
			case W_find: case W_findIndex:
				for (size_t i = 0; still(i); i++) { const Val q = v[i]; if (truth(each(a0, q, i, o))) return key == W_find ? q : Val(double(i)); }
				return key == W_find ? Val() : Val(-1.0);
			case W_findLast: case W_findLastIndex:
				for (size_t i = v.size(); i-- > 0;) if (i < v.size()) { const Val q = v[i]; if (truth(each(a0, q, i, o))) return key == W_findLast ? q : Val(double(i)); }
				return key == W_findLast ? Val() : Val(-1.0);
			case W_reduce: {
				size_t i = 0;
				Val r;
				if (n > 1) r = a[1]; else { if (v.empty()) fail("reduce of an empty list"); r = v[i++]; }
				for (; still(i); i++) { const Val q[4] = {r, v[i], Val(double(i)), o}; r = call(a0, Val(), q, 4); }
				return r;
			}
			case W_flatMap: { std::vector<Val> r; for (size_t i = 0; still(i); i++) { const Val q = each(a0, v[i], i, o); if (q.t == T_OBJ && q.o->what == Cell::ARR) r.insert(r.end(), static_cast<Arr*>(q.o)->v.begin(), static_cast<Arr*>(q.o)->v.end()); else r.push_back(q); } return list(std::move(r)); }
			case W_flat: { std::vector<Val> r; flatten(v, r, n && a0.t != T_UNDEF ? std::min(50, whole(num(a0))) : 1); return list(std::move(r)); }
			case W_join: return Val(text(join(l, n && a0.t != T_UNDEF ? str(a0) : ",")));
			case W_slice: { const int x = placeOf(a, n, 0, len, 0), y = placeOf(a, n, 1, len, len); return list(x < y ? std::vector<Val>(v.begin() + x, v.begin() + y) : std::vector<Val>()); }
			case W_indexOf: for (int i = placeOf(a, n, 1, len, 0); i < len; i++) if (same(v[size_t(i)], a0)) return Val(double(i)); return Val(-1.0);
			case W_lastIndexOf: for (int i = n > 1 ? std::min(len, placeOf(a, n, 1, len, 0) + (num(a[1]) < -len ? 0 : 1)) : len; i-- > 0;) if (same(v[size_t(i)], a0)) return Val(double(i)); return Val(-1.0);
			case W_includes: for (const Val& q : v) if (same(q, a0) || (q.t == T_NUM && a0.t == T_NUM && std::isnan(q.n) && std::isnan(a0.n))) return Val::yes(true); return Val::yes(false);
			case W_fill: { const int x = placeOf(a, n, 1, len, 0), y = placeOf(a, n, 2, len, len); for (int i = x; i < y; i++) v[size_t(i)] = a0; return o; }
			case W_push: for (int i = 0; i < n; i++) v.push_back(a[i]); grown(); if (v.size() > 20000000) fail("a list too long"); return Val(double(v.size()));
			case W_unshift: v.insert(v.begin(), a, a + n), grown(); return Val(double(v.size()));
			case W_pop: { if (v.empty()) return Val(); const Val r = v.back(); v.pop_back(); return r; }
			case W_shift: { if (v.empty()) return Val(); const Val r = v.front(); v.erase(v.begin()); return r; }
			case W_splice: {
				const int x = placeOf(a, n, 0, len, 0), k = n > 1 ? std::max(0, std::min(len - x, whole(num(a[1])))) : n ? len - x : 0;
				std::vector<Val> r(v.begin() + x, v.begin() + x + k);
				v.erase(v.begin() + x, v.begin() + x + k);
				if (n > 2) v.insert(v.begin() + x, a + 2, a + n);
				return list(std::move(r));
			}
			case W_concat: { std::vector<Val> r = v; for (int i = 0; i < n; i++) if (a[i].t == T_OBJ && a[i].o->what == Cell::ARR) { const auto& q = static_cast<Arr*>(a[i].o)->v; r.insert(r.end(), q.begin(), q.end()); } else r.push_back(a[i]); return list(std::move(r)); }
			case W_reverse: std::reverse(v.begin(), v.end()); return o;
			case W_sort: { std::vector<Val> q = v; order(q, a0); l->v = std::move(q); return o; }
			case W_at: { const int i = whole(num(a0)), k = i < 0 ? len + i : i; return k >= 0 && k < len ? v[size_t(k)] : Val(); }
			case W_keys: { std::vector<Val> r; for (int i = 0; i < len; i++) r.push_back(Val(double(i))); return list(std::move(r)); }
			case W_values: return list(v);
			case W_entries: { std::vector<Val> r; for (int i = 0; i < len; i++) r.push_back(list({Val(double(i)), v[size_t(i)]})); return list(std::move(r)); }
			case W_set: { const Arr* q = iter(a0); const size_t at_ = n > 1 ? size_t(std::max(0.0, num(a[1]))) : 0; for (size_t i = 0; i < q->v.size() && at_ + i < v.size(); i++) v[at_ + i] = q->v[i]; return Val(); }
			default: fail("." + atomStr[size_t(key)]->text() + " is not a function of a list");
		}
	}
	static std::string collKey(const Val& v) {
		switch (v.t) {
			case T_STR: return "s" + v.s->text();
			case T_NUM: { const double q = v.n == 0.0 ? 0.0 : v.n; std::string s(9, 'n'); std::memcpy(&s[1], &q, 8); return s; }
			case T_BOOL: return v.b ? "b1" : "b0";
			case T_OBJ: { std::string s(1 + sizeof(void*), 'o'); std::memcpy(&s[1], &v.o, sizeof(void*)); return s; }
			default: return v.t == T_NULL ? "z" : "u";
		}
	}
	void collPut(Coll* c, const Val& k, const Val& v) {
		const auto r = c->at.emplace(collKey(k), int(c->k.size()));
		if (!r.second) return void(c->v[size_t(r.first->second)] = v);
		c->k.push_back(k), c->v.push_back(v), c->live.push_back(1), c->count++;
		bytes += 96;
	}
	Val ofColl(Coll* c, const Val& o, int key, const Val* a, int n, const Val& a0) {
		switch (key) {
			case W_has: return Val::yes(c->at.count(collKey(a0)) > 0);
			case W_get: { const auto i = c->at.find(collKey(a0)); return i == c->at.end() ? Val() : c->v[size_t(i->second)]; }
			case W_set: collPut(c, a0, n > 1 ? a[1] : Val()); return o;
			case W_add: collPut(c, a0, a0); return o;
			case W_delete: {
				const auto i = c->at.find(collKey(a0));
				if (i == c->at.end()) return Val::yes(false);
				c->live[size_t(i->second)] = 0, c->k[size_t(i->second)] = c->v[size_t(i->second)] = Val(), c->at.erase(i), c->count--;
				if (c->k.size() > 64 && size_t(c->count) * 2 < c->k.size()) {  // the holes close
					Coll q(c->map);
					for (size_t k = 0; k < c->k.size(); k++) if (c->live[k]) collPut(&q, c->k[k], c->v[k]);
					c->k.swap(q.k), c->v.swap(q.v), c->live.swap(q.live), c->at.swap(q.at);
				}
				return Val::yes(true);
			}
			case W_clear: c->k.clear(), c->v.clear(), c->live.clear(), c->at.clear(), c->count = 0; return Val();
			case W_forEach: for (size_t i = 0; i < c->k.size(); i++) if (c->live[i]) { const Val q[3] = {c->v[i], c->k[i], o}; call(a0, Val(), q, 3); } return Val();
			case W_keys: case W_values: { std::vector<Val> r; for (size_t i = 0; i < c->k.size(); i++) if (c->live[i]) r.push_back(key == W_keys ? c->k[i] : c->v[i]); return list(std::move(r)); }
			case W_entries: { std::vector<Val> r; for (size_t i = 0; i < c->k.size(); i++) if (c->live[i]) r.push_back(list({c->k[i], c->v[i]})); return list(std::move(r)); }
			default: fail("." + atomStr[size_t(key)]->text() + " is not a function of a map");
		}
	}

	// --- JSON
	static void quote(std::string& o, const std::string& s) {
		o += '"';
		for (const char c : s) {
			if (c == '"' || c == '\\') o += '\\', o += c;
			else if (c == '\n') o += "\\n"; else if (c == '\t') o += "\\t"; else if (c == '\r') o += "\\r";
			else if (static_cast<unsigned char>(c) < 32) { char q[8]; std::snprintf(q, sizeof q, "\\u%04x", unsigned(c)); o += q; }
			else o += c;
		}
		o += '"';
	}
	bool write(std::string& o, const Val& v) {
		if (deep > kDeep) fail("JSON: it goes round");
		switch (v.t) {
			case T_NULL: o += "null"; return true;
			case T_BOOL: o += v.b ? "true" : "false"; return true;
			case T_NUM: o += std::isfinite(v.n) ? numText(v.n) : "null"; return true;
			case T_STR: quote(o, v.s->text()); return true;
			case T_OBJ: break;
			default: return false;
		}
		if (v.o->what == Cell::FUN || v.o->what == Cell::NAT) return false;
		deep++;
		bool first = true;
		if (v.o->what == Cell::ARR) {
			o += '[';
			for (const Val& q : static_cast<Arr*>(v.o)->v) { if (!first) o += ','; first = false; if (!write(o, q)) o += "null"; }
			o += ']';
		}
		else {
			o += '{';
			if (v.o->what == Cell::OBJ) for (const int k : keys(v)) {
				const size_t was = o.size();
				if (!first) o += ',';
				quote(o, atomStr[size_t(k)]->text()), o += ':';
				if (write(o, get(v, k))) first = false; else o.resize(was);
			}
			o += '}';
		}
		deep--;
		return true;
	}
	Val read(const std::string& s, size_t& i) {
		auto skip = [&] { while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\t' || s[i] == '\r')) i++; };
		auto word = [&](const char* w) { const size_t n = std::strlen(w); if (s.compare(i, n, w)) fail("JSON at " + std::to_string(i)); i += n; };
		skip();
		if (i >= s.size()) fail("JSON ends too soon");
		if (deep > kDeep) fail("JSON too deep");
		const char c = s[i];
		if (c == '{') {
			const Val o = object();
			i++, skip(), deep++;
			if (i < s.size() && s[i] == '}') return i++, deep--, o;
			for (;;) {
				skip();
				if (i >= s.size() || s[i] != '"') fail("JSON at " + std::to_string(i));
				const std::string k = quoted(s, i);
				skip(), word(":");
				const Val v = read(s, i);
				o.o->put(atom(k)).v = v;
				skip();
				if (i < s.size() && s[i] == ',') { i++; continue; }
				word("}");
				return deep--, o;
			}
		}
		if (c == '[') {
			std::vector<Val> v;
			i++, skip(), deep++;
			if (i < s.size() && s[i] == ']') return i++, deep--, list();
			for (;;) {
				v.push_back(read(s, i)), skip();
				if (i < s.size() && s[i] == ',') { i++; continue; }
				word("]");
				return deep--, list(std::move(v));
			}
		}
		if (c == '"') return Val(text(quoted(s, i)));
		if (c == 't') return word("true"), Val::yes(true);
		if (c == 'f') return word("false"), Val::yes(false);
		if (c == 'n') return word("null"), Val::nil();
		const size_t from = i;
		while (i < s.size() && (std::strchr("+-.eE", s[i]) || (s[i] >= '0' && s[i] <= '9'))) i++;
		if (i == from) fail("JSON at " + std::to_string(i));
		return Val(std::strtod(s.substr(from, i - from).c_str(), nullptr));
	}
	std::string quoted(const std::string& s, size_t& i) {
		std::string o;
		for (i++; i < s.size() && s[i] != '"'; i++) {
			if (s[i] != '\\') { o += s[i]; continue; }
			if (++i >= s.size()) break;
			const char c = s[i];
			if (c == 'u') {
				char32_t v = char32_t(std::strtoul(s.substr(i + 1, 4).c_str(), nullptr, 16));
				i += 4;
				if (v >= 0xD800 && v < 0xDC00 && i + 6 < s.size() && s[i + 1] == '\\' && s[i + 2] == 'u') v = 0x10000 + ((v - 0xD800) << 10) + (char32_t(std::strtoul(s.substr(i + 3, 4).c_str(), nullptr, 16)) - 0xDC00), i += 6;
				put8(o, v);
			}
			else o += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' ? '\b' : c == 'f' ? '\f' : c;
		}
		if (i >= s.size()) fail("JSON: a text without an end");
		i++;
		return o;
	}

	Val native(Nat* f, const Val& self, const Val* a, int n, bool making) {
		(void)self;
		const Val a0 = n > 0 ? a[0] : Val();
		if (f->id < 0) return window(f->id, a, n);
		auto x = [&] { return n > 0 ? num(a0) : double(NAN); };
		auto y = [&] { return n > 1 ? num(a[1]) : double(NAN); };
		switch (f->id) {
			case N_Math_round: { const double v = x(), r = std::floor(v); return Val(!(std::fabs(v) < 4503599627370496.0) ? v : std::copysign(v - r >= 0.5 ? r + 1.0 : r, v)); }
			case N_Math_min: { double r = INFINITY; for (int i = 0; i < n; i++) { const double q = num(a[i]); if (std::isnan(q)) return Val(q); r = q < r || (q == r && std::signbit(q)) ? q : r; } return Val(r); }
			case N_Math_max: { double r = -INFINITY; for (int i = 0; i < n; i++) { const double q = num(a[i]); if (std::isnan(q)) return Val(q); r = q > r || (q == r && !std::signbit(q)) ? q : r; } return Val(r); }
			case N_Math_sin: return Val(std::sin(x()));
			case N_Math_cos: return Val(std::cos(x()));
			case N_Math_tan: return Val(std::tan(x()));
			case N_Math_asin: return Val(std::asin(x()));
			case N_Math_acos: return Val(std::acos(x()));
			case N_Math_atan: return Val(std::atan(x()));
			case N_Math_atan2: return Val(std::atan2(x(), y()));
			case N_Math_sinh: return Val(std::sinh(x()));
			case N_Math_cosh: return Val(std::cosh(x()));
			case N_Math_tanh: return Val(std::tanh(x()));
			case N_Math_floor: return Val(std::floor(x()));
			case N_Math_ceil: return Val(std::ceil(x()));
			case N_Math_trunc: return Val(std::trunc(x()));
			case N_Math_abs: return Val(std::fabs(x()));
			case N_Math_exp: return Val(std::exp(x()));
			case N_Math_expm1: return Val(std::expm1(x()));
			case N_Math_log: return Val(std::log(x()));
			case N_Math_log2: return Val(std::log2(x()));
			case N_Math_log10: return Val(std::log10(x()));
			case N_Math_log1p: return Val(std::log1p(x()));
			case N_Math_sqrt: return Val(std::sqrt(x()));
			case N_Math_cbrt: return Val(std::cbrt(x()));
			case N_Math_pow: return Val(power(x(), y()));
			case N_Math_hypot: { double r = 0.0; for (int i = 0; i < n; i++) r = std::hypot(r, num(a[i])); return Val(r); }
			case N_Math_sign: { const double v = x(); return Val(v > 0 ? 1.0 : v < 0 ? -1.0 : v); }
			case N_Math_imul: return Val(double(static_cast<int32_t>(static_cast<uint32_t>(bits(x())) * static_cast<uint32_t>(bits(y())))));
			case N_Math_fround: return Val(double(float(x())));
			case N_Math_random: return Val(double(dice()) / 4294967296.0);
			case N_Object_keys: { std::vector<Val> r; for (const int k : keys(a0)) r.push_back(Val(atomStr[size_t(k)])); return list(std::move(r)); }
			case N_Object_values: { std::vector<Val> r; for (const int k : keys(a0)) r.push_back(get(a0, k)); return list(std::move(r)); }
			case N_Object_entries: { std::vector<Val> r; for (const int k : keys(a0)) r.push_back(list({Val(atomStr[size_t(k)]), get(a0, k)})); return list(std::move(r)); }
			case N_Object_assign: for (int i = 1; i < n; i++) copy(a0, a[i]); return a0;
			case N_Object_fromEntries: { const Val o = object(); for (const Val& q : iter(a0)->v) o.o->put(keyOf(at(q, Val(0.0)))).v = at(q, Val(1.0)); return o; }
			case N_Object_freeze: return a0;
			case N_Object_defineProperty: {
				if (a0.t != T_OBJ || n < 3 || a[2].t != T_OBJ) fail("defineProperty");
				const int key = keyOf(a[1]);
				const bool was = a0.o->find(key) >= 0;
				const Val g = get(a[2], W_get), s = get(a[2], W_set);
				Prop& p = a0.o->put(key);
				if (!was) p.hidden = !truth(get(a[2], W_enumerable)), p.kept = !truth(get(a[2], atom("configurable")));
				p.still = g.t != T_OBJ && s.t != T_OBJ && !was && !truth(get(a[2], atom("writable")));
				if (g.t == T_OBJ || s.t == T_OBJ) { Pair* c = own(new Pair); c->get = g, c->set = s, p.v.t = T_ACC, p.v.p = c; }
				else p.v = get(a[2], W_value);
				return a0;
			}
			case N_JSON_stringify: { std::string o; return write(o, a0) ? Val(text(std::move(o))) : Val(); }
			case N_JSON_parse: { size_t i = 0; const std::string s = str(a0); const Val v = read(s, i); while (i < s.size() && blank(s[i])) i++; if (i != s.size()) fail("JSON at " + std::to_string(i)); return v; }
			case N_Array_isArray: return Val::yes(a0.t == T_OBJ && a0.o->what == Cell::ARR);
			case N_Array_of: return list(std::vector<Val>(a, a + n));
			case N_Array_from: {
				std::vector<Val> v;
				if (a0.t == T_OBJ && a0.o->what == Cell::OBJ) { const double k = num(get(a0, W_length)); if (k > 2e7) fail("a list too long"); v.resize(size_t(k > 0 ? k : 0)); for (size_t i = 0; i < v.size(); i++) if (!a0.o->list.empty() && a0.o->list.size() > 1) v[i] = at(a0, Val(double(i))); }
				else v = iter(a0)->v;
				if (n > 1 && a[1].t == T_OBJ) for (size_t i = 0; i < v.size(); i++) { const Val q[2] = {v[i], Val(double(i))}; v[i] = call(a[1], Val(), q, 2); }
				return list(std::move(v));
			}
			case N_Array: if (n == 1 && a0.t == T_NUM) { if (!(a0.n >= 0.0 && a0.n < 2e7)) fail("a list too long"); return list(std::vector<Val>(size_t(a0.n))); } return list(std::vector<Val>(a, a + n));
			case N_Floats: if (a0.t == T_NUM) { if (!(a0.n >= 0.0 && a0.n < 2e7)) fail("a list too long"); return list(std::vector<Val>(size_t(a0.n), Val(0.0))); } return list(iter(a0)->v);
			case N_Date_now: return Val(double(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()));
			case N_Number_isInteger: return Val::yes(a0.t == T_NUM && std::isfinite(a0.n) && a0.n == std::floor(a0.n));
			case N_Number_isFinite: return Val::yes(a0.t == T_NUM && std::isfinite(a0.n));
			case N_Number_isNaN: return Val::yes(a0.t == T_NUM && std::isnan(a0.n));
			case N_isFinite: return Val::yes(std::isfinite(x()));
			case N_isNaN: return Val::yes(std::isnan(x()));
			case N_parseFloat: case N_Number_parseFloat: return Val(readNumber(str(a0), false));
			case N_parseInt: case N_Number_parseInt: {
				const std::string s = str(a0);
				size_t i = 0;
				while (i < s.size() && blank(s[i])) i++;
				const bool minus = i < s.size() && s[i] == '-';
				if (i < s.size() && (s[i] == '-' || s[i] == '+')) i++;
				int base = n > 1 ? bits(num(a[1])) : 0;
				if ((!base || base == 16) && i + 1 < s.size() && s[i] == '0' && (s[i + 1] | 32) == 'x') base = 16, i += 2;
				if (!base) base = 10;
				if (base < 2 || base > 36) return Val(double(NAN));
				double v = 0.0;
				const size_t from = i;
				for (; i < s.size(); i++) {
					const char c = s[i];
					const int d = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'z' ? (c | 32) - 'a' + 10 : 99;
					if (d >= base) break;
					v = v * base + d;
				}
				if (base == 10 && i > from + 15) v = std::strtod(s.substr(from, i - from).c_str(), nullptr);  // many digits: read as one number
				return Val(i == from ? double(NAN) : minus ? -v : v);
			}
			case N_String_fromCharCode: { std::string o; for (int i = 0; i < n; i++) put8(o, char32_t(num(a[i]))); return Val(text(std::move(o))); }
			case N_Number: return Val(n ? num(a0) : 0.0);
			case N_String: return n ? Val(asText(a0)) : Val(text(""));
			case N_Boolean: return Val::yes(truth(a0));
			case N_Object: return a0.t == T_OBJ ? a0 : object();
			case N_Set: case N_Map: {
				if (!making) fail("a Map, a Set are made with new");
				Coll* c = own(new Coll(f->id == N_Map));
				const Val o(static_cast<Obj*>(c));
				if (!a0.none()) for (const Val& q : iter(a0)->v) c->map ? collPut(c, at(q, Val(0.0)), at(q, Val(1.0))) : collPut(c, q, q);
				return o;
			}
			case N_Error: { const Val o = object(); o.o->error = true; const Val t(asText(a0.t == T_UNDEF ? Val(text("")) : a0)); Prop& p = o.o->put(W_message); p.v = t, p.hidden = true; return o; }
			case N_RegExp: return Val(static_cast<Obj*>(own(new Rex(rexOf(a0) ? rexOf(a0)->r : pattern(str(a0), n > 1 ? str(a[1]) : "")))));
			case N_Proxy: case N_hollow: return Val(hollow);
			case N_Date: { const Val o = object(); return o; }
			case N_Symbol: return Val(asText(a0));
			default: fail("not built in");
		}
	}
	/// A function of the window.
	Val window(int id, const Val* a, int n) {
		std::vector<Arg> in(static_cast<size_t>(n));
		for (int i = 0; i < n; i++) {
			if (a[i].t == T_STR) in[size_t(i)].s = a[i].s->text(), in[size_t(i)].text = true;
			else in[size_t(i)].n = num(a[i]);
		}
		Answer o;
		given[size_t(-1 - id)](in, o);
		switch (o.kind) {
			case Answer::NUMBER: return Val(o.n);
			case Answer::TEXT: return Val(text(std::move(o.s)));
			case Answer::LIST: { std::vector<Val> v; for (const double q : o.list) v.push_back(Val(q)); return list(std::move(v)); }
			default: return Val();
		}
	}

	// --- a tree, from its file
	std::vector<Str*> protoStr;          // the texts of every tree, one after the other
	std::vector<const Proto*> unit;      // and their functions
	size_t left = 0;                     // the nodes come by blocks, one tree after the other: they do not move once made
	Node* block = nullptr;
	bool load(const std::string& s, const char* name) {
		size_t p = s.find('\n');
		int head[6] = {};
		if (p == std::string::npos || std::sscanf(s.c_str(), "SYLVE-PAGE 1 %d %d %d %d %d", &head[0], &head[1], &head[2], &head[3], &head[4]) != 5 || head[0] != X_COUNT) return e.error = std::string(name) + ": not a tree of this version", false;
		p++;
		const size_t str0 = protoStr.size(), fun0 = unit.size();
		for (int i = 0; i < head[1]; i++) {
			size_t n = 0;
			while (p < s.size() && s[p] >= '0' && s[p] <= '9') n = n * 10 + size_t(s[p++] - '0');
			if (p + 1 + n >= s.size()) return e.error = std::string(name) + ": cut", false;
			Str* t = own(new Str(s.substr(p + 1, n)));
			atom(t);
			protoStr.push_back(t), constants.push_back(t);
			p += n + 2;
		}
		std::vector<double> nums;
		const char* q = s.c_str() + p;
		for (int i = 0; i < head[2]; i++) { char* end = nullptr; nums.push_back(std::strtod(q, &end)), q = end; }
		std::vector<int> flat;
		flat.reserve(size_t(head[4]));
		while (*q && int(flat.size()) < head[4]) {
			while (*q == ' ' || *q == '\n') q++;
			const bool minus = *q == '-';
			if (minus) q++;
			if (*q < '0' || *q > '9') break;
			int v = 0;
			while (*q >= '0' && *q <= '9') v = v * 10 + (*q++ - '0');
			flat.push_back(minus ? -v : v);
		}
		if (int(flat.size()) != head[4]) return e.error = std::string(name) + ": cut", false;
		size_t at_ = 0;
		bool good = true;
		auto one = [&]() -> Node* { if (!left) nodes.emplace_back(new Node[left = 2048]), block = nodes.back().get(); return left--, block++; };
		auto next = [&] { return at_ < flat.size() ? flat[at_++] : (good = false, 0); };
		std::function<Node*()> node = [&]() -> Node* {
			Node* k = one();
			const int op = next();
			if (op < 0 || op >= X_COUNT) return good = false, k;
			k->op = uint8_t(op);
			int ni = 0, ne = 0;
			for (const char* c = kCarries[op]; *c && good; c++) {
				if (*c == 'i') (ni++ ? k->b : k->a) = next();
				else if (*c == 'e') { Node* v = node(); (ne == 0 ? k->x : ne == 1 ? k->y : k->z) = v, ne++; }
				else {
					k->n = next();
					if (k->n < 0 || size_t(k->n) > flat.size()) return good = false, k;
					lists.emplace_back(new Node*[size_t(k->n) + 1]);
					Node** l = k->l = lists.back().get();
					for (int i = 0; i < k->n && good; i++) l[i] = node();
				}
			}
			if (!good) return k;
			auto str_ = [&](int i) { return i >= 0 && i < head[1] ? protoStr[str0 + size_t(i)] : (good = false, protoStr[0]); };
			switch (op) {  // what is only a place in the file becomes the thing itself
				case X_NUM: k->v = k->a >= 0 && k->a < int(nums.size()) ? Val(nums[size_t(k->a)]) : Val(); break;
				case X_STR: k->v = Val(str_(k->a)); break;
				case X_REGEX: k->a += int(str0), k->b += int(str0); break;
				case X_GLO: case X_SETGLO: case X_DEFGLO: case X_TYPEOFGLO: k->a = globalSlot(atom(str_(k->a))); break;
				case X_PROP: case X_GETTER: case X_SETTER: case X_GET: case X_PUT: case X_DEL: k->a = atom(str_(k->a)); break;
				case X_METH: k->b = atom(str_(k->b)); break;
				case X_FUN: k->a += int(fun0); break;
				default: break;
			}
			return k;
		};
		for (int i = 0; i < head[3] && good; i++) {
			auto f = std::make_unique<Proto>();
			f->np = next(), f->rest = next(), f->locals = next(), f->env = next();
			const int n = next();
			f->line = next(), f->name = n >= 0 && n < head[1] ? protoStr[str0 + size_t(n)]->text() : "";
			f->body = node();
			unit.push_back(f.get()), protos.push_back(std::move(f));
		}
		if (!good || at_ != flat.size() || unit.size() == fun0) return e.error = std::string(name) + ": not a tree", false;
		Fun* main = own(new Fun(unit.back(), nullptr));
		return begin([&] { call(Val(static_cast<Obj*>(main)), Val(), nullptr, 0); });
	}
	template <class F> bool begin(F f) {
		const char here = 0;
		if (!deep) bottom = &here;
		stopAt = seconds() + kPatience, way.clear(), turns = 0;
		Val* const was = top;
		const int d = deep;
		try { f(); }
		catch (const Thrown& t) {
			top = was, deep = d;
			try { e.error = str(t.v) + way; } catch (const Thrown&) { e.error = "error" + way; }
			if (!d && bytes > sweptAt + kSweep) sweep();
			return false;
		}
		catch (const std::exception& x) {
			top = was, deep = d, e.error = x.what() + way;
			if (!d && bytes > sweptAt + kSweep) sweep();
			return false;
		}
		top = was, deep = d;
		if (!d && bytes > sweptAt + kSweep) sweep();
		return true;
	}
};

Engine::Engine() : m_(new Machine(*this)) {}
Engine::~Engine() {}
void Engine::give(const char* object, const char* name, Fn f) {
	m_->given.push_back(std::move(f));
	Val& o = m_->global(object);
	if (o.t != T_OBJ) o = m_->object();
	Obj* const q = o.o;
	q->put(m_->atom(std::string(name))).v = Val(static_cast<Obj*>(m_->own(new Nat(-int(m_->given.size())))));
}
bool Engine::run(const std::string& tree, const char* name) {
	try { return m_->load(tree, name); }
	catch (const Thrown&) { error = std::string(name) + ": too large"; }  // while it was read: no page to say it
	catch (const std::exception& x) { error = std::string(name) + ": " + x.what(); }
	return false;
}
bool Engine::call(const char* name, const std::vector<Arg>& args, std::string* out) {
	return m_->begin([&] {
		const Val f = m_->global(name);
		if (f.t != T_OBJ) m_->fail(std::string(name) + " is not defined");
		std::vector<Val> v;
		for (const Arg& a : args) v.push_back(a.text ? Val(m_->text(a.s)) : Val(a.n));
		const Val r = m_->call(f, Val(), v.data(), int(v.size()));
		if (out) *out = r.t == T_UNDEF ? std::string() : m_->str(r);
	});
}
size_t Engine::memory() const { return m_->bytes; }
}  // namespace js
