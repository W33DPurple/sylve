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
//   attendu bouge SLUG MIN MAX       the same less the "son" before it, dB
//   attendu autre SLUG NAME | pareil SLUG NAME    a machine by its name: something (nothing) differs since photo NAME
//   attendu piste SLUG N             the editor of its panel is on the track (the voice, the sound) N
//   attendu dit WORD : TEXT          the control WORD of the panel shown says TEXT (its value, as written there)
//   nombres                          the controls of the panel shown whose positions are bare numbers
//   si "WORD" COMMAND                the command, if the word is on the screen
//   wav FILE | wav -                 the master and the machines, float 32, to FILE.raw (FILE.txt: the names)
//   film FILE | film -               the window, 30 images a second of the sound, to FILE through ffmpeg (start it beside wav)
//   marque TEXT                      written beside the wav with its frame
//   ajouter SLUG [HOST] | enlever SLUG | eteindre SLUG | choisir SLUG | geler SLUG BARS | degeler SLUG
//   neuve | ouvrir F | sauver F | auto | quitter     sessions; quitter = what closing the window writes
//   vue liens|arr|seve|rack|machine | page N | touche K [mods] | capture F
//   +touche K | -touche K            the key held, let go (gauche droite haut bas: the arrows; suppr, entree, f1)
// The mouse, by the way of the real one (hover, enter, press, drag, let go). WHERE is "A WORD" of the screen (a row of the
// menu open, a button, a tab or a setting of the panel; its first letters are enough; "WORD#2" the second one), or X Y in
// pixels of the window. MODS: maj ctrl alt; d: the right button.
//   clic WHERE [d] [MODS] | double WHERE [MODS] | survol WHERE [MS] | maintenir WHERE MS
//   glisser WHERE X2 Y2 [MODS]       from there to there; with a word, X2 Y2 are how far
//   molette WHERE N [MODS]           N notches, up or down (-N)
//   lieu WHERE | attendu vu WORD | attendu vu pas WORD    where it is; is it on the screen?
//   page FUNCTION                    what a function of the page shown answers, in the log: pageAudit, all it can not reach now
//   feuille WORD                     the pages of the tab, one after the other, until WORD is shown
//   export FILE [A B] [machines] [boucle] [prise] [film|debout]    the song (prise: what was played) to FILE_MASTER.wav, faster than it plays: bars A to B, a file
//                                    for each machine too, cut to the bar; waits for the end, says how long, how fast
//                                    film, debout: FILE.mp4 too, the image of LUCIOLE, 1920 x 1080 or upright
//   obs 0/1 | attendu obs TEXT       LUCIOLE's image given on 127.0.0.1 (Obs.hpp); what it says of who looks
//   attendu export MIN MAX N [PEAK]  the last export: its length in seconds, its files, the peak of the master over PEAK dB (0 = full scale)
//   audio FILE TRACK BAR             a WAV dropped on the song, at that bar, from 1; track 0: a new one
//   attendu audio TEXT               what the audio tracks hold: "1 clics 96+192 in 0 loop 0 bpm 120 ch 1 | 2 ..." (ticks)
//   attendu export refus TEXT        it was refused, or failed, with these words
//   courbes [SLUG]                   every setting the curves of the arrangement can write, of every machine: written, read
//                                    again, put back; those that are not there, do not answer, or answer later
//   dessin N                         N images, the time each takes (all there is on the screen), beside the sound
//   accueil 0/1 | bulle N            the welcome; the Nth hint (1 = the first, 0 = none)
//   aide 0/1 | mots | dit | essai N  the help beside the panel; its bold words that are nowhere; its last answer; its Nth example, 0: put back
//   gen SLUG STYLE SEED [AMOUNT]     its GEN, as the rack's asks it: a genre by name (HOUSE, DUB...) or its own style by number (-1: as it is)
//   depart                           the session that plays of the welcome
//   lecture 0/1 | bpm V | message | charge | memoire | xl 0/1 | xlmsg HEX... | param SLUG NAME VALUE | valeur SLUG NAME
//   clavier 0/1/2 | midi HEX...      a false MIDI keyboard, not a real one: unplugged, plugged, held by another program (Keys.cpp
//                                    looks every two seconds: "reel 2500" after it); a message it sends
//   push2 2|3 FOLDER | push2 0       as if a Push 2 (3) were plugged in: no port, no USB; its messages to FOLDER/midi.txt, each new
//                                    picture of its display to FOLDER/0001.png... (drawn by a thread: "reel 600"). push2 essai 0/1: SETTINGS
//   push2msg HEX...                  what its hands send: "B0 6E 7F" its Device held
//   attendu push2 TEXT               what SETTINGS says of it has TEXT; "attendu push2 -": nothing
//   controle apprendre|fini|oublier  the LEARN of the page MIDI, on, off; everything learnt forgotten. "controles": the list
//   controle relire                  what is learnt written as in sylve.json, and read again
//   attendu controle N TEXT          the Nth control learnt: "CC 21 > RACINE Cutoff (Knob or fader)" has TEXT in it; "attendu controle 0": none
//   attendu regle SLUG NAME MIN MAX  a setting (Cutoff, Env_Amt) between the two, from 0 to 1
//   attendu clavier NAME | - | pris NAME    what the application hears of it: open, none, held by another program
//   jusqua E TEXT                    encoder E one step at a time until its column says TEXT (up first, then down)
//   onglet T [P]                     tab T (1-8) of Device, page P (1 = the first)
//   balaye R C [P Q]                 every encoder of the page shown (of the pages P to Q of its tab) from end to end while pad R C
//                                    is played (R = 0: it sounds by itself): what does not change the sound, what has no name. Undone.
//   verrous [P Q]                    the same pages: step 1 (pad 8 1, Clip) held, each encoder: locked? given back by Undo?
//   moteurs E N CMD...               N times: a step of encoder E on page 1 of SOURCE, then CMD
//   fois N ... fin                   what is between, N times ($i = 1, 2...)
//   disque FILE DECK | platines      a piece on a deck of CONFLUENCE; what its decks do
//   deposer WHERE FILE...            files (a folder) let go there by the mouse of the system, then half a second for who reads them
//   modele FILE | separer DECK [suite] | notes FILE DECK WHAT [16] [suite] | verser DECK BARS PART SLUG | lacher DECK stems|notes
//                                    its stems, its notes (CONFLUENCE); "suite": the next command does not wait for them
// Of the door only (Porte.cpp: the application open, its card, its hands), where time is the real one:
//   etat                             the session, the tempo, the machines, their level and their load
//   reglages SLUG [TEXT]             its settings (those whose name has TEXT)
//   gestes [N]                       the last gestures of the Push, and how long ago
//   son [MS]                         listens that long (2 s), then the levels
//   prise FILE [MS]                  the master and the machines, float 32, to FILE.raw (FILE.txt: the names)
//   neuve and ouvrir keep a copy of the session first; rythme, wav, xl, xlmsg, clavier, midi, export, quitter: not there
// A script named *.direct is read as it grows, a line at a time, until "stop" (or 5 minutes without one):
// the application played from another window. Time stands still in between.
#include "Robot.hpp"
#include "Control.hpp"
#include "Host.hpp"
#include "Keys.hpp"
#include "Obs.hpp"
#include "../engine/Export.hpp"
#include "../engine/Setting.hpp"
#include "../engine/Setting.hpp"
#include "../ui/Shell.hpp"
#include "../../src/core/GestureLog.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/core/VirtualPush.hpp"
#include "../../src/push/Push23.hpp"
#include <dsp/fft.hpp>
#include <history.hpp>
#include <midi.hpp>
#include <patch.hpp>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#elif defined __APPLE__
#include <mach/mach_init.h>
#include <mach/task.h>
#include <mach/task_info.h>
#else
#include <unistd.h>
#endif
#include <fstream>
#include <functional>
#include <sstream>

