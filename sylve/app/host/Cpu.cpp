// Before anything else: a processor without AVX2 is told so, instead of a crash with no word. The rest of the
// application is compiled for x86-64-v3; this file alone for any x86-64 (app/Makefile), so nothing is included here
// that brings code of ours.
#ifdef _WIN32
#include <windows.h>

__attribute__((constructor(101))) static void checkProcessor() {
	__builtin_cpu_init();
	if (__builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") && __builtin_cpu_supports("bmi2")) return;
	MessageBoxW(nullptr, L"Sylve needs a processor with AVX2 (Intel from 2013, AMD from 2015, or newer). This one does not have it.", L"Sylve", MB_OK | MB_ICONERROR);
	ExitProcess(1);
}
#elif defined __x86_64__
#include <unistd.h>

#define SYLVE_WHY "Sylve needs a processor with AVX2 (Intel from 2013, AMD from 2015, or newer). This one does not have it."
__attribute__((constructor(101))) static void checkProcessor() {
	__builtin_cpu_init();
	if (__builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") && __builtin_cpu_supports("bmi2")) return;
	static const char why[] = SYLVE_WHY "\n";
	if (write(2, why, sizeof(why) - 1)) {}
#ifdef __APPLE__
	execl("/usr/bin/osascript", "osascript", "-e", "display alert \"Sylve\" message \"" SYLVE_WHY "\"", static_cast<char*>(nullptr));
#else
	execlp("zenity", "zenity", "--error", "--title=Sylve", "--text=" SYLVE_WHY, static_cast<char*>(nullptr));
#endif
	_exit(1);
}
#endif
