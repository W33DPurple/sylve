#pragma once
// The side-chain bus: the kick of a drum machine ducks the bass and the pads
// with no cable (the unified charter, § 5: "le kick de FORÊT est publié ;
// chaque machine qui sonne a Duck dans FX"). Pure C++17, no Rack dependency
// (tests/test_charter.cpp).
//
// A publisher (FORÊT, for its kick) writes, at every sample, an envelope 0..1
// (1 = the hit, falling as the kick decays) into a cell of the bus with its
// module id and the frame. A reader (RACINE's Duck, when nothing is in its SC
// IN jack) reads the bus in its own process(): the loudest live cell. As in
// HarmonyBus: atomics only, nothing allocated or locked; a cell whose frame is
// older than a few samples is nobody's, so a publisher removed leaves nothing.
//
//   publisher, every sample:   core::SidechainBus::get().publish(id, args.frame, env);
//   reader, every sample:      float sc = core::SidechainBus::get().read(args.frame);
#include "Quantum.hpp"
#include <atomic>
#include <cmath>
#include <cstdint>

namespace core {

struct SidechainBus {
	static constexpr int kCells = 4;
	static constexpr int64_t kStale = 4;  // samples

	/// The publisher, every sample. `env`: 0..1. False: no free cell.
	bool publish(int64_t who, int64_t frame, float env) {
		int mine = -1;
		for (int i = 0; i < kCells && mine < 0; i++)
			if (cell_[i].owner.load(std::memory_order_relaxed) == who)
				mine = i;
		for (int i = 0; i < kCells && mine < 0; i++) {
			int64_t o = cell_[i].owner.load(std::memory_order_relaxed);
			if (o == -1 || !(live(i, frame) || qt::justWritten(cell_[i].frame, frame)))
				if (cell_[i].owner.compare_exchange_strong(o, who))
					mine = i;
		}
		if (mine < 0)
			return false;
		cell_[mine].env.store(env < 0.f ? 0.f : (env > 1.f ? 1.f : env), std::memory_order_relaxed);
		cell_[mine].frame.store(frame, std::memory_order_release);
		return true;
	}
	/// The publisher stops at once (removed, its side switched off).
	void drop(int64_t who) {
		for (Cell& c : cell_) {
			int64_t o = who;
			if (c.owner.compare_exchange_strong(o, -1))
				c.frame.store(-1000, std::memory_order_relaxed);
		}
	}
	/// The reader: the loudest live envelope, 0 when nobody publishes.
	/// (2026-11-12) What Core's SC BUS page made of it when Core conducts
	/// (conduct()), times AMOUNT (setAmount()); neither: the loudest cell, as
	/// before, sample for sample.
	float read(int64_t frame) const {
		float v = conducting(frame) ? leadEnv_.load(std::memory_order_relaxed) : raw(frame);
		float a = amount(frame);
		return a >= 1.f ? v : v * a;
	}
	/// (2026-11-12) The loudest live cell, whatever Core makes of it (Core's own
	/// look at FORET's kick).
	float raw(int64_t frame) const {
		float v = 0.f;
		for (int i = 0; i < kCells; i++)
			if (live(i, frame) && cell_[i].owner.load(std::memory_order_relaxed) >= 0) {
				float e = cell_[i].env.load(std::memory_order_relaxed);
				v = e > v ? e : v;
			}
		return v;
	}
	/// Somebody publishes now (or, 2026-11-12, Core conducts: a ghost, a clock).
	bool any(int64_t frame) const {
		return anyCell(frame) || conducting(frame);
	}
	/// (2026-11-12) A publisher's cell is live (Core: is this channel the kick?).
	bool publishes(int64_t who, int64_t frame) const {
		for (int i = 0; i < kCells; i++)
			if (cell_[i].owner.load(std::memory_order_relaxed) == who && live(i, frame))
				return true;
		return false;
	}
	bool anyCell(int64_t frame) const {
		for (int i = 0; i < kCells; i++)
			if (live(i, frame) && cell_[i].owner.load(std::memory_order_relaxed) >= 0)
				return true;
		return false;
	}

