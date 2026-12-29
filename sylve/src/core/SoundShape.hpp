#pragma once
// (29/12) WHAT EVERY SOUND OF EVERY MACHINE CAN HAVE, whatever its engine ("an envelope of my own
// everywhere, on the filter as on the amp; the filter, the fold, the effects: all of it can be
// changed", the owner): one list of settings, one piece of sound, for the machines whose engine has
// none of its own, or only a part. A machine shows the ones it lacks (it keeps the others where they
// are) and stores one Set per sound.
//
//   F.ENV   F.Atk F.Dec F.Sus F.Rel   the envelope of its filter, and how far it moves the cutoff
//   ATTACK HOLD DECAY SUSTAIN RELEASE an envelope over its volume (HOLD at the top: it rings freely)
//   DRIVE   its TYPE (core/Drive.hpp), before or after the filter
//   FOLD    its type (drive::FoldType), its symmetry, how much its own level and the strength of the hit add to it, its place
//
// Nothing here is a new sound: the envelopes are ownpoly::AddedEnv (machines/canopee/AddedEnv.hpp),
// the drive core::drive::Stage, the fold core::drive::MeloFold (its level held, its fades in and out).
// A Set at rest costs a few compares and leaves the sound of before to the bit. No click: what comes
// in, goes out, changes its type or its place is faded over 12 ms.
//
// The settings are saved by key (never by number); a new one goes at the end of Ctl.
// Pure C++17, nothing allocated, free of <rack.hpp>.
#include "../machines/canopee/AddedEnv.hpp"
#include "MeloFold.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace core {
namespace shape {

enum Ctl : int {
	SH_FAMT, SH_FATK, SH_FDEC, SH_FSUS, SH_FREL,      // the filter's envelope
	SH_ATK, SH_HOLD, SH_DEC, SH_SUS, SH_REL,          // the volume's
	SH_DRIVE, SH_DTYPE, SH_DPLACE,                    // the drive
	SH_FOLD, SH_FSYM, SH_FLEVEL, SH_FVEL, SH_FPLACE, SH_FTYPE,  // the fold
	SH_COUNT
};
struct Def {
	const char* key;    // the patch's, a lock's, the panel's
	const char* name;   // eight characters at most
	const char* hint;   // for Rack's menu and the help
	float min, max, def;
	const char* steps;  // a switch: its positions, '|' between them; nullptr: a knob
};
constexpr const char* kPlaceSteps = "PRE|POST";  // before, after the filter
constexpr Def kDefs[SH_COUNT] = {
	{"SHFAMT", "F.Amt", "How far the envelope moves the cutoff", -1.f, 1.f, 0.f, nullptr},
	{"SHFATK", "F.Atk", "Filter envelope: attack", 0.f, 1.f, 0.f, nullptr},
	{"SHFDEC", "F.Dec", "Filter envelope: decay", 0.f, 1.f, 0.4f, nullptr},
	{"SHFSUS", "F.Sus", "Filter envelope: sustain", 0.f, 1.f, 0.f, nullptr},
	{"SHFREL", "F.Rel", "Filter envelope: release", 0.f, 1.f, 0.35f, nullptr},
	{"SHATK", "Attack", "Volume envelope: attack", 0.f, 1.f, 0.f, nullptr},
	{"SHHOLD", "Hold", "Volume envelope: hold (100 % = the sound rings freely)", 0.f, 1.f, 1.f, nullptr},
	{"SHDEC", "Decay", "Volume envelope: decay", 0.f, 1.f, 0.4f, nullptr},
	{"SHSUS", "Sustain", "Volume envelope: sustain", 0.f, 1.f, 1.f, nullptr},
	{"SHREL", "Release", "Volume envelope: release (0 = the sound's own)", 0.f, 1.f, 0.f, nullptr},
	{"SHDRV", "Drive", "Drive", 0.f, 1.f, 0.f, nullptr},
	{"SHDTYPE", "DrvType", "Type of the drive", 0.f, static_cast<float>(drive::kTypes - 1), 0.f, drive::kTypeSteps},
	{"SHDPOS", "DrvPos", "The drive, before or after the filter", 0.f, 1.f, 0.f, kPlaceSteps},
	{"SHFOLD", "Fold", "Fold", 0.f, 1.f, 0.f, nullptr},
	{"SHFSYM", "Symm", "Symmetry of the fold (the even harmonics)", -1.f, 1.f, 0.f, nullptr},
	{"SHFLEV", "FoldEnv", "The fold follows the sound's own level", -1.f, 1.f, 0.f, nullptr},
	{"SHFVEL", "FoldVel", "A harder hit folds more", 0.f, 1.f, 0.f, nullptr},
	{"SHFPOS", "FoldPos", "The fold, before or after the filter", 0.f, 1.f, 1.f, kPlaceSteps},
	{"SHFTYP", "FoldTyp", "Type of the fold", 0.f, static_cast<float>(drive::FO_COUNT - 1), 0.f, drive::kFoldTypeSteps},
};
constexpr bool isSwitch(int i) { return i >= 0 && i < SH_COUNT && kDefs[i].steps != nullptr; }
/// A value as it may be kept: inside its travel, whole for a switch, its default when it is no number.
inline float clampCtl(int i, float v) {
	if (i < 0 || i >= SH_COUNT)
		return 0.f;
	const Def& d = kDefs[i];
	if (!std::isfinite(v))
		return d.def;
	if (d.steps)
		v = std::round(v);
	return v < d.min ? d.min : (v > d.max ? d.max : v);
}
inline int ctlOf(const char* key) {
	if (key)
		for (int i = 0; i < SH_COUNT; i++)
			if (!std::strcmp(key, kDefs[i].key))
				return i;
	return -1;
}

/// What a sound that is hit shows (it ends by itself: Attack, Hold, Decay), what one that is held shows.
constexpr int kHitList[] = {SH_FAMT, SH_FATK, SH_FDEC, SH_FSUS, SH_ATK, SH_HOLD, SH_DEC, SH_DRIVE, SH_DTYPE, SH_DPLACE,
                            SH_FOLD, SH_FSYM, SH_FLEVEL, SH_FVEL, SH_FPLACE, SH_FTYPE};
constexpr int kHeldList[] = {SH_FAMT, SH_FATK, SH_FDEC, SH_FSUS, SH_FREL, SH_ATK, SH_DEC, SH_SUS, SH_REL, SH_DRIVE, SH_DTYPE, SH_DPLACE,
                             SH_FOLD, SH_FSYM, SH_FLEVEL, SH_FVEL, SH_FPLACE, SH_FTYPE};
constexpr int kHitCount = static_cast<int>(sizeof(kHitList) / sizeof(int)), kHeldCount = static_cast<int>(sizeof(kHeldList) / sizeof(int));

/// The settings of one sound.
struct Set {
	float v[SH_COUNT];
	Set() { rest(); }
	void rest() {
		for (int i = 0; i < SH_COUNT; i++)
			v[i] = kDefs[i].def;
	}
	bool plain() const {
		for (int i = 0; i < SH_COUNT; i++)
			if (v[i] != kDefs[i].def)
				return false;
		return true;
	}
	bool same(const Set& o) const {
		for (int i = 0; i < SH_COUNT; i++)
			if (std::fabs(v[i] - o.v[i]) > 1e-6f)
				return false;
		return true;
	}
	/// (as FORET's decayWakesAmp) What a hand on `i` needs to be heard: DECAY with the volume held
	/// open lets it fall; a time of the filter's envelope, a type of drive or of fold, with their
	/// amount at 0, gives it one. `sustains`: as Envs::set. True: something else moved too (in the
	/// same entry of Undo).
	bool wake(int i, bool sustains) {
		switch (i) {
			case SH_DEC:
				if (sustains ? v[SH_SUS] < 1.f : v[SH_HOLD] < 0.995f)
					return false;
				(sustains ? v[SH_SUS] : v[SH_HOLD]) = sustains ? 0.5f : 0.f;
				return true;
			case SH_FATK:
			case SH_FDEC:
			case SH_FSUS:
			case SH_FREL:
				if (v[SH_FAMT] != 0.f)
					return false;
				v[SH_FAMT] = 0.5f;
				return true;
			case SH_DTYPE:
				if (v[SH_DRIVE] > 0.f)
					return false;
				v[SH_DRIVE] = 0.35f;
				return true;
			case SH_FTYPE:
			case SH_FSYM:
				if (folds())
					return false;
				v[SH_FOLD] = 0.35f;
				return true;
			default: return false;
		}
	}
	bool filterMoves() const { return v[SH_FAMT] != 0.f; }
	bool folds() const { return v[SH_FOLD] > 0.f || v[SH_FLEVEL] != 0.f || v[SH_FVEL] > 0.f; }
};
/// " KEY=value" for each setting not at rest, into `out` (always ended). The length written.
inline int writeSet(const Set& s, char* out, size_t size) {
	int n = 0;
	if (size)
		out[0] = 0;
	for (int i = 0; i < SH_COUNT; i++) {
		if (s.v[i] == kDefs[i].def)
			continue;
		const int left = static_cast<int>(size) - n;
		const int k = left > 0 ? std::snprintf(out + n, static_cast<size_t>(left), " %s=%.5g", kDefs[i].key, static_cast<double>(s.v[i])) : left;
		if (k <= 0 || k >= left) {  // no room: this one is left out whole
			if (n < static_cast<int>(size))
				out[n] = 0;
			break;
		}
		n += k;
	}
	return n;
}
/// The settings of a text writeSet() made; the ones it does not name go to rest. It ends with its line, or
/// at the first word that is no "KEY=value" (a key of later: passed over): where it stopped.
inline const char* readSet(Set& s, const char* text) {
	s.rest();
	while (text && *text) {
		while (*text == ' ')
			text++;
		const char* word = text;
		char key[12];
		int n = 0;
		while (*text && *text != '=' && *text != ' ' && *text != '\n' && *text != '\r') {
			if (n < static_cast<int>(sizeof(key)) - 1)
				key[n++] = *text;
			text++;
		}
		key[n] = 0;
		if (*text != '=')
			return word;
		char* end = nullptr;
		const double x = std::strtod(text + 1, &end);
		const int i = ctlOf(key);
		if (i >= 0 && end != text + 1)
			s.v[i] = clampCtl(i, static_cast<float>(x));
		text = end && end > text + 1 ? end : text + 1;
	}
	return text;
}
/// A value as the display and the panel say it.
inline void text(int i, float v, char* out, size_t size) {
	v = clampCtl(i, v);
	auto secs = [&](float s) {
		if (s < 0.0005f)
			std::snprintf(out, size, "0 ms");
		else if (s < 1.f)
			std::snprintf(out, size, "%d ms", static_cast<int>(std::lround(s * 1000.f)));
		else
			std::snprintf(out, size, "%.1f s", static_cast<double>(s));
	};
	switch (i) {
		case SH_FATK:
		case SH_ATK: secs(ownpoly::addedAttack(v)); return;
		case SH_FDEC:
		case SH_DEC: secs(ownpoly::addedFall(v)); return;
		case SH_FREL: secs(ownpoly::addedRelease(v)); return;
		case SH_REL:
			if (v <= 0.f)
				std::snprintf(out, size, "ITS OWN");
			else
				secs(ownpoly::addedRelease(v));
			return;
		case SH_HOLD:
			if (v >= 0.995f)
				std::snprintf(out, size, "FREE");
			else
				secs(2.f * v * v);
			return;
		case SH_DTYPE: std::snprintf(out, size, "%s", drive::kTypeNames[drive::clampType(static_cast<int>(v))]); return;
		case SH_DPLACE:
		case SH_FPLACE: std::snprintf(out, size, "%s", v >= 0.5f ? "POST" : "PRE"); return;
		case SH_FTYPE: std::snprintf(out, size, "%s", drive::kFoldTypeNames[drive::foldTypeOf(v)]); return;
		case SH_FAMT:
		case SH_FSYM:
		case SH_FLEVEL: std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f))); return;
		default: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); return;
	}
}
/// How far F.AMT at its end moves a cutoff (octaves), as FILTER+'s ENV.
constexpr float kFilterOctaves = 6.f;
constexpr float kFadeSeconds = 0.012f;

