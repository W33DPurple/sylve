// Plays the real application with a script: its virtual Push, a false Launch Control XL 3, the
// keyboard and the mouse of its window. The engine is rendered here, in blocks of 256, as fast
// as it goes (or paced: "rythme 1"); the window makes a frame every fourth block. One command a line:
//   attendre MS | mesures N          plays; barre N: to the Nth bar line from here (0.5: the middle of this bar)
//   reel MS                          real time given to the workers, the sound going on slowly
//   rythme 0/1                       as fast as it goes, or real time
//   Name | +Name | -Name             a button of the Push tapped, held, let go (Note, Shift, New...)
//   haut I | bas I | scene I         the rows 0-7; "+" and "-" as above; I may be a slug for haut: until it has the Push
//   pad R C [V]                      row 1-8 (1 = bottom), column 1-8; "+" and "-"
//   enc E D                          encoder 1-8 (9 master, 10 tempo, 11 swing) touched, D steps, let go; "+enc E" the finger only
//   tourne E D                       D steps with no finger
//   bande V | +bande | -bande        the strip
//   ecran [NAME] | pads | leds       what the Push shows
//   photo NAME / diff NAME [N]       what every machine saves, kept; what differs since (N lines a machine)
//   attendu ecran|message|leds TEXT  a check; "pas TEXT": must not be there
//   attendu egal NAME | change NAME  nothing (something) differs since photo NAME, the machine shown on the Push
//   son [NAME]                       level of every machine since the last "son": dB, peak, the longest hole
//   attendu son SLUG MIN MAX         the last "son" of a machine, dB
//   wav FILE | wav -                 the master and the machines, float 32, to FILE.raw (FILE.txt: the names)
//   film FILE | film -               the window, 30 images a second of the sound, to FILE through ffmpeg (start it beside wav)
//   marque TEXT                      written beside the wav with its frame
//   ajouter SLUG [HOST] | enlever SLUG | eteindre SLUG | choisir SLUG | geler SLUG BARS | degeler SLUG
//   neuve | ouvrir F | sauver F | auto | quitter     sessions; quitter = what closing the window writes
//   vue liens|arr|seve|rack|machine | page N | touche K [mods] | clic X Y [d] | capture F
//   +touche K | -touche K            the key held, let go (gauche droite haut bas: the arrows)
//   accueil 0/1 | bulle N            the welcome; the Nth hint (1 = the first, 0 = none)
//   gen SLUG STYLE SEED [AMOUNT]     its GEN, as the rack's asks it: a genre by name (HOUSE, DUB...) or its own style by number (-1: as it is)
//   depart                           the session that plays of the welcome
//   lecture 0/1 | bpm V | message | charge | memoire | xl 0/1 | xlmsg HEX... | param SLUG NAME VALUE | valeur SLUG NAME
//   jusqua E TEXT                    encoder E one step at a time until its column says TEXT (up first, then down)
//   onglet T [P]                     tab T (1-8) of Device, page P (1 = the first)
//   balaye R C [P Q]                 every encoder of the page shown (of the pages P to Q of its tab) from end to end while pad R C
//                                    is played (R = 0: it sounds by itself): what does not change the sound, what has no name. Undone.
//   verrous [P Q]                    the same pages: step 1 (pad 8 1, Clip) held, each encoder: locked? given back by Undo?
//   moteurs E N CMD...               N times: a step of encoder E on page 1 of SOURCE, then CMD
//   fois N ... fin                   what is between, N times ($i = 1, 2...)
// Of the door only (Porte.cpp: the application open, its card, its hands), where time is the real one:
//   etat                             the session, the tempo, the machines, their level and their load
//   reglages SLUG [TEXT]             its settings (those whose name has TEXT)
//   gestes [N]                       the last gestures of the Push, and how long ago
//   son [MS]                         listens that long (2 s), then the levels
//   prise FILE [MS]                  the master and the machines, float 32, to FILE.raw (FILE.txt: the names)
//   neuve and ouvrir keep a copy of the session first; rythme, wav, xl, xlmsg, quitter: not there
// A script named *.direct is read as it grows, a line at a time, until "stop" (or 5 minutes without one):
// the application played from another window. Time stands still in between.
#include "Robot.hpp"
#include "Host.hpp"
#include "../ui/Shell.hpp"
#include "../../src/core/GestureLog.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/core/VirtualPush.hpp"
#include <dsp/fft.hpp>
#include <history.hpp>
#include <midi.hpp>
#include <patch.hpp>
#include <windows.h>
#include <psapi.h>
#include <fstream>
#include <functional>
#include <sstream>

using namespace rack;
using push::PushEvent;

