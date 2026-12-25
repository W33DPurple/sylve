// The processor's fast cores (Windows' CPU sets), for the audio threads.
#include "AppEngine.hpp"
#include "Cores.hpp"
#include <algorithm>
#include <map>

namespace appeng {
static const std::vector<ULONG>& sets() {
	static const std::vector<ULONG> v = [] {
		ULONG len = 0;
		GetSystemCpuSetInformation(nullptr, 0, &len, GetCurrentProcess(), 0);
		std::vector<char> buf(len);
		std::vector<ULONG> out;
		if (!len || !GetSystemCpuSetInformation(reinterpret_cast<SYSTEM_CPU_SET_INFORMATION*>(buf.data()), len, &len, GetCurrentProcess(), 0))
			return out;
		int best = 0;
		std::map<int, ULONG> core;  // one logical processor a core
		for (int pass = 0; pass < 2; pass++)
			for (size_t at = 0; at < len;) {
				auto* s = reinterpret_cast<SYSTEM_CPU_SET_INFORMATION*>(buf.data() + at);
				at += s->Size;
				if (s->Type != CpuSetInformation) continue;
				if (pass == 0) best = std::max<int>(best, s->CpuSet.EfficiencyClass);
				else if (s->CpuSet.EfficiencyClass == best) core.emplace(s->CpuSet.CoreIndex, s->CpuSet.Id);
			}
		for (auto& c : core) out.push_back(c.second);
		return out;
	}();
	return v;
}
std::vector<ULONG> fastCpuSets() { return sets(); }
int fastCores() { return std::max<int>(1, sets().size()); }
// Two fast cores left to the screen, the drivers and the rest of the PC.
int autoThreads() { return std::max(1, std::min(fastCores() - 2, 6)); }
}  // namespace appeng
