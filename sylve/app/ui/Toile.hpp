#pragma once
// The drawing of a page of a machine: the page (res/pages, JavaScript) writes it as a text of a few SVG shapes, this
// reads the text once and lays it down with NanoVG as often as asked, and says which zone of it is under the mouse.
// What it knows is what the pages use: rect, circle, ellipse, path, text, image, g, clipPath (a rect), gradients
// (vertical or round), one shadow ("om") and one glow ("lu"). The rest is noted in `unknown`. No Rack header.
#include <nanovg.h>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace toile {

enum Hand : uint8_t { HAND_NONE, HAND_CLICK, HAND_UP_DOWN, HAND_SIDEWAYS, HAND_CROSS };

/// The pictures of the gradients, kept from a drawing to the next (one per window).
struct Shades {
	std::unordered_map<std::string, int> image;
	void clear(NVGcontext* vg) {
		for (auto& i : image) nvgDeleteImage(vg, i.second);
		image.clear();
	}
};

class Drawing {
public:
	/// Reads `s`, in place of what was there.
	void read(const char* s, size_t n);
	/// `over`: the zone under the mouse, a little brighter. `picture`: the NanoVG image of a name, 0 = none yet, OPEN = it is
	/// laid under the drawing (box below): nothing is left at its place, what comes after goes over it.
	void draw(NVGcontext* vg, int font, Shades& shades, int over = -1, const std::function<int(const std::string&)>& picture = nullptr) const;
	/// The zone at a point (its number in the page's list), -1 = none.
	int at(float x, float y) const;
	/// Every zone at a point, the one on top first (what is carried goes to the first that takes it).
	std::vector<int> under(float x, float y) const;
	Hand hand(int zone) const { return zone >= 0 && zone < int(hands_.size()) ? Hand(hands_[zone]) : HAND_NONE; }
	/// The box of the first text that says `word` (tests, the help): false = not there.
	bool find(const std::string& word, float out[4], int nth = 1) const;
	/// The box of a zone, all it draws but its words. False: it is not drawn.
	bool box(int zone, float out[4]) const;
	static constexpr int OPEN = -1;
	/// The box of the picture of that name. False: the page does not show it.
	bool picture(const std::string& name, float out[4]) const;
	/// The zone the first text that says `word` is in, -1 = none.
	int saying(const std::string& word) const;
	size_t shapes() const { return shape_.size(); }
	std::vector<std::string> unknown;

	struct Tf { float m[6] = {1, 0, 0, 1, 0, 0}; };

private:
	enum Kind : uint8_t { RECT, ELLIPSE, PATH, TEXT, IMAGE };
	enum { NO_PAINT = -1, FLAT = -2 };
	struct Paint { int from = NO_PAINT; NVGcolor c = {}; };  // `from` >= 0: a gradient, by its name
	struct Stop { float at; NVGcolor c; };
	struct Gradient { bool round = false; float cx = 0.5f, cy = 0.5f, r = 0.5f; std::vector<Stop> stop; std::string key; };
	struct Clip { int up = -1, name = -1, tf = 0; };
	struct Shape {
		Kind kind = RECT;
		uint8_t align = 0;       // text: 0 start, 1 middle, 2 end
		bool roundCap = false, glow = false, shadow = false, deaf = false, slice = false;
		int tf = 0, clip = -1, zone = -1;
		float x = 0, y = 0, w = 0, h = 0, r = 0;  // a circle, an ellipse: centre, radii in w and h; a text: its size in h; a path: its box
		float width = 1, dash = 0, gap = 0, alpha = 1, letter = 0, word = 0;
		Paint fill, stroke;
		int from = 0, count = 0;  // the commands of the path, the letters of the text, the name of the picture
	};
	struct Cmd { char c; float v[6]; };  // M L C Z, absolute

	std::vector<Shape> shape_;
	std::vector<Cmd> cmd_;
	std::string text_;
	std::vector<Tf> tf_;
	std::vector<Clip> clip_;
	std::vector<uint8_t> hands_;
	std::vector<std::string> name_;
	std::unordered_map<std::string, int> nameOf_;
	std::unordered_map<int, Gradient> gradient_;
	struct Box { float x = 0, y = 0, w = 0, h = 0; bool set = false; };
	std::unordered_map<int, Box> window_;  // the clipPaths, by name

	int intern(const std::string& s);
	Paint paint(const char* s, size_t n);
	void path(const char* s, size_t n, Shape& out);
	void outline(NVGcontext* vg, const Shape& s) const;
	void bounds(const Shape& s, float out[4]) const;
	void fillWith(NVGcontext* vg, const Shape& s, const Paint& p, float alpha, float light, Shades& shades) const;
	void dashed(NVGcontext* vg, const Shape& s) const;
	bool holds(const Shape& s, float x, float y) const;
	bool clipped(int clip, float x, float y) const;
	void words(NVGcontext* vg, const Shape& s) const;
	void note(const std::string& s);
	void points(const Shape& s, std::vector<std::vector<std::pair<float, float>>>& out) const;
};

}  // namespace toile
