#pragma once
// (v3 SOURCE, 2026-11-23) SOURCE's three voices of the house (and CANOPEE's
// 31st to 33rd engines), with CHOIR (Choir.hpp) its fourth. Pure C++17, no
// Rack header, nothing allocated after construction.
//
//   SPEAK    the talking voice (Voix.hpp) played on the keys, four voices: each
//            key says a word of the PHRASE (WORD: the next word a note; LOOP:
//            the phrase goes on while the key is held, a word on Core's 1/8;
//            ONE: always the word WORD) at its pitch (OCTAVE down by default,
//            the falling INFLECT of the Speak & Spell, or the monotone of
//            ROBOT), SPEED, FORMANT (a giant .. a child), BUZZ, WHISPER, and
//            the lo-fi of the toy: the sample rate held down to 4 kHz (LO-FI)
//            and few bits (BITS).
//   VOCODER  the Roland VP-330 Vocoder Plus [1979: a 10-band vocoder, its
//            "human voice" formant choir and its ensemble]: a channel vocoder
//            (the bank of the VOCODER insert, housefx::Vocoder, here with a
//            HOLD that freezes its spectrum) whose MODULATOR is the talking
//            voice saying the PHRASE (a word a note), VOWELS (a voice on
//            VOWEL: the strip, the gestures AAH / OOH), a machine of the rack
//            or VOX IN; whose CARRIER is the VP-330's own (two saws and a sub
//            a key, eight keys), another machine without a cable (CANOPEE's
//            chords, SPORE's lead, RACINE's bass...) or noise (a whisper).
//            HUMAN = the VP-330's formant choir on the carrier, ENSEMBLE its
//            chorus.
//   HARMO    a harmonizer: what comes FROM (the talking voice looping its
//            phrase, a machine of the rack, VOX IN) shifted to every key held
//            (SHIFT: C4 = as it is, each key its interval; TUNE: the pitch of
//            what comes is found (AMDF) and taken to each key: the voice
//            played by the keys, the robot harmonies of the records), two
//            taps of a line a voice (the H910's way), DRY the sound itself.
// THE GESTURES (SOURCE's top row): AAH, OOH (the vowel held: SPEAK and the
// VOCODER's voices say it), ROBOT (monotone, harder), OCT+, WHISPER (no
// voicing: breath; the vocoder's carrier noise), FREEZE (the word, the
// spectrum, the harmonizer's input held), STUTTER (on Core's 1/16), TALK (the
// next word now, without a key).
#include "VoxHost.hpp"
#include "Voix.hpp"
#include "Lyrics.hpp"  // (lot 21) the phrases written by hand
#include "../moteurs/Lpc.hpp"  // (lot 2512, circuits) the chips of SPEAK
#include "../moteurs/Sam.hpp"
#include "../LevelMatch.hpp"  // (lot 26) the K weighting of a word
#include "../insert/house/Voice.hpp"  // housefx::VocBp, the bank of the VOCODER insert

#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace srcvox {

using ownpoly::clamp01;
using ownpoly::clampf;

inline float noteHz(float semisFromC4) { return 261.6256f * ownpoly::fastExp2(semisFromC4 / 12.f); }

/// What the toy does to a voice: the rate held down (4 .. 48 kHz) and few bits.
struct LoFi {
	float hold = 0.f, holdR = 0.f, ph = 0.f;
	void step(float& l, float& r, float rateHz, float bits, float sr) {
		if (rateHz < sr * 0.98f) {
			ph += rateHz / sr;
			if (ph >= 1.f) {
				ph -= 1.f;
				hold = l;
				holdR = r;
			}
			l = hold;
			r = holdR;
		}
		if (bits < 15.5f) {
			float q = std::exp2(bits - 1.f) / 10.f;  // over +-10 V
			l = std::round(l * q) / q;
			r = std::round(r * q) / q;
		}
	}
};

/// (lot 21) The words of each GEN style (canopee::GenStyle's order, PSYCHILL .. BREAKS), four
/// phrases each; and how calm the style is, 0 (HARDCORE) .. 1 (AMBIENT).
constexpr int kStyles = 31;
// clang-format off
constexpr int8_t kPhrase4[kStyles][4] = {
	{4, 11, 8, 9},   {13, 12, 8, 4},  {9, 1, 14, 5},   {11, 8, 9, 4},   {5, 4, 14, 9},   {4, 13, 3, 8},   {9, 8, 11, 1},   {14, 5, 4, 6},    // PSYCHILL .. PROG
	{12, 2, 5, 10},  {2, 3, 10, 6},   {2, 10, 12, 5},  {6, 13, 10, 0},  {5, 10, 1, 14},  {4, 5, 3, 14},   {13, 6, 4, 8},   {6, 0, 7, 4},     // TRIBE .. HI-TECH
	{2, 12, 6, 13},  {3, 10, 1, 2},   {6, 0, 10, 1},   {4, 7, 11, 15},  {14, 5, 9, 1},   {10, 14, 15, 1}, {14, 5, 9, 11},                    // MENTAL .. DISCO
	{11, 9, 1, 8},   {1, 11, 15, 14}, {15, 9, 11, 7},  {11, 8, 9, 11},  {8, 12, 9, 11},  {12, 8, 14, 1},  {9, 13, 4, 5},   {1, 10, 14, 5},   // JAZZ .. BREAKS
};
constexpr float kCalm[kStyles] = {1.f, 0.4f, 0.7f, 1.f, 0.4f, 0.3f, 0.9f, 0.4f, 0.1f, 0.1f, 0.f, 0.1f, 0.f, 0.2f, 0.2f, 0.f,
                                  0.1f, 0.f, 0.2f, 0.5f, 0.4f, 0.3f, 0.5f, 0.9f, 0.6f, 0.9f, 1.f, 0.8f, 0.5f, 0.6f, 0.2f};
// clang-format on
/// What PHRASE reads: its name in the list; one written by hand its number and how it starts ("2 HELLO").
inline bool phraseText(const voix::Reading& read, int p, char* out, size_t size) {
	if (p < voix::kPhraseCount)
		return false;
	char w[12];
	read.name(p, 0, w, sizeof(w));
	std::snprintf(out, size, "%d %s", p - voix::kPhraseCount + 1, w);
	return true;
}

/// The onset of a chord: the notes that start within 10 ms say the same word.
struct WordCounter {
	int at = -1;
	int sinceNote = 1 << 20;
	int next(int words, bool sameOnset) {
		if (!sameOnset || at < 0)
			at = (at + 1) % (words > 0 ? words : 1);
		return at;
	}
};