/// A drive at one place of a sound: in and out, and from a type to another, over 12 ms.
struct DriveAt {
	drive::Set set[2];
	drive::Stage st[2][2];  // a lane, a side
	int lead = 0;
	float in = 0.f;     // 0 = out .. 1 = in
	float cross = 0.f;  // 1 -> 0: the lane of the type before leaves
	bool active(bool on) const { return on || in > 0.f; }
	void reset() {
		for (auto& a : st)
			for (drive::Stage& s : a)
				s.reset();
		in = cross = 0.f;
	}
	/// `amount` may move at each block. Call only while active(). `scale`: the full scale of the sound (5 V).
	void process(float& l, float& r, bool on, int type, float amount, float rate, float scale) {
		if (in <= 0.f) {
			if (!on)
				return;
			reset();
			set[lead].set(type, amount, rate);
		}
		const float inc = 1.f / (kFadeSeconds * (rate > 1000.f ? rate : 48000.f)), inv = 1.f / (scale > 0.f ? scale : 5.f);
		if (on) {
			if (cross <= 0.f && drive::clampType(type) != set[lead].type) {
				lead ^= 1;
				st[lead][0].reset();
				st[lead][1].reset();
				set[lead].set(type, amount, rate);
				cross = 1.f;
			}
			else
				set[lead].set(set[lead].type, amount, rate);  // a type asked during the fade waits for its end
		}
		const float x[2] = {l * inv, r * inv};
		float y[2];
		for (int c = 0; c < 2; c++) {
			y[c] = st[lead][c].process(x[c], set[lead]);
			if (cross > 0.f)
				y[c] += cross * (st[lead ^ 1][c].process(x[c], set[lead ^ 1]) - y[c]);
		}
		if (cross > 0.f)
			cross -= inc;
		in += on ? inc : -inc;
		in = in > 1.f ? 1.f : (in < 0.f ? 0.f : in);
		l += in * (y[0] * scale - l);
		r += in * (y[1] * scale - r);
	}
};

