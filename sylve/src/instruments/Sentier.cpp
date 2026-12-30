// Push SENTIER — the song mode of the rack, played from the Push.
//
// The Rack side only: the jacks, the patch, the panel. The songs, the player,
// GEN / MUTATE and every gesture are in machines/sentier/ (Rack-free, tested):
// Song.hpp, PushSentier.hpp. SENTIER has no sound: it asks Push Core for the
// rack scenes (core/SongLink.hpp), which launches them as its Session page does.
//
// Jacks: NEXT (a gate = the next section on the bar line), RESET (the top of
// the song), HOLD (held high = the song waits; low again = it goes on); out:
// SECTION (a pulse at each section), BAR (a pulse at each bar of the song),
// END (a pulse at its end), POS (0-10 V along the song), SCENE (A1 = 0 V ...
// D8 = 10 V, the scene of the section that plays).
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSpot.hpp"
#include "../core/AppBridge.hpp"
#include "../core/AppSay.hpp"
#include "../core/SessionColumns.hpp"
#include "../core/Wheel.hpp"
#endif
#include "../core/FbCache.hpp"
#include "../core/PaintCache.hpp"
#include "../core/SongLink.hpp"
#include "../core/SceneRoles.hpp"
#include "../core/RackStyleNow.hpp"  // (lot 0812F gensons) the style of the rack
#include "../core/SpscQueue.hpp"
#include "../core/TextWrap.hpp"
#include "../core/cernes/SentierGeom.hpp"
#include "../facades/Look.hpp"
#include "../machines/sentier/PushSentier.hpp"

#include <memory>
#include <string>

struct Sentier : Instrument {
	enum ParamId { PARAMS_LEN };
	enum InputId { NEXT_INPUT, RESET_INPUT, HOLD_INPUT, INPUTS_LEN };
	enum OutputId { SECTION_OUTPUT, BAR_OUTPUT, END_OUTPUT, POS_OUTPUT, SCENE_OUTPUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	std::unique_ptr<pushsentier::Surface> surface_;
	SpscQueue<pushsentier::Surface::Edit, 64> edits_;  // the panel (UI thread) -> process()
	dsp::SchmittTrigger nextTrig_, resetTrig_, holdTrig_;
	bool holdHigh_ = false;
	float rackBpm_ = 0.f;  // (v6, S13) the tempo before a song set its own (0 = none kept)
	// The tempo asked of Core last (0 = none), and whether it got there (a ramp of
	// 8 bars): away from it after that, the hand turned the rack's, rackBpm_ is let go.
	float askedBpm_ = 0.f;
	bool askedThere_ = false;
	// (lot 0812F gensons) The style of the rack chosen on Session (core/RackStyleNow.hpp):
	// SENTIER has no column there, so it is told; a choice before this module was made is not.
	uint32_t rackStyleSeen_ = core::rackgen::styleNow().serial.load(std::memory_order_relaxed);
	dsp::PulseGenerator sectionPulse_, barPulse_, endPulse_;
	uint32_t saidSeen_ = 0;
	int lookCountdown_ = 0;

	/// What the panel draws, published at the redraw (double buffer).
	struct Shown {
		int song = 0, sel = 0, page = 0;
		int state = 0, playSong = -1, playSection = -1, pendSong = -1, pendSection = -1;
		bool loop = false, rec = false;
		int inPass = 0, pass = 0;
		sentier::Song cur;
		bool full[sentier::kSongs] = {};
		char names[sentier::kSongs][sentier::kNameLen + 1] = {};
		uint16_t bpm[sentier::kSongs] = {};
		uint8_t end[sentier::kSongs] = {};
		int style = 0;
#ifdef PUSHRACK_APP
		// What its page shows besides (res/pages/sentier.js).
		int inSection = 0, genRange = 0, genLength = 0, genTempo = 0, mutate = 0;
		bool derive = false;
		float bpmNow = 0.f;
		uint32_t usedScenes = 0;
		char sceneNames[32][sentier::kNameLen + 1] = {};
		uint8_t heat[32] = {};  // how much a scene holds, % (sentier::lookHeat, what GEN goes by)
		uint8_t count[sentier::kSongs] = {};
		int8_t scenes[sentier::kSongs][sentier::kSections] = {};
		uint16_t lengths[sentier::kSongs][sentier::kSections] = {};
#endif
	};
	Shown shown_[2];
	std::atomic<int> shownFront_{0};

	Sentier() {
		surface_ = std::make_unique<pushsentier::Surface>();
		surface_->derive = true;  // (lot 1212 jointures) a new SENTIER: GEN derives the scenes it lacks
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configInput(NEXT_INPUT, "NEXT: a gate = the next section, on the bar line");
		configInput(RESET_INPUT, "RESET: a gate = the song from its top, on the bar line");
		configInput(HOLD_INPUT, "HOLD: high = the song waits at its section, low = it goes on");
		configOutput(SECTION_OUTPUT, "SECTION: a pulse at the start of each section");
		configOutput(BAR_OUTPUT, "BAR: a pulse at each bar of the song");
		configOutput(END_OUTPUT, "END: a pulse at the end of the song");
		configOutput(POS_OUTPUT, "POS: 0-10 V along the song");
		configOutput(SCENE_OUTPUT, "SCENE: the scene of the section that plays (A1 = 0 V ... D8 = 10 V)");
	}
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		surface_->moduleId = id;
	}
	void onRemove(const RemoveEvent& e) override {
		core::SongLink::get().quiet(id);
		Instrument::onRemove(e);
	}

