// Push ÉPINE — the one-shot sounds of psytrance and psychill, generated.
//
// The Rack side only: params, jacks, the patch JSON, the bank and the panel.
// The sounds, the sequence, the pads and the encoders are in machines/epine/
// (Rack-free, tested): Params.hpp (the controls, a pad's knobs), Sounds.hpp
// (the thirteen families, the space), Gen.hpp (GEN, MUTATE, DICE) and
// PushEpine.hpp (the Push surface).
//
// Jacks: OUT L / R (Push Core hears them with no cable), TRIG (a 5 ms gate at
// every hit), TRIG IN (a rising edge plays the pad chosen), MOD IN 1-4 and
// CV OUT 1-2 as every machine.
#include "../core/GenreTables.hpp"  // (lot 0812C genre)
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"
#include "../machines/epine/PushEpine.hpp"
#include "../machines/epine/EpineClip.hpp"  // (corrjeu) Duplicate + Clip
#include "../machines/brume/arbhar/Wav.hpp"  // (lot 0412) the takes kept beside the patch
#include "../core/Sidechain.hpp"            // (corrlis) DUCK
#include "../core/VoiceBus.hpp"              // (lot 0412) the sound of the other machines, no cable
#include "../core/SeedSeen.hpp"
#include "../machines/epine/ReadFile.hpp"  // (lot 16) WAV, AIFF, MP3, FLAC...
#include "../core/LianeBus.hpp"              // (corr flux F14) LIANE's hits on the pads

#include <memory>

using namespace push;

#ifdef PUSHRACK_APP
struct Epine : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(*surface_, readPanel(), writePanel(), param < rackParam(epine::P_DUCK) ? PANEL_PARAM : DUCK_PARAM - epine::P_DUCK)
#else
struct Epine : Instrument {
#endif
	core::DuckReport duckReport_;  // (lot22) "+M" in Core
	enum ParamId {
		ENUMS(PANEL_PARAM, epine::P_DUCK),  // the params of before the duck
		ENUMS(MODAMT_PARAM, core::kModIns),
		ENUMS(DUCK_PARAM, epine::P_COUNT - epine::P_DUCK),  // (corrlis) at the end: Rack's ids of before stay
		NUM_PARAMS
	};
	/// (corrlis) The Rack param of epine::Param `i`.
	static constexpr int rackParam(int i) { return i < epine::P_DUCK ? PANEL_PARAM + i : DUCK_PARAM + (i - epine::P_DUCK); }
	enum InputId { ENUMS(MOD_INPUT, core::kModIns), TRIG_INPUT, NUM_INPUTS };
	enum OutputId {
		OUT_L_OUTPUT,
		OUT_R_OUTPUT,
		TRIG_OUTPUT,
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	std::unique_ptr<pushepine::Surface> surface_;
	float synced_[epine::P_COUNT] = {};
	float syncedAmt_[core::kModIns] = {};
	int panelCountdown_ = 0;
	int editorCountdown_ = 0;
	int publishCount_ = 0;
	bool trigHigh_ = false;
	// (lot 0412) the takes: the source read on the voice bus, the machine last played
	int64_t busSeen_ = 0;
	core::LianeHits::Reader lianeIn_;  // (corr flux F14) the counts of the hits a LIANE gives
	int busSame_ = 0;
	int focusScan_ = 0;
	std::atomic<int> askAction{-1};  // the panel: a PanelAction
	int genPanelPage = 0;             // the panel: the page of GEN keys shown (UI thread only)
	std::atomic<int> askPad{-1};     // the panel: a click on a pad = its index, a tap
	std::atomic<int> askStep{-1};    // (corr3) the panel: a click on a step of the lane, row * kStepsMax + step

