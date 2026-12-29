#pragma once
// (2026-11-17, lot SONS3 acoustique) BOWED and WINDS as CANOPEE engines: a
// canopee::Host each, as the replicas' (params by id, a first page, Device
// pages, factory sounds, the common page, the MOD wheel, the pressure, the
// bend), without a surface of their own: their params are the engines'.
// The engines themselves: Bowed.hpp and Winds.hpp (pure C++17).
//
// Registration in CANOPEE (Hosts.hpp includes this file after the replicas;
// Common.hpp, Library.hpp, PushCanopee.hpp have a line each): see
// RAPPORT_SONS3.md, "A faire a la fusion". Nothing here supposes a number
// for these engines: `engine` is what makeHost() was asked for.
#include "Hosts.hpp"
#include "Bowed.hpp"
#include "Winds.hpp"

namespace canopee {

/// What both hosts do alike: the params from the engine's table, the first
/// page and the Device pages from lists of ids, the values as words.
template <typename E, int NP, int NPages>
struct AcousticHost : Host {
	E e;
	const phys::ParamDef* defs = nullptr;
	int first[push::kEncoders] = {};
	core::DevicePage pageData[NPages];
	core::DeviceMap map;
	const char* pressText = "";
	const char* wheelText = nullptr;

	void init(int id, const phys::ParamDef* table, const int (&firstPage)[push::kEncoders], const char* const (&pageNames)[NPages],
	          const int (&pageIds)[NPages][push::kEncoders]) {
		engine = id;
		defs = table;
		count = NP;
		knobCount = NP;
		knob = e.v;
		for (int i = 0; i < NP; i++)
			range(i, table[i].lo, table[i].hi, PF_SOUND | (table[i].stepped ? PF_STEPPED : 0));
		for (int i = 0; i < push::kEncoders; i++)
			first[i] = firstPage[i];
		for (int p = 0; p < NPages; p++) {
			pageData[p].name = pageNames[p];
			for (int k = 0; k < push::kEncoders; k++) {
				int id2 = pageIds[p][k];
				if (id2 < 0) {
					pageData[p].control[k] = core::kDeviceNone;
					continue;
				}
				const phys::ParamDef& d = table[id2];
				core::DeviceKind kind = core::DEV_DIAL;
				switch (d.kind) {
					case phys::KIND_BIPOLAR: kind = core::DEV_BIPOLAR; break;
					case phys::KIND_PERCENT: kind = core::DEV_PERCENT; break;
					case phys::KIND_SWITCH: kind = core::DEV_SWITCH; break;
					case phys::KIND_NUMBER: kind = core::DEV_NUMBER; break;
					default: break;
				}
				pageData[p].control[k] = core::DeviceControl{id2, d.name, kind, d.steps};
			}
		}
		map.pages = pageData;
		map.count = NPages;
	}
	const core::DeviceMap& pages() const override { return map; }
	int firstParam(int encoder) const override { return encoder >= 0 && encoder < push::kEncoders ? first[encoder] : -1; }

