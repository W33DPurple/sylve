// Sylve: the ultimate machines without VCV Rack.
#include "../../src/core/VirtualPush.hpp"
#include "Control.hpp"
#include "Host.hpp"
#include "../../src/core/JsonFile.hpp"
#include "Dj.hpp"
#include "Keys.hpp"
#include "Obs.hpp"
#include "Porte.hpp"
#include "Robot.hpp"
#include "Version.hpp"
#include "../ui/Shell.hpp"
#include "../engine/Arrangement.hpp"
#include "../engine/AudioTracks.hpp"
#include "../engine/Export.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/core/Instrument.hpp"
#include <rack.hpp>
#include <audio.hpp>
#include <common.hpp>
#include <context.hpp>
#include <gamepad.hpp>
#include <keyboard.hpp>
#include <library.hpp>
#include <logger.hpp>
#include <midi.hpp>
#include <midiloopback.hpp>
#include <osdialog.h>
#include <patch.hpp>
#include <random.hpp>
#include <rtaudio.hpp>
#include <rtmidi.hpp>
#include <settings.hpp>
#include <ui/common.hpp>
#include <window/Window.hpp>
#include <csignal>
#include <random>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#else
#include <cerrno>
#include <climits>
#include <clocale>
#include <cstring>
#include <fcntl.h>
#include <langinfo.h>
#include <sys/file.h>
#include <unistd.h>
#include "../unix/Mac.hpp"
#endif

using namespace rack;

#ifdef _WIN32
// The laptop's own graphics card draws the window, not the audio thread's.
extern "C" {
__declspec(dllexport) DWORD NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

static void fatal(int sig) {
	signal(sig, SIG_DFL);
	FATAL("Signal %d. Pile :\n%s", sig, system::getStackTrace().c_str());
	raise(sig);
}
#ifdef _WIN32
/// Where a fault comes from, by the frame pointers: addresses for
/// addr2line -f -C -e Sylve.exe (as linked).
static LONG WINAPI faulted(EXCEPTION_POINTERS* x) {
	static std::atomic<bool> once{false};
	if (x->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || once.exchange(true)) return EXCEPTION_CONTINUE_SEARCH;
	const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
	std::string s;
	auto add = [&](uintptr_t a) { s += string::f(" %llx", (unsigned long long) (a - base + 0x140000000ull)); };
	add(x->ContextRecord->Rip);
	uintptr_t bp = x->ContextRecord->Rbp, sp = x->ContextRecord->Rsp;
	for (int k = 0; k < 24 && bp >= sp && bp < sp + 0x200000 && !(bp & 7); k++) {
		const auto* f = reinterpret_cast<uintptr_t*>(bp);
		add(f[1]);
		if (f[0] <= bp) break;
		bp = f[0];
	}
	wchar_t w[MAX_PATH] = {};  // the file it comes from: Sylve, a driver, Windows
	HMODULE m = nullptr;
	if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(x->ContextRecord->Rip), &m) && m) GetModuleFileNameW(m, w, MAX_PATH);
	FATAL("Accès interdit à %p, fil %lu, dans %s + %llx :%s", reinterpret_cast<void*>(x->ExceptionRecord->ExceptionInformation[1]), GetCurrentThreadId(), string::UTF16toUTF8(w).c_str(),
	      (unsigned long long) (x->ContextRecord->Rip - reinterpret_cast<uintptr_t>(m)), s.c_str());
	return EXCEPTION_CONTINUE_SEARCH;
}
static LONG WINAPI crashed(EXCEPTION_POINTERS* x) {
	static bool once = false;
	if (!once) {
		once = true;
		FATAL("Exception %08lx en %p. Pile :\n%s", x->ExceptionRecord->ExceptionCode, x->ExceptionRecord->ExceptionAddress, system::getStackTrace().c_str());
	}
	return EXCEPTION_CONTINUE_SEARCH;
}
#else
/// The screen stays on while it plays.
static void stayAwake(bool on) {
#ifdef __APPLE__
	mac::stayAwake(on);
#else  // asked again every 50 seconds, by the tool that knows each desktop
	static double at = -1e9;
	if (!on || system::getTime() - at < 50.0) return;
	at = system::getTime();
	std::thread([] { if (std::system("xdg-screensaver reset >/dev/null 2>&1")) {} }).detach();
#endif
}
/// The files said on the command line, before the window: on macOS GLFW goes to the bundle's folder.
static void absolute(std::string& p) { if (!p.empty() && p[0] != '/') p = system::getAbsolute(p); }
#endif

struct Options {
	std::vector<std::string> guests;
	std::string rec, session, user, capture, wav, view, say;
	double bench = 0.0, after = 6.0;
	int threads = -1, quantum = -1, gen = 0, block = 256;
	bool silent = false, mute = false, noMidi = false, play = false, rackAuto = false, fresh = false, gallery = false, welcome = false;
	uint64_t seed = 0;
	int hard = 0, bars = 2;
	int deck = 0, w = 0, h = 0;
	bool undo = false;  // --undo: tryUndo
	int links = -1;  // --liens N: a link made, dosed, cut, undone, then the page left on tab N
	bool ice = false;  // --gel: a machine frozen, thawed, the last bars saved
	bool arrangement = false;  // --arrangement: a few moves kept, played back, compared
	bool seve = false;  // --seve: every tool of the page SÈVE tried and checked, then the page left open
	std::string robot;  // --robot F: a script of gestures (Robot.cpp)
	std::string door;   // --porte NAME: the door open whatever the settings say (Porte.cpp)
	int xl = -1;  // --xl N: the XL's page tried in mode N, with a mouse of its own
	float scale = 0.f;
	std::string machine;
};

/// --invite Turing:Chant, as the menu does.
static void guests(const Options& o) {
	host::Host& h = host::get();
	for (const std::string& g : o.guests) {
		const size_t c = g.find(':');
		h.refresh();
		int64_t host = -1;
		for (host::Item& i : h.items)
			if (c != std::string::npos && i.m->model->slug == g.substr(c + 1)) host = i.id;
		h.addGuest(g.substr(0, c), host);
	}
}