	Epine() {
		epine::famWeight(0, 0);  // (corrlis) GEN's tables made here, not on the audio thread
		epine::recipe(0);
		surface_ = std::make_unique<pushepine::Surface>();
		surface_->genSeed = rack::random::u32() | 1u;  // (2026-12-10) a new machine: its own dice, not the same first GEN every time
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		using namespace epine;
		for (int i = 0; i < P_COUNT; i++) {
			const ParamDef& d = param(i);
			if (d.unit == U_SWITCH && d.steps) {
				std::vector<std::string> labels;
				char buf[24];
				for (int k = 0; core::deviceStepName(d.steps, k, buf, sizeof(buf)); k++)
					labels.push_back(buf);
				configSwitch(rackParam(i), d.min, d.max, d.def, d.name, labels);
			}
			else if (stepped(i))
				configParam(rackParam(i), d.min, d.max, d.def, d.name)->snapEnabled = true;
			else if (d.unit == U_ST)
				configParam(rackParam(i), d.min, d.max, d.def, d.name, " st");
			else
				configParam(rackParam(i), d.min, d.max, d.def, d.name, " %", 0.f, 100.f);
			synced_[i] = d.def;
		}
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), " %", 0.f, 100.f);
			configInput(MOD_INPUT + i, string::f("MOD %d: added to the setting chosen (right click, or MOD:CV IN on the Push)", i + 1));
			surface_->mod.a.amount[i] = syncedAmt_[i] = core::kModAmountDefault;
		}
		configInput(TRIG_INPUT, "Trigger: a rising edge plays the pad chosen");
		configOutput(OUT_L_OUTPUT, "Left. Nothing here: Push Core hears it with no cable");
		configOutput(OUT_R_OUTPUT, "Right");
		configOutput(TRIG_OUTPUT, "Trigger (10 V for 5 ms at every hit)");
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click, or MOD:CV OUT on the Push)", o + 1));
		const float initialRate = APP && APP->engine ? APP->engine->getSampleRate() : 48000.f;
		prepareStrings(initialRate);
		surface_->setSampleRate(initialRate);
		// (lot 16) The files of the disk: the folders ATELIER and FORET look in.
		epine::Files& f = surface_->files;
		f.decode = epine::readSound;
		f.readable = [](const std::string& path) { return confluence::canRead(path); };
		f.roots = {asset::user("PushRack/Samples")};
		const std::string docs = foret::sampleDocumentsFolder();
		if (!docs.empty())
			f.roots.push_back(system::join(docs, "PushRack", "Samples"));
		f.roots.push_back(asset::plugin(pluginInstance, "res/samples"));
		f.start();
	}
	/// Files for the pads, from `pad` up (a folder: what is in it); locked pads are passed by. The window's thread.
	void padFiles(const std::vector<std::string>& paths, int pad) {
		std::vector<std::string> all;
		for (const std::string& p : paths) {
			if (system::isDirectory(p)) {
				std::vector<std::string> in = system::getEntries(p);
				std::sort(in.begin(), in.end());
				all.insert(all.end(), in.begin(), in.end());
			}
			else
				all.push_back(p);
		}
		const pushepine::Surface::Shown& s = surface_->front();
		const uint32_t drop = ++surface_->files.drops;
		int n = 0;
		for (const std::string& p : all) {
			if (!system::isFile(p) || !confluence::canRead(p))
				continue;
			while (pad < epine::kPads && s.lock[pad])
				pad++;
			if (pad >= epine::kPads)
				break;
			surface_->files.wish(p, pad++, all.size() == 1, drop);
			n++;
		}
		if (!n)
			surface_->files.tell("no sound this can read there");
	}
	/// The window's thread, now and then: the takes' notes, for STRETCH.
	void serviceFiles() {
		const double now = system::getTime();
		if (now < takeLook_)
			return;
		takeLook_ = now + 0.5;
		const epine::Sampler& smp = surface_->engine.sampler;
		for (int i = 0; i < epine::kSmpSlots; i++) {
			const epine::SampleSlot s = smp.slot[i];
			if (s.len <= 0 || s.stamp == noted_[i] || !smp.data)
				continue;
			noted_[i] = s.stamp;
			epine::Files::TakeJob j;
			j.slot = i;
			j.stamp = s.stamp;
			j.rate = smp.sr;
			j.mono.resize(static_cast<size_t>(s.len));
			for (int k = 0; k < s.len; k++)
				j.mono[static_cast<size_t>(k)] = static_cast<int16_t>((smp.at(i, k)[0] + smp.at(i, k)[1]) / 2);
			surface_->files.takeLook(std::move(j));
			return;  // one at a time
		}
	}
	double takeLook_ = 0.0;
	uint32_t noted_[epine::kSmpSlots] = {};
	void prepareStrings(float rate) {
		for (int i = 0; i < epine::kVoices; ++i)
			surface_->engine.hosts[i].tanpura.prepare(rate);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		prepareStrings(e.sampleRate);
		Instrument::onSampleRateChange(e);
		// (corrlis) The takes at the new rate: the sampler empties itself, and the next
		// autosave then deleted their files.
		epine::Sampler& smp = surface_->engine.sampler;
		if (!smp.data || smp.sr == e.sampleRate) {
			surface_->setSampleRate(e.sampleRate);
			return;
		}
		epine::SampleSlot was[epine::kSmpSlots];
		std::vector<float> lr[epine::kSmpSlots];
		const float from = smp.sr;
		for (int i = 0; i < epine::kSmpSlots; i++) {
			was[i] = smp.slot[i];
			lr[i].resize(static_cast<size_t>(was[i].len) * 2u);
			for (int f = 0; f < was[i].len; f++) {
				lr[i][2 * f] = smp.at(i, f)[0] * epine::kSmpVolt;
				lr[i][2 * f + 1] = smp.at(i, f)[1] * epine::kSmpVolt;
			}
		}
		surface_->setSampleRate(e.sampleRate);
		if (smp.slot[0].stamp == was[0].stamp && smp.slot[0].len == was[0].len && smp.sr == from)
			return;  // (nothing was made again)
		for (int i = 0; i < epine::kSmpSlots; i++)
			if (was[i].len > 0) {
				const float k = atRate(lr[i], from, smp.sr);
				smp.load(i, lr[i].data(), static_cast<int>(lr[i].size() / 2), static_cast<int>(was[i].head * k), was[i].from);
			}
	}
	/// Interleaved stereo from one rate to another (the same: untouched); the ratio.
	static float atRate(std::vector<float>& lr, float from, float to) {
		if (from <= 0.f || std::fabs(from - to) < 0.5f || lr.size() < 4)
			return 1.f;
		const size_t n = lr.size() / 2;
		const double step = static_cast<double>(from) / to;
		std::vector<float> o;
		o.reserve(static_cast<size_t>(n / step) * 2 + 2);
		for (double p = 0.0; p <= static_cast<double>(n - 1); p += step) {
			const size_t a = std::min(static_cast<size_t>(p), n - 2);
			const float t = static_cast<float>(p - static_cast<double>(a));
			for (int c = 0; c < 2; c++)
				o.push_back(lr[2 * a + c] + (lr[2 * a + 2 + c] - lr[2 * a + c]) * t);
		}
		lr.swap(o);
		return to / from;
	}

	// --- Instrument -----------------------------------------------------------------------
	const char* pushName() const override { return "Epine"; }
	// (lot 0812F finitions) Core's PANIC (Core silent already): the space emptied.
	void onPanic() override { surface_->panic(); }  // (corr3) the voices and what waits too
	void onTransportReset() override { surface_->onTransportReset(); }  // (corr3) Stop while stopped: silence
	/// (corr3) Core's key for the melodic families of GEN (looked at with the controls).
	void readKey() {
		const theory::Scale& sc = scale();
		epine::GenKey& k = surface_->coreKey;
		if (&sc == keyScale_ && k.root == root())
			return;
		keyScale_ = &sc;
		k.root = root();
		k.size = sc.size < 16 ? sc.size : 16;
		for (int i = 0; i < k.size; i++)
			k.semis[i] = sc.semis[i];
	}
	const theory::Scale* keyScale_ = nullptr;
	/// (corr3) After the message of the bank: the takes it does not hold.
	int takesSay_ = 0, takesWait_ = 0;  // > 0 saved, < 0 loaded; in redraws of the editor
	void takesLater(int n) {
		takesSay_ = n;
		takesWait_ = n ? 75 : 0;
	}
	PushColor pushColor() const override { return PushColor::Magenta; }
	ButtonColor slotColor() const override { return ButtonColor::Red; }
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override { return t.ref >= 0 && t.ref < epine::P_COUNT ? rackParam(t.ref) : -1; }
	// (sons) the pad chosen, as a file dropped on it
	bool takesSound() const override { return true; }
	int soundPad() const { return math::clamp(static_cast<int>(surface_->front().sel), 0, epine::kPads - 1); }
	std::string soundPlace() const override { return string::f("row %d, pad %d", epine::rowOf(soundPad()) + 1, epine::colOf(soundPad()) + 1); }
	int soundPlaces() const override { return epine::kPads; }
	void soundPlaceBy(int by) override { askPad.store(math::eucMod(soundPad() + by, epine::kPads), std::memory_order_release); }  // it plays, as a click on it
	bool takeSound(const std::string& path, std::string& why) override { return sendFile(soundPad(), path, why); }
	/// (1.7) SEND of ATELIER: its pads ("PAD 3-5": row 3, the fifth), a WAV as a file dropped on the one chosen.
	int sendPlaces() const override { return epine::kPads; }
	void sendPlace(int i, core::SendPlace& p) const override {
		char at[16], n[8];
		std::snprintf(n, sizeof(n), "%d-%d", (epine::rowOf(i) + 1) % 10, (epine::colOf(i) + 1) % 10);
		std::snprintf(at, sizeof(at), "PAD %s", n);
		p.file(i, at, 0, n);
		const int f = surface_->front().fam[i];
		p.holds(f >= 0 && f < epine::F_COUNT ? epine::kFamNames[f] : "");
	}
	bool sendFile(int place, const std::string& path, std::string& why) override {
		const int pad = math::clamp(place, 0, epine::kPads - 1);
		if (surface_->front().lock[pad])
			why = "this pad is locked";
		else if (!system::isFile(path) || !confluence::canRead(path))
			why = "this file cannot be read";
		else
			padFiles({path}, pad);
		return why.empty();
	}
