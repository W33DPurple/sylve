#pragma once
// (lot1512 atelier) The sound of ATELIER sent to the ONDE of the other machines,
// with no cable: one place in the plugin (a seqlock: one writer, ATELIER's
// worker; readers anywhere, never locked, never waiting). ATELIER posts the
// params of its sound, a target and a name; a machine that holds an ONDE
// (CANOPEE, ROSEE, RACINE, SPORE) reads it when the serial moves and takes
// the params whose target is its own or ALL. (lot2012 atelier2) The readers:
// CANOPEE / POLLEN / SOURCE (PushCanopee: ondeInbox), RACINE, SPORE and
// (lot2012 rosee2) ROSEE (their Push*.hpp: ondeInbox), each polling the serial
// on the audio thread.
//
//   writer   SendBus::get().post(v, to, ticket, "LEAD PSY")
//   reader   uint32_t seen = SendBus::get().now(); float v[P_COUNT]; int place; uint32_t ticket; char n[16];
//            if (SendBus::get().take(seen, id, SEND_MINE, v, place, ticket, n)) ...
// (1.7) An address (core/SendPlaces.hpp): one machine by its module's id and the place in it; or, as before, ALL or
// every machine of a kind. Eight places, one after the other: two sounds sent at once to two machines both arrive.
// (lot2012 atelier4) The sound carries its tables too (SentTables: the files of
// USER 1-8, the drawing of DRAWN), at the end of the bus: a reader that does not
// ask for them reads as before. A host keeps them in a SentShelf (its ONDE's
// USER 1-8 and DRAWN, built off the audio thread).
#include "Onde.hpp"
#include "../atelier/Drawn.hpp"
#include "../../core/SendPlaces.hpp"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <type_traits>