using namespace rack;
using push::PushEvent;

namespace robot {
Mouse mouse;
namespace {
#ifndef _WIN32
/// What the process holds for itself, in bytes.
double held() {
#ifdef __APPLE__
	task_vm_info_data_t v{};
	mach_msg_type_number_t n = TASK_VM_INFO_COUNT;
	return task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&v), &n) == KERN_SUCCESS ? double(v.phys_footprint) : 0.0;
#else
	long all = 0, in = 0, shared = 0;
	if (FILE* f = std::fopen("/proc/self/statm", "r")) {
		if (std::fscanf(f, "%ld %ld %ld", &all, &in, &shared) != 3) in = shared = 0;
		std::fclose(f);
	}
	return double(in - shared) * double(sysconf(_SC_PAGESIZE));
#endif
}
#endif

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

/// A MIDI keyboard as Windows lists it (a driver's number from 0 up: Keys.cpp takes no other).
struct FakeKeys : midi::Driver {
	struct In : midi::InputDevice { std::string getName() override { return "keys"; } } in;
	struct Out : midi::OutputDevice {  // the lights of a DJ controller
		std::map<int, int> on;
		std::string getName() override { return "keys"; }
		void sendMessage(const midi::Message& m) override { if (m.bytes.size() == 3) on[m.bytes[0] << 8 | m.bytes[1]] = m.bytes[2]; }
	} out;
	std::string name = "Robot Keys";
	int state = 0;  // 0 unplugged, 1 plugged, 2 held by another program
	std::string getName() override { return "robot keys"; }
	std::vector<int> getInputDeviceIds() override { return state ? std::vector<int>{0} : std::vector<int>{}; }
	std::string getInputDeviceName(int) override { return name + " 0"; }
	std::vector<int> getOutputDeviceIds() override { return getInputDeviceIds(); }
	std::string getOutputDeviceName(int) override { return name + " 1"; }
	midi::OutputDevice* subscribeOutput(int i, midi::Output* p) override { if (state != 1 || i) return nullptr; out.subscribe(p); return &out; }
	void unsubscribeOutput(int i, midi::Output* p) override { if (!i) out.unsubscribe(p); }
	midi::InputDevice* subscribeInput(int i, midi::Input* p) override { if (state != 1 || i) return nullptr; in.subscribe(p); return &in; }
	void unsubscribeInput(int i, midi::Input* p) override { if (!i) in.unsubscribe(p); }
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
				if (std::fabs(v - w) > 1e-6 * std::max(1.0, std::fabs(w))) out.push_back(string::f("[%s] %.4g > %.4g", q ? q->getLabel().c_str() : "?", v, w));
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

/// A WAV of the recorder: its length in seconds, its highest sample.
struct Wav { double seconds = 0.0, peak = 0.0; };
Wav wavOf(const std::string& path) {
	Wav r;
	FILE* f = std::fopen(path.c_str(), "rb");
	if (!f) return r;
	uint8_t h[44] = {};
	uint32_t rate = 0, bytes = 0;
	if (std::fread(h, 1, 44, f) == 44) {
		std::memcpy(&rate, h + 24, 4), std::memcpy(&bytes, h + 40, 4);
		const int one = h[34] / 8;
		std::vector<uint8_t> b(size_t(one) * 2 * 4096);
		for (size_t n; one > 2 && (n = std::fread(b.data(), one, 8192, f)) > 0;)
			for (size_t k = 0; k < n; k++) {
				const uint8_t* p = &b[k * one];
				float v = 0.f;
				if (one == 4) std::memcpy(&v, p, 4);
				else v = float(int32_t(uint32_t(p[0]) << 8 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 24) / 2147483648.0);
				r.peak = std::max(r.peak, double(std::fabs(v)));
			}
		if (rate && one) r.seconds = double(bytes) / (2.0 * one * rate);
	}
	std::fclose(f);
	return r;
}

std::string controlLine(int n) {
	if (n < 0 || n >= int(control::maps().size())) return "";
	const control::View v = control::view(n);
	return v.control + " > " + v.target + " (" + control::wayName(control::maps()[n].way) + ")" + (v.there ? "" : " absent");
}

struct Player {
	host::Host& h = host::get();
	engine::Engine* e = APP->engine;
	Ear ear;
	FakeXl* xl = nullptr;
	FakeKeys* clavier = nullptr;
	bool paced = false;
	double clock = 0.0;  // when paced
	int tick = 0, failed = 0, checks = 0, line = 0;
	std::map<std::string, std::map<int64_t, json_t*>> kept;
	std::map<int64_t, std::pair<std::string, Ear::M>> heard, before;  // the last "son", the one before it
	std::string marks, rawName;
	std::string refused;  // why the last export was not written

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
#ifdef _WIN32
		reel = popen(string::f("ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r 30 -i - -vf vflip -c:v libx264 -preset veryfast -crf 14 -pix_fmt yuv444p \"%s\"", reelW, reelH, f.c_str()).c_str(), "wb");
#else
		reel = popen(string::f("ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r 30 -i - -vf vflip -c:v libx264 -preset veryfast -crf 14 -pix_fmt yuv444p \"%s\"", reelW, reelH, f.c_str()).c_str(), "w");
#endif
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
	/// What the card's thread does comes late on a loaded computer: asked again for four seconds.
	template <typename F> bool soon(F ok, double seconds = 4.) {
		for (const double from = system::getTime(); !ok(); play(5.0), system::sleep(0.004))
			if (system::getTime() - from > seconds) return false;
		return true;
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
	/// The mouse goes there, an image at each step.
	void move(Vec to, int steps = 4) {
		if (!mouse.on) mouse.pos = mouse.last = APP->scene->mousePos, mouse.on = true;
		const Vec from = mouse.pos;
		for (int k = 1; k <= steps; k++) mouse.pos = from.plus(to.minus(from).mult(float(k) / steps)).round(), play(22);
	}
	/// `"A WORD"` of the screen, or X Y.
	bool where(std::istringstream& in, Vec& at, std::string& word) {
		in >> std::ws;
		if (in.peek() != '"') return bool(in >> at.x >> at.y);
		in.get(), std::getline(in, word, '"');
		std::string w = word;
		int nth = 1;
		if (const size_t k = w.rfind('#'); k != std::string::npos && k > 0 && k + 1 < w.size() && std::isdigit(uint8_t(w[k + 1]))) nth = std::atoi(w.c_str() + k + 1), w.resize(k);
		math::Rect r;
		int turns = 0;
		for (; turns < 80; turns++) {  // further down a page or a tall menu: the wheel, as a hand does
			math::Rect over;
			if (shell::spot(w, r, std::max(1, nth), nullptr, &over)) break;
			if (over.size.x <= 0.f) return false;
			const Vec to(over.getCenter().x, math::clamp(mouse.on ? mouse.pos.y : over.getCenter().y, over.pos.y + 4.f, over.getBottom() - 4.f));
			if (!turns) move(Vec(to.x, mouse.on ? mouse.pos.y : to.y)), move(to);
			APP->event->handleScroll(mouse.pos, Vec(0.f, r.getCenter().y > over.getCenter().y ? -50.f : 50.f)), play(24);
		}
		if (turns == 80) return false;
		if (turns) tell("  %d crans de molette pour voir « %s »\n", turns, word.c_str());
		at = r.getCenter();
		tell("  « %s » en %.0f %.0f, %.0f x %.0f\n", word.c_str(), r.pos.x, r.pos.y, r.size.x, r.size.y);
		return true;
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
		if (n == "Duplicate") return push::Button::Duplicate;  // "Dup" in the list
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
		before = heard, heard.clear();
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
			for (auto& k : kept["_b"]) json_decref(k.second);
			kept["_b"] = snap();
			turn(e, -160);
			const std::string lo = col(2, e);
			const Heard a = hear(row, c);
			turn(e, 160);
			turn(e, 160);
			const std::string hi = col(2, e);
			const Heard b = hear(row, c);
			if (lo != was || hi != was) undo();  // one gesture, and only if there was one: more took the engine's own entry back
			auto same = [&] {
				host::Item* i = focused();
				auto v = i ? since("_b", i->id) : std::vector<std::string>();
				for (const std::string& s : v) if (s.find("genLevel") == std::string::npos) return false;
				return true;
			};
			for (int k = 0; k < 6 && col(2, e) != was && !same(); k++) undo();  // what only chooses what is shown has no Undo: one more would take back what was before
			if (col(2, e) != was && same()) {  // it is turned back by the hand
				turn(e, -160);
				for (int k = 0; k < 160 && col(2, e) != was; k++) turn(e, 1);
			}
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
	if (const push::Button b = c == "double" ? push::Button::None : buttonOf(c); b != push::Button::None) return both(  // (Double: the Push's; double WHERE: the mouse's)
	    [&](bool d) { return PushEvent::buttonPress(b, d); }), true;
	if (open && openOnly(c, in)) return true;
	if (c == "attendre") { double v; in >> v; play(v); }
	else if (c == "mesures") {
		double n; in >> n;
		auto& t = core::Registry::get().transport;
		const int64_t to = t.tick.load() + int64_t(n * core::meter::bars(1));
		if (!t.running.load()) play(n * 2000.0);  // stopped: the time of as many bars at 120, a drone is heard too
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
		else if (k == "sons" || k == "ecoute") {  // a line of "Find a sound"; the last one listened to
			const std::string all = shell::finderSays(), s = k == "sons" ? all : all.substr(0, all.find('\n'));
			check(s.find(w) != std::string::npos, k + " « " + w + " »" + (k == "ecoute" ? " : " + s : ""));
		}
		else if (k == "obs") check(obs::state().find(w) != std::string::npos, "obs : " + obs::state());
		else if (k == "vu") {
			const bool no = w.rfind("pas ", 0) == 0;
			if (no) w = w.substr(4);
			math::Rect r;
			check(shell::spot(w, r) != no, "« " + w + (no ? " » n'est pas à l'écran" : " » est à l'écran"));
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
		else if (k == "bouge") {
			std::istringstream q(w);
			std::string slug; double lo, hi; q >> slug >> lo >> hi;
			for (auto& x : heard) if (auto b = before.find(x.first); x.second.first == slug && b != before.end()) {
				const double v = db(x.second.second) - db(b->second.second);
				return check(v >= lo && v <= hi, string::f("%s a bougé de %+.1f dB, entre %.0f et %.0f", slug.c_str(), v, lo, hi)), true;
			}
			check(false, slug + " pas entendue deux fois");
		}
		else if (k == "dit") {
			const size_t s = w.find(" : ");
			std::string v;
			const bool there = s != std::string::npos && shell::panelSays(w.substr(0, s), v);
			check(there && v == w.substr(s + 3), w + (there ? " (« " + v + " »)" : " (pas là)"));
		}
		else if (k == "notes") {  // "attendu notes 1 : C4 E4 G4", in the page NOTES
			const size_t s = w.find(" : ");
			const std::string n = shell::notesOf(std::atoi(w.c_str()));
			check(s != std::string::npos && n == w.substr(s + 3), "notes " + w + " (« " + n + " »)");
		}
		else if (k == "platines") {
			const bool no = w.rfind("pas ", 0) == 0;
			if (no) w = w.substr(4);
			std::string s;
			const bool ok = soon([&] { return s = shell::decksSay(), (s.find(w) != std::string::npos) != no; });
			check(ok, std::string("platines") + (no ? " sans « " : " « ") + w + " »");
			if (!ok) tell("%s", s.c_str());
		}
		else if (k == "voyant") {  // attendu voyant 90 0B 1
			std::istringstream q(w);
			std::string a, b; int on = 0; q >> a >> b >> on;
			const int at = int(std::strtol(a.c_str(), nullptr, 16)) << 8 | int(std::strtol(b.c_str(), nullptr, 16));
			int is = -1;
			check(soon([&] { return is = clavier && clavier->out.on.count(at) ? clavier->out.on[at] : -1, (is > 0) == (on > 0); }), string::f("voyant %s %s à %d", a.c_str(), b.c_str(), is));
		}
		else if (k == "piste") {
			std::istringstream q(w);
			std::string slug; int n = 0; q >> slug >> n;
			host::Item* i = item(slug);
			json_t* j = i ? e->moduleToJson(i->m) : nullptr;
			const int at = 1 + int(json_integer_value(json_object_get(json_object_get(json_object_get(j, "data"), "editor"), "element")));
			json_decref(j);
			check(i && at == n, string::f("l'éditeur de %s sur %d (attendu %d)", slug.c_str(), at, n));
		}
		else if (k == "controle") {
			std::istringstream q(w);
			int n = 0;
			q >> n;
			std::string say;
			std::getline(q >> std::ws, say);
			const std::string now = controlLine(n - 1);
			if (n <= 0) check(control::maps().empty(), string::f("aucun contrôle appris (%d)", int(control::maps().size())));
			else check(!now.empty() && now.find(say) != std::string::npos, "contrôle " + std::to_string(n) + " « " + now + " » (attendu « " + say + " »)");
		}
		else if (k == "regle") {
			std::istringstream q(w);
			std::string slug, n;
			float lo = 0.f, hi = 1.f, v = -1.f;
			q >> slug >> n >> lo >> hi;
			for (char& l : n) if (l == '_') l = ' ';
			host::Item* i = item(slug);
			if (Instrument* t = i ? dynamic_cast<Instrument*>(i->m) : nullptr)
				for (const appeng::Setting& s : appeng::settingsOf(t))
					if (s.name == n) { v = appeng::settingNow(t, s.how, s.key); break; }
			check(v >= lo && v <= hi, string::f("%s %s à %.3f (attendu %g à %g)", slug.c_str(), n.c_str(), v, lo, hi));
		}
		else if (k == "export") {
			const appeng::Export& x = appeng::Export::get();
			if (w.rfind("refus", 0) == 0) {
				const std::string say = string::trim(w.substr(5));
				check(!refused.empty() && refused.find(say) != std::string::npos, "export refusé : « " + refused + " » (attendu « " + say + " »)");
			}
			else {
				double lo = 0.0, hi = 0.0, db = -200.0; int n = 1;
				std::istringstream q(w);
				q >> lo >> hi >> n;
				if (!(q >> db)) db = -200.0;
				const Wav got = x.files.empty() ? Wav() : wavOf(x.files[0]);
				const double top = 20.0 * std::log10(std::max(got.peak, 1e-9));
				check(refused.empty() && got.seconds >= lo && got.seconds <= hi && int(x.files.size()) == n && top >= db,
				      string::f("export : %.3f s, %d fichiers, crête %.1f dB (attendu %g à %g s, %d, %g dB)", got.seconds, int(x.files.size()), top, lo, hi, n, db));
			}
		}
		else if (k == "audio") {  // "attendu audio 1 clics 96+192 in 0 loop 0 bpm 120 ch 1 | 2 ..."
			for (const double from = system::getTime(); shell::arrangementAudio() == "…" && system::getTime() - from < 30.0;) APP->window->step(), play(10), system::sleep(0.004);  // a file is being read
			const std::string now = shell::arrangementAudio();
			check(now == w, "pistes audio « " + now + " » (attendu « " + w + " »)");
		}
		else if (k == "push2") {
			const std::string now = appcore::push23Said(coreModule());
			check(w == "-" ? now.empty() : now.find(w) != std::string::npos, "Push 2 / 3 « " + now + " » (attendu « " + w + " »)");
		}
		else if (k == "clavier") {
			const std::string hears = keys::playing(), busy = keys::busy(), now = !hears.empty() ? hears : !busy.empty() ? "pris " + busy : "-";
			check(now == w, "clavier MIDI « " + now + " » (attendu « " + w + " »)");
		}
		else if (k == "autre" || k == "pareil") {
			std::istringstream q(w);
			std::string slug, n; q >> slug >> n;
			host::Item* i = item(slug);
			auto v = i ? since(n, i->id) : std::vector<std::string>{};
			for (std::string but; q >> but;)  // "sauf /data/trim": what the machine sets by itself (_ = a space)
				if (std::replace(but.begin(), but.end(), '_', ' '); but != "sauf") v.erase(std::remove_if(v.begin(), v.end(), [&](const std::string& x) { return x.rfind(but, 0) == 0; }), v.end());
			v.erase(std::remove_if(v.begin(), v.end(), [](const std::string& x) { return x.rfind("/data/genLevel", 0) == 0; }), v.end());  // how far the ear is in matching a level: no setting
			check(i && (k == "autre") == !v.empty(), slug + (k == "autre" ? " autrement que " : " comme ") + n + (v.empty() ? "" : " : " + v[0].substr(0, 120)));
		}
	}
	else if (c == "nombres") {
		std::string v;
		host::Item* i = h.find(shell::current());
		if (shell::panelSays("*", v)) tell("%s\n%s", i ? i->name.c_str() : "?", v.c_str());
	}
	else if (c == "page") {
		const std::string f = rest();
		if (!f.empty() && f.find_first_not_of("0123456789") == std::string::npos) return shell::page(std::atoi(f.c_str())), play(60), true;  // a tab of the bottom
		const std::string said = shell::pageAsk(f.c_str());
		check(true, f + " : " + (said.empty() ? std::string("rien") : said));
	}
	else if (c == "feuille") {
		std::string w; in >> std::ws, in.get(), std::getline(in, w, '"');
		math::Rect r;
		int n = 0;
		for (; n < 12 && !shell::spot(w, r) && shell::nextPage(); n++) play(120);
		check(shell::spot(w, r), "page de « " + w + " », " + std::to_string(n) + " pages");
	}
	else if (c == "si") {  // what follows, if the word is on the screen
		std::string w, d; in >> std::ws, in.get(), std::getline(in, w, '"');
		math::Rect r;
		if (shell::spot(w, r) && in >> d) return command(d, in);
	}
	else if (c == "jusqua") {
		int k; in >> k;
		const std::string w = rest();
		// The instrument and Core each draw at 60 Hz. After the turn event
		// five blocks (27 ms) may not be enough for both to show the new name.
		play(45);
		std::string shown = col(2, k - 1);
		bool ok = shown.find(w) != std::string::npos;
		for (int way : {1, -1}) {
			for (int n = 0, still = 0; n < 900 && !ok && still < 24; n++) {
				const std::string last = shown;
				turn(k - 1, way);
				for (int wait = 0; (shown = col(2, k - 1)) == last && wait < 3; wait++)
					play(12);
				still = shown == last ? still + 1 : 0;
				ok = shown.find(w) != std::string::npos;
			}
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
	else if ((c == "sauver" || c == "auto" || c == "quitter" || c == "ouvrir" || c == "neuve")
	         && !soon([&] { return h.genReady(); }, 60.)) check(false, "GEN still waiting");
	else if (c == "neuve") { ear.mods.clear(), h.newSession(), play(300); }
	else if (c == "ouvrir") { ear.mods.clear(), h.open(rest()), play(300); }
	else if (c == "sauver") {
		const std::string f = rest();
		try { APP->patch->save(f), APP->patch->path = f; } catch (Exception& x) { check(false, x.what()); }
	}
	else if (c == "auto") { APP->patch->saveAutosave(), h.autoSave(), h.keepCopy(); }
	else if (c == "quitter") { APP->patch->saveAutosave(), h.autoSave(), h.keepCopy(), h.saveSettings(), settings::save(); }
	else if (c == "vue") { const std::string s = rest(); if (s == "panneaux" || s == "pages") h.panels = s == "panneaux"; else if (s == "liens") shell::links(true); else if (s == "arr") shell::arrangement(true); else if (s == "seve") shell::seve(true); else shell::links(false), shell::arrangement(false), shell::seve(false), shell::rackView(s == "rack"); play(60); }
	else if (c == "accueil") { int n; in >> n; shell::welcome(n != 0), play(60); }
	else if (c == "aide") {  // aide 1 | 0 | mots | dit
		const std::string s = rest();
		if (s == "mots") tell("  aide %s\n", shell::helpWords().c_str());
		else if (s == "dit") tell("  aide dit : %s\n", shell::helpSaid().c_str());
		else if (s.rfind("essai ", 0) == 0) { const int n = std::atoi(s.c_str() + 6), all = shell::helpTry(n); check(n <= all, string::f("exemple %d de %d", n, all)), play(120); }
		else shell::help(s == "1"), play(120);
	}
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
		std::string k, mod; int mods = 0; in >> k;
		while (in >> mod) {
			if (mod == "ctrl") mods |= RACK_MOD_CTRL;
			else if (mod == "maj") mods |= GLFW_MOD_SHIFT;
			else if (mod == "alt") mods |= GLFW_MOD_ALT;
			else mods |= std::atoi(mod.c_str());
		}
		int key = k == "espace" ? GLFW_KEY_SPACE : k == "echap" ? GLFW_KEY_ESCAPE : k == "tab" ? GLFW_KEY_TAB : k == "f4" ? GLFW_KEY_F4 : k == "gauche" ? GLFW_KEY_LEFT : k == "droite" ? GLFW_KEY_RIGHT : k == "haut" ? GLFW_KEY_UP : k == "bas" ? GLFW_KEY_DOWN : k == "suppr" ? GLFW_KEY_DELETE : k == "entree" ? GLFW_KEY_ENTER : k == "f1" ? GLFW_KEY_F1 : std::toupper(k[0]);
		// In offline mode only play() advances GEN. Keep rendering before the
		// shortcut enters the same blocking save as the real window.
		if (!open && (mods & RACK_MOD_CTRL) && key == GLFW_KEY_S && !soon([&] { return h.genReady(); }, 60.))
			return check(false, "GEN still waiting"), true;
		// A shortcut names the printed letter. GLFW codes alone refer to US key positions.
		if ((mods & RACK_MOD_CTRL) && k.size() == 1 && (key == GLFW_KEY_Z || key == GLFW_KEY_Y)) {
			for (int code = GLFW_KEY_A; code <= GLFW_KEY_Z; ++code) {
				const char* name = glfwGetKeyName(code, 0);
				if (name && std::toupper(static_cast<unsigned char>(*name)) == key) {
					key = code;
					break;
				}
			}
		}
		for (int a : {GLFW_PRESS, GLFW_RELEASE})
			if (way == 0 || way == (a == GLFW_PRESS ? 1 : -1)) APP->event->handleKey(APP->scene->mousePos, key, 0, a, mods), play(30);
	}
	else if (c == "texte") { for (unsigned char ch : rest()) APP->event->handleText(APP->scene->getMousePos(), ch); play(60); }  // ASCII, where the cursor is
	else if (c == "clic" || c == "double" || c == "survol" || c == "maintenir" || c == "glisser" || c == "molette" || c == "lieu") {
		Vec at;
		std::string word;
		if (!where(in, at, word)) return check(false, "« " + word + " » n'est pas à l'écran"), true;
		float a = 0.f, b = 0.f;
		if (c == "glisser") in >> a >> b;
		else if (c == "maintenir" || c == "molette") in >> a;
		else if (c == "survol" && !(in >> a)) a = 60.f, in.clear();
		int button = GLFW_MOUSE_BUTTON_LEFT, mods = 0;
		for (std::string w; in >> w;) {
			if (w == "d") button = GLFW_MOUSE_BUTTON_RIGHT;
			else if (w == "maj") mods |= GLFW_MOD_SHIFT;
			else if (w == "ctrl") mods |= GLFW_MOD_CONTROL;
			else if (w == "alt") mods |= GLFW_MOD_ALT;
		}
		if (c == "lieu") return true;
		auto press = [&](int action, double ms) { APP->event->handleButton(mouse.pos, button, action, mods), play(ms); };
		move(at);
		mouse.mods = mods;
		if (c == "clic") press(GLFW_PRESS, 45), press(GLFW_RELEASE, 60);
		else if (c == "double") press(GLFW_PRESS, 6), press(GLFW_RELEASE, 6), press(GLFW_PRESS, 6), press(GLFW_RELEASE, 60);
		else if (c == "survol") play(a);
		else if (c == "maintenir") {  // the widgets count a hold on the clock of the wall
			press(GLFW_PRESS, 0);
			for (const double t = system::getTime() + a * 1e-3; system::getTime() < t;) play(5.0), system::sleep(0.004);
			press(GLFW_RELEASE, 60);
		}
		else if (c == "molette") for (int k = 0; k < std::abs(int(a)); k++) APP->event->handleScroll(mouse.pos, Vec(0.f, a > 0.f ? 50.f : -50.f)), play(24);
		else {
			press(GLFW_PRESS, 24);
			move(word.empty() ? Vec(a, b) : at.plus(Vec(a, b)), 12);
			press(GLFW_RELEASE, 60);
		}
		mouse.mods = 0;
		if (open) mouse.on = false;  // the hand of who plays has it back
	}
	else if (c == "capture") { play(60), APP->window->screenshot(rest()); }
	else if (c == "lecture") { int v; in >> v; core::Registry::get().transport.askRun(v != 0), play(30); }
	else if (c == "bpm") { float v; in >> v; core::Registry::get().transport.askBpm(v), play(30); }
	else if (c == "message") tell("  message : %s\n", h.noticeText.c_str());
	else if (c == "obs") h.obs = rest() == "1", play(200), tell("  obs : %s\n", obs::state().c_str());
	else if (c == "charge") {
		tell("  calcul %.1f %% pire %.1f %%", appeng::meter().average.load() * 100.f, appeng::meter().worst.load() * 100.f);
		for (host::Item& i : h.items) if (auto* s = appeng::slotOf(i.m)) tell("  %s %.1f", i.name.c_str(), s->load * 100.f);
		tell("\n");
	}
	else if (c == "courbes") {  // no module plays between two play()
		const std::string only = rest();
		const host::Item* one = only.empty() ? nullptr : item(only);
		if (!only.empty() && !one) return check(false, "pas de " + only), true;
		for (host::Item& i : h.items) {
			auto* inst = i.core ? nullptr : dynamic_cast<Instrument*>(i.m);
			if (!inst || (one && one != &i)) continue;
			int absent = 0, deaf = 0, late = 0;
			std::string faults;
			const std::vector<appeng::Setting> all = appeng::settingsOf(inst);
			for (const appeng::Setting& s : all) {
				const float was = appeng::settingRead(inst, s.how, s.key);
				auto fault = [&](const char* what, float want, float got) { faults += string::f("\n      %s : %s (%s) how %d key %d, %d crans, de %.3f à %.3f : %.3f", what, s.name.c_str(), s.where.c_str(), s.how, int(s.key), s.steps, was, want, got); };
				if (was < 0.f) { absent++, fault("absent", 0.f, was); continue; }
				const float want = s.steps ? (was > 0.5f ? 0.f : 1.f) : was > 0.5f ? 0.25f : 0.75f, close = s.steps ? 0.4f / s.steps : 0.02f;
				auto there = [&](float v) { return std::fabs(appeng::settingRead(inst, s.how, s.key) - v) <= close; };
				appeng::settingWrite(inst, s.how, s.key, want);
				if (!there(want)) {
					const float got = appeng::settingRead(inst, s.how, s.key);
					play(20);
					there(want) ? (late++, fault("plus tard", want, got)) : (deaf++, fault("sourd", want, appeng::settingRead(inst, s.how, s.key)));
				}
				appeng::settingWrite(inst, s.how, s.key, was);
				if (!there(was)) play(20);
			}
			tell("  %s : %d réglages, %d absents, %d sourds, %d plus tard%s\n", i.name.c_str(), int(all.size()), absent, deaf, late, faults.c_str());
			play(40);
		}
	}
	else if (c == "dessin") {
		int n = 60; in >> n;
		std::vector<double> ms;
		for (int k = 0; k < n; k++) {
			play(28);
			const double t = system::getTime();
			APP->window->step(), h.refresh();
			ms.push_back((system::getTime() - t) * 1e3);
		}
		std::sort(ms.begin(), ms.end());
		if (!ms.empty()) tell("  dessin : %.1f ms l'image du milieu, %.1f ms à 95 %%\n", ms[ms.size() / 2], ms[size_t(ms.size() * 0.95)]);
	}
#ifdef _WIN32
	else if (c == "memoire") { PROCESS_MEMORY_COUNTERS_EX p{}; K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&p), sizeof(p)); tell("  mémoire %.1f Mo\n", p.PrivateUsage / 1048576.0); }
#else
	else if (c == "memoire") tell("  mémoire %.1f Mo\n", held() / 1048576.0);
#endif
	else if (c == "xl") { int v; in >> v; if (!xl) midi::addDriver(-77, xl = new FakeXl); xl->plugged = v != 0; }
	else if (c == "xlmsg") {
		midi::Message m;
		m.bytes.clear();
		for (std::string b; in >> b;) m.bytes.push_back(uint8_t(std::strtoul(b.c_str(), nullptr, 16)));
		if (xl && xl->plugged) xl->in[1].onMessage(m);
		play(12);
	}
	else if (c == "clavier") { int v; in >> v; if (!clavier) midi::addDriver(77, clavier = new FakeKeys); clavier->state = v; if (const std::string n = rest(); !n.empty()) clavier->name = n; }
	else if (c == "platines") tell("%s", shell::decksSay().c_str());
	else if (c == "deposer") {  // deposer WHERE FILE...: as a drop of the system on the window
		Vec at;
		std::string word;
		std::vector<std::string> files;
		if (!where(in, at, word)) return check(false, "« " + word + " » n'est pas à l'écran"), true;
		for (std::string f; in >> f;) files.push_back(system::getAbsolute(f));
		move(at), APP->event->handleDrop(mouse.pos, files);
		const double from = system::getTime();
		do APP->window->step(), play(10), system::sleep(0.004);
		while (system::getTime() - from < 0.5);
		tell("  message : %s\n", h.noticeText.c_str());
	}
	else if (c == "sons") {  // sons FOLDER: "Find a sound" looks in this folder alone; until all of it was heard
		shell::finderOnly(system::getAbsolute(rest()));
		const double from = system::getTime();
		do APP->window->step(), play(10), system::sleep(0.004);
		while (!shell::finderReady() && system::getTime() - from < 120.0);
		check(shell::finderReady(), string::f("sons lus en %.1f s", system::getTime() - from));
		tell("%s", shell::finderSays().c_str());
	}
	else if (c == "disque") {  // disque FILE DECK: the piece on a deck of CONFLUENCE, 1 to 4
		std::string f;
		int d = 1;
		in >> f >> d;
		shell::decksPut(system::getAbsolute(f), d - 1);
		const double from = system::getTime();
		do APP->window->step(), play(10), system::sleep(0.004);
		while (shell::decksWait() && system::getTime() - from < 30.0);
		play(60);
		tell("%s", shell::decksSay().c_str());
	}
	else if (c == "modele" || c == "separer" || c == "notes" || c == "verser" || c == "lacher") {
		// modele FILE: the model of the stems (Deezer's archive, or ours). separer DECK: its piece taken apart
		// notes FILE DECK parts|melody|bass|drums [16]: a MIDI file. verser DECK BARS PART SLUG: its notes into the steps of a machine
		// lacher DECK stems|notes: given up. Each waits for the end of the work, but "separer DECK suite" and "notes ... suite".
		std::string f, w, slug;
		bool wait = true;
		int d = 1, n = 1;
		if (c == "modele") in >> f, shell::decksModel(system::getAbsolute(f));
		else if (c == "separer") in >> d >> w, wait = w != "suite", shell::decksApart(d - 1);
		else if (c == "lacher") in >> d >> w, wait = false, shell::decksDrop(d - 1, w == "notes");
		else if (c == "notes") {
			bool six = false;
			in >> f >> d >> w;
			while (in >> slug) six = six || slug == "16", wait = wait && slug != "suite";
			shell::decksNotes(system::getAbsolute(f), d - 1, w, six);
		}
		else {
			in >> d >> n >> w >> slug;
			if (host::Item* i = item(slug)) shell::decksPour(d - 1, n, w, i->id);
		}
		const double from = system::getTime();
		do APP->window->step(), play(10), system::sleep(0.004);
		while (wait && shell::decksWait() && system::getTime() - from < 60.0);
		play(60);
	}
	else if (c == "push2") {
		std::string w, f; in >> w;
		if (w == "essai") { int v = 0; in >> v; push::trial23() = v != 0; }
		else {
			std::getline(in >> std::ws, f);
			push::pretend().model = std::atoi(w.c_str());
			if (push::pretend().model >= 2) push::pretend().folder = system::getAbsolute(f), system::createDirectories(push::pretend().folder);
		}
		appcore::push23Look(coreModule());
	}
	else if (c == "push2msg") {
		std::vector<uint8_t> m;
		for (std::string b; in >> b;) m.push_back(uint8_t(std::strtoul(b.c_str(), nullptr, 16)));
		appcore::push23Message(coreModule(), m);
		play(12);
	}
	else if (c == "midi") {
		midi::Message m;
		m.bytes.clear();
		for (std::string b; in >> b;) m.bytes.push_back(uint8_t(std::strtoul(b.c_str(), nullptr, 16)));
		if (clavier && clavier->state == 1) clavier->in.onMessage(m);
		play(12);
	}
	else if (c == "audio") {  // audio FILE TRACK BAR: dropped there, from 1; track 0: a new one
		std::string f;
		int track = 0, bar = 1;
		in >> f >> track >> bar;
		shell::arrangementLay(system::getAbsolute(f), track - 1, bar - 1);
		const double from = system::getTime();
		do APP->window->step(), play(10), system::sleep(0.004);
		while (shell::arrangementAudio() == "…" && system::getTime() - from < 30.0);
		tell("  pistes audio : %s\n  message : %s\n", shell::arrangementAudio().c_str(), h.noticeText.c_str());
	}
	else if (c == "export") {
		std::string f;
		in >> f;
		bool song = true, loop = false, machines = false;
		int at[2] = {0, 0}, n = 0, fw = 0, fh = 0;
		for (std::string w; in >> w;) {
			if (w == "machines") machines = true;
			else if (w == "film") fw = 1920, fh = 1080;
			else if (w == "debout") fw = 1080, fh = 1920;
			else if (w == "boucle") loop = true;
			else if (w == "prise") song = false;
			else if (n < 2) at[n++] = std::atoi(w.c_str());
		}
		const int bar = song ? appeng::Arrangement::get().song.bar : appeng::Arrangement::get().take.s.bar;
		const std::string dir = system::getDirectory(f);
		refused = shell::exportStart(song, n == 2 ? (at[0] - 1) * bar : 0, n == 2 ? at[1] * bar : 0, loop, machines, dir.empty() ? "." : dir, system::getStem(f), fw, fh);
		if (!refused.empty()) return tell("  export refusé : %s\n", refused.c_str()), true;
		const double from = system::getTime();
		while (shell::exporting()) {
			if (system::getTime() - from > 900.0) shell::exportCancel();
			APP->window->step(), system::sleep(0.004);
		}
		const appeng::Export& x = appeng::Export::get();
		if (x.files.empty()) refused = x.said;
		tell("  export : %s\n", x.said.c_str());
		if (!x.film.empty()) tell("    film %s : %.1f Mo\n", system::getFilename(x.film).c_str(), double(system::getFileSize(x.film)) / 1048576.0);
		for (const std::string& p : x.files) {
			const Wav got = wavOf(p);
			tell("    %s : %.3f s, crête %.1f dB\n", system::getFilename(p).c_str(), got.seconds, 20.0 * std::log10(std::max(got.peak, 1e-9)));
		}
		tell("    écrit en %.1f s, %.1f fois plus vite que le jeu\n", x.seconds() / std::max(x.speed(), 1e-6), x.speed());
		h.refresh(), play(30);
	}
	else if (c == "controle" || c == "controles") {
		const std::string s = c == "controle" ? rest() : std::string();
		if (s == "apprendre") control::learn(true);
		else if (s == "fini") control::learn(false);
		else if (s == "oublier") control::forget(-1);
		else if (s == "relire") {
			json_t* j = control::save();
			control::forget(-1), control::load(j);
			json_decref(j);
		}
		if (!s.empty()) play(60);
		tell("  %s\n", control::says().c_str());
		for (int n = 0; n < int(control::maps().size()); n++) tell("    %s = %s\n", controlLine(n).c_str(), control::view(n).value.c_str());
	}
	else if (c == "xletat") { const auto x = appcore::xl(coreModule()); tell("  xl : état %d, %s, mode %s, %d appris, envoyés %ld\n", int(x.state), x.model.c_str(), appcore::xlModeName(x.mode), x.learnt, xl ? xl->sent.load() : 0); }
	else if (c == "param" || c == "valeur") {
		std::string s, n; in >> s >> n;
		host::Item* i = item(s);
		if (!i) return check(false, "pas de " + s), true;
		for (char& k : n) if (k == '_') k = ' ';
		for (size_t k = 0; k < i->m->paramQuantities.size(); k++)
			if (engine::ParamQuantity* q = i->m->paramQuantities[k]; q && (q->name == n || q->name.rfind(n + " (", 0) == 0)) {  // "Tension (the strip...)"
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
	if (c == "rythme" || c == "wav" || c == "xl" || c == "xlmsg" || c == "clavier" || c == "midi" || c == "push2" || c == "push2msg" || c == "export" || c == "quitter") { check(false, c + " : pas par la porte"); return true; }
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
	static const std::set<std::string> reads = {"etat", "reglages", "gestes", "son", "prise", "ecran", "pads", "leds", "photo", "diff", "attendu", "attendre", "mesures", "message", "charge", "memoire", "valeur", "xletat", "capture", "dire", "dessin"};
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
