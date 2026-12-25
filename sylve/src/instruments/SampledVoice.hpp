#pragma once
// A sampled voice any instrument can carry next to its synth: load an SFZ,
// a DecentSampler preset, a folder of WAVs named by note or a single WAV
// (what Foundation-1 generates), switch "Use the sampled voice" on, and the
// instrument plays that sound instead of its built-in synth. Loading is on
// the UI thread; the engine swaps the instrument in and hands the old one
// back to the UI to free (same pattern as Keybed).
#include "../plugin.hpp"
#include "Multisample.hpp"
#include "Voice.hpp"

#include <osdialog.h>

#include <atomic>
#include <cmath>
#include <string>

namespace sampled {

template <int N>
struct SampledVoice {
	struct V {
		ms::ZoneVoice zv;
		voice::Adsr env;
		bool active = false;
		int source = -1;
		int64_t order = 0;
		float vel = 1.f;
		float pan = 0.f;
	};

	ms::Instrument* inst = nullptr;
	std::atomic<ms::Instrument*> pending{nullptr};
	std::atomic<ms::Instrument*> trash{nullptr};
	std::string path, error;
	std::atomic<bool> enabled{false};
	V v[N];
	int64_t counter = 0;
	float attack = 0.005f, release = 0.3f;

	~SampledVoice() {
		delete pending.exchange(nullptr);
		delete trash.exchange(nullptr);
		delete inst;
	}

	// --- engine thread -----------------------------------------------------------
	/// Call once per process(): takes a freshly loaded instrument.
	void swapIn() {
		if (ms::Instrument* in = pending.exchange(nullptr, std::memory_order_acq_rel)) {
			for (auto& x : v)
				x.active = false;
			ms::Instrument* old = inst;
			inst = in->empty() ? nullptr : in;
			if (in->empty())
				delete in;
			if (old && (old = trash.exchange(old, std::memory_order_acq_rel)))
				delete old;
		}
	}
	bool ready() const { return enabled.load(std::memory_order_relaxed) && inst && !inst->empty(); }
	bool loaded() const { return inst && !inst->empty(); }

	V* find(int source) {
		for (auto& x : v)
			if (x.active && x.source == source)
				return &x;
		return nullptr;
	}
	V* alloc() {
		V* best = nullptr;
		for (auto& x : v)
			if (!x.active && (!best || x.order < best->order))
				best = &x;
		if (best)
			return best;
		for (auto& x : v)
			if (!x.env.gate && (!best || x.order < best->order))
				best = &x;
		if (!best)
			for (auto& x : v)
				if (!best || x.order < best->order)
					best = &x;
		return best;
	}
	/// semis: from C4 (0 V). pan -1..1.
	void noteOn(int source, int semis, float vel, float sampleRate, float pan = 0.f) {
		if (!ready())
			return;
		int note = math::clamp(semis + 60, 0, 127);
		const ms::Zone* z = inst->find(note, static_cast<int>(voice::clamp01(vel) * 127.f));
		if (!z)
			return;
		V* x = find(source);
		if (!x)
			x = alloc();
		x->active = true;
		x->source = source;
		x->order = ++counter;
		x->vel = voice::clamp01(vel);
		x->pan = pan;
		x->env = voice::Adsr();
		x->env.setGate(true);
		x->zv.start(*z, note, sampleRate, 1.f);
	}
	void noteOff(int source) {
		for (auto& x : v)
			if (x.active && x.source == source)
				x.env.setGate(false);
	}
	void allOff() {
		for (auto& x : v)
			x.env.setGate(false);
	}
	/// Adds the mix (about -1..1 per voice) to l / r.
	void process(float sampleTime, float& l, float& r) {
		for (auto& x : v) {
			if (!x.active)
				continue;
			float env = x.env.process(sampleTime, attack, 0.1f, 1.f, release);
			if (env <= 0.f) {
				x.active = false;
				continue;
			}
			float vl, vr;
			if (!x.zv.process(vl, vr)) {
				x.active = false;
				continue;
			}
			float g = env * (0.35f + 0.65f * x.vel) * 1.4f;
			float pl, pr;
			voice::panGains(x.pan, pl, pr);
			l += vl * g * pl;
			r += vr * g * pr;
		}
	}

	// --- UI thread ---------------------------------------------------------------------
	bool load(const std::string& p) {
		auto* in = new ms::Instrument;
		std::string err;
		if (!ms::load(p, *in, err)) {
			delete in;
			error = err;
			return false;
		}
		error.clear();
		path = p;
		if (in->attack >= 0.f)
			attack = std::max(0.002f, in->attack);
		if (in->release >= 0.f)
			release = std::max(0.02f, in->release);
		delete pending.exchange(in, std::memory_order_acq_rel);
		enabled.store(true);
		return true;
	}
	void clear() {
		path.clear();
		error.clear();
		enabled.store(false);
		delete pending.exchange(new ms::Instrument, std::memory_order_acq_rel);
	}
	void collectTrash() { delete trash.exchange(nullptr, std::memory_order_acq_rel); }
	const char* name() const { return inst ? inst->name.c_str() : ""; }

	json_t* toJson() const {
		json_t* j = json_object();
		json_object_set_new(j, "path", json_string(path.c_str()));
		json_object_set_new(j, "enabled", json_boolean(enabled.load()));
		return j;
	}
	void fromJson(json_t* j) {
		if (!j)
			return;
		const char* p = json_string_value(json_object_get(j, "path"));
		bool en = json_boolean_value(json_object_get(j, "enabled"));
		if (p && *p)
			load(p);  // UI thread: reads the files now
		enabled.store(en && !path.empty());
	}

	/// Context-menu block: use / load / load folder / clear.
	void appendMenu(Menu* menu) {
		menu->addChild(new MenuSeparator);
		std::string right = loaded() ? std::string(name()) : (error.empty() ? "none loaded" : error);
		menu->addChild(createMenuLabel("Sampled voice: " + right));
		menu->addChild(createBoolMenuItem("Use the sampled voice", "",
			[this]() { return enabled.load(); },
			[this](bool on) { enabled.store(on && loaded()); }));
		menu->addChild(createMenuItem("Load SFZ / DecentSampler / WAV...", "", [this]() {
			osdialog_filters* filters = osdialog_filters_parse("Instruments:sfz,dspreset,wav;SFZ:sfz;DecentSampler:dspreset;WAV:wav");
			char* p = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, filters);
			osdialog_filters_free(filters);
			if (!p)
				return;
			if (!load(p))
				osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, ("Could not load: " + error).c_str());
			std::free(p);
		}));
		menu->addChild(createMenuItem("Load a folder of WAVs (named by note)...", "", [this]() {
			char* p = osdialog_file(OSDIALOG_OPEN_DIR, nullptr, nullptr, nullptr);
			if (!p)
				return;
			if (!load(p))
				osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, ("Could not load: " + error).c_str());
			std::free(p);
		}));
		menu->addChild(createMenuItem("Back to the built-in synth", "", [this]() { clear(); }, !loaded()));
	}
};

}  // namespace sampled