/// DriveAt at the level the sound came in with, as CANOPEE's layers hold theirs (machines/canopee/LayerShape.hpp):
/// the curves are levelled for the full scale, and a sound that plays 10 to 20 dB under it came out as much louder.
/// The gain is the one a sine as loud as the sound asks for (the type, the amount, the highest the sound showed in
/// its first 60 ms: a short hit is at its level too), times what the sound itself shows: in these 60 ms only to bring it down (a sound
/// of thin peaks, a wave folded or pulsed, is no sine: RECTIFY came out up to 10 dB louder), then in its loud parts:
/// a tail keeps what a drive does to it, and the next attack is not held down by it.
struct HeldDrive {
	DriveAt at;
	double eIn = 0.0, eOut = 0.0, top = 0.0;
	double firstIn = 0.0, firstOut = 0.0;  // the energy of its first 60 ms, in and out
	int first = 0;                         // over so many samples
	float learnt = 1.f, guess = 1.f, guessAmt = -1.f, now = 1.f, amt = 0.f, sr = 0.f;
	float level = 0.2f, peak = 0.f;  // the peak `guess` is for (1 = the full scale), the highest heard
	int guessType = -1, count = 0, heard = 0;  // heard: samples since the sound showed itself; -1: `level` is settled
	static constexpr int kEvery = 16;

