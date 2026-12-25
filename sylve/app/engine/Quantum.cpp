// The engine's side of src/core/Quantum.hpp: the thread's slot, and the list of
// the cells written from outside the engine (UI, workers).
#include "../../src/core/Quantum.hpp"
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <vector>

namespace qt {

// A constant: right even for a cell written before the constructor below.
unsigned long gTlsIndex = kNoSlot;

namespace {
struct Slot {
	Slot() {
		const DWORD i = TlsAlloc();
		if (i >= 64) {  // beyond, the slot is not in the thread's block (now())
			std::fprintf(stderr, "Quantum: no thread slot under 64 left (got %lu)\n", static_cast<unsigned long>(i));
			std::fflush(stderr);
			std::abort();
		}
		gTlsIndex = i;
	}
};
// Before every other constructor of the program: the first slots are still free.
Slot gSlot __attribute__((init_priority(101)));

struct Posted {
	std::mutex m;
	std::vector<CellBase*> cells;
};
/// Never destroyed: global cells are written and destroyed before and after anything here.
Posted& posted() {
	static Posted* p = new Posted;
	return *p;
}
}  // namespace

void setNow(Now* n) { TlsSetValue(gTlsIndex, n); }

void postLive(CellBase* c) {
	Posted& p = posted();
	std::lock_guard<std::mutex> l(p.m);
	p.cells.push_back(c);
}

void forget(CellBase* c) {
	Posted& p = posted();
	std::lock_guard<std::mutex> l(p.m);
	for (size_t i = 0; i < p.cells.size();) {
		if (p.cells[i] == c) {
			p.cells[i] = p.cells.back();
			p.cells.pop_back();
		}
		else
			i++;
	}
}

void settlePosted() {
	Posted& p = posted();
	std::unique_lock<std::mutex> l(p.m, std::try_to_lock);
	if (!l.owns_lock())
		return;
	for (CellBase* c : p.cells)
		c->settleLive();
	p.cells.clear();
}

}  // namespace qt