	// --- Instrument ---------------------------------------------------------------------
	const char* pushName() const override { return "SENTIER"; }
	// (lot 0812F gensons) Its styles by name, for the style of the rack (core/RackGen.hpp).
	int rackStyleCount() const override { return sentier::kStyles; }
	const char* rackStyleName(int i) const override { return sentier::kStyleNames[i]; }
	push::PushColor pushColor() const override { return push::PushColor::Yellow; }
	push::ButtonColor slotColor() const override { return push::ButtonColor::Yellow; }
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	const char* rateAbsent() const override { return "it walks the song on Core's bars"; }
	bool pageDiceAllowed() const override { return false; }
	// (lot 0812B) Record = REC (PlayWrite said "nothing to record here"): the
	// button reaches the surface.
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	int ownDevicePages() const override { return 1 + pushsentier::kDevPages; }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &pushsentier::kTabs; }
	void legend(core::Legend& l, bool shiftLayer) const override { surface_->legend(l, shiftLayer); }
	bool surfaceLegend(bool shiftLayer) const override {
		(void) shiftLayer;
		return true;
	}

	pushsentier::Ctx ctx(const ProcessArgs* args = nullptr) const {
		pushsentier::Ctx c;
		c.running = running();
		c.tick = currentTick();
		c.shift = shiftHeld();
		c.frame = args ? args->frame : 0;
		return c;
	}
	void sayAll() {
		if (surface_->saidCount != saidSeen_) {
			saidSeen_ = surface_->saidCount;
			flash("%s", surface_->said);
		}
	}
	void onFocusChanged(bool f) override {
		if (!f)
			surface_->releaseAll();
	}
	void onPushEvent(const push::PushEvent& e) override {
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e, ctx());
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { s = surface_->set; });
		sayAll();
	}

	/// The scenes of the rack that hold something (a machine of 32 patterns has
	/// that pattern), and their names: what GEN builds a song from.
	/// (lot 0812B) And what each holds: FORET (the kick), RACINE / SPORE (the
	/// bass), how many machines (sentier::SceneLook): GEN ranks them by that.
	void lookAtTheRack() {
		uint32_t used = 0;
		sentier::SceneLook look[32];
		uint32_t sounds[sentier::kRoles] = {};  // (corrjeu) the scenes a role leaves a machine in
		core::Registry::get().forEach([&](Instrument* inst) {
			if (inst == this)
				return;
			const int patterns = inst->patterns.count.load(std::memory_order_relaxed);
			if (patterns > 0 && !sceneroles::soundless(inst->rackKind()))
				for (int r = 0; r < sentier::kRoles; r++)
					if (!sceneroles::leavesOut(r, sceneroles::classOf(inst->rackKind())))
						sounds[r] |= patterns > core::PatternLink::kLegacy ? inst->patterns.used.load(std::memory_order_relaxed) : ~0u;
			if (patterns > core::PatternLink::kLegacy) {
				uint32_t u = inst->patterns.used.load(std::memory_order_relaxed);
				used |= u;
				const char* n = inst->rackKind();
				bool kick = sceneroles::nameIs(n, "FORET"), bass = sceneroles::holdsBass(n);
				for (int k = 0; k < 32; k++)
					if ((u >> k) & 1u) {
						look[k].machines = static_cast<uint8_t>(look[k].machines + 1);
						look[k].kick |= kick ? 1 : 0;
						look[k].bass |= bass ? 1 : 0;
					}
			}
		});
		surface_->usedScenes = used;
		for (int r = 0; r < sentier::kRoles; r++)
			surface_->roleSounds[r] = sounds[r];
		surface_->bpmNow = core::Registry::get().transport.bpm.load(std::memory_order_relaxed);  // (lot 0812I session2) GEN's LENGTH
		for (int k = 0; k < 32; k++)
			surface_->sceneLook[k] = look[k];
		session::SceneMap& m = session::sharedMap();
		for (int n = 0; n < 32; n++)
			std::snprintf(surface_->sceneNames[n], sizeof(surface_->sceneNames[n]), "%.8s", m.names[n]);
	}

	void processAudio(const ProcessArgs& args) override {
		pushsentier::Surface& s = *surface_;
		s.moduleId = id;
		pushsentier::Ctx c = ctx(&args);
		pushsentier::Surface::Edit ed;
		while (edits_.pop(ed))
			s.applyEdit(ed, c);
		// The jacks.
		if (nextTrig_.process(inputs[NEXT_INPUT].getVoltage(), 0.1f, 1.f))
			s.lowerPress(pushsentier::L_NEXT, c);
		if (resetTrig_.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 1.f))
			s.restartPress(c);
		if (inputs[HOLD_INPUT].isConnected()) {
			holdTrig_.process(inputs[HOLD_INPUT].getVoltage(), 0.1f, 1.f);
			bool high = holdTrig_.isHigh();
			if (high != holdHigh_) {
				holdHigh_ = high;
				bool plays = s.player.state == sentier::Player::PLAY || s.player.state == sentier::Player::ARMED;
				// (v6, S1) high while it plays: HOLD; low again from HOLD: on.
				// Nothing else (a gate on a stopped song started it from section 1).
				if ((high && plays) || (!high && s.player.state == sentier::Player::HOLD))
					s.playPress(c);
			}
		}
		if (--lookCountdown_ <= 0) {
			lookCountdown_ = static_cast<int>(args.sampleRate / 10.f);
			lookAtTheRack();
			if (askedBpm_ > 0.f) {
				if (std::fabs(s.bpmNow - askedBpm_) <= 0.05f)
					askedThere_ = true;
				else if (askedThere_) {
					rackBpm_ = askedBpm_ = 0.f;
					askedThere_ = false;
				}
			}
			// (lot 0812F gensons) the style of the rack: SENTIER's STYLE by name (MENTAL included)
			int genre = core::rackgen::kOwn;
			if (core::rackgen::styleSince(rackStyleSeen_, genre) && genre >= 0)
				s.rackStyleTake(rackStyleFor(genre), genre);  // (corr2 genres, N6) the genre kept for the song
		}
		s.process(c);
		s.advance(args.sampleTime);
		if (s.tempoAsk) {
			s.tempoAsk = false;
			const bool atOnce = s.tempoNow;  // TEMPO turned on the song that plays
			s.tempoNow = false;
			askedBpm_ = 0.f;
			askedThere_ = false;
			core::Transport& tr = core::Registry::get().transport;
			// (lot 0812C live, ANALYSE_0712 D4) from one song to the next (a
			// song tempo already in force, or back to the rack's): the tempo
			// glides over Core's SONG RAMP (SETS page; off = at once). The
			// first song tempo of a set still jumps, as before.
			if (s.tempoBpm > 0.f) {
				// (v6, S13) the rack's tempo kept before the first song tempo.
				const bool next = !atOnce && (rackBpm_ > 0.f || s.bridgeSong >= 0);
				if (rackBpm_ <= 0.f)
					rackBpm_ = tr.bpm.load(std::memory_order_relaxed);
				askedBpm_ = s.tempoBpm;
				if (next)
					tr.askBpmGlide(s.tempoBpm);
				else
					tr.askBpm(s.tempoBpm);
			}
			else if (rackBpm_ > 0.f) {
				if (atOnce)
					tr.askBpm(rackBpm_);
				else
					tr.askBpmGlide(rackBpm_);
				rackBpm_ = 0.f;
			}
		}
		if (s.gateSection) {
			s.gateSection = false;
			sectionPulse_.trigger(1e-3f);
		}
		if (s.gateBar) {
			s.gateBar = false;
			barPulse_.trigger(1e-3f);
		}
		if (s.gateEnd) {
			s.gateEnd = false;
			endPulse_.trigger(1e-3f);
		}
		outputs[SECTION_OUTPUT].setVoltage(sectionPulse_.process(args.sampleTime) ? 10.f : 0.f);
		outputs[BAR_OUTPUT].setVoltage(barPulse_.process(args.sampleTime) ? 10.f : 0.f);
		outputs[END_OUTPUT].setVoltage(endPulse_.process(args.sampleTime) ? 10.f : 0.f);
		// Where the song is.
		const sentier::Player& p = s.player;
		float pos = 0.f, scene = 0.f;
		if ((outputs[POS_OUTPUT].isConnected() || outputs[SCENE_OUTPUT].isConnected()) && p.active() && p.song >= 0
		    && s.set.song[p.song].valid(p.section)) {
			const sentier::Song& sg = s.set.song[p.song];
			int total = sg.totalBars();
			int inSec = 0, pass = 0, inPass = 0;
			int64_t bar = c.tick >= 0 ? core::meter::barIndex(c.tick) : 0;
			p.position(s.set, bar, inSec, pass, inPass);
			pos = total > 0 ? 10.f * static_cast<float>(sg.barOf(p.section) + inSec) / static_cast<float>(total) : 0.f;
			int sc = sg.s[p.section].scene;
			scene = sc >= 0 ? 10.f * static_cast<float>(sc) / 31.f : -1.f;  // (v6, S19) "--": -1 V (A1 is 0 V)
		}
		outputs[POS_OUTPUT].setVoltage(math::clamp(pos, 0.f, 10.f));
		outputs[SCENE_OUTPUT].setVoltage(scene);  // (v6) -1 V = a section without a scene
		sayAll();
	}

	void render(core::Canvas& cv) override {
		pushsentier::Surface& s = *surface_;
		s.render(cv, ctx());
		// The panel's picture.
		int back = 1 - shownFront_.load(std::memory_order_relaxed);
		Shown& sh = shown_[back];
		sh.song = s.song;
		sh.sel = s.sel;
		sh.page = s.page;
		sh.state = s.player.state;
		sh.playSong = s.player.song;
		sh.playSection = s.player.section;
		sh.pendSong = s.player.pendSong;
		sh.pendSection = s.player.pendSection;
		sh.loop = s.player.loop;
		sh.rec = s.rec;
		sh.cur = s.cur();
		sh.style = s.style;
		int inSec = 0;
		int64_t bar = running() ? core::meter::barIndex(currentTick()) : s.player.startBar;
		if (!s.player.position(s.set, bar, inSec, sh.pass, sh.inPass))
			sh.pass = sh.inPass = 0;
		for (int i = 0; i < sentier::kSongs; i++) {
			sh.full[i] = !s.set.song[i].empty();
			std::memcpy(sh.names[i], s.set.song[i].name, sizeof(sh.names[i]));
			sh.bpm[i] = s.set.song[i].bpm;
			sh.end[i] = s.set.song[i].end;
		}
#ifdef PUSHRACK_APP
		sh.inSection = inSec;
		sh.genRange = s.genRange;
		sh.genLength = s.genLength;
		sh.genTempo = s.genTempoStyle ? 2 : s.genTempoAuto ? 1 : 0;
		sh.mutate = static_cast<int>(s.mutateAmount * 100.f + 0.5f);
		sh.derive = s.derive;
		sh.bpmNow = s.bpmNow;
		sh.usedScenes = s.usedScenes;
		std::memcpy(sh.sceneNames, s.sceneNames, sizeof(sh.sceneNames));
		int most = 0;
		for (const sentier::SceneLook& l : s.sceneLook)
			most = std::max(most, static_cast<int>(l.machines));
		for (int k = 0; k < 32; k++)
			sh.heat[k] = static_cast<uint8_t>(sentier::lookHeat(s.sceneLook[k], most) * 100.f + 0.5f);
		for (int i = 0; i < sentier::kSongs; i++) {
			const sentier::Song& sg = s.set.song[i];
			sh.count[i] = sg.count;
			for (int k = 0; k < sg.count && k < sentier::kSections; k++) {
				sh.scenes[i][k] = sg.s[k].scene;
				sh.lengths[i][k] = static_cast<uint16_t>(sg.s[k].total());
			}
		}
#endif
		shownFront_.store(back, std::memory_order_release);
		const char* st = s.player.state == sentier::Player::PLAY ? "PLAY" : s.player.state == sentier::Player::HOLD ? "HOLD"
		                 : s.player.state == sentier::Player::ARMED                                               ? "ARMED"
		                                                                                                          : "stopped";
		char lab[16];
		s.cur().label(s.song, lab, sizeof(lab));
		setStatus("%s  %s  %d sections", lab, st, s.cur().count);
	}
	const Shown& shown() const { return shown_[shownFront_.load(std::memory_order_acquire)]; }
	void ask(uint8_t op, int song, int section, int value, const char* text = "", int field = 0) {
		pushsentier::Surface::Edit e;
		e.op = op;
		e.song = static_cast<int8_t>(song);
		e.section = static_cast<int8_t>(section);
		e.value = static_cast<int16_t>(value);
		std::snprintf(e.text, sizeof(e.text), "%s", text);
		e.field = static_cast<uint8_t>(field);
#ifdef PUSHRACK_APP
		e.gesture = appcore::pageMixGesture;
#endif
		edits_.push(e);
	}

	void onReset() override {
		pushsentier::Surface& s = *surface_;
		core::SongLink::get().quiet(id);
		rackBpm_ = askedBpm_ = 0.f;
		for (sentier::Song& sg : s.set.song)
			sg.clear();
		for (sentier::Song& sg : s.anchor)
			sg.clear();
		s.song = s.sel = s.page = 0;
		s.style = sentier::ST_TEKNO;
		s.mutateAmount = 0.35f;
		s.genRange = sentier::GR_ALL;  // (lot 0812I session2)
		s.genLength = 0;
		s.derive = true;  // (lot 1212 jointures)
		s.genTempoStyle = false;  // (corr genres)
		s.genTempoAuto = true;    // (corr2 genres, N7) a new SENTIER: a genre's style gives its tempo
		s.loaded();
	}

	// --- the patch ---------------------------------------------------------------------
	static json_t* songToJson(const sentier::Song& sg) {
		// An empty song can already have an ending, a tempo or a generation target.
		if (sg.empty() && !sg.name[0] && sg.end == sentier::END_STOP && !sg.bpm && !sg.target && sg.genre < 0)
			return json_null();
		json_t* j = json_object();
		json_object_set_new(j, "name", json_string(sg.name));
		json_object_set_new(j, "end", json_integer(sg.end));
		json_object_set_new(j, "bpm", json_integer(sg.bpm));
		if (sg.target > 0)  // (corr genres, G33) the length LENGTH asked (absent = PLAN)
			json_object_set_new(j, "target", json_integer(sg.target));
		if (sg.genre >= 0)  // (corr2 genres, N6) the rack's genre it was made for (absent = its name says it)
			json_object_set_new(j, "genre", json_integer(sg.genre));
		json_t* a = json_array();
		for (int i = 0; i < sg.count; i++) {
			int v[12];
			sentier::sectionPack(sg.s[i], v);
			sentier::sectionPackVary(sg.s[i], v + 6);  // (lot 1212 jointures) OUT, WHEN, FILL after the six
			sentier::sectionPackJump(sg.s[i], v + 9);  // (lot2012 core2) JUMP, its times: only when it jumps
			v[11] = sg.s[i].chance;  // (lot 2512, machines) CHANCE: only when it is not 100
			const int n = sentier::sectionNumbers(sg.s[i]);
			json_t* x = json_array();
			for (int k = 0; k < n; k++)
				json_array_append_new(x, json_integer(v[k]));
			json_array_append_new(a, x);
		}
		json_object_set_new(j, "sections", a);
		return j;
	}
	static void songFromJson(json_t* j, sentier::Song& sg) {
		sg.clear();
		if (!json_is_object(j))
			return;
		if (json_t* n = json_object_get(j, "name"))
			std::snprintf(sg.name, sizeof(sg.name), "%s", json_string_value(n) ? json_string_value(n) : "");
		sg.end = static_cast<uint8_t>(json_integer_value(json_object_get(j, "end")));
		sg.bpm = static_cast<uint16_t>(json_integer_value(json_object_get(j, "bpm")));
		sg.target = static_cast<uint16_t>(math::clamp(static_cast<int>(json_integer_value(json_object_get(j, "target"))), 0, 65535));  // (corr genres)
		if (json_t* g = json_object_get(j, "genre"))  // (corr2 genres, N6)
			sg.genre = static_cast<int8_t>(math::clamp(static_cast<int>(json_integer_value(g)), -1, core::rackgen::kGenres - 1));
		json_t* a = json_object_get(j, "sections");
		size_t i;
		json_t* x;
		json_array_foreach(a, i, x) {
			if (sg.count >= sentier::kSections)
				break;
			int v[12] = {0, 8, 1, 0, 2, 0, 0, 0, 0, -1, 1, 100};  // (lot 1212 jointures) a patch from before: six, no variation; (lot2012 core2) no jump
			for (int k = 0; k < 12; k++)
				if (json_t* e = json_array_get(x, k))
					v[k] = static_cast<int>(json_integer_value(e));
			sentier::Section sec = sentier::sectionUnpack(v);
			sentier::sectionUnpackVary(sec, v + 6);
			sentier::sectionUnpackJump(sec, v + 9);
			sec.chance = sentier::chanceUnpack(v[11]);
			sg.insert(sg.count, sec);
		}
	}
	json_t* dataToJson() override {
		pushsentier::Surface& s = *surface_;
		json_t* root = json_object();
		json_object_set_new(root, "version", json_integer(1));
		json_t* songs = json_array();
		json_t* anchors = json_array();
		for (int i = 0; i < sentier::kSongs; i++) {
			json_array_append_new(songs, songToJson(s.set.song[i]));
			json_array_append_new(anchors, s.anchor[i].empty() ? json_null() : songToJson(s.anchor[i]));
		}
		json_object_set_new(root, "songs", songs);
		json_object_set_new(root, "anchors", anchors);
		json_object_set_new(root, "song", json_integer(s.song));
		json_object_set_new(root, "style", json_integer(s.style));
		json_object_set_new(root, "mutate", json_real(s.mutateAmount));
		json_object_set_new(root, "genRange", json_integer(s.genRange));    // (lot 0812I session2)
		json_object_set_new(root, "genLength", json_integer(s.genLength));  // (lot 0812I session2)
		json_object_set_new(root, "derive", json_boolean(s.derive));        // (lot 1212 jointures)
		json_object_set_new(root, "genTempo", json_boolean(s.genTempoStyle));  // (corr genres, T41)
		json_object_set_new(root, "genTempoAuto", json_boolean(s.genTempoAuto));  // (corr2 genres, N7)
		return root;
	}
	void dataFromJson(json_t* root) override {
		pushsentier::Surface& s = *surface_;
		rackBpm_ = askedBpm_ = 0.f;
		json_t* songs = json_object_get(root, "songs");
		json_t* anchors = json_object_get(root, "anchors");
		for (int i = 0; i < sentier::kSongs; i++) {
			songFromJson(json_array_get(songs, i), s.set.song[i]);
			songFromJson(json_array_get(anchors, i), s.anchor[i]);
		}
		s.song = static_cast<int>(json_integer_value(json_object_get(root, "song")));
		s.style = math::clamp(static_cast<int>(json_integer_value(json_object_get(root, "style"))), 0, sentier::kStyles - 1);
		if (json_t* m = json_object_get(root, "mutate"))
			s.mutateAmount = math::clamp(static_cast<float>(json_number_value(m)), 0.f, 1.f);
		// (lot 0812I session2) absent (a patch of before) = ALL, PLAN
		s.genRange = math::clamp(static_cast<int>(json_integer_value(json_object_get(root, "genRange"))), 0, sentier::kGenRanges - 1);
		s.genLength = math::clamp(static_cast<int>(json_integer_value(json_object_get(root, "genLength"))), 0, sentier::kGenLengths - 1);
		s.derive = json_is_true(json_object_get(root, "derive"));  // (lot 1212 jointures) a patch from before: off
		s.genTempoStyle = json_is_true(json_object_get(root, "genTempo"));  // (corr genres) absent = RACK
		s.genTempoAuto = json_is_true(json_object_get(root, "genTempoAuto"));  // (corr2 genres) absent = off (RACK as before)
		s.loaded();
	}
};

