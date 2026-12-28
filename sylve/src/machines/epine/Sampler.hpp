#pragma once
// ÉPINE (lot 0412, point 4): the sounds of the other machines in the pads.
// Pure C++17 (tests/test_epine_sampler.cpp).
//
// THE SOURCE. The module hands, every sample, the sound of the machine chosen
// (MACHINE page, encoder 4 SOURCE: AUTO = the last machine played on the Push,
// or one of the thirteen of the rack bus by name) read on Core's voice bus
// (core/VoiceBus.hpp: the sound of every machine, no cable). It runs through a
// ring of a little over four seconds, always.
//
// THE TAKE. A pad held + Record: the last LEN seconds (MACHINE encoder 5,
// 1-4 s) of the ring become a slot; the pad turns SAMPLE and plays it. The
// copy runs on the audio thread a little at a time (64 frames a sample, the
// ring is ahead of the writer: nothing is lost), then the take's start is set
// on its first sound (-34 dB under its peak). Eight slots of four seconds,
// stereo, 16 bits, made in setSampleRate (never on the audio thread); a slot
// for a pad: the pad's own if it already holds one, else one no pad of the
// kit plays, else the oldest.
//
// THE PAD. Family SAMPLE (the last one): PITCH transposes (the speed),
// SHAPE = START (where it starts, 0..1 of the take), RATE = SLICES (OFF, or
// slices of 1, 1/2, 1/4, 1/8 beat at Core's tempo: START picks the slice),
// CURVE = REVERSE (below the middle: backwards), TONE / RESO its filter, then
// ÉPINE's DRIVE, CRUSH, SPACE as every pad; LENGTH its envelope.
//
// SAVED. The takes are WAV files in the patch's own folder (epine_smp1.wav ..
// epine_smp8.wav, instruments/Epine.cpp: 768 KB a take of 4 s at 48 kHz, too
// big for the patch's JSON); the patch text keeps which slot a pad plays
// (" S <slot>") and where each take starts and what it came from ("smp" lines).
#include "../graine/Elastic.hpp"  // (lot 16) STRETCH, FORMANT
#include "Files.hpp"               // (lot 16) files from the disk

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

namespace epine {

constexpr int kSmpSlots = 8;
// (lot2012 epine2) eight seconds (it was four): LEN 1-8 s; a SAMPLE pad at LENGTH 100 % plays its
// whole take (Voice::strike), the 4 s of LENGTH's scale no longer cut a longer one
constexpr float kSmpMaxSec = 8.f;
constexpr float kSmpVolt = 1.f / 2000.f;  // a step of the 16 bits: +-16.4 V
constexpr int kSmpCopyRate = 64;           // frames copied a sample while a take runs

/// The sources a take can come from: AUTO, then the rack bus's machines
/// (core::kRackMachineKeys, the order of core::VoiceCell).
// (corr flux F13) EPINE and GRAINE after LIANE, as the voice bus (EPINE: itself, a resample).
constexpr int kSmpSources = 18;
constexpr const char* kSmpSourceNames[kSmpSources] = {"AUTO",    "FORET", "RACINE", "CANOPEE", "CHANT",  "ROSEE", "BRUME", "ORAGE",
                                                      "RECOLTE", "SPORE", "FRICHE", "POLLEN",  "SOURCE", "LIANE", "EPINE", "GRAINE",
                                                      "ATELIER", "LISIERE"};  // (corrmod) at the end: the source saved is a number

struct SampleSlot {
	int len = 0;          // frames (0 = empty or being taken)
	int head = 0;         // the first sound
	uint32_t stamp = 0;   // the order of the takes (the oldest is taken again first)
	char from[9] = {};    // what it came from
};

struct Sampler {
	float sr = 48000.f;
	int cap = 0;          // frames a slot
	int ringCap = 0;
	std::unique_ptr<int16_t[]> data;  // kSmpSlots x cap x 2
	std::unique_ptr<int16_t[]> ring;  // ringCap x 2
	int ringW = 0;
	SampleSlot slot[kSmpSlots];
	uint32_t stamps = 0;
	float inLevel = 0.f;  // the source's level (the display)
	const Files* files = nullptr;  // (lot 16) the slots after the takes
	/// The file of slot `s`: nullptr = a take's slot, or not read yet.
	const FileTake* file(int s) const { return files && s >= kSmpSlots ? files->at(s - kSmpSlots) : nullptr; }
	// The take running.
	int grabSlot = -1, grabFrom = 0, grabLen = 0, grabDone = 0;

