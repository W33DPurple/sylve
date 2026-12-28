#pragma once
// Long work cut between a few quiet threads (Stems.cpp, Notes.cpp).
#include "Stems.hpp"
#include <algorithm>
#include <atomic>
#include <exception>
#include <new>
#include <thread>
#include <vector>

namespace confluence {
namespace stems {

/// f(0) to f(n - 1), on as many threads as said; on those there are when the system gives no more, on this one if it gives none.
template <class F> void share(int n, int threads, F f) {
	std::atomic<int> next{0};
	std::atomic<bool> full{false};
	std::vector<std::thread> t;
	auto work = [&] {
		quietly();
		try { for (int i; !full && (i = next++) < n;) f(i); }
		catch (std::exception&) { full = true; }  // no memory left: said by the thread that waits
	};
	try { for (int k = 0; k < std::min(n, threads); k++) t.emplace_back(work); }
	catch (std::exception&) {}
	if (t.empty()) work();
	for (std::thread& x : t) x.join();
	if (full) throw std::bad_alloc();
}

}  // namespace stems
}  // namespace confluence
