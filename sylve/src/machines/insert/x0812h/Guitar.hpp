#pragma once
// (2026-12-09, lot 0812H entree) The Guitar family: three inserts for a guitar
// or a microphone that comes into a channel of Core (a cable from Rack's Audio
// module into Ch 1-8), appended after PANHARM (core/Insert.hpp: the numbers
// saved before do not move; the keys are saved anyway):
//   GTR AMP   a valve preamp: an input stage, two or three triode stages (each
//             one inverts, its grid conducts on one side), the passive tone
//             stack of the amps (bass, middle, treble: the Fender / Marshall
//             network of three pots, its analog transfer taken to the digital
//             one, Yeh and Smith), a push-pull power stage that sags. Three
//             characters: CLEAN (a black-face: high headroom, the scooped
//             mid), CRUNCH (a plexi: two stages, a tight low end), LEAD (a
//             third stage, a mid push). The stages and the stack run at twice
//             the rate (core/Halfband.hpp). Its own CAB (OFF, 1X12, 2X12,
//             4X12: GTR CAB's near mic) and GATE (in front of it: the noise of
//             the guitar shut between the notes), so one slot makes a whole rig
//             and slot B stays free for an echo or a reverb.
//   GTR CAB   a speaker cabinet without a file: its box resonance and the
//             open / closed back, the cone's break-up and its notch, the
//             roll-off, the mic NEAR (its proximity bass) or FAR (the other
//             cones a little later, a small room), on or off AXIS, LOW CUT,
//             HIGH CUT. Linear: a few biquads and a short line.
//   GTR GATE  the HARDGATE of the inserts (fix5::HardGate) set for a guitar:
//             fast attack, 20 ms hold, the side chain over 60 Hz (the hum
//             does not open it); THRESH, RELEASE, RANGE.
// Each is made on the UI thread the first time it is wanted (sons4::Lazy) and
// kept until the insert goes. Nothing allocates in process(). A mono sound
// (l == r: a guitar in IN L only) runs once. Measured, not heard
// (tests/test_lot0812h_entree_inserts.cpp).
#include "../sons4/Kit4.hpp"
#include "../fix5/HardGate.hpp"
#include "../../../core/Halfband.hpp"
#include "../house/Os4.hpp"  // (corr console, A4)
#include "../../../core/FastMath.hpp"

#include <cmath>
#include <cstring>

