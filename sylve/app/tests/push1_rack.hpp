#pragma once
// The little of Rack that src/core/PushIO.cpp reads, with no port behind it (app/tests/push1_bytes.cpp).
// Copied as plugin.hpp by app/tests/push1_trees.py.
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <queue>
#include <string>
#include <vector>

struct json_t {};
inline json_t* json_object() { return nullptr; }
inline json_t* json_boolean(bool) { return nullptr; }
inline bool json_boolean_value(json_t*) { return false; }
inline json_t* json_object_get(json_t*, const char*) { return nullptr; }
inline int json_object_set_new(json_t*, const char*, json_t*) { return 0; }

namespace rack {
namespace system { inline void setThreadName(const std::string&) {} }
namespace midi {
struct Message {
	std::vector<uint8_t> bytes;
	int64_t frame = -1;
};
/// The cables of the test: a name in, a name out, and what is behind.
struct Desk {
	std::mutex m;
	std::vector<std::string> ins, outs;
	std::function<void(const std::string& port, const std::vector<uint8_t>&)> sent;
	std::vector<std::string> opened;  // every port ever opened
};
inline Desk& desk() { static Desk d; return d; }
struct Driver {
	std::vector<int> ids(const std::vector<std::string>& v) { std::vector<int> r; for (size_t i = 0; i < v.size(); i++) r.push_back(int(i)); return r; }
	std::vector<int> getInputDeviceIds() { return ids(desk().ins); }
	std::vector<int> getOutputDeviceIds() { return ids(desk().outs); }
	std::string getInputDeviceName(int i) { return i >= 0 && i < int(desk().ins.size()) ? desk().ins[size_t(i)] : ""; }
	std::string getOutputDeviceName(int i) { return i >= 0 && i < int(desk().outs.size()) ? desk().outs[size_t(i)] : ""; }
};
inline std::vector<int> getDriverIds() { return {0}; }
inline Driver* getDriver(int) { static Driver d; return &d; }
struct Port {
	int id = -1;
	std::string name;
	void setChannel(int) {}
	void setDriverId(int) {}
	int getDeviceId() { return id; }
	json_t* toJson() { return nullptr; }
	void fromJson(json_t*) {}
};
struct InputQueue : Port {
	std::mutex m;
	std::queue<Message> q;
	void setDeviceId(int i) { id = i, name = getDriver(0)->getInputDeviceName(i); if (i >= 0) desk().opened.push_back(name); }
	std::string getDeviceName(int i) { return getDriver(0)->getInputDeviceName(i); }
	void onMessage(const Message& x) { std::lock_guard<std::mutex> l(m); q.push(x); }
	bool tryPop(Message* out, int64_t) {
		std::lock_guard<std::mutex> l(m);
		if (q.empty()) return false;
		*out = q.front(), q.pop();
		return true;
	}
};
struct Output : Port {
	void setDeviceId(int i) { id = i, name = getDriver(0)->getOutputDeviceName(i); if (i >= 0) desk().opened.push_back(name); }
	std::string getDeviceName(int i) { return getDriver(0)->getOutputDeviceName(i); }
	void sendMessage(const Message& x) { if (id >= 0 && desk().sent) desk().sent(name, x.bytes); }
};
}  // namespace midi
}  // namespace rack
using namespace rack;
