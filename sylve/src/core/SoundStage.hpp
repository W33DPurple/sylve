#pragma once
// (lot1512 sounddesign, 15/12) THE SOUND STAGE of a machine: the mid / side of
// its sound, and its sound moved by another machine's at the rate of the audio
// (AM, RING, FILT), with no cable. Every machine that has the MOD pages has it
// (core/ModIn.hpp ModIn::stage; page MOD:SOUND, core/ModPages.hpp); it plays in
// Instrument::shareAudio(), on what the machine hands to Core (its own cabled
// outputs are the machine's, as before). Pure C++17, no Rack
// (tests/test_lot1512_sd_stage.cpp).
//
//   WIDTH   0..200 % (the side's level; 0 = mono)
//   MONO<   OFF, 60..300 Hz: the side under it taken off (the low end in mono)
//   S TONE  OFF, 8k..1k: the side darkened (a low pass on the side only)
//   FROM    --, a machine, VOX IN, INPUT, MASTER, BUS A-D (the voice bus)
//   MODE    AM (1 + d y), RING (dry to x y), FILT (a low pass whose cutoff the
//           other sound moves, +-4 octaves at 100 %)
//           (lot1512, suite) FM: the sound phase-modulated by the other one
//           (a delay moved at the rate of the audio: every partial gets its
//           sidebands, as an FM of the whole sound; 0.5 ms each way at 100 %)
//   DEPTH   0..100 %;  TONE  the modulator's low pass (AM, RING, FM) or the
//           filter's cutoff (FILT)
//
// Guards: the modulator is levelled (divided by its own peak, followed in 5 ms
// / 200 ms, then softly limited to +-1): its level does not change the depth,
// the gain stays within 0..2 whatever the loop (A by B by A). The products
// are made at twice the rate (core/Halfband.hpp, 8 coefficients, 99 dB down):
// what goes over the Nyquist frequency is filtered out before it folds back.
// The machine's own cell is refused (no sound by itself).
//
// Off (the defaults) = nothing computed, the sound to the bit. A change of
// setting glides (10 ms), the modulation fades in and out (5 ms).
#include "AmpFollow.hpp"
#include "Halfband.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>

namespace core {

struct SoundStage {
	static constexpr int kMonos = 7, kTones = 5, kModes = 4, kModTones = 8;
	static constexpr float kMonoHz[kMonos] = {0.f, 60.f, 90.f, 120.f, 150.f, 200.f, 300.f};
	static constexpr const char* kMonoNames[kMonos] = {"OFF", "60Hz", "90Hz", "120Hz", "150Hz", "200Hz", "300Hz"};
	static constexpr float kToneHz[kTones] = {0.f, 8000.f, 4000.f, 2000.f, 1000.f};
	static constexpr const char* kToneNames[kTones] = {"OFF", "8kHz", "4kHz", "2kHz", "1kHz"};
	static constexpr const char* kModeNames[kModes] = {"AM", "RING", "FILT", "FM"};  // (lot1512, suite) FM after FILT
	static constexpr float kModToneHz[kModTones] = {150.f, 300.f, 600.f, 1200.f, 2500.f, 5000.f, 10000.f, 20000.f};
	static constexpr const char* kModToneNames[kModTones] = {"150Hz", "300Hz", "600Hz", "1.2kHz", "2.5kHz", "5kHz", "10kHz", "OPEN"};
	enum Mode { MD_AM, MD_RING, MD_FILT, MD_FM };

	// --- settings (Instrument "pushSound", absent = these) ---
	int width = 100;  // %
	int mono = 0;     // OFF
	int sTone = 0;    // OFF
	int from = AF_OFF;
	int mode = MD_AM;
	int depth = 0;    // %
	int modTone = kModTones - 1;  // OPEN
	int selfCell = -1;  // the machine's own cell (refused); Instrument sets it

