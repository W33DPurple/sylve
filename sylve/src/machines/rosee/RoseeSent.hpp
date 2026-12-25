#pragma once
// (lot2012 rosee5) The table ATELIER sends ROSEE's ONDE, voice by voice. ATELIER's SEND
// (onde::SendBus) carries the params of its sound and its tables (onde::SentTables: the
// files of USER 1-8, the drawing of DRAWN); GEN 1-2 are drawn again from their KIND SEED
// A B, which are among the params. ROSEE holds one oscillator a voice (onde::Single), so
// a voice keeps one table: its reference in VoiceX::sent (the patch, the Undo, the
// climates, the bank, as the rest of the voice):
//   [0] the type (SentType; 0: none, the Table of before, to the bit)
//   [1] the key: a file or a drawing in the machine's SentPool (24 bits, exact in a
//       float); SENT_BANK: the bank's table (16..31, the sixteen ROSEE's Table does not reach)
//   [2..5] GEN's KIND SEED A B (the table is drawn again from them)
// The files and drawings are in the machine's SentPool (eight, the patch's "roseeSent";
// one sent twice is there once): a climate or the bank keeps the key, and plays the table
// while the pool holds it (else the Table of before).
// SentHost builds what the voices play off the audio thread: the worker of the tables
// (neurotable::Worker, Shelf::before) reads the files into the shelf's slot of the voice
// (neurotable's code: as RACINE's USER tables) and makes DRAWN and GEN in the house's
// layout (atelier::DrawnTable::make, onde::GenTables::draw: ATELIER's code), three
// buffers a voice made the first time they are needed. The audio thread posts what each
// voice asks (a seqlock), takes what came at each block and hands it to the voice's
// Single (setSent). Nothing allocated, nothing waits on the audio thread.
#include "../onde/OndeSend.hpp"
#include "../onde/OndeSingle.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

namespace rosee {

enum SentType { SENT_NONE, SENT_USER, SENT_DRAWN, SENT_GEN, SENT_BANK, SENT_TYPES };
constexpr int kSentF = 6;
/// The sixteen tables of the bank after the Table of before (onde: 24-39 on ATELIER's switch).
constexpr const char* kSentBankNames[onde::kTablesMore] = {"SUB",    "REESE",  "HOOVER", "ACID",    "WARMPAD", "GLASS", "AIR",    "SAW+OCT",
                                                           "VOX AH", "VOX OO", "FM BELL", "BARS",  "GONG",    "NOISE", "DIGI NZ", "PLUCK"};

inline int sentTypeOf(const float* s) {
	const int t = static_cast<int>(s[0]);
	return t > SENT_NONE && t < SENT_TYPES ? t : SENT_NONE;
}
inline uint32_t sentKeyOf(const float* s) { return s[1] > 0.f && s[1] < 16777216.f ? static_cast<uint32_t>(s[1]) : 0u; }

/// A path's name without its folder nor its extension, into `out` (no allocation).
inline void sentStem(const char* path, char* out, size_t n) {
	if (!n)
		return;
	const char* b = path;
	for (const char* p = path; *p; p++)
		if (*p == '/' || *p == '\\')
			b = p + 1;
	const char* e = std::strrchr(b, '.');
	size_t len = e && e > b ? static_cast<size_t>(e - b) : std::strlen(b);
	if (len > n - 1)
		len = n - 1;
	std::memcpy(out, b, len);
	out[len] = 0;
}

// --- the pool: the files and drawings the voices refer to --------------------------------------
struct SentPool {
	static constexpr int kN = 8;
	struct Item {
		uint32_t key = 0;  // 0: empty
		uint32_t age = 0;
		uint8_t type = SENT_NONE;
		char path[onde::kSentPath] = {};
		atelier::Drawn drawn;
	};
	Item it[kN];
	uint32_t clock = 0;

