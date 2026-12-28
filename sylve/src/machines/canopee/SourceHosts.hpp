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
#include "../moteurs/Lpc.hpp"  // (lot 2512, circuits) the chips of SPEAK
#include "../moteurs/Sam.hpp"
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
	P_COUNT
};
constexpr int kVoices = 4;
enum Mode { M_WORD, M_LOOP, M_ONE };
/// (lot 2512, circuits) CHIP: who says the words. FORMANT, the talker of before (to
/// the bit); SPELL, the same words by linear prediction; MOUTH, by three waves and
/// four bits. BEND upsets the last two.
enum Chip { C_FORMANT, C_SPELL, C_MOUTH, C_COUNT };
constexpr const char* kChipSteps = "FORMANT|SPELL|MOUTH";
struct Teller : voix::Talker {
	moteurs::lpc::Speaker spell;
	moteurs::sam::Speaker mouth;
	int chip = C_FORMANT;
	float bend = 0.f;
	void setSampleRate(float s) {
		Talker::setSampleRate(s);
		spell.setSampleRate(s);
		mouth.setSampleRate(s);
	}
	void say(int w) {
		Talker::say(w);
		if (chip == C_SPELL)
			spell.say(w);
		else if (chip == C_MOUTH)
			mouth.say(w);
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
		t.pitchHz = pitchHz;
		t.rate = rate;
		t.shift = shift;
		t.buzz = buzz;
		t.whisper = whisper;
		t.frozen = frozen;
		t.bend = bend;
		return t.next();
	}
	float next() { return chip == C_SPELL ? told(spell) : chip == C_MOUTH ? told(mouth) : Talker::next(); }
};