namespace insgtr {

using sons4::Biquad;

enum Place { P_AMP, P_CAB, P_GATE, kGtrFx };

// --- the settings ---------------------------------------------------------------------------
enum AmpKnob { A_CHAR, A_GAIN, A_BASS, A_MID, A_TREBLE, A_VOLUME, A_CAB, A_GATE, kAmpKnobs };
constexpr int kChars = 3;
constexpr const char* kLabelsChar[kChars] = {"CLEAN", "CRUNCH", "LEAD"};
constexpr int kAmpCabs = 4;
constexpr const char* kLabelsAmpCab[kAmpCabs] = {"OFF", "1X12", "2X12", "4X12"};
enum CabKnob { C_CAB, C_MIC, C_AXIS, C_ROOM, C_LEVEL, C_LOWCUT, C_HIGHCUT, kCabKnobs };
constexpr int kCabs = 3;
constexpr const char* kLabelsCab[kCabs] = {"1X12", "2X12", "4X12"};
constexpr int kMics = 2;
constexpr const char* kLabelsMic[kMics] = {"NEAR", "FAR"};
enum GateKnob { G_THRESH, G_RELEASE, G_RANGE, kGateKnobs };

// --- the tone stack -------------------------------------------------------------------------
/// The passive tone stack of the guitar amps (the Fender 5F6-A / Marshall
/// 1959 network: TREBLE, BASS, MIDDLE pots, three capacitors, a slope
/// resistor), its third-order analog transfer (D. T. Yeh, J. O. Smith, "Discretization
/// of the '59 Fender Bassman tone stack", DAFx 2006), taken to the digital
/// one by the bilinear transform. In double: its poles sit near 1 at twice
/// the rate.
struct ToneStack {
	double b[4] = {1, 0, 0, 0}, a[4] = {1, 0, 0, 0};
	double z[3] = {0, 0, 0};
	struct Parts {
		double R1, R2, R3, R4, C1, C2, C3;
	};
	static Parts fender() { return {250e3, 1e6, 25e3, 56e3, 250e-12, 20e-9, 20e-9}; }
	static Parts marshall() { return {220e3, 1e6, 22e3, 33e3, 470e-12, 22e-9, 22e-9}; }
	/// The analog coefficients (s^0..s^3) for pots t, m, l (0..1).
	static void analog(const Parts& p, double t, double m, double l, double* B, double* A) {
		const double R1 = p.R1, R2 = p.R2, R3 = p.R3, R4 = p.R4, C1 = p.C1, C2 = p.C2, C3 = p.C3;
		B[0] = 0.0;
		B[1] = t * C1 * R1 + m * C3 * R3 + l * (C1 * R2 + C2 * R2) + (C1 * R3 + C2 * R3);
		B[2] = t * (C1 * C2 * R1 * R4 + C1 * C3 * R1 * R4) - m * m * (C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) +
		       m * (C1 * C3 * R1 * R3 + C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) +
		       l * (C1 * C2 * R1 * R2 + C1 * C2 * R2 * R4 + C1 * C3 * R2 * R4) + l * m * (C1 * C3 * R2 * R3 + C2 * C3 * R2 * R3) +
		       (C1 * C2 * R1 * R3 + C1 * C2 * R3 * R4 + C1 * C3 * R3 * R4);
		B[3] = l * m * (C1 * C2 * C3 * R1 * R2 * R3 + C1 * C2 * C3 * R2 * R3 * R4) -
		       m * m * (C1 * C2 * C3 * R1 * R3 * R3 + C1 * C2 * C3 * R3 * R3 * R4) +
		       m * (C1 * C2 * C3 * R1 * R3 * R3 + C1 * C2 * C3 * R3 * R3 * R4) + t * C1 * C2 * C3 * R1 * R3 * R4 -
		       t * m * C1 * C2 * C3 * R1 * R3 * R4 + t * l * C1 * C2 * C3 * R1 * R2 * R4;
		A[0] = 1.0;
		A[1] = (C1 * R1 + C1 * R3 + C2 * R3 + C2 * R4 + C3 * R4) + m * C3 * R3 + l * (C1 * R2 + C2 * R2);
		A[2] = m * (C1 * C3 * R1 * R3 - C2 * C3 * R3 * R4 + C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) +
		       l * m * (C1 * C3 * R2 * R3 + C2 * C3 * R2 * R3) - m * m * (C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) +
		       l * (C1 * C2 * R2 * R4 + C1 * C2 * R1 * R2 + C1 * C3 * R2 * R4 + C2 * C3 * R2 * R4) +
		       (C1 * C2 * R1 * R4 + C1 * C3 * R1 * R4 + C1 * C2 * R3 * R4 + C1 * C2 * R1 * R3 + C1 * C3 * R3 * R4 + C2 * C3 * R3 * R4);
		A[3] = l * m * (C1 * C2 * C3 * R1 * R2 * R3 + C1 * C2 * C3 * R2 * R3 * R4) -
		       m * m * (C1 * C2 * C3 * R1 * R3 * R3 + C1 * C2 * C3 * R3 * R3 * R4) +
		       m * (C1 * C2 * C3 * R3 * R3 * R4 + C1 * C2 * C3 * R1 * R3 * R3 - C1 * C2 * C3 * R1 * R3 * R4) +
		       l * C1 * C2 * C3 * R1 * R2 * R4 + C1 * C2 * C3 * R1 * R3 * R4;
	}
	/// The digital filter at rate `fs`.
	void set(const Parts& p, double t, double m, double l, double fs) {
		t = t < 0.001 ? 0.001 : (t > 0.999 ? 0.999 : t);
		m = m < 0.001 ? 0.001 : (m > 0.999 ? 0.999 : m);
		l = l < 0.001 ? 0.001 : (l > 0.999 ? 0.999 : l);
		double B[4], A[4];
		analog(p, t, m, l, B, A);
		// s = c (1 - z^-1) / (1 + z^-1): s^k -> c^k (1 - z^-1)^k (1 + z^-1)^(3 - k).
		static const double T[4][4] = {{1, 3, 3, 1}, {1, 1, -1, -1}, {1, -1, -1, 1}, {1, -3, 3, -1}};
		const double c = 2.0 * fs;
		double nb[4] = {0, 0, 0, 0}, na[4] = {0, 0, 0, 0}, ck = 1.0;
		for (int k = 0; k < 4; k++) {
			for (int j = 0; j < 4; j++) {
				nb[j] += B[k] * ck * T[k][j];
				na[j] += A[k] * ck * T[k][j];
			}
			ck *= c;
		}
		for (int j = 0; j < 4; j++) {
			b[j] = nb[j] / na[0];
			a[j] = na[j] / na[0];
		}
	}
	void reset() { z[0] = z[1] = z[2] = 0.0; }
	float process(float xf) {
		double x = xf;
		double y = b[0] * x + z[0];
		z[0] = b[1] * x - a[1] * y + z[1];
		z[1] = b[2] * x - a[2] * y + z[2];
		z[2] = b[3] * x - a[3] * y;
		return static_cast<float>(y);
	}
	/// |H| at `hz` (rate `fs`), for the level of the stack.
	double gainAt(double hz, double fs) const {
		double w = 2.0 * 3.14159265358979 * hz / fs;
		double nr = 0, ni = 0, dr = 0, di = 0;
		for (int k = 0; k < 4; k++) {
			nr += b[k] * std::cos(-w * k);
			ni += b[k] * std::sin(-w * k);
			dr += a[k] * std::cos(-w * k);
			di += a[k] * std::sin(-w * k);
		}
		return std::sqrt((nr * nr + ni * ni) / (dr * dr + di * di + 1e-300));
	}
};

// --- the cabinet ----------------------------------------------------------------------------
/// What GTR CAB (and GTR AMP's CAB) does to one side.
struct CabSide {
	static constexpr int kLine = 4096;  // 21 ms at 192 kHz: the room's reflections
	Biquad hp, res, mid, brk, notch, lp1, lp2, axis, prox, lowCut, highCut;
	float line[kLine] = {};
	int w = 0;
	float roomLp = 0.f;
	void reset() {
		for (Biquad* q : {&hp, &res, &mid, &brk, &notch, &lp1, &lp2, &axis, &prox, &lowCut, &highCut})
			q->reset();
		std::memset(line, 0, sizeof(line));
		w = 0;
		roomLp = 0.f;
	}
};
/// The settings of a cabinet as numbers (from GTR CAB's knobs, or GTR AMP's CAB).
struct CabSet {
	int cab = 1;
	int mic = 0;
	float axis = 0.2f, room = 0.f, lowCut = 0.f, highCut = 1.f;
	bool operator==(const CabSet& o) const {
		return cab == o.cab && mic == o.mic && axis == o.axis && room == o.room && lowCut == o.lowCut && highCut == o.highCut;
	}
};
struct Cabinet {
	float sr = 48000.f;
	CabSide side[2];
	CabSet now;
	bool made = false;
	float makeup = 1.f, roomGain = 0.f, lpCoef = 0.f;
	int tap[3] = {1, 1, 1}, cone = 0;
	float tapG[3] = {0.f, 0.f, 0.f};

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		made = false;
		reset();
	}
	void reset() {
		side[0].reset();
		side[1].reset();
	}
	void configure(const CabSet& c) {
		if (made && c == now)
			return;
		made = true;
		now = c;
		// cab: 0 = 1X12 open back, 1 = 2X12 half open, 2 = 4X12 closed
		static const float hpHz[kCabs] = {82.f, 72.f, 62.f}, hpQ[kCabs] = {0.75f, 0.85f, 1.f};
		static const float resHz[kCabs] = {105.f, 98.f, 110.f}, resDb[kCabs] = {2.5f, 3.5f, 5.5f}, resQ[kCabs] = {1.f, 1.3f, 1.7f};
		static const float midHz[kCabs] = {1300.f, 650.f, 420.f}, midDb[kCabs] = {2.f, -1.5f, -3.f};
		static const float brkHz[kCabs] = {2800.f, 2300.f, 2000.f}, brkDb[kCabs] = {5.f, 4.f, 4.5f};
		static const float notchHz[kCabs] = {4700.f, 4300.f, 3900.f};
		static const float lpHz[kCabs] = {5600.f, 4900.f, 4400.f};
		static const float coneMs[kCabs] = {0.f, 0.15f, 0.22f};  // FAR: the other cones, later
		static const float makeDb[kCabs] = {-2.f, -2.f, -2.5f};
		const int k = c.cab < 0 ? 0 : (c.cab >= kCabs ? kCabs - 1 : c.cab);
		const float ax = sons4::clamp01(c.axis);
		const bool far = c.mic == 1;
		const float lpAt = lpHz[k] * (1.f - 0.3f * ax) * (far ? 0.85f : 1.f);
		for (CabSide& s : side) {
			s.hp.set(Biquad::HP, hpHz[k], hpQ[k], sr);
			s.res.setGain(Biquad::PEAK, resHz[k], resQ[k], resDb[k] - (far ? 1.5f : 0.f), sr);
			s.mid.setGain(Biquad::PEAK, midHz[k], 0.9f, midDb[k], sr);
			s.brk.setGain(Biquad::PEAK, brkHz[k] * (1.f - 0.15f * ax), 1.8f, brkDb[k] * (1.f - 0.5f * ax), sr);
			s.notch.setGain(Biquad::PEAK, notchHz[k], 3.f, -7.f, sr);
			s.lp1.set(Biquad::LP, lpAt, 0.9f, sr);
			s.lp2.set(Biquad::LP, lpAt * 1.15f, 0.6f, sr);
			s.axis.setGain(Biquad::HSHELF, 2500.f, 0.7f, -9.f * ax, sr);
			s.prox.setGain(Biquad::LSHELF, 160.f, 0.7f, far ? -1.f : 3.f, sr);
			s.lowCut.set(Biquad::HP, sons4::expMap(c.lowCut, 20.f, 250.f), 0.7071f, sr);
			s.highCut.set(Biquad::LP, sons4::expMap(c.highCut, 2000.f, 18000.f), 0.7071f, sr);
		}
		// FAR: the room (three reflections, darker), and the other cones.
		static const float tapMs[3] = {3.1f, 5.7f, 8.9f};
		static const float tapBase[3] = {0.45f, 0.3f, 0.2f};
		const float room = sons4::clamp01(c.room) * (far ? 1.f : 0.3f);
		for (int i = 0; i < 3; i++) {
			tap[i] = static_cast<int>(tapMs[i] * (k == 2 ? 1.3f : 1.f) * 0.001f * sr);
			tap[i] = tap[i] < 1 ? 1 : (tap[i] >= CabSide::kLine ? CabSide::kLine - 1 : tap[i]);
			tapG[i] = tapBase[i] * room;
		}
		cone = far ? static_cast<int>(coneMs[k] * 0.001f * sr) : 0;
		roomGain = room;
		lpCoef = sons4::lag(1.f / (2.f * sons4::kPi * 4000.f), sr);
		// The level: a guitar's sound through it at about the level it came
		// (the roll-off takes the fizz away; the room adds a little).
		makeup = sons4::dbToGain(makeDb[k] - (far ? 0.f : 1.f)) / (1.f + 0.5f * room);
	}
	float run(CabSide& s, float x) {
		float y = s.hp.process(x);
		y = s.res.process(y);
		y = s.mid.process(y);
		y = s.brk.process(y);
		y = s.notch.process(y);
		y = s.lp1.process(y);
		y = s.lp2.process(y);
		y = s.axis.process(y);
		y = s.prox.process(y);
		y = s.lowCut.process(y);
		y = s.highCut.process(y);
		if (cone > 0 || roomGain > 0.f) {
			s.line[s.w] = y;
			auto at = [&](int d) { return s.line[(s.w - d + CabSide::kLine) & (CabSide::kLine - 1)]; };
			float out = y;
			if (cone > 0)
				out = 0.6f * y + 0.4f * at(cone);
			if (roomGain > 0.f) {
				float refl = tapG[0] * at(tap[0]) + tapG[1] * at(tap[1]) + tapG[2] * at(tap[2]);
				s.roomLp += lpCoef * (refl - s.roomLp);
				out += s.roomLp;
			}
			s.w = (s.w + 1) & (CabSide::kLine - 1);
			y = out;
		}
		return y * makeup;
	}
};

