#pragma once
// (lisiere) A WHOLE sound of ATELIER from one machine to another, with no cable:
// ATELIER's SEND to LISIERE, LISIERE's RETURN to ATELIER. onde::SendBus carries
// ONDE's params and the tables; this one carries all of it: the params, the six
// effects and their settings, the points' times, the options, the drawing, the
// files of USER 1-8 and of GEN SAMPLE (by their paths: an index means something
// only in its own machine). Written and read by the workers alone (a mutex, never
// the audio thread's). One place a way; a newer sound takes the place of the one before.
#include "Atelier.hpp"

#include <mutex>
#include <string>

namespace atelier {

struct Parcel {
	Sound s;  // its `user` means nothing here: `path`
	std::string path[onde::kUserSlots];
	std::string sample;
	int style = 0, family = 0;
	uint32_t seed = 1;
	char name[17] = "";
};
struct SoundBus {
	enum Way { TO_LISIERE, TO_ATELIER, kWays };
	static SoundBus& get() {
		static SoundBus bus;
		return bus;
	}
	void post(int way, const Parcel& p) {
		std::lock_guard<std::mutex> lock(m);
		box[way] = p;
		n[way].fetch_add(1, std::memory_order_release);
	}
	uint32_t now(int way) const { return n[way].load(std::memory_order_acquire); }
	/// A sound newer than `seen`: copied, true.
	bool read(int way, uint32_t& seen, Parcel& out) {
		if (now(way) == seen)
			return false;
		std::lock_guard<std::mutex> lock(m);
		seen = now(way);
		out = box[way];
		return true;
	}

private:
	std::mutex m;
	Parcel box[kWays];
	std::atomic<uint32_t> n[kWays] = {};
};
inline Parcel parcelOf(const Atelier& a) {
	Parcel p;
	p.s = a.cur;
	for (int k = 0; k < onde::kUserSlots; k++)
		p.path[k] = a.userPath(k);
	p.sample = a.smp.path;
	p.style = a.style;
	p.family = a.family;
	p.seed = a.seed;
	a.soundName(p.name, sizeof(p.name));
	return p;
}
inline void postWhole(const Atelier& a) { SoundBus::get().post(SoundBus::TO_LISIERE, parcelOf(a)); }
/// ATELIER takes a sound LISIERE gave back (the worker, `bench` held): one Undo.
inline void takeParcel(Atelier& a, const Parcel& p) {
	a.remember();
	a.cur = p.s;
	a.cur.match = 0;  // (corrfiltres, S2) its number means something only in its own machine
	for (int k = 0; k < onde::kUserSlots; k++)
		a.cur.user[k] = a.internPath(p.path[k]);
	a.style = p.style;
	a.family = p.family;
	a.seed = p.seed;
	a.recipeNow = recipeIn(p.style, p.family, p.seed);
	std::string err;
	if (!p.sample.empty() && p.sample != a.smp.path)
		a.loadSampleHeld(p.sample, err, false);
	a.log(G_EDIT);
	a.changed();
	a.say("%.16s: back from LISIERE", p.name);
}

}  // namespace atelier