	/// Makes the buffers (they are emptied when the rate changes).
	void setSampleRate(float rate) {
		float r = rate > 1000.f ? rate : 48000.f;
		int c = static_cast<int>(kSmpMaxSec * r) + 1;
		if (data && c == cap)
			return;
		sr = r;
		cap = c;
		ringCap = c + static_cast<int>(0.25f * r);
		data.reset(new int16_t[static_cast<size_t>(kSmpSlots) * static_cast<size_t>(cap) * 2u]());
		ring.reset(new int16_t[static_cast<size_t>(ringCap) * 2u]());
		ringW = 0;
		for (SampleSlot& s : slot)
			s = SampleSlot();
		grabSlot = -1;
	}
	static int16_t pack(float v) {
		float q = std::isfinite(v) ? v / kSmpVolt : 0.f;
		q = q < -32767.f ? -32767.f : (q > 32767.f ? 32767.f : q);
		return static_cast<int16_t>(std::lround(q));
	}
	int16_t* at(int s, int frame) { return data.get() + (static_cast<size_t>(s) * static_cast<size_t>(cap) + static_cast<size_t>(frame)) * 2u; }
	const int16_t* at(int s, int frame) const {
		return data.get() + (static_cast<size_t>(s) * static_cast<size_t>(cap) + static_cast<size_t>(frame)) * 2u;
	}
	bool grabbing() const { return grabSlot >= 0; }

