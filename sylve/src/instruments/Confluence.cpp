// CONFLUENCE — four decks and their mixer, on the clock of the session.
//
// The Rack side only: the settings as params (machines/confluence/Params.hpp, the same numbers), the
// jacks, the clock, the effects of the decks, the patch JSON. The sound is in machines/confluence/
// (no Rack there, measured by tests/moteurs/confluence.cpp), the music files in its Library, the page
// in app/ui/Decks.cpp. What it shares with Push Core with no cable: core/DeckBus.hpp (the headphones,
// the strip SESSION).
#include "../plugin.hpp"
#include "../core/DeckBus.hpp"
#include "../core/Instrument.hpp"
#include "../machines/confluence/PushConfluence.hpp"

struct Confluence : Instrument, confluence::Seat {
	enum ParamId { ENUMS(PANEL_PARAM, confluence::kParams), NUM_PARAMS };
	enum InputId { NUM_INPUTS };
	enum OutputId { L_OUTPUT, R_OUTPUT, CUE_L_OUTPUT, CUE_R_OUTPUT, ENUMS(DECK_OUTPUT, 2 * confluence::kDecks), NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };
	static constexpr float kVolts = 10.f;  // full scale of a file, as the audio tracks

	pushconfluence::Surface surface_{*this};
	float synced_[confluence::kParams];
	float rate_ = 0.f, cueLevel_ = -2.f, cueBlend_ = -2.f;
	int count_ = 0, tempoWait_ = 0;

	Confluence() {
		using namespace confluence;
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		static const char* const kName[kDecks] = {"A", "B", "C", "D"};
		for (int i = 0; i < kParams; i++) {
			const ParamDef& d = def(i);
			const int k = ownerOf(i);
			const std::string name = k >= 0 ? string::f("Deck %s: %s", kName[k], d.name) : d.name;
			const float home = table.v[i];
			if (d.unit == U_SWITCH) configSwitch(i, d.min, d.max, home, name, string::split(d.steps, "|"));
			else if (d.unit == U_DB) configParam(i, d.min, d.max, home, name, " dB");
			else if (d.unit == U_SEMI) configParam(i, d.min, d.max, home, name, " semitones");
			else configParam(i, d.min, d.max, home, name, " %", 0.f, 100.f);
			getParamQuantity(i)->randomizeEnabled = false;
			synced_[i] = home;
		}
		configOutput(L_OUTPUT, "The table, left (nothing here: Push Core takes it with no cable)");
		configOutput(R_OUTPUT, "The table, right");
		configOutput(CUE_L_OUTPUT, "Headphones, left: the decks chosen, before their volume");
		configOutput(CUE_R_OUTPUT, "Headphones, right");
		for (int d = 0; d < kDecks; d++)
			for (int s = 0; s < 2; s++) configOutput(DECK_OUTPUT + 2 * d + s, string::f("Deck %s alone, %s: after its volume and its effect", kName[d], s ? "right" : "left"));
	}

