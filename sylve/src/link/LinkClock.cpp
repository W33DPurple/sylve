// (v3-live, 2026-11-23) SYNC LINK: the only file that sees Ableton Link
// (dep/link, GPL v2 or later; asio standalone, Boost licence). Its headers come
// first: on Windows the sockets must be declared before anything pulls in
// <windows.h>. See core/LinkClock.hpp.
#include <ableton/Link.hpp>

#include "../core/LinkClock.hpp"

#include <atomic>
#include <chrono>

namespace linkclock {

struct Clock::Impl {
	ableton::Link link{120.0};
};

Clock::Clock() {}

Clock::~Clock() {
	Impl* p = impl_.exchange(nullptr);
	if (p) {
		p->link.enable(false);
		delete p;
	}
}

void Clock::enable(bool on) {
	Impl* p = impl_.load(std::memory_order_acquire);
	if (!p) {
		if (!on)
			return;
		p = new Impl();
		p->link.enableStartStopSync(true);  // (v6, L7) Play / Stop with Live's
		impl_.store(p, std::memory_order_release);
	}
	if (p->link.isEnabled() != on)
		p->link.enable(on);
}

bool Clock::enabled() const {
	Impl* p = impl_.load(std::memory_order_acquire);
	return p && p->link.isEnabled();
}

int Clock::peers() const {
	Impl* p = impl_.load(std::memory_order_acquire);
	return p && p->link.isEnabled() ? static_cast<int>(p->link.numPeers()) : 0;
}

bool Clock::capture(double aheadSeconds, double& tempo, double& beat, bool* playing) {
	Impl* p = impl_.load(std::memory_order_acquire);
	if (!p || !p->link.isEnabled())
		return false;
	auto state = p->link.captureAudioSessionState();
	auto t = p->link.clock().micros() + std::chrono::microseconds(static_cast<long long>(aheadSeconds * 1e6));
	tempo = state.tempo();
	beat = state.beatAtTime(t, 4.0);
	if (playing)
		*playing = state.isPlaying();
	return true;
}

void Clock::setPlaying(bool on) {
	Impl* p = impl_.load(std::memory_order_acquire);
	if (!p || !p->link.isEnabled())
		return;
	auto state = p->link.captureAudioSessionState();
	if (state.isPlaying() == on)
		return;
	state.setIsPlaying(on, p->link.clock().micros());
	p->link.commitAudioSessionState(state);
}

void Clock::setTempo(double bpm) {
	Impl* p = impl_.load(std::memory_order_acquire);
	if (!p || !p->link.isEnabled())
		return;
	auto state = p->link.captureAudioSessionState();
	state.setTempo(bpm, p->link.clock().micros());
	p->link.commitAudioSessionState(state);
}

}  // namespace linkclock
