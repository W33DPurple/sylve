#pragma once
// (lisiere) A WHOLE sound of ATELIER from one machine to another, with no cable:
// ATELIER's SEND to LISIERE, LISIERE's RETURN to ATELIER. onde::SendBus carries
// ONDE's params and the tables; this one carries all of it: the params, the six
// effects and their settings, the points' times, the options, the drawing, the
// files of USER 1-8 and of GEN SAMPLE (by their paths: an index means something
// only in its own machine). Written and read by the workers alone (a mutex, never
// the audio thread's). (1.7) Eight places a way, each with its address (core/SendPlaces.hpp): one machine and
// the track in it, or every machine of the way, as before; two sounds sent at once both arrive.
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
	core::SendTo to;      // (1.7) whose it is
	uint32_t ticket = 0;  // core::SendTickets
};
struct SoundBus {
	enum Way { TO_LISIERE, TO_ATELIER, TO_ROSEE, kWays };
	static constexpr uint32_t kSlots = 8;
	static SoundBus& get() {
		static SoundBus bus;
		return bus;
	}
	void post(int way, const Parcel& p) {
		std::lock_guard<std::mutex> lock(m);
		const uint32_t k = n[way].load(std::memory_order_relaxed) + 1u;
		box[way][k % kSlots] = p;
		n[way].store(k, std::memory_order_release);
	}
	uint32_t now(int way) const { return n[way].load(std::memory_order_acquire); }
	/// The next sound after `seen` for the machine `id`: copied, true. The others' are passed over.
	bool take(int way, uint32_t& seen, int64_t id, Parcel& out) {
		if (now(way) == seen)
			return false;
		std::lock_guard<std::mutex> lock(m);
		const uint32_t h = now(way);
		if (h - seen > kSlots)
			seen = h - kSlots;
		while (seen != h) {
			const Parcel& p = box[way][++seen % kSlots];
			if ((p.to.id >= 0 && p.to.id != id) || core::SendTickets::get().dropped(p.ticket))
				continue;
			out = p;
			return true;
		}
		return false;
	}

private:
	std::mutex m;
	Parcel box[kWays][kSlots];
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
inline void postWhole(const Atelier& a, const core::SendTo& to, uint32_t ticket) {
	Parcel p = parcelOf(a);
	p.to = to;
	p.ticket = ticket;
	if (to.type == onde::SEND_ROSEE || to.type == onde::SEND_ALL)
		SoundBus::get().post(SoundBus::TO_ROSEE, p);
	if (to.type != onde::SEND_ROSEE)
		SoundBus::get().post(to.type == onde::SEND_ATELIER ? SoundBus::TO_ATELIER : SoundBus::TO_LISIERE, p);
}
/// ATELIER takes a sound LISIERE gave back, or (1.7) another ATELIER sent (the worker, `bench` held): one Undo.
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
	a.say(p.ticket ? "%.16s: from ATELIER" : "%.16s: back from LISIERE", p.name);
	core::SendTickets::get().landed(p.ticket, core::kSendOpen);
}

}  // namespace atelier