struct Voice {
	Teller t;
	int key = -1;
	bool gate = false, active = false;
	float env = 0.f, vel = 1.f, pitch = 0.f;
	int loopWait = 0;
	uint32_t onset = 0;  // (corr3) the attack that started it (STUTTER)
	bool cut = false;    // (corr3) let go by Stop or PANIC (hush)
};

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr const char* kModeSteps = "WORD|LOOP|ONE";
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Phrase", 0.f, 15.f, 2.f, true, core::DEV_SWITCH, voix::kPhraseSteps},
		{"Mode", 0.f, 2.f, 0.f, true, core::DEV_SWITCH, kModeSteps},
		{"Word", 1.f, 8.f, 1.f, true, core::DEV_NUMBER, nullptr},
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
	};
	static constexpr int kPages = 3;
	static constexpr const char* kPageNames[kPages] = {"WORDS", "VOICE", "TOY"};
	static constexpr int kPageParams[kPages][8] = {
		{P_PHRASE, P_MODE, P_WORD, P_SPEED, P_INFLECT, P_OCTAVE, P_GLIDE, -1},
		{P_FORMANT, P_BUZZ, P_WHISPER, P_ATTACK, P_RELEASE, P_TUNE, P_LEVEL, -1},
		{P_LOFI, P_BITS, P_TONE, P_CHIP, P_BEND, -1, -1, -1},
	};
	static constexpr int kFirst[8] = {P_PHRASE, P_MODE, P_SPEED, P_INFLECT, P_FORMANT, P_LOFI, P_BITS, P_OCTAVE};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "a word a key  PHRASE = the words  strip = FORMANT  LO-FI BITS = the toy";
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
		return p == ownpoly::VP_PITCH || p == ownpoly::VP_GAIN || p == P_TUNE || p == P_LEVEL || p == P_FORMANT || p == P_BUZZ || p == P_WHISPER || p == P_INFLECT;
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
			vo.t.setSampleRate(sr);
	}
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	void tick(int64_t t) { clock.onTick(t); }
	void transportReset() {
		clock.tick = -1;
		words.at = -1;
	}
	int phraseWords() const { return voix::Dictionary::get().wordCount[iv(P_PHRASE)]; }
	int wordOf(int k) const {
		const voix::Dictionary& d = voix::Dictionary::get();
		int p = iv(P_PHRASE);
		int n = d.wordCount[p];
		return n > 0 ? d.words[p][((k % n) + n) % n] : 0;
	}
	void sayNext(Voice& vo, bool sameOnset) {
		vo.cut = false;
		vo.t.chip = iv(P_CHIP);  // (corr3) TALK with no key too: the word goes to the chip that will say it
		if (gest & (vox::SG_AAH | vox::SG_OOH)) {  // (corr3) a key played under the pad: its vowel too
			vo.t.say(voix::wordIndex((gest & vox::SG_AAH) ? "AAH" : "OOH"));
			vo.t.frozen = true;
			return;
		}
		int n = phraseWords();
		int k = iv(P_MODE) == M_ONE ? iv(P_WORD) - 1 : words.next(n, sameOnset);
		vo.t.say(wordOf(k));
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
	void slow() {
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
			vo.t.bend = clamp01(v[P_BEND]);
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
			slow();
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
				vo.t.say(vo.t.word);
			}
			bool open = !vo.cut && (vo.gate || vo.t.busy());
			vo.env += (open ? aC : rC) * ((open ? 1.f : 0.f) - vo.env);
			if (!open && vo.env < 1e-4f) {
				vo.active = false;
				vo.t.silence();
				continue;
			}
			float press = vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f;
			float y = vo.t.next() * vo.env * (0.55f + 0.45f * vo.vel) * (1.f + 0.4f * press);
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
			case P_WORD: {
				if (iv(P_MODE) != M_ONE) {  // (v10) Word is Mode ONE's: the phrase says the others
					std::snprintf(out, size, "--");
					return true;
				}
				std::snprintf(out, size, "%s", voix::kWords[wordOf(iv(id) - 1)].word);
				return true;
			}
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
	}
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
		{"Phrase", 0.f, 15.f, 2.f, true, core::DEV_SWITCH, voix::kPhraseSteps},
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
	housefx::VocBp hpMod, hpNoise;
	float envHi = 0.f, envAll = 0.f;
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
		hpNoise.set(7000.f, 0.7f, sr);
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
	int wordOf(int k) const {
		const voix::Dictionary& d = voix::Dictionary::get();
		int p = iv(P_PHRASE);
		int n = d.wordCount[p];
		return n > 0 ? d.words[p][((k % n) + n) % n] : 0;
	}
	void sayNext(bool same) {
		if (gest & (vox::SG_AAH | vox::SG_OOH)) {  // (corr3) a key played under the pad: its vowel too
			talker.say(voix::wordIndex((gest & vox::SG_AAH) ? "AAH" : "OOH"));
			talker.frozen = true;
			return;
		}
		const voix::Dictionary& d = voix::Dictionary::get();
		talker.say(wordOf(words.next(d.wordCount[iv(P_PHRASE)], same)));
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
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.amp.on();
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
		down = ownpoly::coef(0.25f * std::pow(0.012f / 0.25f, react), sr);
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
	}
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
				float s = 2.f * vo.ph[k] - 1.f;
				float pw = 0.5f - 0.4f * wave;
				float pulse = vo.ph[k] < pw ? 1.f : -1.f;
				y[k] = k < 2 ? s * (1.f - wave) + pulse * wave : (vo.ph[k] < 0.5f ? 1.f : -1.f);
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
			talker.say(talker.word);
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
		float sib = clamp01(v[P_SIBIL] + 0.3f * pressNow);
		// VOWELS never stops talking: its hiss goes with the last key's release (a buzz stayed at -40 dB, clock stopped).
		if (mod == kModVowels)
			sib *= clampf(20.f * gateEnv, 0.f, 1.f);
		float unvoiced = envAll > 1e-4f ? clampf(envHi / envAll * 2.5f, 0.f, 1.f) : 0.f;
		float hiss = hpNoise.process(white());
		for (int c = 0; c < 2; c++)
			out[c] += sib * (0.5f * hiMod + 2.f * hiss * envHi * unvoiced);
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
	}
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
	P_COUNT
};
constexpr int kVoices = 6;
constexpr int kRing = 16384;
enum Mode { M_SHIFT, M_TUNE };

