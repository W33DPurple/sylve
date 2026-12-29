#pragma once
// What makes a page run: a small engine of our own for the JavaScript the pages are written in. The page is read before,
// by tests/pages/arbre.cjs, into a tree (res/pages/*.arb, the nodes of JsOps.inl); here the tree is walked. One engine a
// page, on the UI thread only. The window gives it functions, runs its trees, calls it; an error is kept in `error` and
// never leaves. A page that does not come back within two seconds is stopped: the window goes on.
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace js {
struct Arg {
	double n = 0.0;
	std::string s;  // when it is a text
	bool text = false;
};
struct Answer {
	enum Kind { NOTHING, NUMBER, TEXT, LIST } kind = NOTHING;
	double n = 0.0;
	std::string s;
	std::vector<double> list;
	void number(double v) { kind = NUMBER, n = v; }
	void say(std::string v) { kind = TEXT, s = std::move(v); }
};
typedef std::function<void(const std::vector<Arg>&, Answer&)> Fn;

class Engine {
public:
	Engine();
	~Engine();
	Engine(const Engine&) = delete;
	Engine& operator=(const Engine&) = delete;
	/// `object`.`name`(...) calls `f`. Before the pages are run.
	void give(const char* object, const char* name, Fn f);
	/// Runs a tree, the whole of a .arb file. False: see `error`.
	bool run(const std::string& tree, const char* name);
	/// Calls the function `name` of the page; `out`: what it gives, as a text.
	bool call(const char* name, const std::vector<Arg>& args, std::string* out = nullptr);
	size_t memory() const;
	std::string error;

private:
	struct Machine;
	std::unique_ptr<Machine> m_;
};
inline Arg arg(double n) { Arg a; a.n = n; return a; }
inline Arg arg(std::string s) { Arg a; a.s = std::move(s), a.text = true; return a; }
}  // namespace js