/// --banc: the session played with no window and no card, as fast as it goes.
static int bench(const Options& o) {
	host::Host& h = host::get();
	engine::Engine* e = APP->engine;
	e->setSampleRate(48000.f);
	engine::Module* core = nullptr;
	for (int64_t id : e->getModuleIds())
		if (appcore::isCore(e->getModule(id))) { core = e->getModule(id); break; }
	std::vector<float> l(o.block), r(o.block), all;
	auto play = [&](double sec, std::vector<double>* t) {
		for (int64_t n = int64_t(sec * 48000.0 / o.block); n > 0; n--) {
			appeng::Out out;
			out.mainL = l.data(), out.mainR = r.data();
			const double t0 = system::getTime();
			appeng::render(e, o.block, core, out);
			if (t) t->push_back((system::getTime() - t0) * 48000.0 / o.block);
			if (n % 8 == 0) APP->window->step();  // the machines' services live in their widgets
			if (t && !o.wav.empty())
				for (int k = 0; k < o.block; k++) all.push_back(l[k]), all.push_back(r[k]);
		}
	};
	settings::frameRateLimit = h.fps = 0.f;
	h.rec->next = h.rewind, h.rewind->next = &appeng::Arrangement::get(), appeng::setListener(h.rec);
	play(1.0, nullptr);
	guests(o);
	if (o.gen > 0) {  // faders up, a pattern asked of every machine
		h.refresh();
		for (host::Item& i : h.items) {
			if (i.ch.level >= 0) e->setParamValue(core, i.ch.level, 0.7f), e->setParamValue(core, i.ch.mute, 0.f);
			if (auto* inst = dynamic_cast<Instrument*>(i.m))
				if (inst->rackGenHas()) inst->rackGen(uint32_t(o.gen), -1, 1.f, "banc");
		}
	}
	core::Registry::get().transport.askRun(true);
	play(2.0, nullptr);
	std::vector<double> t;
	if (!o.rec.empty()) {  // every machine and the master, two bars
		h.refresh();
		for (host::Item& i : h.items)
			if (o.machine.empty() ? i.sounds || i.core : i.m->model->slug == o.machine) h.armed.insert(i.id);
		h.recOpt.folder = o.rec, h.recOpt.bars = o.bars, h.recOpt.float32 = o.seed != 0, h.recOpt.onBar = true;
		h.record();
	}
	play(o.bench, &t);
	if (!o.rec.empty())
		std::printf("enregistreur : état %d, %.4f s, %d mesures, perdus %u, bpm %.3f\n", int(h.rec->state()), h.rec->seconds(), h.rec->barsDone(), h.rec->lost(), core::Registry::get().transport.bpm.load());
	std::vector<double> s = t;
	std::sort(s.begin(), s.end());
	double mean = 0.0;
	for (double x : t) mean += x / t.size();
	float peak = 0.f;
	double sum = 0.0;
	for (float v : all) peak = std::max(peak, std::fabs(v)), sum += double(v) * v;
	std::printf("fils %d  bloc %d  tampon %d : moyenne %.1f %%  99 %% sous %.1f %%  pire %.1f %%  tardifs %u\n", appeng::meter().threads.load(), appeng::settings().quantum.load(),
	            o.block, mean * 100, s[s.size() * 99 / 100] * 100, s.back() * 100, appeng::meter().late.load());
	if (!all.empty()) {
		uint64_t hash = 1469598103934665603ull;
		for (size_t i = 0; i < all.size() * 4; i++) hash = (hash ^ reinterpret_cast<uint8_t*>(all.data())[i]) * 1099511628211ull;
		std::printf("crête %.3f V  efficace %.3f V  empreinte %016llx\n", peak, std::sqrt(sum / all.size()), (unsigned long long) hash);
		if (FILE* f = std::fopen(o.wav.c_str(), "wb")) std::fwrite(all.data(), 4, all.size(), f), std::fclose(f);
	}
	h.refresh();
	for (host::Item& i : h.items) {
		if (i.aux) std::printf("  invité %s chez %s\n", i.name.c_str(), i.guestOf.empty() ? "personne" : i.guestOf.c_str());
		if (auto* inst = dynamic_cast<Instrument*>(i.m)) {
			const char* mod = inst->guestFeed.feeder();
			host::Item* w = h.find(inst->noteLink.ownerId());
			if (mod || w) std::printf("  %s reçoit : MOD %s, notes %s\n", i.name.c_str(), mod ? mod : "-", w ? w->name.c_str() : "-");
		}
	}
	for (int64_t id : e->getModuleIds()) {
		engine::Module* m = e->getModule(id);
		if (auto* sl = appeng::slotOf(m)) std::printf("  %-10s %5.1f %%  crête %.2f V\n", m->model->slug.c_str(), sl->load * 100, std::max(sl->peakL.load(), sl->peakR.load()));
	}
	std::fflush(stdout);
	return 0;
}