// =====================================================================================
// SPEAK
// =====================================================================================
namespace speak {

enum Param {
	P_PHRASE, P_MODE, P_WORD, P_SPEED, P_INFLECT, P_OCTAVE, P_FORMANT, P_BUZZ,
	P_WHISPER, P_LOFI, P_BITS, P_GLIDE, P_TONE, P_ATTACK, P_RELEASE, P_TUNE, P_LEVEL,
	P_CHIP, P_BEND,  // (lot 2512, circuits) after them
	P_VARY, P_VIBRATO,  // (lot 21) and after those
	P_COUNT
};
constexpr int kVoices = 4;
/// (lot 21) SING: a syllable a note, its vowel held as long as the key, its end said when the key goes.
enum Mode { M_WORD, M_LOOP, M_ONE, M_SING };
/// (lot 2512, circuits) CHIP: who says the words. FORMANT, the talker of before (to
/// the bit); SPELL, the same words by linear prediction; MOUTH, by three waves and
/// four bits. BEND upsets the last two.
enum Chip { C_FORMANT, C_SPELL, C_MOUTH, C_COUNT };
constexpr const char* kChipSteps = "FORMANT|SPELL|MOUTH";
struct Teller : voix::Talker {
	moteurs::lpc::Speaker spell;
	moteurs::sam::Speaker mouth;
	int chip = C_FORMANT;
	float upset = 0.f;  // BEND
	int liveCount = 0;
	void setSampleRate(float s) {
		spell.whole = mouth.whole = true;
		Talker::setSampleRate(s);
		spell.setSampleRate(s);
		mouth.setSampleRate(s);
	}
	void ready() { spell.sing = mouth.sing = sing; }
	void say(int w) {
		Talker::say(w);
		ready();
		if (chip == C_SPELL)
			spell.say(w);
		else if (chip == C_MOUTH)
			mouth.say(w);
	}
	void say(const voix::Unit& u, const moteurs::lpc::Word& frames) {  // (lot 21) a phrase written by hand
		Talker::say(u);
		ready();
		if (chip == C_SPELL)
			spell.say(frames);
		else if (chip == C_MOUTH)
			mouth.say(u);
	}
	void again() {
		Talker::again();
		if (chip == C_SPELL)
			spell.again();
		else if (chip == C_MOUTH)
			mouth.again();
	}
	void silence() {
		Talker::silence();
		spell.reset();
		mouth.reset();
	}
	bool busy() const { return chip == C_SPELL ? spell.busy() : chip == C_MOUTH ? mouth.busy() : Talker::busy(); }
	float inflection() const { return chip == C_SPELL ? spell.inflection() : chip == C_MOUTH ? mouth.inflection() : Talker::inflection(); }
	template <class T>
	float told(T& t) {
		// (lot 21) VARY, VIBRATO and the force of the note, as the first talker has them.
		if (--liveCount <= 0) {
			liveCount = 8;
			heldFor = sing ? heldFor + 8.f : 0.f;
			alive(sing);
		}
		t.pitchHz = pitchHz * bend;
		t.rate = rate * paced;
		t.shift = shift * mine;
		t.buzz = clamp01(buzz + 0.7f * (effort - 0.75f));
		t.sing = sing;
		t.whisper = whisper;
		t.frozen = frozen;
		t.bend = upset;
		return t.next();
	}
	float next() { return chip == C_SPELL ? told(spell) : chip == C_MOUTH ? told(mouth) : Talker::next(); }
};

/// (lot 26) THE HAND ON THE FADER. A word was as loud as its vowels happen to be: the same key eight
/// times came out from -14.7 to -26.8 dB, its crests from 3 to 8 V. Each voice is brought to one level
/// as it speaks: the K weighted energy of 25 ms, read 5 ms ahead of what is heard, 9/10 of the way
/// (a stressed syllable stays the stressed one). Only while the voice sings (energy under 1.2 kHz):
/// S, T and the silences keep the gain of the vowel beside them. The crests are held with it.
struct Rider {
	static constexpr int kAhead = 512;
	static constexpr float kLevel = 0.62f, kCrest = 2.3f;  // RMS and peak of a word of middle force
	levelmatch::KWeight k;
	float line[kAhead] = {};
	int at = 0, ahead = 240;
	float e = 0.f, low = 0.f, lowE = 0.f, gain = 1.f, peak = 0.f, limit = 1.f;
	float eC = 0.f, lowC = 0.f, upC = 0.f, downC = 0.f, peakC = 0.f;
	void setSampleRate(float sr) {
		k.setRate(sr);
		ahead = static_cast<int>(clampf(0.005f * sr, 1.f, kAhead - 1.f));
		eC = 1.f - std::exp(-1.f / (0.025f * sr));
		lowC = 1.f - std::exp(-6.2831853f * 1200.f / sr);
		upC = 1.f - std::exp(-1.f / (0.030f * sr));
		downC = 1.f - std::exp(-1.f / (0.004f * sr));
		peakC = std::exp(-1.f / (0.060f * sr));
	}
	void reset() {
		k.reset();
		std::fill(line, line + kAhead, 0.f);
		e = low = lowE = peak = 0.f;
		gain = limit = 1.f;
	}
	/// `force`: 1 at velocity 100, the level the voice is brought to.
	float next(float x, float force) {
		const float w = k.process(x);
		e += eC * (w * w - e);
		low += lowC * (x - low);
		lowE += eC * (low * low - lowE);
		const float aim = kLevel * force;
		if (e > 0.0025f * aim * aim && lowE > 0.12f * e) {  // it sings, less than 26 dB under
			const float want = clampf(std::pow(aim * aim / e, 0.45f), 0.25f, 4.f);
			gain += (want < gain ? downC : upC) * (want - gain);
		}
		const float a = std::fabs(x) * gain;
		peak = a > peak ? a : peak * peakC;
		const float top = kCrest * force, to = peak > top ? top / peak : 1.f;
		limit += (to < limit ? downC : upC) * (to - limit);
		line[at] = x;
		const float y = line[(at + kAhead - ahead) & (kAhead - 1)];
		at = (at + 1) & (kAhead - 1);
		return y * gain * limit;
	}
};

struct Voice {
	Teller t;
	Rider ride;
	int key = -1;
	bool gate = false, active = false;
	float env = 0.f, vel = 1.f, pitch = 0.f;
	int loopWait = 0;
	uint32_t onset = 0;  // (corr3) the attack that started it (STUTTER)
	bool cut = false;    // (corr3) let go by Stop or PANIC (hush)
};

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr const char* kModeSteps = "WORD|LOOP|ONE|SING";
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Phrase", 0.f, voix::kAllPhrases - 1.f, 2.f, true, core::DEV_SWITCH, voix::kPhraseStepsAll},
		{"Mode", 0.f, 3.f, 0.f, true, core::DEV_SWITCH, kModeSteps},
		{"Word", 1.f, 15.f, 1.f, true, core::DEV_NUMBER, nullptr},
		{"Speed", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"Inflect", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Octave", -2.f, 1.f, -1.f, true, core::DEV_NUMBER, nullptr},
		{"Formant", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Buzz", 0.f, 1.f, 0.55f, false, core::DEV_PERCENT, nullptr},
		{"Whisper", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Lo-Fi", 0.f, 1.f, 0.55f, false, core::DEV_DIAL, nullptr},
		{"Bits", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"Glide", 0.f, 1.f, 0.1f, false, core::DEV_DIAL, nullptr},
		{"Tone", 0.f, 1.f, 0.8f, false, core::DEV_DIAL, nullptr},
		{"Attack", 0.f, 1.f, 0.05f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.3f, false, core::DEV_DIAL, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
		{"Chip", 0.f, C_COUNT - 1.f, 0.f, true, core::DEV_SWITCH, kChipSteps},
		{"Bend", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Vary", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Vibrato", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
	};
	/// (lot 21) The lists that grew at their end: how many entries a session of before knew.
	static constexpr int stepsBefore(int id) { return id == P_PHRASE ? voix::kPhraseCount : id == P_MODE ? 3 : id == P_WORD ? 8 : 0; }
	static constexpr int kPhraseParam = P_PHRASE, kBefore16 = P_VARY;
	static constexpr int kPages = 3;
	static constexpr const char* kPageNames[kPages] = {"WORDS", "VOICE", "TOY"};
	static constexpr int kPageParams[kPages][8] = {
		{P_PHRASE, P_MODE, P_WORD, P_SPEED, P_INFLECT, P_OCTAVE, P_GLIDE, P_VIBRATO},
		{P_FORMANT, P_BUZZ, P_WHISPER, P_ATTACK, P_RELEASE, P_TUNE, P_LEVEL, P_VARY},
		{P_LOFI, P_BITS, P_TONE, P_CHIP, P_BEND, -1, -1, -1},
	};
	static constexpr int kFirst[8] = {P_PHRASE, P_MODE, P_SPEED, P_INFLECT, P_FORMANT, P_LOFI, P_BITS, P_OCTAVE};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "a word a key  PHRASE = the words (MY = yours)  MODE SING = held  strip = FORMANT";
	static constexpr const char* kPressWhat = "each key: louder, buzzier";
	static constexpr bool kPerVoice = true;
	static constexpr int kStripParam = P_FORMANT;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Speak Spell", {{P_PHRASE, 7}, {P_LOFI, 0.6f}, {P_BITS, 0.35f}, {P_INFLECT, 0.7f}}},
		{"Count Toy", {{P_PHRASE, 0}, {P_LOFI, 0.55f}, {P_BITS, 0.4f}}},
		{"Tekno Voice", {{P_PHRASE, 2}, {P_LOFI, 0.75f}, {P_BITS, 0.6f}, {P_INFLECT, 0.2f}, {P_BUZZ, 0.8f}}},
		{"Robot Loop", {{P_PHRASE, 6}, {P_MODE, 1}, {P_INFLECT, 0.f}, {P_BUZZ, 0.9f}, {P_FORMANT, -0.3f}}},
		{"Acid Talk", {{P_PHRASE, 3}, {P_SPEED, 0.6f}, {P_LOFI, 0.8f}, {P_BITS, 0.7f}}},
		{"Psy Whisper", {{P_PHRASE, 4}, {P_WHISPER, 0.8f}, {P_LOFI, 0.85f}, {P_BITS, 0.45f}, {P_RELEASE, 0.5f}}},
		{"Giant", {{P_PHRASE, 5}, {P_FORMANT, -0.8f}, {P_OCTAVE, -2}, {P_SPEED, 0.3f}}},
		{"Child", {{P_PHRASE, 9}, {P_FORMANT, 0.8f}, {P_OCTAVE, 0}, {P_SPEED, 0.6f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	int genStyle = -1;
	Voice voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	WordCounter words;
	voix::Reading read;  // (lot 21) the phrases, his with them
	uint32_t onset = 0;
	vox::Clock clock;
	LoFi lofi;
	ownpoly::Svf tl, tr;
	ownpoly::Rng rng;
	uint8_t gest = 0;
	// (parnote) the sources per note, a talker a key
	ownpoly::VoiceMod vm;
	ownpoly::AddedEnv<kVoices> own;  // (lot 19) Decay and Sustain, after the ATTACK
	static bool noteParam(int p) {
		return p == ownpoly::VP_PITCH || p == ownpoly::VP_GAIN || p == P_TUNE || p == P_LEVEL || p == P_FORMANT || p == P_BUZZ || p == P_WHISPER || p == P_INFLECT || p == P_VIBRATO;
	}
	float bendSemi = 0.f;
	int slowCount = 0;
	float aC = 0.f, rC = 0.f, glideC = 1.f, tg = 0.5f, outGain = 1.f, lofiHz = 48000.f, bits = 16.f;

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		for (Voice& vo : voice)
			vo.t.setSampleRate(sr), vo.ride.setSampleRate(sr);
	}
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	void tick(int64_t t) { clock.onTick(t); }
	void transportReset() {
		clock.tick = -1;
		words.at = -1;
	}
	void sayNext(Voice& vo, bool sameOnset) {
		vo.cut = false;
		vo.t.chip = iv(P_CHIP);  // (corr3) TALK with no key too: the word goes to the chip that will say it
		if (gest & (vox::SG_AAH | vox::SG_OOH)) {  // (corr3) a key played under the pad: its vowel too
			vo.t.say(voix::wordIndex((gest & vox::SG_AAH) ? "AAH" : "OOH"));
			vo.t.frozen = true;
			return;
		}
		const int p = iv(P_PHRASE);
		const bool sing = iv(P_MODE) == M_SING;
		const int k = iv(P_MODE) == M_ONE ? iv(P_WORD) - 1 : words.next(read.count(p, sing), sameOnset);
		vo.t.sing = sing && vo.gate;
		read.say(vo.t, p, k, sing);
		vo.t.frozen = false;
	}
	void gestures(uint8_t m) {
		uint8_t rise = static_cast<uint8_t>(m & ~gest);
		gest = m;
		if (rise & (vox::SG_AAH | vox::SG_OOH)) {
			int w = voix::wordIndex((rise & vox::SG_AAH) ? "AAH" : "OOH");
			for (Voice& vo : voice)
				if (vo.active) {
					vo.t.say(w);
					vo.t.frozen = true;  // the vowel held while the pad is
				}
		}
		if (!(m & (vox::SG_AAH | vox::SG_OOH | vox::SG_FREEZE)))
			for (Voice& vo : voice)
				vo.t.frozen = false;
		if (m & vox::SG_FREEZE)
			for (Voice& vo : voice)
				vo.t.frozen = true;
		if (rise & vox::SG_TALK) {
			bool any = false;
			onset++;
			for (Voice& vo : voice)
				if (vo.active) {
					vo.onset = onset;
					sayNext(vo, any);
					any = true;
				}
			if (!any) {  // nobody plays: the first voice says it on C3, alone
				Voice& vo = voice[0];
				own.start(0, false);  // (lot 19)
				vo.key = 48;
				vo.vel = 0.8f;
				vo.gate = false;
				vo.active = true;
				vo.pitch = -12.f;
				vo.onset = onset;
				sayNext(vo, false);
			}
		}
	}

	void noteOn(int key, int velocity) {
		int i = alloc.take(key, [this](int k) { return !voice[k].active; });
		Voice& vo = voice[i];
		bool same = words.sinceNote < static_cast<int>(0.01f * sr);
		vm.start(i, velocity, vo.active);  // (parnote)
		own.start(i, vo.active, static_cast<int>(2.f * seconds(v[P_ATTACK]) * sr));  // (lot 19)
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.gate = true;
		if (!vo.active)
			vo.pitch = static_cast<float>(key - 60);
		vo.active = true;
		vo.loopWait = 0;
		vo.t.chip = iv(P_CHIP);
		vo.t.vary = clamp01(v[P_VARY]);
		vo.t.rate = 0.5f * std::pow(4.f, clamp01(v[P_SPEED]));  // the word is cut to it at once
		if (!same)
			onset++;
		vo.onset = onset;
		sayNext(vo, same);
		words.sinceNote = 0;
	}
	void noteOff(int key) {
		uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i))
				voice[i].gate = false;
	}
	void allOff() {
		for (int i = 0; i < kVoices; i++) {
			alloc.held[i] = false;
			voice[i].gate = false;
		}
	}
	void hush(bool all) {  // (corr3) a word held by FREEZE, AAH or OOH has no end
		for (Voice& vo : voice)
			if (all || !vo.gate)
				vo.cut = true;
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	void strip(bool touch, float x) {  // (lot 0812B) Shift + strip = the bender (it did nothing)
		if (touch && x >= 0.f)
			bendSemi = canopee::stripBendSemis(x);
	}

	static float seconds(float x) { return 0.002f * std::pow(1000.f, clamp01(x)); }
	void slow(const canopee::Pressure& p) {
		aC = ownpoly::coef(seconds(v[P_ATTACK]), sr);
		rC = ownpoly::coef(seconds(v[P_RELEASE]), sr);
		glideC = ownpoly::coef(0.001f + 0.25f * clamp01(v[P_GLIDE]) * clamp01(v[P_GLIDE]), sr / 16.f);
		tg = ownpoly::prewarp(200.f * std::pow(90.f, clamp01(v[P_TONE])), sr);
		outGain = 1.2f * clamp01(v[P_LEVEL]);
		float lf = clamp01(v[P_LOFI]);
		float b = clamp01(v[P_BITS]);
		if (gest & vox::SG_ROBOT) {
			lf = lf > 0.7f ? lf : 0.7f;
			b = b > 0.6f ? b : 0.6f;
		}
		lofiHz = sr * std::pow(4000.f / sr, lf);  // sr .. 4 kHz
		bits = 16.f - 13.f * b;                     // 16 .. 3 bits
		float rate = 0.5f * std::pow(4.f, clamp01(v[P_SPEED]));  // 0.5 .. 2
		float shift = std::pow(1.4f, clampf(v[P_FORMANT], -1.f, 1.f) * (v[P_FORMANT] < 0.f ? 0.85f : 1.f));
		bool robot = gest & vox::SG_ROBOT;
		float oct = static_cast<float>(12 * iv(P_OCTAVE)) + ((gest & vox::SG_OCT) ? 12.f : 0.f);
		vm.tick(16.f / sr);  // (parnote)
		vm.amps(P_LEVEL, clamp01(v[P_LEVEL]));
		for (Voice& vo : voice) {
			if (!vo.active)
				continue;
			vo.t.chip = iv(P_CHIP);
			vo.t.upset = clamp01(v[P_BEND]);
			vo.t.sing = vo.gate && !vo.cut && iv(P_MODE) == M_SING;
			vo.t.vary = robot ? 0.f : clamp01(v[P_VARY]);
			vo.t.vibrato = robot ? 0.f : 0.9f * clamp01(v[P_VIBRATO]) * clamp01(v[P_VIBRATO]);
			// (lot 21) the force of the key is the force of the voice, the pressure pushes it
			vo.t.effort = clampf(0.75f + 0.65f * (vo.vel - 0.79f) + 0.35f * (vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f), 0.2f, 1.2f);
			vo.t.rate = rate;
			vo.t.shift = shift;
			vo.t.buzz = robot ? 1.f : clamp01(v[P_BUZZ]);
			vo.t.whisper = (gest & vox::SG_WHISPER) ? 1.f : clamp01(v[P_WHISPER]);
			float target = static_cast<float>(vo.key - 60);
			vo.pitch += glideC * (target - vo.pitch);
			float infl = robot ? 0.f : clamp01(v[P_INFLECT]) * vo.t.inflection();
			float own = 0.f;
			if (vm.noteMask) {  // (parnote)
				const int i = static_cast<int>(&vo - voice);
				own = vm.semis(i, P_TUNE);
				if (vm.on(P_FORMANT)) {
					const float fm = clampf(v[P_FORMANT] + vm.offset(i, P_FORMANT), -1.f, 1.f);
					vo.t.shift = std::pow(1.4f, fm * (fm < 0.f ? 0.85f : 1.f));
				}
				if (!robot) {
					vo.t.buzz = clamp01(v[P_BUZZ] + vm.offset(i, P_BUZZ));
					infl = clamp01(v[P_INFLECT] + vm.offset(i, P_INFLECT)) * vo.t.inflection();
				}
				if (!(gest & vox::SG_WHISPER))
					vo.t.whisper = clamp01(v[P_WHISPER] + vm.offset(i, P_WHISPER));
			}
			vo.t.pitchHz = noteHz(vo.pitch + oct + infl + v[P_TUNE] + bendSemi + own);
		}
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		if (--slowCount <= 0) {
			slowCount = 16;
			slow(p);
		}
		clock.sample();
		words.sinceNote++;
		const bool fresh = clock.take();
		const int64_t tk = clock.tick;
		const bool eighth = fresh && tk % 12 == 0, sixteenth = fresh && tk % 6 == 0;
		const int mode = iv(P_MODE);
		float sum = 0.f;
		bool loopSaid = false;
		for (Voice& vo : voice) {
			if (!vo.active)
				continue;
			// LOOP: the next word on Core's 1/8 once the last is said (free: after a breath).
			if (mode == M_LOOP && vo.gate && !vo.t.busy()) {
				bool go = clock.tick >= 0 ? eighth : (++vo.loopWait > static_cast<int>(0.12f * sr));
				if (go) {
					sayNext(vo, loopSaid);
					loopSaid = true;
					vo.loopWait = 0;
				}
			}
			// (corr3) the keys held and the last attack: the notes gone by finish their word
			if ((gest & vox::SG_STUTTER) && sixteenth && vo.t.word >= 0 && (vo.gate || vo.onset == onset)) {
				vo.t.again();
			}
			bool open = !vo.cut && (vo.gate || vo.t.busy());
			vo.env += (open ? aC : rC) * ((open ? 1.f : 0.f) - vo.env);
			if (!open && vo.env < 1e-4f) {
				vo.active = false;
				vo.t.silence();
				vo.ride.reset();
				continue;
			}
			float press = vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f;
			float y = vo.ride.next(vo.t.next(), std::sqrt(vo.t.effort * (1.f / 0.75f))) * vo.env * (0.55f + 0.45f * vo.vel) * (1.f + 0.4f * press);
			if (vm.ampOn)
				y *= vm.amp(static_cast<int>(&vo - voice));  // (parnote)
			if (own.on)
				y *= own.next(static_cast<int>(&vo - voice));  // (lot 19)
			sum += y;
		}
		float a = sum * 1.1f, b = a;
		lofi.step(a, b, lofiHz, bits, sr);
		tl.step(a, tg, 1.4f);
		float y = outGain * tl.lp;
		l = r = std::isfinite(y) ? 10.f * ownpoly::fastTanh(y * 0.1f) : 0.f;
		if (!std::isfinite(y))
			tl.reset();
	}
	bool valueText(int id, char* out, size_t size) const {
		switch (id) {
			case P_PHRASE: return phraseText(read, iv(id), out, size);
			case P_WORD:
				if (iv(P_MODE) != M_ONE)  // (v10) Word is Mode ONE's: the phrase says the others
					std::snprintf(out, size, "--");
				else
					read.name(iv(P_PHRASE), iv(id) - 1, out, size);
				return true;
			case P_LOFI: {
				float hz = sr * std::pow(4000.f / sr, clamp01(v[id]));
				std::snprintf(out, size, "%.1fk", static_cast<double>(hz / 1000.f));
				return true;
			}
			case P_BITS: std::snprintf(out, size, "%dbit", static_cast<int>(std::lround(16.f - 13.f * clamp01(v[id])))); return true;
			case P_OCTAVE: std::snprintf(out, size, "%+d", iv(id)); return true;
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			default: return false;
		}
	}
	/// GEN: a phrase of the style, the toy as dirty as the style.
	void gen(uint32_t seed, int role) {
		(void) role;
		rng.s = seed * 2654435761u + 0x5BEA4u;
		if (!rng.s)
			rng.s = 1;
		static const int8_t kStylePhrase[16][2] = {
			{4, 11}, {12, 13}, {9, 1}, {11, 8}, {5, 4}, {4, 13}, {9, 8}, {14, 5},
			{12, 2}, {2, 3}, {2, 10}, {6, 13}, {5, 10}, {4, 5}, {13, 6}, {6, 0},
		};
		int st = genStyle >= 0 && genStyle < 16 ? genStyle : 2;
		v[P_PHRASE] = kStylePhrase[st][rng.uni() < 0.65f ? 0 : 1];
		const bool hard = st >= 8 && st <= 12;
		const bool chill = st == 0 || st == 3 || st == 6 || st == 2;
		v[P_MODE] = static_cast<float>(rng.uni() < (hard ? 0.4f : 0.15f) ? M_LOOP : M_WORD);
		v[P_SPEED] = rng.in(chill ? 0.25f : 0.4f, chill ? 0.5f : 0.7f);
		v[P_INFLECT] = rng.in(0.f, chill ? 0.8f : 0.5f);
		v[P_OCTAVE] = static_cast<float>(rng.uni() < 0.7f ? -1 : (rng.uni() < 0.5f ? -2 : 0));
		v[P_FORMANT] = rng.in(-0.5f, 0.4f);
		v[P_BUZZ] = rng.in(0.4f, hard ? 1.f : 0.7f);
		v[P_WHISPER] = chill && rng.uni() < 0.3f ? rng.in(0.3f, 0.8f) : 0.f;
		v[P_LOFI] = rng.in(hard ? 0.5f : 0.2f, hard ? 0.9f : 0.65f);
		v[P_BITS] = rng.in(hard ? 0.4f : 0.1f, hard ? 0.8f : 0.5f);
		v[P_GLIDE] = rng.in(0.f, 0.25f);
		v[P_TONE] = rng.in(0.6f, 0.95f);
		v[P_ATTACK] = rng.in(0.f, chill ? 0.25f : 0.08f);
		v[P_RELEASE] = rng.in(0.15f, chill ? 0.6f : 0.35f);
		v[P_CHIP] = C_FORMANT;  // (lot 2512, circuits) the chips on the draws after all the others
		v[P_BEND] = 0.f;
		if (drawChips && rng.uni() < 0.5f) {
			v[P_CHIP] = static_cast<float>(rng.uni() < 0.55f ? C_SPELL : C_MOUTH);
			if (rng.uni() < (hard ? 0.4f : 0.2f))
				v[P_BEND] = rng.in(0.1f, 0.45f);
		}
		if (drawLaw < 16)
			return;
		// (lot 21) law 16: four phrases a style and a table for the fifteen styles that all had DUB's
		// two; a voice that sings now and then; the toy never so poor that S and T are lost.
		const int s31 = genStyle >= 0 && genStyle < kStyles ? genStyle : 2;
		const float slow31 = kCalm[s31];
		v[P_PHRASE] = kPhrase4[s31][static_cast<int>(rng.uni() * 3.999f)];
		const float how = rng.uni();
		v[P_MODE] = static_cast<float>(how < 0.12f + 0.38f * slow31 ? M_SING : how < 0.72f ? M_WORD : M_LOOP);
		v[P_SPEED] = rng.in(0.45f - 0.2f * slow31, 0.72f - 0.2f * slow31);
		v[P_FORMANT] = rng.in(-0.7f, 0.65f);
		v[P_VARY] = rng.in(0.15f, 0.6f);
		v[P_VIBRATO] = rng.in(0.f, 0.3f + 0.4f * slow31);
		v[P_LOFI] = clampf(v[P_LOFI], 0.f, 0.72f);
		v[P_BITS] = clampf(v[P_BITS], 0.f, 0.68f);
		if (v[P_MODE] == M_SING) {  // held: cleaner, the note at its own height
			v[P_LOFI] *= 0.7f;
			v[P_BITS] *= 0.7f;
			v[P_INFLECT] *= 0.3f;
			if (rng.uni() < 0.5f)
				v[P_OCTAVE] = 0.f;
		}
	}
	int drawLaw = 1;
	bool drawChips = false;  // the law of the seed (PushCanopee kDrawLaw7)
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace speak

// =====================================================================================
// VOCODER (VP-330)
// =====================================================================================
namespace vocod {

enum Param {
	P_MOD, P_CARRIER, P_PHRASE, P_SPEED, P_VOWEL, P_BANDS, P_FORMANT, P_SIBIL,
	P_REACT, P_WIDTH, P_HOLD, P_HUMAN, P_ENSEMBLE, P_WAVE, P_SUB, P_CUTOFF,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_TUNE, P_LEVEL,
	P_COUNT
};
constexpr int kVoices = 8;
constexpr int kMaxBands = 32;
constexpr int kBandChoices = 5;
constexpr int kBandCounts[kBandChoices] = {10, 12, 16, 24, 32};
constexpr int kModSpeak = 0, kModVowels = 1;  // then the machines (2..10 = FORET..SPORE), VOX IN (11)
constexpr int kCarOwn = 0, kCarNoise = 10;    // 1..9 = FORET..SPORE

/// The five vowels and the hum, as CHOIR has them (machines/insert/house/Filters.hpp kVowels is the house's table).
constexpr float kVowelF[6][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {570, 840, 2410}, {300, 870, 2240}, {250, 1000, 2200}};
inline void vowelAt(float x, float* f) {
	x = clamp01(x) * 5.f;
	int a = static_cast<int>(x);
	a = a > 4 ? 4 : a;
	float u = x - a;
	for (int k = 0; k < 3; k++)
		f[k] = kVowelF[a][k] + (kVowelF[a + 1][k] - kVowelF[a][k]) * u;
}

struct Voice {
	int key = -1;
	float ph[3] = {}, vel = 1.f;
	ownpoly::Adsr amp;
	float env = 0.f;
};
/// The VP-330's ensemble: three lines swept by three phases of two LFOs (as the Solina's).
struct Ensemble {
	static constexpr int kN = 2048;
	float buf[2][kN] = {};
	int w = 0;
	float ph1 = 0.f, ph2 = 0.f;
	float read(int c, float d) const {
		float rp = static_cast<float>(w) - d;
		while (rp < 0.f)
			rp += kN;
		int i = static_cast<int>(rp);
		float f = rp - i;
		return buf[c][i & (kN - 1)] + (buf[c][(i + 1) & (kN - 1)] - buf[c][i & (kN - 1)]) * f;
	}
	void step(float& l, float& r, float amount, float sr) {
		buf[0][w] = l;
		buf[1][w] = r;
		ph1 += 0.6f / sr;
		ph2 += 6.1f / sr;
		ph1 -= std::floor(ph1);
		ph2 -= std::floor(ph2);
		float base = 0.008f * sr;
		float y[2] = {0.f, 0.f};
		for (int k = 0; k < 3; k++) {
			float off = static_cast<float>(k) / 3.f;
			float m = 0.0025f * sr * ownpoly::sin01(ph1 + off) + 0.0004f * sr * ownpoly::sin01(ph2 + off);
			y[0] += read(0, base + m);
			y[1] += read(1, base - m * 0.8f + 0.0007f * sr);
		}
		w = (w + 1) & (kN - 1);
		l = l * (1.f - 0.5f * amount) + amount * 0.45f * y[0];
		r = r * (1.f - 0.5f * amount) + amount * 0.45f * y[1];
	}
};

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr const char* kModSteps = "SPEAK|VOWELS|FORET|RACINE|CANOPEE|CHANT|ROSEE|BRUME|ORAGE|RECOLTE|SPORE|VOX IN";
	static constexpr const char* kCarSteps = "VP-330|FORET|RACINE|CANOPEE|CHANT|ROSEE|BRUME|ORAGE|RECOLTE|SPORE|NOISE";
	static constexpr const char* kBandSteps = "10|12|16|24|32";
	static constexpr const char* kOnOff = "OFF|ON";
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Mod", 0.f, 11.f, 0.f, true, core::DEV_SWITCH, kModSteps},
		{"Carrier", 0.f, 10.f, 0.f, true, core::DEV_SWITCH, kCarSteps},
		{"Phrase", 0.f, voix::kAllPhrases - 1.f, 2.f, true, core::DEV_SWITCH, voix::kPhraseStepsAll},
		{"Speed", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"Vowel", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"Bands", 0.f, 4.f, 2.f, true, core::DEV_SWITCH, kBandSteps},
		{"Formant", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Sibil", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"React", 0.f, 1.f, 0.55f, false, core::DEV_DIAL, nullptr},
		{"Width", 0.f, 1.f, 0.45f, false, core::DEV_PERCENT, nullptr},
		{"Hold", 0.f, 1.f, 0.f, true, core::DEV_SWITCH, kOnOff},
		{"Human", 0.f, 1.f, 0.2f, false, core::DEV_PERCENT, nullptr},
		{"Ensemble", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Wave", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"Sub", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Cutoff", 0.f, 1.f, 0.85f, false, core::DEV_DIAL, nullptr},
		{"Attack", 0.f, 1.f, 0.1f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.9f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int stepsBefore(int id) { return id == P_PHRASE ? voix::kPhraseCount : 0; }  // (lot 21) as SPEAK
	static constexpr int kPhraseParam = P_PHRASE, kBefore16 = P_COUNT;
	static constexpr int kPages = 4;
	static constexpr const char* kPageNames[kPages] = {"VOCODER", "BANK", "CARRIER", "AMP"};
	static constexpr int kPageParams[kPages][8] = {
		{P_MOD, P_CARRIER, P_PHRASE, P_SPEED, P_VOWEL, P_HUMAN, P_ENSEMBLE, P_HOLD},
		{P_BANDS, P_FORMANT, P_SIBIL, P_REACT, P_WIDTH, -1, -1, -1},
		{P_WAVE, P_SUB, P_CUTOFF, P_TUNE, P_LEVEL, -1, -1, -1},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, -1, -1, -1, -1},
	};
	static constexpr int kFirst[8] = {P_MOD, P_CARRIER, P_PHRASE, P_VOWEL, P_FORMANT, P_HUMAN, P_ENSEMBLE, P_REACT};
	// MOD and CARRIER stay what the hand chose (the machines it plays with).
	static constexpr int kKeep[4] = {P_TUNE, P_MOD, P_CARRIER, -1};
	static constexpr const char* kHint = "VP-330  MOD = who talks  CARRIER = who sings  strip = VOWEL";
	static constexpr const char* kPressWhat = "all keys: the vowel opens, more sibilants";
	static constexpr bool kPerVoice = false;
	static constexpr int kStripParam = P_VOWEL;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"VP-330 Talk", {{P_MOD, 0}, {P_PHRASE, 2}, {P_HUMAN, 0.2f}, {P_ENSEMBLE, 0.5f}}},
		{"Vox Choir", {{P_MOD, 1}, {P_VOWEL, 0.f}, {P_HUMAN, 0.6f}, {P_ENSEMBLE, 0.8f}, {P_ATTACK, 0.5f}, {P_RELEASE, 0.6f}}},
		{"Robot Count", {{P_MOD, 0}, {P_PHRASE, 0}, {P_BANDS, 0}, {P_REACT, 0.8f}, {P_WIDTH, 0.2f}, {P_ENSEMBLE, 0.f}}},
		{"Ooh Pad", {{P_MOD, 1}, {P_VOWEL, 0.8f}, {P_HUMAN, 0.5f}, {P_ENSEMBLE, 0.9f}, {P_ATTACK, 0.6f}, {P_RELEASE, 0.7f}}},
		{"Psy Robot", {{P_MOD, 0}, {P_PHRASE, 4}, {P_WAVE, 0.6f}, {P_SUB, 0.5f}, {P_FORMANT, -0.3f}}},
		{"Whisper", {{P_MOD, 0}, {P_PHRASE, 13}, {P_CARRIER, 10}, {P_SIBIL, 0.8f}}},
		{"Talk Box", {{P_MOD, 0}, {P_PHRASE, 5}, {P_BANDS, 2}, {P_WIDTH, 0.8f}, {P_HUMAN, 0.f}, {P_ENSEMBLE, 0.2f}}},
		{"Ahh Choir", {{P_MOD, 1}, {P_VOWEL, 0.1f}, {P_HUMAN, 0.6f}, {P_ENSEMBLE, 0.7f}, {P_ATTACK, 0.35f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	int genStyle = -1;
	Voice voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	voix::Talker talker;     // the modulator SPEAK
	voix::Reso vr1, vr2, vr3;  // the modulator VOWELS: a voice on the vowel
	float vph = 0.f, vtilt = 0.f;
	voix::Reso hum[2][3];     // HUMAN: the formant choir on the carrier
	WordCounter words;
	voix::Reading read;  // (lot 21) the phrases, his with them
	vox::Feed modFeed, carFeed;
	vox::Clock clock;
	Ensemble ens;
	ownpoly::Rng rng;
	// (parnote) the sources per note: the keys of its own carrier (one bank for all: no more)
	ownpoly::VoiceMod vm;
	bool noteParam(int p) const { return iv(P_CARRIER) == kCarOwn && (p == ownpoly::VP_PITCH || p == ownpoly::VP_GAIN || p == P_TUNE); }
	// The bank.
	housefx::VocBp ana[kMaxBands][2];
	housefx::VocBp syn[2][kMaxBands][2];
	float envMod[kMaxBands] = {}, envCar[2][kMaxBands] = {}, hz[kMaxBands] = {};
	bool carRest = false;  // (corr3) no carrier and its filters rung out: the synthesis is not run
	int bands = 16;
	float atBands = -1.f, atShift = -99.f, atWidth = -1.f;
	float up = 0.f, down = 0.f, carUp = 0.f, carDown = 0.f;
	housefx::VocBp hpMod, hpNoise[2];
	float envHi = 0.f, envAll = 0.f, carLevel = 0.f;
	uint32_t noise = 0x77AA11u;
	ownpoly::Svf tl, tr;
	uint8_t gest = 0;
	float bendSemi = 0.f, pressNow = 0.f;
	int slowCount = 0;
	float aC = 0.f, dC = 0.f, sus = 0.f, rC = 0.f, tg = 0.5f, outGain = 1.f, gateEnv = 0.f;
	float vowelNow = 0.f;

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		talker.setSampleRate(sr);
		hpMod.set(7000.f, 0.7f, sr);
		hpNoise[0].set(7000.f, 0.7f, sr);
		hpNoise[1].set(7000.f, 0.7f, sr);
		atBands = -1.f;
		carUp = ownpoly::coef(0.004f, sr);
		carDown = ownpoly::coef(0.04f, sr);
	}
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	void tick(int64_t t) { clock.onTick(t); }
	void transportReset() {
		clock.tick = -1;
		words.at = -1;
	}
	float white() {
		noise ^= noise << 13;
		noise ^= noise >> 17;
		noise ^= noise << 5;
		return static_cast<float>(noise) * (2.f / 4294967295.f) - 1.f;
	}
	void sayNext(bool same) {
		if (gest & (vox::SG_AAH | vox::SG_OOH)) {  // (corr3) a key played under the pad: its vowel too
			talker.say(voix::wordIndex((gest & vox::SG_AAH) ? "AAH" : "OOH"));
			talker.frozen = true;
			return;
		}
		const int p = iv(P_PHRASE);
		read.say(talker, p, words.next(read.count(p, false), same), false);
		talker.frozen = false;
	}
	void gestures(uint8_t m) {
		uint8_t rise = static_cast<uint8_t>(m & ~gest);
		gest = m;
		if (rise & vox::SG_TALK)
			sayNext(false);
		if (rise & (vox::SG_AAH | vox::SG_OOH)) {
			talker.say(voix::wordIndex((rise & vox::SG_AAH) ? "AAH" : "OOH"));
			talker.frozen = true;
		}
		talker.frozen = (m & (vox::SG_AAH | vox::SG_OOH | vox::SG_FREEZE)) != 0;
	}
	void noteOn(int key, int velocity) {
		int i = alloc.take(key, [this](int k) { return voice[k].amp.stage == ownpoly::Adsr::OFF; });
		Voice& vo = voice[i];
		bool same = words.sinceNote < static_cast<int>(0.01f * sr);
		vm.start(i, velocity, vo.amp.stage != ownpoly::Adsr::OFF);  // (parnote)
		if (vo.amp.stage == ownpoly::Adsr::OFF)
			for (float& ph : vo.ph)  // (lot 21) no chord starts as the last one did
				ph = rng.uni();
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.amp.on();
		talker.effort = 0.75f + 0.65f * (vo.vel - 0.79f);
		if (iv(P_MOD) == kModSpeak)
			sayNext(same);
		words.sinceNote = 0;
	}
	void noteOff(int key) {
		uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i))
				voice[i].amp.off();
	}
	void allOff() {
		for (int i = 0; i < kVoices; i++)
			if (alloc.held[i]) {
				alloc.held[i] = false;
				voice[i].amp.off();
			}
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	void strip(bool touch, float x) {  // (lot 0812B) Shift + strip = the bender (it did nothing)
		if (touch && x >= 0.f)
			bendSemi = canopee::stripBendSemis(x);
	}

	void configure() {
		int nb = kBandCounts[iv(P_BANDS)];
		float shift = std::exp2(clampf(v[P_FORMANT], -1.f, 1.f));
		float width = clamp01(v[P_WIDTH]);
		float react = clamp01(v[P_REACT]);
		up = ownpoly::coef(0.03f * std::pow(1.f / 30.f, react), sr);
		// Keep the vowel through the onset of the internal talker's consonants.
		float tail = iv(P_MOD) == kModSpeak ? 0.008f : 0.f;
		down = ownpoly::coef(0.25f * std::pow(0.012f / 0.25f, react) + tail, sr);
		if (static_cast<float>(nb) == atBands && shift == atShift && width == atWidth)
			return;
		bool fresh = static_cast<float>(nb) != atBands;
		atBands = static_cast<float>(nb);
		atShift = shift;
		atWidth = width;
		bands = nb;
		const float lo = 100.f, hi = 8000.f;
		float ratio = std::pow(hi / lo, 1.f / static_cast<float>(nb - 1));
		float bwOct = std::log2(ratio) * (0.35f + 1.65f * width);
		float bq = 1.f / (std::exp2(0.5f * bwOct) - std::exp2(-0.5f * bwOct));
		float qEach = bq * 0.64f;
		for (int b = 0; b < nb; b++) {
			hz[b] = lo * std::pow(ratio, static_cast<float>(b));
			ana[b][0].set(hz[b], qEach, sr);
			ana[b][1].set(hz[b], qEach, sr);
			float h = std::min(hz[b] * shift, 0.45f * sr);
			for (int c = 0; c < 2; c++) {
				syn[c][b][0].set(h, qEach, sr);
				syn[c][b][1].set(h, qEach, sr);
			}
			if (fresh)
				envMod[b] = envCar[0][b] = envCar[1][b] = 0.f;
		}
	}
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	void slow() {
		aC = ownpoly::coef(seconds(v[P_ATTACK]) * 0.6f, sr);
		dC = ownpoly::coef(seconds(v[P_DECAY]), sr);
		sus = clamp01(v[P_SUSTAIN]);
		rC = ownpoly::coef(seconds(v[P_RELEASE]), sr);
		tg = ownpoly::prewarp(150.f * std::pow(120.f, clamp01(v[P_CUTOFF])), sr);
		outGain = 1.3f * clamp01(v[P_LEVEL]);
		configure();
		vm.tick(16.f / sr);  // (parnote)
		vm.amps();
		float vw = clamp01(v[P_VOWEL] + 0.25f * pressNow);
		if (gest & vox::SG_AAH)
			vw = 0.f;
		if (gest & vox::SG_OOH)
			vw = 0.8f;
		vowelNow += 0.2f * (vw - vowelNow);
		float f[3];
		vowelAt(vowelNow, f);
		float sh = std::exp2(0.5f * clampf(v[P_FORMANT], -1.f, 1.f));
		vr1.set(f[0], 80.f, sr);
		vr2.set(f[1], 110.f, sr);
		vr3.set(f[2], 170.f, sr);
		for (int c = 0; c < 2; c++) {
			hum[c][0].set(f[0] * sh * (c ? 1.04f : 1.f), 90.f, sr);
			hum[c][1].set(f[1] * sh * (c ? 0.97f : 1.f), 120.f, sr);
			hum[c][2].set(f[2] * sh, 180.f, sr);
		}
		talker.rate = 0.5f * std::pow(4.f, clamp01(v[P_SPEED]));
		talker.pitchHz = 110.f;
		talker.buzz = 0.9f;
		talker.whisper = 0.f;
		talker.shift = 1.f;
		talker.vary = 0.35f;  // (lot 21) a word said twice is not the same twice
	}
	/// (lot 21) A saw without the aliases of a jump (polyBLEP): the naive one put them at -30 dB from C6 on.
	static float saw(float ph, float inc) {
		float s = 2.f * ph - 1.f;
		if (ph < inc) {
			const float t = ph / inc;
			s -= t + t - t * t - 1.f;
		}
		else if (ph > 1.f - inc) {
			const float t = (ph - 1.f) / inc;
			s -= t * t + t + t + 1.f;
		}
		return s;
	}
	static float pulse(float ph, float inc, float pw) { return saw(ph < pw ? ph - pw + 1.f : ph - pw, inc) - saw(ph, inc); }
	/// The VP-330's carrier: two saws (WAVE: toward a narrow pulse) and a sub, each key at its envelope.
	void ownCarrier(float& l, float& r, float& gate) {
		const float wave = clamp01(v[P_WAVE]), sub = clamp01(v[P_SUB]);
		const float oct = (gest & vox::SG_OCT) ? 12.f : 0.f;
		float a = 0.f, b = 0.f;
		gate = 0.f;
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.amp.stage == ownpoly::Adsr::OFF)
				continue;
			float e = vo.amp.next(aC, dC, sus, rC);
			if (vo.amp.stage == ownpoly::Adsr::OFF) {
				alloc.held[i] = false;
				continue;
			}
			gate = gate > e ? gate : e;
			float base = static_cast<float>(vo.key - 60) + oct + v[P_TUNE] + bendSemi;
			if (vm.noteMask)  // (parnote)
				base += vm.semis(i, P_TUNE);
			float inc0 = clampf(noteHz(base) * 0.997f / sr, 0.f, 0.45f);
			float inc1 = clampf(noteHz(base) * 1.003f / sr, 0.f, 0.45f);
			float y[3];
			float incs[3] = {inc0, inc1, 0.5f * inc0};
			for (int k = 0; k < 3; k++) {
				vo.ph[k] += incs[k];
				if (vo.ph[k] >= 1.f)
					vo.ph[k] -= 1.f;
				y[k] = k < 2 ? saw(vo.ph[k], incs[k]) * (1.f - wave) + (wave > 0.f ? wave * pulse(vo.ph[k], incs[k], 0.5f - 0.4f * wave) : 0.f)
				             : pulse(vo.ph[k], incs[k], 0.5f);
			}
			float g = e * (0.6f + 0.4f * vo.vel);
			if (vm.ampOn)
				g *= vm.amp(i);  // (parnote)
			a += g * (y[0] + sub * y[2]);
			b += g * (y[1] + sub * y[2]);
		}
		l = 2.f * a;
		r = 2.f * b;
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		pressNow += 0.002f * (p.most - pressNow);
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
		}
		clock.sample();
		words.sinceNote++;
		const bool fresh = clock.take();
		if ((gest & vox::SG_STUTTER) && fresh && clock.tick % 6 == 0 && talker.word >= 0)
			talker.again();
		// The modulator.
		const int mod = iv(P_MOD);
		float m = 0.f;
		if (mod == kModSpeak)
			m = 4.f * talker.next();
		else if (mod == kModVowels) {
			float inc = 110.f / sr;
			vph += inc;
			if (vph >= 1.f)
				vph -= 1.f;
			float saw = 2.f * vph - 1.f;
			vtilt += 0.4f * (saw - vtilt);
			float x = vtilt + ((gest & vox::SG_WHISPER) ? 0.8f * white() : 0.02f * white());
			m = 2.5f * vr3.step(vr2.step(vr1.step(x)));
		}
		else {
			float a, b;
			modFeed.read(mod - 1, a, b);
			m = 0.5f * (a + b);
		}
		// The carrier.
		const int car = (gest & vox::SG_WHISPER) ? kCarNoise : iv(P_CARRIER);
		float cl = 0.f, cr = 0.f, gate = 0.f;
		float ownL, ownR;
		ownCarrier(ownL, ownR, gate);  // the keys' envelopes run whatever the carrier
		if (car == kCarOwn) {
			cl = ownL;
			cr = ownR;
		}
		else if (car == kCarNoise) {
			cl = 3.f * white();
			cr = 3.f * white();
		}
		else
			carFeed.read(car, cl, cr);
		// (lot 21) S, T and F: a string of saws has nothing up there to be shaped into them. As the EMS and
		// the Sennheiser, the bank is given noise while the voice has no pitch, as loud as the chord.
		const float sib = clamp01(v[P_SIBIL] + 0.3f * pressNow);
		const float unvoiced = envAll > 1e-4f ? clampf(envHi / envAll * 2.5f, 0.f, 1.f) : 0.f;
		if (car != kCarNoise) {
			const float now = 0.5f * (std::fabs(cl) + std::fabs(cr));
			carLevel += (now > carLevel ? 0.01f : 0.0005f) * (now - carLevel);
			const float wind = 1.6f * sib * unvoiced * carLevel;
			if (wind > 1e-5f) {
				cl += wind * white();
				cr += wind * white();
			}
		}
		if (cl != 0.f || cr != 0.f)
			carRest = false;
		else if (!carRest && slowCount == 16) {
			float most = 0.f;
			for (int c = 0; c < 2; c++)
				for (int b = 0; b < bands; b++)
					most = most > envCar[c][b] ? most : envCar[c][b];
			if (most < 1e-15f) {  // far under the last digit of what plays
				carRest = true;
				for (int c = 0; c < 2; c++)
					for (int b = 0; b < kMaxBands; b++) {
						syn[c][b][0].reset();
						syn[c][b][1].reset();
						envCar[c][b] = 0.f;
					}
			}
		}
		// The talking modulators are the keys' voice: with another carrier, the keys open it.
		const bool keyed = car != kCarOwn && mod <= kModVowels;
		gateEnv += (gate > gateEnv ? 0.05f : 0.002f) * (gate - gateEnv);
		// The bank (HOLD, FREEZE: the modulator's spectrum stays as it was).
		const bool hold = iv(P_HOLD) == 1 || (gest & vox::SG_FREEZE);
		float hiMod = hpMod.process(m);
		float aHi = std::fabs(hiMod), aAll = std::fabs(m);
		if (!hold) {
			envHi += (aHi > envHi ? 0.05f : 0.002f) * (aHi - envHi);
			envAll += (aAll > envAll ? 0.05f : 0.002f) * (aAll - envAll);
		}
		float out[2] = {0.f, 0.f};
		for (int b = 0; b < bands; b++) {
			float x = ana[b][1].process(ana[b][0].process(m));
			float ax = std::fabs(x);
			if (!hold)
				envMod[b] += (ax > envMod[b] ? up : down) * (ax - envMod[b]);
			for (int c = 0; c < 2 && !carRest; c++) {
				float y = syn[c][b][1].process(syn[c][b][0].process(c ? cr : cl));
				float ay = std::fabs(y);
				float& e = envCar[c][b];
				e += (ay > e ? carUp : carDown) * (ay - e);
				out[c] += y * envMod[b] / (e + 0.02f);
			}
		}
		// The hiss over the bank goes with the last key's release, whoever talks (lot 21: the end of a word
		// went on hissing without its voice; a buzz stayed at -40 dB under VOWELS, clock stopped).
		const float air = car == kCarOwn || mod == kModVowels ? sib * clampf(20.f * gateEnv, 0.f, 1.f) : sib;
		// The internal S also drives the bank. Trim its parallel 7 kHz noise by 4 dB.
		const float spit = mod == kModSpeak ? 6.94f : 2.f;
		for (int c = 0; c < 2; c++)  // each side its own noise: the S is as wide as the chord
			out[c] += air * (0.5f * hiMod + spit * hpNoise[c].process(white()) * envHi * unvoiced);
		float yl = 0.6f * out[0], yr = 0.6f * out[1];
		if (keyed) {
			yl *= gateEnv;
			yr *= gateEnv;
		}
		// HUMAN: the VP-330's formant choir, on its own carrier.
		const float human = clamp01(v[P_HUMAN]);
		if (human > 0.001f && car == kCarOwn) {
			float hl = hum[0][2].step(hum[0][1].step(hum[0][0].step(ownL)));
			float hr = hum[1][2].step(hum[1][1].step(hum[1][0].step(ownR)));
			yl += human * 0.45f * hl;
			yr += human * 0.45f * hr;
		}
		const float en = clamp01(v[P_ENSEMBLE]);
		if (en > 0.001f)
			ens.step(yl, yr, en, sr);
		tl.step(yl, tg, 1.4f);
		tr.step(yr, tg, 1.4f);
		l = 10.f * ownpoly::fastTanh(outGain * tl.lp * 0.1f);
		r = 10.f * ownpoly::fastTanh(outGain * tr.lp * 0.1f);
		if (!std::isfinite(l) || !std::isfinite(r)) {
			l = r = 0.f;
			tl.reset();
			tr.reset();
			for (int b = 0; b < kMaxBands; b++) {
				ana[b][0].reset();
				ana[b][1].reset();
				for (int c = 0; c < 2; c++) {
					syn[c][b][0].reset();
					syn[c][b][1].reset();
					envCar[c][b] = 0.f;
				}
				envMod[b] = 0.f;
			}
		}
	}
	bool valueText(int id, char* out, size_t size) const {
		switch (id) {
			case P_PHRASE: return phraseText(read, iv(id), out, size);
			case P_VOWEL: {
				static const char* const n[6] = {"A", "E", "I", "O", "U", "M"};
				float x = clamp01(v[id]) * 5.f;
				int a = static_cast<int>(x + 0.5f);
				std::snprintf(out, size, "%s", n[a > 5 ? 5 : a]);
				return true;
			}
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_MOD:
				if (iv(id) > kModVowels && !modFeed.live && modFeed.cell >= 0) {
					std::snprintf(out, size, "%s", "NO SIGNL");
					return true;
				}
				return false;
			case P_CARRIER:
				if (iv(id) > kCarOwn && iv(id) < kCarNoise && !carFeed.live && carFeed.cell >= 0) {
					std::snprintf(out, size, "%s", "NO SIGNL");
					return true;
				}
				return false;
			default: return false;
		}
	}
	void gen(uint32_t seed, int role) {
		(void) role;
		rng.s = seed * 2654435761u + 0x330u;
		if (!rng.s)
			rng.s = 1;
		static const int8_t kStylePhrase[16] = {11, 13, 9, 11, 5, 4, 9, 14, 12, 2, 2, 6, 5, 4, 13, 6};
		int st = genStyle >= 0 && genStyle < 16 ? genStyle : 2;
		const bool chill = st == 0 || st == 2 || st == 3 || st == 6;
		const bool hard = st >= 8 && st <= 12;
		if (iv(P_MOD) <= kModVowels)
			v[P_MOD] = static_cast<float>(rng.uni() < (chill ? 0.6f : 0.25f) ? kModVowels : kModSpeak);
		v[P_PHRASE] = kStylePhrase[st];
		v[P_SPEED] = rng.in(0.3f, 0.65f);
		v[P_VOWEL] = rng.in(0.f, 0.85f);
		v[P_BANDS] = static_cast<float>(hard ? (rng.uni() < 0.5f ? 0 : 1) : 2 + (rng.uni() < 0.4f ? 1 : 0));
		v[P_FORMANT] = rng.in(-0.4f, 0.3f);
		v[P_SIBIL] = rng.in(0.3f, 0.7f);
		v[P_REACT] = rng.in(hard ? 0.6f : 0.35f, hard ? 0.9f : 0.65f);
		v[P_WIDTH] = rng.in(hard ? 0.15f : 0.35f, hard ? 0.4f : 0.7f);
		v[P_HUMAN] = rng.in(0.f, chill ? 0.7f : 0.3f);
		v[P_ENSEMBLE] = rng.in(chill ? 0.5f : 0.f, chill ? 0.95f : 0.5f);
		v[P_WAVE] = rng.in(0.f, hard ? 0.7f : 0.3f);
		v[P_SUB] = rng.in(0.f, 0.6f);
		v[P_CUTOFF] = rng.in(0.65f, 0.95f);
		v[P_ATTACK] = rng.in(chill ? 0.3f : 0.f, chill ? 0.65f : 0.15f);
		v[P_RELEASE] = rng.in(chill ? 0.5f : 0.2f, chill ? 0.8f : 0.45f);
		v[P_SUSTAIN] = rng.in(0.7f, 1.f);
		v[P_HOLD] = 0.f;
		if (drawLaw < 16)
			return;
		// (lot 21) law 16: the fifteen styles that had DUB's table have their own; enough bands and air
		// for the words to be understood; the filter never under the consonants.
		const int s31 = genStyle >= 0 && genStyle < kStyles ? genStyle : 2;
		const float calm = kCalm[s31];
		if (iv(P_MOD) <= kModVowels)
			v[P_MOD] = static_cast<float>(rng.uni() < 0.1f + 0.45f * calm ? kModVowels : kModSpeak);
		v[P_PHRASE] = kPhrase4[s31][static_cast<int>(rng.uni() * 3.999f)];
		v[P_SPEED] = rng.in(0.4f - 0.15f * calm, 0.65f - 0.15f * calm);
		const float n = rng.uni();
		v[P_BANDS] = static_cast<float>(n < 0.12f ? 0 : n < 0.25f ? 1 : n < 0.6f ? 2 : n < 0.88f ? 3 : 4);
		v[P_FORMANT] = rng.in(-0.4f, 0.4f);
		v[P_SIBIL] = rng.in(0.4f, 0.8f);
		v[P_REACT] = rng.in(0.5f, 0.9f) - 0.15f * calm;
		v[P_WIDTH] = rng.in(0.2f, 0.65f);
		v[P_HUMAN] = rng.in(0.f, 0.25f + 0.4f * calm);
		v[P_ENSEMBLE] = rng.in(0.5f * calm, 0.45f + 0.5f * calm);
		v[P_WAVE] = rng.uni() < 0.45f ? 0.f : rng.in(0.1f, 0.85f);
		v[P_CUTOFF] = rng.in(0.78f, 1.f);
		v[P_ATTACK] = rng.in(0.25f * calm, 0.12f + 0.5f * calm);
		v[P_RELEASE] = rng.in(0.2f + 0.3f * calm, 0.45f + 0.35f * calm);
	}
	int drawLaw = 1;
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace vocod

// =====================================================================================
// HARMO
// =====================================================================================
namespace harmo {

enum Param {
	P_FROM, P_MODE, P_DRY, P_WINDOW, P_DETUNE, P_SPREAD, P_GLIDE, P_INGAIN,
	P_PHRASE, P_SPEED, P_CUTOFF, P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_TUNE, P_LEVEL,
	P_METHOD, P_FORMANT,  // (lot 21) after them
	P_COUNT
};
constexpr int kVoices = 6;
constexpr int kRing = 16384;
enum Mode { M_SHIFT, M_TUNE };
/// (lot 21) TAPE: two taps sweeping a delay line, the way of the H910 (what it always did): the
/// whole sound goes up, mouth with it. VOICE: the periods of the voice laid again at the note's
/// own pace [K. Lent, "An efficient method for pitch shifting digitally sampled sounds",
/// Computer Music Journal 13(4), 1989; the pitch-synchronous overlap-add of Moulines and Charpentier, 1990]:
/// the mouth stays the singer's size, S and T go by as they are.
enum Method { MT_VOICE, MT_TAPE };

struct Voice {
	int key = -1;
	float vel = 1.f, phase = 0.f, ratio = 1.f;
	float fold = 1.f;  // (corr3) TUNE: the octaves brought back, 1 = none
	ownpoly::Adsr amp;
	// (lot 21) VOICE: the periods sounding, and this singer's own way.
	struct Grain {
		double at = 0.;   // where its middle was taken from, in samples since the start
		float t = 0.f, half = 0.f, step = 1.f, g = 0.f;
		double before = 0.;  // (lot 26) the middle of the period before, and its share
		float share = 0.f;
	};
	static constexpr int kGrains = 12;
	Grain grain[kGrains];
	int next = 0;
	float beat = 0.f, hz = 0.f, late = 0.f, drift = 0.f, driftTo = 0.f, airGain = 1.f;
	int wait = 0;      // samples its Decay still waits for the vowel (a short one was over before the word had begun)
	float dark = 0.f;  // (lot 21) the low half of what it sings: velocity opens the other
	float sungE = 0.f, back = 1.f;  // (lot 26) what it gives of what came in, and what is given back
};

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr const char* kFromSteps = "SPEAK|FORET|RACINE|CANOPEE|CHANT|ROSEE|BRUME|ORAGE|RECOLTE|SPORE|VOX IN";
	static constexpr const char* kModeSteps = "SHIFT|TUNE";
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"From", 0.f, 10.f, 0.f, true, core::DEV_SWITCH, kFromSteps},
		{"Mode", 0.f, 1.f, 1.f, true, core::DEV_SWITCH, kModeSteps},
		{"Dry", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Window", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"Detune", 0.f, 1.f, 0.15f, false, core::DEV_PERCENT, nullptr},
		{"Spread", 0.f, 1.f, 0.6f, false, core::DEV_PERCENT, nullptr},
		{"Glide", 0.f, 1.f, 0.2f, false, core::DEV_DIAL, nullptr},
		{"In Gain", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Phrase", 0.f, voix::kAllPhrases - 1.f, 11.f, true, core::DEV_SWITCH, voix::kPhraseStepsAll},
		{"Speed", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"Cutoff", 0.f, 1.f, 0.85f, false, core::DEV_DIAL, nullptr},
		{"Attack", 0.f, 1.f, 0.15f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.9f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
		{"Method", 0.f, 1.f, 0.f, true, core::DEV_SWITCH, "VOICE|TAPE"},
		{"Formant", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
	};
	static constexpr int stepsBefore(int id) { return id == P_PHRASE ? voix::kPhraseCount : 0; }  // (lot 21) as SPEAK
	static constexpr int kPhraseParam = P_PHRASE, kBefore16 = P_METHOD;
	static constexpr int kPages = 3;
	static constexpr const char* kPageNames[kPages] = {"HARMONY", "INPUT", "AMP"};
	static constexpr int kPageParams[kPages][8] = {
		{P_FROM, P_MODE, P_DRY, P_WINDOW, P_DETUNE, P_SPREAD, P_GLIDE, P_METHOD},
		{P_INGAIN, P_PHRASE, P_SPEED, P_CUTOFF, P_TUNE, P_LEVEL, P_FORMANT, -1},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, -1, -1, -1, -1},
	};
	static constexpr int kFirst[8] = {P_FROM, P_MODE, P_DRY, P_WINDOW, P_DETUNE, P_SPREAD, P_GLIDE, P_PHRASE};
	static constexpr int kKeep[3] = {P_TUNE, P_FROM, -1};
	static constexpr const char* kHint = "the voice to every key  FROM = who sings  TUNE = played by the keys";
	static constexpr const char* kPressWhat = "all keys: wider";
	static constexpr bool kPerVoice = false;
	static constexpr int kStripParam = P_DRY;
	static constexpr int kFactoryCount = 6;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Robot Choir", {{P_MODE, 1}, {P_PHRASE, 11}, {P_DETUNE, 0.2f}, {P_WINDOW, 0.35f}}},
		{"Tekno Chorus", {{P_MODE, 1}, {P_PHRASE, 2}, {P_GLIDE, 0.05f}}},
		{"Shift Fifths", {{P_MODE, 0}, {P_DRY, 0.6f}, {P_PHRASE, 4}}},
		{"Slow Harmony", {{P_MODE, 1}, {P_PHRASE, 9}, {P_GLIDE, 0.6f}, {P_ATTACK, 0.5f}, {P_RELEASE, 0.65f}}},
		{"Hard Tune", {{P_MODE, 1}, {P_PHRASE, 5}, {P_GLIDE, 0.f}, {P_WINDOW, 0.25f}, {P_DETUNE, 0.f}, {P_METHOD, 1}}},
		{"Wide Cloud", {{P_MODE, 0}, {P_PHRASE, 8}, {P_DETUNE, 0.6f}, {P_SPREAD, 1.f}, {P_WINDOW, 0.7f}, {P_METHOD, 1}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	int genStyle = -1;
	std::vector<float> ring;
	int w = 0;
	Voice voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	voix::Talker talker;  // FROM = SPEAK: the phrase looped, on C3
	int talkGap = 0, wordAt = -1;
	voix::Reading read;  // (lot 21) the phrases, his with them
	// (lot 21) VOICE. The line cut in two: what has a pitch (`ring`), what has none (`air`); and where
	// each period of the voice begins.
	std::vector<float> air;
	static constexpr int kMarks = 64;
	double mark[kMarks] = {}, now = 0.;
	// Another machine's: the top of each turn is looked for around where the pitch says it is (its
	// marks laid by the pitch alone slid along the wave, and the note was a buzz).
	double topAt = 0., topBest = 0.;
	float top1 = 0.f, top2 = 0.f, topLevel = 0.f, topScore = -1e9f, topC = 0.06f, turn = 367.f;
	int markN = 0, sinceNote = 1 << 20;
	float period = 367.f, tuned = 1.f, lastPh = 0.f;
	vox::Feed feed;
	bool fedNow = false;  // (v10) From reads a machine that sends something
	bool talkShot = false;  // (corr3) the word TALK asked for is being said
	float dryEnv = 0.f;     // (corr3) DRY of the engine's own voice: open with the keys
	vox::Clock clock;
	ownpoly::Svf tl, tr;
	ownpoly::Rng rng;
	// (parnote) the sources per note, a harmony a key
	ownpoly::VoiceMod vm;
	static bool noteParam(int p) { return p >= ownpoly::VP_PITCH || p == P_TUNE; }
	uint8_t gest = 0;
	float bendSemi = 0.f, pressNow = 0.f;
	int slowCount = 0;
	float aC = 0.f, dC = 0.f, sus = 0.f, rC = 0.f, tg = 0.5f, outGain = 1.f, inGain = 1.f, glideC = 1.f;
	float winSamples = 1500.f;
	// The pitch of what comes in (TUNE): AMDF on the input brought down four times.
	static constexpr int kDec = 4, kDetN = 768, kLagMin = 15, kLagMax = 300;  // (lot 21) down to 40 Hz (it was 71)
	float dec[kDetN] = {};
	int decW = 0, decCount = 0, detCount = 0;
	float decAcc = 0.f;
	float inHz = 130.81f, inLevel = 0.f;
	float inE = 0.f;  // (lot 26) the energy of what comes in
	bool voiced = false;

	Engine() : ring(static_cast<size_t>(kRing), 0.f), air(static_cast<size_t>(kRing), 0.f) {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		talker.setSampleRate(sr);
		topC = 1.f - std::exp(-6.2831853f * 500.f / sr);
	}
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	void tick(int64_t t) { clock.onTick(t); }
	void transportReset() {
		clock.tick = -1;
		wordAt = -1;
	}
	void gestures(uint8_t m) {
		uint8_t rise = static_cast<uint8_t>(m & ~gest);
		gest = m;
		if (rise & vox::SG_TALK) {
			nextWord();
			talkShot = true;
		}
		if (rise & (vox::SG_AAH | vox::SG_OOH)) {
			talker.say(voix::wordIndex((rise & vox::SG_AAH) ? "AAH" : "OOH"));
			talker.frozen = true;
		}
		talker.frozen = (m & (vox::SG_AAH | vox::SG_OOH)) != 0;
	}
	void nextWord() {
		const int p = iv(P_PHRASE), n = read.count(p, false);
		wordAt = (wordAt + 1) % (n > 0 ? n : 1);
		read.say(talker, p, wordAt, false);
	}
	void noteOn(int key, int velocity) {
		int i = alloc.take(key, [this](int k) { return voice[k].amp.stage == ownpoly::Adsr::OFF; });
		Voice& vo = voice[i];
		vm.start(i, velocity, vo.amp.stage != ownpoly::Adsr::OFF);  // (parnote)
		// (lot 21) The first key after a silence starts a word: it fell anywhere in one.
		int held = 0;
		for (int k = 0; k < kVoices; k++)
			held += k != i && alloc.held[k];
		if (held == 0 && sinceNote > static_cast<int>(0.05f * sr) && !fedNow && !talker.frozen && iv(P_METHOD) == MT_VOICE) {
			nextWord();
			talkGap = 0;
		}
		sinceNote = 0;
		vo.wait = !fedNow && iv(P_METHOD) == MT_VOICE ? static_cast<int>(0.35f * sr) : 0;
		if (vo.amp.stage == ownpoly::Adsr::OFF) {
			vo.phase = rng.uni();
			vo.beat = rng.uni();
			vo.hz = 0.f;
			vo.sungE = 0.f, vo.back = 1.f;
			vo.late = rng.uni();  // no two singers come in together
			vo.drift = vo.driftTo = 0.f;
			for (Voice::Grain& g : vo.grain)
				g.g = 0.f;
		}
		vo.fold = 1.f;
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.amp.on();
	}
	void noteOff(int key) {
		uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i))
				voice[i].amp.off();
	}
	void allOff() {
		for (int i = 0; i < kVoices; i++)
			if (alloc.held[i]) {
				alloc.held[i] = false;
				voice[i].amp.off();
			}
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	void strip(bool touch, float x) {  // (lot 0812B) Shift + strip = the bender (it did nothing)
		if (touch && x >= 0.f)
			bendSemi = canopee::stripBendSemis(x);
	}

	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	void slow() {
		aC = ownpoly::coef(seconds(v[P_ATTACK]) * 0.6f, sr);
		dC = ownpoly::coef(seconds(v[P_DECAY]), sr);
		sus = clamp01(v[P_SUSTAIN]);
		rC = ownpoly::coef(seconds(v[P_RELEASE]), sr);
		tg = ownpoly::prewarp(150.f * std::pow(120.f, clamp01(v[P_CUTOFF])), sr);
		outGain = 1.2f * clamp01(v[P_LEVEL]);
		inGain = 0.5f + 1.5f * clamp01(v[P_INGAIN]);
		winSamples = (0.02f + 0.07f * clamp01(v[P_WINDOW])) * sr;
		glideC = ownpoly::coef(0.001f + 0.3f * clamp01(v[P_GLIDE]) * clamp01(v[P_GLIDE]), sr / 16.f);
		talker.rate = 0.5f * std::pow(4.f, clamp01(v[P_SPEED]));
		talker.pitchHz = 130.81f;  // C3
		talker.buzz = 0.6f;
		talker.whisper = (gest & vox::SG_WHISPER) ? 1.f : 0.f;
		talker.shift = 1.f;
		talker.vary = 0.35f;  // (lot 21) a word said twice is not the same twice
		talker.rough = 0.15f;  // (lot 26) -20 dB of hoarseness between the harmonics, the same on every key
		const bool tune = iv(P_MODE) == M_TUNE;
		const float oct = (gest & vox::SG_OCT) ? 12.f : 0.f;
		float det = clamp01(v[P_DETUNE]) * 0.3f;  // up to 30 cents between neighbours
		vm.tick(16.f / sr);  // (parnote)
		vm.amps();
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.amp.stage == ownpoly::Adsr::OFF)
				continue;
			float semis = static_cast<float>(vo.key - 60) + oct + v[P_TUNE] + bendSemi + det * ((i & 1) ? 1.f : -1.f);
			if (vm.noteMask)  // (parnote)
				semis += vm.semis(i, P_TUNE);
			if (iv(P_METHOD) == MT_VOICE) {  // (lot 21) the note itself: every key at its pitch, no octave brought back
				if (rng.uni() < 0.0012f)
					vo.driftTo = rng.in(-1.f, 1.f);
				vo.drift += 0.002f * (vo.driftTo - vo.drift);
				semis += 1.2f * det * vo.drift;
				const float hz = clampf(tune ? noteHz(semis) : inPitch() * ownpoly::fastExp2(semis / 12.f), 20.f, 4000.f);
				vo.hz = vo.hz <= 0.f || (gest & vox::SG_ROBOT) ? hz : vo.hz * std::pow(hz / vo.hz, glideC);
			}
			float target;
			if (tune) {  // the key's pitch over what comes in (the talking voice's own, or the one found)
				float from = !fedNow ? talker.pitchHz : inHz;  // (v10) nothing on the bus: its own voice
				target = noteHz(semis) / from;
				// (corr3) Over two octaves from the voice: brought back by whole octaves
				// (every key past C5 played C5). The key alone decides (no bend, no
				// Detune), with a margin, so the octave never moves under a held note.
				const float only = noteHz(static_cast<float>(vo.key - 60) + oct) / from;
				if (only > 0.26f && only < 3.9f)
					vo.fold = 1.f;
				while (only * vo.fold > 4.3f)
					vo.fold *= 0.5f;
				while (only * vo.fold < 0.23f && vo.fold < 256.f)
					vo.fold *= 2.f;
				target = clampf(target * vo.fold, 0.2f, 5.f);
			}
			else
				target = clampf(ownpoly::fastExp2(semis / 12.f), 0.25f, 4.f);
			vo.ratio += ((gest & vox::SG_ROBOT) ? 1.f : glideC) * (target - vo.ratio);
		}
	}
	float inPitch() const { return fedNow ? sr / turn : talker.pitchHz * talker.bend; }
	/// The pitch of the input, every 128 samples (AMDF on 512 samples at a quarter of the rate).
	void detect() {
		float sum0 = 0.f;
		for (int i = 0; i < kDetN; i++)
			sum0 += std::fabs(dec[i]);
		if (sum0 < 1e-3f * kDetN) {
			voiced = false;
			return;
		}
		const float mean = sum0 / kDetN;
		float line[kDetN];  // (corr3) the oldest first: no remainder at each turn
		for (int i = 0; i < kDetN; i++)
			line[i] = dec[(decW + i) % kDetN];
		float far[kLagMax + 2];
		std::fill(far, far + kLagMax + 2, -1.f);
		auto at = [&](int L) {  // how far the line is from itself `L` later
			if (far[L] < 0.f) {
				float d = 0.f;
				for (int i = 0; i < kDetN - kLagMax; i += 2)
					d += std::fabs(line[i] - line[i + L]);
				far[L] = d / (0.5f * (kDetN - kLagMax));
			}
			return far[L];
		};
		float best = 1e30f;
		int lag = 0;
		for (int L = kLagMin; L <= kLagMax; L += L < 100 ? 1 : 2) {
			// Under 71 Hz, only what is really alike: a bass. A chord comes back too, about as slowly.
			if (at(L) < best && (L <= 170 || (at(L) < 0.15f * mean && at(L) < 0.4f * best))) {
				best = at(L);
				lag = L;
			}
		}
		for (int L : {lag - 1, lag + 1})
			if (L > kLagMin && L < kLagMax && at(L) < best) {
				best = at(L);
				lag = L;
			}
		voiced = best < 0.6f * mean && lag > 0;
		if (voiced) {
			// (lot 21) Two periods look alike as much as one: the shortest that does is the pitch. And
			// the true lowest point is between two lags (a whole lag is 20 cents at C4).
			for (int d = 4; d >= 2; d--) {
				const int L = (lag + d / 2) / d;
				if (L <= kLagMin)
					continue;
				int low = L;
				for (int k = L - 1; k <= L + 1; k++)
					low = at(k) < at(low) ? k : low;
				if (at(low) < 1.25f * best + 0.05f * mean) {
					lag = low;
					break;
				}
			}
			float off = 0.f;
			if (lag > kLagMin && lag < kLagMax) {
				// AMDF is a V at its lowest point: the cut of its two sides.
				const float a = at(lag - 1), b = at(lag), c = at(lag + 1), steep = std::max(a, c) - b;
				off = steep > 1e-9f ? clampf(0.5f * (a - c) / steep, -0.5f, 0.5f) : 0.f;
			}
			inHz = sr / (kDec * (static_cast<float>(lag) + off));
		}
	}
	float lineAt(const std::vector<float>& line, double at) const {
		const int64_t i = static_cast<int64_t>(at);
		const float f = static_cast<float>(at - static_cast<double>(i));
		const float a = line[static_cast<size_t>(i & (kRing - 1))], b = line[static_cast<size_t>((i + 1) & (kRing - 1))];
		return a + (b - a) * f;
	}
	/// (lot 21) What came in, cut in two (`pitched` 0..1), and its periods marked.
	void feedVoice(float x, bool own) {
		const float want = own ? (talker.av > 0.15f ? 1.f : 0.f) : (voiced ? 1.f : 0.f);
		tuned += (own ? 0.006f : 0.002f) * (want - tuned);
		const size_t i = static_cast<size_t>(static_cast<int64_t>(now) & (kRing - 1));
		ring[i] = x * tuned;
		air[i] = x * (1.f - tuned);
		if (own) {
			if (talker.ph < lastPh)  // (lot 26) where the turn began, between two samples: a whole one was hoarse (-28 dB)
				setMark(now - clampf(talker.ph * sr / std::max(20.f, talker.pitchHz * talker.bend), 0.f, 1.f));
			lastPh = talker.ph;
		}
		else {
			top1 += topC * (x - top1);
			top2 += topC * (top1 - top2);
			topLevel += 0.0005f * (std::fabs(top2) - topLevel);
			const float T = clampf(sr / inHz, 16.f, 2400.f), since = static_cast<float>(now - topAt);
			if (since > 4.f * T) {  // nothing lately
				setMark(topAt = now);
				topScore = -1e9f;
			}
			else if (since >= 0.75f * T) {
				const float score = top2 - 0.6f * topLevel * std::fabs(since - T) / (0.25f * T);
				if (score > topScore) {
					topScore = score;
					topBest = now;
				}
				if (since >= 1.25f * T) {
					// The turns themselves say the pitch better than the lags do: their mean.
					const float dt = static_cast<float>(topBest - topAt);
					if (std::fabs(turn - T) > 0.03f * T)
						turn = T;
					if (std::fabs(dt - T) < 0.06f * T)
						turn += 0.12f * (dt - turn);
					setMark(topAt = topBest);
					topScore = -1e9f;
				}
			}
			period = T;
		}
		now += 1.;
		w = static_cast<int>(static_cast<int64_t>(now) & (kRing - 1));
	}
	void setMark(double at) {
		const double last = mark[(markN + kMarks - 1) % kMarks];
		if (at - last > 16. && at - last < 2400.)
			period = static_cast<float>(at - last);
		mark[markN] = at;
		markN = (markN + 1) % kMarks;
	}
	/// (lot 21) One singer: two periods of the voice, windowed, laid at the pace of its note.
	float sing(Voice& vo, bool own, bool frozen, float formant) {
		const float late = vo.late * (0.004f + 0.022f * clamp01(v[P_DETUNE] + 0.5f * clamp01(v[P_SPREAD]))) * sr;
		vo.beat += vo.hz / sr;
		if (vo.beat >= 1.f) {
			vo.beat -= std::floor(vo.beat);
			const float T = sr / std::max(20.f, vo.hz);
			// Two periods each way as they came; at most five sound at once.
			const float half = std::min(period / formant, 2.5f * T);
			Voice::Grain& g = vo.grain[vo.next];
			vo.next = (vo.next + 1) % Voice::kGrains;
			const double newest = now - 2. - static_cast<double>(half * formant) - (frozen ? 0. : static_cast<double>(late));
			int k = (markN + kMarks - 1) % kMarks, back = 0;
			while (back < kMarks - 2 && mark[k] > newest) {
				k = (k + kMarks - 1) % kMarks;
				back++;
			}
			if (frozen)  // the line stands still: any of its last periods, never the same twice
				k = (k + kMarks - static_cast<int>(rng.uni() * 5.99f)) % kMarks;
			if (mark[k] > now - static_cast<double>(kRing) + 4800. && mark[k] <= newest) {
				g.at = mark[k];
				g.half = half;
				g.step = formant;
				g.t = vo.beat * sr / std::max(20.f, vo.hz);  // it began between two samples
				// Over 400 Hz the partials step past the first formant: what is lost there is given back.
				const float high = 1.f + 0.7f * clampf((vo.hz - 400.f) / 300.f, 0.f, 1.f);
				g.g = 0.9f * high * std::sqrt(T / std::max(1.f, period)) * std::sqrt(std::min(1.f, period / (formant * half)));
				// (lot 26) A period taken twice, or left out, at each turn the note gains on the voice was a
				// flutter at the difference of the two pitches (27 Hz at note 44, 34 Hz at 52: -20 dB
				// between the harmonics). The period sung is between the last two, as far as time is.
				g.share = 0.f;
				if (!frozen && period < 0.0125f * sr) {
					const double prev = mark[(k + kMarks - 1) % kMarks];
					const double step = mark[k] - prev;
					if (back < kMarks - 3 && step > 16. && step < 1.6 * static_cast<double>(period)) {
						g.before = prev;
						g.share = 1.f - clampf(static_cast<float>((newest - mark[k]) / step), 0.f, 1.f);
					}
				}
			}
		}
		float y = 0.f;
		for (Voice::Grain& g : vo.grain) {
			if (g.g <= 0.f)
				continue;
			const float u = g.t / g.half;  // 0 .. 2
			if (u >= 2.f) {
				g.g = 0.f;
				continue;
			}
			const double off = static_cast<double>((g.t - g.half) * g.step);
			float s = lineAt(ring, g.at + off);
			if (g.share > 0.f)
				s += g.share * (lineAt(ring, g.before + off) - s);
			y += g.g * ownpoly::sin01(0.25f * u) * ownpoly::sin01(0.25f * u) * s;
			g.t += 1.f;
		}
		return own && !frozen ? y + vo.airGain * lineAt(air, now - 2. - static_cast<double>(period + late)) : y;
	}
	int sounding = 1;
	float readRing(const std::vector<float>& line, float d) const {
		float rp = static_cast<float>(w) - d;
		while (rp < 0.f)
			rp += kRing;
		int i = static_cast<int>(rp);
		float f = rp - i;
		return line[static_cast<size_t>(i & (kRing - 1))] + (line[static_cast<size_t>((i + 1) & (kRing - 1))] - line[static_cast<size_t>(i & (kRing - 1))]) * f;
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		pressNow += 0.002f * (p.most - pressNow);
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
		}
		clock.sample();
		const bool fresh = clock.take();
		// What comes in.
		// (v10) From names a machine that sends nothing (none in the rack, or
		// silent): the Harmonizer sings its own phrase, as on SPEAK. v8: one click of
		// From on SOURCE's Note page cut the sound (HARD TECHNO, three silences in
		// a set). The screen still says NO SIGNL.
		const int fromAsked = iv(P_FROM);
		float fa = 0.f, fb = 0.f;
		const bool frozen = (gest & vox::SG_FREEZE) != 0;
		const bool fed = fromAsked != 0 && feed.read(fromAsked, fa, fb);
		if (!frozen)  // (corr3) FREEZE holds what came in, so its pitch too
			fedNow = fed;
		const int from = fedNow ? fromAsked : 0;
		float x = 0.f;
		if (from == 0) {
			// The phrase looped: a word, a breath, the next (on Core's 1/8 when it runs).
			if (!talker.busy()) {
				bool go = clock.tick >= 0 ? (fresh && clock.tick % 12 == 0) : (++talkGap > static_cast<int>(0.15f * sr));
				if (go) {
					nextWord();
					talkGap = 0;
				}
			}
			if ((gest & vox::SG_STUTTER) && fresh && clock.tick % 6 == 0 && talker.word >= 0)
				talker.again();
			x = 3.5f * talker.next();
		}
		else {
			x = 0.5f * (fa + fb) * inGain;
		}
		inLevel += 0.001f * (std::fabs(x) - inLevel);
		sinceNote++;
		const float loudC = 12.f / sr;  // (lot 26) 80 ms
		inE += loudC * (x * x - inE);
		const bool byVoice = iv(P_METHOD) == MT_VOICE;
		if (!frozen) {
			if (byVoice)
				feedVoice(x, from == 0);
			else {
				ring[static_cast<size_t>(w)] = x;
				air[static_cast<size_t>(w)] = 0.f;
				now += 1.;
				w = static_cast<int>(static_cast<int64_t>(now) & (kRing - 1));
				tuned = 1.f;
			}
		}
		if (from != 0 && !frozen && (byVoice || iv(P_MODE) == M_TUNE)) {
			decAcc += x;
			if (++decCount >= kDec) {
				dec[decW] = decAcc / kDec;
				decW = (decW + 1) % kDetN;
				decAcc = 0.f;
				decCount = 0;
				if (++detCount >= 32) {
					detCount = 0;
					detect();
				}
			}
		}
		// The voices: two taps of the line a voice, sweeping in opposite phase.
		const float W = winSamples;
		const float spread = clamp01(v[P_SPREAD] + 0.3f * pressNow);
		const float still = frozen ? 0.f : 1.f;  // (corr3) FREEZE: the line stands still, the tap alone moves
		float sl = 0.f, sr2 = 0.f, keys = 0.f;
		const float formant = std::exp2(0.6f * clampf(v[P_FORMANT], -1.f, 1.f));
		const float bright = 1.f - std::exp(-6.2831853f * 900.f / sr);
		const int late = static_cast<int>(0.03f * sr);
		const float alone = 1.f / std::sqrt(static_cast<float>(std::max(1, sounding)));
		int sound = 0;
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.amp.stage == ownpoly::Adsr::OFF)
				continue;
			if (vo.wait > 0) {
				vo.wait--;
				if (vo.wait > late && tuned > 0.6f && talker.av > 0.3f)
					vo.wait = late;  // sung: what is left is what it takes to come out
			}
			float e = vo.amp.next(aC, vo.wait > 0 ? 0.f : dC, sus, rC);
			if (vo.amp.stage == ownpoly::Adsr::OFF) {
				alloc.held[i] = false;
				continue;
			}
			keys = e > keys ? e : keys;
			sound++;
			float y = 0.f;
			if (byVoice) {
				vo.airGain += 0.001f * (alone - vo.airGain);
				y = sing(vo, from == 0, frozen, formant);
				if (from != 0 && !frozen) {
					// (lot 26) A bass sung far over itself leaves its strong partials under the note (a saw of
					// 55 Hz at G4: 8 dB under TAPE): each singer as loud as what comes in, +10 dB at most.
					vo.sungE += loudC * (y * y - vo.sungE);
					if (inE > 1e-4f && tuned > 0.5f) {
						const float want = clampf(std::sqrt(inE / std::max(vo.sungE, 1e-6f)), 1.f, 3.2f);
						vo.back += loudC * (want - vo.back);
					}
					y *= vo.back;
				}
			}
			if (!byVoice || from != 0) {  // TAPE; and what a machine sends without a pitch (a chord, a drum)
				const std::vector<float>& line = byVoice ? air : ring;
				vo.phase += (still - vo.ratio) / W;
				vo.phase -= std::floor(vo.phase);
				float p1 = vo.phase, p2 = vo.phase + 0.5f;
				p2 -= std::floor(p2);
				float g1 = 0.5f - 0.5f * std::cos(6.2831853f * p1);
				float g2 = 0.5f - 0.5f * std::cos(6.2831853f * p2);
				y += g1 * readRing(line, 8.f + p1 * W) + g2 * readRing(line, 8.f + p2 * W);
			}
			float pan = spread * (static_cast<float>(i % 3) - 1.f) * ((i & 1) ? -1.f : 1.f);
			// (lot 21) A key struck harder is brighter (as before at 100 of 127).
			vo.dark += bright * (y - vo.dark);
			y += clampf(1.6f * (vo.vel - 0.787f), -0.85f, 0.5f) * (y - vo.dark);
			float g = e * (0.6f + 0.4f * vo.vel);
			if (vm.ampOn)
				g *= vm.amp(i);  // (parnote)
			pan = vm.pan(i, pan);
			sl += y * g * (1.f - 0.5f * pan);
			sr2 += y * g * (1.f + 0.5f * pan);
		}
		sounding = sound;
		float dry = clamp01(v[P_DRY]);
		// (corr3) Its own phrase loops for ever: DRY lets it by with the keys, and
		// under AAH, OOH and TALK. A machine of From goes by as it comes.
		talkShot = talkShot && talker.busy();
		dryEnv += 0.005f * ((talkShot || (gest & (vox::SG_AAH | vox::SG_OOH)) ? 1.f : keys) - dryEnv);
		if (from == 0)
			dry *= dryEnv;
		sl = 0.32f * (sl + dry * x);
		sr2 = 0.32f * (sr2 + dry * x);
		tl.step(sl, tg, 1.4f);
		tr.step(sr2, tg, 1.4f);
		l = 10.f * ownpoly::fastTanh(outGain * tl.lp * 0.1f);
		r = 10.f * ownpoly::fastTanh(outGain * tr.lp * 0.1f);
		if (!std::isfinite(l) || !std::isfinite(r)) {
			l = r = 0.f;
			tl.reset();
			tr.reset();
		}
	}
	bool valueText(int id, char* out, size_t size) const {
		switch (id) {
			case P_PHRASE: return phraseText(read, iv(id), out, size);
			case P_WINDOW: std::snprintf(out, size, "%.0fms", static_cast<double>(20.f + 70.f * clamp01(v[id]))); return true;
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_FROM:
				if (iv(id) > 0 && !feed.live && feed.cell >= 0) {
					std::snprintf(out, size, "%s", "NO SIGNL");
					return true;
				}
				return false;
			default: return false;
		}
	}
	void gen(uint32_t seed, int role) {
		(void) role;
		rng.s = seed * 2654435761u + 0xA2A0u;
		if (!rng.s)
			rng.s = 1;
		static const int8_t kStylePhrase[16] = {11, 12, 9, 11, 5, 4, 9, 14, 12, 2, 2, 6, 5, 4, 13, 6};
		int st = genStyle >= 0 && genStyle < 16 ? genStyle : 2;
		const bool chill = st == 0 || st == 2 || st == 3 || st == 6;
		v[P_MODE] = static_cast<float>(rng.uni() < 0.75f ? M_TUNE : M_SHIFT);
		v[P_PHRASE] = kStylePhrase[st];
		v[P_SPEED] = rng.in(0.3f, 0.6f);
		v[P_DRY] = v[P_MODE] < 0.5f ? rng.in(0.3f, 0.7f) : rng.in(0.f, 0.2f);
		v[P_WINDOW] = rng.in(0.25f, 0.6f);
		v[P_DETUNE] = rng.in(0.f, chill ? 0.5f : 0.25f);
		v[P_SPREAD] = rng.in(0.4f, 1.f);
		v[P_GLIDE] = rng.in(0.f, chill ? 0.6f : 0.2f);
		v[P_CUTOFF] = rng.in(0.7f, 0.95f);
		v[P_ATTACK] = rng.in(chill ? 0.25f : 0.f, chill ? 0.55f : 0.15f);
		v[P_RELEASE] = rng.in(0.3f, chill ? 0.7f : 0.45f);
		if (drawLaw < 16)
			return;
		// (lot 21) law 16: a table a style, and the two methods.
		const int s31 = genStyle >= 0 && genStyle < kStyles ? genStyle : 2;
		const float calm = kCalm[s31];
		v[P_PHRASE] = kPhrase4[s31][static_cast<int>(rng.uni() * 3.999f)];
		v[P_SPEED] = rng.in(0.4f - 0.15f * calm, 0.62f - 0.15f * calm);
		v[P_METHOD] = static_cast<float>(rng.uni() < 0.8f ? MT_VOICE : MT_TAPE);
		v[P_FORMANT] = rng.uni() < 0.4f ? 0.f : rng.in(-0.6f, 0.6f);
		v[P_DETUNE] = rng.in(0.05f, 0.25f + 0.35f * calm);
		v[P_GLIDE] = rng.in(0.f, 0.15f + 0.45f * calm);
		v[P_CUTOFF] = rng.in(0.78f, 1.f);
		v[P_ATTACK] = rng.in(0.2f * calm, 0.12f + 0.4f * calm);
		v[P_RELEASE] = rng.in(0.25f + 0.1f * calm, 0.45f + 0.3f * calm);
	}
	int drawLaw = 1;
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace harmo

}  // namespace srcvox

namespace canopee {
struct SpeakHost : GestHost<srcvox::speak::Engine> {
	explicit SpeakHost(int id) : GestHost<srcvox::speak::Engine>(id) {}
	void hush(bool all) override { e.hush(all); }
	// (lot 19) The added Decay and Sustain.
	int envTick = 0;
	void envRun(int samples) { envHand(e.own, envOf(ENV_DECAY), sampleRate, samples); }
	void noteOn(int n, int velocity) override {
		envRun(0);
		GestHost<srcvox::speak::Engine>::noteOn(n, velocity);
	}
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		if (--envTick <= 0) {
			envTick = 16;
			envRun(16);
		}
		GestHost<srcvox::speak::Engine>::process(c, p, l, r);
	}
};
using VocoderHost = GestHost<srcvox::vocod::Engine>;
using HarmoHost = GestHost<srcvox::harmo::Engine>;
inline std::unique_ptr<Host> makeSpeakHost(int id) { return std::make_unique<SpeakHost>(id); }
inline std::unique_ptr<Host> makeVocoderHost(int id) { return std::make_unique<VocoderHost>(id); }
inline std::unique_ptr<Host> makeHarmoHost(int id) { return std::make_unique<HarmoHost>(id); }
}  // namespace canopee