namespace onde {

// (lot2012 atelier2) POLLEN and SOURCE at the end (a patch keeps the number):
// CANOPEE is CANOPEE alone. ROSEE holds one oscillator of ONDE (OndeSingle),
// not a sound: (lot2012 rosee2) it reads ROSEE and ALL into the voice selected,
// from OSC 1 only (its table, position, fold, symmetry; PushRosee ondeReceive).
// (lisiere) LISIERE at the end: it takes the WHOLE sound (atelier/SoundBus.hpp), as ALL does.
enum SendTarget { SEND_ALL, SEND_CANOPEE, SEND_ROSEE, SEND_RACINE, SEND_SPORE, SEND_POLLEN, SEND_SOURCE, SEND_LISIERE, kSendTargets };
constexpr const char* kSendNames[kSendTargets] = {"ALL", "CANOPEE", "ROSEE", "RACINE", "SPORE", "POLLEN", "SOURCE", "LISIERE"};
// (1.7) SendTo::type of what no old patch could choose: another ATELIER (its whole sound), a machine that plays files.
enum SendMore { SEND_ATELIER = kSendTargets, SEND_FILE };
static_assert(SEND_FILE == core::kSendFiles, "the machines that play files do not know ONDE");
/// (1.7) `to.type` alone, as before the addresses: ALL, or every machine of a kind, each where it always put a sound.
inline void sendKind(core::SendTo& to) {
	char n[34];
	if (to.type >= kSendTargets)
		to.type = SEND_ALL;
	to.id = -1;
	to.place = core::kSendOpen;
	to.way = (to.type == SEND_LISIERE || to.type == SEND_ROSEE) ? core::SW_WHOLE : core::SW_ONDE;
	std::snprintf(n, sizeof(n), "EVERY %s", kSendNames[to.type]);
	to.call(to.type == SEND_ALL ? kSendNames[SEND_ALL] : n, kSendNames[to.type]);
}

// (lot2012 atelier4) What ATELIER's sound plays beside its params: the file of each
// USER slot ("" = empty: ANALOG plays) and the table DRAWN. Plain data (the bus, a
// host's Undo, its patch as text).
constexpr int kSentPath = 320;
struct SentTables {
	char path[kUserSlots][kSentPath];
	atelier::Drawn drawn;
	uint8_t drawnOn = 0;  // the sound plays DRAWN
	uint8_t spare[3] = {0, 0, 0};
	SentTables() { std::memset(path, 0, sizeof(path)); }
	bool any() const {
		for (int s = 0; s < kUserSlots; s++)
			if (path[s][0])
				return true;
		return drawnOn != 0;
	}
	bool same(const SentTables& o) const { return !std::memcmp(this, &o, sizeof(SentTables)); }
	void setPath(int s, const char* p) {
		if (s >= 0 && s < kUserSlots)
			std::snprintf(path[s], kSentPath, "%s", p ? p : "");
	}
	/// As text for a patch: "U3 <path>" lines, "D <the drawing's bytes, hex>".
	std::string text() const {
		std::string out;
		for (int s = 0; s < kUserSlots; s++)
			if (path[s][0]) {
				out += 'U';
				out += static_cast<char>('1' + s);
				out += ' ';
				out += path[s];
				out += '\n';
			}
		if (drawnOn) {
			static const char* hx = "0123456789abcdef";
			const uint8_t* b = reinterpret_cast<const uint8_t*>(&drawn);
			out += "D ";
			for (size_t i = 0; i < sizeof(atelier::Drawn); i++) {
				out += hx[b[i] >> 4];
				out += hx[b[i] & 15];
			}
			out += '\n';
		}
		return out;
	}
	/// From text(): what is not there stays empty. False: nothing understood.
	bool fromText(const char* t) {
		*this = SentTables();
		bool got = false;
		while (t && *t) {
			const char* e = std::strchr(t, '\n');
			const size_t len = e ? static_cast<size_t>(e - t) : std::strlen(t);
			if (len > 3 && t[0] == 'U' && t[1] >= '1' && t[1] < '1' + kUserSlots && t[2] == ' ') {
				const size_t n = len - 3 < static_cast<size_t>(kSentPath - 1) ? len - 3 : static_cast<size_t>(kSentPath - 1);
				std::memcpy(path[t[1] - '1'], t + 3, n);
				path[t[1] - '1'][n] = 0;
				got = true;
			}
			else if (len == 2 + 2 * sizeof(atelier::Drawn) && t[0] == 'D' && t[1] == ' ') {
				auto nib = [](char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; };
				uint8_t* b = reinterpret_cast<uint8_t*>(&drawn);
				for (size_t i = 0; i < sizeof(atelier::Drawn); i++)
					b[i] = static_cast<uint8_t>(nib(t[2 + 2 * i]) * 16 + nib(t[3 + 2 * i]));
				drawnOn = 1;
				got = true;
			}
			t = e ? e + 1 : nullptr;
		}
		return got;
	}
};
static_assert(std::is_trivially_copyable<SentTables>::value && sizeof(SentTables) % 4 == 0, "SentTables: words");
constexpr int kSentWords = static_cast<int>(sizeof(SentTables) / 4);

struct SendBus {
	static constexpr int kName = 16, kSlots = 8;
	static SendBus& get() {
		static SendBus bus;
		return bus;
	}
	/// The params of a sound (P_COUNT values) to the address `to`, named `name` (<= 15 characters). An ATELIER's worker.
	/// (lot2012 atelier4) `tables`: what the sound plays of USER 1-8 and DRAWN (nullptr: none).
	/// (1.6) `gain`: what the sound plays through after LEVEL (ATELIER's match of a GEN, a factor).
	void post(const float* src, const core::SendTo& to, uint32_t ticket, const char* name, const SentTables* tables = nullptr, float gain = 1.f) {
		std::lock_guard<std::mutex> lock(writers);  // (1.7) the workers of two ATELIERs; no reader waits on it
		const uint32_t n = head.load(std::memory_order_relaxed) + 1u;
		Slot& b = slot[n % kSlots];
		const uint32_t s = b.seq.load(std::memory_order_relaxed);
		b.seq.store(s + 1, std::memory_order_relaxed);  // odd: being written
		std::atomic_thread_fence(std::memory_order_release);
		for (int p = 0; p < P_COUNT; p++)
			b.v[p].store(src[p], std::memory_order_relaxed);
		b.num.store(n, std::memory_order_relaxed);
		b.id.store(to.id, std::memory_order_relaxed);
		b.place.store(to.place, std::memory_order_relaxed);
		b.type.store(to.type, std::memory_order_relaxed);
		b.ticket.store(ticket, std::memory_order_relaxed);
		b.trim.store(gain, std::memory_order_relaxed);
		bool end = !name;
		for (int i = 0; i < kName; i++) {
			const char c = !end && i < kName - 1 ? name[i] : 0;
			end = end || c == 0;
			b.nm[i].store(c, std::memory_order_relaxed);
		}
		const SentTables none;
		uint32_t w[kSentWords];
		std::memcpy(w, tables ? tables : &none, sizeof(w));
		for (int i = 0; i < kSentWords; i++)
			b.ex[i].store(w[i], std::memory_order_relaxed);
		b.seq.store(s + 2, std::memory_order_release);  // even: whole
		head.store(n, std::memory_order_release);
	}
	/// The next sound after `seen`, for the machine `id` of kind `type`: copied, true. False: nothing new, not for it, or
	/// being written; `seen` goes past what is not for it (one sound a call: ask again at the next block). `place`: where
	/// (kSendOpen: where the machine always put it). Once it has landed: SendTickets::landed(ticket, place).
	/// (lot2012 atelier4) `tables` (nullptr: not asked): what the sound plays of USER 1-8 and DRAWN.
	bool take(uint32_t& seen, int64_t id, int type, float* dst, int& place, uint32_t& ticket, char* name, SentTables* tables = nullptr, float* gain = nullptr) const {
		const uint32_t h = head.load(std::memory_order_acquire);
		if (h == seen)
			return false;
		const uint32_t n = h - seen > static_cast<uint32_t>(kSlots) ? h - kSlots + 1u : seen + 1u;  // left behind: the oldest still there
		const Slot& b = slot[n % kSlots];
		const uint32_t s0 = b.seq.load(std::memory_order_acquire);
		if (s0 & 1u)
			return false;
		const bool there = b.num.load(std::memory_order_relaxed) == n;
		const int64_t who = b.id.load(std::memory_order_relaxed);
		const int kind = b.type.load(std::memory_order_relaxed);
		const uint32_t t = b.ticket.load(std::memory_order_relaxed);
		const bool mine = there && (who >= 0 ? who == id : kind == SEND_ALL || kind == type) && !core::SendTickets::get().dropped(t);
		if (mine) {
			for (int p = 0; p < P_COUNT; p++)
				dst[p] = b.v[p].load(std::memory_order_relaxed);
			place = b.place.load(std::memory_order_relaxed);
			ticket = t;
			if (gain)
				*gain = b.trim.load(std::memory_order_relaxed);
			for (int i = 0; i < kName; i++)
				name[i] = b.nm[i].load(std::memory_order_relaxed);
			name[kName - 1] = 0;
			if (tables) {
				uint32_t w[kSentWords];
				for (int i = 0; i < kSentWords; i++)
					w[i] = b.ex[i].load(std::memory_order_relaxed);
				std::memcpy(static_cast<void*>(tables), w, sizeof(w));
			}
		}
		std::atomic_thread_fence(std::memory_order_acquire);
		if (b.seq.load(std::memory_order_relaxed) != s0)
			return false;
		seen = n;
		return mine;
	}
	/// (lot2012 atelier2) A reader's first `seen`: what was posted before it is not its.
	uint32_t now() const { return head.load(std::memory_order_acquire); }

private:
	struct Slot {
		std::atomic<uint32_t> seq{0}, num{0}, ticket{0};
		std::atomic<int64_t> id{-1};
		std::atomic<int> place{core::kSendOpen}, type{SEND_ALL};
		std::atomic<float> v[P_COUNT];
		std::atomic<float> trim{1.f};  // (1.6)
		std::atomic<char> nm[kName];
		std::atomic<uint32_t> ex[kSentWords];  // (lot2012 atelier4) a SentTables, word by word
	};
	std::mutex writers;
	std::atomic<uint32_t> head{0};  // how many were posted
	Slot slot[kSlots];
	SendBus() {
		core::SendTickets::get();  // made here, not at the first sound, on the audio thread
		for (Slot& b : slot) {
			for (auto& x : b.v)
				x.store(0.f, std::memory_order_relaxed);
			for (auto& c : b.nm)
				c.store(0, std::memory_order_relaxed);
			for (auto& x : b.ex)
				x.store(0u, std::memory_order_relaxed);
		}
	}
};

// (lot2012 atelier4) A host's tables of ATELIER: the USER 1-8 and the DRAWN its ONDE
// plays (one set for the machine, as RACINE's NEURO slots; its own shelf, apart from
// NEURO's). post() hands a SentTables over (any one thread at a time: the audio
// thread, or the patch read while the engine waits): the worker of the shelves
// (neurotable::Worker, Shelf::before) asks the files and builds DRAWN (three
// buffers, as ATELIER); the audio thread takes them in tick() and gives them to
// its engines (give()). Nothing allocated, nothing waits on the audio thread.
struct SentShelf {
	neurotable::Shelf shelf;
	atelier::DrawnTable drawnTab;
	SentShelf() {
		shelf.before = &SentShelf::hook;
		shelf.beforeCtx = this;
		for (auto& x : box)
			x.store(0u, std::memory_order_relaxed);
	}
	SentShelf(const SentShelf&) = delete;
	SentShelf& operator=(const SentShelf&) = delete;