/// --xl N: a control and a macro learn from the mouse (knobs looked for all over
/// the machine shown), then the macro moves what it learnt. One call a frame.
static int moved(const host::Item& i, const std::vector<float>& before) {
	int k = 0;
	while (k + 1 < int(before.size()) && before[k] == i.m->params[k].getValue()) k++;
	return k;
}
static bool tryXl(int mode) {
	host::Host& h = host::get();
	static int frame = 0, phase = 0, spot = 480;  // from the row of the knobs
	static std::vector<float> before;
	if (!h.core) return false;
	engine::Module* c = h.core->m;
	widget::EventState* ev = APP->event;
	const auto done = [&] { return phase == 1 ? appcore::xl(c).learnt > 0 : !appcore::macro(c, 0).targets.empty(); };
	switch (phase) {
		case 0:
			appcore::xlMode(c, mode), appcore::xlLearn(c, true), appcore::xlPick(c, 9), phase = 1, frame = 0;
			return false;
		case 1: case 2: {
			if (done()) {
				std::printf("xl : %s apprend au point %d : %s\n", phase == 1 ? "un contrôle" : "la macro", spot, h.noticeText.c_str());
				if (phase == 1) appcore::macroLearn(c, 0), phase = 2, frame = 0, spot = std::max(0, spot - 1);
				else appcore::macroLearn(c, -1), phase = 3, frame = 0;
				return false;
			}
			const math::Rect r = APP->scene->rackScroll->box;
			const math::Vec p = r.pos.plus(math::Vec((spot % 40 + 0.5f) / 40.f * r.size.x, (spot / 40 + 0.5f) / 16.f * r.size.y));
			switch (frame++) {
				case 1:
					for (widget::Widget* w : APP->scene->children)
						if (dynamic_cast<ui::MenuOverlay*>(w)) w->requestDelete();
					break;
				case 3: ev->handleHover(p, math::Vec()), ev->handleButton(p, GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS, 0); break;
				case 4: case 5: case 6: ev->handleHover(p.minus(math::Vec(0, 10.f * (frame - 4))), math::Vec(0, -10)); break;
				case 9: ev->handleButton(p.minus(math::Vec(0, 30)), GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE, 0); break;
				case 13: frame = 0; if (++spot >= 640) { std::printf("xl : rien appris\n"), phase = 5; } break;
			}
			return false;
		}
		case 3: {
			const appcore::Macro m = appcore::macro(c, 0);
			std::printf("macro 1 : %s\n", m.targets.empty() ? "?" : m.targets[0].text.c_str());
			for (host::Item& i : h.items) if (!i.core && i.mw->visible) for (int k = 0; k < int(i.m->params.size()); k++) before.push_back(i.m->params[k].getValue());
			appcore::macroValue(c, 0, 0.5f), appcore::macroValue(c, 0, 1.f), appcore::macroName(c, 0, "TENSION"), phase = 4, frame = 0;
			return false;
		}
		case 4:
			if (++frame == 20) for (host::Item& i : h.items) if (!i.core && i.mw->visible) std::printf("macro : après 20 images, valeur %.2f, cible %.4f\n", appcore::macro(c, 0).value, i.m->params[moved(i, before)].getValue());
			if (frame < 90) return false;
			{
				size_t at = 0;
				for (host::Item& i : h.items) if (!i.core && i.mw->visible) for (int k = 0; k < int(i.m->params.size()); k++, at++)
					if (at < before.size() && before[at] != i.m->params[k].getValue()) std::printf("macro à 100 %% : %s %s %.3f -> %.3f\n", i.name.c_str(), i.m->getParamQuantity(k)->name.c_str(), before[at], i.m->params[k].getValue());
				const appcore::Xl x = appcore::xl(c);
				std::printf("xl : mode %s, %d appris, contrôle Mid2 = %s, macro « %s »\n", appcore::xlModeName(x.mode), x.learnt, appcore::xlCell(c, 9, "").text.c_str(), appcore::macro(c, 0).name.c_str());
			}
			{
				const std::string f = asset::user("Sessions/essai.vcv");
				system::createDirectories(system::getDirectory(f)), APP->patch->save(f), h.open(f), h.refresh();
				std::printf("session : ouverte %s, chemin %s\n", h.sessionName().c_str(), system::getFilename(APP->patch->path).c_str());
				const int bpm = appcore::coreParams().bpm;
				h.core->m->params[bpm].setValue(151.f), h.autoSave(), h.core->m->params[bpm].setValue(99.f);
				APP->patch->load(f), APP->patch->path = f, h.refresh();
				std::printf("session : tempo relu %.1f (attendu 151), %d copies\n", h.core->m->params[bpm].getValue(), int(h.copies().size()));
			}
			std::fflush(stdout), phase = 5;
			return true;
	}
	return true;
}

/// --gel: with --jouer and a session. A machine that sounds is frozen for a bar, compared with itself, thawed.
static void tryIce(double at) {
	host::Host& h = host::get();
	static int phase = 0;
	static int64_t id = -1;
	static float load = 0.f;
	static double since = 0.0;
	host::Item* i = h.find(id);
	auto say = [&](const char* s) {
		appeng::Slot* k = appeng::slotOf(i->m);
		const appeng::Frozen* f = h.ice(id);
		std::printf("gel : %s : %s, état %d, calcul %.2f %%, crête %.3f V\n", i->name.c_str(), s, f ? f->state.load() : -1, k->load.load() * 100.f, k->peakL.load()), std::fflush(stdout);
	};
	switch (phase) {
		case 0:
			if (at < 5.0) return;
			for (host::Item& k : h.items) {
				appeng::Slot* s = k.sounds && !k.core ? appeng::slotOf(k.m) : nullptr;
				if (s && s->peakL.load() > 0.05f && s->load.load() > load) load = s->load.load(), id = k.id;
			}
			if (id < 0) return void((std::printf("gel : aucune machine ne sonne\n"), phase = 9));
			i = h.find(id), say("avant"), h.freeze(id, 1), phase = 1, since = at;
			break;
		case 1:
			if (h.ice(id) && h.ice(id)->state == appeng::Frozen::PLAY && at - since > 6.0) say("gelée"), std::printf("gel : écart à la mesure %.2f échantillons\n", h.ice(id)->drift.load()), h.thaw(id), phase = 2, since = at;
			else if (at - since > 12.0) say("PAS GELÉE   <<< FAUX"), phase = 2, since = at;
			break;
		case 2:
			if (at - since < 2.0) return;
			say("dégelée");
			std::printf("rattrapage : %d mesures, %.1f s, %d Mo\n", h.rewind->bars(), h.rewind->seconds(), int(h.rewind->memory() >> 20));
			h.rewindSave(2, 0.0), phase = 3;
			break;
		case 3:
			if (h.caught.empty()) return;
			for (auto& f : h.caught) std::printf("rattrapage : %s, %d octets\n", system::getFilename(f).c_str(), int(system::getFileSize(f)));
			std::fflush(stdout), phase = 9;
			break;
	}
}