namespace robot {
namespace {

/// What the commands say: printed, or the answer of the door.
std::string* answer = nullptr;
__attribute__((format(printf, 1, 2))) void tell(const char* f, ...) {
	va_list a, b;
	va_start(a, f);
	va_copy(b, a);
	if (!answer) std::vprintf(f, a);
	else if (const int n = std::vsnprintf(nullptr, 0, f, b); n > 0) {
		const size_t at = answer->size();
		answer->resize(at + n + 1), std::vsnprintf(&(*answer)[at], n + 1, f, a), answer->resize(at + n);
	}
	va_end(b), va_end(a);
}

/// What every machine gives, at each quantum.
struct Ear : appeng::Listener {
	struct M { double acc = 0, sum = 0; int n = 0; int64_t all = 0; float peak = 0.f; long bad = 0; int hole = 0, worst = 0; std::vector<float> rms; };
	std::map<int64_t, M> m;
	std::vector<int64_t> ids;  // of the wav, in its order
	FILE* raw = nullptr;
	int64_t frames = 0;
	int64_t closeId = -1;  // the machine listened to closely, mono
	std::vector<float> close;
	std::vector<engine::Module*> mods;
	/// The application open: always in the chain of listeners, it hears only while `on`; the interface
	/// touches the rest once `busy` is over. Nothing is allocated here then (Player::ears).
	bool open = false;
	std::atomic<bool> on{false}, busy{false};
	std::vector<float> take;  // "prise": `ids`, two floats each a frame
	size_t taken = 0;
	void quantum(int64_t at, int n) override {
		if (!open) return hear(at, n);
		busy = true;
		if (on) hear(at, n);
		busy = false;
	}
	void hear(int64_t, int n) {
		for (engine::Module* k : mods) {
			appeng::Slot* s = appeng::slotOf(k);
			if (!s) continue;
			M& x = m[k->id];
			if (k->id == closeId) for (int i = 0; i < n && close.size() < close.capacity() + (open ? 0 : 1); i++) close.push_back(s->stereo ? 0.5f * (s->outL[i] + s->outR[i]) : s->outL[i]);
			for (int i = 0; i < n; i++) {
				const float l = s->outL[i], r = s->stereo ? s->outR[i] : l;
				if (!std::isfinite(l) || !std::isfinite(r)) { x.bad++; continue; }
				const double e = 0.5 * (double(l) * l + double(r) * r);
				x.acc += e, x.sum += e, x.all++;
				x.peak = std::max(x.peak, std::max(std::fabs(l), std::fabs(r)));
				if (++x.n >= 480) {
					x.hole = x.acc / x.n < 1e-7 ? x.hole + 1 : 0, x.worst = std::max(x.worst, x.hole);
					x.acc = 0, x.n = 0;
				}
			}
		}
		if (raw || taken < take.size())
			for (int i = 0; i < n; i++) {
				float v[64];
				int c = 0;
				for (int64_t id : ids) {
					engine::Module* k = nullptr;
					for (engine::Module* q : mods) if (q->id == id) k = q;
					appeng::Slot* s = k ? appeng::slotOf(k) : nullptr;
					v[c++] = s ? s->outL[i] : 0.f, v[c++] = s ? (s->stereo ? s->outR[i] : s->outL[i]) : 0.f;
				}
				if (raw) std::fwrite(v, 4, c, raw);
				else for (int q = 0; q < c && taken < take.size(); q++) take[taken++] = v[q];
			}
		frames += n;
	}
};

/// A Launch Control XL 3 as Windows lists it: a main port and a DAW one; it answers the identity request.
struct FakeXl : midi::Driver {
	struct In : midi::InputDevice { std::string getName() override { return "xl"; } } in[2];
	struct Out : midi::OutputDevice {
		FakeXl* xl = nullptr;
		int k = 0;
		std::string getName() override { return "xl"; }
		void sendMessage(const midi::Message& m) override {
			xl->sent++;
			if (m.bytes.size() == 6 && m.bytes[0] == 0xF0 && m.bytes[3] == 0x06) {
				midi::Message r;
				r.bytes = {0xF0, 0x7E, 0x00, 0x06, 0x02, 0x00, 0x20, 0x29, 0x48, 0x01, 0, 0, 0, 1, 0, 0, 0xF7};
				xl->in[k].onMessage(r);
			}
		}
	} out[2];
	bool plugged = false;
	std::atomic<long> sent{0};
	FakeXl() { for (int i = 0; i < 2; i++) out[i].xl = this, out[i].k = i; }
	std::string getName() override { return "robot"; }
	std::vector<int> ids() { return plugged ? std::vector<int>{0, 1} : std::vector<int>{}; }
	std::vector<int> getInputDeviceIds() override { return ids(); }
	std::vector<int> getOutputDeviceIds() override { return ids(); }
	std::string getInputDeviceName(int i) override { return i ? "MIDIIN2 (LCXL3 1) 1" : "LCXL3 1 0"; }
	std::string getOutputDeviceName(int i) override { return i ? "MIDIOUT2 (LCXL3 1) 1" : "LCXL3 1 0"; }
	midi::InputDevice* subscribeInput(int i, midi::Input* p) override { if (!plugged || i < 0 || i > 1) return nullptr; in[i].subscribe(p); return &in[i]; }
	void unsubscribeInput(int i, midi::Input* p) override { if (i >= 0 && i <= 1) in[i].unsubscribe(p); }
	midi::OutputDevice* subscribeOutput(int i, midi::Output* p) override { if (!plugged || i < 0 || i > 1) return nullptr; out[i].subscribe(p); return &out[i]; }
	void unsubscribeOutput(int i, midi::Output* p) override { if (i >= 0 && i <= 1) out[i].unsubscribe(p); }
};

std::string scal(json_t* j) {
	if (!j) return "-";
	if (json_is_string(j)) return json_string_value(j);
	if (json_is_object(j) || json_is_array(j)) return "{}";
	if (json_is_true(j)) return "oui";
	if (json_is_false(j)) return "non";
	return json_is_null(j) ? "null" : string::f("%.5g", json_number_value(j));
}
/// Where two saves differ, in words; a long text by its first token that does.
void differ(json_t* a, json_t* b, const std::string& p, std::vector<std::string>& out, engine::Module* m) {
	if (a && b && json_equal(a, b)) return;
	if (a && b && json_is_object(a) && json_is_object(b)) {
		const char* k;
		json_t* x;
		json_object_foreach(a, k, x) differ(x, json_object_get(b, k), p + "/" + k, out, m);
		json_object_foreach(b, k, x) if (!json_object_get(a, k)) differ(nullptr, x, p + "/" + k, out, m);
		return;
	}
	if (a && b && json_is_array(a) && json_is_array(b)) {
		const size_t n = std::max(json_array_size(a), json_array_size(b));
		for (size_t i = 0; i < n; i++) {
			json_t *x = json_array_get(a, i), *y = json_array_get(b, i);
			if (p == "/params" && x && y) {
				const int id = json_integer_value(json_object_get(x, "id"));
				const double v = json_number_value(json_object_get(x, "value")), w = json_number_value(json_object_get(y, "value"));
				engine::ParamQuantity* q = m ? m->getParamQuantity(id) : nullptr;
				if (std::fabs(v - w) > 1e-6 * std::max(1.0, std::fabs(w))) out.push_back(string::f("[%s] %.4g > %.4g", q ? q->name.c_str() : "?", v, w));
			}
			else differ(x, y, p + "/" + std::to_string(i), out, m);
		}
		return;
	}
	if (a && b && json_is_number(a) && json_is_number(b) && std::fabs(json_number_value(a) - json_number_value(b)) <= 1e-6 * std::max(1.0, std::fabs(json_number_value(b)))) return;
	std::string x = scal(a), y = scal(b);
	if (x.size() > 40 || y.size() > 40) {
		std::istringstream ia(x), ib(y);
		std::vector<std::string> ta, tb;
		for (std::string t; ia >> t;) ta.push_back(t);
		for (std::string t; ib >> t;) tb.push_back(t);
		size_t f = 0, c = 0;
		for (size_t i = std::max(ta.size(), tb.size()); i-- > 0;)
			if (i >= ta.size() || i >= tb.size() || ta[i] != tb[i]) c++, f = i;
		x = f < ta.size() ? ta[f].substr(0, 40) : "-", y = f < tb.size() ? tb[f].substr(0, 40) : "-";
		return void(out.push_back(p + string::f(" mot %d (%d) ", int(f), int(c)) + x + " > " + y));
	}
	out.push_back(p + " " + x + " > " + y);
}

struct Player {
	host::Host& h = host::get();
	engine::Engine* e = APP->engine;
	Ear ear;
	FakeXl* xl = nullptr;
	bool paced = false;
	double clock = 0.0;  // when paced
	int tick = 0, failed = 0, checks = 0, line = 0;
	std::map<std::string, std::map<int64_t, json_t*>> kept;
	std::map<int64_t, std::pair<std::string, Ear::M>> heard;
	std::string marks, rawName;

