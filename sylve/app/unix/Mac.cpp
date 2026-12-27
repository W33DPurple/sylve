// macOS: the screen kept on, the file of the Finder, the stack of the threads.
#include "Mac.hpp"
#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <dlfcn.h>
#include <pthread.h>

extern "C" const char* const* glfwGetOpenedFilenames(void);  // Rack's GLFW (GLFW/glfw3native.h)

namespace mac {
void stayAwake(bool on) {
	static bool held = false;
	static IOPMAssertionID id = 0;
	if (on == held) return;
	if (on) held = IOPMAssertionCreateWithName(kIOPMAssertionTypePreventUserIdleDisplaySleep, kIOPMAssertionLevelOn, CFSTR("Sylve is playing"), &id) == kIOReturnSuccess;
	else IOPMAssertionRelease(id), held = false;
}
std::string opened() {
	const char* const* files = glfwGetOpenedFilenames();
	return files && files[0] ? files[0] : "";
}
}  // namespace mac

// A thread has 512 KB of stack on macOS, 2 MB on Windows and 8 MB on Linux: the machines are played and tested with
// 2 MB. std::thread takes no size, so every thread this program starts without attributes of its own goes through here.
extern "C" int pthread_create(pthread_t* t, const pthread_attr_t* attr, void* (*run)(void*), void* arg) {
	using Create = int (*)(pthread_t*, const pthread_attr_t*, void* (*)(void*), void*);
	static const Create real = reinterpret_cast<Create>(dlsym(RTLD_NEXT, "pthread_create"));
	if (attr) return real(t, attr, run, arg);
	pthread_attr_t a;
	pthread_attr_init(&a);
	pthread_attr_setstacksize(&a, 2u << 20);
	const int code = real(t, &a, run, arg);
	pthread_attr_destroy(&a);
	return code;
}
#endif
