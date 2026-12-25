#pragma once
// (corrjeu) TEMP: User held + an encoder bends a setting; User let go, it comes
// back in 50 ms. The same on every machine (Instrument::tempEvent). Nothing of
// it is written: the settings bent (targets of Instrument::tempTarget, 0..1)
// are put back on their own value before anything that reads the state of the
// machine (a gesture of the Push, an entry of Undo, AUTO STORE at a change of
// scene: tempLeave()), and bent again after it. What moves a setting meanwhile
// (a scene, a lane, Undo) moves the value it comes back to. The patch (Rack's autosave,
// a set) is saved with the values of before (openToSave()). Pure C++17, nothing
// allocated.
#include <cmath>

namespace core {

/// The machine with settings bent, while it runs (audio thread).
struct TempHook {
	void* ctx = nullptr;
	void (*leave)(void* ctx) = nullptr;
};
inline TempHook*& tempHook() {
	static thread_local TempHook* hook = nullptr;
	return hook;
}
/// Called before a state is kept (Undo, a scene left): the settings bent are
/// their own value again. Nothing bent: nothing.
inline void tempLeave() {
	if (TempHook* h = tempHook())
		h->leave(h->ctx);
}

struct Temp {
	static constexpr int kMax = 16;
	static constexpr float kBackSeconds = 0.05f;
	static constexpr float kSettleSeconds = 0.003f;  // a machine may round what was put, within it
	static constexpr int kPutEvery = 16;             // samples between two puts on the way back
	struct Item {
		int target = -1;
		int steps = 0;       // a switch: its places minus one; 0 = continuous
		float base = 0.f;    // its own value
		float offset = 0.f;  // what the hand adds
		float wrote = 0.f;   // as read after the last put
		float put = 0.f;     // what was put, < 0 = to put again
		bool fresh = false;  // turned, or put again after its own value: what the machine rounds is no move
	};
	Item item[kMax];
	int n = 0;
	bool held = false;
	bool opened = false;  // the settings are on their own values until the next service()
	float level = 1.f, settle = 0.f;
	float pause = 0.f;  // seconds before they are bent again
	int wait = 0;

	bool active() const { return n > 0; }
	static float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
	/// The value `target` comes back to (`now` when it is not bent).
	float baseOf(int target, float now) const {
		for (int i = 0; i < n && !opened; i++)
			if (item[i].target == target)
				return item[i].base;
		return now;
	}
	/// A turn: false = no room.
	template <class Read>
	bool turn(int target, int steps, int delta, bool fine, Read read) {
		if (!held && n > 0)
			return true;  // on its way back: 50 ms
		int at = -1;
		for (int i = 0; i < n; i++)
			if (item[i].target == target)
				at = i;
		if (at < 0) {
			if (n >= kMax)
				return false;
			if (n == 0) {
				opened = false;
				settle = 0.f;
			}
			at = n++;
			item[at] = Item();
			item[at].target = target;
			item[at].steps = steps;
			item[at].base = item[at].wrote = item[at].put = read(target);
		}
		held = true;
		level = 1.f;
		Item& t = item[at];
		const float d = static_cast<float>(delta) * (steps > 0 ? 1.f / static_cast<float>(steps) : fine ? 0.002f : 0.02f);
		t.offset = clamp01(t.base + t.offset + d) - t.base;
		t.fresh = true;
		wait = 0;
		return true;
	}
	void release() { held = false; }
	/// The patch is being saved: what `kept` says lies in the machine's own state is put on its
	/// own value until the next service(). The value saved of item i: item[i].base.
	template <class Read, class Write, class Kept>
	void openToSave(Read read, Write write, Kept kept) {
		if (!opened)
			follow(read);
		for (int i = 0; i < n; i++) {
			if (opened || !kept(item[i].target))
				continue;
			write(item[i].target, item[i].base);
			item[i].put = -1.f;
			item[i].fresh = true;
		}
		reread(read);
		settle = kSettleSeconds;  // the machine, playing meanwhile, may hand back the bent value it held
	}
	/// On their own values, until the next service().
	template <class Read, class Write>
	void open(Read read, Write write) {
		if (n == 0 || opened)
			return;
		follow(read);
		for (int i = 0; i < n; i++) {
			write(item[i].target, item[i].base);
			item[i].put = -1.f;
			item[i].fresh = true;
		}
		reread(read);
		opened = true;
		settle = 0.f;
	}
	/// Every sample while active: before the machine plays. What moves a setting by itself is
	/// followed, except just after a turn (settle).
	template <class Read, class Write>
	void service(float dt, Read read, Write write) {
		if (n == 0)
			return;
		if (opened && pause > 0.f) {
			pause -= dt;
			return;
		}
		pause = 0.f;
		follow(read);
		if (settle > 0.f)
			settle -= dt;
		opened = false;
		bool due = held, wrote = false;
		if (!held) {
			level -= dt / kBackSeconds;
			if (level <= 0.f) {
				for (int i = 0; i < n; i++)
					write(item[i].target, item[i].base);
				n = 0;
				return;
			}
			if (--wait <= 0) {
				wait = kPutEvery;
				due = true;
			}
		}
		for (int i = 0; i < n; i++) {
			Item& t = item[i];
			const float v = clamp01(t.base + t.offset * (held ? 1.f : t.steps > 0 ? 0.f : level));
			if (t.put >= 0.f && (!due || std::fabs(v - t.put) <= 1e-7f))
				continue;
			write(t.target, v);
			t.put = v;
			if (t.fresh || !held)
				settle = kSettleSeconds;
			t.fresh = false;
			wrote = true;
		}
		if (wrote)
			reread(read);
	}

private:
	/// After all the writes of a round: one may move what another holds (a common control of
	/// CANOPEE moves several params), and that is no other hand's.
	template <class Read>
	void reread(Read read) {
		for (int i = 0; i < n; i++)
			item[i].wrote = read(item[i].target);
	}
	template <class Read>
	void follow(Read read) {
		for (int i = 0; i < n; i++) {
			const float now = read(item[i].target);
			if (std::fabs(now - item[i].wrote) <= 1e-6f)
				continue;
			if (settle <= 0.f) {
				item[i].base = now;  // moved by something else: it comes back there
				item[i].put = -1.f;
			}
			item[i].wrote = now;
		}
	}
};

}  // namespace core