/// --undo: each machine alone, with the Push. Two encoders turned; one press of Undo gives back
/// one of them, a second the other. Said by the params the turns move.
static bool undone = false;
static bool undoOver = false;  // tryUndo went through its list
static void tryUndo() {
	host::Host& h = host::get();
	static std::vector<std::string> names;
	static size_t at = 0;
	static int phase = 0, wait = 0, good = 0, mute = 0, button = 0, wrong = 0, first = 0, second = 0, edge = 0;
	static std::string seen[3];
	static Module* m = nullptr;
	auto* push = h.core ? dynamic_cast<VirtualPushHost*>(h.core->m) : nullptr;
	if (!push || phase < 0 || wait-- > 0) return;
	static bool byData = false;  // its settings are not params: what it saves is compared
	auto params = [&]() {
		std::string v;
		if (byData) {
			json_t* j = m->toJson();
			char* t = json_dumps(j, JSON_SORT_KEYS);
			v = t, free(t), json_decref(j);
			const size_t at = v.find("\"brume 3 ");  // its first line: the page shown, the last control touched
			if (at != std::string::npos) v.erase(at, v.find("\\n", at) - at);
		}
		else for (auto& q : m->params) v += string::f("%g ", q.getValue());
		return v;
	};
	auto tap = [&](push::PushEvent d, push::PushEvent u) { push->virtualEvent(d), push->virtualEvent(u); };
	auto undo = [&]() { tap(push::PushEvent::buttonPress(push::Button::Undo, true), push::PushEvent::buttonPress(push::Button::Undo, false)); };
	auto turn = [&](int e) {
		const push::Encoder en = push::Encoder(int(push::Encoder::E1) + e);
		push->virtualEvent(push::PushEvent::encoderTouch(en, true));
		for (int k = 0; k < 3; k++) push->virtualEvent(push::PushEvent::encoderTurn(en, 1));
		push->virtualEvent(push::PushEvent::encoderTouch(en, false));
	};
	auto next = [&]() { at++, phase = 1, wait = 5; };
	auto drop = [&]() { std::vector<app::ModuleWidget*> v; for (host::Item& i : h.items) if (!i.core) v.push_back(i.mw); for (auto* w : v) w->removeAction(); h.refresh(); };
	switch (phase) {
		case 0:
			drop();
			for (auto* k : plugin::plugins[0]->models) if (!host::isAux(k->slug)) names.push_back(k->slug);
			if (const char* part = std::getenv("SYLVE_UNDO_PART")) {  // "0/2": one machine of two, for two runs at once
				int p = 0, n = 1;
				if (std::sscanf(part, "%d/%d", &p, &n) == 2 && n > 0) {
					std::vector<std::string> v;
					for (size_t i = 0; i < names.size(); i++) if (int(i % n) == p) v.push_back(names[i]);
					names = v;
				}
			}
			phase = 1, wait = 5;
			break;
		case 1:
			drop();
			if (at >= names.size()) undoOver = true;
			if (at >= names.size()) return void((std::printf("undo : fini, %d machines justes (%d essayées en butée), %d sans réglage à l'encoder 1-8, %d fausses\n", good, edge, mute, wrong), std::fflush(stdout), phase = -1, undone = true));
			m = h.add(names[at]), h.refresh();
			if (!dynamic_cast<Instrument*>(m)) return next();
			phase = 2, button = 0, wait = 20;
			break;
		case 2:  // the Push to it: its button of the upper row
			if (static_cast<Instrument*>(m)->focused.load()) return void((phase = 3, first = 0, byData = false, wait = 40));
			if (button >= 8) return void((std::printf("undo : %s jamais au Push\n", names[at].c_str()), std::fflush(stdout), mute++, next()));
			tap(push::PushEvent::upperButton(button, true), push::PushEvent::upperButton(button, false)), button++, wait = 10;
			break;
		case 3: seen[0] = params(), turn(first), second = first + 1, phase = 4, wait = 30; break;
		case 4:
			seen[1] = params();
			if (seen[0] == seen[1] && first < 6) return void((first++, phase = 3));
			turn(second), phase = 5, wait = 30;
			break;
		case 5:
			seen[2] = params();
			if (seen[0] == seen[1] || seen[1] == seen[2]) {
				if (seen[0] != seen[1] && second < 7) return void((undo(), second++, phase = 4, wait = 30));
				if (!byData) return void((byData = true, first = 0, phase = 3, wait = 30));
				return void((std::printf("undo : %s : ces encodeurs ne bougent pas deux réglages\n", names[at].c_str()), std::fflush(stdout), mute++, next()));
			}
			undo(), phase = 6, wait = 30;
			break;
		case 6: {
			const std::string one = params();
			if (one != seen[1]) std::printf("undo : %s : un appui %s   <<< FAUX\n", names[at].c_str(), one == seen[2] ? "ne rend rien" : one == seen[0] ? "rend les deux" : "rend autre chose");
			if (one != seen[1]) {
				size_t k = 0;
				while (k < one.size() && k < seen[1].size() && one[k] == seen[1][k]) k++;
				k = k > 60 ? k - 60 : 0;
				std::printf("  attendu ...%s\n  obtenu  ...%s\n", seen[1].substr(k, 130).c_str(), one.substr(k, 130).c_str());
			}
			if (one != seen[1]) return void((std::fflush(stdout), wrong++, next()));
			undo(), phase = 7, wait = 30;
			break;
		}
		case 7:
			if (params() != seen[0]) wrong++, std::printf("undo : %s : le second appui ne rend pas le premier geste   <<< FAUX\n", names[at].c_str());
			else good++;
			for (int k = 0; k < 60; k++) push->virtualEvent(push::PushEvent::encoderTurn(push::Encoder(int(push::Encoder::E1) + first), 8));
			std::fflush(stdout), phase = 8, wait = 90;
			break;
		case 8: seen[0] = params(), turn(first), phase = 9, wait = 90; break;  // at its end: the turn moves nothing
		case 9:
			if (params() != seen[0]) return next();  // no end to it
			undo(), phase = 10, wait = 30;
			break;
		case 10:
			if (params() == seen[0]) wrong++, std::printf("undo : %s : en butée (encodeur %d), un appui vide   <<< FAUX\n", names[at].c_str(), first + 1);
			else edge++;
			std::fflush(stdout), next();
			break;
	}
}

