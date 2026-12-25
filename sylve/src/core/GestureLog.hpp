#pragma once
// The last gestures of the Push, real or not, for the door of Sylve (app/host/Porte.cpp: "gestes").
// Core's thread writes; the reader copies, and leaves out what may be written meanwhile.
#include "../push/Push1.hpp"
#include <atomic>
namespace core {
struct GestureLog {
	static constexpr uint32_t kSize = 512;
	struct One { push::PushEvent e; double at = 0.0; };
	One v[kSize];
	std::atomic<uint32_t> n{0};
	static GestureLog& get() { static GestureLog g; return g; }
	void put(const push::PushEvent& e, double at) {
		using T = push::PushEvent::Type;
		if (e.type == T::None || e.type == T::PadPressure || e.type == T::ChannelPressure || e.type == T::ModeEcho || e.type == T::InquiryReply || (e.type == T::Encoder && !e.delta)) return;
		const uint32_t k = n.load(std::memory_order_relaxed);
		v[k % kSize].e = e, v[k % kSize].at = at;
		n.store(k + 1, std::memory_order_release);
	}
};
}  // namespace core