	bool active(bool on) const { return at.active(on); }
	void reset() {
		at.reset();
		eIn = eOut = top = firstIn = firstOut = 0.0;
		first = 0;
		learnt = guess = now = 1.f;
		guessAmt = -1.f;
		amt = 0.f;
		peak = 0.f;  // `level` stays: the next hit starts from the one of the last
		guessType = -1;
		count = heard = 0;
	}
	/// What brings a sine of peak `p` back to its level.
	static float sineGain(int type, float amount, float p) {
		constexpr int n = 16;
		double sum = 0.0, sum2 = 0.0;
		for (int k = 0; k < n; k++) {
			const double y = drive::staticCurve(type, amount, p * std::sin(2.f * drive::kPi * (static_cast<float>(k) + 0.5f) / n));
			sum += y;
			sum2 += y * y;
		}
		const double mean = sum / n, rms = std::sqrt(std::fmax(sum2 / n - mean * mean, 1e-12)) * drive::compOf(type, amount);
		const float g = static_cast<float>(p * 0.70710678 / std::fmax(rms, 1e-6));
		return g < 0.01f ? 0.01f : (g > 4.f ? 4.f : g);
	}
	/// One stereo sample, in place. Call only while active(). `scale`: the full scale of the sound (5 V).
	void process(float& l, float& r, bool on, int type, float amount, float rate, float scale) {
		if (rate != sr)
			sr = rate > 1000.f ? rate : 48000.f;
		if (!(scale > 0.f))
			scale = 5.f;
		const bool from = at.in <= 0.f;
		if (from) {
			if (!on)
				return;
			reset();
			amt = amount;
		}
		const float inL = l, inR = r, inv = 1.f / scale;
		at.process(l, r, on, type, amt, sr, scale);
		const double unit = 0.5 * static_cast<double>(inv) * inv;
		const double in = unit * (static_cast<double>(inL) * inL + static_cast<double>(inR) * inR), out = unit * (static_cast<double>(l) * l + static_cast<double>(r) * r);
		peak = std::fmax(peak, inv * std::fmax(std::fabs(inL), std::fabs(inR)));
		if (heard >= 0) {
			if (peak > 0.003f)
				heard++;
			if (heard > 0 && at.in >= 1.f && at.cross <= 0.f) {
				firstIn += in;
				firstOut += out;
				first++;
			}
		}
		else if (at.in >= 1.f && at.cross <= 0.f) {  // what is heard is the drive alone
			const double k = 1.0 / (0.1 * sr);
			eIn += k * (in - eIn);
			eOut += k * (out - eOut);
		}
		if (count <= 0) {
			count = kEvery;
			if (on) {  // the amount follows the knob (a lock, a cable) in about 5 ms
				amt += 0.07f * (amount - amt);
				if (std::fabs(amount - amt) < 1e-4f)
					amt = amount;
			}
			const int played = at.set[at.lead].type;
			const bool turned = played != guessType || amt != guessAmt;
			bool moved = false;
			if (peak > 0.003f) {  // louder than thought: at once, always; softer: once it had 12 ms to show its top
				const float p = peak > 1.f ? 1.f : (peak < 0.03f ? 0.03f : peak);
				moved = p > 1.1f * level || (p < 0.9f * level && static_cast<float>(heard) > 0.012f * sr);
				if (moved)
					level = p;
			}
			if (turned || moved) {
				const float was = guess;
				guessType = played;
				guessAmt = amt;
				guess = sineGain(played, amt, level);
				if (moved && !turned && heard < 0) {  // what it learnt was beside the guess of before: the gain does not jump
					const float same = learnt * was / guess;
					learnt = same < 0.1f ? 0.1f : (same > 8.f ? 8.f : same);
				}
				if (from)
					now = guess;
				if (turned) {
					firstIn = firstOut = 0.0;
					first = 0;
				}
			}
			if (heard > 0 && static_cast<float>(first) > 0.004f * sr && firstIn > 1e-7 * first && firstOut > 1e-12 * first) {
				float want = static_cast<float>(std::sqrt(firstIn / firstOut)) / guess;
				want = want < 0.1f ? 0.1f : (want > 1.f ? 1.f : want);
				learnt += static_cast<float>(kEvery) / (0.004f * sr) * (want - learnt);
			}
			if (static_cast<float>(heard) > 0.06f * sr)
				heard = -1;
			const double fall = static_cast<double>(kEvery) / (8.0 * sr);
			top = std::fmax(eIn, top * (1.0 - fall));
			if (at.in >= 1.f && at.cross <= 0.f && eIn > 1e-7 && eIn > 0.15 * top && eOut > 1e-12) {
				float want = static_cast<float>(std::sqrt(eIn / eOut)) / guess;
				want = want < 0.1f ? 0.1f : (want > 8.f ? 8.f : want);
				learnt += static_cast<float>(kEvery) / (0.15f * sr) * (want - learnt);
			}
		}
		count--;
		float g = guess * learnt;
		g = (g < 0.01f ? 0.01f : (g > 3.f ? 3.f : g)) * (1.f - 0.16f * amt);  // (RECTIFY takes a voice down by 10 dB); -1.5 dB at the top: a brighter sound at the same level
		now += (g - now) / ((heard >= 0 ? 0.001f : 0.005f) * sr);  // at once while a hit shows its top
		const float w = 1.f + at.in * (now - 1.f);
		l *= w;
		r *= w;
		if (!std::isfinite(l) || !std::isfinite(r)) {
			l = std::isfinite(inL) ? inL : 0.f;
			r = std::isfinite(inR) ? inR : 0.f;
			reset();
		}
	}
};