	engine::Module* coreModule() { return h.core ? h.core->m : nullptr; }
	VirtualPushHost* vp() { return dynamic_cast<VirtualPushHost*>(coreModule()); }
	host::Item* item(const std::string& slug) {
		h.refresh();
		std::string s = slug;
		int nth = 0;  // Foret#2
		if (const size_t c = s.find('#'); c != std::string::npos) nth = std::atoi(s.substr(c + 1).c_str()) - 1, s = s.substr(0, c);
		for (host::Item& i : h.items) if (i.m->model->slug == s && nth-- == 0) return &i;
		return s == "Seve" && h.seve.m ? &h.seve : nullptr;
	}
	host::Item* focused() {
		for (host::Item& i : h.items) if (auto* k = dynamic_cast<Instrument*>(i.m)) if (k->focused.load()) return &i;
		return nullptr;
	}
	void watch() {
		std::vector<engine::Module*> v;
		for (host::Item& i : h.items) if (i.core || i.sounds) v.push_back(i.m);
		if (v == ear.mods) return;
		still();
		ear.mods = v;
		again();
	}
	bool open = false;     // the application open, its sound made by its card
	bool ears = false;     // what is asked listens
	double frameAt = 0.0;  // of the last image, when open
	void still() {
		if (!open) return appeng::setListener(nullptr);
		ear.on = false;
		while (ear.busy) system::sleep(0.0005);
	}
	void again() {
		if (!open) return appeng::setListener(h.rec);
		for (engine::Module* k : ear.mods) if (appeng::slotOf(k)) ear.m[k->id];
		ear.close.reserve(1 << 18);
		ear.on = ears;
	}
	bool closing() { return glfwWindowShouldClose(APP->window->win); }
	// --- the film: an image each 1/30 s of the sound rendered, given raw to ffmpeg
	FILE* reel = nullptr;
	int64_t reelBlocks = 0, reelImages = 0;
	int reelW = 0, reelH = 0;
	std::vector<uint8_t> reelPix;
	void film(const std::string& f) {
		if (reel) pclose(reel), reel = nullptr, tell("  film : %lld images\n", (long long) reelImages);
		if (f == "-" || f.empty()) return;
		glfwGetFramebufferSize(APP->window->win, &reelW, &reelH);
		// the window goes off the screen: Rack reads the real mouse at every frame, so a cursor over it would show its tooltips
		glfwSetWindowPos(APP->window->win, -20000, 0), APP->event->handleLeave();
		reelPix.resize(size_t(reelW) * reelH * 4), reelBlocks = reelImages = 0;
		reel = popen(string::f("ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r 30 -i - -vf vflip -c:v libx264 -preset veryfast -crf 14 -pix_fmt yuv444p \"%s\"", reelW, reelH, f.c_str()).c_str(), "wb");
		check(reel, "film ouvert");
	}
	void image() {
		if (reelImages * 187.5 > reelBlocks++ * 30.0) return;
		reelImages++, APP->window->step(), h.refresh(), watch();
		int w, k;
		glfwGetFramebufferSize(APP->window->win, &w, &k);
		if (w != reelW || k != reelH) return;
		glReadBuffer(GL_FRONT), glReadPixels(0, 0, w, k, GL_RGBA, GL_UNSIGNED_BYTE, reelPix.data());
		std::fwrite(reelPix.data(), 1, reelPix.size(), reel);
	}
	void play(double ms) {
		if (open) {  // the card plays: only the images, at their pace
			const double to = system::getTime() + ms * 1e-3;
			do {
				if (closing()) return;
				if (system::getTime() - frameAt >= 1.0 / std::max(10.f, h.fps)) APP->window->step(), frameAt = system::getTime(), h.refresh(), watch();
				else system::sleep(0.001);
			} while (system::getTime() < to);
			return;
		}
		static float l[256], r[256];
		for (int64_t n = std::max<int64_t>(1, int64_t(ms * 48.0 / 256.0)); n > 0; n--) {
			appeng::Out out;
			out.mainL = l, out.mainR = r;
			appeng::render(e, 256, coreModule(), out);
			if (reel) image();
			else if (++tick % 4 == 0) APP->window->step(), h.refresh(), watch();
			if (paced) {
				const double now = system::getTime();
				clock = std::max(clock + 256.0 / 48000.0, now - 0.05);
				if (clock > now) system::sleep(clock - now);
			}
		}
	}
	void send(const PushEvent& x) { if (auto* p = vp()) p->virtualEvent(x); play(6.0); }
	std::string screen() {
		std::string s;
		if (auto* p = vp()) for (int k = 0; k < 4; k++) s += "   |" + std::string(p->surface().line(k), push::kDisplayWidth) + "|\n";
		return s;
	}
	std::string leds() {
		std::string s;
		auto* p = vp();
		if (!p) return s;
		for (push::Button b : push::kAllButtons) if (int v = int(p->surface().button(b)); v > 1) s += std::string(push::buttonName(b)) + (v == 6 ? "* " : " ");
		return s;
	}
	std::map<int64_t, json_t*> snap() {
		std::map<int64_t, json_t*> v;
		h.refresh();
		for (host::Item& i : h.items) v[i.id] = e->moduleToJson(i.m);
		if (h.seve.m) v[h.seve.id] = e->moduleToJson(h.seve.m);
		return v;
	}
	std::vector<std::string> since(const std::string& name, int64_t id) {
		std::vector<std::string> v;
		host::Item* i = h.find(id);
		engine::Module* m = i ? i->m : h.seve.id == id ? h.seve.m : nullptr;
		if (!m || !kept.count(name) || !kept[name].count(id)) return {"absente"};
		json_t* now = e->moduleToJson(m);
		differ(kept[name][id], now, "", v, m);
		json_decref(now);
		return v;
	}
	void check(bool ok, const std::string& what) {
		checks++;
		if (ok) return void(tell("  bon : %s\n", what.c_str()));
		failed++;
		tell("  FAUX l.%d : %s\n", line, what.c_str());
	}
	static push::Button buttonOf(std::string n) {
		auto flat = [](std::string s) { std::string r; for (char c : s) if (std::isalnum(uint8_t(c))) r += char(std::tolower(c)); return r; };
		if (n == "Oct+") return push::Button::OctaveUp;
		if (n == "Oct-") return push::Button::OctaveDown;
		n = flat(n);
		for (push::Button b : push::kAllButtons) if (flat(push::buttonName(b)) == n) return b;
		return push::Button::None;
	}
	bool focus(const std::string& slug) {
		for (int page = 0; page < 4; page++) {  // eight a page: the one shown, the one before, then the next ones
			for (int k = 0; k < 8; k++) {
				host::Item* i = item(slug);
				auto* inst = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
				if (!inst) return false;
				if (inst->focused.load()) return true;
				send(PushEvent::upperButton(k, true)), send(PushEvent::upperButton(k, false)), play(40);
				if (inst->focused.load()) return true;
			}
			const push::Button b = page ? push::Button::Right : push::Button::Left;
			send(PushEvent::buttonPress(b, true)), send(PushEvent::buttonPress(b, false)), play(40);
		}
		return false;
	}
	void levels(const std::string& name) {
		still();
		auto m = std::move(ear.m);
		ear.m.clear();
		again();
		heard.clear();
		tell("  son %s :", name.c_str());
		for (host::Item& i : h.items) {
			auto k = m.find(i.id);
			if (k == m.end() || !k->second.all) continue;
			heard[i.id] = {i.m->model->slug, k->second};
			const Ear::M& x = k->second;
			tell(" %s %.1f dB (%.1f V%s%s)", i.core ? "MASTER" : i.name.c_str(), db(x), x.peak, x.worst >= 20 ? string::f(", trou %.1f s", x.worst * 0.01).c_str() : "", x.bad ? ", NaN !" : "");
		}
		tell("\n");
	}
	static double db(const Ear::M& x) { return x.all ? 10.0 * std::log10(x.sum / x.all / 25.0 + 1e-12) : -120.0; }  // 0 dB = 5 V rms
	// --- a machine's page, encoder by encoder
	std::string col(int l, int c) {
		std::string s = vp() ? std::string(vp()->surface().line(l) + push::displayColumnOffset(c), push::kDisplayColumnWidth) : "";
		while (!s.empty() && s.back() == ' ') s.pop_back();
		while (!s.empty() && s[0] == ' ') s.erase(0, 1);
		return s;
	}
	/// A note of a third of a second and what is left of it: 4 slices, 24 bands, dB.
	struct Heard { float v[4][24]; float db; bool bad; };
	Heard hear(int row, int c) {
		host::Item* i = focused();
		still(), ear.close.clear(), ear.closeId = i ? i->id : -1, again();
		if (row) { if (auto* p = vp()) p->virtualEvent(PushEvent::padDown(row - 1, c - 1, 100)); play(380); if (auto* p = vp()) p->virtualEvent(PushEvent::padUp(row - 1, c - 1)); play(320); }
		else play(700);
		still(), ear.closeId = -1, again();
		Heard h{};
		static dsp::RealFFT fft(8192);
		alignas(16) static float in[8192], out[16384];
		double sum = 0.0;
		for (float x : ear.close) { if (!std::isfinite(x)) h.bad = true; else sum += double(x) * x; }
		h.db = float(10.0 * std::log10(sum / std::max<size_t>(1, ear.close.size()) / 25.0 + 1e-10));
		for (int k = 0; k < 4; k++) {
			for (int n = 0; n < 8192; n++) {
				const size_t at = size_t(k) * 8192 + n;
				const float x = at < ear.close.size() ? ear.close[at] : 0.f;
				in[n] = (std::isfinite(x) ? x : 0.f) * (0.5f - 0.5f * std::cos(2.f * float(M_PI) * n / 8192.f));
			}
			fft.rfft(in, out);
			for (int b = 0; b < 24; b++) {  // from 30 Hz, two and a half a octave
				const int lo = std::max(2, int(30.f * std::pow(2.f, b * 0.4f) / 5.86f)), hi = std::min(4095, std::max(lo + 1, int(30.f * std::pow(2.f, (b + 1) * 0.4f) / 5.86f)));
				double e = 0.0;
				for (int n = lo; n < hi; n++) e += double(out[2 * n]) * out[2 * n] + double(out[2 * n + 1]) * out[2 * n + 1];
				h.v[k][b] = float(10.0 * std::log10(e / (2048.0 * 2048.0) + 1e-7));  // a sine of 1 V: 0 dB
			}
		}
		return h;
	}
	static float apart(const Heard& a, const Heard& b) {  // dB between them, over the bands heard in one or the other
		float s = 0.f;
		int n = 0;
		float top = -90.f;
		for (int k = 0; k < 4; k++) for (int i = 0; i < 24; i++) top = std::max(top, std::max(a.v[k][i], b.v[k][i]));
		for (int k = 0; k < 4; k++) for (int i = 0; i < 24; i++) {
			const float x = std::max(a.v[k][i], top - 50.f), y = std::max(b.v[k][i], top - 50.f);
			if (std::max(x, y) > top - 48.f) s += std::fabs(x - y), n++;
		}
		return n ? s / n : 0.f;
	}
	void tab(int t, int page) {
		send(PushEvent::buttonPress(push::Button::Note, true)), send(PushEvent::buttonPress(push::Button::Note, false));
		send(PushEvent::buttonPress(push::Button::Device, true)), send(PushEvent::buttonPress(push::Button::Device, false)), play(20);
		send(PushEvent::lowerButton(t - 1, true));
		if (page > 0 && page <= 8) send(PushEvent::sceneButton(page - 1, true)), send(PushEvent::sceneButton(page - 1, false));
		send(PushEvent::lowerButton(t - 1, false)), play(40);
	}
	void turn(int e, int d) {
		send(PushEvent::encoderTouch(push::Encoder(e), true));
		for (int left = std::abs(d); left > 0; left -= 8) send(PushEvent::encoderTurn(push::Encoder(e), (d > 0 ? 1 : -1) * std::min(8, left)));
		send(PushEvent::encoderTouch(push::Encoder(e), false)), play(20);
	}
	void undo() { send(PushEvent::buttonPress(push::Button::Undo, true)), send(PushEvent::buttonPress(push::Button::Undo, false)), play(60); }
	int openTab = 1;
	void sweep(int row, int c) {
		std::set<std::string> names;
		const std::string title = string::f("%s p.%s", engineNow.c_str(), col(0, 2).c_str());
		const Heard h0 = hear(row, c), h1 = hear(row, c);
		const float floor = apart(h0, h1);
		if (h0.db < -60.f) tell("  muet : %s (%.0f dB)\n", title.c_str(), h0.db);
		if (h0.bad) tell("  NaN : %s\n", title.c_str());
		for (int e = 0; e < 8; e++) {
			const std::string name = col(1, e), was = col(2, e);
			if (name.empty() && was.empty()) continue;
			if (name.empty() || name == "--") tell("  sans nom : %s enc %d = %s\n", title.c_str(), e + 1, was.c_str());
			else if (!names.insert(name).second) tell("  nom en double : %s enc %d %s\n", title.c_str(), e + 1, name.c_str());
			turn(e, -160);
			const std::string lo = col(2, e);
			const Heard a = hear(row, c);
			turn(e, 160);
			turn(e, 160);
			const std::string hi = col(2, e);
			const Heard b = hear(row, c);
			undo();  // one gesture: more took the engine's own entry back
			for (int k = 0; k < 6 && col(2, e) != was; k++) undo();
			const float d = std::max(apart(a, b), std::max(apart(h0, a), apart(h0, b)));
			swept++;
			const char* bad = lo == was && hi == was ? "FIGÉ" : d < std::max(0.6f, floor * 1.4f) ? "INAUDIBLE ?" : a.bad || b.bad ? "NaN" : std::max(a.db, b.db) > 8.f ? "FORT" : col(2, e) != was ? "UNDO" : "";
			if (*bad || std::getenv("ROBOT_TOUT")) tell("  %-11s %s enc %d %-8s %s [%s .. %s] écart %.1f dB (bruit %.1f), %.0f / %.0f / %.0f dB\n", bad, title.c_str(), e + 1, name.c_str(), was.c_str(), lo.c_str(), hi.c_str(), d, floor, h0.db, a.db, b.db);
		}
	}
	void locks() {
		const std::string title = string::f("%s p.%s", engineNow.c_str(), col(0, 2).c_str());
		for (int e = 0; e < 8; e++) {
			const std::string name = col(1, e), was = col(2, e);
			if (name.empty() || name == "--") continue;
			for (auto& k : kept["_v"]) json_decref(k.second);
			kept["_v"] = snap();
			send(PushEvent::padDown(7, 0, 100)), play(40);
			const std::string held = col(1, e);
			turn(e, was.empty() ? 3 : 12);
			std::string now = col(2, e);
			if (now == was) turn(e, -24), now = col(2, e);
			const std::string said = std::string(vp()->surface().line(0) + 34, 34);
			send(PushEvent::padUp(7, 0)), play(40);
			host::Item* i = focused();
			if (!i) return;
			auto v = since("_v", i->id);
			v.erase(std::remove_if(v.begin(), v.end(), [](const std::string& s) { return s.find("genLevel") != std::string::npos; }), v.end());
			tried++;
			if (v.empty()) tell("  verrou refusé : %s enc %d %s : %s\n", title.c_str(), e + 1, name.c_str(), said.c_str());
			else {
				if (held == name && now == was) tell("  verrou muet : %s enc %d %s (%s)\n", title.c_str(), e + 1, name.c_str(), v[0].substr(0, 90).c_str());
				undo();
				for (int k = 0; k < 3; k++) {
					v = since("_v", i->id);
					v.erase(std::remove_if(v.begin(), v.end(), [](const std::string& s) { return s.find("genLevel") != std::string::npos; }), v.end());
					if (v.empty()) break;
					undo();
				}
				if (!v.empty()) tell("  verrou, Undo : %s enc %d %s : %s\n", title.c_str(), e + 1, name.c_str(), v[0].substr(0, 110).c_str());
			}
		}
	}
	std::string engineNow;
	int swept = 0, tried = 0;
	int run(const std::string& script);
	void one(const std::string& l);
	void direct(const std::string& script);
	std::string live(const std::string& text);
	bool openOnly(const std::string& c, std::istringstream& in);
	bool command(std::string c, std::istringstream& in);
};

bool Player::command(std::string c, std::istringstream& in) {
	auto rest = [&] { std::string s; std::getline(in >> std::ws, s); return s; };
	int way = 0;  // 1 down, -1 up, 0 both
	if (c.size() > 1 && (c[0] == '+' || c[0] == '-')) way = c[0] == '+' ? 1 : -1, c = c.substr(1);
	auto both = [&](const std::function<PushEvent(bool)>& f) {
		if (way >= 0) send(f(true));
		if (way == 0) play(30);
		if (way <= 0) send(f(false));
		if (way == 0) play(30);
	};
	if (const push::Button b = buttonOf(c); b != push::Button::None) return both([&](bool d) { return PushEvent::buttonPress(b, d); }), true;
	if (open && openOnly(c, in)) return true;
	if (c == "attendre") { double v; in >> v; play(v); }
	else if (c == "mesures") {
		double n; in >> n;
		auto& t = core::Registry::get().transport;
		const int64_t to = t.tick.load() + int64_t(n * core::meter::bars(1));
		for (int k = 0; k < 400000 && !(open && closing()) && t.running.load() && t.tick.load() < to; k++) play(5.0);
	}
	else if (c == "barre") {  // to the Nth bar line from here
		double n; in >> n;
		auto& t = core::Registry::get().transport;
		const int64_t bar = core::meter::bars(1), to = (t.tick.load() / bar) * bar + int64_t(n * bar);
		for (int k = 0; k < 400000 && !(open && closing()) && t.running.load() && t.tick.load() < to; k++) play(5.0);
	}
	else if (c == "reel") { double v; in >> v; for (const double t = system::getTime() + v * 1e-3; system::getTime() < t;) play(5.0), system::sleep(0.004); }
	else if (c == "rythme") { int v; in >> v; paced = v != 0, clock = system::getTime(); }
	else if (c == "haut" || c == "bas" || c == "scene") {
		std::string n; in >> n;
		if (c == "haut" && !std::isdigit(uint8_t(n[0]))) { if (!focus(n)) check(false, "le Push ne va pas à " + n); return true; }
		const int k = std::atoi(n.c_str());
		both([&](bool d) { return c == "haut" ? PushEvent::upperButton(k, d) : c == "bas" ? PushEvent::lowerButton(k, d) : PushEvent::sceneButton(k, d); });
	}
	else if (c == "pad") { int r, k, v = 100; in >> r >> k; if (!(in >> v)) v = 100; both([&](bool d) { return d ? PushEvent::padDown(r - 1, k - 1, v) : PushEvent::padUp(r - 1, k - 1); }); }
	else if (c == "enc" || c == "tourne") {
		int k = 1, d = 0; in >> k; if (!(in >> d)) d = 0;
		const auto x = push::Encoder(k - 1);
		if (c == "enc" && way >= 0) send(PushEvent::encoderTouch(x, true));
		for (int i = 0; i < std::abs(d); i++) send(PushEvent::encoderTurn(x, d > 0 ? 1 : -1));
		if (c == "enc" && way <= 0) send(PushEvent::encoderTouch(x, false));
		play(30);
	}
	else if (c == "bande") { if (way) send(PushEvent::stripTouch(way > 0)); else { float v; in >> v; send(PushEvent::stripTouch(true)), send(PushEvent::stripValue(v)), send(PushEvent::stripTouch(false)); } }
	else if (c == "ecran") { tell("  écran %s\n%s", rest().c_str(), screen().c_str()); }
	else if (c == "pads") {
		auto* p = vp();
		for (int r = 7; p && r >= 0; r--) { tell("   "); for (int k = 0; k < 8; k++) tell(" %3d%s", int(p->surface().pad(r, k).color), p->surface().pad(r, k).anim == push::PadAnim::Steady ? " " : "*"); tell("   scène %d\n", int(p->surface().scene(7 - r).color) * 10 + int(p->surface().scene(7 - r).led)); }
	}
	else if (c == "leds") tell("  allumés : %s\n", leds().c_str());
	else if (c == "photo") { const std::string n = rest(); for (auto& k : kept[n]) json_decref(k.second); kept[n] = snap(); }
	else if (c == "diff") {
		std::string n; int most = 8; in >> n; if (!(in >> most)) most = 8;
		bool any = false;
		for (auto& k : kept[n]) {
			const auto v = since(n, k.first);
			if (v.empty()) continue;
			any = true;
			host::Item* i = h.find(k.first);
			tell("  diff %s : %d\n", i ? i->name.c_str() : h.seve.id == k.first ? "SÈVE" : "?", int(v.size()));
			for (size_t q = 0; q < v.size() && int(q) < most; q++) tell("     %s\n", v[q].substr(0, 170).c_str());
		}
		if (!any) tell("  diff %s : rien\n", n.c_str());
	}
	else if (c == "attendu") {
		std::string k; in >> k;
		std::string w = rest();
		if (k == "ecran" || k == "message" || k == "leds") {
			const bool no = w.rfind("pas ", 0) == 0;
			if (no) w = w.substr(4);
			const std::string s = k == "ecran" ? screen() : k == "leds" ? leds() : h.noticeText;
			const bool ok = (s.find(w) != std::string::npos) != no;
			check(ok, k + (no ? " sans « " : " « ") + w + " »");
			if (!ok) tell("%s\n", s.c_str());
		}
		else if (k == "egal" || k == "change") {
			host::Item* i = focused();
			const auto v = i ? since(w, i->id) : std::vector<std::string>{"aucune machine au Push"};
			check((k == "egal") == v.empty(), (i ? i->name : "?") + (k == "egal" ? " comme " : " autrement que ") + w + (v.empty() ? "" : " : " + v[0].substr(0, 120)));
		}
		else if (k == "son") {
			std::istringstream q(w);
			std::string slug; double lo, hi; q >> slug >> lo >> hi;
			for (auto& x : heard) if (x.second.first == slug) { const double v = db(x.second.second); return check(v >= lo && v <= hi, string::f("%s %.1f dB entre %.0f et %.0f", slug.c_str(), v, lo, hi)), true; }
			check(false, slug + " pas entendue");
		}
	}
	else if (c == "jusqua") {
		int k; in >> k;
		const std::string w = rest();
		bool ok = col(2, k - 1).find(w) != std::string::npos;
		auto there = [&] { play(80); return col(2, k - 1).find(w) != std::string::npos; };
		for (int way : {1, -1}) {
			std::string last;
			for (int n = 0, still = 0; n < 200 && !ok && still < 8; n++) { last = col(2, k - 1), turn(k - 1, way), ok = col(2, k - 1).find(w) != std::string::npos, still = col(2, k - 1) == last ? still + 1 : 0; }
			if (ok && !there()) turn(k - 1, -way), ok = there();  // the screen was a turn late
		}
		engineNow = w;
		if (!ok) check(false, "encodeur " + std::to_string(k) + " ne va pas à « " + w + " »");
	}
	else if (c == "onglet") { int t, p = 0; in >> t; if (!(in >> p)) p = 0; openTab = t, tab(t, p); }
	else if (c == "balaye" || c == "verrous") {
		int r = 0, k = 1, a = 0, b = 0;
		if (c == "balaye") in >> r >> k;
		if (!(in >> a >> b)) a = b = 0;
		std::string first;
		for (int p = a; p <= b; p++) {
			if (p) tab(openTab, p);
			const std::string t = vp() ? std::string(vp()->surface().line(1), 68) : "";
			if (p > a && t == first) break;  // no such page: it stayed
			if (p == a) first = t;
			c == "balaye" ? sweep(r, k) : locks();
		}
		tell("  %d réglages balayés, %d verrous essayés\n", swept, tried);
	}
	else if (c == "moteurs") {
		int k, n; in >> k >> n;
		const std::string w = rest();
		std::string last;
		for (int q = 0, still = 0; q < n && still < 2; q++) {
			tab(1, 1);
			if (q) turn(k - 1, 1), play(700);
			engineNow = col(2, k - 1);
			still = engineNow == last ? still + 1 : 0, last = engineNow;
			if (still) continue;
			tell(" %s (%s)\n", engineNow.c_str(), col(1, k - 1).c_str());
			std::istringstream x(w);
			std::string v;
			for (std::string part; std::getline(x, part, ';');) { std::istringstream y(part); if (y >> v) command(v, y); }
			std::fflush(stdout);
		}
	}
	else if (c == "son") levels(rest());
	else if (c == "wav") {
		const std::string f = rest();
		appeng::setListener(nullptr);
		if (ear.raw) {
			std::fclose(ear.raw), ear.raw = nullptr;
			std::ofstream o(rawName + ".txt", std::ios::app);
			o << marks, marks.clear();
		}
		if (f != "-") {
			rawName = f, ear.ids.clear(), ear.frames = 0;
			std::ofstream o(f + ".txt");
			for (host::Item& i : h.items) if ((i.core || i.sounds) && ear.ids.size() < 32) ear.ids.push_back(i.id), o << "voie " << (i.core ? "MASTER" : i.m->model->slug) << "\n";
			ear.raw = std::fopen((f + ".raw").c_str(), "wb");
		}
		appeng::setListener(h.rec);
	}
	else if (c == "film") film(rest());
	else if (c == "marque") marks += string::f("%lld ", (long long) ear.frames) + rest() + "\n";
	else if (c == "ajouter") {
		std::string s, on; in >> s >> on;
		engine::Module* m = on.empty() ? h.add(s) : h.addGuest(s, item(on) ? item(on)->id : -1);
		check(m, "ajout de " + s), h.refresh(), watch(), play(50);
	}
	else if (c == "enlever") { if (host::Item* i = item(rest())) h.remove(i->id), play(100); else check(false, "rien à enlever"); play(50); }
	else if (c == "eteindre") { if (host::Item* i = item(rest())) h.toggle(i->id), play(100); play(50); }
	else if (c == "choisir") { if (host::Item* i = item(rest())) shell::select(i->id); play(50); }
	else if (c == "geler") { std::string s; int n; in >> s >> n; if (host::Item* i = item(s)) h.freeze(i->id, n); play(20); }
	else if (c == "degeler") { if (host::Item* i = item(rest())) h.thaw(i->id); play(20); }
	else if (c == "neuve") { ear.mods.clear(), h.newSession(), play(300); }
	else if (c == "ouvrir") { ear.mods.clear(), h.open(rest()), play(300); }
	else if (c == "sauver") {
		const std::string f = rest();
		try { APP->patch->save(f), APP->patch->path = f; } catch (Exception& x) { check(false, x.what()); }
	}
	else if (c == "auto") { APP->patch->saveAutosave(), h.autoSave(), h.keepCopy(); }
	else if (c == "quitter") { APP->patch->saveAutosave(), h.autoSave(), h.keepCopy(), h.saveSettings(), settings::save(); }
	else if (c == "vue") { const std::string s = rest(); if (s == "liens") shell::links(true); else if (s == "arr") shell::arrangement(true); else if (s == "seve") shell::seve(true); else shell::links(false), shell::arrangement(false), shell::seve(false), shell::rackView(s == "rack"); play(60); }
	else if (c == "page") { int n; in >> n; shell::page(n), play(60); }
	else if (c == "accueil") { int n; in >> n; shell::welcome(n != 0), play(60); }
	else if (c == "bulle") { int n; in >> n; shell::tour(n > 0, n - 1), play(120); }
	else if (c == "depart") { ear.mods.clear(), h.startSession(), play(300); }
	else if (c == "gen") {
		std::string s, style; uint32_t seed = 1; float amount = 1.f;
		in >> s >> style >> seed;
		if (!(in >> amount)) amount = 1.f;
		host::Item* i = item(s);
		auto* m = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
		const int g = core::rackgen::genreOfName(style.c_str());
		if (m && m->rackGenHas()) m->rackGen(seed, g >= 0 ? m->rackStyleFor(g) : std::atoi(style.c_str()), amount, "GEN"), play(120);
		else check(false, "pas de GEN sur " + s);
	}
	else if (c == "touche") {
		std::string k; int mods = 0; in >> k >> mods;
		const int key = k == "espace" ? GLFW_KEY_SPACE : k == "echap" ? GLFW_KEY_ESCAPE : k == "tab" ? GLFW_KEY_TAB : k == "f4" ? GLFW_KEY_F4 : k == "gauche" ? GLFW_KEY_LEFT : k == "droite" ? GLFW_KEY_RIGHT : k == "haut" ? GLFW_KEY_UP : k == "bas" ? GLFW_KEY_DOWN : std::toupper(k[0]);
		for (int a : {GLFW_PRESS, GLFW_RELEASE})
			if (way == 0 || way == (a == GLFW_PRESS ? 1 : -1)) APP->event->handleKey(APP->scene->mousePos, key, 0, a, mods), play(30);
	}
	else if (c == "texte") { for (unsigned char ch : rest()) APP->event->handleText(APP->scene->getMousePos(), ch); play(60); }  // ASCII, where the cursor is
	else if (c == "clic") {
		float x, y; std::string d; in >> x >> y >> d;
		const int b = d == "d" ? GLFW_MOUSE_BUTTON_RIGHT : GLFW_MOUSE_BUTTON_LEFT;
		APP->event->handleHover(Vec(x, y), Vec()), APP->event->handleButton(Vec(x, y), b, GLFW_PRESS, 0), play(40);
		APP->event->handleButton(Vec(x, y), b, GLFW_RELEASE, 0), play(60);
	}
	else if (c == "capture") { play(60), APP->window->screenshot(rest()); }
	else if (c == "lecture") { int v; in >> v; core::Registry::get().transport.askRun(v != 0), play(30); }
	else if (c == "bpm") { float v; in >> v; core::Registry::get().transport.askBpm(v), play(30); }
	else if (c == "message") tell("  message : %s\n", h.noticeText.c_str());
	else if (c == "charge") {
		tell("  calcul %.1f %% pire %.1f %%", appeng::meter().average.load() * 100.f, appeng::meter().worst.load() * 100.f);
		for (host::Item& i : h.items) if (auto* s = appeng::slotOf(i.m)) tell("  %s %.1f", i.name.c_str(), s->load * 100.f);
		tell("\n");
	}
	else if (c == "memoire") { PROCESS_MEMORY_COUNTERS_EX p{}; K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&p), sizeof(p)); tell("  mémoire %.1f Mo\n", p.PrivateUsage / 1048576.0); }
	else if (c == "xl") { int v; in >> v; if (!xl) midi::addDriver(-77, xl = new FakeXl); xl->plugged = v != 0; }
	else if (c == "xlmsg") {
		midi::Message m;
		m.bytes.clear();
		for (std::string b; in >> b;) m.bytes.push_back(uint8_t(std::strtoul(b.c_str(), nullptr, 16)));
		if (xl && xl->plugged) xl->in[1].onMessage(m);
		play(12);
	}
	else if (c == "xletat") { const auto x = appcore::xl(coreModule()); tell("  xl : état %d, %s, mode %s, %d appris, envoyés %ld\n", int(x.state), x.model.c_str(), appcore::xlModeName(x.mode), x.learnt, xl ? xl->sent.load() : 0); }
	else if (c == "param" || c == "valeur") {
		std::string s, n; in >> s >> n;
		host::Item* i = item(s);
		if (!i) return check(false, "pas de " + s), true;
		for (char& k : n) if (k == '_') k = ' ';
		for (size_t k = 0; k < i->m->paramQuantities.size(); k++)
			if (engine::ParamQuantity* q = i->m->paramQuantities[k]; q && q->name == n) {
				double v;
				if (c == "param" && in >> v) q->setValue(float(v)), play(30);
				else tell("  %s %s = %s (%.5g)\n", i->name.c_str(), n.c_str(), q->getDisplayValueString().c_str(), q->getValue());
				return true;
			}
		check(false, s + " n'a pas de réglage " + n);
	}
	else return false;
	return true;
}

