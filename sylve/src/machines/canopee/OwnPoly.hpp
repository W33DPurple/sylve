#pragma once
// (2026-11-23, lot v2 moteurs) What the four polysynths of the house added to
// CANOPEE share: VECTOR (Vector.hpp), ADDITIVE (AddPoly.hpp), POLY SEM
// (PolySem.hpp), CS-80 (Cs80.hpp). Pure C++17, no Rack header, nothing
// allocated after construction.
//
//   ownpoly::ParamDef   a param: its name (<= 8 characters), range, default,
//                       how its page shows it (core::DeviceKind, its steps)
//   ownpoly::Setting    a param and a value, for the few factory sounds
//   ownpoly::Adsr       an envelope with exponential stages, times in seconds
//   ownpoly::Alloc      which voice a note takes (the same key again, a free
//                       voice, the oldest let go, the oldest)
//   canopee::OwnHost<E> an engine as a CANOPEE Host, as DRONES is one: its
//                       params its own, its first page the eight that shape it
//                       most, its Device pages, a few factory sounds, its own
//                       GEN (Host::drawOwn: CANOPEE's DRAW asks it for a sound
//                       of the style's role instead of a factory sound)
#include "Hosts.hpp"
#include "VoiceMod.hpp"  // (parnote) VoiceMod, clampf, clamp01

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace ownpoly {

constexpr float kTwoPi = 6.28318530718f;

struct ParamDef {
	const char* name;  // <= 8 characters
	float lo, hi, def;
	bool stepped;
	uint8_t kind;       // core::DeviceKind on its page
	const char* steps;  // DEV_SWITCH: the names of the positions
};

/// A factory sound: the params that differ from the defaults.
struct Setting {
	int p = -1;
	float v = 0.f;
};
constexpr int kMaxSettings = 24;
struct Factory {
	const char* name;
	Setting s[kMaxSettings];
};


/// 2^x for |x| < 30, within 0.01 % (the octaves of a filter, of a pitch).
inline float fastExp2(float x) {
	x = clampf(x, -30.f, 30.f);
	float fl = std::floor(x);
	float f = x - fl;
	// 2^f on 0..1, a minimax polynomial of degree 5.
	float p = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * 0.0013334f))));
	return std::ldexp(p, static_cast<int>(fl));
}
/// tanh within 0.3 %, smooth, bounded (a Padé brought to +-1).
inline float fastTanh(float x) {
	if (x > 4.5f)
		return 1.f;
	if (x < -4.5f)
		return -1.f;
	float x2 = x * x;
	float y = x * (27.f + x2) / (27.f + 9.f * x2);
	return clampf(y, -1.f, 1.f);
}
/// sin(2 pi ph), ph in 0..1, within 0.1 %.
inline float sin01(float ph) {
	ph -= std::floor(ph);
	float x = ph < 0.5f ? 2.f * ph : 2.f * ph - 2.f;
	float y = 4.f * x * (1.f - std::fabs(x));
	return 0.225f * (y * std::fabs(y) - y) + y;
}
/// tan(x) for 0 <= x <= 1.42 (a Padé [5/4]: within 2e-4 up to 0.45 of the rate).
inline float fastTan(float x) {
	float x2 = x * x;
	return x * (945.f - 105.f * x2 + x2 * x2) / (945.f - 420.f * x2 + 15.f * x2 * x2);
}
/// tan(pi f / sr) for the trapezoidal filters, f kept under 0.45 sr.
inline float prewarp(float hz, float sr) {
	float w = 3.14159265f * clampf(hz, 5.f, 0.45f * sr) / sr;
	return fastTan(w);
}
/// A trapezoidal state-variable filter (12 dB/oct): low, band, high at once.
struct Svf {
	float s1 = 0.f, s2 = 0.f;
	float lp = 0.f, bp = 0.f, hp = 0.f;
	void reset() { s1 = s2 = lp = bp = hp = 0.f; }
	/// g = prewarp(f), k = 1/Q (2 = none .. 0.05 = rings).
	void step(float x, float g, float k) {
		hp = (x - (k + g) * s1 - s2) / (1.f + g * (k + g));
		bp = g * hp + s1;
		lp = g * bp + s2;
		s1 = g * hp + bp;
		s2 = g * bp + lp;
		if (!std::isfinite(s1 + s2))
			reset();
	}
};
/// The share of the way a one-pole goes in a sample for a time in seconds.
inline float coef(float seconds, float sr) { return 1.f - std::exp(-1.f / (seconds < 1e-4f ? 1e-4f : seconds) / sr); }