	bool isDefault() const {
		SoundStage d;
		return width == d.width && mono == d.mono && sTone == d.sTone && from == d.from && mode == d.mode && depth == d.depth && modTone == d.modTone;
	}
	void settingsFrom(const SoundStage& b) {
		width = b.width;
		mono = b.mono;
		sTone = b.sTone;
		from = b.from;
		mode = b.mode;
		depth = b.depth;
		modTone = b.modTone;
	}
	/// A FROM the stage takes: the machines, VOX IN, INPUT, MASTER, the buses.
	static bool fromOk(int f) { return f == AF_OFF || (f >= AF_MACH1 && f < kAmpFroms); }
	int fromStep(int f, int delta) const {
		const int d = delta > 0 ? 1 : -1;
		for (int k = 0; k < (delta < 0 ? -delta : delta); k++) {
			int next = f + d;
			if (next > AF_OFF && next < AF_MACH1)
				next = d > 0 ? AF_MACH1 : AF_OFF;
			if (next >= AF_MACH1 && next < AF_MACH1 + kRackMachines && next - AF_MACH1 == selfCell)
				next += d;  // not itself
			if (next > AF_OFF && next < AF_MACH1)
				next = AF_OFF;
			if (next < 0 || next >= kAmpFroms)
				break;
			f = next;
		}
		return f;
	}
	int pack() const { return (width & 0xFF) | ((mono & 0xF) << 8) | ((sTone & 0xF) << 12) | ((mode & 0x3) << 16) | ((depth & 0x7F) << 18) | ((modTone & 0xF) << 25); }
	void unpack(int v) {
		SoundStage d;
		width = v & 0xFF;
		mono = (v >> 8) & 0xF;
		sTone = (v >> 12) & 0xF;
		mode = (v >> 16) & 0x3;
		depth = (v >> 18) & 0x7F;
		modTone = (v >> 25) & 0xF;
		if (width > 200)
			width = d.width;
		if (mono >= kMonos)
			mono = d.mono;
		if (sTone >= kTones)
			sTone = d.sTone;
		if (mode >= kModes)
			mode = d.mode;
		if (depth > 100)
			depth = d.depth;
		if (modTone >= kModTones)
			modTone = d.modTone;
	}

	// --- state ---
	float widthNow = 1.f, monoMix = 0.f, toneMix = 0.f, modMix = 0.f, depthNow = 0.f;
	float hp1 = 0.f, hp2 = 0.f, lpS = 0.f;
	float monoC = 0.f, toneC = 0.f;
	int monoSeen = -1, toneSeen = -1;
	float dtSeen = -1.f, glideC = 1.f, fadeStep = 1.f;
	// the modulator
	int64_t seen = -1;
	int same = 0;
	float modLp = 0.f, modPeak = 0.f, modC = 1.f, peakAtk = 1.f, peakRel = 1.f;
	int modToneSeen = -1;
	halfband::Up2<> upL, upR, upM;
	halfband::Down2<> downL, downR;
	float svfIc1[2][2] = {}, svfIc2[2][2] = {};  // FILT: [channel][half-sample]... one TPT SVF a channel at 2x
	float fsHalfDt = 0.f;
	// (lot1512, suite) FM: a delay line a channel at twice the rate (10.7 ms at 48 kHz)
	static constexpr int kFmLen = 1024;
	static constexpr float kFmSeconds = 0.0005f;  // the delay's swing each way at 100 % (an index of 1.4 on 440 Hz)
	float fmBuf[2][kFmLen] = {};
	int fmW = 0;
	float fmRead(int ch, float d) const {  // `d` samples back (>= 1), cubic (Hermite)
		const int i = static_cast<int>(d);
		const float f = d - static_cast<float>(i);
		auto at = [&](int k) { return fmBuf[ch][(fmW - k + kFmLen * 2) & (kFmLen - 1)]; };
		const float xm1 = at(i - 1), x0 = at(i), x1 = at(i + 1), x2 = at(i + 2);
		const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
		return ((c3 * f + c2) * f + c1) * f + x0;
	}
	bool asleep = true;  // nothing to do (the defaults, every glide over)
	VoiceBus* bus = nullptr;  // nullptr = VoiceBus::get()

