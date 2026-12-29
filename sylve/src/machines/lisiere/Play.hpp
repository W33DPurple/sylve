#pragma once
// LISIERE, what the hands do over the four sounds: the PLAY page (a DJ filter,
// a space, a drive, the density, the length, the brightness, the tails, the
// octave: the four tracks at once), the solos, an arpeggiator a track, the
// chain of the scenes. The sounds kept in the scenes never move for it.
// At its defaults nothing of this file touches a sample. Pure C++17, nothing
// allocated after construction.
#include "../../core/ArpEngine.hpp"
#include "../../core/SceneChain.hpp"
#include "../SpaceDetail.hpp"
#include "../onde/Onde.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>

namespace lisiere {

constexpr int kPlayTracks = 4;
enum PlayKnob { PK_FILTER, PK_SPACE, PK_DRIVE, PK_DENSITY, PK_LENGTH, PK_BRIGHT, PK_TAIL, PK_OCTAVE, PK_COUNT };
constexpr const char* kPlayNames[PK_COUNT] = {"Filter", "Space", "Drive", "Density", "Length", "Bright", "Tail", "Octave"};
constexpr const char* kPlayKeys[PK_COUNT] = {"PLAY_FILTER", "PLAY_SPACE", "PLAY_DRIVE", "PLAY_DENSITY", "PLAY_LENGTH", "PLAY_BRIGHT", "PLAY_TAIL", "PLAY_OCTAVE"};
constexpr float kPlayLo[PK_COUNT] = {-1.f, 0.f, 0.f, -1.f, -1.f, -1.f, -1.f, -2.f};
constexpr float kPlayHi[PK_COUNT] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 2.f};

/// A chord under one finger: degrees of the mood over the key (0 = the end).
constexpr int kChords = 7, kChordNotes = 4;
constexpr const char* kChordNames[kChords] = {"off", "5th", "Triad", "7th", "Sus 4", "9th", "Octave"};
constexpr int kChordDegrees[kChords][3] = {{0, 0, 0}, {4, 0, 0}, {2, 4, 0}, {2, 4, 6}, {3, 4, 0}, {2, 4, 8}, {7, 0, 0}};

constexpr int kPlayScenes = 32;  // (corrlis) one per scene of the rack, as the other machines
/// The arpeggiator, the chord of a track and the chain: what Undo takes back with a scene.
struct PlaySet {
	arp::ArpSettings arp[kPlayTracks];
	uint8_t chord[kPlayTracks] = {};
	uint8_t recv = 0;  // (souris) Play::recv
	core::ChainLink chain[kPlayScenes];
	float v[PK_COUNT] = {};
};

struct Play {
	float v[PK_COUNT] = {};    // the page
	float mod[PK_COUNT] = {};  // the jacks and the routes on it
	float now[PK_COUNT] = {};  // as it plays: both, ENERGY, a transition
	float energy = 0.f;        // the rack's, -1..1
	bool fill = false, rackFill = false;
	uint8_t solo = 0, soloWait = 0;
	bool halted = false;       // the sequences stopped from Session, the clock runs
	bool deaf = false;         // no new note (Core's NOTES OFF, a FREEZE)
	int trans = 0, transTicks = 0;
	float transAt = 0.f;
	bool transCut = false;
	arp::Arp arp[kPlayTracks];
	uint8_t chord[kPlayTracks] = {};
	uint8_t recv = 0;  // (souris) the notes of another machine play track 1-4; 0 = the track shown
	bool seqKey[kPlayTracks][128] = {};  // keys the sequence gave to the arpeggiator
	core::SceneChain<kPlayScenes> chain;
	float swing = 0.f;
	// the last note of each track, and of all: CV OUT, the routes, the echoes of DENSITY
	int lastKey[kPlayTracks] = {60, 60, 60, 60}, lastVel[kPlayTracks] = {};
	int lastTrack = 0;
	uint32_t noteN = 0;
	int seqLast[kPlayTracks] = {-1, -1, -1, -1};
	int seqVel[kPlayTracks] = {};
	bool dropped[kPlayTracks] = {}, empty[kPlayTracks] = {};