	/// Every sample: the source (volts), and a bit of the take running.
	void feed(float l, float r) {
		if (!ring)
			return;
		ring[2 * ringW] = pack(l);
		ring[2 * ringW + 1] = pack(r);
		ringW = ringW + 1 >= ringCap ? 0 : ringW + 1;
		float a = std::fmax(std::fabs(l), std::fabs(r));
		inLevel = a > inLevel ? a : inLevel * (1.f - 4.f / sr);
		if (grabSlot < 0)
			return;
		int n = grabLen - grabDone < kSmpCopyRate ? grabLen - grabDone : kSmpCopyRate;
		for (int i = 0; i < n; i++) {
			int src = (grabFrom + grabDone + i) % ringCap;
			int16_t* d = at(grabSlot, grabDone + i);
			d[0] = ring[2 * src];
			d[1] = ring[2 * src + 1];
		}
		grabDone += n;
		if (grabDone >= grabLen)
			finish();
	}
	/// A take of the last `sec` seconds into slot `s` (it sounds when copied).
	bool grab(int s, float sec, const char* from) {
		if (!data || s < 0 || s >= kSmpSlots)
			return false;
		sec = sec < 0.25f ? 0.25f : (sec > kSmpMaxSec ? kSmpMaxSec : sec);
		int len = static_cast<int>(sec * sr);
		len = len > cap ? cap : len;
		slot[s].len = 0;  // silent while it is copied
		slot[s].head = 0;
		std::snprintf(slot[s].from, sizeof(slot[s].from), "%s", from ? from : "");
		grabSlot = s;
		grabLen = len;
		grabDone = 0;
		grabFrom = ((ringW - len) % ringCap + ringCap) % ringCap;
		return true;
	}
	void finish() {
		SampleSlot& s = slot[grabSlot];
		int peak = 0;
		for (int i = 0; i < grabLen; i++) {
			const int16_t* d = at(grabSlot, i);
			int a = d[0] < 0 ? -d[0] : d[0], b = d[1] < 0 ? -d[1] : d[1];
			peak = a > peak ? a : (b > peak ? b : peak);
		}
		int gate = peak / 50, head = 0;  // -34 dB
		for (int i = 0; i < grabLen; i++) {
			const int16_t* d = at(grabSlot, i);
			if ((d[0] < 0 ? -d[0] : d[0]) > gate || (d[1] < 0 ? -d[1] : d[1]) > gate) {
				head = i;
				break;
			}
		}
		s.head = head > 240 ? head - 240 : 0;  // 5 ms before
		s.stamp = ++stamps;
		s.len = grabLen;
		grabSlot = -1;
	}
	/// The slot for a take into a pad: one `used` does not mark (the oldest of them),
	/// else `own` (the pad's, -1 = none or played elsewhere too), else the oldest.
	int pickSlot(int own, const bool used[kSmpSlots]) const {
		int best = -1;
		uint32_t oldest = 0xFFFFFFFFu;
		for (int i = 0; i < kSmpSlots; i++)
			if (!used[i] && slot[i].stamp < oldest) {
				oldest = slot[i].stamp;
				best = i;
			}
		if (best >= 0)
			return best;
		if (own >= 0 && own < kSmpSlots)
			return own;
		for (int i = 0; i < kSmpSlots; i++)
			if (slot[i].stamp < oldest) {
				oldest = slot[i].stamp;
				best = i;
			}
		return best < 0 ? 0 : best;
	}
	/// A frame of slot `s` at position `pos` (frames, interpolated), volts.
	void frame(int s, double pos, float& l, float& r) const {
		l = r = 0.f;
		if (!data || s < 0 || s >= kSmpSlots)
			return;
		int len = slot[s].len;
		if (len <= 1 || !(pos >= 0.0) || pos >= static_cast<double>(len - 1))
			return;
		int i = static_cast<int>(pos);
		float f = static_cast<float>(pos - i);
		const int16_t* a = at(s, i);
		const int16_t* b = at(s, i + 1);
		l = (a[0] + (b[0] - a[0]) * f) * kSmpVolt;
		r = (a[1] + (b[1] - a[1]) * f) * kSmpVolt;
	}
	/// A take from a file (the UI thread, before the module plays): `frames`
	/// interleaved stereo volts.
	void load(int s, const float* lr, int frames, int head, const char* from) {
		if (!data || s < 0 || s >= kSmpSlots || !lr)
			return;
		frames = frames > cap ? cap : (frames < 0 ? 0 : frames);
		for (int i = 0; i < frames; i++) {
			int16_t* d = at(s, i);
			d[0] = pack(lr[2 * i]);
			d[1] = pack(lr[2 * i + 1]);
		}
		slot[s].head = head < 0 || head >= frames ? 0 : head;
		slot[s].stamp = ++stamps;
		std::snprintf(slot[s].from, sizeof(slot[s].from), "%s", from ? from : "");
		slot[s].len = frames;
	}
};

/// A take as elastic::Reader reads it.
struct TakeView {
	const Sampler* s = nullptr;
	int slot = 0;
	int frames = 0;
	double rate = 48000.0;
	double mono(double p) const {
		const int i = static_cast<int>(p);
		if (i < 0 || i >= frames)
			return 0.0;
		const int16_t* a = s->at(slot, i);
		return 0.5 * (a[0] + a[1]);
	}
	void read(double pos, float& l, float& r) const {
		s->frame(slot, pos, l, r);
		l *= 1.f / kSmpVolt;
		r *= 1.f / kSmpVolt;
	}
};
/// The sample pad's knobs as it plays: where it starts, how far it goes
/// (frames of the take), forwards or not. `bpm` Core's tempo.
struct SamplePlan {
	double from = 0.0, to = 0.0;
	bool reverse = false;
};
/// RATE as SLICES: 0 = off, else the slice in beats (1, 1/2, 1/4, 1/8).
inline float sliceBeats(float rate01) {
	if (rate01 < 0.2f)
		return 0.f;
	if (rate01 < 0.4f)
		return 1.f;
	if (rate01 < 0.6f)
		return 0.5f;
	if (rate01 < 0.8f)
		return 0.25f;
	return 0.125f;
}
inline SamplePlan samplePlan(const SampleSlot& s, float start01, float rate01, float curve, float bpm, float sr) {
	SamplePlan p;
	double head = s.head, len = s.len;
	double span = len - head;
	if (span < 2.0)
		return p;
	float sb = sliceBeats(rate01);
	start01 = start01 < 0.f ? 0.f : (start01 > 1.f ? 1.f : start01);
	if (sb > 0.f) {
		double slice = sb * 60.0 / (bpm > 20.f ? bpm : 120.f) * sr;
		int count = static_cast<int>(span / slice);
		count = count < 1 ? 1 : count;
		int pick = static_cast<int>(start01 * count);
		pick = pick >= count ? count - 1 : pick;
		p.from = head + pick * slice;
		p.to = p.from + slice < len ? p.from + slice : len;
	}
	else {
		p.from = head + start01 * span * 0.95;
		p.to = len;
	}
	p.reverse = curve < -0.1f;
	return p;
}

}  // namespace epine
