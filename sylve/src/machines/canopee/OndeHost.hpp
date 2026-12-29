#pragma once
// (lot 1412) ONDE in CANOPEE: the library machines/onde/Onde.hpp as a Host,
// CANOPEE's 35th engine (the last place of its list, so POLLEN's and SOURCE's
// too: their Engine encoder meets it after their own). Its params are the
// engine's (180: oscillators, filters, envelopes, LFO, macros and the 16
// links of the matrix, 4 params each: the links are in the sound, the
// snapshots, the morph, the Undo, the scenes and the patch as any setting).
//
//   pages     OSC 1 / OSC 1 UNI ... SUB NOISE (SOURCE), FILTER 1-2 (FILTRE),
//             ENV 1 2, ENV 3 (AMPLI), LFO 1 2, LFO 3 4, MOD, MATRIX (MOD);
//             MATRIX: Link (which of the 16), its Source, Dest, Amount, Curve
//   words     every value with its unit (Hz, ms, st, cents, %), "~" before a
//             value a link moves (the value heard), on every page
//             (Host::paramText)
//   sources   the common piece's (core/ModIn.hpp, the same numbers and names
//             as the routes of every machine, NOTE and STRIP among them: corr
//             flux F17), VEL / ENV / RND NOTE / PRESS / NOTE per voice, then
//             ONDE's own at the end (VLFO 1-4, ENV 1-3, RANDOM, SND M1-4); the
//             machine's sources handed at the start of each block of the
//             engine (handCommon, Engine::blockHook: CANOPEE's ModIn, KICK and
//             RACK LFO smoothed as a route reads them). (corr2 onde) Saved by
//             key (writeKeys / readKeys: "ONDE.VLFO1", the routes' keys);
//             on ONDE the common LFO 2 / LFO 3 / ENV are "LFO C2" / "LFO C3" /
//             "ENV C"; the MATRIX's Source turns in families (onde::sourceStep)
//   gesture   MOD held + an encoder turned on a setting of ONDE = a link from
//             the source of the gesture, the same as a route's (LFO, the pads
//             of the top row: LFO 2, LFO 3, ENV, VEL, RND, LINK, RACK LFO,
//             KICK; a pad held = PRESS) to that setting (PushCanopee:
//             ondeGesture): 16 links besides the machine's 8 routes
//   strip     (corr2 onde, O4) STRIP is the common piece's: the strip of every
//             gesture moves it, as a route's; Shift + strip moves it alone
//             (not BALANCE / MORPH: CANOPEE sends Shift + strip to the engine)
//   GEN       its own (drawOwn), for the role and the style (genStyle)
#include "Hosts.hpp"
#include "Lines.hpp"
#include "../onde/Lists.hpp"  // (familles) its long lists by families
#include "../onde/Onde.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

namespace canopee {

/// CANOPEE's GEN styles (Lines.hpp GS_*) as ONDE's.
inline int ondeStyleOf(int gs) {
	switch (gs) {
		case GS_PSYCHILL: case GS_DOWNTEMPO: case GS_DUB: return onde::ST_CHILL;
		case GS_AMBIENT: return onde::ST_AMBIENT;
		case GS_TECHNO: case GS_HARDTECHNO: case GS_TEKNO: return onde::ST_TECHNO;
		case GS_DARKPSY: case GS_FOREST: return onde::ST_DARK;
		case GS_FREE: return onde::ST_FREE;
		// (corr2 onde, O12, G33) the genres added by corr melodie (M6): no acid lead of PSY
		case GS_HOUSE: return onde::ST_TECHNO;  // its stabs, its chords
		case GS_FUNK: case GS_DISCO: case GS_JAZZ: case GS_SWING: case GS_LOFI: case GS_WORLD: case GS_AFRO: return onde::ST_CHILL;
		case GS_CLASSIC: return onde::ST_AMBIENT;  // pads, strings, bells
		default: break;
	}
	// The styles added after (corr2 melodie: DNB, BREAKS, at the end of the list), by their names.
	if (gs >= 0 && gs < GS_COUNT) {
		if (!std::strcmp(kGenStyleNames[gs], "DNB"))
			return onde::ST_DARK;  // the reese, the growl
		if (!std::strcmp(kGenStyleNames[gs], "BREAKS"))
			return onde::ST_TECHNO;
	}
	return onde::ST_PSY;  // the trance and psytrance of every kind, the free party
}

struct OndeHost : Host {
	std::unique_ptr<onde::Engine> e = std::make_unique<onde::Engine>();
	// (lot2012 drive) the sixteen, then FILT DRIVE (onde::kPageDrive); (lot 7) then ENV 4, which the
	// sounds of ATELIER use by the MATRIX and nothing reached here
	static constexpr int kHostPages = onde::kPages + 2;
	static constexpr int kPageEnv4 = 22;
	static_assert(onde::kPageParams[kPageEnv4][0] == onde::envP(3, 0), "ONDE: ENV 4 is another page");
	core::DevicePage pageData[kHostPages];
	core::DeviceMap map;
	int style = -1;
	int sinceTick = 0;  // samples since the last tick: the tempo (the LFO to the beat)