	// --- a setting a jack or a route moves: what it adds on the engine -------------------------
	static constexpr int kMoved = 40;
	struct Moved {
		int8_t t = 0;
		int16_t p = 0;
		float d = 0.f;
	};
	Moved moved[kMoved];
	int movedN = 0;
	float volAdd[kPlayTracks] = {}, panAdd[kPlayTracks] = {};
	float movedBy(int t, int p) const {
		for (int i = 0; i < movedN; i++)
			if (moved[i].t == t && moved[i].p == p)
				return moved[i].d;
		return 0.f;
	}
	bool extras(int t) const {
		if (now[PK_BRIGHT] != 0.f || now[PK_TAIL] != 0.f)
			return true;
		for (int i = 0; i < movedN; i++)
			if (moved[i].t == t)
				return true;
		return false;
	}
	static float held(int p, float x) {
		const onde::ParamDef& d = onde::params()[p];
		return x < d.lo ? d.lo : (x > d.hi ? d.hi : x);
	}
	/// Bright and Tail on ONDE's setting `p` at `x`, `e` the settings that play (their filters).
	/// (corrlis) Bright moves the cutoff of a low-pass alone: a high-pass or a band-pass pushed up
	/// loses its sound (darker both ways), a comb is a pitch, FORMANT a vowel. To the right, no
	/// further than 3.6 kHz and less with RESO: the peak sent over what the sound holds was the
	/// brightness lost (measured). The tilt of process() brightens and darkens every sound.
	float leaned(const float* e, int p, float x) const {
		if (now[PK_BRIGHT] != 0.f)
			for (int f = 0; f < 2; f++)
				if (p == onde::filtP(f, onde::FP_CUTOFF)) {
					if (!atelier::genset::lowpass(e, f))
						return x;
					const float b = now[PK_BRIGHT], reso = std::max(0.f, 1.f - 1.5f * e[onde::filtP(f, onde::FP_RESO)]);
					return held(p, x + b * (b < 0.f ? 0.4f : reso * std::min(0.4f, std::max(0.f, 0.75f - x))));
				}
		if (now[PK_TAIL] != 0.f && p == onde::envP(0, 3))
			return held(p, x + 0.5f * now[PK_TAIL]);
		return x;
	}
	/// ... on the settings `e` of track `t`, then the jacks.
	void onto(int t, float* e) const {
		if (now[PK_BRIGHT] != 0.f)
			for (int f = 0; f < 2; f++)
				e[onde::filtP(f, onde::FP_CUTOFF)] = leaned(e, onde::filtP(f, onde::FP_CUTOFF), e[onde::filtP(f, onde::FP_CUTOFF)]);
		if (now[PK_TAIL] != 0.f)
			e[onde::envP(0, 3)] = leaned(e, onde::envP(0, 3), e[onde::envP(0, 3)]);
		for (int i = 0; i < movedN; i++)
			if (moved[i].t == t)
				e[moved[i].p] = held(moved[i].p, e[moved[i].p] + moved[i].d);
	}

	// --- the notes -----------------------------------------------------------------------------
	bool shut(int t) const { return solo && !((solo >> t) & 1u); }
	/// 0 = the downbeat ... 15 = the weakest sixteenth of the bar.
	static int weight(int pos) { return ((pos & 1) << 3) | ((pos & 2) << 1) | ((pos & 4) >> 1) | ((pos & 8) >> 3); }
	/// DENSITY under 0: the weakest steps go first. (corrlis) What stays at the bottom, as in
	/// CANOPEE's melodies: the beats written; none written, the strongest step of the track.
	static int kept(const atelier::Pattern& p) {
		int least = 16;
		for (int i = 0; i < p.len && i < atelier::kSeqSteps; i++)
			if (p.s[i].on())
				least = std::min(least, weight(i));
		return least < 4 ? 4 : least + 1;
	}
	bool drops(int pos, const atelier::Pattern& p) const {
		const float d = now[PK_DENSITY];
		return d < 0.f && weight(pos) >= std::max(kept(p), static_cast<int>(std::lround(16.f * (1.f + d))));
	}
	/// ... over 0: the last note again on the empty steps, the strongest first.
	bool echoes(int pos) const {
		const float d = now[PK_DENSITY];
		return d > 0.f && weight(pos) < static_cast<int>(std::lround(16.f * d));
	}
	int length(int ticks) const {
		if (now[PK_LENGTH] == 0.f)
			return ticks;
		return std::max(1, std::min(24 * 64, static_cast<int>(std::lround(static_cast<float>(ticks) * std::exp2(3.f * now[PK_LENGTH])))));
	}
	void transition(int kind, float progress) {
		transTicks = kind == trans ? transTicks + 1 : 0;
		trans = kind < 0 || kind > 4 ? 0 : kind;
		transAt = trans ? std::max(0.f, std::min(1.f, progress)) : 0.f;
		transCut = false;
		if (trans == 2 && transAt > 0.f && transAt < 1.f && transTicks > 0)  // CUT: the last beat silent
			transCut = static_cast<float>(transTicks) * (1.f / transAt - 1.f) <= 24.f;
	}