// ---------------------------------------------------------------------------
// The panel, in CERNES.
// ---------------------------------------------------------------------------
namespace {
namespace SG = cernes::sentierGeom;
const cernes::Identity& sentierId() { return cernes::identity(cernes::kIdSentier); }

const facade::Help kSentierHelp = {
    "the song mode: a song of sections, each a rack scene for some bars, entered by a transition",
    "No cable needed: SENTIER asks Push Core for the rack scenes (it has no sound of its own).",
    {
        "On the Push, SENTIER's button: the 64 pads are the sections of the song shown, left to right, top to bottom; the "
        "colour says the page of its scene (A amber, B lime, C sky, D orchid). The section that plays pulses, the one asked "
        "blinks, the one edited is bright; the pad after the last adds a section.",
        "Tap a section: the song goes there on the next bar line (Shift + tap: now; clock stopped: the song starts there "
        "with Play). Hold a section and turn the encoders: SCENE, BARS, REPEAT, TRANSIT (none, BUILD, CUT, BREAKDOWN, "
        "FADE), OVER (1-16 bars before the section's first bar), CURVE (the rack ENERGY with it), then the song's END "
        "(STOP: the last scene plays on; LOOP; NEXT: the next song of the set; EVOLVE: round again, mutated each time; FRESH: a new "
        "song of the style each time) and TEMPO (RACK = Core's). SONG, encoder 8 = ODDS: the chance the section plays when the song gets there.",
        "The row under the display: PLAY (again = HOLD: the song waits, the rack plays on), < SEC and SEC > (the section "
        "before / after on the next bar; Shift = now), LOOP (the section that plays goes round), REC (each scene you "
        "launch by hand is added at the end, with the bars it played), INSERT (a copy of the section edited), CLEAR, "
        "RESTART.",
        "The scene buttons are the eight songs of the page (Octave - / + = pages A-D). A song tapped while another plays "
        "comes after the section that plays (Shift: on the next bar line). Delete + a song = cleared; Duplicate + a song + "
        "another = copied.",
        "New = MUTATE the song (lengths, repeats, transitions move a little; the scenes stay); Shift + New = GEN a song in "
        "the style of Device > SECT/GEN 2/2 (encoder 1; MUTATE on 8) (TEKNO, HARDTEK, HARDCORE, PSY, FULL-ON, DARK, GOA, CHILL, AMBIENT, DUB, TRIBE, HRDTECHN, FOREST, HI-TECH, DOWNTMPO, PSYCHILL, TECHNO) from the "
        "scenes of the rack that hold something (a scene named DROP, BREAK, INTRO... plays that part; else what each scene "
        "holds decides: the kick (FORET), the bass (RACINE, SPORE) and how many machines play it; a BREAK never takes a "
        "scene with the kick when there is one without, a DROP never one without it), at the rack's tempo (TEMPO = RACK; "
        "turned up, the style's tempo; Delete + TEMPO = RACK again); SCENES (encoder 2: ALL, A, B, C, D, A-B, C-D) = the "
        "scenes it draws from (two songs of a set no longer mix; DROP2 = song 2's drop); LENGTH (encoder 3: PLAN, 10, 20, "
        "30 MIN) = the grooves, drops and peaks repeated until it lasts that long. A set recalled while a song plays: its "
        "song from section 1. Delete + New = back "
        "to the song GEN made. Undo / Shift + Undo, 16 levels. Record = REC. Select + a section, or a section held "
        "0.4 s: edited, the song does not jump there.",
        "Push Core launches each scene as its Session page does (on the bar line; a transition lands on the section's "
        "first bar). A scene you launch by hand while the song plays puts it on HOLD: PLAY takes it back from its section. "
        "While a song plays, the chains of the rack's scenes wait.",
        "On the panel: click a section = edit it, double-click = go there, the wheel = its bars, right-click = everything "
        "(scene, bars, repeat, transition, insert, remove). Click a song = show it, double-click = it plays after "
        "this section, right-click = END, TEMPO, GEN, MUTATE.",
        "Jacks: NEXT (a gate = the next section), RESET (the top), HOLD (high = waits); out SECTION, BAR, END (pulses), "
        "POS (0-10 V along the song), SCENE (A1 = 0 V ... D8 = 10 V).",
    },
    false,
};

/// SENTIER's motif: a path winding across the band, its stones.
void sentierMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	using namespace cernes;
	NVGcolor c = rgb(id.resin);
	Rand r(0x5E471Eu);
	nvgBeginPath(vg);
	nvgMoveTo(vg, x0, h * 0.7f);
	for (float x = x0; x <= x1; x += 6.f)
		nvgLineTo(vg, x, h * 0.55f + 7.f * std::sin((x - x0) * 0.035f));
	nvgStrokeColor(vg, alpha(c, 0.10f));
	nvgStrokeWidth(vg, 5.f);
	nvgStroke(vg);
	for (float x = x0 + 6.f; x < x1; x += r.in(10.f, 18.f)) {
		float y = h * 0.55f + 7.f * std::sin((x - x0) * 0.035f) + r.in(-2.f, 2.f);
		disc(vg, x, y, r.in(1.f, 2.2f), alpha(c, 0.16f));
	}
}

