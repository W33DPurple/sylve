#pragma once
// (app_seve) What the page SEVE of the application (app/ui/Seve.cpp) sees of the
// module: it asks (a queue, taken between two samples on the audio thread) and it
// reads copies published whole. The params are read on the module itself
// (pid(source, knob), their ids start at 0). UI thread only.
#include "PushSeve.hpp"

#include <string>
#include <vector>

namespace pushseve {

/// What the sources hold beside their Rack params, but the curves.
struct Beside {
	int16_t more[kSources][kMoreSteps];
	uint8_t pulses[kSources][kSteps];
	uint8_t extra[kSources];
	float pace[kSources];
	float xFrom[kSources], xRate[kSources], xDepth[kSources];
	uint8_t sel, frozen, canUndo, canRedo;
	int8_t copied;
	uint8_t style, genAll, autoStore;  // what GEN makes, on all of them or the one chosen; the scenes kept as they are left
	float amount;                      // how much MUTATE moves
};
/// One writer (audio), one struct, a sequence count: nobody waits.
template <typename T>
struct WordLink {
	static_assert(std::is_trivially_copyable<T>::value && sizeof(T) % 4 == 0, "whole words");
	static constexpr int kWords = static_cast<int>(sizeof(T) / 4);
	std::atomic<uint32_t> seq{0};
	std::atomic<uint32_t> word[kWords] = {};
	uint32_t last[kWords] = {};
	void publish(const T& t) {
		if (seq.load(std::memory_order_relaxed) && std::memcmp(last, &t, sizeof(T)) == 0)
			return;
		std::memcpy(last, &t, sizeof(T));
		const uint32_t s = seq.load(std::memory_order_relaxed);
		seq.store(s + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		for (int i = 0; i < kWords; i++)
			word[i].store(last[i], std::memory_order_relaxed);
		seq.store(s + 2, std::memory_order_release);
	}
	bool read(T& out) const {
		const uint32_t s = seq.load(std::memory_order_acquire);
		if (!s || (s & 1u))
			return false;
		uint32_t w[kWords];
		for (int i = 0; i < kWords; i++)
			w[i] = word[i].load(std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_acquire);
		if (seq.load(std::memory_order_relaxed) != s)
			return false;
		std::memcpy(static_cast<void*>(&out), w, sizeof(T));
		return true;
	}
};

struct AppPage {
	virtual ~AppPage() = default;
	virtual bool ask(const AppAsk& a) = 0;
	virtual bool askCurve(const CurveAsk& a) = 0;
	virtual bool curve(int source, Curve& out) const = 0;
	virtual bool beside(Beside& out) const = 0;
	/// Where source `s` reads: a SEQ its step, a CURVE 0..1 (< 0: at rest on END), an LFO its phase.
	virtual float playsAt(int s) const = 0;
	/// The words of a setting, the Push's.
	virtual void words(int s, int k, char* name, size_t ns, char* value, size_t vs) const = 0;
	/// A target of SEVE's own (its slot 0..kTargets-1): false = free.
	virtual bool target(int slot, int& source, float& depth, char* name, size_t size) const = 0;
	virtual void targetOff(int slot) = 0;
	virtual void targetTurn(int slot, float change) = 0;
	virtual void learn(int source) = 0;  // -1 = off
	virtual int learning() const = 0;
};

/// The links from its sources to the machines, as the window knows them (app/ui/Liens.cpp, set by app/ui/Seve.cpp), for
/// its page (facades/SeveSheet.hpp).
struct LinksDoor {
	struct Link {
		int source;
		std::string machine, name;
		uint32_t color;
		float amount;
		bool off;
		int64_t id;  // the machine, the number of its setting
		int target;
	};
	std::vector<Link> (*links)() = nullptr;
	void (*undo)(bool redo) = nullptr;  // the page includes routes kept by the destination
	/// The n-th of those said last; an amount of 0 takes it away; `going`: the same gesture goes on.
	void (*set)(int n, float amount, bool off, bool going) = nullptr;
	void (*arm)(int source, int64_t machine) = nullptr;  // that machine (-1: the one chosen) opens with its window LINKS on this source
	/// The machines it can move: [["id", name, "#colour"], ...]. The settings of one of them, or those of all with a word in their
	/// name, sixty at most: [["id", number, name, element, page], ...].
	std::string (*machines)() = nullptr;
	std::string (*goals)(const char* machine, const char* word) = nullptr;
	void (*make)(int source, int64_t machine, int target, float amount) = nullptr;  // 0: no more
};
inline LinksDoor& linksDoor() {
	static LinksDoor door;
	return door;
}

}  // namespace pushseve
