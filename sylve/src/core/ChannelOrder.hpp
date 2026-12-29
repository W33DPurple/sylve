#pragma once
// (2026-11-19, REANALYSE4 console) Which of Push Core's eight channels a
// machine heard without a cable takes. Pure C++17, no Rack
// (tests/test_r4_console.cpp); Push Core's widget feeds it from the rack.
//
// BY PLACE (a patch of before, the menu): each machine takes the channel of
// its slot (its place in the rack: slot 1 = channel 1, slot 9 = channel 1
// again), or the next free one, as before.
//
// BY MACHINE (a new Core): each machine of the house has its own channel,
// whatever its place and however many machines there are, in the order of
// the rack bus (core::kRackMachineKeys):
//     1 FORET  2 RACINE  3 CANOPEE  4 CHANT  5 ROSEE  6 BRUME  7 ORAGE  8 RECOLTE
// (ORAGE only when it sends its sound to a channel of its own.) The same
// machine is on the same channel, the same DIRECT out and the same MixMaster
// track from one patch to the next. A second machine of the same kind, a
// replica or a guest takes, in rack order, the first channel whose machine is
// not in the rack, then any free one. A channel already taken by a cable in
// its input stays the cable's.
//
// (corrjeu, 24/12) A MACHINE KEEPS ITS CHANNEL: the two orders above only choose
// the channel of a machine that has none yet. Once heard, a machine stays on its
// channel (its module id, saved) when another one is added, removed or moved in
// the rack: its level, mute, sends, insert, DUCK, scene mutes stay with it. The
// channel of a machine gone is kept for it (Rack's Undo) while there is another
// free one. keep() chooses, settle() says which strips have to follow.
//
// (2026-11-20, volume2) Sixteen channels: the first eight are given exactly as
// before (a patch of before keeps every machine where it was); a machine that
// found none of them (a ninth, unheard before) takes the first free of 9-16.
#include <cstdint>
#include <utility>

namespace chorder {

constexpr int kChannels = 16;
constexpr int kFirstBank = 8;  // the channels given as before
enum Mode { BY_PLACE = 0, BY_MACHINE = 1 };

struct Want {
	int slot = -1;  // its place (0..), rack order; -1 = none
	int kind = -1;  // its machine of the house (core::rackMachineSlot), -1 = another
	int64_t id = -1;  // (corrjeu) its module
	int ask = -2;     // (voies) ASK_NOTHING, ASK_AUTO, or the channel it is put on by hand
};

/// The home channel of a machine of the house (its place on the rack bus).
inline int homeOf(int kind) { return kind >= 0 && kind < kFirstBank ? kind : -1; }

/// (volume2) The machines left without one of the first eight: channels 9-16, in rack order.
inline void spill(const Want* w, int n, bool* taken, int* out);

/// `w`: the machines that want a channel, in rack order (slot ascending).
/// `taken`: the channels a cable already has (updated). `presentKinds`: a bit
/// per machine of the house in the rack, wanting a channel or not. `out[i]`:
/// the channel of w[i], -1 = none (it stays unheard).
inline void assign(const Want* w, int n, bool taken[kChannels], int mode, uint32_t presentKinds, int* out) {
	for (int i = 0; i < n; i++)
		out[i] = -1;
	if (mode == BY_PLACE) {
		for (int i = 0; i < n; i++) {
			if (w[i].slot < 0)
				continue;
			for (int k = 0; k < kFirstBank; k++) {
				int ch = (w[i].slot + k) % kFirstBank;
				if (!taken[ch]) {
					taken[ch] = true;
					out[i] = ch;
					break;
				}
			}
		}
		spill(w, n, taken, out);
		return;
	}
	// Each machine of the house on its own channel (the first of its kind).
	uint32_t homed = 0;
	for (int i = 0; i < n; i++) {
		int h = homeOf(w[i].kind);
		if (h < 0 || (homed & (1u << h)) || taken[h])
			continue;
		homed |= 1u << h;
		taken[h] = true;
		out[i] = h;
	}
	// The others: a channel whose machine is not here first, then any.
	for (int i = 0; i < n; i++) {
		if (out[i] >= 0 || w[i].slot < 0)
			continue;
		for (int pass = 0; pass < 2 && out[i] < 0; pass++)
			for (int ch = 0; ch < kFirstBank; ch++) {
				if (taken[ch] || (pass == 0 && (presentKinds & (1u << ch))))
					continue;
				taken[ch] = true;
				out[i] = ch;
				break;
			}
	}
	spill(w, n, taken, out);
}

inline void spill(const Want* w, int n, bool* taken, int* out) {
	for (int i = 0; i < n; i++) {
		if (out[i] >= 0 || w[i].slot < 0)
			continue;
		for (int ch = kFirstBank; ch < kChannels; ch++)
			if (!taken[ch]) {
				taken[ch] = true;
				out[i] = ch;
				break;
			}
	}
}

// --- (voies, 28/12) SEVERAL MACHINES ON ONE CHANNEL ---------------------------------
// A channel has kShare places. A machine that asked nothing (AUTO) gets a channel of its
// own by the orders above and keeps it; one put on a channel by hand sits with whoever is
// there. The strip (level, sends, EQ, insert, mute, solo) is the channel's: the first
// machine gone, it stays with the others. A machine out of the rack (or cabled) keeps its
// place (Rack's Undo). keep() chooses the channels, settle() moves the places and says
// which strips follow, mutesFollow() what becomes of the mutes.
constexpr int kShare = 4;
constexpr int kMaxWant = 64;
static_assert(kChannels * kShare == 64, "a bit a place in a uint64_t");
enum Ask { ASK_NOTHING = -2, ASK_AUTO = -1 };  // or a channel

/// Who sits on each channel, the machines gone too (their place is kept).
struct Seats {
	int64_t id[kChannels][kShare];  // -1 = nobody
	bool hand[kChannels][kShare];   // put there by hand
	bool on[kChannels][kShare];     // heard there at the last look (not saved)
	int64_t last[kChannels];        // the machine that left its own channel empty: back there, its strip as it left it (not saved)