	static float onePole(float hz, float dt) { return hz > 0.f && dt > 0.f ? 1.f - std::exp(-2.f * 3.14159265f * hz * dt) : 1.f; }

	/// The stage on `l`, `r` (volts), `dt` seconds a sample. Nothing done at rest.
	void process(float& l, float& r, float dt) {
		const bool msWanted = width != 100 || mono != 0 || sTone != 0;
		const bool modWanted = from != AF_OFF && fromOk(from) && depth > 0;
		if (asleep && !msWanted && !modWanted)
			return;
		if (dt != dtSeen) {
			dtSeen = dt;
			glideC = 1.f - std::exp(-dt / 0.010f);
			fadeStep = dt / 0.005f;
			monoSeen = toneSeen = modToneSeen = -1;
			peakAtk = 1.f - std::exp(-dt / 0.005f);
			peakRel = 1.f - std::exp(-dt / 0.200f);
		}
		if (mono != monoSeen) {
			monoSeen = mono;
			if (mono > 0 && mono < kMonos)
				monoC = onePole(kMonoHz[mono], dt);
		}
		if (sTone != toneSeen) {
			toneSeen = sTone;
			if (sTone > 0 && sTone < kTones)
				toneC = onePole(kToneHz[sTone], dt);
		}
		// --- the mid / side ---
		const float wTarget = static_cast<float>(width) * 0.01f;
		widthNow += glideC * (wTarget - widthNow);
		if (std::fabs(widthNow - wTarget) < 1e-5f)
			widthNow = wTarget;
		monoMix += glideC * ((mono > 0 ? 1.f : 0.f) - monoMix);
		toneMix += glideC * ((sTone > 0 ? 1.f : 0.f) - toneMix);
		if (monoMix < 1e-5f && mono == 0)
			monoMix = 0.f;
		if (toneMix < 1e-5f && sTone == 0)
			toneMix = 0.f;
		const bool msOn = widthNow != 1.f || monoMix > 0.f || toneMix > 0.f;
		if (msOn) {
			const float m = 0.5f * (l + r);
			float s = 0.5f * (l - r);
			if (monoMix > 0.f) {  // two one-pole high passes on the side
				hp1 += monoC * (s - hp1);
				const float h1 = s - hp1;
				hp2 += monoC * (h1 - hp2);
				const float h2 = h1 - hp2;
				s += monoMix * (h2 - s);
			}
			else
				hp1 = hp2 = 0.f;
			if (toneMix > 0.f) {
				lpS += toneC * (s - lpS);
				s += toneMix * (lpS - s);
			}
			else
				lpS = s;
			s *= widthNow;
			l = m + s;
			r = m - s;
		}
		// --- the modulation by another sound ---
		modMix += modWanted ? fadeStep : -fadeStep;
		modMix = modMix < 0.f ? 0.f : (modMix > 1.f ? 1.f : modMix);
		depthNow += glideC * (static_cast<float>(depth) * 0.01f - depthNow);
		if (modMix > 0.f) {
			float ml = 0.f, mr = 0.f;
			VoiceBus& b = bus ? *bus : VoiceBus::get();
			b.read(ampFromCell(from), ml, mr, seen, same);
			float y = 0.5f * (ml + mr);
			if (!std::isfinite(y))
				y = 0.f;
			if (modTone != modToneSeen) {
				modToneSeen = modTone;
				modC = mode == MD_FILT || modTone >= kModTones - 1 ? 1.f : onePole(kModToneHz[modTone], dt);
			}
			if (mode != MD_FILT)
				modLp += modC * (y - modLp);
			else
				modLp = y;
			const float a = std::fabs(modLp);
			modPeak += (a > modPeak ? peakAtk : peakRel) * (a - modPeak);
			float yn = modLp / (modPeak > 0.05f ? modPeak : 0.05f);  // levelled
			yn = yn / (1.f + 0.25f * yn * yn);                       // softly limited
			yn = yn > 1.f ? 1.f : (yn < -1.f ? -1.f : yn);
			// twice the rate: carrier and modulator up, the product, down
			float l0, l1, r0, r1, y0, y1;
			upL.process(l, l0, l1);
			upR.process(r, r0, r1);
			upM.process(yn, y0, y1);
			const float d = depthNow;
			float ol0, ol1, or0, or1;
			if (mode == MD_FILT) {
				const float base = kModToneHz[modTone < 0 ? 0 : (modTone >= kModTones ? kModTones - 1 : modTone)];
				ol0 = svf(0, 0, l0, base, d * 4.f * y0, dt);
				or0 = svf(1, 0, r0, base, d * 4.f * y0, dt);
				ol1 = svf(0, 1, l1, base, d * 4.f * y1, dt);
				or1 = svf(1, 1, r1, base, d * 4.f * y1, dt);
			}
			else if (mode == MD_FM) {  // (lot1512, suite) the delay swings with the other sound
				const float centre = kFmSeconds * 2.f / dt;  // samples at twice the rate
				const float dl[2] = {centre * (1.f + d * y0) + 2.f, centre * (1.f + d * y1) + 2.f};
				const float in[2][2] = {{l0, r0}, {l1, r1}};
				float o[2][2];
				for (int h = 0; h < 2; h++) {
					fmBuf[0][fmW] = in[h][0];
					fmBuf[1][fmW] = in[h][1];
					o[h][0] = fmRead(0, dl[h]);
					o[h][1] = fmRead(1, dl[h]);
					fmW = (fmW + 1) & (kFmLen - 1);
				}
				ol0 = o[0][0];
				or0 = o[0][1];
				ol1 = o[1][0];
				or1 = o[1][1];
			}
			else {
				const float g0 = mode == MD_AM ? 1.f + d * y0 : 1.f - d + d * y0 * 1.41421356f;
				const float g1 = mode == MD_AM ? 1.f + d * y1 : 1.f - d + d * y1 * 1.41421356f;
				ol0 = l0 * g0;
				ol1 = l1 * g1;
				or0 = r0 * g0;
				or1 = r1 * g1;
			}
			const float wl = downL.process(ol0, ol1), wr = downR.process(or0, or1);
			l += modMix * (wl - l);
			r += modMix * (wr - r);
		}
		else {
			upL.reset();
			upR.reset();
			upM.reset();
			downL.reset();
			downR.reset();
			modPeak = modLp = 0.f;
			for (auto& c : svfIc1)
				c[0] = c[1] = 0.f;
			for (auto& c : svfIc2)
				c[0] = c[1] = 0.f;
			if (fmW != 0) {  // (lot1512, suite) the FM's line emptied, once
				for (auto& c : fmBuf)
					for (float& x : c)
						x = 0.f;
				fmW = 0;
			}
		}
		asleep = !msWanted && !modWanted && !msOn && modMix <= 0.f;
	}
	/// A TPT state-variable low pass at twice the rate (the chain's two halves share
	/// one filter a channel: `half` only picks the slot of the cutoff's smoothing).
	float svf(int ch, int half, float x, float base, float octaves, float dt) {
		(void) half;
		float fc = base * std::exp2(octaves > 4.f ? 4.f : (octaves < -4.f ? -4.f : octaves));
		const float nyq = 0.24f / (dt * 0.5f);  // under the half of the doubled rate
		fc = fc > nyq ? nyq : (fc < 20.f ? 20.f : fc);
		const float g = std::tan(3.14159265f * fc * dt * 0.5f);
		const float k = 1.f;  // Q 1
		float& ic1 = svfIc1[ch][0];
		float& ic2 = svfIc2[ch][0];
		const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
		const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		return v2;
	}
	bool modOn() const { return modMix > 0.f; }
};

}  // namespace core