// --- GTR AMP -------------------------------------------------------------------------------
struct AmpSide {
	halfband::Up2<> up;
	halfband::Down2<> down;
	Biquad inHp, couple1, miller1, couple2, miller2, lead, leadLp, dcOut;
	ToneStack stack;
	float sag = 0.f;
	// (corr console, A4) the same stages at four times the rate, GAIN over half
	housefx::Os4 os4;
	Biquad inHp4, couple14, miller14, couple24, miller24, lead4, leadLp4;
	ToneStack stack4;
	float sag4 = 0.f;
	void reset4() {
		os4.reset();
		for (Biquad* q : {&inHp4, &couple14, &miller14, &couple24, &miller24, &lead4, &leadLp4})
			q->reset();
		stack4.reset();
		sag4 = sag;
	}
	void reset2() {
		up.reset();
		down.reset();
		for (Biquad* q : {&inHp, &couple1, &miller1, &couple2, &miller2, &lead, &leadLp})
			q->reset();
		stack.reset();
		sag = sag4;
	}
	void reset() {
		up.reset();
		down.reset();
		for (Biquad* q : {&inHp, &couple1, &miller1, &couple2, &miller2, &lead, &leadLp, &dcOut})
			q->reset();
		stack.reset();
		sag = 0.f;
		reset4();
	}
};

