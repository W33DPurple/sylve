// The processor's fast cores (Windows' CPU sets), for the audio threads.
#include "AppEngine.hpp"
#include "Cores.hpp"
#include <algorithm>
#include <map>
#if defined __APPLE__
#include <sys/sysctl.h>
#elif !defined _WIN32
#include <cstdio>
#include <string>
#include <thread>
#include <unistd.h>
#endif

namespace appeng {
#ifdef _WIN32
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
#elif defined __APPLE__
/// Apple Silicon: its performance cores. An Intel Mac has one kind of core.
static int count() {
	for (const char* what : {"hw.perflevel0.physicalcpu", "hw.physicalcpu"}) {
		int n = 0;
		size_t size = sizeof(n);
		if (sysctlbyname(what, &n, &size, nullptr, 0) == 0 && n > 0) return n;
	}
	return 1;
}
int fastCores() { static const int n = count(); return n; }
#else
static long number(const std::string& path) {
	long v = -1;
	if (FILE* f = std::fopen(path.c_str(), "r")) {
		if (std::fscanf(f, "%ld", &v) != 1) v = -1;
		std::fclose(f);
	}
	return v;
}
/// One a core, the fast ones: a processor of two kinds gives the slow ones a much lower top clock.
static int count() {
	std::map<std::pair<long, long>, long> core;  // (socket, core): its top clock, 0 = not said (a virtual machine)
	long best = 0;
	for (long k = 0; k < sysconf(_SC_NPROCESSORS_CONF); k++) {
		const std::string cpu = "/sys/devices/system/cpu/cpu" + std::to_string(k);
		const long id = number(cpu + "/topology/core_id"), hz = std::max(0L, number(cpu + "/cpufreq/cpuinfo_max_freq"));
		if (id < 0) continue;  // switched off
		core[{number(cpu + "/topology/physical_package_id"), id}] = hz;
		best = std::max(best, hz);
	}
	int n = 0;
	for (auto& c : core) n += c.second * 10 >= best * 8;
	const int most = std::max(1, int(std::thread::hardware_concurrency()));  // what this process may use
	return n > 0 ? std::min(n, most) : std::max(1, most / 2);
}
int fastCores() { static const int n = count(); return n; }
#endif
// Two fast cores left to the screen, the drivers and the rest of the PC.
int autoThreads() { return std::max(1, std::min(fastCores() - 2, 6)); }
}  // namespace appeng