struct Rng {
	uint32_t s = 0x2545F491u;
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	float bi() { return 2.f * uni() - 1.f; }
	float in(float a, float b) { return a + (b - a) * uni(); }
};

/// An envelope: attack toward 1.2 stopped at 1, decay toward the sustain,
/// release toward 0; each stage a one-pole (the coefficients from coef()).
struct Adsr {
	enum Stage : uint8_t { OFF, ATTACK, DECAY, RELEASE };
	uint8_t stage = OFF;
	float v = 0.f;
	void on() { stage = ATTACK; }
	void off() {
		if (stage != OFF)
			stage = RELEASE;
	}
	void reset() {
		stage = OFF;
		v = 0.f;
	}
	float next(float a, float d, float s, float r) {
		switch (stage) {
			case ATTACK:
				v += a * (1.2f - v);
				if (v >= 1.f) {
					v = 1.f;
					stage = DECAY;
				}
				break;
			case DECAY: v += d * (s - v); break;
			case RELEASE:
				v -= r * v;
				if (v < 1e-4f) {
					v = 0.f;
					stage = OFF;
				}
				break;
			default: break;
		}
		return v;
	}
};

/// Which voice a note takes: the voice holding that key, a voice at rest, the
/// oldest let go, the oldest held.
template <int N>
struct Alloc {
	int key[N];
	bool held[N] = {};
	uint32_t age[N] = {};
	uint32_t clock = 0;
	Alloc() {
		for (int i = 0; i < N; i++)
			key[i] = -1;
	}
	/// `resting(i)`: voice i makes no sound.
	template <class Resting>
	int take(int k, Resting resting) {
		clock++;
		int at = -1;
		for (int i = 0; i < N && at < 0; i++)
			if (key[i] == k)
				at = i;
		for (int i = 0; i < N && at < 0; i++)
			if (resting(i))
				at = i;
		for (int pass = 0; pass < 2 && at < 0; pass++) {
			uint32_t best = 0;
			for (int i = 0; i < N; i++)
				if ((pass == 1 || !held[i]) && (at < 0 || clock - age[i] > best)) {
					best = clock - age[i];
					at = i;
				}
		}
		key[at] = k;
		held[at] = true;
		age[at] = clock;
		return at;
	}
	/// The voices that hold `k`, let go (returns a mask).
	uint32_t release(int k) {
		uint32_t m = 0;
		for (int i = 0; i < N; i++)
			if (key[i] == k && held[i]) {
				held[i] = false;
				m |= 1u << i;
			}
		return m;
	}
	int gated() const {
		int c = 0;
		for (int i = 0; i < N; i++)
			c += held[i];
		return c;
	}
};

/// The common GEN roles (CANOPEE's categories, Library.hpp CAT_*): what a
/// style asks an engine of the house to draw.
enum Role { R_PAD, R_STRINGS, R_LEAD, R_BASS, R_KEYS, R_PLUCK, R_BELL, R_BRASS, R_TEXTURE, R_FX, R_COUNT };

}  // namespace ownpoly