/// A triode stage that inverts: the grid conducts over its bias (soft, up to
/// 1), the valve cuts off under it (harder, sooner): even harmonics, and each
/// stage bends the other side.
inline float triode(float x, float bias) {
	float u = x + bias;
	float y = u > 0.f ? core::fast::tanh(u) : core::fast::tanh(1.6f * u) * 0.625f;
	float y0 = bias > 0.f ? core::fast::tanh(bias) : core::fast::tanh(1.6f * bias) * 0.625f;
	return y0 - y;
}

struct GtrAmp {
	float sr = 48000.f;
	AmpSide side[2];
	bool side1Stale = false;
	Cabinet cab;
	fix5::HardGate gate;
	int charFor = -1;
	float bassFor = -1.f, midFor = -1.f, trebleFor = -1.f;
	float stackNorm = 1.f, aSag = 0.f, aSag4 = 0.f;
	housefx::Os4Switch os4;  // (corr console, A4)

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		cab.setSampleRate(sr);
		gate.setSampleRate(sr);
		aSag = sons4::lag(0.12f, 2.f * sr);
		aSag4 = sons4::lag(0.12f, 4.f * sr);
		os4.setSampleRate(sr);
		charFor = -1;
		reset();
	}
	void reset() {
		side[0].reset();
		side[1].reset();
		side1Stale = false;
		cab.reset();
		gate.reset();
		os4.reset();
	}
	/// The samples its half-band delays the sound by (measured, the test).
	static int latency() { return 10; }  // (corr2 console, A7) 10 measured (was 5: MIX 50 % hollowed 4 kHz by -14.8 dB)
	/// (corr2 console, A7) The path that plays: 2x 10 samples at 48 kHz, 4x (the
	/// gain over the half, os4.hi) 11 (finale2_effets align, a sweep of the dry's delay).
	int latencyNow() const { return os4.hi ? 11 : 10; }

	void configure(const float* q) {
		const int ch = sons4::pos(q[A_CHAR], kChars);
		const float b = sons4::clamp01(q[A_BASS]), m = sons4::clamp01(q[A_MID]), t = sons4::clamp01(q[A_TREBLE]);
		const float sr2 = 2.f * sr;
		if (ch != charFor) {
			static const float inHz[kChars] = {25.f, 60.f, 90.f};
			static const float c1Hz[kChars] = {35.f, 140.f, 180.f};
			static const float m1Hz[kChars] = {12000.f, 9000.f, 7000.f};
			static const float c2Hz[kChars] = {30.f, 70.f, 110.f};
			static const float m2Hz[kChars] = {14000.f, 8000.f, 6500.f};
			for (AmpSide& s : side) {
				s.inHp.set(Biquad::HP, inHz[ch], 0.7071f, sr2);
				s.couple1.set(Biquad::HP, c1Hz[ch], 0.7071f, sr2);
				s.miller1.set(Biquad::LP, m1Hz[ch], 0.7071f, sr2);
				s.couple2.set(Biquad::HP, c2Hz[ch], 0.7071f, sr2);
				s.miller2.set(Biquad::LP, m2Hz[ch], 0.7071f, sr2);
				s.lead.set(Biquad::HP, 320.f, 0.7071f, sr2);
				s.leadLp.set(Biquad::LP, 5200.f, 0.7071f, sr2);
				s.inHp4.set(Biquad::HP, inHz[ch], 0.7071f, 2.f * sr2);  // (corr console, A4)
				s.couple14.set(Biquad::HP, c1Hz[ch], 0.7071f, 2.f * sr2);
				s.miller14.set(Biquad::LP, m1Hz[ch], 0.7071f, 2.f * sr2);
				s.couple24.set(Biquad::HP, c2Hz[ch], 0.7071f, 2.f * sr2);
				s.miller24.set(Biquad::LP, m2Hz[ch], 0.7071f, 2.f * sr2);
				s.lead4.set(Biquad::HP, 320.f, 0.7071f, 2.f * sr2);
				s.leadLp4.set(Biquad::LP, 5200.f, 0.7071f, 2.f * sr2);
				s.dcOut.set(Biquad::HP, 10.f, 0.7071f, sr);
			}
		}
		if (ch != charFor || b != bassFor || m != midFor || t != trebleFor) {
			// The pots: BASS an audio taper, MIDDLE and TREBLE linear (as the amps).
			const ToneStack::Parts p = ch == 0 ? ToneStack::fender() : ToneStack::marshall();
			const double l = static_cast<double>(b) * b;
			for (AmpSide& s : side) {
				s.stack.set(p, t, m, l, sr2);
				s.stack4.set(p, t, m, l, 2.f * sr2);  // (corr console, A4)
			}
			if (ch != charFor) {
				// The stack loses 10-20 dB: brought back by its loss at noon (the
				// knobs then colour, as on the amp).
				ToneStack ref;
				ref.set(p, 0.5, 0.5, 0.25, sr2);
				double g = (ref.gainAt(120.0, sr2) + ref.gainAt(700.0, sr2) + ref.gainAt(2500.0, sr2)) / 3.0;
				stackNorm = static_cast<float>(1.0 / (g > 1e-4 ? g : 1e-4));
			}
		}
		charFor = ch;
		bassFor = b;
		midFor = m;
		trebleFor = t;
	}

	/// One side at twice the rate: the sample `x` (already scaled, 10 V = 1).
	float runSide(AmpSide& s, float x, float g1, int ch, float drive) {
		if (!os4.run2())
			return s.dcOut.process(runSide4(s, x, g1, ch, drive));
		if (os4.run4())  // (corr console, A4) crossing: both, crossfaded
			return s.dcOut.process(os4.mix(runSide2(s, x, g1, ch, drive), runSide4(s, x, g1, ch, drive)));
		return s.dcOut.process(runSide2(s, x, g1, ch, drive));
	}
	/// (corr console, A4) The same at four times the rate.
	float runSide4(AmpSide& s, float x, float g1, int ch, float drive) {
		float u[4];
		s.os4.up(x, u);
		static const float bias1[kChars] = {0.08f, 0.18f, 0.22f};
		static const float g2[kChars] = {1.3f, 3.2f, 4.f};
		for (float& v : u) {
			v = s.inHp4.process(v);
			v = triode(v * g1, bias1[ch]);
			v = s.miller14.process(s.couple14.process(v));
			v = triode(v * g2[ch], -0.12f);
			v = s.miller24.process(s.couple24.process(v));
			if (ch == 2)
				v = s.leadLp4.process(triode(s.lead4.process(v) * 5.f, 0.25f)) * 0.7f + 0.3f * v;
			v = s.stack4.process(v) * stackNorm;
			float a = std::fabs(v);
			s.sag4 += aSag4 * (a - s.sag4);
			float pg = drive / (1.f + 0.5f * s.sag4);
			v = core::fast::tanh(v * pg) / pg;
		}
		return s.os4.down(u);
	}
	/// The 2x path (before corr console: runSide itself).
	float runSide2(AmpSide& s, float x, float g1, int ch, float drive) {
		float u[2];
		s.up.process(x, u[0], u[1]);
		static const float bias1[kChars] = {0.08f, 0.18f, 0.22f};
		static const float g2[kChars] = {1.3f, 3.2f, 4.f};
		for (float& v : u) {
			v = s.inHp.process(v);
			v = triode(v * g1, bias1[ch]);
			v = s.miller1.process(s.couple1.process(v));
			v = triode(v * g2[ch], -0.12f);
			v = s.miller2.process(s.couple2.process(v));
			if (ch == 2)
				v = s.leadLp.process(triode(s.lead.process(v) * 5.f, 0.25f)) * 0.7f + 0.3f * v;
			v = s.stack.process(v) * stackNorm;
			// The power stage: push-pull (symmetric), its supply sags under the level.
			float a = std::fabs(v);
			s.sag += aSag * (a - s.sag);
			float pg = drive / (1.f + 0.5f * s.sag);
			v = core::fast::tanh(v * pg) / pg;
		}
		return s.down.process(u[0], u[1]);
	}

	void process(float& l, float& r, const float* q, bool mono) {
		configure(q);
		const int ch = charFor;
		// GATE in front (the noise of what comes in, shut between the notes).
		const float gk = sons4::clamp01(q[A_GATE]);
		if (gk > 0.f) {
			float gq[fix5::kGateKnobs] = {0.7f * gk, 0.6f, 0.1f, 0.05f, 0.55f, 1.f};
			gate.process(l, r, gq, mono || l == r);
		}
		static const float gainLo[kChars] = {1.f, 3.f, 6.f}, gainHi[kChars] = {9.f, 60.f, 180.f};
		static const float drive[kChars] = {0.7f, 1.1f, 1.3f};
		// The level: a guitar at -12 dBFS comes out at about its level at noon.
		static const float outV[kChars] = {2.1f, 1.35f, 2.2f};
		const float g1 = sons4::expMap(q[A_GAIN], gainLo[ch], gainHi[ch]);
		const float vol = sons4::clamp01(q[A_VOLUME]);
		const float volDb = vol < 0.5f ? -30.f * (1.f - 2.f * vol) : 12.f * (2.f * vol - 1.f);
		const float outG = outV[ch] * sons4::dbToGain(volDb);
		const bool one = mono || l == r;
		bool to4 = false;
		if (os4.update(sons4::clamp01(q[A_GAIN]), to4))  // (corr console, A4) the path coming in starts clean
			for (AmpSide& s : side) {
				if (to4)
					s.reset4();
				else
					s.reset2();
			}
		if (!one && side1Stale) {
			side[1] = side[0];  // a stereo sound after a mono one: from where the left is
			cab.side[1] = cab.side[0];
			side1Stale = false;
		}
		float yl = runSide(side[0], l * 0.1f, g1, ch, drive[ch]);
		float yr = yl;
		if (one)
			side1Stale = true;
		else
			yr = runSide(side[1], r * 0.1f, g1, ch, drive[ch]);
		const int c = sons4::pos(q[A_CAB], kAmpCabs);
		if (c > 0) {
			CabSet cs;
			cs.cab = c - 1;
			cab.configure(cs);
			yl = cab.run(cab.side[0], yl);
			yr = one ? yl : cab.run(cab.side[1], yr);
		}
		l = sons4::knee12(yl * outG);
		r = one ? l : sons4::knee12(yr * outG);
	}
};