	// --- (2026-11-12) the extended bus -------------------------------------------------------
	// Core (its page Volume > DUCK > SC BUS, core::ScConductor below) is the
	// one who works these out; any module can read them.
	//
	// THE HIT. Every time the key strikes (FORET's kick, a ghost of it, the
	// clock, a channel of Core), Core publishes it: its velocity and its frame,
	// and a counter that moves by one. A reader that wants its own dip, as
	// short as it likes, follows the hits rather than the envelope (whose
	// decay is the publisher's: a reader's RELEASE can never be shorter than
	// it): core::SidechainHit below gives an impulse for core::dyn::Duck.
	//
	// THE CONDUCTOR. When the SC BUS page is anywhere but at LENGTH KEY and FORET, Core
	// publishes the envelope everybody reads (the key it chose, the ghost, the
	// length on the tempo, the part of the velocity): read() returns it in
	// place of the loudest cell. Else Core does not conduct.
	//
	// AMOUNT. A gain on what every reader reads (the scene macro "pumping").
	void strike(int64_t frame, float vel) {
		hitVel_.store(vel < 0.f ? 0.f : (vel > 1.f ? 1.f : vel), std::memory_order_relaxed);
		hitFrame_.store(frame, std::memory_order_relaxed);
		hits_.fetch_add(1, std::memory_order_release);
	}
	/// The hits so far (a reader keeps the count it saw: another one = a new hit).
	uint32_t hits() const { return hits_.load(std::memory_order_acquire); }
	/// The last hit: false when there is none within `maxAge` frames of `frame`.
	bool lastHit(int64_t frame, int64_t maxAge, int64_t& age, float& vel) const {
		if (hits_.load(std::memory_order_acquire) == 0)
			return false;
		age = frame - hitFrame_.load(std::memory_order_relaxed);
		vel = hitVel_.load(std::memory_order_relaxed);
		return age >= -kStale && age <= maxAge;
	}
	/// Core, every sample while it conducts.
	void conduct(int64_t frame, float env) {
		leadEnv_.store(env < 0.f ? 0.f : (env > 1.f ? 1.f : env), std::memory_order_relaxed);
		leadFrame_.store(frame, std::memory_order_release);
	}
	bool conducting(int64_t frame) const {
		int64_t d = frame - leadFrame_.load(std::memory_order_acquire);
		return d >= -kStale && d <= kStale;
	}
	/// Core, every sample: AMOUNT 0..1. Not said for a few samples (no Core):
	/// 1, everybody reads the whole of it.
	void setAmount(int64_t frame, float a) {
		amount_.store(a < 0.f ? 0.f : (a > 1.f ? 1.f : a), std::memory_order_relaxed);
		amountFrame_.store(frame, std::memory_order_release);
	}
	float amount(int64_t frame) const {
		int64_t d = frame - amountFrame_.load(std::memory_order_acquire);
		return d >= -kStale && d <= kStale ? amount_.load(std::memory_order_relaxed) : 1.f;
	}
	/// THE REPORT. A machine with a duck of its own says how deep it is, every
	/// sample or every block (`depth` 0..1; 0 = none); Core shows "+M" over a
	/// channel ducked twice (its own DUCK and the machine's). RACINE and SPORE
	/// say it since 2026-11-17, every machine with a duck since the lot22: DuckReport.
	void reportDuck(int64_t who, int64_t frame, float depth) {
		int mine = -1;
		for (int i = 0; i < kReports && mine < 0; i++)
			if (report_[i].owner.load(std::memory_order_relaxed) == who)
				mine = i;
		for (int i = 0; i < kReports && mine < 0; i++) {
			int64_t o = report_[i].owner.load(std::memory_order_relaxed);
			int64_t f = report_[i].frame.load(std::memory_order_relaxed);
			if (o == -1 || ((frame - f > kReportStale || frame - f < -kReportStale) && !qt::justWritten(report_[i].frame, frame)))
				if (report_[i].owner.compare_exchange_strong(o, who))
					mine = i;
		}
		if (mine < 0)
			return;
		report_[mine].depth.store(depth, std::memory_order_relaxed);
		report_[mine].frame.store(frame, std::memory_order_release);
	}
	/// How deep machine `who` ducks itself, -1 when it says nothing (lately).
	float duckOf(int64_t who, int64_t frame) const {
		for (int i = 0; i < kReports; i++)
			if (report_[i].owner.load(std::memory_order_relaxed) == who) {
				int64_t f = report_[i].frame.load(std::memory_order_acquire);
				if (frame - f <= kReportStale && frame - f >= -kReportStale)
					return report_[i].depth.load(std::memory_order_relaxed);
			}
		return -1.f;
	}
	static constexpr int kReports = 16;
	static constexpr int64_t kReportStale = 48000;  // a second at 48 kHz: a machine may report once a block
	/// The one of the plugin (the modules of one Rack share it).
	static SidechainBus& get() {
		static SidechainBus bus;
		return bus;
	}

private:
	bool live(int i, int64_t frame) const {
		int64_t d = frame - cell_[i].frame.load(std::memory_order_acquire);
		return d >= -kStale && d <= kStale;
	}
	struct Cell {
		std::atomic<int64_t> owner{-1};
		qt::Stamp frame{-1000};
		qt::Timed<float> env{0.f};
	};
	Cell cell_[kCells];
	// (2026-11-12) the extended bus
	qt::Timed<uint32_t> hits_{0};
	qt::Stamp hitFrame_{-1000000};
	qt::Timed<float> hitVel_{0.f};
	qt::Timed<float> leadEnv_{0.f};
	qt::Stamp leadFrame_{-1000000};
	qt::Timed<float> amount_{1.f};
	qt::Stamp amountFrame_{-1000000};
	struct Report {
		std::atomic<int64_t> owner{-1};
		qt::Stamp frame{-1000000};
		qt::Timed<float> depth{0.f};
	};
	Report report_[kReports];
};

/// (2026-11-12) A reader's own dip from the hits of the bus: an impulse of the
/// hit's velocity on the sample a new hit is seen, 0 otherwise. Fed to a
/// core::dyn::Duck, the dip has the reader's ATTACK, HOLD, RELEASE (shorter
/// than the bus's envelope if it likes), as FORET's own tracks have.
//
//   member:            core::SidechainHit hit;
//   every sample:      float key = hit.poll(core::SidechainBus::get(), args.frame);
//                      float g = duck.process(set, key);
struct SidechainHit {
	uint32_t seen = 0;
	bool primed = false;
	float poll(const SidechainBus& bus, int64_t frame) {
		uint32_t n = bus.hits();
		if (!primed) {  // the hits before this reader was there are not its own
			primed = true;
			seen = n;
			return 0.f;
		}
		if (n == seen)
			return 0.f;
		seen = n;
		int64_t age;
		float vel;
		if (!bus.lastHit(frame, 64, age, vel))
			return 0.f;  // an old hit (the reader was asleep): no dip out of time
		return vel > 0.f ? vel : 0.f;
	}
};

/// (lot22) A machine's report of its own duck, every sample: what the dip takes
/// now (0..1), held a second so that Core's "+M" does not blink with the kick.
struct DuckReport {
	float held = 0.f;
	void operator()(int64_t who, int64_t frame, float taken) {
		held = taken > held ? taken : held - held / 48000.f;
		if (held < 0.01f)
			held = 0.f;
		if ((frame & 63) == 0)
			SidechainBus::get().reportDuck(who, frame, held);
	}
};

/// The kick's PATTERN (2026-10-26), next to its envelope: which sixteenths of
/// the bar(s) the drum machine's kick plays, so that a bass line generator can
/// avoid them or land on them (RACINE's GEN, KICK = AVOID / WITH / AUTO) with
/// no cable. One publisher (FORET: its kick track, steps where it hits, mutes
/// and probability aside), any reader. Atomics only; `when` = the frame of the
/// last publish: a reader treats a pattern older than it likes (a few seconds)
/// as none, so a FORET removed leaves nothing.
//
//   publisher (on a change of its kick track, and at least once a bar):
//       core::KickPattern::get().publish(id, frame, bits, length);
//   reader (UI thread or audio thread, when it generates):
//       uint64_t bits; int len; if (core::KickPattern::get().read(frame, 4 * 48000, bits, len)) ...
struct KickPattern {
	/// bits: bit i = the kick hits on sixteenth i (0..63); length: 1..64 sixteenths.
	void publish(int64_t who, int64_t frame, uint64_t bits, int length) {
		bits_.store(bits, std::memory_order_relaxed);
		length_.store(length < 1 ? 1 : (length > 64 ? 64 : length), std::memory_order_relaxed);
		owner_.store(who, std::memory_order_relaxed);
		when_.store(frame, std::memory_order_release);
	}
	void drop(int64_t who) {
		int64_t o = who;
		if (owner_.compare_exchange_strong(o, -1))
			when_.store(-1, std::memory_order_release);
	}
	/// False: nobody published within `maxAge` frames of `frame`.
	bool read(int64_t frame, int64_t maxAge, uint64_t& bits, int& length) const {
		int64_t w = when_.load(std::memory_order_acquire);
		if (w < 0 || owner_.load(std::memory_order_relaxed) < 0 || frame - w > maxAge || frame - w < -maxAge)
			return false;
		bits = bits_.load(std::memory_order_relaxed);
		length = length_.load(std::memory_order_relaxed);
		return true;
	}
	/// The kick hits on sixteenth `step` (counted from the start of its pattern).
	static bool hits(uint64_t bits, int length, int step) {
		if (length < 1)
			return false;
		int s = step % length;
		return ((bits >> (s < 0 ? s + length : s)) & 1u) != 0;
	}
	static KickPattern& get() {
		static KickPattern k;
		return k;
	}
	// (lot 0812F, scenes) THE KICK OF A SCENE THAT DOES NOT PLAY. A GEN of the
	// rack into a scene held on Session (written, not launched): Push Core
	// asks the publisher for the kick of its pattern of that scene
	// (askScene, a new serial each time); FORET publishes it on its own
	// thread at its next look (every 64 samples) and again when that pattern
	// changes (its own GEN there); RACINE and SPORE, asked after it, read it
	// (readScene) instead of the kick that plays. Nothing asked, or not
	// published yet for the last ask: false (they read the kick that plays).
	/// The module that publishes (-1 none).
	int64_t owner() const { return owner_.load(std::memory_order_relaxed); }
	/// Push Core: the publisher's pattern `pattern` (-1 = nothing: what plays).
	void askScene(int64_t who, int pattern) {
		sceneWho_.store(who, std::memory_order_relaxed);
		sceneAsk_.store(pattern, std::memory_order_relaxed);
		sceneSerial_.fetch_add(1, std::memory_order_release);
	}
	/// The publisher `who`: the pattern asked of it (-1 none) and its serial.
	int sceneAsked(int64_t who, uint32_t& serial) const {
		serial = sceneSerial_.load(std::memory_order_acquire);
		return sceneWho_.load(std::memory_order_relaxed) == who ? sceneAsk_.load(std::memory_order_relaxed) : -1;
	}
	void publishScene(uint32_t serial, uint64_t bits, int length) {
		sceneBits_.store(bits, std::memory_order_relaxed);
		sceneLength_.store(length < 1 ? 1 : (length > 64 ? 64 : length), std::memory_order_relaxed);
		sceneDone_.store(serial, std::memory_order_release);
	}
	bool readScene(uint64_t& bits, int& length) const {
		const uint32_t asked = sceneSerial_.load(std::memory_order_acquire);
		if (sceneAsk_.load(std::memory_order_relaxed) < 0 || sceneDone_.load(std::memory_order_acquire) != asked)
			return false;
		bits = sceneBits_.load(std::memory_order_relaxed);
		length = sceneLength_.load(std::memory_order_relaxed);
		return true;
	}

private:
	qt::Timed<uint64_t> bits_{0};
	qt::Timed<int> length_{16};
	std::atomic<int64_t> owner_{-1};
	qt::Stamp when_{-1};
	std::atomic<int64_t> sceneWho_{-1};  // (lot 0812F, scenes)
	std::atomic<int> sceneAsk_{-1};
	std::atomic<uint32_t> sceneSerial_{0}, sceneDone_{0xFFFFFFFFu};
	std::atomic<uint64_t> sceneBits_{0};
	std::atomic<int> sceneLength_{16};
};

// --- (2026-11-12) Core's SC BUS page: what the bus carries ---------------------------------
/// The settings of the page (plain floats: Undo copies them, the patch saves
/// them as numbers). Every default = the bus as before: FORET's kick, no
/// ghost, all of its velocity, the returns not ducked, all of it; (lot22) but LENGTH:
/// OWN in a new Core, KEY (the bus as it was, "FORET" then) in a patch of before.
// 1..8 = Core's channel n, (lot22) 10..17 = its channels 9..16 (keyChannel, keyOf)
enum ScKey : uint8_t { SCKEY_FORET = 0, SCKEY_CLOCK = 9, kScKeys = 18 };
enum ScLength : uint8_t { SCLEN_SOURCE, SCLEN_32, SCLEN_16, SCLEN_8, SCLEN_4, SCLEN_OWN, kScLengths };
constexpr const char* kScLengthNames[kScLengths] = {"KEY", "1/32", "1/16", "1/8", "1/4", "OWN"};
constexpr float kScLengthBeats[kScLengths] = {0.f, 0.125f, 0.25f, 0.5f, 1.f, 0.f};
struct ScBusSet {
	float key = 0.f;     // ScKey: FORET, CH 1-8, CLOCK, CH 9-16
	float ghost = 0.f;   // 0 OFF, 1 ON
	float length = SCLEN_OWN;  // ScLength
	float vel = 1.f;     // 0..1: the part of the hit's velocity in the height of the dip
	float retA = 0.f;    // 0..1: Return A (the shared reverb) dips under the bus
	float retB = 0.f;    // 0..1: Return B (the shared echo)
	float amount = 1.f;  // 0..1: on what every reader reads
	int keyIndex() const {
		int k = static_cast<int>(key + 0.5f);
		return k < 0 ? 0 : (k >= kScKeys ? kScKeys - 1 : k);
	}
	/// The channel of Core that is the key, 0..15, -1 = FORET or the clock.
	int keyChannel() const {
		const int k = keyIndex();
		return k == SCKEY_FORET || k == SCKEY_CLOCK ? -1 : (k < SCKEY_CLOCK ? k - 1 : k - 2);
	}
	static float keyOf(int channel) { return static_cast<float>(channel < 8 ? channel + 1 : channel + 2); }
	int lengthIndex() const {
		int k = static_cast<int>(length + 0.5f);
		return k < 0 ? 0 : (k >= kScLengths ? kScLengths - 1 : k);
	}
	/// Core has nothing to change in the envelope: it does not conduct.
	bool plain() const { return keyIndex() == SCKEY_FORET && ghost < 0.5f && lengthIndex() == SCLEN_SOURCE && vel >= 1.f; }
};

/// Core's work for the bus, one sample at a time (Rack-free:
/// tests/test_final_socle_son.cpp). Core hands it what it sees; it gives the
/// hits to publish and, away from the defaults, the envelope to conduct.
///
///   FORET    the hits are read in FORET's own envelope (a rise of more than
///            0.4 % in a sample is a hit coming; its top is the velocity), and
///            its decay is measured (the ghost decays as the kick does).
///   CH n     a hit when the level of Core's channel n (before its strip)
///            crosses half of its loudest of late going up, (lot22) 0.1 V at
///            least (it was 1 V whatever the machine: a soft kick never keyed
///            anything), and rearms at a quarter; the envelope of LENGTH KEY is
///            that level itself.
///   CLOCK    a hit on every beat while the clock runs.
///   GHOST    the clock running and the key not CLOCK: on every step where
///            FORET's kick is written (core::KickPattern; none: on every
///            beat), a hit 3 ms later unless a real one came within 3 ms of
///            the step (more on a swung off-beat): the pump goes on when the
///            kick is muted, soloed away, or not there. (A step the kick's
///            probability skips is pumped too.)
///   LENGTH   KEY: the source's own envelope (a ghost or a clock hit decays
///            as FORET's last kick did, 152 ms before any): no dip can be
///            shorter than it, whatever the RELEASE of the machine. 1/32 .. 1/4:
///            from each hit a dip of exactly that long on the tempo (up in
///            0.5 ms, back along half a cosine). (lot22) OWN: the hit alone,
///            3 ms at its height: each machine, each channel lets go at its own
///            RELEASE, the short ones too.
///   VEL      the height of a dip: (1 - VEL) + VEL x the hit's velocity.
struct ScConductor {
	struct In {
		float raw = 0.f;            // FORET's envelope (SidechainBus::raw)
		bool rawLive = false;       // a FORET publishes
		const float* chKey = nullptr;  // the levels of Core's sixteen channels, 0..1 (5 V = 1)
		bool running = false;
		double beats = 0.0;         // the clock, in beats from its start
		float bpm = 120.f;
		float swing = 0.f;          // 0..1
		bool pattern = false;       // FORET's kick pattern known
		uint64_t bits = 0;
		int length = 16;
	};
	struct Out {
		bool conduct = false;  // publish `env` (SidechainBus::conduct)
		float env = 0.f;
		bool hit = false;      // publish a hit (SidechainBus::strike)
		float hitVel = 0.f;
	};
	enum State : uint8_t { ST_NOBODY, ST_FORET, ST_GHOST, ST_CHANNEL, ST_CLOCK };