#endif
	int autoTarget(int encoder) const override {
		int id = surface_->encoderParam(encoder);
		return id >= 0 && id < epine::P_COUNT ? rackParam(id) : -1;
	}
	float* tempCell(int t) override {  // (corrjeu) TEMP
		for (int i = 0; i < epine::P_COUNT; i++)
			if (rackParam(i) == t)
				return &surface_->set.v[i];
		return nullptr;
	}
	// (corrjeu) TEMP reaches the settings of the sound selected too: kTempKnob + sound * K_COUNT + setting.
	static constexpr int kTempKnob = 10000;
	/// (corrjeu) A setting before TEMP bent it, and what stands there since: 0..1 and back lost
	/// its last bits (the scene looked edited).
	struct TempKept {
		int t = -1;
		float norm = 0.f, raw = 0.f, wrote = 0.f;
	};
	static constexpr int kTempKept = 16;
	TempKept tempKept_[kTempKept];
	int tempKeptAt_ = 0;
	static bool tempCommon(int t) { return t < kTempKnob || isRefTarget(t) || isPageTarget(t); }  // a target of Instrument's
	int tempTarget(int encoder) const override {
		const pushepine::Surface& s = *surface_;
		if (s.heldScene() >= 0 || (s.seqView && s.stepHeldRow >= 0))
			return -1;
		const int k = s.encoderKnob(encoder);
		return k >= 0 ? kTempKnob + s.sel * epine::K_COUNT + k : pageTarget(encoder);
	}
	float tempRead(int t) const override {
		if (tempCommon(t))
			return targetRead(t);
		const int p = (t - kTempKnob) / epine::K_COUNT, k = (t - kTempKnob) % epine::K_COUNT;
		const epine::KnobDef& d = epine::knob(k);
		return (surface_->kit.pad[p].k[k] - d.min) / (d.max - d.min);
	}
	void tempWrite(int t, float x) override {
		if (tempCommon(t)) {
			targetWrite(t, x);
			return;
		}
		const int p = (t - kTempKnob) / epine::K_COUNT, k = (t - kTempKnob) % epine::K_COUNT;
		const epine::KnobDef& d = epine::knob(k);
		const float raw = surface_->kit.pad[p].k[k];
		TempKept* e = nullptr;
		for (TempKept& c : tempKept_)
			if (c.t == t)
				e = &c;
		if (!e || raw != e->wrote) {  // not bent yet: the setting itself, to put back as it was
			if (!e)
				e = &tempKept_[tempKeptAt_ = (tempKeptAt_ + 1) % kTempKept];
			*e = {t, tempRead(t), raw, raw};
		}
		const float v = x == e->norm ? e->raw : epine::clampKnob(k, d.min + (d.max - d.min) * x);
		e->wrote = v;
		if (v == raw)
			return;
		surface_->kit.pad[p].k[k] = v;
		surface_->engine.retune(p, surface_->kit.pad[p]);
	}
	int tempSteps(int t) const override {
		if (tempCommon(t))
			return targetSteps(t);
		return 0;  // none of them is a switch
	}
	void tempName(int t, char* out, size_t size) const override {
		if (tempCommon(t))
			targetName(t, out, size);
		else
			std::snprintf(out, size, "%s", epine::knob((t - kTempKnob) % epine::K_COUNT).shortName);
	}
	// (corrmod) The knobs of the pads for the macros, the XL, the lanes; what MOD says of them.
	const core::ModTable* refTable() const override { return &pushepine::modTable(); }
	int modRefUnder(int encoder) const override { return surface_->modRef(encoder); }
	int refUnder(int encoder) const override {
		const int ref = surface_->modRef(encoder);
		return ref >= pushepine::kKnobMod ? ref : -1;
	}
	bool refGet(int ref, float& v) const override {
		if (pushepine::insRef(ref))  // (29/12) the insert of the machine
			return surface_->insRefGet(ref, v);
		int pad, k;
		if (!pushepine::knobModOf(ref, pad, k))
			return false;
		v = surface_->kit.pad[pad].k[k];
		return true;
	}
	void refSet(int ref, float v) override { surface_->refSet(ref, v); }
	bool refDefault(int ref, float& v) const override {
		int fx, set;
		if (ref == pushepine::kInsDose || (pushepine::insRef(ref) && core::insertModAt(ref - pushepine::kInsRefBase, fx, set))) {  // (29/12)
			v = ref == pushepine::kInsDose ? 1.f : core::insertSpec(fx).p[set].def;
			return true;
		}
		int pad, k;
		if (!pushepine::knobModOf(ref, pad, k))
			return false;
		v = epine::knob(k).def;
		return true;
	}
	const core::InsertState* modInsertState(const char* element) const override {  // (29/12) its insert: a target of an effect not chosen is "idle"
		return surface_ && element && !element[0] ? &surface_->ins.s : nullptr;
	}
	bool modTargetIdle(const core::ModTable& table, int index) const override {
		int pad, k;
		return pushepine::knobModOf(table.t[index].ref, pad, k) && !surface_->kit.pad[pad].on;
	}
	core::ChainLink* chainLinks(int& n) override {
		n = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return surface_->sceneChain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return core::chainAnyDue(surface_->sceneChain);
	}
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	void onRackFill(bool on) override { surface_->rackFill = on; }  // (lot 0812F, glisse) the FILL of the conditions
	// (lot 0812, A1) Record is ÉPINE's (SAMPLE, REC): without this PlayWrite kept it.
	core::RecordMode recordMode() const override { return pushepine::Surface::kRecordMode; }
	int ownDevicePages() const override { return 1 + pushepine::kTabs.total(); }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &pushepine::kTabs; }
	int sendDuckPage() const override { return pushepine::kTabs.page(core::TAB_FX, pushepine::kFxSendDuck); }  // (corrlis)
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_->legend(l, shiftLayer);
		return !l.empty();
	}
#ifdef PUSHRACK_APP
	bool appEmptyPlays() const override { return false; }
	void appSceneBlank(int scene) override { surface_->blankScene(scene); }