namespace ownpoly {
/// (lot1512 son, 10) For a replica that gives its voices itself (its CPU, its assigner): the
/// velocity of each note as it was struck, and each voice started (VoiceMod::start) when its
/// gate rises or its note changes, from what the engine says it plays.
struct VoiceStarts {
	uint8_t vel[128] = {};
	int note[VoiceMod::kVoices];
	bool gate[VoiceMod::kVoices] = {};
	VoiceStarts() {
		for (int& n : note)
			n = -1;
	}
	void key(int n, int velocity) {
		if (n >= 0 && n < 128)
			vel[n] = static_cast<uint8_t>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity));
	}
	void scan(VoiceMod& vm, int i, int n, bool g) {
		if (i < 0 || i >= VoiceMod::kVoices)
			return;
		if (g && (!gate[i] || n != note[i]))
			vm.start(i, n >= 0 && n < 128 && vel[n] ? vel[n] : 100, true, n);
		else if (!g && gate[i])
			vm.nv.off(i);  // (parnote)
		gate[i] = g;
		note[i] = n;
	}
};
inline int noteOfVolts(float v) { return static_cast<int>(std::lround(v * 12.f)) + 60; }
}  // namespace ownpoly

namespace canopee {

/// An engine of the house as a CANOPEE Host. `E` gives:
///   kCount, kParams[kCount] (ownpoly::ParamDef), float v[kCount]
///   kPages, kPageNames[kPages], kPageParams[kPages][8] (-1 = none), kFirst[8]
///   kFactoryCount, kFactory[] (ownpoly::Factory), kHint, kPressWhat, kPerVoice
///   setSampleRate, noteOn(key, vel), noteOff, allOff, gated, process(Pressure, l, r)
///   bend(semitones of the bender), strip(touch, x) (Shift + strip), valueText(id, out, size)
///   gen(seed, role), mutate(seed, amount)
///   kKeep[]: the params a factory sound or GEN leave as they are (TUNE...), -1 ended
template <class E>
struct OwnHost : Host {
	E e;
	core::DevicePage pageData[E::kPages];
	core::DeviceMap map;