	float sr = 48000.f;
	int64_t n = 0;
	// FORET's hits, read in its envelope
	float prevRaw = 0.f, risePeak = 0.f, riseStep = 0.f;
	bool rising = false;
	float decay = 0.f;         // FORET's per-sample decay, measured (0: not yet)
	float lastVel = 1.f;       // the velocity of the last real hit
	int64_t lastReal = -(int64_t(1) << 40), lastHit = -(int64_t(1) << 40), lastGhost = -(int64_t(1) << 40);
	float hitHeight = 0.f;     // the height of the last hit's dip
	// a channel as the key
	bool chArmed = true;
	float chPeak = 0.f;        // its loudest of late (falls in 2 s)
	// the clock, the ghost
	int64_t lastStep = -1, lastBeat = -1;
	int64_t pendingAt = -1, pendingFrom = 0;
	float synth = 0.f;         // the envelope of a ghost / clock hit (LENGTH FORET)
	uint8_t state = ST_NOBODY;

	void setSampleRate(float rate) { sr = rate > 1000.f ? rate : 48000.f; }
	// (corr console, A14) The constant kept: exp() per sample was 8.7 % of Core.
	mutable float decSr_ = -1.f, dec_ = 0.f;
	float defaultDecay() const {
		if (sr != decSr_) {
			decSr_ = sr;
			dec_ = std::exp(-1.f / (0.152f * sr));
		}
		return dec_;
	}
	static float height(const ScBusSet& s, float vel) {
		float v = s.vel < 0.f ? 0.f : (s.vel > 1.f ? 1.f : s.vel);
		return (1.f - v) + v * vel;
	}