void Player::one(const std::string& l) {
	static const bool print = std::getenv("ROBOT_DIT");
	std::istringstream in(l);
	std::string c;
	if (!(in >> c) || c[0] == '#') return;
	INFO("robot %d : %s", line, l.c_str());
	if (c == "dire") { std::string s; std::getline(in, s); tell("==%s\n", s.c_str()); }
	else {
		if (print) tell("> %s\n", l.c_str());
		if (!command(c, in)) tell("robot : ligne %d, « %s » inconnu\n", line, c.c_str()), failed++;
	}
	std::fflush(stdout);
}
void Player::direct(const std::string& script) {
	size_t at = 0;
	for (double idle = system::getTime(); system::getTime() - idle < 300.0;) {
		std::string all;
		if (FILE* f = std::fopen(script.c_str(), "rb")) {
			std::fseek(f, long(at), SEEK_SET);
			char b[4096];
			for (size_t n; (n = std::fread(b, 1, sizeof(b), f)) > 0;) all.append(b, n);
			std::fclose(f);
		}
		const size_t end = all.rfind('\n');
		if (end == std::string::npos) { system::sleep(0.03); continue; }
		at += end + 1;
		std::istringstream in(all.substr(0, end + 1));
		for (std::string l; std::getline(in, l);) {
			if (!l.empty() && l.back() == '\r') l.pop_back();
			if (l == "stop") return;
			line++, one(l);
		}
		idle = system::getTime();
	}
}

