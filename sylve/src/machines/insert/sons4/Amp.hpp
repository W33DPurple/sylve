#pragma once
// (2026-11-18, lot SONS4, agent effets) AMP: an amplifier and its cabinet.
//   preamp   an input high-pass, then two triode stages (asymmetric: the
//            grid conducts on one side, a bias on each), a coupling high-pass
//            and a treble roll-off between them; GAIN drives the first. The
//            stages run at twice the rate (core/Halfband.hpp, as the
//            multiband drive and the FOLD do);
//   tone     BASS (a shelf at 120 Hz), MID (a bell, its centre per model),
//            TREBLE (a shelf at 2.8 kHz), +/-12 dB each;
//   power    a softer, symmetric stage that sags (its gain dips with the
//            level, as a tube rectifier does), LEVEL drives it;
//   PRESENCE a shelf over 4 kHz after the power stage;
//   CAB      OFF (a DI), 1X12 (open back), 2X12, 4X12 (closed), 8X10 (bass),
//            RADIO (a small speaker: 300 Hz .. 3.5 kHz): each a few biquads
//            (its low resonance, its cone break-up, its roll-off).
//   AMP      CLEAN (little gain, a wide mid), CRUNCH, LEAD (a third stage of
//            gain, a mid push), BASS (the input high-pass at 30 Hz, the low
//            end kept clean under the drive).
// The loudness follows what comes in (the level after the cabinet against
// the level before the amp, over a quarter second, -18 .. +12 dB): GAIN and
// LEVEL change the colour, the EQ and the CAB still change the level a
// little. The output stays under 12 V.
// (corr console, A4) GAIN over half: the preamp, the tone and the power stage at
// four times the rate (house/Os4.hpp; 2489 Hz at 5 V, all at the top: what folds
// back -34 -> -79 dB). At half and under: the 2x of before, to the bit.
// For the guitar of CANOPEE (lot 1, PLUCK ELEC) and to dirty a reese or a pad.
#include "Kit4.hpp"
#include "../../../core/Halfband.hpp"
#include "../house/Os4.hpp"  // (corr console, A4)