/// --dur N: actions at random while it plays (a crash finder). Every line of
/// the log says what was asked, before it is done.
static void shake(std::mt19937& g, const Options& o) {
	host::Host& h = host::get();
	auto r = [&](int n) { return int(g() % uint32_t(n)); };
	if (h.items.empty()) return;
	host::Item& i = h.items[r(int(h.items.size()))];
	const int what = r(42);
	INFO("dur : %d sur %s", what, i.name.c_str());
	const std::string file = asset::user("Sessions/dur.vcv");
	switch (what) {
		case 0: case 1: shell::select(i.id); break;
		case 2: shell::page(r(6) - 1); break;
		case 3: shell::rackView(r(2)); break;
		case 4: case 5:
			if (h.items.size() < 16) {
				auto& m = plugin::plugins[0]->models;
				auto it = m.begin();
				std::advance(it, r(int(m.size())));
				if (host::isAux((*it)->slug) && r(4)) h.addGuest((*it)->slug, i.id);
				else h.add((*it)->slug);
			}
			break;
		case 6: if (!i.core && h.items.size() > 5) i.mw->removeAction(); break;
		case 7: i.mw->bypassAction(!i.m->isBypassed()); break;
		case 8: appeng::settings().quantum = 16 << r(3); break;
		case 9: appeng::settings().threads = r(8); break;
		case 10: h.saveSound(i, "dur"); break;
		case 11: { auto v = h.sounds(i); if (!v.empty()) h.loadSound(i, v[r(int(v.size()))]); break; }
		case 12: if (APP->history->canUndo()) APP->history->undo(); break;
		case 13: if (APP->history->canRedo()) APP->history->redo(); break;
		case 14: i.mw->randomizeAction(); break;
		case 15: core::Registry::get().transport.askRun(r(4) > 0); break;
		case 16: if (h.rec->state() == appeng::Recorder::IDLE) h.recordOnly(i.id); else h.rec->stopNow(); break;
		case 17: if (r(4) == 0) { system::createDirectories(asset::user("Sessions")); APP->patch->save(file); } break;
		case 18: if (r(6) == 0 && system::exists(file)) h.open(file); break;
		case 19: if (auto* inst = dynamic_cast<Instrument*>(i.m)) if (inst->rackGenHas()) inst->rackGen(g(), -1, 1.f, "dur"); break;
		case 31: if (h.ice(i.id)) h.thaw(i.id); else h.freeze(i.id, 1 << r(3)); break;
		case 32: h.rewindSave(r(5), 5.0); break;
		case 33: h.rewindAll = r(2); if (!r(6)) h.rewind->minutes = r(3); break;
		case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30: shell::linksShake(r(1 << 20), r(1 << 20), r(1 << 20)); break;
		case 34: case 35: case 36: case 37: shell::arrangementShake(r(1 << 20), r(1 << 20), r(1 << 20)); break;
		case 38: case 39: case 40: case 41: shell::seveShake(r(1 << 20), r(1 << 20), r(1 << 20)); break;
		case 20: case 21: case 22: {  // the XL's page
			if (!h.core) break;
			engine::Module* c = h.core->m;
			const int n = r(8), k = r(48);
			switch (r(9)) {
				case 0: appcore::xlMode(c, n); break;
				case 1: appcore::xlPlane(c, r(2)), appcore::xlPair(c, r(2)); break;
				case 2: appcore::xlBank(c, r(2)); break;
				case 3: case 4: appcore::xlLearn(c, true), appcore::xlPick(c, k), appcore::xlTake(c, i.m, r(std::max(1, int(i.m->params.size())))); break;
				case 5: appcore::xlForget(c, k), appcore::xlLearn(c, false); if (!r(5)) appcore::xlForgetAll(c); break;
				case 6: case 7: appcore::macroLearn(c, r(9) - 1), appcore::macroTake(c, n, i.m, r(std::max(1, int(i.m->params.size())))); break;
				case 8: for (int j = 0; j < 8; j++) appcore::macroValue(c, j, r(101) / 100.f); appcore::macroDepth(c, n, r(8), r(3) - 1.f); break;
			}
			break;
		}
	}
}

/// Six seconds to leave by itself, no more.
static void letGo(bool test) {
	static bool said = false;
#ifdef _WIN32
	if (!test && !said) said = true, std::thread([] { system::sleep(6.0), TerminateProcess(GetCurrentProcess(), 0); }).detach();
#else
	if (!test && !said) said = true, std::thread([] { system::sleep(6.0), _exit(0); }).detach();
#endif
}