	/// The value of param `id` as the display writes it.
	void valueText(int id, char* out, size_t size) const {
		if (id < 0 || id >= NP) {
			std::snprintf(out, size, "--");
			return;
		}
		const phys::ParamDef& d = defs[id];
		float x = get(id);
		if (d.kind == phys::KIND_SWITCH && d.steps) {
			int want = static_cast<int>(std::lround(x - d.lo)), k = 0;
			const char* s = d.steps;
			while (k < want && *s) {
				if (*s++ == '|')
					k++;
			}
			size_t n = 0;
			while (s[n] && s[n] != '|' && n + 1 < size) {
				out[n] = s[n];
				n++;
			}
			out[n] = 0;
		}
		else if (d.kind == phys::KIND_NUMBER)
			std::snprintf(out, size, "%d", static_cast<int>(std::lround(x)));
		else if (d.kind == phys::KIND_BIPOLAR)
			std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(x * 50.f)));
		else
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(norm(id) * 100.f)));
	}
	void event(const push::PushEvent& ev, const Context& c) override {
		// (corr3) Shift + strip: the bender, or the bow / the breath as Strip says (it did nothing).
		if (ev.type == push::PushEvent::Type::StripTouch) {
			if (!ev.down)
				e.stripAmount = 0.f;
			return;
		}
		if (ev.type == push::PushEvent::Type::Strip) {
			const float b = canopee::stripBendSemis(ev.strip);
			e.stripAmount = 0.5f * b;
			if (e.strip() == 0)
				e.bendSemis = b;
			return;
		}
		if (ev.type != push::PushEvent::Type::Encoder)
			return;
		int i = static_cast<int>(ev.encoder);
		if (i < 0 || i >= push::kEncoders || ev.delta == 0)
			return;
		int id = first[i];
		if (id < 0)
			return;
		if (stepped(id))
			set(id, get(id) + (ev.delta > 0 ? 1.f : -1.f));
		else
			set(id, get(id) + (hi[id] - lo[id]) * 0.02f * static_cast<float>(ev.delta) * (c.shift ? 0.1f : 1.f));
	}
	void render(core::Canvas& cv, const Context&) const override {
		for (int i = 0; i < push::kEncoders; i++) {
			char b[16];
			valueText(first[i], b, sizeof(b));
			b[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, i, first[i] >= 0 ? defs[first[i]].name : "");
			cv.setColumn(2, i, b);
		}
	}
	void noteOn(int n, int velocity) override { e.noteOn(n, velocity); }
	void noteOff(int n) override { e.noteOff(n); }
	void releaseNotes() override { e.allOff(); }
	int gated() const override { return e.gated(); }
	void setSampleRate(float sr) override {
		sampleRate = sr;
		e.setSampleRate(sr);
	}
	void process(const Context&, const Pressure& p, float& l, float& r) override { e.process(l, r, p.note, p.most); }
	bool pressurePerVoice() const override { return true; }
	const char* pressureWhat() const override { return pressText; }
	const char* wheelName() const override { return wheelText; }
	float wheelGet() const override { return e.wheel; }
	void wheelSet(float v) override { e.wheel = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	/// The bend: CANOPEE sends it over two semitones a side (Canopee::kLinkBendRange);
	/// a slide of CHANT goes further (its glide rides on the bend): kept, up to
	/// two octaves. STRIP = BOW / POS / BREATH: the finger on the strip plays that instead (event).
	bool glides() const override { return true; }      // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend
	float linkReach() const override { return 12.f; }  // (lot1512 ondebasse) a link's bend reaches two octaves here, as before
	void bendSet(float amount) override {
		float a = amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount);
		e.bendSemis = 2.f * a;
	}
	/// GEN and MUTATE of the engine's own (CANOPEE's DRAW and MUTATE of SOUND
	/// go through the common page and the factory sounds, as for every engine).
	void gen(uint32_t seed, int style) { e.gen(seed, style); }
	void mutate(uint32_t seed, float amount) { e.mutate(seed, amount); }
};

