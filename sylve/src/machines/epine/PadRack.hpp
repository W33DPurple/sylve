#pragma once
#include "Params.hpp"
#include <algorithm>
#include <atomic>
#include <memory>

namespace epine {

// One engine per occupied slot. The extra lane lets the UI warm a menu
// choice before it sends the edit. Another kit can be queued for the
// bar or decoded by the bank. Only the UI constructs or deletes DSP.
// Audio owns Live, UI owns Requested, Ready is handed back with release/acquire.
struct PadRack {
	enum Phase { Live, Requested, Ready };
	struct Lane {
		std::atomic<int> phase{Live};
		std::unique_ptr<core::Insert> effect;
		PadInsert want;
		float rate = 0.f;
		int owner = -1;
		float l = 0.f, r = 0.f, send = 0.f;
		int silent = 0;
		void ask(int pad, const PadInsert& a, float sr) {
			want = a;
			rate = sr;
			owner = pad;
			silent = 0;
			phase.store(Requested, std::memory_order_release);
		}
		void serviceUi() {
			if (phase.load(std::memory_order_acquire) != Requested) {
				if (effect && effect->s.fx == core::IFX_CONV)
					effect->serviceUi();
				return;
			}
			effect.reset();
			if (want.fx) {
				effect = std::make_unique<core::Insert>();
				auto& e = *effect;
				e.setSampleRate(rate);
				e.s.fx = want.fx;
				want.settings(e.s);
				e.serviceUi();
				e.restart();  // full wet gain and settings before the first sample
				for (int n = e.warmFor(want.fx); n > 0; --n) {
					float a = 0.f, b = 0.f;
					e.pre(a, b);
					e.post(a, b);
				}
			}
			phase.store(Ready, std::memory_order_release);
		}
	};
	Lane lane[2 * kPadInserts + 1];
	// The next kit is built on demand only. Audio takes the 16 indices in
	// one transaction. UI then owns the old kit and frees it at the next frame.
	enum Next { Empty, Queued, Bank, Taking, Retired };
	std::atomic<int> next{Empty};
	uint8_t future[kPadInserts] = {};
	PadPool preview;
	float previewRate = 0.f;
	// The UI sees only this index while no choice is in flight.
	std::atomic<int> spare{kPadInserts};
	uint8_t at[kPadInserts] = {};
	uint8_t id[kPads] = {};
	uint32_t revision = 0;
	float rate = 0.f;
	unsigned ringing = 0, pending = 0, occupied = 0;
	PadRack() {
		for (int i = 0; i < kPadInserts; ++i) {
			at[i] = static_cast<uint8_t>(i);
			future[i] = static_cast<uint8_t>(kPadInserts + 1 + i);
		}
	}
	static void releaseUi(Lane& x) {
		x.effect.reset();
		x.owner = -1;
		x.want = PadInsert{};
		x.phase.store(Live, std::memory_order_release);
	}
	void prepareUi(const PadPool& pool, float sr, bool bank) {
		int state = next.load(std::memory_order_acquire);
		if (state == Taking || (state == Bank && !bank))
			return;
		if (state == Empty && !pool.used)
			return;
		if (state == Queued && !bank && previewRate == sr && !std::memcmp(preview.id, pool.id, sizeof(pool.id)) && preview.same(pool))
			return;
		if (!next.compare_exchange_strong(state, Empty, std::memory_order_acq_rel))
			return;
		// Copy the published kit before any slow destruction or warm-up.
		preview = pool;
		previewRate = sr;
		for (int i = 0; i < kPadInserts; ++i)
			releaseUi(lane[future[i]]);
		if (!preview.used)
			return;
		for (int p = 0; p < kPads; ++p)
			if (preview.id[p]) {
				auto& x = lane[future[preview.id[p] - 1]];
				x.ask(p, preview.get(p), sr);
				x.serviceUi();
			}
		next.store(bank ? Bank : Queued, std::memory_order_release);
	}
	void take(const PadPool& pool, float sr, bool bank) {
		int state = bank ? Bank : Queued;
		if (!next.compare_exchange_strong(state, Taking, std::memory_order_acq_rel))
			return;
		if (previewRate == sr && !std::memcmp(preview.id, pool.id, sizeof(pool.id)) && preview.same(pool)) {
			for (int i = 0; i < kPadInserts; ++i)
				std::swap(at[i], future[i]);
			ringing = 0;
			pending = pool.used;
		}
		next.store(Retired, std::memory_order_release);
	}
	void serviceUi() {
		const int i = spare.load(std::memory_order_acquire);
		if (i >= 0 && (lane[i].effect || lane[i].phase.load() != Live))
			releaseUi(lane[i]);
		for (Lane& x : lane)
			x.serviceUi();
	}
	int stageUi(int pad, const PadInsert& a, float sr) {
		const int i = spare.exchange(-1, std::memory_order_acq_rel);
		if (i >= 0) {
			lane[i].ask(pad, a, sr);
			lane[i].serviceUi();
		}
		return i;
	}
	// Audio. The old lane is retired through spare, even if the edit
	// failed or a previous scene request for this slot is still in flight.
	void accept(int i, int slot) {
		if (i < 0 || i > 2 * kPadInserts)
			return;
		if (slot >= 0) {
			const int old = at[slot];
			at[slot] = static_cast<uint8_t>(i);
			i = old;
			ringing &= ~(1u << slot);
			pending |= 1u << slot;
		}
		spare.store(i, std::memory_order_release);
	}
	void swapPads(int a, int b) {
		// Slots move with the sounds, including their warm DSP and tails.
		for (int i = 0; occupied >> i; ++i)
			if ((occupied & (1u << i)) && !(pending & (1u << i))) {
				auto& owner = lane[at[i]].owner;
				owner = owner == a ? b : owner == b ? a : owner;
			}
	}
	void sync(const PadPool& pool, float sr) {
		const bool changed = revision != pool.revision || rate != sr;
		if (!pending && !changed)
			return;
		revision = pool.revision;
		rate = sr;
		const unsigned check = changed ? occupied | pool.used | pending : pending;
		occupied = pool.used;
		pending = 0;
		if (changed)
			std::memcpy(id, pool.id, sizeof(id));
		for (int i = 0; check >> i; ++i) {
			const unsigned bit = 1u << i;
			if (!(check & bit))
				continue;
			Lane& x = lane[at[i]];
			const int phase = x.phase.load(std::memory_order_acquire);
			if (phase == Requested) {
				pending |= bit;
				continue;
			}
			if (phase == Ready)
				x.phase.store(Live, std::memory_order_release);
			int pad = -1;
			if (occupied & bit)
				for (int p = 0; p < kPads; ++p)
					if (id[p] == i + 1) {
						pad = p;
						break;
					}
			const PadInsert a = pad < 0 ? PadInsert{} : pool.slot[i];
			if (x.owner != pad || x.want.fx != a.fx || (a.fx && (!x.effect || x.rate != sr))) {
				ringing &= ~bit;
				x.ask(pad, a, sr);
				pending |= bit;
			}
			else if (a.fx)
				a.settings(x.effect->s);
		}
	}
	// Patch reader, before playback.
	void loadUi(const PadPool& pool, float sr) {
		next.store(Empty);
		for (int i = 0; i < kPadInserts; ++i)
			releaseUi(lane[future[i]]);
		for (int i = 0; i < kPadInserts; ++i) {
			int pad = -1;
			for (int p = 0; p < kPads; ++p)
				if (pool.id[p] == i + 1)
					pad = p;
			auto& x = lane[at[i]];
			if (pad >= 0 || x.effect || x.phase.load() == Requested) {
				x.ask(pad, pad < 0 ? PadInsert{} : pool.slot[i], sr);
				x.serviceUi();
			}
		}
		ringing = 0;
		pending = occupied | pool.used;
		sync(pool, sr);
	}
	Lane* input(int pad) {
		if (!occupied || pad < 0 || pad >= kPads || !id[pad])
			return nullptr;
		const int i = id[pad] - 1;
		if (pending & (1u << i))
			return nullptr;
		ringing |= 1u << i;
		return &lane[at[i]];
	}
	void render(float& l, float& r, float& sl, float& sr) {
		for (int i = 0; ringing >> i; ++i) {
			if (!(ringing & (1u << i)))
				continue;
			Lane& x = lane[at[i]];
			auto& e = *x.effect;
			const bool input = x.l != 0.f || x.r != 0.f;
			e.pre(x.l, x.r);
			e.post(x.l, x.r);
			const int limit = int(rate * 30.f);
			x.silent = input ? 0 : x.silent + 1;
			if (x.silent > limit - int(rate * 0.01f)) {
				const float fade = (limit - x.silent) * (100.f / rate);
				x.l *= fade;
				x.r *= fade;
			}
			l += x.l;
			r += x.r;
			sl += x.l * x.send;
			sr += x.r * x.send;
			x.l = x.r = 0.f;
			// Even a self-noisy effect cannot run forever after a pad.
			if (!input && ((!e.flushing && !e.hold && e.gain == 1.f && e.idleAfter > 0 && e.idle >= e.idleAfter) || x.silent >= limit)) {
				ringing &= ~(1u << i);
				if (x.silent >= limit)
					e.restart();
			}
		}
	}
	void cut(bool hard) {
		for (int i = 0; ringing >> i; ++i)
			if (ringing & (1u << i)) {
				auto& e = *lane[at[i]].effect;
				if (hard)
					e.restart();
				else
					e.flush();
			}
		if (hard)
			ringing = 0;
	}
};

}  // namespace epine