	static uint32_t keyOf(int type, const void* b, size_t n) {
		uint32_t k = 2166136261u ^ static_cast<uint32_t>(type);
		const uint8_t* p = static_cast<const uint8_t*>(b);
		for (size_t i = 0; i < n; i++)
			k = (k ^ p[i]) * 16777619u;
		k = (k ^ (k >> 24)) & 0xFFFFFFu;
		return k ? k : 1u;
	}
	const Item* find(uint32_t key, int type) const {
		if (!key)
			return nullptr;
		for (const Item& x : it)
			if (x.key == key && x.type == type)
				return &x;
		return nullptr;
	}
	/// A file (SENT_USER) or a drawing (SENT_DRAWN) in the pool: its key (found or added).
	/// A full pool lets its oldest go, never one of `keep` (the keys the voices play).
	uint32_t add(int type, const char* path, const atelier::Drawn* d, const uint32_t* keep, int nKeep) {
		char p[onde::kSentPath] = {};
		uint32_t key;
		if (type == SENT_USER) {
			std::snprintf(p, sizeof(p), "%s", path ? path : "");
			key = keyOf(type, p, std::strlen(p));
		}
		else if (type == SENT_DRAWN && d)
			key = keyOf(type, d, sizeof(atelier::Drawn));
		else
			return 0;
		clock++;
		for (Item& x : it)
			if (x.key == key && x.type == type) {
				x.age = clock;
				return key;
			}
		int at = -1;
		for (int i = 0; i < kN && at < 0; i++)
			if (!it[i].key)
				at = i;
		for (int i = 0; i < kN && at < 0; i++) {
			bool kept = false;
			for (int j = 0; j < nKeep; j++)
				kept = kept || keep[j] == it[i].key;
			if (!kept && (at < 0 || it[i].age < it[at].age))
				at = i;
		}
		if (at < 0) {  // every one played: the oldest anyway
			at = 0;
			for (int i = 1; i < kN; i++)
				if (it[i].age < it[at].age)
					at = i;
		}
		Item& x = it[at];
		x = Item();
		x.key = key;
		x.age = clock;
		x.type = static_cast<uint8_t>(type);
		if (type == SENT_USER)
			std::memcpy(x.path, p, sizeof(p));
		else
			x.drawn = *d;
		return key;
	}
	bool empty() const {
		for (const Item& x : it)
			if (x.key)
				return false;
		return true;
	}
	/// As text for the patch: "U <key> <path>", "D <key> <the drawing's bytes, hex>" lines.
	std::string text() const {
		std::string out;
		char b[24];
		for (const Item& x : it) {
			if (!x.key)
				continue;
			std::snprintf(b, sizeof(b), "%c %u ", x.type == SENT_USER ? 'U' : 'D', static_cast<unsigned>(x.key));
			out += b;
			if (x.type == SENT_USER)
				out += x.path;
			else {
				static const char* hx = "0123456789abcdef";
				const uint8_t* p = reinterpret_cast<const uint8_t*>(&x.drawn);
				for (size_t i = 0; i < sizeof(atelier::Drawn); i++) {
					out += hx[p[i] >> 4];
					out += hx[p[i] & 15];
				}
			}
			out += '\n';
		}
		return out;
	}
	/// From text(): what is not understood is left out.
	void fromText(const char* t) {
		*this = SentPool();
		int n = 0;
		while (t && *t && n < kN) {
			const char* e = std::strchr(t, '\n');
			const size_t len = e ? static_cast<size_t>(e - t) : std::strlen(t);
			char* after = nullptr;
			const unsigned long key = len > 2 && (t[0] == 'U' || t[0] == 'D') && t[1] == ' ' ? std::strtoul(t + 2, &after, 10) : 0ul;
			if (key > 0 && key < 16777216ul && after && *after == ' ') {
				const char* v = after + 1;
				const size_t vl = len - static_cast<size_t>(v - t);
				Item& x = it[n];
				if (t[0] == 'U' && vl > 0 && vl < static_cast<size_t>(onde::kSentPath)) {
					x = Item();
					std::memcpy(x.path, v, vl);
					x.type = SENT_USER;
					x.key = static_cast<uint32_t>(key);
					n++;
				}
				else if (t[0] == 'D' && vl == 2 * sizeof(atelier::Drawn)) {
					x = Item();
					auto nib = [](char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; };
					uint8_t* b = reinterpret_cast<uint8_t*>(&x.drawn);
					for (size_t i = 0; i < sizeof(atelier::Drawn); i++)
						b[i] = static_cast<uint8_t>(nib(v[2 * i]) * 16 + nib(v[2 * i + 1]));
					x.type = SENT_DRAWN;
					x.key = static_cast<uint32_t>(key);
					n++;
				}
			}
			t = e ? e + 1 : nullptr;
		}
	}
};

// --- what a voice asks, from the audio thread to the worker ---------------------------------------
struct SentWant {
	uint32_t serial = 0;
	uint8_t type = SENT_NONE;
	uint8_t spare[3] = {0, 0, 0};
	float gen[4] = {0.f, 0.f, 0.f, 0.f};
	char path[onde::kSentPath];
	atelier::Drawn drawn;
	SentWant() { std::memset(path, 0, sizeof(path)); }
	/// What the house's table is made of (DRAWN, GEN): the same key, the same table.
	uint32_t houseKey() const {
		return type == SENT_DRAWN ? SentPool::keyOf(type, &drawn, sizeof(drawn)) : SentPool::keyOf(type, gen, sizeof(gen));
	}
};
static_assert(std::is_trivially_copyable<SentWant>::value && sizeof(SentWant) % 4 == 0, "SentWant: words");

template <int kVoicesN>
struct SentHost {
	neurotable::Shelf shelf;  // USER: the slot of voice v (0..7) holds its file
	SentHost() {
		static_assert(kVoicesN <= neurotable::kSlots, "a slot of the shelf a voice");
		shelf.before = &SentHost::hook;
		shelf.beforeCtx = this;
		for (Box& b : box)
			for (auto& w : b.w)
				w.store(0u, std::memory_order_relaxed);
	}
	SentHost(const SentHost&) = delete;
	SentHost& operator=(const SentHost&) = delete;