	// --- Instrument --------------------------------------------------------------------------------
	int64_t seatId() const override { return id; }
	const char* pushName() const override { return "Decks"; }
	push::PushColor pushColor() const override { return push::PushColor::Ocean; }
	push::ButtonColor slotColor() const override { return push::ButtonColor::Yellow; }
	int autoTarget(int encoder) const override { return surface_.browsing ? -1 : surface_.under(encoder); }
	const char* rateAbsent() const override { return "its decks follow the clock: no rate of its own"; }
	const core::TabSet* deviceTabs() const override { return &pushconfluence::kTabs; }
	int ownDevicePages() const override { return 1 + pushconfluence::kTabs.total(); }
	int ownDevicePageShown() const override { return surface_.page; }
	void ownDevicePage(int page) override { surface_.show(page); }
	const char* subPageNames(int tab) const override { return tab == core::TAB_FX ? pushconfluence::kFxPages : nullptr; }
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_.legend(l, shiftLayer);
		return !l.empty();
	}
	bool freezeHearsOthers() const override { return true; }  // it plays files: a tape of a pattern has no sense here
	void onFocusChanged(bool f) override {
		if (!f) surface_.letGo();
	}
	void onPushEvent(const push::PushEvent& e) override {
		readPanel();
		surface_.onEvent(e);
		writePanel();
	}
	void onTick(int64_t tick) override { table.tick(tick); }
	void render(core::Canvas& c) override {
		surface_.render(c);
		int on = 0;
		for (const confluence::Deck& d : table.deck) on += d.playing;
		setStatus("%d deck%s playing  %.2f BPM", on, on == 1 ? "" : "s", table.clock.bpm);
	}

	// --- the settings, both ways ---------------------------------------------------------------------
	void readPanel() {
		for (int i = 0; i < confluence::kParams; i++)
			if (const float p = params[i].getValue(); p != synced_[i]) {
				table.v[i] = synced_[i] = p;
				table.turned(i);
			}
	}
	void writePanel() {
		for (int i = 0; i < confluence::kParams; i++)
			if (table.v[i] != synced_[i]) params[i].setValue(synced_[i] = table.v[i]);
	}
	/// Every 32 samples.
	void around(const ProcessArgs& args) {
		using namespace confluence;
		constexpr auto R = std::memory_order_relaxed;
		core::Transport& tr = core::Registry::get().transport;
		if (args.sampleRate != rate_) {
			rate_ = args.sampleRate;
			table.setRate(rate_);
			for (core::Insert& f : fx) f.setSampleRate(rate_);
		}
		readPanel(), writePanel();
		table.sessionBpm = tr.bpm.load(R);
		if (!running()) table.sessionStopped();
		if (tempoWait_ > 0) tempoWait_--;
		else if (table.askBpm > 0.f) tr.askBpm(table.askBpm), tempoWait_ = 8;  // Core takes it before it is asked again
		table.askBpm = 0.f;
		if (table.askRun) tr.askRun(true), table.askRun = false;
		FxAsk q;
		while (fxAsks.pop(q)) core::insertSet(fx[q.deck & 3].s, q.slot, q.v);
		hands(32.f / args.sampleRate);
		for (core::Insert& f : fx) {
			int e;
			if (f.takeAsk(e)) f.s.fx = uint8_t(e);
			f.publish();
		}
		core::DeckBus& b = core::DeckBus::get();
		auto s = [&](int p) { return table.v[sessionParam(p)]; };
		b.trim.store(s(S_TRIM), R), b.low.store(s(S_LOW), R), b.mid.store(s(S_MID), R), b.high.store(s(S_HIGH), R);
		b.filter.store(s(S_FILTER), R), b.fader.store(s(S_FADER), R), b.phones.store(s(S_CUE) > 0.5f, R), b.split.store(table.global(G_SPLIT) > 0.5f, R);
		b.cross.store(table.cross[int(s(S_SIDE) + 0.5f)], R);
		// the headphones: Core's own two settings, moved from here or from there
		phones(table.v[globalParam(G_CUELEVEL)], cueLevel_, b.askLevel, b.level.load(R));
		phones(table.v[globalParam(G_CUEMIX)], cueBlend_, b.askBlend, b.blend.load(R));
		table.view.sessionPeak = b.peak.load(R);
	}
	/// A DJ controller. A platter: held, it is the record; free, it pushes the piece or holds it back, or looks through it stopped.
	struct Platter { double turned = 0.0; float left = 0.f; bool held = false, bent = false, looks = false; } platter_[confluence::kDecks];
	std::atomic<const void*>* mine_ = nullptr;
	~Confluence() { const void* me = this; if (mine_) mine_->compare_exchange_strong(me, nullptr); }
	void hands(float dt) {
		using namespace confluence;
		using H = core::DeckHand;
		static std::atomic<const void*> one{nullptr};  // of several tables, the first plays with the hands
		const void* none = nullptr;
		mine_ = &one;
		if (!one.compare_exchange_strong(none, this) && none != this) return;
		H h;
		while (core::DeckBus::get().hands.pop(h)) {
			const int d = h.deck & 3;
			Platter& p = platter_[d];
			auto ask = [&](Do what, double v = 0.0, int n = 0) { table.ask({what, int8_t(d), int16_t(n), v}); };
			switch (h.what) {
				case H::FLIP: ask(A_SET, table.v[std::max(0, std::min(kParams - 1, int(h.n)))] > 0.5f ? 0.0 : 1.0, h.n); break;
				case H::TOUCH: p.held = h.v > 0.0, p.looks = false, ask(A_TOUCH, h.v); break;
				case H::JOG:
					if (p.held) ask(A_DRAG, h.v * 1.8);  // 33 1/3 turns a minute
					else if (table.deck[d].playing) p.turned += h.v;
					else {
						if (!p.looks) p.looks = true, ask(A_TOUCH, 1.0);
						p.left = 0.12f, ask(A_DRAG, h.v * 1.8);
					}
					break;
				case H::PUSHED: ask(A_NUDGE, h.v); break;
				case H::LOOP_OF:
					if (Deck& k = table.deck[d]; k.loopOn && std::fabs(k.loopBeats() - kSizes[h.n % kSizeCount]) < 1e-3) ask(A_LOOP_TOGGLE);
					else ask(A_LOOP, kSizes[h.n % kSizeCount]);
					break;
				case H::FX_MIX: core::insertSet(fx[d].s, -2, float(h.v)); break;
				default: if (h.what < 100) ask(Do(h.what), h.v, h.n); break;
			}
		}
		for (int d = 0; d < kDecks; d++) {
			Platter& p = platter_[d];
			if (p.looks) {
				if ((p.left -= dt) <= 0.f) p.looks = false, table.ask({A_TOUCH, int8_t(d), 0, 0.0});
			}
			else if ((p.left -= dt) <= 0.f && (p.turned != 0.0 || p.bent)) {  // twenty times a second
				table.ask({A_NUDGE, int8_t(d), 0, std::max(-0.5, std::min(0.5, p.turned / 0.05 * 0.08))});
				p.bent = p.turned != 0.0, p.turned = 0.0, p.left = 0.05f;
			}
		}
	}
	static void phones(float& mine, float& seen, std::atomic<float>& ask, float core) {
		if (core < 0.f || ask.load(std::memory_order_relaxed) >= 0.f) return;  // Core has not taken the last one yet
		if (seen >= -1.f && mine != seen) ask.store(seen = mine, std::memory_order_relaxed);
		else if (core != mine) mine = seen = core;
		else seen = mine;
	}

	// --- a sample -------------------------------------------------------------------------------------
	void processAudio(const ProcessArgs& args) override {
		using namespace confluence;
		if (--count_ <= 0) count_ = 32, around(args);
		float l[kDecks], r[kDecks], sl = 0.f, sr = 0.f;
		table.process(l, r);
		for (int d = 0; d < kDecks; d++) {
			l[d] *= kVolts, r[d] *= kVolts;
			fx[d].pre(l[d], r[d]), fx[d].post(l[d], r[d]);
			outputs[DECK_OUTPUT + 2 * d].setVoltage(l[d]), outputs[DECK_OUTPUT + 2 * d + 1].setVoltage(r[d]);
			sl += l[d], sr += r[d];
		}
		if (const float to = dbGain(table.global(G_MASTER)); master_ != to) master_ += 0.002f * (to - master_), master_ = std::fabs(to - master_) < 1e-5f ? to : master_;
		sl *= master_, sr *= master_;
		table.peakL = std::max(std::fabs(sl), table.peakL * 0.99985f), table.peakR = std::max(std::fabs(sr), table.peakR * 0.99985f);
		const float cl = table.cueL * kVolts, cr = table.cueR * kVolts;
		core::DeckBus::get().cue.write(args.frame, cl, cr, false);
		outputs[L_OUTPUT].setVoltage(sl), outputs[R_OUTPUT].setVoltage(sr);
		outputs[CUE_L_OUTPUT].setVoltage(cl), outputs[CUE_R_OUTPUT].setVoltage(cr);
		shareAudio(args, sl, sr, outputs[L_OUTPUT].isConnected() || outputs[R_OUTPUT].isConnected());
	}
	float master_ = 1.f;

	// --- the session's file ---------------------------------------------------------------------------
	void onReset() override {
		Instrument::onReset();
		for (int i = 0; i < confluence::kParams; i++) table.v[i] = synced_[i] = params[i].getValue();
		for (core::Insert& f : fx) f.s = core::InsertState(), f.restart();
	}
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_t* decks = json_array();
		const confluence::View v = table.look();
		for (int d = 0; d < confluence::kDecks; d++) {
			json_t* j = json_object();
			if (!piece[d].path.empty()) {
				json_object_set_new(j, "file", json_string(piece[d].path.c_str()));
				json_object_set_new(j, "at", json_real(piece[d].want || piece[d].wait ? piece[d].at : v.deck[d].cue));
			}
			char text[1024];
			fx[d].s.write(text, sizeof(text));
			json_object_set_new(j, "insert", json_string(text));
			json_array_append_new(decks, j);
		}
		json_object_set_new(rootJ, "decks", decks);
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		for (int i = 0; i < confluence::kParams; i++) table.v[i] = synced_[i] = params[i].getValue();
		json_t* decks = json_object_get(rootJ, "decks");
		for (int d = 0; d < confluence::kDecks; d++) {
			json_t* j = json_array_get(decks, d);
			json_t* f = json_object_get(j, "file");
			Piece& p = piece[d];
			const std::string path = json_is_string(f) ? json_string_value(f) : "";
			if (path != p.path) {
				const uint32_t turn = p.turn + 1;  // what was being loaded for it is not for it any more
				p = Piece(), p.turn = turn, p.path = path, p.want = !path.empty();
				p.at = json_number_value(json_object_get(j, "at"));
				if (path.empty()) ask(confluence::A_PLAY_OFF, d), ask(confluence::A_EJECT, d), setTitle(d, "");
			}
			json_t* x = json_object_get(j, "insert");
			fx[d].s.read(json_is_string(x) ? json_string_value(x) : "");
			fx[d].restart();
		}
	}
};

#include "../facades/ConfluenceFacade.hpp"

Model* modelConfluence = createModel<Confluence, ConfluenceWidget>("Confluence");