// --- BOWED ---------------------------------------------------------------------------------
namespace acoustic {
constexpr int kBowedPages = 4;
constexpr const char* kBowedPageNames[kBowedPages] = {"BOW", "STRING", "PLAYER", "SECTION"};
constexpr int kBowedFirst[push::kEncoders] = {bowed::P_FORCE, bowed::P_SPEED, bowed::P_POSITION, bowed::P_BRIGHT,
                                              bowed::P_WOOD, bowed::P_VIBRATO, bowed::P_BODY, bowed::P_STYLE};
constexpr int kBowedPageIds[kBowedPages][push::kEncoders] = {
	{bowed::P_FORCE, bowed::P_SPEED, bowed::P_POSITION, bowed::P_ROSIN, bowed::P_ATTACK, bowed::P_ACCENT, bowed::P_RELEASE, bowed::P_PRESS},
	{bowed::P_BODY, bowed::P_STYLE, bowed::P_BRIGHT, bowed::P_WOOD, bowed::P_RING, bowed::P_TUNE, -1, bowed::P_VOLUME},
	{bowed::P_VIBRATO, bowed::P_VIB_RATE, bowed::P_VIB_DELAY, bowed::P_PLAY, bowed::P_GLIDE, bowed::P_STRIP, -1, -1},
	{bowed::P_PLAYERS, bowed::P_SPREAD, -1, -1, -1, -1, -1, -1},
};
constexpr int kWindsPages = 3;
constexpr const char* kWindsPageNames[kWindsPages] = {"MOUTH", "PLAYER", "BORE"};
constexpr int kWindsFirst[push::kEncoders] = {winds::P_BREATH, winds::P_EMBOUCH, winds::P_AIR, winds::P_BRIGHT,
                                              winds::P_OVERBLOW, winds::P_VIBRATO, winds::P_MODEL, winds::P_PLAY};
constexpr int kWindsPageIds[kWindsPages][push::kEncoders] = {
	{winds::P_BREATH, winds::P_EMBOUCH, winds::P_AIR, winds::P_OVERBLOW, winds::P_ATTACK, winds::P_TONGUE, winds::P_RELEASE, winds::P_PRESS},
	{winds::P_VIBRATO, winds::P_VIB_RATE, winds::P_VIB_DELAY, winds::P_PLAY, winds::P_GLIDE, winds::P_STRIP, -1, -1},
	{winds::P_MODEL, winds::P_BRIGHT, winds::P_TUNE, winds::P_ORNAMENT, -1, -1, -1, winds::P_VOLUME},  // (lot 0312) ORNAMENT
};
}  // namespace acoustic

struct BowedHost : AcousticHost<bowed::Engine, bowed::P_COUNT, acoustic::kBowedPages> {
	explicit BowedHost(int id) {
		init(id, bowed::kParams, acoustic::kBowedFirst, acoustic::kBowedPageNames, acoustic::kBowedPageIds);
		pressText = "the bow: speed and force, the vibrato deeper (per note)";
		wheelText = "Bow";
	}
	// (29/12) The added Sustain, reached in the time of RING.
	int ctl = 0;
	void envRun(int samples) { envHand(e.own, norm(bowed::P_RING), sampleRate, samples); }
	void noteOn(int n, int velocity) override {
		envRun(0);
		e.noteOn(n, velocity);
	}
	void process(const Context&, const Pressure& p, float& l, float& r) override {
		if (--ctl <= 0) {
			ctl = 8;
			envRun(8);
		}
		e.process(l, r, p.note, p.most);
	}
	void legend(core::Legend& l, bool shift, const Context&) const override {
		l.setHint(shift ? "SHIFT = fine"
		          : e.bodyType() == bowed::BODY_ERHU ? "ERHU  WOOD = the skin  ACCENT = from under the note  GLIDE  press = the bow"
		          : e.rubbed() ? "FORCE POSITION SPEED  ROSIN = grain, notches  STYLE PIZZ = tapped  press = the bow"
		                       : "FORCE light..crunch  POSITION ponticello..tasto  press = the bow");
	}
	int modelParam() const override { return bowed::P_BODY; }
	int modelsBefore() const override { return bowed::kBodiesBefore; }
	int presetModel(int i) const override {
		for (const auto& s : bowed::kFactory[i < 0 || i >= bowed::kFactoryCount ? 0 : i].set)
			if (s[0] == static_cast<float>(bowed::P_BODY))
				return static_cast<int>(s[1]);
		return static_cast<int>(bowed::kParams[bowed::P_BODY].def);
	}
	int presets() const override { return bowed::kFactoryCount; }
	void presetName(int i, char* buf, size_t size) const override {
		std::snprintf(buf, size, "%s", i >= 0 && i < bowed::kFactoryCount ? bowed::kFactory[i].name : "");
	}
	void loadPreset(int i) override { bowed::loadFactory(e, i); }
};