	Seats() { clear(); }
	void clear() {
		for (int ch = 0; ch < kChannels; ch++) {
			last[ch] = -1;
			for (int k = 0; k < kShare; k++)
				drop(ch, k);
		}
	}
	void drop(int ch, int k) {
		id[ch][k] = -1;
		hand[ch][k] = on[ch][k] = false;
	}
	bool find(int64_t machine, int& ch, int& seat) const {
		for (int c = 0; c < kChannels && machine >= 0; c++)
			for (int k = 0; k < kShare; k++)
				if (id[c][k] == machine) {
					ch = c;
					seat = k;
					return true;
				}
		return false;
	}
	/// Somebody's, gone or not (`handOnly`: put there by hand).
	bool held(int ch, bool handOnly = false) const {
		for (int k = 0; k < kShare; k++)
			if (id[ch][k] >= 0 && (hand[ch][k] || !handOnly))
				return true;
		return false;
	}
	/// The places heard, a bit each.
	uint8_t heard(int ch) const {
		int m = 0;
		for (int k = 0; k < kShare; k++)
			m |= on[ch][k] ? 1 << k : 0;
		return static_cast<uint8_t>(m);
	}
	/// Nobody anywhere: a patch of before.
	bool none() const {
		for (int ch = 0; ch < kChannels; ch++)
			if (held(ch))
				return false;
		return true;
	}
};
inline int countOf(uint8_t places) {
	int n = 0;
	for (int k = 0; k < kShare; k++)
		n += places >> k & 1;
	return n;
}

/// (corrjeu; voies) assign(), the machines that have a place staying on their channel and
/// those that ask one going there (Want::ask), with whoever is there: refused when it is a
/// cable's or full, they stay. `resort`: only what was put by hand stays. Nobody has a
/// place and nobody asks: exactly assign().
inline void keep(const Want* w, int n, bool taken[kChannels], int mode, uint32_t presentKinds, const Seats& s, bool resort, int* out) {
	Want rest[kMaxWant];
	int at[kMaxWant], to[kMaxWant], nr = 0, many[kChannels] = {};
	bool held[kChannels];
	n = n < kMaxWant ? n : kMaxWant;
	for (int i = 0; i < n; i++) {
		int ch = 0, k = 0;
		out[i] = -1;
		if (w[i].slot < 0 || w[i].ask != ASK_NOTHING || !s.find(w[i].id, ch, k) || taken[ch] || (resort && !s.hand[ch][k]))
			continue;
		out[i] = ch;
		many[ch]++;
	}
	for (int i = 0; i < n; i++) {
		if (w[i].slot < 0 || w[i].ask == ASK_NOTHING)
			continue;
		int ch = 0, k = 0, go = w[i].ask;
		const bool seated = s.find(w[i].id, ch, k) && !taken[ch];
		if (go >= 0 && (go >= kChannels || taken[go] || many[go] >= kShare))
			go = seated ? ch : -1;
		else if (go < 0 && seated && many[ch] == 0)
			go = ch;  // AUTO, alone there: its own already
		if (go >= 0) {
			out[i] = go;
			many[go]++;
		}
	}
	for (int ch = 0; ch < kChannels; ch++) {
		taken[ch] = taken[ch] || many[ch] > 0;
		held[ch] = taken[ch] || s.held(ch, resort);
	}
	for (int i = 0; i < n; i++)
		if (out[i] < 0) {
			at[nr] = i;
			rest[nr++] = w[i];
		}
	assign(rest, nr, held, mode, presentKinds, to);
	for (int k = 0; k < nr; k++) {
		int ch = to[k];
		// None of the first eight free but one a machine gone (or cabled) kept: that one.
		if (rest[k].slot >= 0 && (ch < 0 || ch >= kFirstBank))
			for (int c = 0; c < kFirstBank; c++)
				if (!taken[c]) {
					bool given = false;
					for (int j = 0; j < nr; j++)
						given = given || (j != k && to[j] == c);
					if (given)
						continue;
					ch = c;
					break;
				}
		to[k] = ch;
		out[at[k]] = ch;
		if (ch >= 0)
			taken[ch] = true;
	}
}

/// What settle() moved.
struct Moves {
	int8_t from[kChannels];             // where each strip comes from: itself, another channel, -1 = at rest
	int8_t place[kChannels][kShare];    // where who sits there sat (channel * kShare + place), -1 = nowhere, or nobody
	uint8_t before[kChannels], after[kChannels];  // the places heard, a bit each
	uint8_t came[kChannels];            // those taken now
	bool emptied[kChannels];            // left just now, nobody there any more
	bool strips = false;                // a strip or a mute has to follow
	bool whole = false;                 // two channels exchanged (exchange()): the mutes, the solo, the cuts go with their strip, as they are
};

/// (1.6) Channels `a` and `b` exchange who sits there, the machines gone too; `m`: their strips cross, whole.
inline void exchange(Seats& s, int a, int b, Moves& m) {
	m = Moves();
	for (int k = 0; k < kShare; k++) {
		std::swap(s.id[a][k], s.id[b][k]);
		std::swap(s.hand[a][k], s.hand[b][k]);
		std::swap(s.on[a][k], s.on[b][k]);
	}
	std::swap(s.last[a], s.last[b]);
	for (int ch = 0; ch < kChannels; ch++) {
		const int f = ch == a ? b : ch == b ? a : ch;
		m.from[ch] = static_cast<int8_t>(f);
		m.after[ch] = s.heard(ch);
		m.before[f] = m.after[ch];
		m.came[ch] = 0;
		m.emptied[ch] = false;
		for (int k = 0; k < kShare; k++)
			m.place[ch][k] = static_cast<int8_t>(s.id[ch][k] >= 0 ? f * kShare + k : -1);
	}
	m.strips = m.whole = true;
}

/// (corrjeu; voies) The places once `out` is in force. The strip goes with a machine that
/// had it alone; it stays where somebody (or an audio track, a bit of `busy`) stays; a
/// machine that leaves the others, or a new one, gets a strip at rest (back on the channel
/// it left empty: the strip it left there, so that Undo gives it back). The first time
/// (nobody had a place: a patch of before) every strip stays. False: nothing changed.
inline bool settle(const Want* w, int n, const int* out, uint32_t busy, Seats& s, Moves& m) {
	const Seats was = s;
	const bool first = was.none();
	bool left[kChannels] = {}, fresh[kChannels] = {}, back[kChannels] = {};
	int source[kChannels];
	m = Moves();
	for (int ch = 0; ch < kChannels; ch++) {
		m.from[ch] = static_cast<int8_t>(ch);
		m.before[ch] = was.heard(ch);
		m.came[ch] = 0;
		m.emptied[ch] = false;
		source[ch] = -1;
		for (int k = 0; k < kShare; k++) {
			m.place[ch][k] = static_cast<int8_t>(ch * kShare + k);
			s.on[ch][k] = false;
		}
	}
	for (int i = 0; i < n; i++) {  // those that stay, those that go
		int c = 0, k = 0;
		if (out[i] < 0 || !was.find(w[i].id, c, k))
			continue;
		if (c == out[i]) {
			s.on[c][k] = true;
			if (w[i].ask == c || w[i].ask == ASK_AUTO)  // (refused elsewhere: as it was)
				s.hand[c][k] = w[i].ask == c;
		}
		else {
			s.drop(c, k);
			left[c] = true;
			if (countOf(was.heard(c)) == 1)
				s.last[c] = w[i].id;
		}
	}
	for (int i = 0; i < n; i++) {  // those that come
		const int ch = out[i];
		int c = 0, k = 0, sit = -1;
		if (ch < 0 || w[i].id < 0)
			continue;
		const bool had = was.find(w[i].id, c, k);
		if (had && c == ch)
			continue;
		if (!s.heard(ch)) {  // nobody heard there: the channel is its own, a machine gone loses its place
			for (int q = 0; q < kShare; q++)
				s.drop(ch, q);
			fresh[ch] = true;
			back[ch] = s.last[ch] == w[i].id;
			s.last[ch] = -1;
			source[ch] = had ? c : -1;
		}
		for (int q = kShare - 1; q >= 0; q--)  // the first free place, else a gone machine's
			if (s.id[ch][q] < 0)
				sit = q;
		for (int q = 0; q < kShare && sit < 0; q++)
			if (!s.on[ch][q])
				sit = q;
		if (sit < 0)
			continue;  // (keep() lets no fifth one in)
		s.id[ch][sit] = w[i].id;
		s.on[ch][sit] = true;
		s.hand[ch][sit] = w[i].ask == ch;
		m.place[ch][sit] = static_cast<int8_t>(had ? c * kShare + k : -1);
		m.came[ch] = static_cast<uint8_t>(m.came[ch] | 1 << sit);
	}
	bool changed = false;
	for (int ch = 0; ch < kChannels; ch++)
		m.after[ch] = s.heard(ch);
	for (int ch = 0; ch < kChannels; ch++) {
		const bool track = busy >> ch & 1u;
		if (fresh[ch] && !track) {
			const int c = source[ch];
			const bool stays = c >= 0 && ((m.after[c] & ~m.came[c]) != 0 || (busy >> c & 1u));
			m.from[ch] = static_cast<int8_t>(c >= 0 && !stays ? c : first || back[ch] ? ch : -1);
		}
		// Nobody left on it: its strip waits as it is for the one that comes, its mute and solo go.
		m.emptied[ch] = left[ch] && !m.after[ch] && !track;
		for (int k = 0; k < kShare; k++) {
			if (s.id[ch][k] < 0)
				m.place[ch][k] = -1;
			changed = changed || s.id[ch][k] != was.id[ch][k] || s.hand[ch][k] != was.hand[ch][k] || s.on[ch][k] != was.on[ch][k];
		}
		const bool several = countOf(m.before[ch]) > 1 || countOf(m.after[ch]) > 1;
		m.strips = m.strips || m.from[ch] != ch || m.emptied[ch] || (m.came[ch] && track) || (several && (m.before[ch] != m.after[ch] || m.came[ch]));
	}
	return changed;
}

/// (voies) The mutes once the places moved: who was silent stays silent, who was heard
/// stays heard. `mute`, `solo`: a bit a channel; `cut`: a machine alone cut out of a
/// channel it shares, a bit a place (channel * kShare + place). A machine alone on its
/// channel is muted by the channel's mute, as before; on one it shares, by its cut.
/// `lone`: the channels whose mute is the cut of the machine left there alone (`live`
/// only): the others back (Undo), it is its cut again. `live` false: what a scene keeps,
/// where the cut of a machine left alone stays a cut (landing reads both).
inline void mutesFollow(const Moves& m, uint32_t busy, bool live, uint16_t& mute, uint16_t& solo, uint64_t& cut, uint16_t& lone) {
	const uint32_t mw = mute, sw = solo, lw = lone;
	const uint64_t cw = cut;
	uint32_t mo = 0, so = 0, lo = 0;
	uint64_t co = 0;
	if (m.whole) {
		for (int ch = 0; ch < kChannels; ch++) {
			const int f = m.from[ch];
			mo |= (mw >> f & 1u) << ch;
			so |= (sw >> f & 1u) << ch;
			lo |= (lw >> f & 1u) << ch;
			co |= (cw >> (f * kShare) & ((uint64_t(1) << kShare) - 1)) << (ch * kShare);
		}
		mute = static_cast<uint16_t>(mo);
		solo = static_cast<uint16_t>(so);
		lone = static_cast<uint16_t>(lo);
		cut = co;
		return;
	}
	for (int ch = 0; ch < kChannels; ch++) {
		const int f = m.from[ch], after = countOf(m.after[ch]), before = countOf(m.before[ch]);
		const int came = m.came[ch], stayed = m.before[ch] & m.after[ch] & ~came;
		bool mu = f >= 0 && !m.emptied[ch] && (mw >> f & 1u), alone = false;
		int cs = 0;
		for (int k = 0; k < kShare; k++) {
			const int p = m.place[ch][k];
			if (p >= 0 && ((cw >> p & 1u) || ((came >> k & 1) && (mw >> (p / kShare) & 1u))))
				cs |= 1 << k;
		}
		if (after == 1) {
			const bool silent = (cs & m.after[ch]) != 0;
			if ((came || live) && !(busy >> ch & 1u)) {  // (with an audio track: its cut stays, the track is heard)
				alone = !came && ((silent && !mu) || (m.before[ch] == m.after[ch] && mu && (lw >> ch & 1u)));
				mu = mu || silent;
				cs &= ~m.after[ch];
			}
		}
		else if (after > 1 && before == 1 && stayed) {
			// Its mute was the machine's: it becomes its cut, the one that comes is heard.
			if (mu && ((live && (lw >> ch & 1u)) || (came && !(busy >> ch & 1u)))) {
				mu = false;
				cs |= stayed;
			}
		}
		else if (after > 1 && before == 0 && f != ch)
			mu = false;  // they come together, each with its own silence
		mo |= mu ? 1u << ch : 0u;
		so |= f >= 0 && !m.emptied[ch] && (sw >> f & 1u) ? 1u << ch : 0u;
		lo |= alone ? 1u << ch : 0u;
		co |= static_cast<uint64_t>(cs) << (ch * kShare);
	}
	mute = static_cast<uint16_t>(mo);
	solo = static_cast<uint16_t>(so);
	lone = static_cast<uint16_t>(lo);
	cut = co;
}

/// (voies) The machine in front of a channel it shares: the one the XL, the name, the
/// colour show. All in bits a place: `on` those heard there; `plays` those the session
/// plays (neither stopped by a scene nor cut out of the channel); `byHand` those stopped,
/// a note played on them since, within the last bar; `sounds` those that sounded within
/// the last bar. `open`: the place of the machine opened (the Push's, the screen's), -1 =
/// not there. One alone plays: that one, at once with its scene (the tail of the one
/// before does not hold it). Several, or none: the one alone to sound, else the one
/// opened, else the one before.
inline int frontOf(uint8_t on, uint8_t plays, uint8_t byHand, uint8_t sounds, int open, int was) {
	auto only = [](int places) {
		for (int k = 0; k < kShare; k++)
			if (places == 1 << k)
				return k;
		return -1;
	};
	auto in = [](int places, int k) { return k >= 0 && k < kShare && (places >> k & 1); };
	int among = plays & on;
	if (in(byHand & on, open))
		among |= 1 << open;
	if (only(among) >= 0)
		return only(among);
	if (!among)
		among = on;
	if (only(sounds & among) >= 0)
		return only(sounds & among);
	if (in(among, open))
		return open;
	if (in(among, was))
		return was;
	for (int k = 0; k < kShare; k++)
		if (among >> k & 1)
			return k;
	return -1;
}
/// The one after place `was` when the channel is asked again (the XL): those that play
/// first, then the others, round.
inline int nextOf(uint8_t on, uint8_t plays, int was) {
	int row[kShare], n = 0, at = -1;
	for (int pass = 0; pass < 2; pass++)
		for (int k = 0; k < kShare; k++)
			if ((on >> k & 1) && (plays >> k & 1) == (pass ? 0 : 1)) {
				if (k == was)
					at = n;
				row[n++] = k;
			}
	return n ? row[(at + 1) % n] : -1;
}

}  // namespace chorder
