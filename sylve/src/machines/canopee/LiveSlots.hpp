#pragma once
// CANOPÉE — (lot 7) the common page of the instruments whose knobs have no such
// place: the CZ-101 (envelopes of eight steps, a DCW for a filter) and the DX7
// (the brightness of FM is how loud its modulators are).
//
// For the others a slot is a fixed list of params (kCommon). Here the list
// follows the sound: which line of the CZ is heard, where its envelope peaks,
// which step holds; which operators of the DX7 modulate in the algorithm
// chosen. liveSlot() reads it from the values it is given (a host, a snapshot,
// the sound under a lock) each time the control is read or moved, never by
// sample. As on the fixed ones there is no copy: the params moved are those of
// the ENV pages, which show them moved.
//
// CZ-101, the lines heard only. Its rates are times: 99 the shortest, the time
// doubles every 6.7 less. The same amount off several rates makes all these
// steps longer by the same factor: the shape stays.
//   Attack   the rates up to the highest level (0 = rate 99)
//   Decay    the rates from there to the SUS step (to the end without one)
//   Sustain  the level of the SUS step
//   Release  the rates after the SUS step
//   the four: the amplitude (DCA), which the control shows, and the wave (DCW)
//   by the same amount, as the two envelopes of the other synthesizers.
//   Cutoff   how much DCW: its levels in proportion, the highest one shown (0 =
//            a sine whatever the wave)
//   Env Amt  how far the DCW goes from its SUS level (from 0 without one), over
//            the room it has there
//   Reso     nothing: a wave of the CZ-101 has its resonance or not (TONE)
// DX7
//   Cutoff   the output level of the modulators heard, from 40 (a sine) to 99
//
// A control with nothing to move in this sound (no SUS step, an algorithm of
// carriers alone) has no target: count == 0, written "--".
#include "Hosts.hpp"