	Out step(const ScBusSet& s, const In& in) {
		Out o;
		n++;
		int key = s.keyIndex();
		const int chan = s.keyChannel();
		// 1. The real hits of the key.
		bool real = false;
		float realVel = 1.f;
		if (key == SCKEY_FORET) {
			float r = in.raw;
			if (r > prevRaw + 0.004f) {
				if (!rising)
					risePeak = 0.f;
				rising = true;
				risePeak = r > risePeak ? r : risePeak;
				riseStep = r - prevRaw;
			}
			else if (rising) {
				rising = false;
				real = true;
				realVel = risePeak > prevRaw ? risePeak : prevRaw;
				// (lot22) Where the rise is going (its steps shrink by the same part each
				// time): it was read a tenth too low, and a dip keyed by the hits stopped
				// at -16 dB of 24.
				const float q = riseStep > 0.f ? (r - prevRaw) / riseStep : 0.f;
				if (q > 0.5f && q < 0.998f)
					realVel = r + (r - prevRaw) * q / (1.f - q);
				realVel = realVel > 1.f ? 1.f : realVel;
			}
			else if (r < prevRaw && prevRaw > 0.05f && r > 0.f) {
				float q = r / prevRaw;
				decay = decay <= 0.f ? q : decay + 0.02f * (q - decay);
			}
			prevRaw = r;
		}
		else if (chan >= 0) {
			float k = in.chKey ? in.chKey[chan] : 0.f;
			float at = 0.5f * chPeak;
			at = at > 0.02f ? at : 0.02f;
			if (chArmed && k > at && n - lastReal > static_cast<int64_t>(0.05f * sr)) {
				real = true;
				realVel = 1.f;
				chArmed = false;
			}
			else if (k < 0.5f * at)
				chArmed = true;
			chPeak = k > chPeak ? k : chPeak - chPeak / (2.f * sr);
			prevRaw = 0.f;
			rising = false;
		}
		// 2. The clock: its beats (CLOCK), its steps (GHOST).
		bool clockHit = false, ghostHit = false;
		if (in.running) {
			int64_t beat = static_cast<int64_t>(std::floor(in.beats));
			int64_t stepNow = static_cast<int64_t>(std::floor(in.beats * 4.0));
			if (key == SCKEY_CLOCK && beat != lastBeat && lastBeat >= 0)
				clockHit = true;
			if (key == SCKEY_CLOCK && lastBeat < 0 && in.beats - std::floor(in.beats) < 1e-3)
				clockHit = true;  // the clock starts on a beat
			if (s.ghost >= 0.5f && key != SCKEY_CLOCK && stepNow != lastStep) {
				bool on = in.pattern ? KickPattern::hits(in.bits, in.length, static_cast<int>(stepNow % 64))
				                     : stepNow % 4 == 0;
				if (on) {
					float bpm = in.bpm > 1.f ? in.bpm : 120.f;
					float sixteenth = 15.f / bpm * sr;
					float guard = 0.003f * sr + ((stepNow & 1) ? (in.swing > 0.f ? in.swing : 0.f) * sixteenth : 0.f);
					pendingAt = n + static_cast<int64_t>(guard);
					pendingFrom = n - static_cast<int64_t>(0.003f * sr);
				}
			}
			lastBeat = beat;
			lastStep = stepNow;
		}
		else {
			lastBeat = lastStep = -1;
			pendingAt = -1;
		}
		if (real)
			lastReal = n;
		if (pendingAt >= 0 && n >= pendingAt) {
			ghostHit = lastReal < pendingFrom;
			pendingAt = -1;
		}
		// 3. The hit of this sample.
		if (real || clockHit || ghostHit) {
			o.hit = true;
			o.hitVel = real ? realVel : (key == SCKEY_CLOCK ? 1.f : lastVel);
			if (real && key == SCKEY_FORET)
				lastVel = realVel;
			hitHeight = height(s, o.hitVel);
			lastHit = n;
			if (ghostHit)
				lastGhost = n;
			if (!real)
				synth = hitHeight;
		}
		float dec = decay > 0.f ? decay : defaultDecay();
		if (!o.hit)
			synth *= dec;
		if (synth < 1e-5f)
			synth = 0.f;
		// 4. The envelope.
		int len = s.lengthIndex();
		float env = 0.f;
		if (len == SCLEN_OWN) {
			if (n - lastHit < static_cast<int64_t>(0.003f * sr))
				env = hitHeight;
			else if (rising)  // FORET's kick on its way up: no need to wait for its top
				env = s.vel >= 1.f ? in.raw : height(s, in.raw);
		}
		else if (len == SCLEN_SOURCE) {
			if (key == SCKEY_FORET) {
				float f = s.vel >= 1.f ? 1.f : (lastVel > 0.01f ? height(s, lastVel) / lastVel : 1.f);
				env = in.raw * f;
			}
			else if (chan >= 0)
				env = in.chKey ? in.chKey[chan] : 0.f;
			env = synth > env ? synth : env;
		}
		else {
			float bpm = in.bpm > 1.f ? in.bpm : 120.f;
			float L = kScLengthBeats[len] * 60.f / bpm * sr;
			float t = static_cast<float>(n - lastHit);
			if (t >= 0.f && t < L) {
				float rise = 0.0005f * sr;
				float up = t < rise ? (t + 1.f) / (rise + 1.f) : 1.f;
				env = hitHeight * up * 0.5f * (1.f + std::cos(3.14159265f * t / L));
			}
		}
		o.env = env < 0.f ? 0.f : (env > 1.f ? 1.f : env);
		// Not the bus as it was (plain()), and with something to say: no FORET, no ghost,
		// no other key = nobody on the bus, as before (ORAGE's PUMP keeps its clock).
		o.conduct = !s.plain() && (in.rawLive || key != SCKEY_FORET || s.ghost >= 0.5f);
		// 5. Who answers (the display).
		int64_t barish = static_cast<int64_t>(2.f * sr);
		if (key == SCKEY_CLOCK)
			state = in.running ? ST_CLOCK : ST_NOBODY;
		else if (n - lastGhost < barish && lastGhost > lastReal)
			state = ST_GHOST;
		else if (chan >= 0)
			state = ST_CHANNEL;
		else
			state = in.rawLive ? ST_FORET : ST_NOBODY;
		return o;
	}
};

}  // namespace core