	explicit OwnHost(int id) {
		engine = id;
		count = E::kCount;
		knobCount = E::kCount;
		knob = e.v;
		for (int i = 0; i < E::kCount; i++) {
			const ownpoly::ParamDef& d = E::kParams[i];
			range(i, d.lo, d.hi, PF_SOUND | (d.stepped ? PF_STEPPED : 0));
			e.v[i] = d.def;
		}
		for (int pg = 0; pg < E::kPages; pg++) {
			pageData[pg].name = E::kPageNames[pg];
			for (int k = 0; k < push::kEncoders; k++) {
				int p = E::kPageParams[pg][k];
				if (p < 0 || p >= E::kCount)
					pageData[pg].control[k] = core::kDeviceNone;
				else
					pageData[pg].control[k] = core::DeviceControl{p, E::kParams[p].name, E::kParams[p].kind, E::kParams[p].steps};
			}
		}
		map.pages = pageData;
		map.count = E::kPages;
	}
	const core::DeviceMap& pages() const override { return map; }
	int firstParam(int encoder) const override { return encoder >= 0 && encoder < push::kEncoders ? E::kFirst[encoder] : -1; }
	void event(const push::PushEvent& ev, const Context& c) override {
		using T = push::PushEvent::Type;
		if (ev.type == T::StripTouch) {
			e.strip(ev.down, -1.f);
			return;
		}
		if (ev.type == T::Strip) {
			e.strip(true, ev.strip);
			return;
		}
		if (ev.type != T::Encoder)
			return;
		int i = static_cast<int>(ev.encoder);
		if (i < 0 || i >= push::kEncoders || ev.delta == 0)
			return;
		int id = this->firstParam(i);  // (lot 0312) virtual: POLLEN's STRETCH has its own first page
		if (id < 0)
			return;
		if (stepped(id))
			set(id, get(id) + (ev.delta > 0 ? 1.f : -1.f));
		else
			set(id, get(id) + (hi[id] - lo[id]) * 0.02f * static_cast<float>(ev.delta) * (c.shift ? 0.1f : 1.f));
	}
	/// What a param reads: the engine's own words, else as its page shows it.
	void text(int id, char* out, size_t size) const {
		if (e.valueText(id, out, size))
			return;
		const ownpoly::ParamDef& d = E::kParams[id];
		core::DeviceControl dc{id, d.name, d.kind, d.steps};
		struct P : core::DeviceParams {
			const Host* h;
			float deviceMin(int p) const override { return h->lo[p]; }
			float deviceMax(int p) const override { return h->hi[p]; }
			float deviceGet(int p) const override { return h->get(p); }
			void deviceSet(int, float) override {}
		} pp;
		pp.h = this;
		core::deviceValue(dc, pp, out, size);
	}
	void render(core::Canvas& cv, const Context&) const override {
		for (int i = 0; i < push::kEncoders; i++) {
			int id = this->firstParam(i);
			if (id < 0)
				continue;
			char b[24];
			text(id, b, sizeof(b));
			b[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, i, E::kParams[id].name);
			cv.setColumn(2, i, b);
		}
	}
	void legend(core::Legend& l, bool shift, const Context&) const override { l.setHint(shift ? "SHIFT = fine  SHIFT+strip = the engine's" : E::kHint); }
	void noteOn(int n, int velocity) override {
		if (ownpoly::VoiceMod* m = vmOf(e, 0))
			m->noteKey = n;  // (parnote)
		e.noteOn(n, velocity);
	}
	void noteOff(int n) override {
		if (ownpoly::VoiceMod* m = vmOf(e, 0))
			m->nv.offKey(n);
		e.noteOff(n);
	}
	void releaseNotes() override {
		if (ownpoly::VoiceMod* m = vmOf(e, 0))
			m->nv.allOff();
		e.allOff();
	}
	int gated() const override { return e.gated(); }
	void setSampleRate(float sr) override {
		sampleRate = sr;
		e.setSampleRate(sr);
	}
	void process(const Context&, const Pressure& p, float& l, float& r) override {
		if (ownpoly::VoiceMod* m = vmOf(e, 0))
			m->nv.press = p.note;  // (parnote)
		e.process(p, l, r);
		l = sane(l);
		r = sane(r);
	}
	int presets() const override { return E::kFactoryCount; }
	void presetName(int i, char* buf, size_t size) const override {
		std::snprintf(buf, size, "%s", i >= 0 && i < E::kFactoryCount ? E::kFactory[i].name : "");
	}
	/// (instruments) What factory sound `i` gives param `p`, the opening value when it does not say.
	static int factoryStep(int i, int p) {
		if (i < 0 || i >= E::kFactoryCount)
			return -1;
		for (const ownpoly::Setting& s : E::kFactory[i].s)
			if (s.p == p)
				return static_cast<int>(s.v + 0.5f);
		return static_cast<int>(E::kParams[p].def + 0.5f);
	}
	/// The params GEN and a factory sound leave as they are.
	static bool kept(int p) {
		for (int i = 0; E::kKeep[i] >= 0; i++)
			if (E::kKeep[i] == p)
				return true;
		return false;
	}
	void loadPreset(int i) override {
		if (i < 0 || i >= E::kFactoryCount)
			return;
		for (int p = 0; p < E::kCount; p++)
			if (!kept(p))
				e.v[p] = E::kParams[p].def;
		for (const ownpoly::Setting& s : E::kFactory[i].s)
			if (s.p >= 0 && s.p < E::kCount && !kept(s.p))
				set(s.p, s.v);
	}
	bool pressurePerVoice() const override { return E::kPerVoice; }
	const char* pressureWhat() const override { return E::kPressWhat; }
	// (corr2 onde, O15) VEL / ENV per voice, on an engine that has an ownpoly::VoiceMod `vm`.
	template <class X>
	static auto vmOf(X& x, int) -> decltype(&x.vm) { return &x.vm; }
	template <class X>
	static ownpoly::VoiceMod* vmOf(X&, long) { return nullptr; }
	template <class X>
	static auto takes(int p, int) -> decltype(X::voiceParam(p)) { return X::voiceParam(p); }
	template <class X>
	static bool takes(int, long) { return false; }
	bool voiceParam(int id) const override { return id >= 0 && id < E::kCount && takes<E>(id, 0); }
	// (parnote) `bool noteParam(int p)` (static or not): the params (and VP_*) the voices read from the
	// sources per note; none = those of voiceParam.
	template <class X>
	static auto takesNote(const X& x, int p, int) -> decltype(x.noteParam(p)) { return x.noteParam(p); }
	template <class X>
	static bool takesNote(const X&, int p, long) { return takes<X>(p, 0); }
	bool noteParam(int id) const override { return voiceParam(id) || (id >= 0 && takesNote(e, id, 0)); }
	void voiceRoutesBegin(float attack, float decay) override {
		if (ownpoly::VoiceMod* m = vmOf(e, 0)) {
			m->begin(attack, decay);
			m->note(noteMod, noteBpm, noteShow);
		}
	}
	void voiceRoute(int id, int src, int curve, float depth) override {
		ownpoly::VoiceMod* m = vmOf(e, 0);
		if (m && (core::noteSource(src) ? noteParam(id) : voiceParam(id)))
			m->add(id, src, curve, depth, id >= E::kCount ? 1.f : hi[id] - lo[id]);
	}
	void bendSet(float amount) override { e.bend(2.f * (amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount))); }
	bool glides() const override { return true; }  // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend (up to two octaves)
	bool drawsOwn() const override { return true; }
	bool drawOwn(uint32_t seed, int role) override {
		for (int p = 0; p < E::kCount; p++)
			if (!kept(p))
				e.v[p] = E::kParams[p].def;
		e.gen(seed, role);
		for (int p = 0; p < E::kCount; p++)
			set(p, e.v[p]);  // in range, stepped ones whole
		return true;
	}
	void mutate(uint32_t seed, float amount) {
		e.mutate(seed, amount);
		for (int p = 0; p < E::kCount; p++)
			set(p, e.v[p]);
	}
};

