// LUCIOLE's image for another program: the size OBS asks for goes to the machine (core::ImageTap), the image comes
// back from the graphics card (Nv12.hpp) and leaves by app/host/Obs.cpp. What its menu gets of the application.
#include "Nv12.hpp"
#include "Kit.hpp"
#include "Shell.hpp"
#include "../host/Host.hpp"
#include "../host/Obs.hpp"
#include "../../src/core/ImageTap.hpp"

using namespace rack;

namespace shell {
namespace {

host::Host& H() { return host::get(); }
Nv12& live() {
	static Nv12 n;
	return n;
}
void copyAddress(bool over) {
	const std::string a = obs::address(over);
	glfwSetClipboardString(APP->window->win, a.c_str());
	H().notice("Copied: " + a + ". In OBS: Sources, +, Browser, paste it in URL, 1920 x 1080" + (over ? ", above the rest" : ""));
}

}  // namespace

void imageStep() {
	core::ImageTap& tap = core::ImageTap::get();
	if (!tap.give) {
		tap.give = [](unsigned tex, int w, int h) {
			if (live().ask(tex, w, h)) live().take(1, [&](const uint8_t* p) { obs::give(p, w, h); });
		};
		tap.menu = [](ui::Menu* menu) {
			menu->addChild(createSubmenuItem("The image in OBS, without a window", H().obs ? obs::state() : "", [](ui::Menu* m) {
				m->addChild(createMenuItem("Copy the address: the image alone", "", [] { H().obs = true, H().saveSettings(), copyAddress(false); }));
				m->addChild(createMenuItem("Copy the address: over the rest, black is see-through", "", [] { H().obs = true, H().saveSettings(), copyAddress(true); }));
				m->addChild(createMenuLabel("Paste it in OBS: Sources, +, Browser"));
				if (H().obs) m->addChild(createMenuItem("Close it", obs::state(), [] { H().obs = false, H().saveSettings(); }));
			}));
		};
	}
	obs::step(H().obs);
	int w = 0, h = 0;
	if (tap.film || !obs::wanted(w, h)) w = h = 0;
	tap.w = w, tap.h = h;
}

}  // namespace shell
