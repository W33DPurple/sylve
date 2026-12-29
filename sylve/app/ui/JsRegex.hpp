#pragma once
// The text patterns of the pages (JsOps.inl, REGEX): alternatives, groups, classes, repeats greedy or not, ^ $ \b, what
// follows (?= (?!, flags g and i. No look behind, no \1, no names: arbre.cjs refuses them. Walked with its own list of
// the ways left to try, not by recursion: a long text cannot fill the stack.
#include <cstdint>
#include <string>
#include <vector>

namespace js {
/// A text, by its characters: bytes when it is plain, else decoded.
struct Chars {
	const char* b = nullptr;
	const char32_t* w = nullptr;
	int n = 0;
	char32_t at(int i) const { return w ? w[i] : static_cast<unsigned char>(b[i]); }
};
inline char32_t lowOf(char32_t c) {
	if (c < 128) return c >= 'A' && c <= 'Z' ? c + 32 : c;
	if ((c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3A9) || (c >= 0x410 && c <= 0x42F)) return c + 32;
	if (c == 0x152 || (c >= 0x100 && c < 0x130 && !(c & 1))) return c + 1;
	return c;
}
inline char32_t highOf(char32_t c) {
	if (c < 128) return c >= 'a' && c <= 'z' ? c - 32 : c;
	if ((c >= 0xE0 && c <= 0xFE && c != 0xF7) || (c >= 0x3B1 && c <= 0x3C9 && c != 0x3C2) || (c >= 0x430 && c <= 0x44F)) return c - 32;
	if (c == 0x153 || (c > 0x100 && c <= 0x130 && (c & 1))) return c - 1;
	return c;
}

class Regex {
public:
	bool global = false, fold = false;
	int groups = 1;  // 0 is the whole
	std::string bad;  // not empty: why it cannot be read

	Regex(const std::u32string& pattern, const std::string& flags) : p_(pattern) {
		for (char c : flags) c == 'g' ? void(global = true) : c == 'i' ? void(fold = true) : void(bad = "flag");
		put(SAVE, 0);
		either();
		if (at_ < int(p_.size()) && bad.empty()) bad = "pattern";
		put(SAVE, 1), put(MATCH);
	}
	/// From `from` on. `cap`: where each group begins and ends, -1 = it is not there.
	bool search(const Chars& s, int from, std::vector<int>& cap) const {
		if (!bad.empty()) return false;
		for (int i = from; i <= s.n; i++) {
			if (first_ && (i == s.n || s.at(i) != first_)) continue;  // it begins with that letter
			cap.assign(size_t(groups) * 2, -1);
			if (walk(s, 0, i, cap)) return true;
			if (start_) return false;
		}
		return false;
	}

private:
	enum What : uint8_t { CHAR, ANY, CLASS, SPLIT, JUMP, SAVE, BEGIN, END, EDGE, INSIDE, AHEAD, NOTAHEAD, MATCH, EMPTY };
	struct In { What w; int a, b; };       // SPLIT: a first, then b; AHEAD: goes on at a; EMPTY: a = the place it began at
	struct Set { bool no = false; std::vector<std::pair<char32_t, char32_t>> r; };
	std::u32string p_;
	int at_ = 0;
	std::vector<In> in_;
	std::vector<Set> sets_;
	char32_t first_ = 0;
	bool start_ = false;
	int loops_ = 0;