/// MUTATE of an engine of the house: each continuous param that is not kept
/// moved up to `amount` of 35 % of its travel.
template <class E>
inline void mutateOwn(E& e, uint32_t seed, float amount, const bool* skip = nullptr) {
	ownpoly::Rng r;
	r.s = seed * 2246822519u + 0x165667B1u;
	if (!r.s)
		r.s = 1;
	amount = ownpoly::clamp01(amount);
	for (int p = 0; p < E::kCount; p++) {
		const ownpoly::ParamDef& d = E::kParams[p];
		if (d.stepped || (skip && skip[p]))
			continue;
		bool keep = false;
		for (int i = 0; E::kKeep[i] >= 0; i++)
			keep = keep || E::kKeep[i] == p;
		if (keep)
			continue;
		e.v[p] = ownpoly::clampf(e.v[p] + r.bi() * amount * 0.35f * (d.hi - d.lo), d.lo, d.hi);
	}
}

// --- (lot1512 son, 10) the Juno-106, VEL / ENV of MOD voice by voice --------------------
/// On the VCF FREQ slider: each voice's cutoff moved on its own (the polyphonic VCF FREQ
/// cable, as the pressure); the slider's travel is the FREQ's 14.2 octaves. No route: nothing.
struct JunoVoicesHost : JunoHost {
	static constexpr int kVoiceCutoff = pushjuno::P_SLIDER + juno::S_VCF_FREQ;
	ownpoly::VoiceMod vm;
	int vmDivider = 0;
	bool voiceParam(int id) const override { return id == kVoiceCutoff; }
	// (parnote) the cutoff, the pitch and the loudness of each voice
	bool noteParam(int id) const override { return voiceParam(id) || id == ownpoly::VP_PITCH || id == ownpoly::VP_GAIN; }
	bool wrote = false;
	void voiceRoutesBegin(float attack, float decay) override {
		vm.begin(attack, decay);
		vm.note(noteMod, noteBpm, noteShow);
	}
	void voiceRoute(int id, int src, int curve, float depth) override {
		if (core::noteSource(src) ? noteParam(id) : voiceParam(id))
			vm.add(id, src, curve, depth, id >= ownpoly::VP_PITCH ? 1.f : hi[id] - lo[id]);
	}
	void noteOff(int note) override {
		vm.nv.offKey(note);
		JunoHost::noteOff(note);
	}
	void releaseNotes() override {
		vm.nv.allOff();
		JunoHost::releaseNotes();
	}
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		vm.nv.press = p.note;
		JunoHost::process(c, p, l, r);
	}
	void noteOn(int note, int velocity) override {
		JunoHost::noteOn(note, velocity);
		int got = -1;  // the voice the note took: the newest one holding it
		for (int v = 0; v < juno::kVoices; v++) {
			const auto& vo = s->engine.voices[v];
			if (vo.note == note && vo.keyDown && (got < 0 || vo.onTime > s->engine.voices[got].onTime))
				got = v;
		}
		vm.start(got, velocity, true, note);
	}
	void voiceCutoffs(float* octaves) override {
		if (vm.count <= 0) {
			if (wrote)
				for (auto& v : s->engine.voices) {
					v.vmPitch = 0.f;
					v.vmGain = 1.f;
				}
			wrote = false;
			return;
		}
		if (due(vmDivider, 16) && sampleRate > 1000.f) {
			vm.tick(16.f / sampleRate);
			vm.amps();
		}
		if (vm.noteMask || wrote) {  // (parnote)
			wrote = true;
			for (int v = 0; v < juno::kVoices; v++) {
				s->engine.voices[v].vmPitch = vm.semis(v) * (1.f / 12.f);
				s->engine.voices[v].vmGain = vm.amp(v);
			}
		}
		const float travel = hi[kVoiceCutoff] - lo[kVoiceCutoff];
		const float span = travel > 1e-6f ? (juno::kSliderMax / 1143.f) / travel : 0.f;
		for (int v = 0; v < juno::kVoices; v++)
			octaves[v] += span * vm.offset(v, kVoiceCutoff);
	}
};
inline std::unique_ptr<Host> makeJunoHost() { return std::make_unique<JunoVoicesHost>(); }

