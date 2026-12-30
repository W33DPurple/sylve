#pragma once
#include "Sculptor.hpp"
#include "../lisiere/Lisiere.hpp"
#include <thread>
#include <chrono>

namespace rosee {

// The bank is append-only. A scene/undo entry only needs the slot number.
// The worker owns the decks, including every allocation and file read.
struct Whole {
	static constexpr int imported = -999;
	static void readFx(const float* x, core::InsertState& s) {
		s.fx = clampi(static_cast<int>(x[0]),0,core::IFX_COUNT-1);
		s.mix = clampf(x[1],0.f,1.f);
		s.pos = core::INS_POST;
		const auto& spec = core::insertSpec(s.fx);
		for (int j = 0; j < spec.count && j < 8; ++j)
			s.p[s.fx][j] = core::InsertState::clampSetting(x[j+2],spec.p[j].steps);
	}
	static void writeFx(float* x, const core::InsertState& s) {
		x[0] = s.fx;
		x[1] = s.mix;
		for (int k = 0; k < 8; ++k) x[2+k] = s.p[s.fx][k];
	}
	static void unpack(float* b, const atelier::Sound& s) {
		for (int j = 0; j < 8; ++j)
			b[MAC+j] = s.v[onde::macroP(j)];
		b[WET] = s.v[onde::P_FXMIX];
		for (int j = 0; j < 6; ++j)
			writeFx(b+CHAIN+10*j,s.fx.slot[s.fx.order[j]]);
	}
	struct Lane {
		std::unique_ptr<lisiere::Deck> owned;
		std::atomic<lisiere::Deck*> ready{nullptr};
		std::atomic<bool> wanted{false};
		lisiere::Deck* d = nullptr;
		int loaded = -1, key = -1, pending = -1, velocity = 0, lateGate = 0;
		float sr = 0.f;
		float last[BANK_CTLS] = {};
		bool effects = false;
		void off() {
			if (key >= 0 && d) d->a.noteOff(key);
			key = -1;
		}
		void cancel() {
			pending = -1;
			lateGate = 0;
			off();
		}
		float outL = 0.f, outR = 0.f, oldL = 0.f, oldR = 0.f, fade = 0.f;
		void replace() {
			if (loaded > 0) {
				oldL = outL;
				oldR = outR;
				fade = 1.f;
			}
			off();
			lateGate = 0;
		}
		void hit(int k, int vel) {
			pending = k;
			velocity = vel;
		}
		void block(const float* b, const lisiere::Slot* slot, float rate, float bpm) {
			const int id = slot ? static_cast<int>(b[BANK]) : 0;
			bool any = false;
			for (int i = CHAIN; i < BANK_CTLS; i += 10) any |= b[i] > 0;
			if (!id) cancel();
			if (!id && !any) {
				if (loaded >= 0) {
					replace();
					d->a.eng->kill();
					loaded = -1;
				}
				return;
			}
			if (!d) {
				wanted.store(true);
				d = ready.load();
				if (!d) return;
			}
			if (sr != rate) {
				d->setSampleRate(rate);
				sr = rate;
			}
			if (loaded == id && !std::memcmp(last+CHAIN,b+CHAIN,sizeof(float)*(BANK_CTLS-CHAIN))) {
				for (int j = 0; j < 8; ++j) d->a.eng->v[onde::macroP(j)] = b[MAC+j];
				d->a.eng->v[onde::P_FXMIX] = last[WET] = b[WET];
				last[AMOUNT] = b[AMOUNT];
			}
			else {
				if (loaded != id) {
					replace();
					if (slot) {
						d->load(*slot, false);
						std::memcpy(d->a.duckNow,slot->s.duck,sizeof(slot->s.duck));
						d->restart(true);
						d->start();
					}
					else { d->a.eng->kill(); pending = -1; }
					loaded = id;
				}
				std::memcpy(last, b, sizeof(last));
				for (int j = 0; j < 8; ++j) d->a.eng->v[onde::macroP(j)] = b[MAC + j];
				d->a.eng->v[onde::P_FXMIX] = b[WET];
				effects = any;
				onde::FxState fx;
				for (int i = 0; i < 6; ++i) readFx(b+CHAIN+10*i,fx.slot[i]);
				d->takeFx(fx);
			}
			d->block(bpm);
		}
		bool play(float& l, float& r, bool gate, float sidechain = 0.f) {
			if (loaded < 0 && fade <= 0.f) return false;
			if (loaded > 0 && last[AMOUNT] > 0.f) {
				if (pending >= 0) {
					off();
					key = pending;
					d->noteOn(key, velocity);
					lateGate = gate ? 0 : static_cast<int>(sr*.08f);
					pending = -1;
				}
				else if (lateGate > 0) --lateGate;
				else if (!gate) off();
				float a, b;
				d->a.duckIn = sidechain;
				if (l == 0.f && r == 0.f && last[AMOUNT] == 1.f)
					d->process(a, b, 0.f, static_cast<int>(sr * lisiere::kSleep));
				else {
					d->a.eng->process(nullptr,a,b);
					a = a*last[AMOUNT] + 5.f*l;
					b = b*last[AMOUNT] + 5.f*r;
					d->a.afterOsc(a,b);
					d->a.levelStep(a,b);
					a = core::fbguard::softCeiling(a);
					b = core::fbguard::softCeiling(b);
				}
				l = 0.2f*a;
				r = 0.2f*b;
			}
			else if (loaded >= 0 && effects) {
				off();
				float a = 5.f*l, b = 5.f*r;
				d->a.chain->process(a,b);
				l += last[WET] * (0.2f*a-l);
				r += last[WET] * (0.2f*b-r);
			}
			if (fade > 0.f) {
				l += (oldL-l)*fade;
				r += (oldR-r)*fade;
				fade -= 1.f / (.003f*sr);
			}
			outL = l;
			outR = r;
			return true;
		}
	} lane[kVoices];
	std::mutex writer; // only the worker and the user-bank reader
	lisiere::Paths paths;
	std::unique_ptr<lisiere::Slot[]> bank{new lisiere::Slot[kReceived]};
	int place[kReceived] = {};
	uint32_t ticket[kReceived] = {};
	std::atomic<int> count{0};
	int read = 0;
	uint32_t seen = atelier::SoundBus::get().now(atelier::SoundBus::TO_ROSEE);
	std::string documents, factory, store;
	std::thread worker;
	std::atomic<bool> failed{false}, full{false};
	std::atomic<bool> active{false};
	bool running() const { return active.load(); }
	void stop() {
		active.store(false);
		if (worker.joinable()) worker.join();
	}
	~Whole() { stop(); }
	void start(int64_t id) {
		if (active.exchange(true)) return;
		worker = std::thread([this,id] {
			auto& bus = atelier::SoundBus::get();
			while (running()) {
				try {
					if (seen != bus.now(atelier::SoundBus::TO_ROSEE)) {
						atelier::Parcel p;
						if (bus.take(atelier::SoundBus::TO_ROSEE, seen, id, p)) {
							std::lock_guard<std::mutex> guard(writer);
							const int n = count.load();
							if (n >= kReceived) { full.store(true); continue; }
							auto& s = bank[n];
							s.s = p.s;
							s.s.fx.sane();
							s.style = p.style;
							s.family = p.family;
							s.seed = p.seed;
							s.full = 1;
							s.setName(p.name);
							s.sample = paths.intern(p.sample);
							for (int j = 0; j < onde::kUserSlots; ++j) s.s.user[j] = paths.intern(p.path[j]);
							place[n] = p.to.place;
							ticket[n] = p.ticket;
							count.store(n+1);
						}
					}
					for (auto& x : lane) {
						if (!x.owned && x.wanted.load()) {
							x.owned = std::make_unique<lisiere::Deck>();
							x.owned->a.shelf->setDocuments(documents);
							x.owned->a.shelf->setFactory(factory);
							x.owned->a.shelf->setStore(store);
							x.ready.store(x.owned.get());
						}
						if (x.owned) x.owned->work(paths);
					}
					std::this_thread::sleep_for(std::chrono::milliseconds(12));
				} catch (const std::exception&) {
					failed.store(true);
					std::this_thread::sleep_for(std::chrono::milliseconds(200));
				}
			}
		});
	}
};

} // namespace rosee