// --- GTR CAB ------------------------------------------------------------------------------
struct GtrCab {
	Cabinet cab;
	bool side1Stale = false;
	void setSampleRate(float rate) { cab.setSampleRate(rate); }
	void reset() {
		cab.reset();
		side1Stale = false;
	}
	static int latency() { return 0; }
	void process(float& l, float& r, const float* q, bool mono) {
		CabSet cs;
		cs.cab = sons4::pos(q[C_CAB], kCabs);
		cs.mic = sons4::pos(q[C_MIC], kMics);
		cs.axis = q[C_AXIS];
		cs.room = q[C_ROOM];
		cs.lowCut = q[C_LOWCUT];
		cs.highCut = q[C_HIGHCUT];
		cab.configure(cs);
		const float g = sons4::dbToGain(24.f * (sons4::clamp01(q[C_LEVEL]) - 0.5f));  // +/-12 dB
		const bool one = mono || l == r;
		if (!one && side1Stale) {
			cab.side[1] = cab.side[0];  // from where the left is
			side1Stale = false;
		}
		float yl = cab.run(cab.side[0], l);
		float yr = yl;
		if (one)
			side1Stale = true;
		else
			yr = cab.run(cab.side[1], r);
		l = sons4::knee12(yl * g);
		r = one ? l : sons4::knee12(yr * g);
	}
};