static int run(int argc, char** argv) {
	Options o;
	for (int i = 1; i < argc; i++) {
		const std::string a = argv[i];
		auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
		if (a == "--banc") o.bench = std::atof(next().c_str());
		else if (a == "--fils") o.threads = std::atoi(next().c_str());
		else if (a == "--bloc") o.quantum = std::atoi(next().c_str());
		else if (a == "--tampon") o.block = std::atoi(next().c_str());
		else if (a == "--gen") o.gen = std::atoi(next().c_str());
		else if (a == "--brut") o.wav = next();
		else if (a == "--donnees") o.user = next();
		else if (a == "--capture") o.capture = next();
		else if (a == "--apres") o.after = std::atof(next().c_str());
		else if (a == "--machine") o.machine = next();
		else if (a == "--arrangement") o.arrangement = true;
		else if (a == "--seve") o.seve = true;
		else if (a == "--liens") o.links = std::atoi(next().c_str());
		else if (a == "--gel") o.ice = true;
		else if (a == "--robot") o.robot = next();
		else if (a == "--porte") o.door = next();
		else if (a == "--undo") o.undo = true;
		else if (a == "--xl") o.xl = std::atoi(next().c_str());
		else if (a == "--page") o.deck = std::atoi(next().c_str());
		else if (a == "--taille") std::sscanf(next().c_str(), "%dx%d", &o.w, &o.h);
		else if (a == "--echelle") o.scale = std::atof(next().c_str());
		else if (a == "--enregistrer") o.rec = next();
		else if (a == "--invite") o.guests.push_back(next());  // Turing:Chant
		else if (a == "--graine") o.seed = std::strtoull(next().c_str(), nullptr, 10);
		else if (a == "--mesures") o.bars = std::atoi(next().c_str());
		else if (a == "--dur") o.hard = std::atoi(next().c_str());
		else if (a == "--rack") o.rackAuto = true;
		else if (a == "--ajouter") o.gallery = true;
		else if (a == "--accueil") o.welcome = true;  // as the very first time
		else if (a == "--silence") o.silent = true;  // a card, at volume zero
		else if (a == "--muet") o.mute = true;
		else if (a == "--sans-midi") o.noMidi = true;
		else if (a == "--jouer") o.play = true;
		else if (a == "--neuve") o.fresh = true;
		else o.session = a;
	}
	const bool test = o.bench > 0.0 || !o.capture.empty() || !o.robot.empty();
	if (!test) {
#ifdef _WIN32
		CreateMutexW(nullptr, TRUE, L"SylveApp");
		if (GetLastError() == ERROR_ALREADY_EXISTS) {
			osdialog_message(OSDIALOG_INFO, OSDIALOG_OK, "Sylve is already open.");
			return 1;
		}
#else
		// a lock that goes with the process, however it ends: the file is never closed here
		const int f = ::open(porte::place("sylve.lock").c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
		if (f >= 0 && ::flock(f, LOCK_EX | LOCK_NB) != 0 && errno == EWOULDBLOCK) {
			osdialog_message(OSDIALOG_INFO, OSDIALOG_OK, "Sylve is already open.");
			return 1;
		}
#endif
	}
	if (o.bench > 0.0 || !o.robot.empty()) o.mute = o.noMidi = true;
	system::init();
	system::resetFpuFlags();
	if (o.user.empty()) {
		const std::string local = host::localAppData();
		o.user = system::join(local.empty() ? "." : local, "Sylve");
	}
#ifndef _WIN32
	for (std::string* p : {&o.user, &o.rec, &o.capture, &o.wav, &o.robot, &o.session}) absolute(*p);
#ifndef __APPLE__  // (macOS: asset.cpp asks the bundle)
	char exe[PATH_MAX];
	if (const ssize_t n = ::readlink("/proc/self/exe", exe, sizeof(exe)); n > 0 && n < ssize_t(sizeof(exe)))
		asset::systemDir = system::getDirectory(std::string(exe, size_t(n)));  // Rack takes the folder it is opened from
#endif
#endif
	system::createDirectories(o.user);
	{  // sessions and settings go there: said now rather than when a set is lost
		const std::string p = system::join(o.user, "write.tmp");
		FILE* f = std::fopen(p.c_str(), "w");
		if (f) std::fclose(f), system::remove(p);
		else if (test) std::printf("%s: not writable\n", o.user.c_str());
#ifdef _WIN32
		else if (!osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK_CANCEL, ("Sylve cannot write in its folder:\n" + o.user + "\n\nNothing would be saved: no session, no setting. The disk may be full, or an antivirus may protect the folder (in Windows Security: Ransomware protection, Allow an app).\n\nOK opens Sylve anyway.").c_str()))
#else
		else if (!osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK_CANCEL, ("Sylve cannot write in its folder:\n" + o.user + "\n\nNothing would be saved: no session, no setting. The disk may be full, or the folder may belong to another account.\n\nOK opens Sylve anyway.").c_str()))
#endif
			return 1;
	}
	asset::userDir = o.user;
	asset::init();
	logger::logPath = asset::user("log.txt");
	logger::init();
	random::init();
#ifdef _WIN32
	AddVectoredExceptionHandler(1, faulted);
	SetUnhandledExceptionFilter(crashed);
#else
	signal(SIGBUS, fatal);
	signal(SIGPIPE, SIG_IGN);  // a caller of the door gone before its answer
#endif
	for (int s : {SIGABRT, SIGFPE, SIGILL, SIGSEGV, SIGTERM}) signal(s, fatal);
	INFO("Sylve, data: %s", asset::userDir.c_str());
	string::init();
	settings::init();
	settings::frameRateLimit = 40.f;
	settings::cpuMeter = false;
	settings::showTipsOnLaunch = false;
	settings::autoCheckUpdates = false;
	try { settings::load(); }
	catch (Exception& e) { WARN("Settings cannot be read: %s", e.what()); }
	settings::language = "en";  // after them: Sylve is in English, an old file still said "fr" and Rack's own menus followed it
	if (!system::exists(asset::user("settings.json"))) settings::windowSize = Vec(1500, 880), settings::windowMaximized = !test;
	if (o.w > 0) settings::windowSize = Vec(o.w, o.h), settings::windowMaximized = false;
	settings::autosaveInterval = 0.f;  // the shell does it
	if (!system::isDirectory(asset::system("res")) || !system::isDirectory(asset::system("machines"))) {
#ifdef _WIN32
		const std::string here = string::lowercase(asset::system(""));
		const bool zip = here.find(".zip") != std::string::npos || here.find("\\temp\\") != std::string::npos || here.find("/temp/") != std::string::npos;
		osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, zip ? "Sylve was opened from inside its zip file.\n\nRight click the zip, choose “Extract all…”, then open Sylve.exe in the folder it makes."
		                                                  : "The folders “res” and “machines” must be next to Sylve.exe. If you moved Sylve.exe alone, put it back in its folder; else extract the zip again.");
#elif defined __APPLE__
		osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, "The folders “res” and “machines” are missing from Sylve.app. Extract the zip again.");
#else
		osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, "The folders “res” and “machines” must be next to the program Sylve. If you moved it alone, put it back in its folder; else extract the archive again.");