#endif
	int patternCount() const override { return epine::kScenes; }
	int currentPattern() const override { return surface_->sceneNow; }
	int queuedPattern() const override { return surface_->queued; }
	int chainBarsLeft() const override { return surface_->chainBarsLeft(); }  // (corrjeu) LAST
	uint32_t usedPatterns() const override { return surface_->usedScenes(); }
	void selectPattern(int pattern) override { surface_->askScene(pattern, false); }
	void launchPattern(int pattern) override { surface_->askScene(pattern, true); }
	// (lot1512 surface) The rack crossfader (core/RackXfade.hpp): the controls
	// slide to those of its pattern in rack scene B, its sounds at half way.
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override {
		readPanel();
		surface_->rackXfade(pattern, x);
		writePanel();
	}
	void onRackXfadeEnd(int how) override {
		readPanel();
		surface_->rackXfadeEnd(how);
		writePanel();
	}
	int browseCount() const override { return surface_->browseCount(); }
	int browseCurrent() const override { return surface_->browseCurrent(); }
	const char* browseWhat() const override { return "FX"; }
	void browseItem(int index, char* idBuf, size_t idSize, char* name, size_t nameSize) const override {
		surface_->browseItem(index, idBuf, idSize, name, nameSize);
	}
	void browsePageName(int page, char* out, size_t size) const override { surface_->browsePageName(page, out, size); }
	// (lot 0812C genre) The styles of GEN Browse lists, by their genre (a GEN
	// in that style); the scenes have none. GEN's style follows.
	uint32_t browseGenres(int index) const override {
		return index >= 0 && index < epine::GS_COUNT ? core::genreOfNamed(epine::kGenNames[index]) : 0u;
	}
	int browseGenreOfGen() const override { return core::genreFirst(core::genreOfNamed(epine::kGenNames[surface_->genStyle])); }
	void browseGenrePick(int g) override {
		const int st = core::genreStyleForMaskNamed(g, epine::GS_COUNT, surface_->genStyle, [](int k) { return core::genreOfNamed(epine::kGenNames[k]); }, [](int k) { return epine::kGenNames[k]; });
		if (st < 0 || st == surface_->genStyle)
			return;
		surface_->genStyle = st;
		surface_->guide.say("GEN style: %s", epine::kGenNames[st]);
	}
	void browseLoad(int index) override {
		readPanel();
		surface_->browseLoad(index);
		writePanel();
	}
	bool reloadStoredScene(int scene) override {
		readPanel();
		bool ok = surface_->reloadScene(scene);
		writePanel();
		return ok;
	}
	// (lot 0812) Duplicate + a rack scene on the Session page: a real copy.
	bool rackCopyHas() const override { return true; }
	void rackCopyScene(int scene) override {
		readPanel();
		surface_->copyScene(scene);
		writePanel();
	}
	// (lot 0812F finitions) Duplicate + scene + another scene: the content copied.
	bool rackCopyFromHas() const override { return true; }
	void rackCopySceneFrom(int from, int to) override {
		readPanel();
		surface_->copySceneFrom(from, to);
		writePanel();
	}
	void rackClearScene(int scene) override {
		readPanel();
		surface_->clearScene(scene);
		writePanel();
	}
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }
	// (corr flux F10, analyse finale G41) VEL, ENV, RND NOTE of the routes: a pad
	// struck (by the hand or a step), at its velocity.
	uint32_t modHitsSeen_ = 0;
	/// (corr2 rythme, R1) Core's musical mute: no new hit while notesOff.
	bool notesOffHonored() const override { return true; }
	bool pitchEnvHas() const override { return true; }  // (lot1512 sounddesign) MOD:PITCH on its notes
	bool modNoteNow(float& vel) override {
		if (!surface_)
			return false;
		bool hit = surface_->hits != modHitsSeen_;
		modHitsSeen_ = surface_->hits;
		if (hit)
			vel = surface_->lastVel;
		return hit;
	}
	/// (corr2 flux F2, G28) NOTE: the pitch of the strike (the pad's PITCH), volts.
	bool modNotePitch(float& volts) override {
		volts = surface_ ? surface_->lastSemis / 12.f : 0.f;
		return surface_ != nullptr;
	}
	void liveTurn(int slot, int delta, bool fine) override {
		readPanel();
		surface_->liveEncoder(slot, delta, fine);
		writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	// FREEZE: the sounds on the tape (a bar), the voices asleep under it.
	bool freezeHas() const override { return true; }
	int64_t freezeLoopTicks() const override { return core::meter::ticksPerBar(); }  // (lot2012 mesure2) a bar of the rack's meter
	void freezeMods(core::FreezeMods& m) const override { surface_->mod.freezeRouteLfo(surface_->routeLfo, m); }
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	// The rack's GEN / MUTATE / ANCHOR (Session: a scene held + New).
	bool rackGenHas() const override { return true; }
	// (corrjeu) Duplicate + Clip: the row of the pad chosen, in and out (epine/EpineClip.hpp).
	bool stepsHas() const override { return true; }
	core::StepTarget stepsTarget() const override { return pushepine::clipTarget(); }
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override { return pushepine::clipCopy(*surface_, out, why, whySize); }
	bool stepsPaste(const core::StepClip& in, char*, size_t) override {
		readPanel();
		const bool done = pushepine::clipPaste(*surface_, in);
		writePanel();
		return done;
	}
	// (souris) Copy, Paste, Double, Clear pattern (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN; }
	int patternCopied(bool) const override { return core::patternBoard<epine::Seq>().steps(); }
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override {
		readPanel();
		const int did = pushepine::patternDo(*surface_, a, said, size);
		writePanel();
		return did;
	}
	core::SeedSeen rackSeen_;  // (lot 30) a seed of before given back
	bool genInProgress() const override { return surface_->genBar.waiting(); }
	void rackGen(uint32_t seed, int style, float amount, const char* label) override {
		(void) amount;
		(void) label;
		readPanel();
		if (seed)
			surface_->genSeed = seed;
		surface_->genSeedBack = rackSeen_.back(seed, id);  // (lot 30) its line of then
		// (corr3) on the bar line while it runs, as New; (lot 0812F, scenes) the target of the rack waits with it
		surface_->genAsk(style >= 0 ? style % epine::GS_COUNT : surface_->genStyle, rackTargetHere());
		writePanel();
	}
	// (lot 0812F, scenes) The target of the rack in EPINE's words (SEQ = the
	// notes, SOUNDS = the pads; -1 = its own TARGET). The scene held that does
	// not play: its pads / sequence drawn there, not played.
	int rackTargetHere() const {
		return rackTarget() == core::rackgen::T_NOTES ? epine::GT_SEQ : rackTarget() == core::rackgen::T_SOUND ? epine::GT_SOUNDS : rackTarget() == core::rackgen::T_BOTH ? epine::GT_ALL : -1;
	}
	bool rackTargetCan(int, bool) const override { return true; }
	bool rackIntoHas() const override { return true; }
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		readPanel();
		surface_->genSeedBack = rackSeen_.back(seed, id);  // (lot 30)
		const bool done = surface_->genInto(pattern, style >= 0 ? style % epine::GS_COUNT : surface_->genStyle, seed, rackTargetHere());
		surface_->genSeedBack = false;
		writePanel();
		if (!done)
			rackGen(seed, style, -1.f, "rack GEN");
	}
	// (lot 0812C, genrack) The style of the rack by EPINE's names.
	int rackStyleCount() const override { return epine::GS_COUNT; }
	const char* rackStyleName(int i) const override { return epine::kGenNames[i]; }
	// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (Instrument), used by each GEN.
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_->genLiberty = amount; }
	void newSpent() override { surface_->newUsed = true; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	const char* rateAbsent() const override { return "its steps are Core's 1/16"; }  // (corrjeu) Double held + 1-4 = DIRECTION
	bool playDirHas() const override { return true; }  // (corrjeu, M9) DIRECTION
	bool soundInitHas() const override { return true; }  // (ergo) INIT: Delete + Browse
#ifdef PUSHRACK_APP
	void appStartAgain() override {
		readPanel();
		surface_->startAgain();
		writePanel();
	}
#endif
	void soundInit() override {
		readPanel();
		surface_->soundInit();
		writePanel();
	}
	bool libertyFree() const override { return surface_->genStyle == epine::GS_FREE; }  // (lot2012 retourA)
	bool genPageShown() const override { return surface_->devPage == pushepine::DP_GEN; }  // (lot1512 surface) PAS:GEN (enc 6 too)
	void rackMutate(uint32_t seed, int kind, float amount, const char* label) override {
		(void) kind;
		(void) label;
		readPanel();
		if (seed)
			surface_->genSeed = seed;
		float was = surface_->set.v[epine::P_MUTAMT];
		if (amount >= 0.f)
			surface_->set.v[epine::P_MUTAMT] = amount < 1.f ? amount : 1.f;
		if (amount < 0.f)
			surface_->mutateAsk();  // (corr3) on the bar line while it runs, as New
		else
			surface_->mutatePress();
		surface_->set.v[epine::P_MUTAMT] = was;
		writePanel();
	}
	void rackAnchor(const char* label) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourA)
		(void) label;
		readPanel();
		surface_->anchorPress();
		rackIdleIfNoKeep(stamp);  // (lot2012 retourA) no anchor: idle (the rack's Undo leaves it)
		writePanel();
	}

	// The bank of its own (User): the controls and the 64 sounds, in <Rack user folder>/PushRack/user/Epine/.
	const char* userFolder() const override { return "Epine"; }
	void userCapture() override {
		readPanel();
		surface_->userCapture();
		takesLater(surface_->takePads(surface_->kit, false));
	}
	json_t* userEncode() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Epine"));
		json_object_set_new(rootJ, "version", json_integer(1));
		json_object_set_new(rootJ, "name", json_string(surface_->userName));
		json_t* v = json_object();
		for (int i = 0; i < epine::P_COUNT; i++) {
			char key[32];
			epine::controlKey(i, key, sizeof(key));
			json_object_set_new(v, key, json_real(surface_->userSnap.set.v[i]));
		}
		json_object_set_new(rootJ, "values", v);
		std::string kit;
		pushepine::kitText(surface_->userSnap.kit, "pad", kit);
		json_object_set_new(rootJ, "kit", json_stringn(kit.c_str(), kit.size()));
		{  // (29/12)
			char ins[core::kInsertTextMax];
			surface_->userSnap.ins.write(ins, sizeof(ins));
			json_object_set_new(rootJ, "insert", json_string(ins));
		}
		filesToJson(rootJ, surface_->filesOf(surface_->userSnap.kit));  // (lot 16)
		return rootJ;
	}
	/// (lot 16) "files": {"3": "C:/.../kick.wav"}: the paths at the places of `mask`.
	void filesToJson(json_t* rootJ, const epine::Places& mask) {
		json_t* files = json_object();
		for (int i = 0; i < epine::kFiles; i++)
			if (mask.has(i)) {
				const std::string path = surface_->files.pathOf(i);
				if (!path.empty())
					json_object_set_new(files, std::to_string(i).c_str(), json_string(path.c_str()));
			}
		if (json_object_size(files))
			json_object_set_new(rootJ, "files", files);
		else
			json_decref(files);
	}
	static void filesFromJson(json_t* rootJ, std::string (&want)[epine::kFiles]) {
		json_t* files = json_object_get(rootJ, "files");
		for (int i = 0; i < epine::kFiles; i++) {
			const char* path = files ? json_string_value(json_object_get(files, std::to_string(i).c_str())) : nullptr;
			want[i] = path ? path : "";
		}
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* v = json_object_get(rootJ, "values");
		if (!machine || std::string(json_string_value(machine) ? json_string_value(machine) : "") != "Epine" || !json_is_object(v))
			return false;
		for (int i = 0; i < epine::P_COUNT; i++) {
			char key[32];
			epine::controlKey(i, key, sizeof(key));
			json_t* x = json_object_get(v, key);
			surface_->userIn.set.v[i] = x ? epine::clampParam(i, static_cast<float>(json_number_value(x))) : epine::param(i).def;
		}
		json_t* k = json_object_get(rootJ, "kit");
		pushepine::kitLoad(surface_->userIn.kit, k && json_string_value(k) ? json_string_value(k) : "");
		json_t* ins = json_object_get(rootJ, "insert");  // (29/12) an entry of before: none
		surface_->userIn.ins.read(json_is_string(ins) ? json_string_value(ins) : "");
		// (lot 16) Its files: at the places they find here, not at those they had.
		std::string want[epine::kFiles];
		filesFromJson(rootJ, want);
		int to[epine::kFiles];
		for (int i = 0; i < epine::kFiles; i++)
			to[i] = want[i].empty() ? -1 : surface_->files.placeOf(want[i]);
		for (epine::Sound& s : surface_->userIn.kit.pad) {
			const int at = surface_->filePlace(s);
			if (at >= 0 && to[at] >= 0)
				s.slot = static_cast<uint8_t>(epine::kSmpSlots + to[at]);
			else if (at >= 0)
				s.on = false;
		}
		return true;
	}
	void userApply() override {
		readPanel();
		surface_->userApply();
		takesLater(-surface_->takePads(surface_->kit, true));
		writePanel();
	}

	// --- the panel, both ways --------------------------------------------------------------
	void readPanel() {
		pushepine::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++) {
			float p = params[MODAMT_PARAM + i].getValue();
			if (p != syncedAmt_[i])
				s.mod.a.amount[i] = syncedAmt_[i] = p;
		}
		for (int i = 0; i < epine::P_COUNT; i++) {
			float p = params[rackParam(i)].getValue();
			if (p != synced_[i]) {
				s.set.v[i] = epine::clampParam(i, p);
				synced_[i] = p;
			}
		}
	}
	void writePanel() {
		pushepine::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++)
			if (s.mod.a.amount[i] != syncedAmt_[i]) {
				params[MODAMT_PARAM + i].setValue(s.mod.a.amount[i]);
				syncedAmt_[i] = s.mod.a.amount[i];
			}
		for (int i = 0; i < epine::P_COUNT; i++)
			if (s.set.v[i] != synced_[i]) {
				params[rackParam(i)].setValue(s.set.v[i]);
				synced_[i] = s.set.v[i];
			}
		s.dirty = false;
	}
	void onFocusChanged(bool f) override {
		if (!f)
			surface_->releaseAll();
	}
	void onPushEvent(const PushEvent& e) override {
		readPanel();
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e);
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->capture(s); });
		writePanel();
		// (corr2 surface, S8) LIBERTE turned on the page: the Instrument's dose too (saved)
		if (surface_->libertyTurned) {
			surface_->libertyTurned = false;
			askLiberty(surface_->genLiberty);
		}
	}
	void context() {
		pushepine::Surface& s = *surface_;
		s.swing = swing();
		s.bpm = transport().bpm.load(std::memory_order_relaxed);
	}
	void onTick(int64_t tick) override {
		context();
		surface_->setRunning(running());
		surface_->dir = playDir();  // (corrjeu, M9) DIRECTION
		surface_->onTick(tick);
	}

	/// What the panel asked for (the UI thread), on the audio thread.
	void takePanelAsks() {
		pushepine::Surface& s = *surface_;
		int a = askAction.load(std::memory_order_relaxed) < 0 ? -1 : askAction.exchange(-1, std::memory_order_acq_rel);  // (corr3) read first
		if (a >= 0)
			s.panelAction(a);
		int pad = askPad.load(std::memory_order_relaxed) < 0 ? -1 : askPad.exchange(-1, std::memory_order_acq_rel);  // (corr3) read first
		if (pad >= 0 && pad < epine::kPads) {
			readPanel();
			s.tapPad(pad, 100 / 127.f);  // (corr3) in Clip too: the pad, not a step
		}
		const int st = askStep.load(std::memory_order_relaxed) < 0 ? -1 : askStep.exchange(-1, std::memory_order_acq_rel);  // (corr3) read first
		if (st >= 0)
			s.panelStep(st / epine::kStepsMax, st % epine::kStepsMax);
		s.takeLiveAsk();
		s.takeJackAsk();
		s.takeEditorAsks();
		s.takeInsertAsk();  // (29/12) the menu of the insert
		if (s.userSaveAsked) {
			s.userSaveAsked = false;
			if (!userBank_.saving()) {
				userCapture();
				userBank_.askSave();
				flash("USER: saving...");
			}
		}
	}

	void processAudio(const ProcessArgs& args) override {
		pushepine::Surface& s = *surface_;
		if (s.sampleRate != args.sampleRate)
			s.setSampleRate(args.sampleRate);
		takeTakes();
		s.takeFiles();  // (lot 16)
		if (--panelCountdown_ <= 0 || s.dirty) {
			panelCountdown_ = 32;
			if (s.dirty)
				writePanel();
			readPanel();
			readKey();
			s.engine.bpmNow = s.bpm = transport().bpm.load(std::memory_order_relaxed);  // (corr3) stopped too
		}
		takePanelAsks();
		const bool off = notesOff.load(std::memory_order_relaxed);  // (corr2 rythme, R1)
		if (off && !s.notesOff)
			s.hitsDrop();  // (corr3) the hits left of a BURST, of a RATCH
		s.notesOff = off;
		s.setRunning(running());
		s.mod.lfoNow = s.routeLfo.advance(args.sampleTime, s.bpm);
		{
			float mv[core::kModIns];
			bool w[core::kModIns], ow[core::kCvOuts];
			for (int i = 0; i < core::kModIns; i++) {
				w[i] = inputs[MOD_INPUT + i].isConnected();
				mv[i] = inputs[MOD_INPUT + i].getVoltage();
			}
			for (int o = 0; o < core::kCvOuts; o++)
				ow[o] = outputs[CVOUT_OUTPUT + o].isConnected();
			s.mod.setJacks(mv, w, ow);
		}
		// TRIG IN: a rising edge plays the pad chosen (hysteresis 0.5 / 1 V).
		float tv = inputs[TRIG_INPUT].getVoltage();
		if (!trigHigh_ && tv >= 1.f) {
			trigHigh_ = true;
			if (!s.notesOff)  // (corr2 rythme, R1)
				s.strike(s.sel, 0.8f);
		}
		else if (trigHigh_ && tv <= 0.5f)
			trigHigh_ = false;
		s.engineFrozen = freezeEngineOff();
		// (lot 0412) The source of the takes: AUTO = the last machine of the rack
		// bus played on the Push (looked for ten times a second), read on the
		// voice bus (core/VoiceBus.hpp).
		if (--focusScan_ <= 0) {
			focusScan_ = static_cast<int>(args.sampleRate / 10.f);
			core::Registry::get().forEach([&](Instrument* inst) {
				if (inst != this && inst->focused.load(std::memory_order_relaxed)) {
					int cell = core::rackMachineSlot(inst->rackName());
					if (cell >= 0 && cell < core::VB_VOX)
						s.smpAuto = cell;
				}
			});
		}
		// (corr flux F14) LIANE's hits on EPINE: lane n = pad n of the first row.
		for (int lane = 0; lane < core::kLianeLanes; lane++) {
			float lv = 0.f;
			int ld = 0;
			if (core::LianeHits::get().take(core::LianeHits::LH_EPINE, lianeIn_, lane, lv, ld) && !s.notesOff)  // (corr2 rythme, R1)
				s.strike(lane, lv);
		}
		{
			float bl = 0.f, br = 0.f;
			int cell = s.sampleCell();
			if (cell >= 0)
				core::VoiceBus::get().read(cell, bl, br, busSeen_, busSame_);
			s.sampleIn(bl, br);
		}
		float l = 0.f, r = 0.f;
		s.duckIn = s.now()[epine::P_DUCK] > 0.001f ? core::SidechainBus::get().read(args.frame) : 0.f;  // (corrlis)
		s.process(voiceOn(), l, r);
		duckReport_(id, args.frame, s.now()[epine::P_DUCK] > 0.001f ? s.duck.taken() : 0.f);
		s.cvOutputs();
		outputs[TRIG_OUTPUT].setVoltage(s.trigLeft > 0 ? 10.f : 0.f);
		s.advance(args.sampleTime);
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(s.cvOut[o]);
		outputs[OUT_L_OUTPUT].setVoltage(l);
		outputs[OUT_R_OUTPUT].setVoltage(r);
		shareAudio(args, l, r, outputs[OUT_L_OUTPUT].isConnected() || outputs[OUT_R_OUTPUT].isConnected());
		const float* v = s.now();
		float sa = v[epine::P_SENDA], sb = v[epine::P_SENDB], sc = v[epine::P_SENDC], sd = v[epine::P_SENDD];
		const float sl = s.sendL, sr = s.sendR;  // (29/12) before the insert at POST; none: l, r
		shareSends(args, sl * sa, sr * sa, sl * sb, sr * sb, sl * sc, sr * sc, sl * sd, sr * sd);
		if (--editorCountdown_ <= 0) {
			editorCountdown_ = static_cast<int>(args.sampleRate / 30.f);
			s.mod.publish();  // LINKS reads the published routes, even with the editor closed
			s.publishEditor();
			if (takesWait_ > 0 && --takesWait_ == 0)
				flash(takesSay_ > 0 ? "USER: %d takes stay in the session" : "USER: %d SAMPLE pads empty here", takesSay_ > 0 ? takesSay_ : -takesSay_);
		}
		if (++publishCount_ >= 512) {
			publishCount_ = 0;
			s.publishState();
		}
		if (s.dirty)
			writePanel();
	}

	// --- (lot 0412) the takes, kept beside the patch: epine_smp1.wav .. epine_smp8.wav ------------
	static std::string takeFile(const std::string& dir, int i) { return system::join(dir, string::f("epine_smp%d.wav", i + 1)); }
	static constexpr float kTakeFullScale = 32767.f * epine::kSmpVolt;  // the 16 bits' range, 16.4 V
	// (corrlis) What each file holds (the take's stamp, 0 = to be written: the same
	// take is not written again at every autosave), and the files that were there but
	// could not be read (kept: an autosave deleted them).
	uint32_t savedStamp_[epine::kSmpSlots] = {};
	std::string savedDir_;
	uint32_t unread_ = 0;
	// (corrlis, S3) The takes of a set, read before its landing, handed whole to the
	// audio thread (two pointers change places); what they replace comes back to be freed.
	struct Takes {
		std::unique_ptr<int16_t[]> data;
		int cap = 0, len[epine::kSmpSlots] = {};
		float sr = 48000.f, k[epine::kSmpSlots] = {};  // k: the file's rate to this one
	};
	std::unique_ptr<Takes> staged_;
	std::atomic<Takes*> takesIn_{nullptr}, takesOut_{nullptr};
	void takeTakes() {  // audio thread
		if (takesOut_.load(std::memory_order_acquire))
			return;
		Takes* in = takesIn_.exchange(nullptr, std::memory_order_acq_rel);
		if (!in)
			return;
		epine::Sampler& smp = surface_->engine.sampler;
		if (smp.data && in->cap == smp.cap) {
			smp.grabSlot = -1;
			smp.data.swap(in->data);
			for (int i = 0; i < epine::kSmpSlots; i++) {
				epine::SampleSlot& s = smp.slot[i];
				s.len = in->len[i];
				s.head = static_cast<int>(s.head * in->k[i]);
				s.head = s.head < s.len ? s.head : 0;
				s.stamp = ++smp.stamps;
			}
		}
		takesOut_.store(in, std::memory_order_release);
	}
	/// UI thread. The takes into `dir`; `patch`: the patch's own folder (what is
	/// written there already stays as it is).
	bool writeTakes(const std::string& dir, bool patch) {
		delete takesOut_.exchange(nullptr, std::memory_order_acq_rel);
		// A set landed that the audio thread has not taken (bypassed): its takes.
		std::unique_ptr<Takes> wait(takesIn_.exchange(nullptr, std::memory_order_acq_rel));
		const epine::Sampler& smp = surface_->engine.sampler;
		const float sr = wait ? wait->sr : smp.sr;
		bool ok = true;
		std::vector<float> lr;
		for (int i = 0; i < epine::kSmpSlots; i++) {
			const std::string file = takeFile(dir, i);
			const int len = wait ? wait->len[i] : smp.slot[i].len;
			if (!wait && smp.grabSlot == i)
				continue;
			if (len <= 0) {
				if (!patch || !((unread_ >> i) & 1u))
					system::remove(file);
				if (patch)
					savedStamp_[i] = 0;
				continue;
			}
			const uint32_t stamp = wait ? 0 : smp.slot[i].stamp;
			if (patch && stamp && stamp == savedStamp_[i] && system::isFile(file))
				continue;
			lr.resize(static_cast<size_t>(len) * 2u);
			for (int f = 0; f < len; f++) {
				const int16_t* d = wait ? wait->data.get() + (static_cast<size_t>(i) * wait->cap + f) * 2u : smp.at(i, f);
				lr[2 * f] = d[0] * epine::kSmpVolt;
				lr[2 * f + 1] = d[1] * epine::kSmpVolt;
			}
			const bool wrote = arbhar::writeWav24(file, lr.data(), static_cast<size_t>(len), 2, sr, kTakeFullScale);
			ok = ok && wrote;
			if (patch) {
				savedStamp_[i] = wrote ? stamp : 0;
				unread_ &= ~(1u << i);
			}
		}
		if (wait)
			takesIn_.store(wait.release(), std::memory_order_release);  // (only this thread fills it)
		return ok;
	}
	int setAudio() override {
		for (const epine::SampleSlot& s : surface_->engine.sampler.slot)
			if (s.len > 0)
				return 2;
		return 1;
	}
	bool setTakesWrite(const std::string& dir) override {
		system::createDirectories(dir);
		return writeTakes(dir, false);
	}
	bool setTakesStage(const std::string& dir) override {
		const epine::Sampler& smp = surface_->engine.sampler;
		if (!smp.data)
			return false;
		auto t = std::make_unique<Takes>();
		t->cap = smp.cap;
		t->sr = smp.sr;
		t->data.reset(new int16_t[static_cast<size_t>(epine::kSmpSlots) * static_cast<size_t>(t->cap) * 2u]());
		for (int i = 0; i < epine::kSmpSlots; i++) {
			std::string path = takeFile(dir, i), err;
			arbhar::WavData w;
			if (!system::isFile(path) || !arbhar::readWav(path, w, epine::kSmpMaxSec, err))
				continue;
			w.lr.resize(w.frames * 2);
			t->k[i] = atRate(w.lr, w.rate, t->sr);
			w.frames = w.lr.size() / 2;
			t->len[i] = std::min(t->cap, static_cast<int>(w.frames));
			int16_t* d = t->data.get() + static_cast<size_t>(i) * static_cast<size_t>(t->cap) * 2u;
			for (int k = 0; k < 2 * t->len[i]; k++)
				d[k] = epine::Sampler::pack(w.lr[k] * kTakeFullScale);
		}
		staged_ = std::move(t);
		return true;
	}
	void setTakesCommit() override {
		if (!staged_)
			return;
		delete takesOut_.exchange(nullptr, std::memory_order_acq_rel);
		delete takesIn_.exchange(staged_.release(), std::memory_order_acq_rel);
	}
	~Epine() override {
		delete takesIn_.load();
		delete takesOut_.load();
	}
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		epine::Sampler& smp = surface_->engine.sampler;
		smp.setSampleRate(APP->engine->getSampleRate());  // made here, off the audio thread
		std::string dir = getPatchStorageDirectory();
		if (dir.empty())
			return;
		for (int i = 0; i < epine::kSmpSlots; i++) {
			std::string path = takeFile(dir, i), err;
			if (!system::isFile(path))
				continue;
			arbhar::WavData w;
			if (!arbhar::readWav(path, w, epine::kSmpMaxSec, err) || w.frames == 0) {
				unread_ |= 1u << i;
				continue;
			}
			for (float& x : w.lr)
				x *= kTakeFullScale;
			w.lr.resize(w.frames * 2);
			const float k = atRate(w.lr, w.rate, smp.sr);
			w.frames = w.lr.size() / 2;
			smp.load(i, w.lr.data(), static_cast<int>(w.frames), static_cast<int>(smp.slot[i].head * k), smp.slot[i].from);
			savedStamp_[i] = smp.slot[i].stamp;
		}
		savedDir_ = dir;
	}
	void onSave(const SaveEvent& e) override {
		Instrument::onSave(e);
		const bool any = setAudio() == 2 || takesIn_.load(std::memory_order_acquire);
		std::string dir = any ? createPatchStorageDirectory() : getPatchStorageDirectory();
		if (dir.empty())
			return;
		if (dir != savedDir_) {
			savedDir_ = dir;
			std::fill(savedStamp_, savedStamp_ + epine::kSmpSlots, 0u);
			unread_ = 0;
		}
		writeTakes(dir, true);
	}

	void render(core::Canvas& c) override {
		surface_->render(c);
		surface_->publishState();
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}
	void onReset() override {
		Instrument::onReset();
		pushepine::Surface& s = *surface_;
		for (auto& sc : s.scene)
			sc = epine::Scene();
		s.sceneNow = s.queued = -1;
		s.sceneChain.clear();
		s.liveSet.a.clear();
		s.liveSet.learning = -1;
		s.mod.a.clear();
		s.mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			s.mod.a.amount[i] = syncedAmt_[i] = params[MODAMT_PARAM + i].getValue();
		s.routeLfo.unpack(core::ModLfo().pack());
		s.autoStore = true;
		s.rec = false;
		s.seqView = false;
		s.sel = 0;
		s.undo.clear();
		{  // (lot 16)
			const std::string none[epine::kFiles];
			s.files.only(none);
		}
		s.kit = epine::Kit();
		s.seq = epine::Seq();
		s.anchorSet = false;
		s.drawLaw = 2, s.lenHand = 0, s.genRecent.clear();  // (lot 30) a new machine; (29/12) 2
		s.genBar.cancel();  // (corr 2212)
		s.set.defaults();
		for (int i = 0; i < epine::P_COUNT; i++) {
			params[rackParam(i)].setValue(s.set.v[i]);
			synced_[i] = s.set.v[i];
		}
		for (float& p : s.pending)
			p = 0.f;
		s.engine.reset();
		s.ins.s.clear();  // (29/12)
		s.insLockMask = 0;
		s.ins.restart();
	}

	// --- the patch -------------------------------------------------------------------------
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "voice", voiceToJson());
		std::string text;
		surface_->save(text);
		json_object_set_new(rootJ, "state", json_stringn(text.c_str(), text.size()));
		filesToJson(rootJ, surface_->filesUsed());  // (lot 16)
		char chain[core::kChainTextMax];
		surface_->chainSave(chain, sizeof(chain));
		if (chain[0])
			json_object_set_new(rootJ, "sceneChain", json_string(chain));
		json_object_set_new(rootJ, "live", facade::liveToJson(surface_->liveSet, pushepine::modTable()));
		facade::modRoutesToJson(rootJ, surface_->mod, pushepine::modTable());
		{
			const core::ModTable& mt = pushepine::modTable();
			const core::ModIn& m = surface_->mod;
			json_t* modIn = json_array();
			for (int i = 0; i < core::kModIns; i++) {
				json_t* e = json_object();
				const char* key = m.targetKey(i, mt);
				json_object_set_new(e, "target", key[0] ? json_string(key) : json_null());
				json_array_append_new(modIn, e);
			}
			json_object_set_new(rootJ, "modIn", modIn);
			json_t* cvOut = json_array();
			for (int o = 0; o < core::kCvOuts; o++) {
				json_t* e = json_object();
				const char* key = m.sourceKey(o, mt);
				json_object_set_new(e, "source", key[0] ? json_string(key) : json_null());
				json_array_append_new(cvOut, e);
			}
			json_object_set_new(rootJ, "cvOut", cvOut);
		}
		if (!surface_->routeLfo.isDefault())
			json_object_set_new(rootJ, "modLfo", json_integer(surface_->routeLfo.pack()));
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(surface_->editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(surface_->editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(surface_->editor.panelElement.load()));
		json_object_set_new(rootJ, "editor", ed);
		{  // (corrlis) the level of a GEN still sought; absent: none
			const std::string level = surface_->levelSave();
			if (!level.empty())
				json_object_set_new(rootJ, "genLevel", json_string(level.c_str()));
		}
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		voiceFromJson(rootJ);
		pushepine::Surface& s = *surface_;
		for (int i = 0; i < epine::P_COUNT; i++) {
			s.set.v[i] = epine::clampParam(i, params[rackParam(i)].getValue());
			synced_[i] = params[rackParam(i)].getValue();
		}
		if (json_t* st = json_object_get(rootJ, "state"))
			s.load(json_string_value(st));
		{  // (lot 16)
			std::string want[epine::kFiles];
			filesFromJson(rootJ, want);
			s.files.only(want);
		}
		json_t* chainJ = json_object_get(rootJ, "sceneChain");
		s.chainLoad(chainJ ? json_string_value(chainJ) : nullptr);
		facade::liveFromJson(json_object_get(rootJ, "live"), s.liveSet, pushepine::modTable());
		{
			const core::ModTable& mt = pushepine::modTable();
			json_t* modIn = json_object_get(rootJ, "modIn");
			for (int i = 0; i < core::kModIns; i++) {
				json_t* key = modIn ? json_object_get(json_array_get(modIn, i), "target") : nullptr;
				s.mod.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
				s.mod.a.amount[i] = syncedAmt_[i] = params[MODAMT_PARAM + i].getValue();
			}
			json_t* cvOut = json_object_get(rootJ, "cvOut");
			for (int o = 0; o < core::kCvOuts; o++) {
				json_t* key = cvOut ? json_object_get(json_array_get(cvOut, o), "source") : nullptr;
				s.mod.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
			}
		}
		facade::modRoutesFromJson(rootJ, s.mod, pushepine::modTable());
		json_t* lfo = json_object_get(rootJ, "modLfo");
		s.routeLfo.unpack(lfo ? static_cast<int>(json_integer_value(lfo)) : core::ModLfo().pack());
		json_t* ed = json_object_get(rootJ, "editor");
		s.editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		s.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		s.editor.panelElement.store(ed ? static_cast<int>(json_integer_value(json_object_get(ed, "element"))) : 0);
		if (const char* level = json_string_value(json_object_get(rootJ, "genLevel")))  // (corrlis) once all is read
			surface_->levelLoad(level);
	}
};

static_assert(static_cast<int>(Epine::PANEL_PARAM) == 0, "the ids of the params are those of epine::Param");

#include "../facades/EpineFacade.hpp"

Model* modelEpine = createModel<Epine, EpineWidget>("Epine");