// --- GTR GATE -----------------------------------------------------------------------------
struct GtrGate {
	fix5::HardGate gate;
	void setSampleRate(float rate) { gate.setSampleRate(rate); }
	void reset() { gate.reset(); }
	static int latency() { return 0; }
	void process(float& l, float& r, const float* q, bool mono) {
		// fix5::HardGate's knobs: THRESH, RANGE, ATTACK (0.15 ms), HOLD (20 ms), RELEASE, SC HP 60 Hz.
		float gq[fix5::kGateKnobs] = {q[G_THRESH], q[G_RANGE], 0.08f, 0.04f, q[G_RELEASE], 1.f};
		gate.process(l, r, gq, mono || l == r);
	}
};

// --- the three, for core::Insert ------------------------------------------------------------
struct InsertFx {
	sons4::Lazy<GtrAmp> amp;
	sons4::Lazy<GtrCab> cab;
	sons4::Lazy<GtrGate> gate;

	template <class F>
	void each(F f) {
		f(P_AMP, amp);
		f(P_CAB, cab);
		f(P_GATE, gate);
	}
	/// UI thread: makes what is chosen (by the insert's slot A, the menu).
	void serviceUi(int chosen, int asked, float sr) {
		each([&](int p, auto& z) { z.service(chosen == p || asked == p, sr); });
	}
	bool ready(int p) {
		bool ok = true;
		each([&](int k, auto& z) {
			if (k == p)
				ok = z.take();
		});
		return ok;
	}
	void setSampleRate(float sr) {
		each([&](int, auto& z) {
			if (z.audio)
				z.audio->setSampleRate(sr);
		});
	}
	void reset(int p) {
		each([&](int k, auto& z) {
			if ((k == p || p < 0) && z.audio)
				z.audio->reset();
		});
	}
	int latency(int p) { return p == P_AMP ? GtrAmp::latency() : 0; }
	/// (corr2 console, A7) As it plays now (GTR AMP's 2x / 4x path), -1 = as latency().
	int latencyNow(int p) const { return p == P_AMP && amp.audio ? amp.audio->latencyNow() : -1; }
	void process(int p, float& l, float& r, const float* q, bool mono) {
		switch (p) {
			case P_AMP:
				if (amp.audio)
					amp.audio->process(l, r, q, mono);
				break;
			case P_CAB:
				if (cab.audio)
					cab.audio->process(l, r, q, mono);
				break;
			case P_GATE:
				if (gate.audio)
					gate.audio->process(l, r, q, mono);
				break;
			default: break;
		}
	}
};