struct WindsHost : AcousticHost<winds::Engine, winds::P_COUNT, acoustic::kWindsPages> {
	explicit WindsHost(int id) {
		init(id, winds::kParams, acoustic::kWindsFirst, acoustic::kWindsPageNames, acoustic::kWindsPageIds);
		pressText = "the breath (per note)";
		wheelText = "Breath";
	}
	// (lot 19) The added DECAY: from a louder start to the breath.
	void noteOn(int n, int velocity) override {
		e.decay = envOf(ENV_DECAY);
		e.noteOn(n, velocity);
	}
	void process(const Context&, const Pressure& p, float& l, float& r) override {
		e.decay = envOf(ENV_DECAY);
		e.process(l, r, p.note, p.most);
	}
	void legend(core::Legend& l, bool shift, const Context&) const override {
		const int m = e.model();
		l.setHint(shift ? "SHIFT = fine"
		          : m == winds::M_SHAKU   ? "SHAKU  press = the breath  SHIFT+strip = meri  hard pad = muraiki"
		          : m == winds::M_BANSURI ? "BANSURI  press = the breath  hard pad = the kan  LEGATO = meend"
		          : m == winds::M_NEY     ? "NEY  press = the breath  AIR  VIBRATO = the head  ORNAMENT = from under"
		          : m == winds::M_ZURNA   ? "ZURNA  press = the breath  ORNAMENT = the finger's trill  BRIGHT"
		          : m == winds::M_DUDUK   ? "DUDUK  press = the breath  ORNAMENT = the scoop  BORE page"
		                                  : "BREATH  EMBOUCH reed/lips  OVERBLOW = the upper register  press = the breath");
	}
	/// (lot 0312) CANOPEE's DRAW asks WINDS for a sound of its own for the
	/// style: the winds of the world where the style is of the forest, the
	/// chill, the trance of the parties; the five before by the role elsewhere.
	int drawStyle = -1;
	bool drawsOwn() const override { return true; }
	void genStyle(int st) override { drawStyle = st; }
	bool jazzHorns = false;  // (lot1512 son, 8) DRAW law 3 in JAZZ: the tenor sax or the trumpet
	bool newWinds = false;   // (moteurs 5) DRAW law 12: NEY and ZURNA, and the world's winds in WORLD and AFRO
	void genLaw(int law) override { newWinds = law >= 12; }
	static constexpr int kStyleWorld = 27;  // GS_WORLD, AFRO after it (checked in PushCanopee.hpp)
	int askHorn = 0;         // (lot2012 canopee2) CHANT's GEN asks: 1 the tenor sax, 2 the trumpet (0 = as drawn)
	bool drawOwn(uint32_t seed, int role) override {
		using W = winds::Engine;
		if (jazzHorns || askHorn) {
			const bool sax = askHorn ? askHorn == 1 : ((seed >> 7) & 1u) == 0u;
			e.gen(seed, sax ? W::G_SOLO : W::G_HORNS);
			e.v[winds::P_MODEL] = static_cast<float>(sax ? winds::M_SAX : winds::M_BRASS);
			e.v[winds::P_PLAY] = role == 2 ? phys::PLAY_LEGATO : phys::PLAY_POLY;  // 2: CAT_LEAD, as below
			return true;
		}
		// Lines.hpp GS_*: PSYCHILL FOREST DUB AMBIENT TRANCE GOA DOWNTEMPO PROG, TRIBE ... HI-TECH.
		static const int8_t kWorld[16][3] = {
			{W::G_SHAKU, W::G_BANSURI, W::G_DUDUK},    // PSYCHILL
			{W::G_DUDUK, W::G_BANSURI, W::G_SHAKU},    // FOREST
			{W::G_SOLO, W::G_BREATHY, W::G_REEDS},     // DUB
			{W::G_SHAKU, W::G_BREATHY, W::G_SHAKU},    // AMBIENT
			{W::G_SOLO, W::G_HORNS, W::G_WILD},        // TRANCE
			{W::G_BANSURI, W::G_SHAKU, W::G_WILD},     // GOA
			{W::G_BANSURI, W::G_DUDUK, W::G_BREATHY},  // DOWNTEMPO
			{W::G_HORNS, W::G_SECTION, W::G_REEDS},    // PROG
			{W::G_DUDUK, W::G_BANSURI, W::G_HORNS},    // TRIBE
			{W::G_HORNS, W::G_WILD, W::G_REEDS},       // TEKNO
			{W::G_HORNS, W::G_WILD, W::G_HORNS},       // HARDTEK
			{W::G_HORNS, W::G_WILD, W::G_REEDS},       // HARDTECHNO
			{W::G_HORNS, W::G_WILD, W::G_HORNS},       // HARDCORE
			{W::G_SOLO, W::G_WILD, W::G_BANSURI},      // FULL-ON
			{W::G_SHAKU, W::G_WILD, W::G_DUDUK},       // DARKPSY
			{W::G_WILD, W::G_SOLO, W::G_BANSURI},      // HI-TECH
		};
		int st = drawStyle >= 0 && drawStyle < 16 ? static_cast<int>(kWorld[drawStyle][seed % 3u])
		                                             : static_cast<int>(role == 7 ? W::G_HORNS : W::G_SOLO);  // 7: CAT_BRASS
		if (newWinds) {
			// A fourth place in the styles above, the world's five in WORLD and AFRO (Lines.hpp: 27, 28).
			static const int8_t kNew[16] = {W::G_NEY, W::G_ZURNA, W::G_NEY, W::G_NEY, W::G_NEY, W::G_ZURNA, W::G_NEY, W::G_NEY,
			                                W::G_ZURNA, W::G_ZURNA, W::G_ZURNA, W::G_ZURNA, W::G_ZURNA, W::G_ZURNA, W::G_NEY, W::G_ZURNA};
			if (drawStyle >= 0 && drawStyle < 16 && (seed >> 9) % 4u == 0u)
				st = kNew[drawStyle];
			else if (drawStyle == kStyleWorld || drawStyle == kStyleWorld + 1)
				st = W::G_DUDUK + static_cast<int>((seed >> 9) % 5u);
		}
		e.gen(seed, st);
		// CANOPEE plays chords: POLY, unless the role is a lead (a line, slurred).
		e.v[winds::P_PLAY] = role == 2 ? phys::PLAY_LEGATO : phys::PLAY_POLY;  // 2: CAT_LEAD
		return true;
	}
	int modelParam() const override { return winds::P_MODEL; }
	int modelsBefore() const override { return winds::kModelsBefore; }
	int presetModel(int i) const override {
		for (const auto& s : winds::kFactory[i < 0 || i >= winds::kFactoryCount ? 0 : i].set)
			if (s[0] == static_cast<float>(winds::P_MODEL))
				return static_cast<int>(s[1]);
		return static_cast<int>(winds::kParams[winds::P_MODEL].def);
	}
	int presets() const override { return winds::kFactoryCount; }
	void presetName(int i, char* buf, size_t size) const override {
		std::snprintf(buf, size, "%s", i >= 0 && i < winds::kFactoryCount ? winds::kFactory[i].name : "");
	}
	void loadPreset(int i) override { winds::loadFactory(e, i); }
};

/// What makeHost() calls for the two engines (Hosts.hpp declares them).
inline std::unique_ptr<Host> makeBowedHost(int id) { return std::make_unique<BowedHost>(id); }
inline std::unique_ptr<Host> makeWindsHost(int id) { return std::make_unique<WindsHost>(id); }

}  // namespace canopee
