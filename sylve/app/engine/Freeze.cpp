#include "Freeze.hpp"
#include "../../src/core/Meter.hpp"
#include "../../src/core/Quantum.hpp"
#include "../../src/core/Shared.hpp"
#include <algorithm>
#include <cmath>

namespace appeng {

void Frozen::prepare(int b, bool f, double ticks, float bpm, float sr, double sec) {
	bars = b, free = f, bpm_ = bpm, ticks_ = int64_t(ticks);
	const double s = f ? sec : ticks / 24.0 * 60.0 / std::max(bpm, 20.f);
	room_ = int(s * sr * (f ? 1.0 : 1.25)) + 2 * kFade;
	if (f) len_ = int(s * sr);
	for (auto& v : v_) v.assign(room_, 0.f);
}

float Frozen::read(int lane, double p) const {
	const std::vector<float>& v = v_[lane];
	const int i = int(p);
	const float f = float(p - i);
	if (f < 1e-4f) return v[i];
	auto at = [&](int k) { return v[k < 0 ? k + len_ : k >= len_ ? k - len_ : k]; };
	const float a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
	return b + 0.5f * f * (c - a + f * (2.f * a - 5.f * b + 4.f * c - d + f * (3.f * (b - c) + d - a)));
}

/// The end of the take goes over its beginning: the loop has no seam.
void Frozen::close() {
	for (auto& v : v_)
		for (int k = 0; k < kFade; k++) {
			const float w = float(k) / kFade;
			v[k] = v[k] * w + v[len_ + k] * (1.f - w);
		}
	pos_ = kFade, gain_ = 1.f, cross_ = 0, was_ = true;
	state.store(PLAY, std::memory_order_release);
}

void Frozen::after(void* tap, int64_t frame, float& l, float& r) {
	const int st = state.load(std::memory_order_relaxed);
	if (leave.load(std::memory_order_relaxed) && st != THAW) {
		if (st == COME) fade_ = kFade - fade_, state.store(RECORD, std::memory_order_release);
		if (st == DONE || st == FAILED) fade_ = 0, state.store(RECORD, std::memory_order_release);  // thawed just before: a fade of its own
		hush(tap, frame, std::max(0.f, 1.f - float(++fade_) / kFade), l, r);
		if (fade_ >= kFade) state.store(GONE, std::memory_order_release);
		return;
	}
	if (st == COME) {
		hush(tap, frame, float(++fade_) / kFade, l, r);
		if (fade_ >= kFade) state.store(DONE, std::memory_order_release);
		return;
	}
	if (st == THAW) {
		const float dry = float(fade_) / kFade;
		give(tap, frame, dry, l, r);
		if (++fade_ > kFade) state.store(DONE, std::memory_order_release);
		return;
	}
	if (st != WAIT && st != RECORD) return;
	if (thawAsk.load(std::memory_order_relaxed)) return state.store(DONE, std::memory_order_release);
	const core::Transport& t = core::Registry::get().transport;
	const bool runs = t.running.load();
	const int64_t tick = t.tick.load();
	const bool moved = tick != lastTick_;
	lastTick_ = tick;
	if (st == WAIT) {
		if (!free && !(runs && moved && core::meter::isBarLine(tick))) return;
		origin_ = tick, at_ = 0;
		state.store(RECORD, std::memory_order_relaxed);
	}
	else if (!free) {
		if (!len_ && moved && tick - origin_ >= ticks_) len_ = at_;
		if (!runs || tick < origin_ || tick > origin_ + ticks_ + 24) return state.store(FAILED, std::memory_order_release);  // stopped, or sent elsewhere
	}
	if (at_ >= room_) return state.store(FAILED, std::memory_order_release);
	v_[0][at_] = l, v_[1][at_] = r;
	for (int b = 0; b < 4; b++) {
		float x = 0.f, y = 0.f;
		if (tapHook().send && tapHook().send(tap, b, frame, x, y)) lane_[b + 1] = true;
		v_[2 + 2 * b][at_] = x, v_[3 + 2 * b][at_] = y;
	}
	at_++;
	progress.store(free ? float(at_) / len_ : float(tick - origin_) / std::max<int64_t>(1, ticks_), std::memory_order_relaxed);
	if (len_ && at_ >= len_ + kFade) bpm_ = t.bpm.load(), close();
}

bool Frozen::before(void* tap, int64_t frame, float& l, float& r) {
	int st = state.load(std::memory_order_relaxed);
	if (st == GONE) return l = r = 0.f, hush(tap, frame, 0.f, l, r), true;
	const bool out = leave.load(std::memory_order_relaxed);
	if (st == PLAY && !out && thawAsk.load(std::memory_order_relaxed)) fade_ = 0, state.store(st = THAW, std::memory_order_release);
	if (st != PLAY && st != THAW) return false;
	double rate = 1.0;
	if (!free) {
		const core::Transport& t = core::Registry::get().transport;
		const bool runs = t.running.load();
		const int64_t tick = t.tick.load();
		const float bpm = t.bpm.load();
		if (std::fabs(bpm - bpm_) > 0.005f) rate = bpm / bpm_;
		if (runs && (tick != lastTick_ || !was_)) {
			int64_t in = (tick - origin_) % ticks_;
			if (in < 0) in += ticks_;
			const double want = double(in) * len_ / ticks_;
			double off = pos_ - want;
			if (off > len_ / 2) off -= len_;
			if (off < -len_ / 2) off += len_;
			if (in == 0) drift.store(float(off), std::memory_order_relaxed);
			// The groove moves the ticks a little: only a real jump, or a drift, is followed.
			if (!was_) pos_ = want;
			else if (std::fabs(off) > 0.03 * len_ / std::max<double>(1.0, bars * 4.0) * 8.0) old_ = pos_, pos_ = want, cross_ = kFade;
			else if (in == 0 && std::fabs(off) > 3.0) old_ = pos_, pos_ = want, cross_ = kFade;
		}
		lastTick_ = tick, was_ = runs;
		gain_ += (runs ? 1.f : -1.f) / 512.f;
		gain_ = std::min(1.f, std::max(0.f, gain_));
		if (!runs && gain_ <= 0.f) rate = 0.0;
	}
	if (st == PLAY && out) {
		gain_ = std::max(0.f, gain_ - 2.f / kFade - 1.f / 512.f);  // (what the running clock gives back, and as much down)
		if (gain_ <= 0.f) state.store(GONE, std::memory_order_release);
	}
	if (st == PLAY) give(tap, frame, 0.f, l, r);
	auto go = [&](double& p) { p += rate; while (p >= len_) p -= len_; };
	if (st == PLAY || st == THAW) go(pos_);
	if (cross_ > 0) go(old_), cross_--;
	return st == PLAY;
}

void Frozen::hush(void* tap, int64_t frame, float g, float& l, float& r) {
	l *= g, r *= g;
	if (!tapHook().write) return;
	tapHook().write(tap, -1, frame, l, r);
	for (int b = 0; b < 4; b++) {
		float a = 0.f, c = 0.f;
		if (tapHook().send && tapHook().send(tap, b, frame, a, c)) tapHook().write(tap, b, frame, a * g, c * g);
	}
}

/// The loop, `dry` of the machine's own sound (l, r) under it.
void Frozen::give(void* tap, int64_t frame, float dry, float& l, float& r) {
	const float x = float(cross_) / kFade;
	auto lane = [&](int k) {
		float v = read(k, pos_);
		if (cross_ > 0) v = v * (1.f - x) + read(k, old_) * x;
		return v * gain_ * (1.f - dry);
	};
	const float live = dry > 0.f ? dry : 0.f;
	l = lane(0) + l * live, r = lane(1) + r * live;
	if (!tapHook().write) return;
	tapHook().write(tap, -1, frame, l, r);
	for (int b = 0; b < 4; b++) {
		if (!lane_[b + 1]) continue;
		float a = 0.f, c = 0.f;
		if (live > 0.f) tapHook().send(tap, b, frame, a, c);
		tapHook().write(tap, b, frame, lane(2 + 2 * b) + a * live, lane(3 + 2 * b) + c * live);
	}
}
}  // namespace appeng