/// The dirt of one sound: its drive and its fold, each before or after its filter. Per sample:
/// before(l, r), the machine's filter, after(l, r); nothing set: two compares.
struct Dirt {
	HeldDrive dr[2];         // before, after
	drive::MeloFold fo[2];
	float vel = 1.f;         // of the hit that sounds
	bool hits = true;        // the fold finds its level within the hit (MeloFold::quick); false: ROSEE's of before
	bool fresh[2] = {};      // the first sample of strike()
	void reset() {
		for (int p = 0; p < 2; p++) {
			dr[p].reset();
			fo[p].reset();
			fresh[p] = false;
		}
	}
	/// A hit that starts from silence: its drive and its fold are there from its first sample (no fade in:
	/// its attack would come out dry).
	void strike() {
		reset();
		fresh[0] = fresh[1] = true;
	}
	void at(int p, float& l, float& r, const Set& s, float rate, float scale) {
		const bool driven = s.v[SH_DRIVE] > 1e-4f && (s.v[SH_DPLACE] >= 0.5f) == (p == 1);
		if (dr[p].active(driven))
			dr[p].process(l, r, driven, static_cast<int>(s.v[SH_DTYPE]), s.v[SH_DRIVE], rate, scale);
		const bool here = s.folds() && (s.v[SH_FPLACE] >= 0.5f) == (p == 1);
		const float amt = here ? drive::clamp01(s.v[SH_FOLD] + s.v[SH_FVEL] * vel) : 0.f, lev = here ? s.v[SH_FLEVEL] : 0.f;
		if (fo[p].active(amt, lev)) {
			fo[p].setType(drive::foldTypeOf(s.v[SH_FTYPE]));
			fo[p].quick = hits;
			fo[p].process(l, r, amt, s.v[SH_FSYM], lev, rate, scale);
		}
		if (fresh[p]) {
			fresh[p] = false;
			if (driven)
				dr[p].at.in = 1.f;
			if (fo[p].running)
				fo[p].xf = 1.f;
		}
	}
	void before(float& l, float& r, const Set& s, float rate, float scale = 5.f) { at(0, l, r, s, rate, scale); }
	void after(float& l, float& r, const Set& s, float rate, float scale = 5.f) { at(1, l, r, s, rate, scale); }
	/// The same on a sound of one side.
	void before1(float& x, const Set& s, float rate, float scale) {
		float r = x;
		at(0, x, r, s, rate, scale);
	}
	void after1(float& x, const Set& s, float rate, float scale) {
		float r = x;
		at(1, x, r, s, rate, scale);
	}
};