/// (lot1512 son, 10) VEL / ENV voice by voice on the CUTOFF of the Prophet-5, the Jupiter-8 and the
/// Polysix: the voices their own CPU / assigner gives, each started from its note's velocity.
/// Without a route nothing is written (the voices' offsets stay 0: as before).
template <class Base>
struct CutoffVoicesHost : Base {
	ownpoly::VoiceMod vm;
	ownpoly::VoiceStarts starts;
	int vmDivider = 0;
	bool wrote = false;
	virtual int cutoffId() const = 0;
	virtual float octavesPerUnit() const = 0;
	bool voiceParam(int id) const override { return id == cutoffId(); }
	// (parnote) the cutoff, the pitch and the loudness of each voice
	bool noteParam(int id) const override { return voiceParam(id) || id == ownpoly::VP_PITCH || id == ownpoly::VP_GAIN; }
	void voiceRoutesBegin(float attack, float decay) override {
		vm.begin(attack, decay);
		vm.note(this->noteMod, this->noteBpm, this->noteShow);
	}
	void voiceRoute(int id, int src, int curve, float depth) override {
		if (core::noteSource(src) ? noteParam(id) : voiceParam(id))
			vm.add(id, src, curve, depth, id >= ownpoly::VP_PITCH ? 1.f : this->hi[id] - this->lo[id]);
	}
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		vm.nv.press = p.note;
		Base::process(c, p, l, r);
	}
	template <class V>
	void pitchGain(V& vo, int i) {
		vo.vmPitch = vm.semis(i) * (1.f / 12.f);
		vo.vmGain = vm.amp(i);
	}
	template <class V>
	static void home(V& vo) {
		vo.vmPitch = 0.f;
		vo.vmGain = 1.f;
	}
	/// The octaves voice `i` takes, after its note was looked at.
	float octaves(int i, int note, bool gate) {
		starts.scan(vm, i, note, gate);
		return octavesPerUnit() * vm.offset(i, cutoffId());
	}
	bool ticked() {
		if (vm.count <= 0)
			return false;
		if (due(vmDivider, 16) && this->sampleRate > 1000.f) {
			vm.tick(16.f / this->sampleRate);
			vm.amps();
		}
		return true;
	}
};