	// --- the audio thread ------------------------------------------------------------------------
	/// What voice `v` plays from now on (want.serial: a new one each time).
	void post(int v, const SentWant& want) {
		Box& b = box[v];
		uint32_t w[kWords];
		std::memcpy(w, &want, sizeof(w));
		const uint32_t s = b.seq.load(std::memory_order_relaxed);
		b.seq.store(s + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		for (int i = 0; i < kWords; i++)
			b.w[i].store(w[i], std::memory_order_relaxed);
		b.seq.store(s + 2, std::memory_order_release);
	}
	/// Once a block: a file that came (one slot a call), the tables made.
	template <class Used>
	void tick(Used used) {
		shelf.take(used);
		for (House& h : house) {
			const uint32_t m = h.made.load(std::memory_order_acquire);
			if (m != h.seen.load(std::memory_order_relaxed)) {
				h.live = h.pub.load(std::memory_order_relaxed);
				h.seen.store(m, std::memory_order_release);
			}
		}
	}
	/// Voice `v`'s table into its Single: `type` and `serial` what the voice asked last;
	/// SENT_BANK `bankT` the bank's table. Not there yet, or none: the Table of before.
	void give(int v, int type, uint32_t serial, int bankT, onde::Single& s) const {
		if (type == SENT_USER) {
			if (const neurotable::Table* t = shelf.at(v)) {
				s.setSent(t->base(), t->frames, &onde::neuroLayout(), onde::kHarm0, nullptr);
				return;
			}
		}
		else if (type == SENT_DRAWN || type == SENT_GEN) {
			const House& h = house[v];
			if (h.live >= 0 && h.tag[h.live].load(std::memory_order_relaxed) == serial) {
				s.setSent(h.buf[h.live].data(), onde::kFrames, &onde::houseLayout(), onde::kBankHarm0, h.rms[h.live]);
				return;
			}
		}
		else if (type == SENT_BANK && bankT >= onde::kTables && bankT < onde::kTablesAll) {
			s.setSent(s.bank->table(bankT), onde::kFrames, &onde::houseLayout(), onde::kBankHarm0, s.bank->rms[bankT]);
			return;
		}
		s.setSent(nullptr, onde::kFrames, nullptr, onde::kBankHarm0, nullptr);
	}

	// --- the worker (Shelf::service) ---------------------------------------------------------------
	static void hook(void* p) { static_cast<SentHost*>(p)->work(); }
	void work() {
		for (int v = 0; v < kVoicesN; v++) {
			Box& b = box[v];
			const uint32_t s0 = b.seq.load(std::memory_order_acquire);
			if (!(s0 & 1u) && s0 != boxSeen[v]) {
				uint32_t w[kWords];
				for (int i = 0; i < kWords; i++)
					w[i] = b.w[i].load(std::memory_order_relaxed);
				std::atomic_thread_fence(std::memory_order_acquire);
				if (b.seq.load(std::memory_order_relaxed) == s0) {
					boxSeen[v] = s0;
					std::memcpy(static_cast<void*>(&want[v]), w, sizeof(w));
					want[v].path[onde::kSentPath - 1] = 0;
					shelf.restore(v, want[v].type == SENT_USER ? std::string(want[v].path) : std::string(), neurotable::CY_AUTO);
					pending[v] = want[v].type == SENT_DRAWN || want[v].type == SENT_GEN;
				}
			}
			if (pending[v])
				pending[v] = !make(v);
		}
	}

private:
	static constexpr int kWords = static_cast<int>(sizeof(SentWant) / 4);
	struct Box {
		std::atomic<uint32_t> seq{0};
		std::atomic<uint32_t> w[kWords];
	};
	struct House {
		std::vector<float> buf[3];  // made by the worker the first time
		float rms[3][onde::kFrames] = {};
		std::atomic<uint32_t> tag[3];  // the serial of the asking each buffer answers
		uint32_t key[3] = {0, 0, 0};   // the worker's: what each holds
		int side = -1;                 // the worker's: the last made
		std::atomic<int> pub{-1};
		std::atomic<uint32_t> made{0}, seen{0};
		int live = -1;  // the audio thread's
		House() {
			for (auto& t : tag)
				t.store(0u, std::memory_order_relaxed);
		}
	};
	Box box[kVoicesN];
	House house[kVoicesN];
	// The worker's.
	uint32_t boxSeen[kVoicesN] = {};
	SentWant want[kVoicesN];
	bool pending[kVoicesN] = {};

	/// DRAWN or GEN of voice `v` into a buffer the audio thread does not read. False: not
	/// now (the last one not taken yet).
	bool make(int v) {
		House& h = house[v];
		const SentWant& w = want[v];
		const uint32_t k = w.houseKey();
		if (h.side >= 0 && h.key[h.side] == k) {  // that table already: it answers this asking
			h.tag[h.side].store(w.serial, std::memory_order_relaxed);
			return true;
		}
		const uint32_t made = h.made.load(std::memory_order_relaxed);
		if (made - h.seen.load(std::memory_order_acquire) > 1u)
			return false;
		const int s = (h.side + 1 + 3) % 3;
		if (h.buf[s].empty())
			h.buf[s].assign(static_cast<size_t>(onde::kFrames) * onde::kHouseFrame, 0.f);
		if (w.type == SENT_DRAWN)
			atelier::DrawnTable::make(w.drawn, h.buf[s].data(), h.rms[s]);
		else
			onde::GenTables::draw(static_cast<int>(w.gen[0]), static_cast<uint32_t>(w.gen[1]), w.gen[2], w.gen[3], nullptr, h.buf[s].data(), h.rms[s]);
		h.key[s] = k;
		h.tag[s].store(w.serial, std::memory_order_relaxed);
		h.side = s;
		h.pub.store(s, std::memory_order_relaxed);
		h.made.store(made + 1, std::memory_order_release);
		return true;
	}
};

}  // namespace rosee
