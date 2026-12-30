// The song written to files, faster than it plays (app/engine/Export.hpp): what to write, and the window
// meanwhile. Nothing else can be touched until it is over: it all goes into the file.
#include "Kit.hpp"
#include "Shell.hpp"
#include "../host/Host.hpp"
#include "../host/Keys.hpp"
#include "../engine/Export.hpp"
#include "../../src/core/ImageTap.hpp"
#include <patch.hpp>
#include <ctime>
#include <map>

using namespace rack;
using namespace kit;
using appeng::Arrangement;
using appeng::Export;

namespace shell {
namespace {

host::Host& H() { return host::get(); }
Export& E() { return Export::get(); }

/// The session and the hour: an export never takes the place of another.
std::string named() {
	char t[32];
	const std::time_t now = std::time(nullptr);
	std::strftime(t, sizeof(t), "%Y-%m-%d %Hh%M", std::localtime(&now));
	return (APP->patch->path.empty() ? std::string("Untitled") : system::getStem(APP->patch->path)) + " " + t;
}
std::string clock(double s) { return string::f("%d:%02d", int(s) / 60, int(s) % 60); }

struct Veil : widget::OpaqueWidget {
	Btn* stop;
	Veil() {
		stop = button(this, 0, 0, 130, 34, "CANCEL", [] { exportCancel(); });
		stop->enabled = [] { return !E().ending(); };
	}
	Rect card() const { return Rect(Vec(std::round((box.size.x - 560) / 2), std::round((box.size.y - 230) / 2)), Vec(560, 230)); }
	void step() override {
		stop->box.pos = card().pos.plus(Vec(406, 176));
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kGround, 0.86f), 0.f);
		const Rect c = card();
		const Vec o = c.pos;
		kit::box(a.vg, c, hex(kPanel), 10.f);
		frame(a.vg, c, hex(kLine), 10.f);
		const float p = E().progress();
		text(a.vg, o.x + 24, o.y + 34, E().ending() ? "The last sounds die away" : E().filming() ? "Writing the film" : "Writing the song", 21.f, hex(kText), NVG_ALIGN_LEFT, true);
		text(a.vg, o.x + 536, o.y + 34, string::f("%.0f %%", p * 100.f), 21.f, hex(kAccent), NVG_ALIGN_RIGHT, true);
		kit::box(a.vg, Rect(o.plus(Vec(24, 62)), Vec(512, 10)), hex(kGround), 5.f);
		if (p > 0.01f) kit::box(a.vg, Rect(o.plus(Vec(24, 62)), Vec(512 * p, 10)), hex(kAccent), 5.f);
		const double v = E().speed();
		text(a.vg, o.x + 24, o.y + 98, clock(E().seconds()) + " written" + (v > 0.0 ? string::f(", %.1f times faster than it plays", v) : std::string()), 15.f, hex(kText));
		text(a.vg, o.x + 24, o.y + 124, what, 14.f, hex(kDim), NVG_ALIGN_LEFT, false, 512.f);
		text(a.vg, o.x + 24, o.y + 193, "No sound meanwhile. Leave the Push alone. Esc: cancel", 13.f, hex(kFaint), NVG_ALIGN_LEFT, false, 370.f);
		OpaqueWidget::draw(a);
	}
	std::string what;
};
Veil* veil = nullptr;

}  // namespace

widget::Widget* createExport() { return veil = new Veil; }
bool exporting() { return E().on(); }
void exportCancel() {
	if (!E().ending()) E().cancel();
}