/// The lines of a script, its "fois" unrolled, and their numbers.
void unroll(std::istream& f, std::vector<std::string>& lines, std::vector<int>& number) {
	std::vector<std::pair<size_t, int>> loops;
	int at = 0;
	for (std::string l; std::getline(f, l);) {
		at++;
		if (!l.empty() && l.back() == '\r') l.pop_back();
		std::istringstream in(l);
		std::string c;
		if (!(in >> c) || c[0] == '#') continue;
		if (c == "fois") { int n; in >> n; loops.push_back({lines.size(), n}); continue; }
		if (c == "fin" && !loops.empty()) {
			const auto [from, n] = loops.back();
			loops.pop_back();
			const std::vector<std::string> body(lines.begin() + from, lines.end());
			const std::vector<int> nb(number.begin() + from, number.end());
			lines.resize(from), number.resize(from);
			for (int k = 1; k <= n; k++) for (size_t q = 0; q < body.size(); q++) {
				std::string s = body[q];
				for (size_t d; loops.empty() && (d = s.find("$i")) != std::string::npos;) s.replace(d, 2, std::to_string(k));
				lines.push_back(s), number.push_back(nb[q]);
			}
			continue;
		}
		lines.push_back(l), number.push_back(at);
	}
}

int Player::run(const std::string& script) {
	std::ifstream f(script);
	std::vector<std::string> lines;
	std::vector<int> number;
	unroll(f, lines, number);
	const bool live = system::getExtension(script) == ".direct";
	if (lines.empty() && !live) tell("robot : rien dans %s\n", script.c_str());
	e->setSampleRate(48000.f);
	appeng::Listener* last = h.rec;
	while (last->next) last = last->next;
	last->next = &ear;
	h.refresh(), watch(), play(500);
	const double t0 = system::getTime();
	if (live) direct(script);
	else for (size_t k = 0; k < lines.size(); k++) line = number[k], one(lines[k]);
	tell("robot : fini, %d essais, %d faux, %.1f s\n", checks, failed, system::getTime() - t0), std::fflush(stdout);
	appeng::setListener(nullptr);
	if (ear.raw) std::fclose(ear.raw);
	last->next = nullptr;
	return failed;
}

