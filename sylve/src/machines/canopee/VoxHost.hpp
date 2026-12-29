#pragma once
// (v3 POLLEN / SOURCE, 2026-11-23) What the four engines of POLLEN and SOURCE
// (GRAINS, VOCODER, SPEAK, HARMO) share on top of an engine of the house
// (OwnPoly.hpp's OwnHost). Pure C++17, no Rack header, nothing allocated after
// construction.
//
//   vox::Feed        the sound of another machine of the rack, without a cable:
//                    the voice bus (core/VoiceBus.hpp, the cells the vocoder
//                    insert reads: FORET ... SPORE, and VOX IN, ORAGE's
//                    microphone jack), by a "From" position (kFromSteps)
//   vox::Gesture     the eight held gestures of the top row of pads (POLLEN's
//                    and SOURCE's layout KEYS+GEST): a bit each, what each engine
//                    does with them is its own
//   canopee::GestHost<E>  OwnHost plus the clock (Host::tick: STUTTER, the words
//                    on the tempo), the gestures and the param the touch strip
//                    moves in POLLEN / SOURCE (POSITION, VOWEL)
#include "OwnPoly.hpp"
#include "../../core/VoiceBus.hpp"

#include <cmath>
#include <cstdint>

namespace vox {

/// Where a sound comes from: 0 = the engine's own (SEED, SPEAK...: kFromOwn),
/// 1..9 = the nine machines of the voice bus (FORET ... SPORE), 10 = VOX IN.
constexpr int kFromOwn = 0, kFromMachines = 9, kFromVox = 10, kFromCount = 11;
/// The machines' names, as the From switches show them after the engine's own word.
constexpr const char* kFromMachineSteps = "FORET|RACINE|CANOPEE|CHANT|ROSEE|BRUME|ORAGE|RECOLTE|SPORE|VOX IN";
/// The cell of the voice bus of From position `from` (1..10), -1 = the engine's own.
inline int cellOf(int from) {
	if (from >= 1 && from <= kFromMachines)
		return core::VB_FORET + (from - 1);
	if (from == kFromVox)
		return core::VB_VOX;
	return -1;
}

/// A reader of the voice bus: one cell at a time (the one From names). A cell
/// that nobody writes reads silence (`live` false: the display says "--").
struct Feed {
	int cell = -1;
	int64_t seen = -1;
	int same = 0;
	bool live = false;
	/// The sample of `from` now (volts), mono and stereo.
	bool read(int from, float& l, float& r) {
		int c = cellOf(from);
		if (c != cell) {
			cell = c;
			seen = -1;
			same = 0;
		}
		l = r = 0.f;
		if (c < 0) {
			live = false;
			return false;
		}
		live = core::VoiceBus::get().read(c, l, r, seen, same);
		return live;
	}
};

/// The held gestures of the top row (columns 1-8). POLLEN and SOURCE name them
/// their own way (kPollenGestures, kSourceGestures); an engine reads the bits.
enum Gesture : uint8_t {
	G1 = 1, G2 = 2, G3 = 4, G4 = 8, G5 = 16, G6 = 32, G7 = 64, G8 = 128,
};
// POLLEN: the nuage figé, the swarm, the dust, the stretch, backwards, an octave
// up, scattered, stuttered on the 1/16.
constexpr const char* kPollenGestures[8] = {"FREEZE", "SWARM", "DUST", "STRETCH", "REVERSE", "SHIMMER", "SCATTER", "STUTTER"};
// SOURCE: the vowels on a pad, the robot, an octave up, the whisper, the voice
// held, stuttered, the next word now.
constexpr const char* kSourceGestures[8] = {"AAH", "OOH", "ROBOT", "OCT+", "WHISPER", "FREEZE", "STUTTER", "TALK"};
enum PollenG : uint8_t { PG_FREEZE = 1, PG_SWARM = 2, PG_DUST = 4, PG_STRETCH = 8, PG_REVERSE = 16, PG_SHIMMER = 32, PG_SCATTER = 64, PG_STUTTER = 128 };
enum SourceG : uint8_t { SG_AAH = 1, SG_OOH = 2, SG_ROBOT = 4, SG_OCT = 8, SG_WHISPER = 16, SG_FREEZE = 32, SG_STUTTER = 64, SG_TALK = 128 };

/// The clock of Core as an engine sees it (Host::tick): the tick, and the
/// samples between two (the tempo), for what goes on the 1/16.
struct Clock {
	int64_t tick = -1;
	int samplesSince = 0, samplesPerTick = 1000;  // 1000 samples a tick = 120 bpm at 48 kHz
	bool fresh = false;  // a tick came since the last sample
	void onTick(int64_t t) {
		if (tick >= 0 && t == tick + 1 && samplesSince > 8 && samplesSince < 48000)
			samplesPerTick = samplesSince;
		tick = t;
		samplesSince = 0;
		fresh = true;
	}
	void sample() {
		samplesSince++;
	}
	/// True once after each tick (then `tick` says which).
	bool take() {
		bool f = fresh && tick >= 0;
		fresh = false;
		return f;
	}
	float sixteenthSamples() const { return 6.f * static_cast<float>(samplesPerTick); }
};

}  // namespace vox