	// --- the sound: the four tracks after their faders --------------------------------------------
	struct Svf {
		float a = 0.f, b = 0.f;
	};
	Svf cell[kPlayTracks][2];
	float filt = 0.f, filtWet = 0.f, drv = 0.f, spc = 0.f;  // smoothed
	float gate[kPlayTracks] = {1.f, 1.f, 1.f, 1.f};
	bool cutting[kPlayTracks] = {};  // down to silence, then the tracks emptied (Lisiere::block)
	std::atomic<uint8_t> cutAsk{0};  // any thread: the tracks to cut dry
	float fg = 0.f, fk = 0.f, fh = 0.f, drvGain = 1.f, drvBack = 5.f;
	// (corrlis) DRIVE gives back the level that came in (the power of each track, over 0.2 s);
	// BRIGHT's tilt around 900 Hz; SPACE takes from the direct sound what it adds.
	float drvIn[kPlayTracks] = {}, drvOut[kPlayTracks] = {}, drvK = 0.f, drvRest = 0.f;
	float brt = 0.f, tiltK = 0.f, tiltLo = 1.f, tiltHi = 1.f;
	float tilt[kPlayTracks][2] = {};
	float spcSend = 0.f, spcDry = 1.f;
	std::unique_ptr<spacefx::Reverb> room{new spacefx::Reverb};
	int roomLeft = 0;  // samples of tail
	bool awake = false;
	float sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		room->setSampleRate(rate);
		room->clear();
		roomLeft = 0;
	}
	static float toward(float x, float to, float k) {
		x += (to - x) * k;
		return std::fabs(to - x) < 1e-4f ? to : x;
	}
	/// Every 32 samples.
	void block() {
		static constexpr float kSlope[5] = {0.f, 0.55f, 0.f, -0.5f, 0.f};  // the filter of BUILD, BREAKDOWN
		const float e = energy;
		for (int k = 0; k < PK_COUNT; k++)
			now[k] = std::max(kPlayLo[k], std::min(kPlayHi[k], v[k] + mod[k]));
		if (trans) {
			now[PK_FILTER] = std::max(-1.f, std::min(1.f, now[PK_FILTER] + kSlope[trans] * transAt));
			now[PK_DENSITY] = std::max(-1.f, std::min(1.f, now[PK_DENSITY] + (trans == 1 ? 0.5f : trans == 3 ? -0.6f : 0.f) * transAt));
		}
		if (e != 0.f) {
			now[PK_DENSITY] = std::max(-1.f, std::min(1.f, now[PK_DENSITY] + 0.6f * e));
			now[PK_BRIGHT] = std::max(-1.f, std::min(1.f, now[PK_BRIGHT] + 0.4f * e));
		}
		if (fill || rackFill)
			now[PK_DENSITY] = std::min(1.f, now[PK_DENSITY] + 0.5f);
		now[PK_OCTAVE] = std::round(now[PK_OCTAVE]);
		const float k = std::min(1.f, 32.f / (0.012f * sr));
		const bool on = std::fabs(now[PK_FILTER]) > 0.02f;
		if (on || filtWet > 0.f) {
			if (filtWet <= 0.f) {
				std::memset(cell, 0, sizeof(cell));
				filt = 0.f;
			}
			filt = toward(filt, now[PK_FILTER], k);
			// left: a low-pass from 18 kHz to 70 Hz; right: a high-pass from 20 Hz to 7 kHz
			const float hz = filt < 0.f ? 18000.f * std::exp2(8.f * filt) : 20.f * std::exp2(8.45f * filt);
			fg = std::tan(3.14159265f * std::min(hz, 0.45f * sr) / sr);
			fk = 1.41f - 0.75f * std::min(1.f, 1.6f * std::fabs(filt));
			fh = 1.f / (1.f + fg * (fg + fk));
		}
		filtOn = on;
		drv = toward(drv, now[PK_DRIVE], k);
		drvGain = 1.f + 11.f * drv * drv;
		drvBack = 5.f;
		drvK = 1.f / (0.2f * sr);
		drvRest = 0.01f * std::pow(drvGain, 1.2f);  // (in silence: the gain a quiet sound would get)
		if (drv <= 0.f)
			for (int t = 0; t < kPlayTracks; t++)
				drvIn[t] = drvOut[t] = 0.f;
		if (brt == 0.f && now[PK_BRIGHT] != 0.f)
			std::memset(tilt, 0, sizeof(tilt));
		brt = toward(brt, now[PK_BRIGHT], k);
		if (brt != 0.f) {
			tiltK = 1.f - std::exp(-6.2831853f * 900.f / sr);
			tiltLo = std::exp2((brt > 0.f ? -0.92f : -0.25f) * brt);         // right -5.5 dB (the ear counts the highs more: the level stays), left +1.5 dB
			tiltHi = std::exp2((brt > 0.f ? 0.58f : 2.f) * brt);              // right +3.5 dB, left -12 dB
		}
		spc = toward(spc, now[PK_SPACE], k);
		spcSend = 0.25f * spc * (1.f - 0.45f * spc * spc);
		spcDry = 1.f - 0.38f * spc * spc;
		if (spc > 0.f)
			roomLeft = static_cast<int>(7.f * sr);
		awake = on || filtWet > 0.f || drv > 0.f || brt != 0.f || roomLeft > 0 || transCut;
		for (int t = 0; t < kPlayTracks; t++)
			awake = awake || cutting[t] || gate[t] < 1.f;
	}
	bool filtOn = false;
	static float sat(float x) {
		x = x < -3.f ? -3.f : (x > 3.f ? 3.f : x);
		return x * (27.f + x * x) / (27.f + 9.f * x * x);
	}
	/// One sample; `l`, `r`: what the space adds to the mix.
	void process(float out[kPlayTracks][2], float& l, float& r) {
		l = r = 0.f;
		if (!awake)
			return;
		const float ms5 = 1.f / (0.005f * sr);
		if (drv > 0.f) {
			const float g = drvGain, back = drvBack, wet = std::min(1.f, 5.f * drv);
			for (int t = 0; t < kPlayTracks; t++) {
				const float a = back * sat(out[t][0] * g * 0.2f), b = back * sat(out[t][1] * g * 0.2f);
				drvIn[t] += (out[t][0] * out[t][0] + out[t][1] * out[t][1] - drvIn[t]) * drvK;
				drvOut[t] += (a * a + b * b - drvOut[t]) * drvK;
				const float m = std::sqrt((drvIn[t] + 0.01f) / (drvOut[t] + drvRest));
				out[t][0] += wet * (m * a - out[t][0]);
				out[t][1] += wet * (m * b - out[t][1]);
			}
		}
		if (filtOn || filtWet > 0.f) {
			filtWet = std::max(0.f, std::min(1.f, filtWet + (filtOn ? ms5 : -ms5)));
			for (int t = 0; t < kPlayTracks; t++)
				for (int c = 0; c < 2; c++) {
					Svf& s = cell[t][c];
					const float x = out[t][c], hp = (x - (fk + fg) * s.a - s.b) * fh, bp = fg * hp + s.a, lp = fg * bp + s.b;
					s.a = fg * hp + bp;
					s.b = fg * bp + lp;
					if (std::fabs(s.a) + std::fabs(s.b) < 1e-12f)
						s.a = s.b = 0.f;
					out[t][c] = x + filtWet * ((filt < 0.f ? lp : hp) - x);
				}
		}
		if (brt != 0.f)
			for (int t = 0; t < kPlayTracks; t++)
				for (int c = 0; c < 2; c++) {
					float& z = tilt[t][c];
					z += (out[t][c] - z) * tiltK;
					if (std::fabs(z) < 1e-12f)
						z = 0.f;
					out[t][c] = tiltLo * z + tiltHi * (out[t][c] - z);
				}
		float sum = 0.f;
		for (int t = 0; t < kPlayTracks; t++) {
			const float to = cutting[t] || transCut ? 0.f : 1.f;
			if (gate[t] != to)
				gate[t] = to > gate[t] ? std::min(1.f, gate[t] + ms5) : std::max(0.f, gate[t] - ms5);
			if (gate[t] < 1.f) {
				out[t][0] *= gate[t];
				out[t][1] *= gate[t];
			}
			sum += out[t][0] + out[t][1];
			if (spc > 0.f) {
				out[t][0] *= spcDry;
				out[t][1] *= spcDry;
			}
		}
		if (roomLeft > 0) {
			roomLeft--;
			room->step(spcSend * sum, 1.2f + 3.f * spc, sr, l, r);
			l *= 0.7f;
			r *= 0.7f;
			if (roomLeft == 0) {
				room->clear();
				l = r = 0.f;
			}
		}
	}

	// --- what Undo and the patch keep -------------------------------------------------------------
	void save(PlaySet& s) const {
		for (int t = 0; t < kPlayTracks; t++) {
			s.arp[t].from(arp[t]);
			s.chord[t] = chord[t];
		}
		s.recv = recv;
		for (int i = 0; i < kPlayScenes; i++)
			s.chain[i] = chain.link[i];
		std::memcpy(s.v, v, sizeof(v));
	}
};

}  // namespace lisiere
