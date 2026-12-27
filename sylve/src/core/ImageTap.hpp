#pragma once
// LUCIOLE's image asked for by the application, at a size of its own: for another program (OBS: app/ui/Image.cpp)
// or for a film (app/ui/Film.cpp). Everything on the thread of the window. In Rack nobody asks.
#include <functional>
#include <vector>

namespace rack {
namespace ui {
struct Menu;
}
}  // namespace rack

namespace core {

struct ImageTap {
	struct View {
		virtual ~View() {}
		/// The image `dt` seconds after the last one, drawn now. Its texture (8 bits a colour, the first row at the bottom); 0: none.
		virtual unsigned image(int w, int h, float dt) = 0;
	};
	std::vector<View*> views;                              // the first one is the one asked
	int w = 0, h = 0;                                      // the size wanted at each frame; 0: nobody looks
	std::function<void(unsigned tex, int w, int h)> give;  // then the image goes there
	bool film = false;                                     // the images are asked for one by one, and all their detail: nothing moves in between
	std::function<void(rack::ui::Menu*)> menu;             // what the application adds to the menu of the machine
	static ImageTap& get() {
		static ImageTap t;
		return t;
	}
};

}  // namespace core