namespace sons4 {

enum AmpKnob { AM_MODEL, AM_GAIN, AM_BASS, AM_MID, AM_TREBLE, AM_PRESENCE, AM_CAB, AM_LEVEL, kAmpKnobs };
constexpr int kAmpModels = 4;
constexpr const char* kLabelsAmpModel[kAmpModels] = {"CLEAN", "CRUNCH", "LEAD", "BASS"};
constexpr int kAmpCabs = 6;
constexpr const char* kLabelsAmpCab[kAmpCabs] = {"OFF", "1X12", "2X12", "4X12", "8X10", "RADIO"};

struct AmpSide {
	halfband::Up2<> up;
	halfband::Down2<> down;
	Biquad inHp, couple, inter, lead, bass, mid, treble, presence, dcOut;
	Biquad cab[4];
	float sag = 0.f;
	// (corr console, A4) the preamp at four times the rate, GAIN over half
	housefx::Os4 os4;
	Biquad inHp4, couple4, inter4, lead4, bass4, mid4, treble4;
	float sag4 = 0.f;
	void reset4() {
		os4.reset();
		for (Biquad* b : {&inHp4, &couple4, &inter4, &lead4, &bass4, &mid4, &treble4})
			b->reset();
		sag4 = sag;
	}
	void reset() {
		reset4();
		up.reset();
		down.reset();
		for (Biquad* b : {&inHp, &couple, &inter, &lead, &bass, &mid, &treble, &presence, &dcOut})
			b->reset();
		for (Biquad& b : cab)
			b.reset();
		sag = 0.f;
	}
	/// A triode stage: the grid conducts over +bias (soft), the cut-off under.
	static float triode(float x, float bias) {
		x += bias;
		float y = x > 0.f ? std::tanh(x) : std::tanh(0.55f * x) / 0.55f * 0.7f;
		return y - (bias > 0.f ? std::tanh(bias) : std::tanh(0.55f * bias) / 0.55f * 0.7f);
	}
};

struct Amp {
	float sr = 48000.f;
	AmpSide side[2];
	float pin = 0.f, pout = 0.f, gain = 1.f, aPow = 0.f, aSag = 0.f, aSag4 = 0.f;
	int modelFor = -1, cabFor = -1;
	housefx::Os4Switch os4;  // (corr console, A4)
	float bassFor = -9.f, midFor = -9.f, trebleFor = -9.f, presFor = -9.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		aPow = lag(0.25f, sr);
		aSag = lag(0.08f, sr);
		aSag4 = lag(0.08f, 4.f * sr);
		os4.setSampleRate(sr);
		modelFor = cabFor = -1;
		bassFor = midFor = trebleFor = presFor = -9.f;
		reset();
	}
	void reset() {
		side[0].reset();
		side[1].reset();
		os4.reset();
		pin = pout = 0.f;
		gain = 1.f;
	}
	void configure(const float* q) {
		int m = pos(q[AM_MODEL], kAmpModels), cb = pos(q[AM_CAB], kAmpCabs);
		float b = bip(q[AM_BASS]), md = bip(q[AM_MID]), t = bip(q[AM_TREBLE]), p = bip(q[AM_PRESENCE]);
		const float sr2 = 2.f * sr;  // the stages' rate
		static const float midHz[kAmpModels] = {600.f, 750.f, 650.f, 500.f};
		static const float midBase[kAmpModels] = {-2.f, 0.f, 3.f, 0.f};
		for (AmpSide& s : side) {
			if (m != modelFor) {
				s.inHp.set(Biquad::HP, m == 3 ? 30.f : 70.f, 0.7f, sr2);
				s.couple.set(Biquad::HP, m == 3 ? 25.f : 120.f, 0.7f, sr2);
				s.inter.set(Biquad::LP, m == 0 ? 9000.f : 6500.f, 0.7f, sr2);
				s.lead.set(Biquad::HP, 300.f, 0.7f, sr2);
				s.inHp4.set(Biquad::HP, m == 3 ? 30.f : 70.f, 0.7f, 2.f * sr2);  // (corr console, A4)
				s.couple4.set(Biquad::HP, m == 3 ? 25.f : 120.f, 0.7f, 2.f * sr2);
				s.inter4.set(Biquad::LP, m == 0 ? 9000.f : 6500.f, 0.7f, 2.f * sr2);
				s.lead4.set(Biquad::HP, 300.f, 0.7f, 2.f * sr2);
				s.dcOut.set(Biquad::HP, 12.f, 0.7f, sr);
			}
			if (m != modelFor || b != bassFor) {
				s.bass.setGain(Biquad::LSHELF, 120.f, 0.7f, 12.f * b, sr);
				s.bass4.setGain(Biquad::LSHELF, 120.f, 0.7f, 12.f * b, 4.f * sr);  // (corr console, A4)
			}
			if (m != modelFor || md != midFor) {
				s.mid.setGain(Biquad::PEAK, midHz[m], 0.8f, midBase[m] + 12.f * md, sr);
				s.mid4.setGain(Biquad::PEAK, midHz[m], 0.8f, midBase[m] + 12.f * md, 4.f * sr);
			}
			if (m != modelFor || t != trebleFor) {
				s.treble.setGain(Biquad::HSHELF, 2800.f, 0.7f, 12.f * t, sr);
				s.treble4.setGain(Biquad::HSHELF, 2800.f, 0.7f, 12.f * t, 4.f * sr);
			}
			if (p != presFor)
				s.presence.setGain(Biquad::HSHELF, 4000.f, 0.7f, 8.f * p, sr);
			if (cb != cabFor) {
				switch (cb) {
					case 1:  // 1X12 open back
						s.cab[0].set(Biquad::HP, 85.f, 0.9f, sr);
						s.cab[1].setGain(Biquad::PEAK, 2400.f, 1.5f, 4.f, sr);
						s.cab[2].set(Biquad::LP, 5200.f, 0.75f, sr);
						s.cab[3].set(Biquad::LP, 6500.f, 0.6f, sr);
						break;
					case 2:  // 2X12
						s.cab[0].set(Biquad::HP, 75.f, 1.f, sr);
						s.cab[1].setGain(Biquad::PEAK, 2000.f, 1.4f, 3.5f, sr);
						s.cab[2].set(Biquad::LP, 4800.f, 0.75f, sr);
						s.cab[3].set(Biquad::LP, 6000.f, 0.6f, sr);
						break;
					case 3:  // 4X12 closed
						s.cab[0].setGain(Biquad::PEAK, 110.f, 1.2f, 4.f, sr);
						s.cab[1].setGain(Biquad::PEAK, 450.f, 1.f, -3.f, sr);
						s.cab[2].setGain(Biquad::PEAK, 2100.f, 1.6f, 3.f, sr);
						s.cab[3].set(Biquad::LP, 4300.f, 0.8f, sr);
						break;
					case 4:  // 8X10 bass
						s.cab[0].set(Biquad::HP, 38.f, 0.8f, sr);
						s.cab[1].setGain(Biquad::PEAK, 80.f, 1.f, 3.f, sr);
						s.cab[2].setGain(Biquad::PEAK, 800.f, 1.f, 2.f, sr);
						s.cab[3].set(Biquad::LP, 3600.f, 0.8f, sr);
						break;
					case 5:  // RADIO
						s.cab[0].set(Biquad::HP, 320.f, 0.9f, sr);
						s.cab[1].setGain(Biquad::PEAK, 1100.f, 1.2f, 5.f, sr);
						s.cab[2].set(Biquad::LP, 3500.f, 0.9f, sr);
						s.cab[3].set(Biquad::HP, 250.f, 0.7f, sr);
						break;
					default:
						for (Biquad& x : s.cab)
							x.setGain(Biquad::PEAK, 1000.f, 0.7f, 0.f, sr);  // a wire
						break;
				}
				for (Biquad& x : s.cab)
					x.reset();
			}
		}
		modelFor = m;
		cabFor = cb;
		bassFor = b;
		midFor = md;
		trebleFor = t;
		presFor = p;
	}
	void process(float& l, float& r, const float* q, bool mono) {
		configure(q);
		const int m = modelFor;
		static const float gainLo[kAmpModels] = {0.6f, 2.f, 4.f, 1.f}, gainHi[kAmpModels] = {6.f, 40.f, 120.f, 25.f};
		static const float bias1[kAmpModels] = {0.05f, 0.15f, 0.2f, 0.1f};
		const float g1 = expMap(q[AM_GAIN], gainLo[m], gainHi[m]);
		const float lev = expMap(q[AM_LEVEL], 0.4f, 4.f);
		float in[2] = {l, mono ? l : r}, out[2];
		const int sides = mono ? 1 : 2;
		float pIn = 0.f, pOut = 0.f;
		bool to4 = false;
		if (os4.update(q[AM_GAIN], to4))  // (corr console, A4) the path coming in starts clean
			for (AmpSide& s : side) {
				if (to4)
					s.reset4();
				else {
					s.up.reset();
					s.down.reset();
					for (Biquad* b : {&s.inHp, &s.couple, &s.inter, &s.lead, &s.bass, &s.mid, &s.treble})
						b->reset();
					s.sag = s.sag4;
				}
			}
		for (int c = 0; c < sides; c++) {
			AmpSide& s = side[c];
			float x = in[c] * 0.2f;  // +/-5 V -> +/-1
			pIn += in[c] * in[c];
			float y2 = 0.f, y4 = 0.f;
			if (os4.run2()) {
				float u0, u1;
				s.up.process(x, u0, u1);
				float st[2] = {u0, u1};
				for (float& v : st) {
					v = s.inHp.process(v);
					v = AmpSide::triode(v * g1, bias1[m]);
					v = s.inter.process(s.couple.process(v));
					if (m == 2)
						v = AmpSide::triode(s.lead.process(v) * 6.f, 0.25f) * 0.6f + 0.4f * v;
					v = AmpSide::triode(v * (m == 0 ? 1.5f : 3.f), -0.1f);
				}
				y2 = s.down.process(st[0], st[1]);
				y2 = s.treble.process(s.mid.process(s.bass.process(y2)));
				// The power stage: symmetric, it sags with the level.
				float a = std::fabs(y2) * lev;
				s.sag += aSag * (a - s.sag);
				float pg = lev / (1.f + 0.6f * s.sag);
				y2 = std::tanh(y2 * pg) / std::max(0.3f, std::tanh(pg));
			}
			if (os4.run4()) {
				float st[4];
				s.os4.up(x, st);
				for (float& v : st) {
					v = s.inHp4.process(v);
					v = AmpSide::triode(v * g1, bias1[m]);
					v = s.inter4.process(s.couple4.process(v));
					if (m == 2)
						v = AmpSide::triode(s.lead4.process(v) * 6.f, 0.25f) * 0.6f + 0.4f * v;
					v = AmpSide::triode(v * (m == 0 ? 1.5f : 3.f), -0.1f);
					// (the tone and the power stage too: the power stage's curve folds as much)
					v = s.treble4.process(s.mid4.process(s.bass4.process(v)));
					float a = std::fabs(v) * lev;
					s.sag4 += aSag4 * (a - s.sag4);
					float pg = lev / (1.f + 0.6f * s.sag4);
					v = std::tanh(v * pg) / std::max(0.3f, std::tanh(pg));  // (through its antiderivative)
				}
				y4 = s.os4.down(st);
			}
			float y = os4.mix(y2, y4);
			y = s.presence.process(y);
			for (Biquad& b : s.cab)
				y = b.process(y);
			y = s.dcOut.process(y);
			out[c] = y * 5.f;
			pOut += out[c] * out[c];
		}
		pin += aPow * (pIn - pin);
		pout += aPow * (pOut - pout);
		if (pin > 1e-6f) {
			float want = std::sqrt((pin + 1e-9f) / (pout + 1e-9f));
			want = clampf(want, 0.125f, 4.f);
			gain += aPow * 4.f * (want - gain);
		}
		l = knee12(out[0] * gain);
		r = knee12((mono ? out[0] : out[1]) * gain);
	}
};

}  // namespace sons4