std::string gesture(const PushEvent& e) {
	using T = PushEvent::Type;
	const char* d = e.down ? "+" : "-";
	const std::string enc = e.encoder == push::Encoder::Master ? "9 (master)" : e.encoder == push::Encoder::Tempo ? "10 (tempo)" : e.encoder == push::Encoder::Swing ? "11 (swing)" : std::to_string(int(e.encoder) + 1);
	switch (e.type) {
		case T::PadDown: return string::f("+pad %d %d %d", e.row + 1, e.col + 1, e.value);
		case T::PadUp: return string::f("-pad %d %d", e.row + 1, e.col + 1);
		case T::Encoder: return "tourne " + enc + string::f(" %+d", e.delta);
		case T::EncoderTouch: return d + std::string("enc ") + enc;
		case T::Button: return d + std::string(push::buttonName(e.button));
		case T::UpperButton: return string::f("%shaut %d", d, e.index);
		case T::LowerButton: return string::f("%sbas %d", d, e.index);
		case T::SceneButton: return string::f("%sscene %d", d, e.index);
		case T::Strip: return string::f("bande %.2f", e.strip);
		case T::StripTouch: return d + std::string("bande");
		case T::Pedal: return string::f("%spédale %d", d, e.index + 1);
		default: return "?";
	}
}
/// What only the application open has, or has otherwise.
bool Player::openOnly(const std::string& c, std::istringstream& in) {
	auto rest = [&] { std::string s; std::getline(in >> std::ws, s); return s; };
	if (c == "rythme" || c == "wav" || c == "xl" || c == "xlmsg" || c == "quitter") { check(false, c + " : pas par la porte"); return true; }
	if (c == "neuve" || c == "ouvrir") {
		const std::string f = rest();
		h.autoSave(), h.keepCopy();
		still(), ear.mods.clear(), again();
		c == "neuve" ? h.newSession() : h.open(f);
		play(300);
		return true;
	}
	if (c == "etat") {
		h.refresh();
		auto& t = core::Registry::get().transport;
		tell("session : %s\n%s, %.1f BPM, calcul %.1f %% (pire %.1f), blocs en retard %u\n", APP->patch->path.empty() ? "(sans nom)" : APP->patch->path.c_str(), t.running.load() ? "lecture" : "arrêt", t.bpm.load(),
		     appeng::meter().average.load() * 100.f, appeng::meter().worst.load() * 100.f, unsigned(appeng::meter().late.load()));
		engine::Module* m = coreModule();
		host::Item* f = focused();
		for (host::Item& i : h.items) {
			appeng::Slot* s = appeng::slotOf(i.m);
			tell("  %-12s %-14s%s%s", i.m->model->slug.c_str(), i.name.c_str(), &i == f ? " [au Push]" : "", i.m->isBypassed() ? " [éteinte]" : "");
			if (m && i.ch.level >= 0) tell(" niveau %.0f %%%s", m->params[i.ch.level].getValue() * 100.f, i.ch.mute >= 0 && m->params[i.ch.mute].getValue() > 0.5f ? " MUET" : "");
			if (!i.guestOf.empty()) tell(" avec %s", i.guestOf.c_str());
			tell(" charge %.1f\n", s ? s->load * 100.f : 0.f);
		}
		return true;
	}
	if (c == "reglages") {
		std::string s; in >> s;
		std::string w = string::lowercase(rest());
		host::Item* i = item(s);
		if (!i) return check(false, "pas de " + s), true;
		for (engine::ParamQuantity* q : i->m->paramQuantities)
			if (q && !q->name.empty() && (w.empty() || string::lowercase(q->name).find(w) != std::string::npos))
				tell("  %s = %s (%.5g)\n", q->name.c_str(), q->getDisplayValueString().c_str(), q->getValue());
		return true;
	}
	if (c == "gestes") {
		int n; if (!(in >> n)) n = 40;
		const auto& g = core::GestureLog::get();
		const uint32_t to = g.n.load(std::memory_order_acquire), most = std::min<uint32_t>(std::min<uint32_t>(std::max(n, 0), 500), to);
		const double now = system::getTime();
		for (uint32_t k = to - most; k != to; k++) { const auto& x = g.v[k % core::GestureLog::kSize]; tell("  il y a %7.2f s  %s\n", now - x.at, gesture(x.e).c_str()); }
		return true;
	}
	if (c == "son") { double v; if (!(in >> v)) v = 2000.0; still(), ear.m.clear(), again(), play(std::min(v, 120000.0)), levels(""); return true; }
	if (c == "prise") {
		std::string f; double v; in >> f; if (!(in >> v)) v = 4000.0;
		still();
		ear.ids.clear(), ear.taken = 0;
		std::ofstream o(f + ".txt");
		for (host::Item& i : h.items) if ((i.core || i.sounds) && ear.ids.size() < 32) ear.ids.push_back(i.id), o << "voie " << (i.core ? "MASTER" : i.m->model->slug) << "\n";
		ear.take.assign(size_t(std::min(v, 60000.0) * 1e-3 * APP->engine->getSampleRate()) * ear.ids.size() * 2, 0.f);
		again(), play(std::min(v, 60000.0) + 60.0), still();
		FILE* r = std::fopen((f + ".raw").c_str(), "wb");
		if (r) std::fwrite(ear.take.data(), 4, ear.taken, r), std::fclose(r);
		check(r && ear.taken, string::f("%s.raw : %d voies, %.0f Hz, %.2f s", f.c_str(), int(ear.ids.size()), APP->engine->getSampleRate(), ear.ids.empty() ? 0.0 : ear.taken / 2.0 / ear.ids.size() / APP->engine->getSampleRate()));
		std::vector<float>().swap(ear.take), ear.taken = 0;
		again();
		return true;
	}
	return false;
}
std::string Player::live(const std::string& text) {
	static const std::set<std::string> reads = {"etat", "reglages", "gestes", "son", "prise", "ecran", "pads", "leds", "photo", "diff", "attendu", "attendre", "mesures", "message", "charge", "memoire", "valeur", "xletat", "capture", "dire"};
	std::istringstream f(text);
	std::vector<std::string> lines;
	std::vector<int> number;
	unroll(f, lines, number);
	std::string out, moved;
	ears = false;
	for (const std::string& l : lines) {
		std::istringstream in(l);
		std::string c; in >> c;
		ears = ears || c == "son" || c == "prise" || c == "balaye" || c == "moteurs";
		if (moved.empty() && !reads.count(c)) moved = l;
	}
	answer = &out, checks = failed = 0, frameAt = system::getTime();
	h.refresh(), still(), ear.m.clear(), ear.mods.clear(), watch();
	if (!moved.empty()) h.notice("Remote: " + moved + (lines.size() > 1 ? "..." : ""));
	try { for (size_t k = 0; k < lines.size() && !closing(); k++) line = number[k], one(lines[k]); }
	catch (std::exception& x) { tell("robot : %s\n", x.what()); }
	ears = false, still(), ear.closeId = -1, ear.mods.clear();
	if (failed) tell("%d faux\n", failed);
	answer = nullptr;
	return out;
}
}  // namespace

int run(const std::string& script) { Player p; return p.run(script); }

static Player* remote = nullptr;
void attach() {
	remote = new Player;
	remote->open = remote->ear.open = true;
	appeng::Listener* last = remote->h.rec;
	while (last->next) last = last->next;
	last->next = &remote->ear;
}
std::string live(const std::string& text) { return remote ? remote->live(text) : ""; }
}  // namespace robot