/// The two envelopes of one sound (a voice, a slot, a layer).
struct Envs {
	ownpoly::AddedEnv<1> vol, filt;
	float filtNow = 0.f;  // the filter's, 0..1
	bool filtOn = false, struck = false, held = false;
	void reset() {
		vol.clear();
		filt.clear();
		filtNow = 0.f;
		filtOn = struck = held = false;
	}
	/// The settings, every `calls` samples and before a strike. `sustains`: the sound is held by a key
	/// (its Sustain and Release play); else it is a hit: Attack, Hold, Decay.
	void set(const Set& s, bool sustains, float rate, int calls) {
		if (sustains)
			vol.set(s.v[SH_ATK], s.v[SH_DEC], s.v[SH_SUS], s.v[SH_REL], rate, calls);
		else
			vol.set(s.v[SH_ATK], s.v[SH_DEC], s.v[SH_HOLD] >= 0.995f ? 1.f : 0.f, 0.f, rate, calls);
		filtOn = s.filterMoves();
		if (filtOn)
			filt.set(s.v[SH_FATK], s.v[SH_FDEC], s.v[SH_FSUS] >= 1.f ? 0.9999f : s.v[SH_FSUS], s.v[SH_FREL], rate, calls);
		else if (filt.on)
			filt.clear();
	}
	/// A sound starts. `sounding`: the one before is still heard (with an Attack it dips in 3 ms and
	/// rises again; without, it goes on from the level it has): no click.
	void strike(const Set& s, bool sustains, float rate, bool sounding) {
		set(s, sustains, rate, 0);
		const float h = s.v[SH_HOLD];
		if (sounding)
			vol.restrike(0);
		else
			vol.start(0, false);
		vol.wait[0] = sustains || h >= 0.995f ? 0 : static_cast<int>(2.f * h * h * rate);  // counted once its attack is up
		if (sounding && struck)
			filt.restrike(0);
		else
			filt.start(0, false);
		struck = held = true;
	}
	/// The end of the note (called again: nothing).
	void release() {
		if (!held)
			return;
		held = false;
		if (vol.releases())
			vol.stop(0);
		filt.stop(0);
	}
	/// Once a sample.
	float volume() { return vol.on ? vol.next(0) : 1.f; }
	/// Once a sample (or `n` samples at once, where the cutoff moves by blocks): what the filter's envelope adds to the cutoff, in octaves.
	float octaves(const Set& s, int n = 1) {
		if (!filtOn)
			return 0.f;
		for (int i = 0; i < n; i++)
			filtNow = filt.next(0);
		return kFilterOctaves * s.v[SH_FAMT] * filtNow;
	}
	/// The volume's envelope is shut: the sound may stop.
	bool over() const { return vol.on && (vol.shut(0) || (vol.stage[0] == ownpoly::AddedEnv<1>::AE_FALL && vol.wait[0] <= 0 && vol.level[0] <= 1e-4f)); }
};

/// MUTATE on a sound: what is on moves a little (`amount` 0..1), what is at rest stays. `u` gives 0..1.
template <class U>
inline void mutate(Set& s, float amount, U u) {
	auto move = [&](int i) { s.v[i] = clampCtl(i, s.v[i] + (kDefs[i].max - kDefs[i].min) * 0.35f * amount * (2.f * u() - 1.f)); };
	if (s.filterMoves())
		for (int i : {SH_FAMT, SH_FATK, SH_FDEC, SH_FSUS})
			move(i);
	if (s.v[SH_DRIVE] > 0.f)
		move(SH_DRIVE);
	if (s.v[SH_FOLD] > 0.f)
		for (int i : {SH_FOLD, SH_FSYM})
			move(i);
}

}  // namespace shape
}  // namespace core