	int put(What w, int a = 0, int b = 0) { in_.push_back({w, a, b}); return int(in_.size()) - 1; }
	bool more() const { return at_ < int(p_.size()) && bad.empty(); }
	static bool word(char32_t c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
	static void add(Set& s, char32_t c) {
		auto rest = [&](std::vector<std::pair<char32_t, char32_t>> r) { char32_t a = 0; for (auto& q : r) { if (q.first > a) s.r.push_back({a, q.first - 1}); a = q.second + 1; } s.r.push_back({a, 0x10FFFF}); };
		const std::vector<std::pair<char32_t, char32_t>> w = {{'0', '9'}, {'A', 'Z'}, {'_', '_'}, {'a', 'z'}}, sp = {{9, 13}, {32, 32}, {0xA0, 0xA0}, {0x2028, 0x2029}, {0xFEFF, 0xFEFF}};
		switch (c) {
			case 'd': s.r.push_back({'0', '9'}); break;
			case 'w': s.r.insert(s.r.end(), w.begin(), w.end()); break;
			case 's': s.r.insert(s.r.end(), sp.begin(), sp.end()); break;
			case 'D': rest({{'0', '9'}}); break;
			case 'W': rest(w); break;
			case 'S': rest(sp); break;
			default: s.r.push_back({plain(c), plain(c)});
		}
	}
	static char32_t plain(char32_t c) { return c == 'n' ? 10 : c == 't' ? 9 : c == 'r' ? 13 : c == 'f' ? 12 : c == 'v' ? 11 : c == '0' ? 0 : c; }
	static bool kind(char32_t c) { return c == 'd' || c == 'w' || c == 's' || c == 'D' || c == 'W' || c == 'S'; }

	void either() {
		const int from = int(in_.size());
		row();
		std::vector<int> ends;
		int start = from;
		while (more() && p_[at_] == '|') {
			at_++;
			insert(start, {SPLIT, start + 1, 0});
			for (int& e : ends) if (e >= start) e++;
			ends.push_back(put(JUMP));
			in_[start].b = int(in_.size());
			start = int(in_.size());
			row();
		}
		for (int e : ends) in_[e].a = int(in_.size());
	}
	/// One more before `i`: what aims further moves with it; what stood from `i` on and aims at `i` too.
	void insert(int i, In n) {
		for (int k = 0; k < int(in_.size()); k++) {
			In& q = in_[size_t(k)];
			if (q.w != SPLIT && q.w != JUMP && q.w != AHEAD && q.w != NOTAHEAD) continue;
			const int from = k >= i ? i : i + 1;
			if (q.a >= from) q.a++;
			if (q.w == SPLIT && q.b >= from) q.b++;
		}
		in_.insert(in_.begin() + i, n);
	}
	/// Is there a choice outside of every group: ^ and a first letter then say nothing of the whole.
	bool choice() const {
		int deep = 0;
		bool in = false;
		for (size_t i = 0; i < p_.size(); i++) {
			const char32_t c = p_[i];
			if (c == '\\') i++;
			else if (in) in = c != ']';
			else if (c == '[') in = true;
			else if (c == '(') deep++;
			else if (c == ')') deep--;
			else if (c == '|' && !deep) return true;
		}
		return false;
	}
	void row() { while (more() && p_[at_] != '|' && p_[at_] != ')') piece(); }
	void piece() {
		const int from = int(in_.size());
		const char32_t c = p_[at_++];
		if (c == '^') { if (at_ == 1 && !choice()) start_ = true; put(BEGIN); return; }
		if (c == '$') return void(put(END));
		if (c == '(') {
			bool keeps = true;
			int look = 0;
			if (more() && p_[at_] == '?') {
				const char32_t k = at_ + 1 < int(p_.size()) ? p_[at_ + 1] : 0;
				if (k == ':') keeps = false; else if (k == '=') look = 1; else if (k == '!') look = 2; else return void(bad = "group");
				at_ += 2;
			}
			if (look) {
				const int a = put(look == 1 ? AHEAD : NOTAHEAD);
				either(), put(MATCH), in_[a].a = int(in_.size());
			}
			else {
				const int g = keeps ? groups++ : 0;
				if (keeps) put(SAVE, 2 * g);
				either();
				if (keeps) put(SAVE, 2 * g + 1);
			}
			if (!more() || p_[at_] != ')') return void(bad = "group not closed");
			at_++;
			if (look) return;
		}
		else if (c == '[') {
			Set s;
			if (more() && p_[at_] == '^') s.no = true, at_++;
			while (more() && p_[at_] != ']') {
				char32_t a = p_[at_++];
				if (a == '\\' && more()) { a = p_[at_++]; if (kind(a)) { add(s, a); continue; } a = a == 'b' ? 8 : plain(a); }
				if (at_ + 1 < int(p_.size()) && p_[at_] == '-' && p_[at_ + 1] != ']') {
					char32_t b = p_[++at_];
					at_++;
					if (b == '\\' && more()) b = plain(p_[at_++]);
					s.r.push_back({a, b});
				}
				else s.r.push_back({a, a});
			}
			if (!more()) return void(bad = "class not closed");
			at_++, sets_.push_back(s), put(CLASS, int(sets_.size()) - 1);
		}
		else if (c == '.') put(ANY);
		else if (c == '\\' && more()) {
			const char32_t k = p_[at_++];
			if (k == 'b') return void(put(EDGE));
			if (k == 'B') return void(put(INSIDE));
			if (kind(k)) { Set s; add(s, k), sets_.push_back(s), put(CLASS, int(sets_.size()) - 1); }
			else letter(plain(k));
		}
		else letter(c);
		repeat(from);
	}
	void letter(char32_t c) {
		if (at_ == (p_[0] == '\\' ? 2 : 1) && !fold && !choice())
			if (const char32_t n = more() ? p_[size_t(at_)] : 0; n != '*' && n != '?' && n != '{') first_ = c;
		put(CHAR, int(fold ? lowOf(c) : c));
	}
	void repeat(int from) {
		if (!more()) return;
		int lo, hi;
		const char32_t c = p_[at_];
		if (c == '*') lo = 0, hi = -1; else if (c == '+') lo = 1, hi = -1; else if (c == '?') lo = 0, hi = 1;
		else if (c == '{' && at_ + 1 < int(p_.size()) && p_[at_ + 1] >= '0' && p_[at_ + 1] <= '9') {
			int i = at_ + 1;
			auto number = [&] { int v = 0; while (i < int(p_.size()) && p_[i] >= '0' && p_[i] <= '9') v = v * 10 + int(p_[i++] - '0'); return v; };
			lo = hi = number();
			if (i < int(p_.size()) && p_[i] == ',') i++, hi = i < int(p_.size()) && p_[i] != '}' ? number() : -1;
			if (i >= int(p_.size()) || p_[i] != '}') return void(bad = "repeat");
			at_ = i;
		}
		else return;
		at_++;
		bool lazy = false;
		if (more() && p_[at_] == '?') lazy = true, at_++;
		if (lo > 64 || hi > 64) return void(bad = "repeat too long");
		const std::vector<In> body(in_.begin() + from, in_.end());
		in_.resize(size_t(from));
		auto again = [&] {  // the same once more, where it is now
			const int by = int(in_.size()) - from;
			for (In q : body) { if (q.w == SPLIT || q.w == JUMP || q.w == AHEAD || q.w == NOTAHEAD) { q.a += by; if (q.w == SPLIT) q.b += by; } in_.push_back(q); }
		};
		auto fork = [&](int in, int out) { return lazy ? In{SPLIT, out, in} : In{SPLIT, in, out}; };
		for (int k = 0; k < lo; k++) again();
		if (hi < 0) {
			const int top = int(in_.size());
			put(SPLIT);
			const int mark = put(SAVE, -1 - loops_++);
			again();
			put(EMPTY, -1 - in_[mark].a);
			put(JUMP, top);
			in_[top] = fork(top + 1, int(in_.size()));
		}
		else {
			std::vector<int> outs;
			for (int k = lo; k < hi; k++) outs.push_back(put(SPLIT)), again();
			for (int o : outs) in_[o] = fork(o + 1, int(in_.size()));
		}
	}
	bool in(const Set& s, char32_t c) const {
		auto has = [&](char32_t q) { for (const auto& r : s.r) if (q >= r.first && q <= r.second) return true; return false; };
		const bool y = has(c) || (fold && (has(lowOf(c)) || has(highOf(c))));
		return y != s.no;
	}
	bool walk(const Chars& s, int pc, int i, std::vector<int>& cap) const {
		struct Way { int pc, i, old; };  // pc < 0: a place to put back (-1 - its number), as it was
		std::vector<Way> ways;
		std::vector<int> marks(size_t(loops_), -1);
		int steps = 0;
		for (;;) {
			bool ok = true;
			const In& q = in_[size_t(pc)];
			switch (q.w) {
				case CHAR: ok = i < s.n && int(fold ? lowOf(s.at(i)) : s.at(i)) == q.a, i++, pc++; break;
				case ANY: ok = i < s.n && s.at(i) != 10 && s.at(i) != 13, i++, pc++; break;
				case CLASS: ok = i < s.n && in(sets_[size_t(q.a)], s.at(i)), i++, pc++; break;
				case SPLIT: ways.push_back({q.b, i, 0}), pc = q.a; break;
				case JUMP: pc = q.a; break;
				case SAVE: {
					int& c = q.a >= 0 ? cap[size_t(q.a)] : marks[size_t(-1 - q.a)];
					ways.push_back({-1 - (q.a >= 0 ? q.a : int(cap.size()) - 1 - q.a), 0, c}), c = i, pc++;
					break;
				}
				case EMPTY: ok = marks[size_t(q.a)] != i, pc++; break;  // a turn that took nothing: no other one
				case BEGIN: ok = i == 0, pc++; break;
				case END: ok = i == s.n, pc++; break;
				case EDGE:
				case INSIDE: ok = ((i > 0 && word(s.at(i - 1))) != (i < s.n && word(s.at(i)))) == (q.w == EDGE), pc++; break;
				case AHEAD:
				case NOTAHEAD: {
					std::vector<int> c = cap;
					ok = walk(s, pc + 1, i, c) == (q.w == AHEAD);
					if (ok && q.w == AHEAD) cap = c;
					pc = q.a;
					break;
				}
				case MATCH: return true;
			}
			if (++steps > 2000000) return false;
			while (!ok) {
				if (ways.empty()) return false;
				const Way w = ways.back();
				ways.pop_back();
				if (w.pc >= 0) pc = w.pc, i = w.i, ok = true;
				else if (const int k = -1 - w.pc; k < int(cap.size())) cap[size_t(k)] = w.old;
				else marks[size_t(k - int(cap.size()))] = w.old;
			}
		}
	}
};
}  // namespace js