	/// The tables to play from now on (an empty SentTables: none, ANALOG as before).
	void post(const SentTables& t) {
		uint32_t w[kSentWords];
		std::memcpy(w, &t, sizeof(w));
		const uint32_t s = boxSeq.load(std::memory_order_relaxed);
		boxSeq.store(s + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		for (int i = 0; i < kSentWords; i++)
			box[i].store(w[i], std::memory_order_relaxed);
		boxSeq.store(s + 2, std::memory_order_release);
	}
	// --- the audio thread ---------------------------------------------------------------------
	/// Once a block: a table that came (one slot a call), DRAWN built again.
	template <class Used>
	void tick(Used used) {
		shelf.take(used);
		const uint32_t m = drawnMade.load(std::memory_order_acquire);
		if (m != drawnSeen.load(std::memory_order_relaxed)) {
			drawnLive = drawnTab.live();
			drawnSeen.store(m, std::memory_order_release);
		}
	}
	const neurotable::Table* user(int s) const { return shelf.at(s); }
	const float* drawn() const { return drawnOn.load(std::memory_order_relaxed) ? drawnLive : nullptr; }
	/// The tables into an engine (nullptr shelf: none, as before).
	static void give(const SentShelf* ss, Engine& e) {
		for (int s = 0; s < kUserSlots; s++)
			e.user[s] = ss ? ss->user(s) : nullptr;
		e.drawnTable = ss ? ss->drawn() : nullptr;
	}

	// --- the worker (Shelf::service) ------------------------------------------------------------
	static void hook(void* p) { static_cast<SentShelf*>(p)->work(); }
	void work() {
		const uint32_t s0 = boxSeq.load(std::memory_order_acquire);
		if (!(s0 & 1u) && s0 != boxSeen) {
			uint32_t w[kSentWords];
			for (int i = 0; i < kSentWords; i++)
				w[i] = box[i].load(std::memory_order_relaxed);
			std::atomic_thread_fence(std::memory_order_acquire);
			if (boxSeq.load(std::memory_order_relaxed) == s0) {
				boxSeen = s0;
				std::memcpy(static_cast<void*>(&want), w, sizeof(w));
				for (int s = 0; s < kUserSlots; s++)
					shelf.restore(s, std::string(want.path[s]), neurotable::CY_AUTO);
				if (!want.drawnOn)
					drawnOn.store(false, std::memory_order_relaxed);
			}
		}
		if (want.drawnOn) {
			const uint32_t k = want.drawn.key();
			if (drawnBuilt && k == drawnKey) {
				drawnOn.store(true, std::memory_order_relaxed);
				return;
			}
			const uint32_t made = drawnMade.load(std::memory_order_relaxed);
			if (made - drawnSeen.load(std::memory_order_acquire) > 1u)
				return;  // the audio thread has not taken the last one yet
			drawnTab.build(want.drawn);
			drawnKey = k;
			drawnBuilt = true;
			drawnMade.store(made + 1, std::memory_order_release);
			drawnOn.store(true, std::memory_order_relaxed);
		}
	}

private:
	std::atomic<uint32_t> boxSeq{0};
	std::atomic<uint32_t> box[kSentWords];
	// The worker's.
	uint32_t boxSeen = 0;
	SentTables want;
	uint32_t drawnKey = 0;
	bool drawnBuilt = false;
	// Between.
	std::atomic<uint32_t> drawnMade{0}, drawnSeen{0};
	std::atomic<bool> drawnOn{false};
	// The audio thread's.
	const float* drawnLive = nullptr;
};

}  // namespace onde