namespace canopee {

enum CommonSlot { C_CUTOFF, C_RESO, C_ENVAMT, C_ATTACK, C_DECAY, C_SUSTAIN, C_RELEASE, C_LFO, C_COUNT };

struct LiveTarget {
	int16_t param;
	float way;  // the part of the param's travel it moves when the control moves by 1
};
struct LiveSlot {
	static constexpr int kMax = 32;  // two lines x two envelopes x eight steps
	int count = 0;
	float shown = 0.f;  // where the control is, 0..1
	LiveTarget t[kMax];
	void add(int p, float way) {
		if (count < kMax)
			t[count++] = LiveTarget{static_cast<int16_t>(p), way};
	}
	bool sameParams(const LiveSlot& b) const {
		if (count != b.count)
			return false;
		for (int k = 0; k < count; k++)
			if (t[k].param != b.t[k].param)
				return false;
		return true;
	}
};

/// One envelope of the CZ-101 as it is now; its steps from 0.
struct CzEnvNow {
	int line = 0, kind = 0;
	int end = 0;    // the last step (its level is 0)
	int sus = -1;   // the step that holds, -1 = none
	int peak = -1;  // the first one at the highest level, up to `sus`
	int rate[cz101::kSteps] = {}, level[cz101::kSteps] = {};
	/// A step from a level to the same one takes no time.
	bool moves(int k) const { return level[k] != (k > 0 ? level[k - 1] : 0); }
};
template <class Get>
inline CzEnvNow czEnvNow(int line, int kind, Get get) {
	auto at = [&](int id, int a, int b) { return cz101::clampi(static_cast<int>(std::lround(get(id))), a, b); };
	CzEnvNow e;
	e.line = line;
	e.kind = kind;
	e.end = at(cz101::endParam(line, kind), 1, cz101::kSteps) - 1;
	const int sus = at(cz101::sustainParam(line, kind), 0, cz101::kSteps) - 1;
	e.sus = sus >= 0 && sus < e.end ? sus : -1;  // on the end step or after it: it never holds
	for (int k = 0; k <= e.end; k++) {
		e.rate[k] = at(cz101::rateParam(line, kind, k), 0, 99);
		e.level[k] = k == e.end ? 0 : at(cz101::levelParam(line, kind, k), 0, 99);
	}
	const int last = e.sus >= 0 ? e.sus : e.end - 1;
	for (int k = 0; k <= last; k++)
		if (e.peak < 0 || e.level[k] > e.level[e.peak])
			e.peak = k;
	return e;
}
template <class Get>
inline void czSlot(int slot, Get get, LiveSlot& out) {
	const int ls = cz101::clampi(static_cast<int>(std::lround(get(cz101::PARAM_LINE_SELECT))), 0, 3);
	const bool heard[2] = {ls != cz101::LINE_2, ls == cz101::LINE_2 || ls == cz101::LINE_1_2};
	CzEnvNow e[4];
	int n = 0, amps = 0;  // the amplitudes first: they lead
	for (int kind : {static_cast<int>(cz101::ENV_DCA), static_cast<int>(cz101::ENV_DCW)}) {
		for (int ln = 0; ln < 2; ln++)
			if (heard[ln])
				e[n++] = czEnvNow(ln, kind, get);
		if (kind == cz101::ENV_DCA)
			amps = n;
	}
	constexpr float kTop = 99.f;
	switch (slot) {
		case C_ATTACK:
		case C_DECAY:
		case C_RELEASE: {
			// The slowest step that goes somewhere is the one shown.
			int lead = -1, leadWave = -1;
			for (int i = 0; i < n; i++) {
				const CzEnvNow& v = e[i];
				const int from = slot == C_ATTACK ? 0 : slot == C_DECAY ? v.peak + 1 : v.sus + 1;
				const int to = slot == C_ATTACK ? v.peak : slot == C_DECAY ? (v.sus >= 0 ? v.sus : v.end) : (v.sus >= 0 ? v.end : -1);
				for (int k = from; k <= to; k++) {
					out.add(cz101::rateParam(v.line, v.kind, k), -1.f);
					int& at = i < amps ? lead : leadWave;
					if (v.moves(k) && (at < 0 || v.rate[k] < at))
						at = v.rate[k];
				}
			}
			if (lead < 0)
				lead = leadWave;
			if (lead < 0)
				out.count = 0;  // no step of that part goes anywhere
			else
				out.shown = 1.f - static_cast<float>(lead) / kTop;
			break;
		}
		case C_SUSTAIN: {
			int lead = -1, leadWave = -1;
			for (int i = 0; i < n; i++)
				if (e[i].sus >= 0) {
					out.add(cz101::levelParam(e[i].line, e[i].kind, e[i].sus), 1.f);
					int& at = i < amps ? lead : leadWave;
					at = std::max(at, e[i].level[e[i].sus]);
				}
			if (lead < 0)
				lead = leadWave;
			out.shown = lead < 0 ? 0.f : static_cast<float>(lead) / kTop;
			break;
		}
		case C_CUTOFF: {
			int lead = 0;
			for (int i = amps; i < n; i++)
				for (int k = 0; k < e[i].end; k++)
					lead = std::max(lead, e[i].level[k]);
			for (int i = amps; i < n; i++)
				for (int k = 0; k < e[i].end; k++)
					out.add(cz101::levelParam(e[i].line, e[i].kind, k), lead > 0 ? static_cast<float>(e[i].level[k]) / static_cast<float>(lead) : 1.f);
			out.shown = static_cast<float>(lead) / kTop;
			break;
		}
		case C_ENVAMT: {
			auto rest = [](const CzEnvNow& v) { return v.sus >= 0 ? v.level[v.sus] : 0; };
			auto steps = [](const CzEnvNow& v) { return v.sus >= 0 ? v.sus : v.end; };  // those before the SUS step
			float depth = 0.f;
			for (int i = amps; i < n; i++)
				for (int k = 0; k < steps(e[i]); k++) {
					const int dev = e[i].level[k] - rest(e[i]);
					const int room = dev > 0 ? 99 - rest(e[i]) : rest(e[i]);
					if (dev != 0 && room > 0)
						depth = std::max(depth, static_cast<float>(std::abs(dev)) / static_cast<float>(room));
				}
			for (int i = amps; i < n; i++)
				for (int k = 0; k < steps(e[i]); k++) {
					const int at = rest(e[i]);
					// No movement yet: towards the wider side, above the SUS level or under it.
					const int flat = at < 50 ? 99 - at : -at;
					out.add(cz101::levelParam(e[i].line, e[i].kind, k), depth > 0.f ? static_cast<float>(e[i].level[k] - at) / (kTop * depth) : static_cast<float>(flat) / kTop);
				}
			out.shown = std::min(depth, 1.f);
			break;
		}
		default: break;
	}
}

/// How quiet a modulator is where the common Cutoff of the DX7 stops: a sine.
constexpr float kDxQuiet = 40.f;
template <class Get>
inline void dxCutoff(Get get, LiveSlot& out) {
	const uint8_t heard = pushdx7::carriers(fm7::clampi(static_cast<int>(std::lround(get(fm7::PARAM_ALGORITHM))), 0, 31));
	float lead = -1.f;
	for (int op = 0; op < fm7::kOps; op++) {
		if (((heard >> op) & 1) || get(fm7::opParam(op, fm7::OP_ON)) < 0.5f)
			continue;
		const int p = fm7::opParam(op, fm7::OP_OUTPUT_LEVEL);
		out.add(p, (99.f - kDxQuiet) / 99.f);
		lead = std::max(lead, static_cast<float>(get(p)));
	}
	out.shown = lead < kDxQuiet ? 0.f : std::min((lead - kDxQuiet) / (99.f - kDxQuiet), 1.f);
}

/// Slot `slot` of engine `e` follows its sound (liveSlot), kCommon has nothing for it.
constexpr bool commonLive(int e, int slot) {
	return (e == E_CZ101 && slot >= C_CUTOFF && slot != C_RESO && slot != C_LFO && slot < C_COUNT) || (e == E_DX7 && slot == C_CUTOFF);
}
/// Slot `slot` of engine `e` with the sound `get(param)` gives.
template <class Get>
inline void liveSlot(int e, int slot, Get get, LiveSlot& out) {
	out.count = 0;
	out.shown = 0.f;
	if (!commonLive(e, slot))
		return;
	if (e == E_CZ101)
		czSlot(slot, get, out);
	else
		dxCutoff(get, out);
}
/// The live slots that move times and those that move levels never share a param.
constexpr bool liveTimes(int slot) { return slot == C_ATTACK || slot == C_DECAY || slot == C_RELEASE; }
/// Every param the live slots of engine `e` move (`times`: those of the times, else of the
/// levels), whatever the sound was then: visit(param).
constexpr int kLiveScopeMax = 32;
template <class Visit>
inline void liveScope(int e, bool times, Visit visit) {
	if (e == E_CZ101) {
		for (int ln = 0; ln < 2; ln++)
			for (int kind : {static_cast<int>(cz101::ENV_DCA), static_cast<int>(cz101::ENV_DCW)})
				for (int k = 0; k < cz101::kSteps; k++)
					visit(times ? cz101::rateParam(ln, kind, k) : cz101::levelParam(ln, kind, k));
	}
	else if (e == E_DX7 && !times)
		for (int op = 0; op < fm7::kOps; op++)
			visit(fm7::opParam(op, fm7::OP_OUTPUT_LEVEL));
}
/// Why a live slot has nothing to move in this sound (the Push says it).
inline const char* liveNothing(int e, int slot) {
	if (e == E_DX7)
		return "no modulator: another ALGO";
	switch (slot) {
		case C_ATTACK: return "no step up (AMP pages)";
		case C_DECAY: return "no fall before SUS";
		case C_SUSTAIN: return "no SUS step (AMP pages)";
		case C_RELEASE: return "no SUS step (AMP pages)";
		case C_ENVAMT: return "no step before SUS";
		default: return "the DCW has one step";
	}
}
/// (lot 26) A rate that turns with nothing to move: the depths it needs are at 0 in this sound (12 of the 15
/// engines that have an LFO Rate open so). The Push says why instead of an encoder that seems dead.
struct IdleRate {
	int16_t engine, param, depth[2];
	const char* why;
};
// Push reads the host, the editor reads the published sound of its layer.
template<class Get>
inline const char* nativeIdle(int engine, int p, Get get) {
	if (engine == E_POLYSEM && (p == polysem::P_PW || p == polysem::P_PWM)
	    && get(polysem::P_V1MIX) <= 0.f && get(polysem::P_V2MIX) <= 0.f)
		return "Turn V1 or V2 Mix to pulse";
	if (engine == E_ONDE && p >= 0 && p < onde::kOsc * onde::OP_COUNT && p % onde::OP_COUNT == onde::OP_WARPAMT
	    && get(p - onde::OP_WARPAMT + onde::OP_WARP) == onde::W_NONE)
		return "Select a warp";
	if (engine == E_HARMO && p == srcvox::harmo::P_WINDOW && get(srcvox::harmo::P_METHOD) == srcvox::harmo::MT_VOICE
	    && get(srcvox::harmo::P_FROM) == 0.f)
		return "Choose Tape or an external voice";
	if (engine == E_DX7 && p == fm7::PARAM_WHEEL) {
		const int w = fm7::SRC_WHEEL;
		if (get(fm7::PARAM_SOURCE_RANGE + w) < 0.5f || (get(fm7::PARAM_SOURCE_PITCH + w) < 0.5f
		    && get(fm7::PARAM_SOURCE_AMP + w) < 0.5f && get(fm7::PARAM_SOURCE_BIAS + w) < 0.5f))
			return "Set wheel range and destination";
	}
	if (engine == E_SOLINA && p == pushsolina::P_BASS_VOLUME && get(pushsolina::P_CONTRA_BASS) < 0.5f && get(pushsolina::P_CELLO) < 0.5f)
		return "Enable Cello or Contra Bass";
	return nullptr;
}
inline const char* idleWhy(const Host& h, int p) {
	static const IdleRate t[] = {
		{E_TINE, keys::EPP_TREMRATE, {keys::EPP_TREMDEPTH, -1}, "Trem Dp is at 0"},
		{E_REED, keys::EPP_TREMRATE, {keys::EPP_TREMDEPTH, -1}, "Trem Dp is at 0"},
		{E_CHOIR, choir::P_VIB_RATE, {choir::P_VIBRATO, -1}, "Vibrato is at 0"},
		{E_CHIP, synths::chip::CP_VIBRATE, {synths::chip::CP_VIBDEPTH, -1}, "Vibrato is at 0"},
		{E_HOOVER, synths::hoover::HP_PWMRATE, {synths::hoover::HP_PWM, -1}, "PWM is at 0"},
		{E_WINDS, winds::P_VIB_RATE, {winds::P_VIBRATO, -1}, "Vibrato is at 0"},
		{E_WINDS, winds::P_VIB_DELAY, {winds::P_VIBRATO, -1}, "Vibrato is at 0"},
		{E_MALLET, cordes::mallet::MP_TREMRATE, {cordes::mallet::MP_TREMDEPTH, -1}, "Trem Dp is at 0"},
		{E_DRONES, drones::P_PUMP_RATE, {drones::P_PUMP, -1}, "Pump is at 0"},
		{E_DRONES, drones::P_MOT_RATE, {drones::P_MOTION, -1}, "Motion is at 0"},
		{E_VECTOR, vecsyn::P_MOT_RATE, {vecsyn::P_MOT_DEPTH, -1}, "Mot Dp is at 0"},
		{E_ADDITIVE, addpoly::P_SWEEPRT, {addpoly::P_SWEEP, -1}, "Sweep is at 0"},
		{E_POLYSEM, polysem::P_LFORATE, {polysem::P_VIBRATO, polysem::P_PWM}, "Vibrato and PWM are at 0"},
		{E_CS80, cs80::P_VIBRATE, {cs80::P_VIBDEPTH, -1}, "Vib Dp is at 0"},
		{E_GRAINS, pollen::P_DRIFTRT, {pollen::P_DRIFT, -1}, "Drift is at 0"},
		{E_TX81Z, tx81z::P_LFORATE, {tx81z::P_VIBRATO, -1}, "Vibrato is at 0"},
		{E_FARFISA, farfisa::P_VIBRATE, {farfisa::P_VIBRATO, -1}, "Vibrato is at 0"},
		{E_RARE, rare::P_LFORATE, {rare::P_VIBRATO, rare::P_MOTION}, "Vibrato and Motion are at 0"},
		{E_RARE, rare::P_VIBDLY, {rare::P_VIBRATO, -1}, "Vibrato is at 0"},
		{E_SCANNED, scannedpoly::P_LFORATE, {scannedpoly::P_VIBRATO, -1}, "Vibrato is at 0"},
		{E_EIGHTY, eighty::P_LFORATE, {eighty::P_VIBRATO, eighty::P_MOTION}, "Vibrato and Motion are at 0"},
		{E_EIGHTY, eighty::P_VIBDLY, {eighty::P_VIBRATO, -1}, "Vibrato is at 0"},
		{E_DIGITAL, digital::P_LFORATE, {digital::P_VIBRATO, digital::P_MOTION}, "Vibrato and Motion are at 0"},
		{E_DIGITAL, digital::P_VIBDLY, {digital::P_VIBRATO, -1}, "Vibrato is at 0"},
		{E_DX7, fm7::PARAM_LFO_SPEED, {fm7::PARAM_LFO_PITCH_DEPTH, fm7::PARAM_LFO_AMP_DEPTH}, "PM and AM Depth are at 0"},
	};
	auto off = [&](int d) { return d < 0 || h.get(d) <= h.lo[d] + 0.001f * (h.hi[d] - h.lo[d]); };
	if (h.engine == E_ONDE && p >= 0 && p < 3 * onde::OP_COUNT && p % onde::OP_COUNT != onde::OP_LEVEL && off(p - p % onde::OP_COUNT + onde::OP_LEVEL)) {
		static const char* const osc[3] = {"OSC 1 Level is at 0", "OSC 2 Level is at 0", "OSC 3 Level is at 0"};
		return osc[p / onde::OP_COUNT];
	}
	if (const char* why = nativeIdle(h.engine, p, [&](int i) { return h.get(i); }))
		return why;
	if (h.engine == E_GRAINS && h.get(pollen::P_FROM) < 0.5f) {  // a seed: neither the input nor the memory
		if (p == pollen::P_FREEZE)
			return "From is a SEED";
		if (p == pollen::P_INGAIN)
			return "From is a SEED";
	}
	if (h.engine == E_GRAINS) {
		const bool stretch = h.get(pollen::P_MODE) > 0.5f;
		if (!stretch && (p == pollen::P_FACTOR || p == pollen::P_WINDOW || p == pollen::P_SMEAR))
			return "Mode is on GRAINS";
		if (stretch && (p == pollen::P_SIZE || p == pollen::P_DENSITY || p == pollen::P_SPRAY || p == pollen::P_JITTER || p == pollen::P_OCTAVE || p == pollen::P_SYNC || p == pollen::P_SHAPE))
			return "Mode is on STRETCH";
	}
	for (const IdleRate& r : t)
		if (r.engine == h.engine && r.param == p)
			return off(r.depth[0]) && off(r.depth[1]) ? r.why : nullptr;
	return nullptr;
}

}  // namespace canopee