std::string exportStart(bool song, int32_t a, int32_t b, bool loop, bool machines, const std::string& folder, const std::string& name, int w, int h) {
	Arrangement& arr = Arrangement::get();
	Export::Job j;
	j.source = song ? Arrangement::SONG : Arrangement::TAKE;
	const arr::Song& s = song ? arr.song : arr.take.s;
	j.from = b > a ? a : 0, j.to = b > a ? b : s.len, j.loop = loop;
	j.o = H().recOpt;
	j.o.folder = folder, j.o.name = name;
	if (w > 0 && h > 0) {
		if (core::ImageTap::get().views.empty()) return "Add LUCIOLE first: the film is its image";
		j.film = makeFilm(w, h, j.o.float32);
	}
	H().refresh();
	std::map<std::string, int> seen;
	for (host::Item& i : H().items) {
		if (i.core) j.core = i.m;
		if (!i.core && (!machines || !i.sounds || i.m->isBypassed())) continue;
		std::string n = i.core ? "MASTER" : i.name;
		if (const int k = ++seen[n]; k > 1) n += " " + std::to_string(k);
		j.files.push_back({i.id, n});
	}
	const std::string no = E().start(j, H().audio, H().rec, H().rewind);
	if (!no.empty()) return no;
	keys::away(true);
	APP->event->setSelectedWidget(nullptr);
	if (veil) veil->what = name + (j.film ? ".mp4 and its .wav" : ".wav") + (j.files.size() > 1 ? string::f(", the master and %d machines", int(j.files.size()) - 1) : "") + ", in " + folder;
	return "";
}

void exportStep() {
	if (veil) veil->visible = E().on();
	if (E().step()) keys::away(false), H().notice(E().said, E().bad);
}

void exportMenu(bool song, int32_t a, int32_t b) {
	const arr::Song& s = song ? Arrangement::get().song : Arrangement::get().take.s;
	ui::Menu* m = createMenu();
	m->addChild(createMenuLabel(song ? "Write the song to a WAV, faster than it plays" : "Write what I played to a WAV, faster than it plays"));
	if (s.empty()) return m->addChild(createMenuLabel(song ? "The song is empty" : "Nothing kept yet: press play and perform"));
	auto go = [=](int32_t from, int32_t to, bool loop, bool machines, int w = 0, int h = 0) {
		const std::string no = exportStart(song, from, to, loop, machines, H().recordings(), named(), w, h);
		if (!no.empty()) H().notice(no, true);
	};
	const std::string bars = string::f("%d bars", s.bars());
	m->addChild(createMenuItem("All of it, with its tail", bars, [=] { go(0, 0, false, false); }));
	m->addChild(createMenuItem("All of it, and a file for each machine", bars, [=] { go(0, 0, false, true); }));
	if (b > a) {
		const std::string zone = string::f("bars %d to %d", a / s.bar + 1, s.ceilBar(b) / s.bar);
		m->addChild(new ui::MenuSeparator);
		m->addChild(createMenuItem("The zone, with its tail", zone, [=] { go(a, b, false, false); }));
		m->addChild(createMenuItem("The zone, and a file for each machine", zone, [=] { go(a, b, false, true); }));
		m->addChild(createMenuItem("The zone cut to the bar, a loop", zone, [=] { go(a, b, true, false); }));
		m->addChild(createMenuItem("The same, and a file for each machine", zone, [=] { go(a, b, true, true); }));
	}
	else m->addChild(createMenuItem("All of it cut to the bar, a loop", bars, [=] { go(0, 0, true, false); }));
	m->addChild(new ui::MenuSeparator);
	const bool image = !core::ImageTap::get().views.empty();
	m->addChild(createMenuLabel(image ? "A film: the sound and the image of LUCIOLE, 60 a second (MP4)" : "A film (MP4): add LUCIOLE first, it is its image"));
	auto film = [&](const std::string& what, int32_t from, int32_t to) {
		m->addChild(createMenuItem(what + ", wide", "1920 x 1080", [=] { go(from, to, false, false, 1920, 1080); }, !image));
		m->addChild(createMenuItem(what + ", upright", "1080 x 1920", [=] { go(from, to, false, false, 1080, 1920); }, !image));
	};
	film("All of it", 0, 0);
	if (b > a) film("The zone", a, b);
	m->addChild(new ui::MenuSeparator);
	m->addChild(createMenuLabel("Machine files: level, pan, mute and solo (dry)"));
	m->addChild(createMenuLabel("Channel FX, sends and master filter: master file only"));
	m->addChild(createMenuItem("Folder, format and level: page RECORDING", H().recOpt.float32 ? "32 bits" : "24 bits", [] { page(2); }));
	m->addChild(createMenuItem("Open the folder", "", [] { system::createDirectories(H().recordings()), system::openDirectory(H().recordings()); }));
}

}  // namespace shell