struct Prophet5VoicesHost : CutoffVoicesHost<Prophet5Host> {
	int cutoffId() const override { return prophet5::CUTOFF_PARAM; }
	float octavesPerUnit() const override { return prophet5::kPotSteps * prophet5::kStep7; }  // 10 V at 1 V/oct
	void noteOn(int note, int velocity) override {
		starts.key(note, velocity);
		Prophet5Host::noteOn(note, velocity);
	}
	void voiceMods() override {
		auto& eng = s->engine;
		if (!ticked()) {
			if (wrote)
				for (auto& v : eng.voice) {
					v.vmOct = 0.f;
					home(v);
				}
			wrote = false;
			return;
		}
		wrote = true;
		for (int v = 0; v < prophet5::kVoices; v++) {
			// the CPU's keyboard volts: the V/OCT of the note (0 V = C4) + kKeyVoltsAtZero
			const auto& a = eng.cpu.voices[v];
			eng.voice[v].vmOct = octaves(v, ownpoly::noteOfVolts(a.volts - prophet5::kKeyVoltsAtZero), a.held);
			pitchGain(eng.voice[v], v);
		}
	}
};
struct Jupiter8VoicesHost : CutoffVoicesHost<Jupiter8Host> {
	int cutoffId() const override { return jupiter8::P_CUTOFF; }
	float octavesPerUnit() const override { return jupiter8::kCutoffOctaves; }
	void noteOn(int note, int velocity) override {
		starts.key(note, velocity);
		Jupiter8Host::noteOn(note, velocity);
	}
	void voiceMods() override {
		auto& eng = s->engine;
		if (!ticked()) {
			if (wrote)
				for (auto& v : eng.voices) {
					v.vmOct = 0.f;
					home(v);
				}
			wrote = false;
			return;
		}
		wrote = true;
		for (int v = 0; v < jupiter8::kVoices; v++) {
			eng.voices[v].vmOct = octaves(v, ownpoly::noteOfVolts(eng.voices[v].target), eng.voices[v].gate);
			pitchGain(eng.voices[v], v);
		}
	}
};
struct PolysixVoicesHost : CutoffVoicesHost<PolysixHost> {
	int cutoffId() const override { return pushp6::P_KNOB + p6::K_CUTOFF; }
	float octavesPerUnit() const override { return 2.f * p6::kCutoffHalfRange / p6::kFcmOctavesPerVolt; }  // volts on fcM IN
	void noteOn(int note, int velocity) override {
		starts.key(onKeys(note), velocity);
		PolysixHost::noteOn(note, velocity);
	}
	void voiceCutoffs(float* volts) override {
		if (!ticked()) {
			if (wrote)
				for (auto& v : s->engine.voices)
					home(v);
			wrote = false;
			return;
		}
		wrote = true;
		const p6::Assigner& a = s->engine.assigner;
		for (int v = 0; v < p6::kVoices; v++) {
			const int key = a.owner[v];
			const int n = key >= 0 && key < p6::kKeys ? key + p6::kLowestNote : -1;
			volts[v] += octaves(v, n, n >= 0);
			pitchGain(s->engine.voices[v], v);
		}
	}
};
inline std::unique_ptr<Host> makeProphet5Host() { return std::make_unique<Prophet5VoicesHost>(); }
inline std::unique_ptr<Host> makeJupiter8Host() { return std::make_unique<Jupiter8VoicesHost>(); }
inline std::unique_ptr<Host> makePolysixHost() { return std::make_unique<PolysixVoicesHost>(); }

}  // namespace canopee