NVGcolor pageInk(int scene) {
	switch (scene < 0 ? -1 : scene / 8) {
		case 0: return nvgRGB(0xE8, 0xA0, 0x40);
		case 1: return nvgRGB(0xA8, 0xD8, 0x50);
		case 2: return nvgRGB(0x60, 0xB8, 0xF0);
		case 3: return nvgRGB(0xD0, 0x80, 0xE8);
		default: return cernes::faint();
	}
}

/// The screen: the sections of the song shown (left), the 32 songs (right).
struct SentierScreen : widget::OpaqueWidget
#ifdef PUSHRACK_APP
	, appcore::Menus
#endif
{
	Sentier* module = nullptr;
#ifdef PUSHRACK_APP
	bool menuOf(const char* what, int n) override {
		const bool song = !std::strcmp(what, "song");
		if (!module || n < 0 || n > 31 || !(song || !std::strcmp(what, "section")))
			return false;
		return song ? songMenu(n) : sectionMenu(n), true;
	}
#endif
	int first = 0;  // the first section row shown
	facade::FbCache cache{1.f / 30.f};
	double lastClick = -1.0;
	int lastRow = -1;

	void step() override {
		core::PaintSig g;
		if (module) {
			const Sentier::Shown& s = module->shown();
			g.addBytes(&s, sizeof(Sentier::Shown));
		}
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
		OpaqueWidget::drawLayer(args, layer);
	}
	int rowAt(Vec p) const {
		if (p.x < SG::kListX || p.x > SG::kListX + SG::kListW || p.y < SG::kListY)
			return -1;
		int r = static_cast<int>((p.y - SG::kListY) / SG::kRowH);
		return r < SG::kRows ? first + r : -1;
	}
	int songAt(Vec p) const {
		float x = p.x - SG::kSongsX, y = p.y - SG::kSongsY;
		if (x < 0.f || y < 0.f)
			return -1;
		int col = static_cast<int>(x / SG::kSongW), row = static_cast<int>(y / SG::kSongH);
		if (col > 3 || row > 7)
			return -1;
		return col * 8 + row;
	}
	void sectionMenu(int i) {
		Sentier* m = module;
		const Sentier::Shown& s = m->shown();
		int song = s.song;
		if (!s.cur.valid(i)) {
			ui::Menu* menu = createMenu();
			menu->addChild(createMenuItem("Add a section", "", [m, song, i]() { m->ask(pushsentier::Surface::E_INSERT, song, i - 1, 0); }));
			return;
		}
		sentier::Section x = s.cur.s[i];
		ui::Menu* menu = createMenu();
		char title[32];
		sentier::sectionText(x, title, sizeof(title));
		menu->addChild(createMenuLabel(string::f("Section %d: %s", i + 1, title)));
		menu->addChild(createMenuItem("Go there (next bar)", "", [m, song, i]() { m->ask(pushsentier::Surface::E_JUMP, song, i, 0); }));
		menu->addChild(createMenuItem("Go there now", "", [m, song, i]() { m->ask(pushsentier::Surface::E_JUMP, song, i, 1); }));
		menu->addChild(createSubmenuItem("Scene", "", [m, song, i, x](ui::Menu* sub) {
			for (int sc = -1; sc < 32; sc++) {
				char tag[4];
				sentier::sceneTag(sc, tag, sizeof(tag));
				sub->addChild(createCheckMenuItem(sc < 0 ? "-- (the scene stays)" : tag, "", [x, sc]() { return x.scene == sc; },
				                                  [m, song, i, sc]() { m->ask(pushsentier::Surface::E_SCENE, song, i, sc); }));
			}
		}));
		menu->addChild(createSubmenuItem("Bars", string::f("%d", x.bars), [m, song, i, x](ui::Menu* sub) {
			for (int b : pushsentier::kBarSteps)
				sub->addChild(createCheckMenuItem(string::f("%d", b), "", [x, b]() { return x.bars == b; },
				                                  [m, song, i, b]() { m->ask(pushsentier::Surface::E_BARS, song, i, b); }));
		}));
		menu->addChild(createSubmenuItem("Repeat", string::f("x%d", x.reps), [m, song, i, x](ui::Menu* sub) {
			for (int r = 1; r <= sentier::kRepsMax; r++)
				sub->addChild(createCheckMenuItem(string::f("x%d", r), "", [x, r]() { return x.reps == r; },
				                                  [m, song, i, r]() { m->ask(pushsentier::Surface::E_REPS, song, i, r); }));
		}));
		menu->addChild(createSubmenuItem("Transition in", sentier::kKindNames[x.kind], [m, song, i, x](ui::Menu* sub) {
			for (int k = 0; k < sentier::kKinds; k++)
				sub->addChild(createCheckMenuItem(sentier::kKindNames[k], "", [x, k]() { return x.kind == k; },
				                                  [m, song, i, k]() { m->ask(pushsentier::Surface::E_KIND, song, i, k); }));
			sub->addChild(new MenuSeparator);
			for (int t = 0; t < sentier::kTransLens; t++)
				sub->addChild(createCheckMenuItem(string::f("over %s", sentier::kTransLenNames[t]), "", [x, t]() { return x.tlen == t; },
				                                  [m, song, i, t]() { m->ask(pushsentier::Surface::E_TLEN, song, i, t); }));
			sub->addChild(new MenuSeparator);
			sub->addChild(createCheckMenuItem("with the rack ENERGY curve", "", [x]() { return x.curve != 0; },
			                                  [m, song, i, x]() { m->ask(pushsentier::Surface::E_CURVE, song, i, x.curve ? 0 : 1); }));
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Insert a copy after", "", [m, song, i]() { m->ask(pushsentier::Surface::E_INSERT, song, i, 0); }));
		menu->addChild(createMenuItem("Remove", "", [m, song, i]() { m->ask(pushsentier::Surface::E_REMOVE, song, i, 0); }));
	}
	void songMenu(int song) {
		Sentier* m = module;
		const Sentier::Shown& s = m->shown();
		ui::Menu* menu = createMenu();
		char lab[16];
		std::snprintf(lab, sizeof(lab), "%s", s.names[song][0] ? s.names[song] : "");
		menu->addChild(createMenuLabel(string::f("Song %c%d %s", 'A' + song / 8, song % 8 + 1, lab)));
		menu->addChild(createMenuItem("Show it", "", [m, song]() { m->ask(pushsentier::Surface::E_SELECT, song, -1, 0); }));
		if (s.state == sentier::Player::PLAY && s.full[song] && s.playSong != song)
			menu->addChild(createMenuItem("Play it after this section", "", [m, song]() { m->ask(pushsentier::Surface::E_SONG, song, 0, 0); }));
		int end = s.end[song] < sentier::kEnds ? s.end[song] : 0;
		menu->addChild(createSubmenuItem("At its end", sentier::kEndNames[end], [m, song, end](ui::Menu* sub) {
			for (int k = 0; k < sentier::kEnds; k++)
				sub->addChild(createCheckMenuItem(sentier::kEndNames[k], "", [end, k]() { return end == k; },
				                                  [m, song, k]() { m->ask(pushsentier::Surface::E_END, song, 0, k); }));
		}));
		int bpm = s.bpm[song];
		menu->addChild(createSubmenuItem("Tempo", bpm ? string::f("%d", bpm) : "RACK", [m, song, bpm](ui::Menu* sub) {
			sub->addChild(createCheckMenuItem("the rack's (Core's)", "", [bpm]() { return bpm == 0; },
			                                  [m, song]() { m->ask(pushsentier::Surface::E_TEMPO, song, 0, 0); }));
			for (int b : {70, 80, 90, 100, 110, 120, 128, 135, 140, 145, 150, 155, 160, 170, 180, 190, 200})
				sub->addChild(createCheckMenuItem(string::f("%d", b), "", [bpm, b]() { return bpm == b; },
				                                  [m, song, b]() { m->ask(pushsentier::Surface::E_TEMPO, song, 0, b); }));
		}));
		menu->addChild(createSubmenuItem("GEN in a style", "", [m, song](ui::Menu* sub) {
			for (int st = 0; st < sentier::kStyles; st++)
				sub->addChild(createMenuItem(sentier::kStyleNames[st], "", [m, song, st]() { m->ask(pushsentier::Surface::E_GEN, song, 0, st); }));
		}));
		menu->addChild(createMenuItem("MUTATE", "New", [m, song]() { m->ask(pushsentier::Surface::E_MUTATE, song, 0, 0); }));
		menu->addChild(createMenuItem("Back to the anchor", "Delete + New", [m, song]() { m->ask(pushsentier::Surface::E_ANCHOR, song, 0, 0); }));
		menu->addChild(createMenuItem("Clear", "", [m, song]() { m->ask(pushsentier::Surface::E_CLEARSONG, song, 0, 0); }));
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!module || e.action != GLFW_PRESS)
			return;
		const Sentier::Shown& s = module->shown();
		int row = rowAt(e.pos), song = songAt(e.pos);
		if (row < 0 && song < 0)
			return;
		e.consume(this);
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			if (row >= 0)
				sectionMenu(row);
			else
				songMenu(song);
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		double t = system::getTime();
		if (song >= 0) {
			// One click shows it; two: it plays after this section. The song that
			// plays: the change that waits is let go, as its button on the Push.
			const bool twice = lastRow == -2 - song && t - lastClick < 0.35;
			module->ask(twice || s.playSong == song ? pushsentier::Surface::E_SONG : pushsentier::Surface::E_SELECT, song, twice || s.playSong == song ? 0 : -1, 0);
			lastClick = t;
			lastRow = -2 - song;
			return;
		}
		if (row == lastRow && t - lastClick < 0.35)
			module->ask(pushsentier::Surface::E_JUMP, s.song, row, 0);
		else if (row == s.cur.count)
			module->ask(pushsentier::Surface::E_INSERT, s.song, row - 1, 0);
		else
			module->ask(pushsentier::Surface::E_SELECT, s.song, row, 0);
		lastClick = t;
		lastRow = row;
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (!module)
			return;
		int row = rowAt(e.pos);
		const Sentier::Shown& s = module->shown();
		if (row >= 0 && s.cur.valid(row)) {
			const int d = core::wheelNotch(e.scrollDelta.y);
			if (!d)
				return e.consume(this);
			module->ask(pushsentier::Surface::E_BARS, s.song, row, pushsentier::stepBars(s.cur.s[row].bars, d, false));
			e.consume(this);
			return;
		}
		OpaqueWidget::onHoverScroll(e);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		NVGcontext* vg = args.vg;
		const NVGcolor res = rgb(sentierId().resin);
		Sentier::Shown demo;
		if (!module) {
			demo.cur.insert(0, sentier::Section{0, 16, 1, 0, 2, 0});
			demo.cur.insert(1, sentier::Section{1, 16, 2, 0, 2, 0});
			demo.cur.insert(2, sentier::Section{4, 16, 1, sentier::K_BREAKDOWN, 2, 1});
			demo.cur.insert(3, sentier::Section{2, 8, 1, 0, 2, 0});
			demo.cur.insert(4, sentier::Section{3, 16, 2, sentier::K_BUILD, 3, 1});
			demo.cur.insert(5, sentier::Section{7, 16, 1, sentier::K_FADE, 3, 0});
			std::snprintf(demo.cur.name, sizeof(demo.cur.name), "TEKNO");
			demo.state = sentier::Player::PLAY;
			demo.playSong = 0;
			demo.playSection = 1;
			demo.inPass = 9;
			demo.full[0] = demo.full[1] = demo.full[8] = true;
		}
		const Sentier::Shown& s = module ? module->shown() : demo;
		// The line.
		char line[96];
		char lab[16];
		s.cur.label(s.song, lab, sizeof(lab));
		const char* st = s.state == sentier::Player::PLAY ? "PLAY" : s.state == sentier::Player::HOLD ? "HOLD" : s.state == sentier::Player::ARMED ? "ARMED" : "";
		std::snprintf(line, sizeof(line), "%s \xC2\xB7 %d sec \xC2\xB7 %d bars \xC2\xB7 %s%s", lab, s.cur.count, s.cur.totalBars(),
		              sentier::kEndNames[s.cur.end < sentier::kEnds ? s.cur.end : 0], s.cur.bpm ? string::f(" \xC2\xB7 %d", s.cur.bpm).c_str() : "");
		textCut(vg, 10.f, 13.f, line, kFontLabel, ink(), SG::kSongsX - 75.f);
		char right[24];
		std::snprintf(right, sizeof(right), "%s%s%s", st, s.loop ? " LOOP" : "", s.rec ? " REC" : "");
		text(vg, SG::kSongsX - 8.f, 13.f, right, kFontSection, s.rec ? rgb(kRec) : res, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, kSectionSpacing);
		hline(vg, 8.f, box.size.x - 8.f, 22.f, ink(0.06f));
		// The sections: the window follows the one edited and the one that plays.
		bool here = s.playSong == s.song && s.state != sentier::Player::OFF;
		int focus = here && s.playSection >= 0 ? s.playSection : s.sel;
		if (focus < first)
			first = focus;
		if (focus >= first + SG::kRows)
			first = focus - SG::kRows + 1;
		if (first > s.cur.count + 1 - SG::kRows)
			first = std::max(0, s.cur.count + 1 - SG::kRows);
		for (int r = 0; r < SG::kRows; r++) {
			int i = first + r;
			float y = SG::kListY + r * SG::kRowH;
			if (i > s.cur.count || i >= sentier::kSections)
				break;
			if (i == s.cur.count) {
				text(vg, SG::kListX + 4.f, y + SG::kRowH / 2.f, "+ a section (click)", kFontSection, faint(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
				break;
			}
			const sentier::Section& x = s.cur.s[i];
			bool playing = here && s.playSection == i && s.state == sentier::Player::PLAY;
			bool asked = s.pendSong == s.song && s.pendSection == i;
			if (i == s.sel)
				rrect(vg, SG::kListX, y + 1.f, SG::kListW, SG::kRowH - 2.f, 3.f, ink(0.07f));
			if (playing) {
				rrect(vg, SG::kListX, y + 1.f, SG::kListW, SG::kRowH - 2.f, 3.f, alpha(res, 0.16f));
				float total = static_cast<float>(x.total());
				float done = total > 0.f ? (static_cast<float>(s.pass * x.bars + s.inPass) + 0.5f) / total : 0.f;
				rrect(vg, SG::kListX, y + SG::kRowH - 3.f, SG::kListW * std::min(1.f, done), 2.f, 1.f, res);
			}
			else if (asked)
				rstroke(vg, SG::kListX, y + 1.f, SG::kListW, SG::kRowH - 2.f, 3.f, alpha(res, 0.7f), 1.f);
			char num[4], tag[4], len[16], tr[20];
			std::snprintf(num, sizeof(num), "%d", i + 1);
			sentier::sceneTag(x.scene, tag, sizeof(tag));
			std::snprintf(len, sizeof(len), "%d x%d", x.bars, x.reps);
			if (x.kind == sentier::K_NONE)
				tr[0] = 0;
			else
				std::snprintf(tr, sizeof(tr), "%s %d%s", sentier::kKindNames[x.kind], x.transBars(), x.curve ? "~" : "");
			float cy = y + SG::kRowH / 2.f;
			text(vg, SG::kListX + 16.f, cy, num, kFontSection, dim(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			rrect(vg, SG::kListX + 22.f, cy - 6.f, 26.f, 12.f, 3.f, alpha(pageInk(x.scene), playing ? 0.9f : 0.55f));
			text(vg, SG::kListX + 35.f, cy + 0.5f, tag, kFontSection, rgb(0x15100B), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, SG::kListX + 56.f, cy, len, kFontLabel, ink(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			if (tr[0])
				text(vg, SG::kListX + 120.f, cy, tr, kFontSection, x.kind == sentier::K_CUT ? rgb(kRec) : res, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		if (s.cur.count == 0 && !module)
			text(vg, SG::kListX + 4.f, SG::kListY + 30.f, "empty", kFontScreen, faint());
		// The songs: A-D across, 1-8 down.
		for (int col = 0; col < 4; col++) {
			char h[2] = {static_cast<char>('A' + col), 0};
			text(vg, SG::kSongsX + col * SG::kSongW + SG::kSongW / 2.f, SG::kSongsY - 8.f, h, kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			for (int row = 0; row < 8; row++) {
				int i = col * 8 + row;
				float x = SG::kSongsX + col * SG::kSongW, y = SG::kSongsY + row * SG::kSongH;
				bool playing = s.playSong == i && s.state != sentier::Player::OFF;
				if (playing)
					rrect(vg, x + 1.f, y + 1.f, SG::kSongW - 2.f, SG::kSongH - 2.f, 3.f, res);
				else if (s.full[i])
					rrect(vg, x + 1.f, y + 1.f, SG::kSongW - 2.f, SG::kSongH - 2.f, 3.f, ink(0.12f));
				if (i == s.song)
					rstroke(vg, x + 1.f, y + 1.f, SG::kSongW - 2.f, SG::kSongH - 2.f, 3.f, ink(0.8f), 1.f);
				char n[3];
				std::snprintf(n, sizeof(n), "%d", row + 1);
				text(vg, x + SG::kSongW / 2.f, y + SG::kSongH / 2.f + 0.5f, n, kFontSection,
				     playing ? rgb(0x15100B) : (s.full[i] ? ink() : faint()), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			}
		}
	}
};

/// A key of the panel: what a button of the row does.
struct SentierKey : widget::OpaqueWidget {
	Sentier* module = nullptr;
	int which = 0;  // 0 PLAY 1 <SEC 2 SEC> 3 LOOP 4 REC 5 GEN 6 MUTATE
	static constexpr const char* kWords[SG::kKeys] = {"PLAY", "< SEC", "SEC >", "LOOP", "REC", "GEN", "MUTATE"};
	facade::FbCache cache{0.f, 2.f};
	bool lit() const {
		if (!module)
			return which == 0;
		const Sentier::Shown& s = module->shown();
		switch (which) {
			case 0: return s.state != sentier::Player::OFF;
			case 3: return s.loop;
			case 4: return s.rec;
			default: return false;
		}
	}
	void step() override {
		core::PaintSig g;
		g.addBool(lit());
		if (module)
			g.addInt(module->shown().state);
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		NVGcontext* vg = args.vg;
		NVGcolor c = which == 4 ? cernes::rgb(cernes::kRec) : cernes::rgb(sentierId().resin);
		const char* w = kWords[which];
		if (which == 0 && module && module->shown().state == sentier::Player::HOLD)
			w = "HOLD";
		cernes::key(vg, 0.f, 0.f, box.size.x, box.size.y, lit(), c, w, cernes::kFontSection);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || e.action != GLFW_PRESS || !module)
			return;
		e.consume(this);
		bool shift = (e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
		const Sentier::Shown& s = module->shown();
		switch (which) {
			case 0: module->ask(pushsentier::Surface::E_LOWER, s.song, shift ? 1 : 0, pushsentier::L_PLAY); break;
			case 1: module->ask(pushsentier::Surface::E_LOWER, s.song, shift ? 1 : 0, pushsentier::L_PREV); break;
			case 2: module->ask(pushsentier::Surface::E_LOWER, s.song, shift ? 1 : 0, pushsentier::L_NEXT); break;
			case 3: module->ask(pushsentier::Surface::E_LOWER, s.song, 0, pushsentier::L_LOOP); break;
			case 4: module->ask(pushsentier::Surface::E_LOWER, s.song, 0, pushsentier::L_REC); break;
			case 5: module->ask(pushsentier::Surface::E_GEN, s.song, 0, s.style); break;
			case 6: module->ask(pushsentier::Surface::E_MUTATE, s.song, 0, 0); break;
		}
	}
};
constexpr const char* SentierKey::kWords[SG::kKeys];

}  // namespace

#ifdef PUSHRACK_APP
struct SentierWidget : ModuleWidget, appcore::Does {
	bool copied_ = false;  // a song, from its page
	std::string rows_;     // who plays in which scene, as its page has it; looked at twice a second
	double rowsAt_ = -1.;
	/// The machines of the rack that have patterns: a name, and a bit a scene they play something in (what SESSION launches).
	const std::string& pageRows() {
		const double now = system::getTime();
		if (rowsAt_ >= 0. && now - rowsAt_ < 0.5)
			return rows_;
		rowsAt_ = now;
		static session::View columns;  // (UI thread; large)
		columns.map = &session::sharedMap();
		session::fillColumns(columns, nullptr);
		rows_.clear();
		for (int i = 0; i < columns.count; i++) {
			const session::Column& c = columns.columns[i];
			if (c.loops || !c.link || c.patterns() < 1)
				continue;
			uint32_t bits = 0;
			for (int k = 0; k < 32; k++) {
				const session::View::Target t = columns.target(i, k);
				if (t.kind == session::View::Target::Play && c.link->holds(t.pattern))
					bits |= 1u << k;
			}
			rows_ += string::f("%s[%s,%u]", rows_.empty() ? "" : ",", appcore::quoted(std::strncmp(c.name, "CT>", 3) ? c.name : "CHANT").c_str(), bits);  // (CHANT says what it plays: CT>SPOR)
		}
		return rows_;
	}
	/// What its page shows (res/pages/sentier.js, etat_): the song seen, where the one that plays is, GEN, the scenes of the rack.
	std::string pageState(const Sentier::Shown& s) {
		const bool playing = s.state != sentier::Player::OFF;
		std::string o = string::f("{\"song\":%d,\"sel\":%d,\"state\":%d,\"playing\":[%d,%d,%d],\"next\":[%d,%d],\"loop\":%d,\"rec\":%d,\"bpm\":%d,\"bar\":%.4g,\"gen\":[%d,%d,%d,%d,%d,%d],\"end\":%d,\"tempo\":%d,\"name\":%s",
			s.song, s.sel, s.state, playing ? s.playSong : -1, playing ? s.playSection : -1, s.inSection, s.pendSong, s.pendSection, s.loop, s.rec, static_cast<int>(s.bpmNow + 0.5f), sentier::barQuarters(),
			s.style, s.genLength, s.genTempo, s.genRange, s.derive, s.mutate, s.cur.end, s.cur.bpm, appcore::quoted(s.cur.name).c_str());
		o += ",\"sections\":[";
		for (int k = 0; k < s.cur.count && k < sentier::kSections; k++) {
			const sentier::Section& x = s.cur.s[k];
			o += string::f("%s[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]", k ? "," : "", x.scene, x.bars, x.reps, x.kind, x.tlen, x.curve, x.out, x.outWhen, x.fill, x.jumpTo, x.jumpTimes, x.chance);
		}
		o += string::f("],\"used\":%u,\"heat\":[", s.usedScenes);
		for (int k = 0; k < 32; k++)
			o += string::f(k ? ",%d" : "%d", s.heat[k]);
		o += "],\"scenes\":[";
		for (int k = 0; k < 32; k++)
			o += (k ? "," : "") + appcore::quoted(s.sceneNames[k]);
		return o + "],\"rows\":[" + pageRows() + "]}";
	}
	/// The 32 songs, for the view SET: name, tempo, end, then the scene and the bars of each section.
	std::string pageSongs(const Sentier::Shown& s) const {
		std::string o = "[";
		for (int i = 0; i < sentier::kSongs; i++) {
			o += string::f("%s[%s,%d,%d,[", i ? "," : "", appcore::quoted(s.names[i]).c_str(), s.bpm[i], s.end[i]);
			for (int k = 0; k < s.count[i] && k < sentier::kSections; k++)
				o += string::f(k ? ",%d,%d" : "%d,%d", s.scenes[i][k], s.lengths[i][k]);
			o += "]]";
		}
		return o + "]";
	}
	/// The buttons of its page: `word` = the song it shows (from 1), `n` = the section chosen there. False: not one of them.
	bool pageDo(Sentier* m, const char* verb, const char* word, int n, bool& done, std::string& said) {
		using S = pushsentier::Surface;
		const Sentier::Shown& s = m->shown();
		const int asked = std::atoi(word) - 1, song = asked >= 0 && asked < sentier::kSongs ? asked : s.song;
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		const bool known = song == s.song;  // its sections are seen: only then can the page say why not
		if (is("double") || is("split") || is("add")) {
			const bool there = !known || s.cur.valid(n);
			const sentier::Section x = known && there ? s.cur.s[n] : sentier::Section();
			done = false;
			if (!there && !is("add"))
				return said = "No section there", true;
			if (is("double") && x.bars * 2 > sentier::kBarsMax && x.reps * 2 > sentier::kRepsMax)
				return said = "It is as long as it goes", true;
			if (is("split") && known && x.total() < 2)
				return said = "One bar: no less", true;
			if (is("split") && x.chance < 100)
				return said = "Its Chance first at 100 %: each half would be drawn on its own", true;
			if (!is("double") && known && s.cur.count >= sentier::kSections)
				return said = "64 sections, the most", true;
			m->ask(is("double") ? S::E_DOUBLE : is("split") ? S::E_SPLIT : S::E_ADD, song, n, 0);
			said = is("double") ? "Doubled" : is("split") ? "Split" : "Added";
			return done = true;
		}
		if (is("copy")) {
			done = s.full[song];
			if (done)
				m->ask(S::E_COPYSONG, song, 0, 0), copied_ = true;
			return said = done ? "Copied" : "This song is empty", true;
		}
		if (is("paste")) {
			done = copied_;
			if (done)
				m->ask(S::E_PASTESONG, song, 0, 0);
			return said = done ? "Pasted" : "Nothing copied yet", true;
		}
		// The hands on what it draws.
		done = true;
		if (is("state"))
			return said = pageState(s), true;
		if (is("curves"))
			return said = pageSongs(s), true;
		if (is("set")) {  // "the section, its number" (Section's order), n = the value
			int section = -1, field = -1;
			if (std::sscanf(word, "%d %d", &section, &field) == 2 && field >= 0 && field < 12)
				m->ask(S::E_SET, s.song, section, n, "", field);
			return true;
		}
		if (is("tune"))  // Surface::Tune, n = the value
			return m->ask(S::E_TUNE, s.song, 0, n, "", math::clamp(std::atoi(word), 0, static_cast<int>(S::kTunes) - 1)), true;
		if (is("move"))  // section `word` to place `n`
			return m->ask(S::E_MOVE, s.song, std::atoi(word), n), true;
		if (is("put"))  // scene `word`, at place `n`
			return m->ask(S::E_PUT, s.song, n, std::atoi(word)), true;
		if (is("choose"))
			return m->ask(S::E_SELECT, s.song, n, 0), true;
		if (is("go"))  // at the next bar; "now"
			return m->ask(S::E_JUMP, s.song, n, std::strcmp(word, "now") ? 0 : 1), true;
		if (is("after"))
			return m->ask(S::E_INSERT, s.song, n, 0), true;
		if (is("remove"))
			return m->ask(S::E_REMOVE, s.song, n, 0), true;
		if (is("show"))  // song `n` on the page
			return m->ask(S::E_SELECT, math::clamp(n, 0, sentier::kSongs - 1), 0, 0), true;
		if (is("song"))  // and it comes next
			return m->ask(S::E_SONG, math::clamp(n, 0, sentier::kSongs - 1), 0, 0), true;
		if (is("row"))  // a button under the pads of the Push (pushsentier::Lower)
			return m->ask(S::E_LOWER, s.song, 0, math::clamp(n, 0, static_cast<int>(pushsentier::kLowers) - 1)), true;
		if (is("stop"))
			return m->ask(S::E_STOP, s.song, 0, 0), true;
		done = false;
		if (is("name")) {
			appcore::typeWord(string::f("The name of song %c%d", 'A' + song / 8, song % 8 + 1), s.names[song], sentier::kNameLen, true, [m, song](const std::string& t) {
				m->ask(S::E_NAME, song, 0, 0, t.c_str());
				return std::string();
			});
			return done = true;
		}
		return false;
	}
	/// (app) The examples of the help: a song in a style of the rack, into an empty place.
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		using S = pushsentier::Surface;
		Sentier* m = dynamic_cast<Sentier*>(module);
		if (!m)
			return false;
		bool done = false;
		if (pageDo(m, verb, word, n, done, said))
			return done;
		const Sentier::Shown& s = m->shown();
		if (!std::strcmp(verb, "undo"))
			return m->ask(S::E_UNDO, -1, 0, 0), true;
		if (!std::strcmp(verb, "play")) {
			if (s.state == sentier::Player::OFF || s.state == sentier::Player::HOLD)
				m->ask(S::E_LOWER, s.song, 0, pushsentier::L_PLAY);
			return true;
		}
		if (std::strcmp(verb, "gen"))
			return false;
		int to = s.song;
		if (s.full[to])
			for (to = 0; to < sentier::kSongs && s.full[to]; to++) {
			}
		if (to >= sentier::kSongs)
			return said = "The 32 songs are all written: empty one first.", false;
		const int st = m->rackStyleFor(core::rackgen::genreOfName(word));
		m->ask(S::E_GEN, to, math::clamp(n, 1, 127), st >= 0 ? st : s.style);
		said = to == s.song ? string::f("In song %d.", to + 1) : string::f("In song %d, which was empty. Song %d is as it was.", to + 1, s.song + 1);
		return true;
	}
#else
struct SentierWidget : ModuleWidget {
#endif
	bool roomMade = false;
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(sentierId());
		return c;
	}
	SentierWidget(Sentier* module) {
		setModule(module);
		box.size = Vec(SG::kW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) {
			using namespace cernes;
			const Identity& id = sentierId();
			plate(vg, SG::kW, kPanelH, id);
			header(vg, SG::kW, id, "the song mode", -1.f, sentierMotif);
			well(vg, SG::kScreenX, SG::kScreenY, SG::kScreenW, SG::kScreenH);
			static const char* const kJackNames[SG::kJacks] = {"NEXT", "RESET", "HOLD", "SECTION", "BAR", "END", "POS", "SCENE"};
			zone(vg, SG::jackX(3) - SG::kJackPitch / 2.f + 2.f, SG::kJackLabelY - 10.f, SG::kJackPitch * 5.f - 4.f, kBottom - SG::kJackLabelY + 6.f, 6.f, 0.04f);
			for (int i = 0; i < SG::kJacks; i++)
				text(vg, SG::jackX(i), SG::kJackLabelY, kJackNames[i], kFontSection, i < 3 ? dim() : ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.6f);
		});
		Sentier* m = module;
		look::addTag(this, m, Vec(SG::kTagX, SG::kTagY), SG::kTagW);
		auto* screen = new SentierScreen;
		screen->module = m;
		screen->box.pos = Vec(SG::kScreenX, SG::kScreenY);
		screen->box.size = Vec(SG::kScreenW, SG::kScreenH);
		addChild(screen);
		for (int i = 0; i < SG::kKeys; i++) {
			auto* k = new SentierKey;
			k->module = m;
			k->which = i;
			k->box.pos = Vec(SG::keyX(i), SG::kKeysY);
			k->box.size = Vec(SG::kKeyW, SG::kKeyH);
			addChild(k);
		}
		const NVGcolor res = cernes::rgb(sentierId().resin);
		look::addJack(this, Vec(SG::jackX(0), SG::kJackY), Sentier::NEXT_INPUT, false);
		look::addJack(this, Vec(SG::jackX(1), SG::kJackY), Sentier::RESET_INPUT, false);
		look::addJack(this, Vec(SG::jackX(2), SG::kJackY), Sentier::HOLD_INPUT, false);
		look::addJack(this, Vec(SG::jackX(3), SG::kJackY), Sentier::SECTION_OUTPUT, true, res);
		look::addJack(this, Vec(SG::jackX(4), SG::kJackY), Sentier::BAR_OUTPUT, true, res);
		look::addJack(this, Vec(SG::jackX(5), SG::kJackY), Sentier::END_OUTPUT, true, res);
		look::addJack(this, Vec(SG::jackX(6), SG::kJackY), Sentier::POS_OUTPUT, true, res);
		look::addJack(this, Vec(SG::jackX(7), SG::kJackY), Sentier::SCENE_OUTPUT, true, res);
	}
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		ModuleWidget::step();
	}
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
	}
	void appendContextMenu(Menu* menu) override {
		Sentier* m = dynamic_cast<Sentier*>(module);
		facade::appendMenu(menu, m, kSentierHelp);
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("GEN style", sentier::kStyleNames[m->shown().style], [m](Menu* sub) {
			for (int st = 0; st < sentier::kStyles; st++)
				sub->addChild(createCheckMenuItem(sentier::kStyleNames[st], "", [m, st]() { return m->shown().style == st; },
				                                  [m, st]() { m->ask(pushsentier::Surface::E_STYLE, m->shown().song, 0, st); }));
		}));
	}
};

Model* modelSentier = createModel<Sentier, SentierWidget>("Sentier");