#endif
		return 1;
	}
	host::Host& h = host::get();

	// The banks, sets and wavetables kept with VCV Rack: a copy, once. Rack's are only read.
	const std::string local = host::localAppData();
	const std::string mine = asset::user("PushRack"), theirs = system::join(local.empty() ? "." : local, "Rack2/PushRack");
	if (!system::isDirectory(mine) && system::isDirectory(theirs)) {
		INFO("Copy of VCV Rack's banks");
		try { system::copy(theirs, mine); }
		catch (Exception& e) { WARN("Copy of the banks: %s", e.what()); }
	}

	audio::init();
	midi::init();
	if (!o.mute && !settings::headless) rtaudioInit();
	if (!o.noMidi && !settings::headless) rtmidiInit();
	keyboard::init();
	gamepad::init();
	midiloopback::init();
	plugin::init();
	if (!settings::headless) {
		ui::init();
#ifdef __APPLE__
		const std::string from = system::getWorkingDirectory();
		window::init();  // it goes to the bundle's folder (GLFW)
		system::setWorkingDirectory(from);
		if (argc < 2 && !asset::bundlePath.empty()) o.session = mac::opened();  // (with arguments, macOS takes them for files)
#else
		window::init();
#endif
	}
	contextSet(new Context);
	APP->midiLoopbackContext = new midiloopback::Context;
	host::installTap();
	APP->engine = new engine::Engine;
	APP->history = new history::State;
	APP->event = new widget::EventState;
	APP->engine->setSampleRate(48000.f);  // until a card says otherwise
	h.rec = new appeng::Recorder;
	h.rewind = new appeng::Rewind;
	APP->scene = shell::create();
	APP->event->rootWidget = APP->scene;
	APP->patch = new patch::Manager;
	if (!settings::headless) APP->window = new window::Window;
	if (o.threads >= 0) appeng::settings().threads = o.threads;
	if (o.quantum > 0) appeng::settings().quantum = o.quantum;

	// The session. One that brought the application down twice in a row is put aside.
	const std::string flag = asset::user("chargement.txt"), autosave = asset::user("autosave");
	if (o.seed) random::local().seed(o.seed, o.seed ^ 0x9E3779B97F4A7C15ull);  // the same chance twice (one thread)
	std::string refused;
	if (!o.session.empty()) {
		h.keepLast();  // it goes when the file opens
		h.open(o.session), h.refresh();
		if (h.items.empty()) refused = h.noticeText;
	}
	if (!h.items.empty()) {}
	else if (o.fresh) h.newSession();
	else if (system::exists(system::join(autosave, "patch.json"))) {
		auto setAside = [&]() {
			std::string aside = asset::user("session_set_aside");
			for (int k = 2; system::exists(aside); ++k) aside = asset::user("session_set_aside_" + std::to_string(k));
			if (!system::rename(autosave, aside)) throw Exception("Cannot protect the last session in %s", autosave.c_str());
			return aside;
		};
		if (!test && system::exists(flag)) {
			const std::string aside = setAside();
			h.newSession();
			h.notice("The last session crashed the app while loading: set aside in " + aside, true);
		}
		else {
			if (!test) if (FILE* f = std::fopen(flag.c_str(), "w")) std::fclose(f);
			try {
				json_error_t error{};
				json_t* root = core::jsonRead(system::join(autosave, "patch.json"), &error);
				const auto why = h.checkSession(root);
				json_decref(root);
				if (!why.empty()) throw Exception("%s", why.c_str());
				APP->patch->loadAutosave();
				h.notice(APP->patch->path.empty() ? std::string("Last session resumed") : "Session “" + system::getStem(APP->patch->path) + "” resumed");
			}
			catch (const std::exception& e) {
				const std::string aside = setAside();
				h.newSession();
				h.notice("The last session cannot be read, set aside in " + aside + " (" + e.what() + "). The session menu has automatic copies", true);
			}
		}
	}
	else h.newSession();  // the very first time: the welcome is over it
	if (!refused.empty()) h.notice(refused, true);

	int code = 0;
	if (o.welcome) h.firstRun = true, shell::welcome(true);
	if (o.scale > 0.f) h.uiScale = o.scale;
	if (!o.robot.empty()) {
		settings::frameRateLimit = h.fps = 0.f;
		h.rec->next = h.rewind, h.rewind->next = &appeng::Arrangement::get(), appeng::Arrangement::get().next = &control::get(), appeng::setListener(h.rec);
		code = robot::run(o.robot) ? 1 : 0;
	}
	else if (o.bench > 0.0) code = bench(o);
	else {
		h.rec->next = h.rewind, h.rewind->next = &appeng::Arrangement::get(), appeng::Arrangement::get().next = &control::get(), robot::attach(), appeng::setListener(h.rec);
		h.audio = new appeng::AudioIo;
		if (o.silent) h.audio->volume = 0.f;
		h.loadSettings();
		if (o.threads >= 0) appeng::settings().threads = o.threads;
		if (o.quantum > 0) appeng::settings().quantum = o.quantum;
		if (h.firstRun) {
			float dpi = 1.f;
			glfwGetWindowContentScale(APP->window->win, &dpi, nullptr);
			const GLFWvidmode* v = glfwGetVideoMode(glfwGetPrimaryMonitor());
			h.uiScale = std::max(std::round(dpi * 4.f) / 4.f, v && v->width >= 2400 && !test ? 1.25f : 1.f);
		}
		if (o.scale > 0.f) h.uiScale = o.scale;
		if (!test) shell::page(h.deckShut ? -1 : h.deckAt);  // the deck as it was left
		if (!o.mute && h.firstRun) h.audio->autoSelect();
		if (h.firstRun && !test) shell::welcome(true);
		else if (!h.firstRun && !test && h.before != SYLVE_VERSION && !h.noticeBad)
			h.notice("Sylve " SYLVE_VERSION ". New: every machine at an even level, GEN writes longer lines and does not repeat itself, one Duck for all, SOURCE says the words you type; CHANGES.txt has the whole list");
		if (test) {
			shell::page(o.deck), shell::rackView(o.rackAuto), shell::gallery(o.gallery);
			const double t0 = system::getTime();
			bool played = false, chose = false;
			std::mt19937 g(o.hard);
			double shakeAt = t0 + 3.0;
			int done = 0;
			if (o.hard) h.recOpt.folder = asset::user("dur");
			while (system::getTime() - t0 < o.after && !undone && !undoOver && !glfwWindowShouldClose(APP->window->win)) {
				APP->window->step();
				if (!o.door.empty()) porte::step(true, o.door);
				if (!chose && !h.items.empty()) {
					chose = true;
					guests(o), h.refresh();
					for (host::Item& i : h.items)
						if (i.m->model->slug == o.machine) shell::select(i.id);
				}
				if (o.links >= 0 && system::getTime() - t0 > 3.0) {
					static bool over = false;
					if (!over && shell::linksTest()) over = true, shell::linksTab(o.links);
				}
				if (o.ice) tryIce(system::getTime() - t0);
				if (o.undo && system::getTime() - t0 > 3.0) tryUndo();
				if (o.arrangement && system::getTime() - t0 > 3.0) {
					static bool over = false;
					if (!over) over = shell::arrangementTest();
				}
				if (o.seve && system::getTime() - t0 > 3.0) {
					static bool over = false;
					if (!over) over = shell::seveTest();
				}
				if (o.xl >= 0 && system::getTime() - t0 > 3.0) tryXl(o.xl);
				if (o.hard && system::getTime() > shakeAt) shakeAt += 0.15, done++, shake(g, o);
				if (o.play && !played && system::getTime() - t0 > 1.0) played = true, core::Registry::get().transport.askRun(true);
			}
			if (o.hard) std::printf("dur %d : %d actions, %d machines, tardifs %u\n", o.hard, done, int(h.items.size()), appeng::meter().late.load()), std::fflush(stdout);
			INFO("Essai : carte %s / %s, %.0f Hz, tampon %d, %.1f ms, calcul %.1f %% (pire %.1f), tardifs %u, crête %.3f", h.audio->getDriverName().c_str(), h.audio->getDeviceName(h.audio->getDeviceId()).c_str(),
			     h.audio->getSampleRate(), h.audio->getBlockSize(), h.audio->latencyMs(), appeng::meter().average * 100.f, appeng::meter().worst * 100.f, appeng::meter().late.load(), h.audio->peakL.load());
			for (int d : audio::getDriverIds()) {
				audio::Driver* dr = audio::getDriver(d);
				for (int id : dr->getDeviceIds()) INFO("  %s : %s (%d sorties)", dr->getName().c_str(), dr->getDeviceName(id).c_str(), dr->getDeviceNumOutputs(id));
			}
			APP->window->screenshot(o.capture);
		}
		else {
			const double t0 = system::getTime();
			bool safe = false;
			for (;;) {
				if (glfwWindowShouldClose(APP->window->win)) {
					appeng::Export::get().quit();  // return the engine to the audio thread first
					h.waitForGen(true);
					break;
				}
				APP->window->step();
				if (!shell::exporting()) porte::step(h.door || !o.door.empty(), o.door.empty() ? "sylve" : o.door);
				if (!safe && system::getTime() - t0 > 8.0) safe = true, system::remove(flag);
				// Played from the Push, nobody is there for Windows: the screen went off. Told again when F11 changes, GLFW takes its own word back.
				static double heardAt = -1e9;
				static int told = 0;
				if (core::Registry::get().transport.running.load() || h.audio->peakL.load() > 1e-4f) heardAt = system::getTime();
				const bool full = APP->window->isFullScreen();
				if (const int want = (full || system::getTime() - heardAt < 300.0 ? 1 : 0) + (full ? 2 : 0); want != told)
#ifdef _WIN32
					told = want, SetThreadExecutionState(ES_CONTINUOUS | (want ? ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED : 0));
#else
					told = want;
				stayAwake(told != 0);
#endif
			}
			appeng::AudioTracks::get().quit(), appeng::Arrangement::get().layTakes();  // a recording under way is written, and laid on the song
			system::remove(flag);
			glfwHideWindow(APP->window->win);
			h.audio->quiet(true);
			APP->patch->saveAutosave();
			h.autoSave(), h.keepCopy();
			h.saveSettings();
			settings::save();
		}
		porte::close();
		obs::close();
		h.rec->stopNow();
		for (int k = 0; k < 100 && h.rec->state() != appeng::Recorder::IDLE; k++) system::sleep(0.02);
		// Once all is on the disk: a driver or a thread that does not let go must not leave Sylve hung, holding the card and the Push.
		if (h.rec->state() == appeng::Recorder::IDLE) letGo(test);
		h.audio->forget();
		delete h.audio;
		h.audio = nullptr;
	}
	appeng::setListener(nullptr);
	shell::decksClose();
	shell::pagesClose();
	shell::finderClose();
	dj::close();
	keys::close();
	delete h.rec;
	letGo(test);
	delete h.rewind;
	h.rewind = nullptr;
	// The machines go before the window's own pieces: one of these, let go by the mouse, must not look for a machine that is no more.
	h.items.clear(), h.seve = {}, h.core = nullptr;
	delete APP;
	contextSet(nullptr);
	if (!settings::headless) window::destroy(), ui::destroy();
	midi::destroy();
	audio::destroy();
	plugin::destroy();
	settings::destroy();
	logger::destroy();
	return code;
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
	std::vector<std::string> s;
	std::vector<char*> p;
	for (int i = 0; i < argc; i++) s.push_back(string::UTF16toUTF8(argv[i]));
	for (auto& x : s) p.push_back(&x[0]);
	return run(argc, p.data());
}
#else
int main(int argc, char** argv) {
	// The names in a session are in UTF-8, whatever the desktop says: libarchive asks the locale. Numbers stay as they are.
	if (!std::setlocale(LC_CTYPE, "") || std::strcmp(nl_langinfo(CODESET), "UTF-8"))
		for (const char* l : {"C.UTF-8", "en_US.UTF-8", "UTF-8"})
			if (std::setlocale(LC_CTYPE, l)) break;
	std::vector<char*> p;
	for (int i = 0; i < argc; i++)
		if (std::strncmp(argv[i], "-psn_", 5)) p.push_back(argv[i]);  // the Finder of old macOS
	return run(int(p.size()), p.data());
}
#endif
