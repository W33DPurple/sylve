#pragma once
// (1.7) SEND of ATELIER, its addresses: which machine of the session, and where in it (LISIERE's track 2, RACINE's
// sound B, FORET's track 12). Before: a KIND of machine only ("LISIERE"), every machine of it took the sound, each on
// the place it had open.
//
//   SendTo       an address: the machine (its module's id) and the place, how the sound travels, their names
//   SendList     every address of now, for ATELIER's encoder, its screen, its panel. Made by the window's thread
//                (AtelierWidget::step: no module comes or goes while it reads them), read by any other, never locked
//   WordBox      one plain value handed from one thread to another (a seqlock: one writer)
//   SendTickets  a number for each sound sent; the machine that takes it says so, where it landed. ATELIER says
//                "SENT > LISIERE 2, TRACK 1" once it did, never before
//
// Rack-free, nothing allocated: the audio thread may call all of it.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

namespace core {

/// How a sound travels: ONDE's params and tables (onde::SendBus), all of ATELIER's sound (atelier::SoundBus), or a
/// file rendered, then loaded there (Instrument::sendFile).
enum SendWay : uint8_t { SW_ONDE, SW_WHOLE, SW_FILE };
/// Places that are no number: where the machine always put it (the track open, the sound edited), its first empty one.
constexpr int kSendOpen = -1, kSendEmpty = -2;
/// Of a ticket: the machine had no empty place, or it would not.
constexpr int kSendNoRoom = -3;
/// SendTo::type of a machine that plays files (onde::SEND_FILE).
constexpr int kSendFiles = 9;

struct SendTo {
	int64_t id = -1;      // the module's; -1: every machine of `type`, as before
	int16_t place = kSendOpen;
	uint8_t type = 0;     // onde::SendTarget (0 = ALL), or one of the two after them (SEND_ATELIER, SEND_FILE)
	uint8_t way = SW_ONDE;
	uint8_t gone = 0;     // chosen, and no longer in the session
	char brief[9] = "ALL";              // "LISI2 T1": a column of the Push
	char name[34] = "ALL";              // "LISIERE 2, TRACK 1"
	bool same(const SendTo& o) const { return id == o.id && place == o.place && (id >= 0 ? way == o.way : type == o.type); }
	void call(const char* long_, const char* short_) {
		std::snprintf(name, sizeof(name), "%s", long_);
		std::snprintf(brief, sizeof(brief), "%s", short_);
	}
};
static_assert(std::is_trivially_copyable<SendTo>::value && sizeof(SendTo) == 56, "SendTo: whole words");

/// A place of a machine that can take a sound, as the machine says it (Instrument::sendPlace, the window's thread).
struct SendPlace {
	int16_t place = kSendOpen;
	uint8_t type = 0, way = SW_ONDE;
	char name[16] = "";   // "TRACK 2", "SOUND B"
	char brief[5] = "";   // "T2", "B"
	char what[18] = "";   // what it holds now, "LEAD PSY"; "" when it is empty or not known
	bool empty = false;   // it holds nothing
	void set(int where, int kind, int how, const char* word, int number, const char* letter) {
		place = static_cast<int16_t>(where);
		type = static_cast<uint8_t>(kind);
		way = static_cast<uint8_t>(how);
		if (number > 0) {
			std::snprintf(name, sizeof(name), "%.10s %d", word, number);
			std::snprintf(brief, sizeof(brief), "%.1s%d", letter, number > 999 ? 999 : number);
		}
		else {
			std::snprintf(name, sizeof(name), "%s", word);
			std::snprintf(brief, sizeof(brief), "%s", letter);
		}
	}
	/// A place that takes a file.
	void file(int where, const char* word, int number, const char* letter) { set(where, kSendFiles, SW_FILE, word, number, letter); }
	void holds(const char* t) {
		std::snprintf(what, sizeof(what), "%s", t ? t : "");
		empty = !what[0];
	}
};

template <class T>
struct WordBox {
	static_assert(std::is_trivially_copyable<T>::value && sizeof(T) % 4 == 0, "words");
	static constexpr int kWords = static_cast<int>(sizeof(T) / 4);
	WordBox() {
		for (auto& x : w)
			x.store(0u, std::memory_order_relaxed);
	}
	void put(const T& t) {
		uint32_t v[kWords];
		std::memcpy(v, &t, sizeof(v));
		const uint32_t s = seq.load(std::memory_order_relaxed);
		seq.store(s + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		for (int i = 0; i < kWords; i++)
			w[i].store(v[i], std::memory_order_relaxed);
		seq.store(s + 2, std::memory_order_release);
	}
	/// Something put since `seen`: copied. False: nothing new, or being written (ask again).
	bool take(uint32_t& seen, T& out) const {
		const uint32_t s = seq.load(std::memory_order_acquire);
		if ((s & 1u) || s == seen)
			return false;
		uint32_t v[kWords];
		for (int i = 0; i < kWords; i++)
			v[i] = w[i].load(std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_acquire);
		if (seq.load(std::memory_order_relaxed) != s)
			return false;
		std::memcpy(static_cast<void*>(&out), v, sizeof(v));
		seen = s;
		return true;
	}

private:
	std::atomic<uint32_t> seq{0};
	std::atomic<uint32_t> w[kWords];
};

struct SendList {
	static constexpr int kMost = 512, kWords = static_cast<int>(sizeof(SendTo) / 4);
	SendList() {
		for (auto& e : w)
			for (auto& x : e)
				x.store(0u, std::memory_order_relaxed);
	}
	/// The window's thread. 0 addresses: never made yet.
	int count() const { return n.load(std::memory_order_acquire); }
	void put(const SendTo* v, int many) {
		many = many < 0 ? 0 : many > kMost ? kMost : many;
		const uint32_t s = seq.load(std::memory_order_relaxed);
		seq.store(s + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		for (int i = 0; i < many; i++) {
			uint32_t x[kWords];
			std::memcpy(x, &v[i], sizeof(x));
			for (int k = 0; k < kWords; k++)
				w[i][k].store(x[k], std::memory_order_relaxed);
		}
		n.store(many, std::memory_order_relaxed);
		seq.store(s + 2, std::memory_order_release);
	}
	/// Any thread. False: no such address, or the list being written (what is asked again soon finds it).
	bool at(int i, SendTo& out) const {
		const uint32_t s = seq.load(std::memory_order_acquire);
		if ((s & 1u) || i < 0 || i >= n.load(std::memory_order_relaxed))
			return false;
		uint32_t x[kWords];
		for (int k = 0; k < kWords; k++)
			x[k] = w[i][k].load(std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_acquire);
		if (seq.load(std::memory_order_relaxed) != s)
			return false;
		std::memcpy(static_cast<void*>(&out), x, sizeof(x));
		return true;
	}
	/// Where `t` is in the list, -1: nowhere (or being written).
	int find(const SendTo& t) const {
		const int many = count();
		SendTo e;
		for (int i = 0; i < many; i++)
			if (at(i, e) && e.same(t))
				return i;
		return -1;
	}

private:
	std::atomic<uint32_t> seq{0};
	std::atomic<int> n{0};
	std::atomic<uint32_t> w[kMost][kWords];
};

struct SendTickets {
	static constexpr int kMost = 64;
	static SendTickets& get() {
		static SendTickets t;
		return t;
	}
	SendTickets() {
		for (int i = 0; i < kMost; i++) {
			done[i].store(0u, std::memory_order_relaxed);
			dead[i].store(0u, std::memory_order_relaxed);
			where[i].store(kSendOpen, std::memory_order_relaxed);
		}
	}
	/// A new sound sent (ATELIER's worker). Never 0.
	uint32_t next() {
		uint32_t t;
		do
			t = last.fetch_add(1, std::memory_order_relaxed) + 1u;
		while (!t);
		return t;
	}
	/// The machine took it, on `place` (any thread). `place` kSendNoRoom: it did not.
	void landed(uint32_t t, int place) {
		if (!t)
			return;
		where[t % kMost].store(place, std::memory_order_relaxed);
		done[t % kMost].store(t, std::memory_order_release);
	}
	bool isDone(uint32_t t, int& place) const {
		if (done[t % kMost].load(std::memory_order_acquire) != t)
			return false;
		place = where[t % kMost].load(std::memory_order_relaxed);
		return true;
	}
	/// Nobody took it in time: a machine switched on again later does not find it any more.
	void drop(uint32_t t) { dead[t % kMost].store(t, std::memory_order_release); }
	bool dropped(uint32_t t) const { return t && dead[t % kMost].load(std::memory_order_acquire) == t; }

private:
	std::atomic<uint32_t> last{0};
	std::atomic<uint32_t> done[kMost], dead[kMost];
	std::atomic<int> where[kMost];
};

}  // namespace core