namespace canopee {

/// OwnHost plus the clock, the gestures and the strip of POLLEN / SOURCE. `E`
/// gives besides OwnHost's: tick(t), gestures(mask), kStripParam (-1 = none).
template <class E>
struct GestHost : OwnHost<E> {
	explicit GestHost(int id) : OwnHost<E>(id) {}
	void tick(int64_t t, const Context& c) override {
		(void) c;
		this->e.tick(t);
	}
	void transportReset() override { this->e.transportReset(); }
	/// (corr3) No clock (Play pressed again, a MIDI stop): the free mode, as after Stop.
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		if (!c.running)
			this->e.clock.tick = -1;
		OwnHost<E>::process(c, p, l, r);
	}
	void gestures(uint8_t held) override { this->e.gestures(held); }
	int stripParam() const override { return E::kStripParam; }
	void genStyle(int st) override { this->e.genStyle = st; }

	// --- (lot 21) the engines that say words: their phrases, the lists that grew, their own words ------
	template <class X>
	static constexpr bool talks(decltype(X::kPhraseParam)*) { return true; }
	template <class X>
	static constexpr bool talks(...) { return false; }
	static constexpr bool kTalks = talks<E>(nullptr);
	int stepsBefore(int id) const override {
		if constexpr (kTalks)
			return E::stepsBefore(id);
		else
			return OwnHost<E>::stepsBefore(id);
	}
	bool paramText(int id, char* out, size_t size) const override {
		if constexpr (kTalks)
			return this->e.valueText(id, out, size);
		else
			return OwnHost<E>::paramText(id, out, size);
	}
	void lyrics(const voix::Mine* m) override {
		if constexpr (kTalks)
			this->e.read.mine = m;
		else
			(void) m;
	}
	int phraseParam() const override {
		if constexpr (kTalks)
			return E::kPhraseParam;
		else
			return -1;
	}
	void genLaw(int law) override {
		if constexpr (kTalks)
			this->e.drawLaw = law;
		else
			OwnHost<E>::genLaw(law);
	}
	int paramsBefore16() const override {
		if constexpr (kTalks)
			return E::kBefore16;
		else
			return OwnHost<E>::paramsBefore16();
	}
	/// A sound drawn or loaded is another voice: the words he wrote stay in its mouth.
	bool drawOwn(uint32_t seed, int role) override {
		const float said = his();
		const bool ok = OwnHost<E>::drawOwn(seed, role);
		giveBack(said);
		return ok;
	}
	void loadPreset(int i) override {
		const float said = his();
		OwnHost<E>::loadPreset(i);
		giveBack(said);
	}

private:
	float his() const {
		if constexpr (kTalks)
			return this->get(E::kPhraseParam) >= static_cast<float>(E::stepsBefore(E::kPhraseParam)) - 0.5f ? this->get(E::kPhraseParam) : -1.f;
		else
			return -1.f;
	}
	void giveBack(float said) {
		if constexpr (kTalks)
			if (said >= 0.f)
				this->set(E::kPhraseParam, said);
		(void) said;
	}
};

}  // namespace canopee