	explicit OndeHost(int id) {
		engine = id;
		count = onde::P_COUNT;
		knobCount = onde::P_COUNT;
		knob = e->v;
		const onde::ParamDef* d = onde::params();
		for (int p = 0; p < onde::P_COUNT; p++)
			range(p, d[p].lo, d[p].hi, static_cast<uint8_t>((onde::soundParam(p) ? PF_SOUND : 0) | (d[p].stepped ? PF_STEPPED : 0)));
		for (int hp = 0; hp < kHostPages; hp++) {
			const int pg = hp < onde::kPages ? hp : hp == onde::kPages ? onde::kPageDrive : kPageEnv4;
			pageData[hp].name = onde::kPageNames[pg];
			for (int k = 0; k < push::kEncoders; k++) {
				int id = onde::kPageParams[pg][k];
				if (id < 0) {  // (lot2012 drive) an encoder of nothing
					pageData[hp].control[k] = core::kDeviceNone;
					continue;
				}
				const onde::ParamDef& pd = d[e->pageParam(id)];
				pageData[hp].control[k] = core::DeviceControl{id, pd.name, pd.kind, pd.steps};
			}
		}
		map.pages = pageData;
		map.count = kHostPages;
	}
	const core::DeviceMap& pages() const override { return map; }
	// CANOPEE stored its own fractions over OFF .. SYNTHI before LP 24.
	int stepsBefore(int id) const override { return onde::isFiltType(id) ? int(onde::F_LP24) : Host::stepsBefore(id); }
	int pageParam(int id) const override { return e->pageParam(id); }
	int firstParam(int encoder) const override { return encoder >= 0 && encoder < push::kEncoders ? onde::kFirst[encoder] : -1; }
	bool paramText(int id, char* out, size_t size) const override { return e->valueText(id, out, size); }
	float turned(int id, float from, float to) override { return onde::shapesTurn(e->v, id, from, to); }  // (lot2012 onde)
	void event(const push::PushEvent& ev, const Context& c) override {
		using T = push::PushEvent::Type;
		if (ev.type == T::Strip)
			return;  // (corr2 onde, O4) the common STRIP (Instrument sets it on every strip gesture)
		if (ev.type != T::Encoder)
			return;
		int i = static_cast<int>(ev.encoder);
		if (i < 0 || i >= push::kEncoders || ev.delta == 0)
			return;
		int id = firstParam(i);
		if (id < 0)
			return;
		float to;
		if (stepped(id))
			to = get(id) + (ev.delta > 0 ? 1.f : -1.f);
		else
			to = get(id) + (hi[id] - lo[id]) * 0.01f * static_cast<float>(ev.delta) * (c.shift ? 0.1f : 1.f);
		to = to < lo[id] ? lo[id] : (to > hi[id] ? hi[id] : to);
		set(id, turned(id, get(id), to));  // (lot2012 onde) ANALOG's Pos stops on its shapes
	}
	void render(core::Canvas& cv, const Context&) const override {
		for (int i = 0; i < push::kEncoders; i++) {
			int id = firstParam(i);
			if (id < 0)
				continue;
			char b[24];
			e->valueText(id, b, sizeof(b));
			b[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, i, onde::kFirstNames[i]);
			cv.setColumn(2, i, b);
		}
	}
	void legend(core::Legend& l, bool shift, const Context&) const override {
		l.setHint(shift ? "SHIFT = fine  SHIFT+strip = STRIP" : "MOD+turn = a link  MOD+lower = VLFO..");
	}
	void noteOn(int n, int velocity) override { e->noteOn(n, velocity); }
	void noteOff(int n) override { e->noteOff(n); }
	void releaseNotes() override { e->allOff(); }
	int gated() const override { return e->gated(); }
	void setSampleRate(float sr) override {
		sampleRate = sr;
		e->setSampleRate(sr);
	}
	void tick(int64_t, const Context&) override {
		// Core's ticks (24 a beat): the tempo of the LFO to the beat, smoothed.
		if (sinceTick > 8 && sampleRate > 0.f) {
			float bpm = 60.f * sampleRate / (static_cast<float>(sinceTick) * static_cast<float>(core::kPPQN));
			if (bpm > 20.f && bpm < 400.f)
				e->bpm += 0.2f * (bpm - e->bpm);
		}
		sinceTick = 0;
	}
	void transportReset() override { sinceTick = 0; }
	/// (analyse liens) The machine's MOD (its common sources: the routes' LFO, the
	/// rack's, LFO 2 / 3, RND STEP, the macros, the other machines, SEVE), set by
	/// CANOPEE (Canopee()); nullptr = none (a host alone: those sources at 0).
	const core::ModIn* mod = nullptr;
	int commonLeft = 0;  // (corr2 onde, O5) no longer used: the engine's block calls handCommon
	static void handHook(void* host) { static_cast<OndeHost*>(host)->handCommon(); }
	void handCommon() {
		if (!mod)
			return;
		float x[onde::kCommonSources] = {};
		x[core::MSRC_LFO] = mod->lfoNow;
		x[core::MSRC_PRESS] = mod->pressNow;
		// (corr2 onde, O5) KICK and RACK LFO smoothed (1 ms, corr flux F11) as a route reads them
		x[core::MSRC_RACK_LFO] = mod->src.now[core::MSRC_RACK_LFO];
		x[core::MSRC_KICK] = mod->src.now[core::MSRC_KICK];
		for (int s = core::MSRC_LFO2; s < onde::kCommonSources; s++)
			x[s] = mod->sourceNow(s);
		using MS = core::ModSources;
		const int a = mod->src.attack, d = mod->src.decay;
		e->common(x, MS::kAttack[a < 0 ? 0 : (a >= MS::kTimes ? MS::kTimes - 1 : a)], MS::kDecay[d < 0 ? 0 : (d >= MS::kTimes ? MS::kTimes - 1 : d)]);
	}
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		if (!c.running && freeBpm > 0.f)
			e->bpm = freeBpm;
		if (sinceTick < (1 << 30))
			sinceTick++;
		// (corr2 onde, O5) the sources handed at the start of the engine's own block
		// (one counter, no delay; nothing at rest: the engine runs no block then)
		e->blockHook = mod ? &OndeHost::handHook : nullptr;
		e->blockCtx = this;
		e->process(p.note, l, r);
		l = sane(l);
		r = sane(r);
	}
	// (corr2 onde, O1) The sources of the links by key in the sound ("srcKeys":
	// [[param, "ONDE.VLFO1"], ...]): a source added to the common piece (its
	// sources come first) moves the numbers of ONDE's own, not their keys.
	void writeKeys(json::Writer& w, const float* v) const override {
		w.raw(",");
		w.key("srcKeys");
		w.raw("[");
		bool first = true;
		for (int i = 0; i < onde::kLinks; i++) {
			const int p = onde::linkP(i, onde::LK_SRC);
			const int src = static_cast<int>(std::lround(v[p]));
			if (src <= onde::SRC_OFF || src >= onde::SRC_COUNT)
				continue;
			if (!first)
				w.raw(",");
			first = false;
			w.raw("[");
			w.integer(p);
			w.raw(",");
			w.str(onde::sourceKey(src));
			w.raw("]");
		}
		w.raw("]");
	}
	void readKeys(const json::Value& snap, float* v) const override { readSourceKeys(snap, v); }
	/// (static: the tests read a snapshot with it) `v` the params as the file
	/// numbered them; its link sources made today's numbers, its law set.
	static void readSourceKeys(const json::Value& snap, float* v) {
		{  // (lot2012 onde) a sound of before SHAPES: ANALOG's frames of then
			bool hasShapes = false;
			if (const json::Value* ps = snap.get("params"))
				if (ps->type == json::Value::Array)
					for (const json::Value& pv : ps->a)
						if (pv.type == json::Value::Array && pv.a.size() == 2 && static_cast<int>(pv.a[0].n) == onde::P_SHAPES)
							hasShapes = true;
			if (!hasShapes)
				v[onde::P_SHAPES] = 0.f;
		}
		const json::Value* keys = snap.get("srcKeys");
		if (keys && keys->type == json::Value::Array) {
			for (int i = 0; i < onde::kLinks; i++)
				v[onde::linkP(i, onde::LK_SRC)] = 0.f;
			for (const json::Value& kv : keys->a)
				if (kv.type == json::Value::Array && kv.a.size() == 2 && kv.a[1].type == json::Value::String) {
					const int p = static_cast<int>(kv.a[0].n);
					if (p < onde::P_LINKS || p >= onde::P_LAW || (p - onde::P_LINKS) % onde::LK_COUNT != onde::LK_SRC)
						continue;
					int src = onde::sourceOfKey(kv.a[1].s.c_str());
					v[p] = static_cast<float>(src < 0 ? onde::SRC_OFF : src);  // a key of a later build: the link off
				}
			return;
		}
		// A sound of before the keys (14/12): its numbers as the common piece of then had them.
		for (int i = 0; i < onde::kLinks; i++) {
			const int p = onde::linkP(i, onde::LK_SRC);
			v[p] = static_cast<float>(onde::sourceOf1412(static_cast<int>(std::lround(v[p]))));
		}
		// Its law: the law of then (0) only where it is heard (a NOTE link, a negative Curve).
		bool hasLaw = false;
		if (const json::Value* ps = snap.get("params"))
			if (ps->type == json::Value::Array)
				for (const json::Value& pv : ps->a)
					if (pv.type == json::Value::Array && pv.a.size() == 2 && static_cast<int>(pv.a[0].n) == onde::P_LAW)
						hasLaw = true;
		if (!hasLaw) {
			bool heard = false;
			for (int i = 0; i < onde::kLinks; i++) {
				const int src = static_cast<int>(std::lround(v[onde::linkP(i, onde::LK_SRC)]));
				const int dst = static_cast<int>(std::lround(v[onde::linkP(i, onde::LK_DST)]));
				if (src == onde::SRC_OFF || dst <= 0)
					continue;
				heard = heard || src == onde::SRC_NOTE || v[onde::linkP(i, onde::LK_CURVE)] <= -0.01f;
			}
			v[onde::P_LAW] = heard ? 0.f : 1.f;
		}
	}
	int presets() const override { return onde::kFactoryCount; }
	void presetName(int i, char* buf, size_t size) const override {
		std::snprintf(buf, size, "%s", i >= 0 && i < onde::kFactoryCount ? onde::factory()[i].name : "");
	}
	void loadPreset(int i) override {
		if (i >= 0 && i < onde::kFactoryCount)
			e->load(onde::factory()[i]);
	}
	bool pressurePerVoice() const override { return true; }
	const char* pressureWhat() const override { return "each key: the links of PRESS"; }
	void bendSet(float amount) override { e->bend(2.f * (amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount))); }
	bool glides() const override { return true; }  // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend (up to two octaves)
	bool drawsOwn() const override { return true; }
	bool drawOwn(uint32_t seed, int role) override {
		e->gen(seed, role, ondeStyleOf(style < 0 ? GS_PSYCHILL : style));
		for (int p = 0; p < onde::P_COUNT; p++)
			set(p, e->v[p]);
		return true;
	}
	void genStyle(int st) override { style = st; }
	void mutate(uint32_t seed, float amount) {
		e->mutate(seed, amount);
		for (int p = 0; p < onde::P_COUNT; p++)
			set(p, e->v[p]);
	}
};

inline std::unique_ptr<Host> makeOndeHost(int id) { return std::make_unique<OndeHost>(id); }
/// (corr2 onde, O1) A param of engine `e` a step may lock: not ONDE's link
/// sources (a lock keeps a fraction of the list, and the list grows) nor its law.
inline bool ondeLockable(int e, int p) {
	if (e != E_ONDE)
		return true;
	if (p == onde::P_LAW || p == onde::P_SHAPES)  // (lot2012 onde) SHAPES: the sound's
		return false;
	return !(p >= onde::P_LINKS && p < onde::P_LAW && (p - onde::P_LINKS) % onde::LK_COUNT == onde::LK_SRC);
}

}  // namespace canopee
