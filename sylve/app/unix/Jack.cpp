// Linux: the functions of JACK that RtAudio calls, looked for when the program runs. Linked to libjack.so.0, Sylve
// would not open on a computer without JACK; this way JACK is only missing from the list of the drivers.
#ifdef __linux__
#include <dlfcn.h>
#include <jack/jack.h>

namespace {
template <typename F>
F in(const char* name) {
	static void* const lib = dlopen("libjack.so.0", RTLD_NOW | RTLD_LOCAL);
	return lib ? reinterpret_cast<F>(dlsym(lib, name)) : nullptr;
}
}  // namespace

extern "C" {
jack_client_t* jack_client_open(const char* name, jack_options_t options, jack_status_t* status, ...) {
	const auto f = in<decltype(&jack_client_open)>("jack_client_open");
	return f ? f(name, options, status) : nullptr;
}
int jack_client_close(jack_client_t* c) {
	const auto f = in<decltype(&jack_client_close)>("jack_client_close");
	return f ? f(c) : -1;
}
const char** jack_get_ports(jack_client_t* c, const char* name, const char* type, unsigned long flags) {
	const auto f = in<decltype(&jack_get_ports)>("jack_get_ports");
	return f ? f(c, name, type, flags) : nullptr;
}
jack_nframes_t jack_get_sample_rate(jack_client_t* c) {
	const auto f = in<decltype(&jack_get_sample_rate)>("jack_get_sample_rate");
	return f ? f(c) : 0;
}
jack_nframes_t jack_get_buffer_size(jack_client_t* c) {
	const auto f = in<decltype(&jack_get_buffer_size)>("jack_get_buffer_size");
	return f ? f(c) : 0;
}
void jack_port_get_latency_range(jack_port_t* p, jack_latency_callback_mode_t mode, jack_latency_range_t* range) {
	const auto f = in<decltype(&jack_port_get_latency_range)>("jack_port_get_latency_range");
	if (f) f(p, mode, range);
}
jack_port_t* jack_port_by_name(jack_client_t* c, const char* name) {
	const auto f = in<decltype(&jack_port_by_name)>("jack_port_by_name");
	return f ? f(c, name) : nullptr;
}
const char* jack_port_name(const jack_port_t* p) {
	const auto f = in<decltype(&jack_port_name)>("jack_port_name");
	return f ? f(p) : "";
}
jack_port_t* jack_port_register(jack_client_t* c, const char* name, const char* type, unsigned long flags, unsigned long size) {
	const auto f = in<decltype(&jack_port_register)>("jack_port_register");
	return f ? f(c, name, type, flags, size) : nullptr;
}
int jack_port_unregister(jack_client_t* c, jack_port_t* p) {
	const auto f = in<decltype(&jack_port_unregister)>("jack_port_unregister");
	return f ? f(c, p) : -1;
}
void* jack_port_get_buffer(jack_port_t* p, jack_nframes_t n) {
	const auto f = in<decltype(&jack_port_get_buffer)>("jack_port_get_buffer");
	return f ? f(p, n) : nullptr;
}
void jack_set_error_function(void (*call)(const char*)) {
	const auto f = in<decltype(&jack_set_error_function)>("jack_set_error_function");
	if (f) f(call);
}
int jack_set_process_callback(jack_client_t* c, JackProcessCallback call, void* arg) {
	const auto f = in<decltype(&jack_set_process_callback)>("jack_set_process_callback");
	return f ? f(c, call, arg) : -1;
}
int jack_set_xrun_callback(jack_client_t* c, JackXRunCallback call, void* arg) {
	const auto f = in<decltype(&jack_set_xrun_callback)>("jack_set_xrun_callback");
	return f ? f(c, call, arg) : -1;
}
void jack_on_shutdown(jack_client_t* c, JackShutdownCallback call, void* arg) {
	const auto f = in<decltype(&jack_on_shutdown)>("jack_on_shutdown");
	if (f) f(c, call, arg);
}
int jack_activate(jack_client_t* c) {
	const auto f = in<decltype(&jack_activate)>("jack_activate");
	return f ? f(c) : -1;
}
int jack_deactivate(jack_client_t* c) {
	const auto f = in<decltype(&jack_deactivate)>("jack_deactivate");
	return f ? f(c) : -1;
}
int jack_connect(jack_client_t* c, const char* from, const char* to) {
	const auto f = in<decltype(&jack_connect)>("jack_connect");
	return f ? f(c, from, to) : -1;
}
}
#endif