/// Seconds of nothing in and out before place `p` may sleep: the cab's room
/// (9 ms at most); the others at once.
inline float idleSeconds(int) { return 0.05f; }
/// How far over what comes in the wet side may go: +6 dB (a drive is louder
/// than a clean guitar), the gate unity.
inline float allow(int p) { return p == P_GATE ? 1.f : 2.f; }
/// Brought up when far under what comes in: none.
inline float lift(int) { return 1.f; }

}  // namespace insgtr

/// The three entries of core::kInsertSpecs (expanded there, after the lot 0312 ones).
#define X0812H_INSERT_SPECS                                                                                           \
	{"GTRAMP", "GTR AMP", "Guitar Amp (valve preamp, tone stack, power stage)", IFAM_GUITAR, 8,                       \
	 {{"CHAR", "CHAR", 1.f, insgtr::kChars, insgtr::kLabelsChar},                                                     \
	  {"GAIN", "GAIN", 0.5f, 0, nullptr},                                                                             \
	  {"BASS", "BASS", 0.5f, 0, nullptr},                                                                             \
	  {"MID", "MID", 0.5f, 0, nullptr},                                                                               \
	  {"TREBLE", "TREBLE", 0.5f, 0, nullptr},                                                                         \
	  {"VOLUME", "VOLUME", 0.5f, 0, nullptr},                                                                         \
	  {"CAB", "CAB", 2.f, insgtr::kAmpCabs, insgtr::kLabelsAmpCab},                                                   \
	  {"GATE", "GATE", 0.f, 0, nullptr}},                                                                             \
	 {1, 2, 3, 4, 5}},                                                                                                \
	{"GTRCAB", "GTR CAB", "Guitar Cabinet (1x12, 2x12, 4x12; mic near / far)", IFAM_GUITAR, 7,                        \
	 {{"CAB", "CAB", 1.f, insgtr::kCabs, insgtr::kLabelsCab},                                                         \
	  {"MIC", "MIC", 0.f, insgtr::kMics, insgtr::kLabelsMic},                                                         \
	  {"AXIS", "AXIS", 0.2f, 0, nullptr},                                                                             \
	  {"ROOM", "ROOM", 0.3f, 0, nullptr},                                                                             \
	  {"LEVEL", "LEVEL", 0.5f, 0, kInsertBipolar},                                                                    \
	  {"LOWCUT", "LOW CUT", 0.f, 0, nullptr},                                                                         \
	  {"HIGHCUT", "HIGH CUT", 1.f, 0, nullptr}},                                                                      \
	 {0, 1, 2, 3, 4}},                                                                                                \
	{"GTRGATE", "GTR GATE", "Guitar Noise Gate (threshold, release)", IFAM_GUITAR, 3,                                \
	 {{"THRESH", "THRESH", 0.35f, 0, nullptr},                                                                        \
	  {"RELEASE", "RELEASE", 0.45f, 0, nullptr},                                                                      \
	  {"RANGE", "RANGE", 0.75f, 0, nullptr}},                                                                         \
	 {0, 1, 2, -1, -1}}