struct Voice {
	int key = -1;
	float vel = 1.f, phase = 0.f, ratio = 1.f;
	float fold = 1.f;  // (corr3) TUNE: the octaves brought back, 1 = none
	ownpoly::Adsr amp;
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
		{"Phrase", 0.f, 15.f, 11.f, true, core::DEV_SWITCH, voix::kPhraseSteps},
		{"Speed", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"Cutoff", 0.f, 1.f, 0.85f, false, core::DEV_DIAL, nullptr},
		{"Attack", 0.f, 1.f, 0.15f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.9f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 3;
	static constexpr const char* kPageNames[kPages] = {"HARMONY", "INPUT", "AMP"};
	static constexpr int kPageParams[kPages][8] = {
		{P_FROM, P_MODE, P_DRY, P_WINDOW, P_DETUNE, P_SPREAD, P_GLIDE, -1},
		{P_INGAIN, P_PHRASE, P_SPEED, P_CUTOFF, P_TUNE, P_LEVEL, -1, -1},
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
		{"Hard Tune", {{P_MODE, 1}, {P_PHRASE, 5}, {P_GLIDE, 0.f}, {P_WINDOW, 0.25f}, {P_DETUNE, 0.f}}},
		{"Wide Cloud", {{P_MODE, 0}, {P_PHRASE, 8}, {P_DETUNE, 0.6f}, {P_SPREAD, 1.f}, {P_WINDOW, 0.7f}}},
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
	static constexpr int kDec = 4, kDetN = 512, kLagMin = 15, kLagMax = 170;
	float dec[kDetN] = {};
	int decW = 0, decCount = 0, detCount = 0;
	float decAcc = 0.f;
	float inHz = 130.81f, inLevel = 0.f;
	bool voiced = false;

	Engine() : ring(static_cast<size_t>(kRing), 0.f) {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		talker.setSampleRate(sr);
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
		const voix::Dictionary& d = voix::Dictionary::get();
		int p = iv(P_PHRASE), n = d.wordCount[p];
		wordAt = (wordAt + 1) % (n > 0 ? n : 1);
		talker.say(n > 0 ? d.words[p][wordAt] : 0);
	}
	void noteOn(int key, int velocity) {
		int i = alloc.take(key, [this](int k) { return voice[k].amp.stage == ownpoly::Adsr::OFF; });
		Voice& vo = voice[i];
		vm.start(i, velocity, vo.amp.stage != ownpoly::Adsr::OFF);  // (parnote)
		if (vo.amp.stage == ownpoly::Adsr::OFF)
			vo.phase = rng.uni();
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
	/// The pitch of the input, every 128 samples (AMDF on 512 samples at a quarter of the rate).
	void detect() {
		float best = 1e30f;
		int lag = 0;
		float sum0 = 0.f;
		for (int i = 0; i < kDetN; i++)
			sum0 += std::fabs(dec[i]);
		if (sum0 < 1e-3f * kDetN) {
			voiced = false;
			return;
		}
		float line[kDetN];  // (corr3) the oldest first: no remainder at each turn
		for (int i = 0; i < kDetN; i++)
			line[i] = dec[(decW + i) % kDetN];
		for (int L = kLagMin; L <= kLagMax; L++) {
			float s = 0.f;
			for (int i = 0; i < kDetN - kLagMax; i += 2)
				s += std::fabs(line[i] - line[i + L]);
			if (s < best) {
				best = s;
				lag = L;
			}
		}
		float norm = best / (0.5f * sum0 * (kDetN - kLagMax) / kDetN + 1e-9f);
		voiced = norm < 0.6f && lag > 0;
		if (voiced)
			inHz = sr / static_cast<float>(kDec * lag);
	}
	float readRing(float d) const {
		float rp = static_cast<float>(w) - d;
		while (rp < 0.f)
			rp += kRing;
		int i = static_cast<int>(rp);
		float f = rp - i;
		return ring[static_cast<size_t>(i & (kRing - 1))] + (ring[static_cast<size_t>((i + 1) & (kRing - 1))] - ring[static_cast<size_t>(i & (kRing - 1))]) * f;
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
				talker.say(talker.word);
			x = 3.5f * talker.next();
		}
		else {
			x = 0.5f * (fa + fb) * inGain;
		}
		inLevel += 0.001f * (std::fabs(x) - inLevel);
		if (!frozen) {
			ring[static_cast<size_t>(w)] = x;
			w = (w + 1) & (kRing - 1);
		}
		if (from != 0 && !frozen && iv(P_MODE) == M_TUNE) {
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
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.amp.stage == ownpoly::Adsr::OFF)
				continue;
			float e = vo.amp.next(aC, dC, sus, rC);
			if (vo.amp.stage == ownpoly::Adsr::OFF) {
				alloc.held[i] = false;
				continue;
			}
			keys = e > keys ? e : keys;
			vo.phase += (still - vo.ratio) / W;
			vo.phase -= std::floor(vo.phase);
			float p1 = vo.phase, p2 = vo.phase + 0.5f;
			p2 -= std::floor(p2);
			float g1 = 0.5f - 0.5f * std::cos(6.2831853f * p1);
			float g2 = 0.5f - 0.5f * std::cos(6.2831853f * p2);
			float y = g1 * readRing(8.f + p1 * W) + g2 * readRing(8.f + p2 * W);
			float pan = spread * (static_cast<float>(i % 3) - 1.f) * ((i & 1) ? -1.f : 1.f);
			float g = e * (0.6f + 0.4f * vo.vel);
			if (vm.ampOn)
				g *= vm.amp(i);  // (parnote)
			pan = vm.pan(i, pan);
			sl += y * g * (1.f - 0.5f * pan);
			sr2 += y * g * (1.f + 0.5f * pan);
		}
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
	}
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
