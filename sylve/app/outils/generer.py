"""Les quelques sources de Rack que l'appli change, écrites dans build_app/gen (rien n'est modifié dans le clone)."""
import sys, os
rack, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
def put(name, s):
    p = os.path.join(out, name)
    if os.path.exists(p) and open(p, encoding="utf-8").read() == s: return
    open(p, "w", encoding="utf-8", newline="\n").write(s)
def rep(s, a, b, n=1):
    assert s.count(a) >= 1, a
    return s.replace(a, b) if n == 0 else s.replace(a, b, n)
src = lambda f: open(os.path.join(rack, "src", f), encoding="utf-8").read().replace("\r\n", "\n")

s = src("patch.cpp")
s = rep(s, "#include <patch.hpp>", "#include <patch.hpp>\n#include \"host/StaticPlugin.hpp\"")
s = rep(s, "	checkUnavailableModulesJson(rootJ);\n", "	host::noteMissing(rootJ);\n")
s = rep(s, "	json_object_set_new(rootJ, \"version\", versionJ);\n", "	json_object_set_new(rootJ, \"version\", versionJ);\n	json_object_set_new(rootJ, \"sylve\", json_true());  // written by the application (host::ours)\n")

s = rep(s, "	json_t* engineJ = APP->engine->toJson();\n", "	host::arrangementSave(rootJ);\n	json_t* engineJ = APP->engine->toJson();\n")
s = rep(s, "void Manager::clear() {\n", "void Manager::clear() {\n	host::arrangementLoad(NULL);\n")
s = rep(s, "	host::noteMissing(rootJ);\n\n	fromJson(rootJ);\n", "	host::noteMissing(rootJ);\n\n	fromJson(rootJ);\n	host::arrangementLoad(rootJ);  // after: fromJson() begins with clear(), which empties it\n")
s = rep(s, 'asset::user("patches")', 'asset::user("Sessions")', 0)
s = rep(s, '"Untitled.vcv"', '"Session.vcv"', 0)
put("patch.cpp", s)

s = src("window/Window.cpp")
s = rep(s, 'std::string windowTitle = APP_NAME + " " + APP_EDITION_NAME + " " + APP_VERSION;', 'std::string windowTitle = "Sylve";')
s = rep(s, "	glfwSwapBuffers(win);\n\n	// Limit", "	if (glfwGetWindowAttrib(win, GLFW_ICONIFIED))\n		system::sleep(0.02);  // nothing to show: the machines' services only\n	else\n		glfwSwapBuffers(win);\n\n	// Limit")
s = rep(s, "	glfwShowWindow(win);", "	if (std::getenv(\"SYLVE_ESSAI\")) glfwSetWindowAttrib(win, GLFW_FOCUS_ON_SHOW, GLFW_FALSE), glfwSetWindowPos(win, -20000, 0);  // a test takes neither the keyboard nor the screen\n	glfwShowWindow(win);")
s = rep(s, "glfwCreateWindow(1024, 720,", "glfwCreateWindow(1500, 860,")
s = rep(s, "double lastFrameDuration = NAN;", "double lastFrameDuration = 0.0;")  # NaN la premiere image : les minuteries des machines (la recherche de la XL) y restaient
s = rep(s, "WINDOW_SIZE_MIN = math::Vec(640, 480)", "WINDOW_SIZE_MIN = math::Vec(1000, 640)")
# la souris d'un script (app/host/Robot.cpp) à la place de la vraie, par le même chemin ; le curseur de Windows n'est alors pas touché
s = rep(s, "#include <window/Window.hpp>\n", "#include <window/Window.hpp>\n#include \"host/Robot.hpp\"\n")
s = rep(s, "	int width, height;\n	glfwGetWindowSize(win, &width, &height);\n	float ratio = window->pixelRatio / window->windowRatio;\n", """	if (robot::mouse.on) {
		const math::Vec to = robot::mouse.pos, by = to.minus(robot::mouse.last);
		robot::mouse.last = to;
		if (!window->internal->cursorLocked)
			window->internal->lastMousePos = to;
		APP->event->handleHover(window->internal->lastMousePos, by);
		return;
	}

	int width, height;
	glfwGetWindowSize(win, &width, &height);
	float ratio = window->pixelRatio / window->windowRatio;
""")
s = rep(s, "	glfwGetCursorPos(win, &internal->cursorLockedPosX, &internal->cursorLockedPosY);\n	internal->cursorLocked = true;\n", "	internal->cursorLocked = true;\n	if (robot::mouse.on)\n		return;\n	glfwGetCursorPos(win, &internal->cursorLockedPosX, &internal->cursorLockedPosY);\n")
s = rep(s, "	// Restore cursor position when locked\n", "	if (robot::mouse.on) {\n		internal->cursorLocked = false;\n		return;\n	}\n	// Restore cursor position when locked\n")
s = rep(s, "int Window::getMods() {\n	int mods = 0;\n", "int Window::getMods() {\n	if (robot::mouse.on)\n		return robot::mouse.mods;\n	int mods = 0;\n")
put("Window.cpp", s)

s = src("app/RackScrollWidget.cpp")
s = rep(s, "		APP->scene->menuBar->hide();\n", "")
s = rep(s, "scrollBox.grow(box.size.mult(0.9))", "scrollBox.grow(box.size.mult(0.5))")
s = rep(s, "	hideScrollbars = APP->window->isFullScreen();\n", "")  # la fenêtre de l'appli en décide
put("RackScrollWidget.cpp", s)

s = src("asset.cpp")
s = rep(s, '"Rack" + APP_VERSION_MAJOR', '"Sylve"', 0)
s = rep(s, 'oldUserDir = system::join(documentsDir, "Sylve");', '')
put("asset.cpp", s)

# --- les menus : une ligne à flèche s'ouvre au clic et reste, un menu plus haut que l'écran défile, des lignes plus grandes
s = src("ui/MenuItem.cpp")
s = rep(s, "#include <ui/MenuOverlay.hpp>\n", "#include <ui/MenuOverlay.hpp>\n#include <system.hpp>\n#include \"ui/MenuLook.hpp\"\n")
s = rep(s, "void MenuItem::draw(const DrawArgs& args) {", """/// The menu opened by a click: only another row that opens one takes its place.
static Menu* pinned = NULL;
/// The row under the mouse while the menu of another one is open: it waits, the mouse may only be passing.
static MenuItem* waiting = NULL;
static double waitingSince = 0.0;

/// Opened by a click, or on the way to one that was.
static bool isKept(Menu* menu) {
	for (; menu; menu = menu->childMenu)
		if (menu == pinned)
			return true;
	return false;
}

static void openChild(MenuItem* item, Menu* menu, Menu* child) {
	if (pinned && pinned == menu->childMenu)
		pinned = menu;  // the menus before it stay kept
	if (pinned == child)
		pinned = NULL;  // the address of one closed long ago
	menu->activeEntry = child ? item : NULL;
	if (child)
		child->box.pos = menu->box.pos.plus(item->box.getTopRight());
	menu->setChildMenu(child);
	if (!child)
		return;
	child->step();  // its size
	const float left = menu->box.pos.x - child->box.size.x;
	if (menu->box.getRight() + child->box.size.x > menu->parent->box.size.x && left >= 0.f)
		child->box.pos.x = left;  // no room at the right: beside the menu all the same, never over it
}


void MenuItem::draw(const DrawArgs& args) {""")
s = rep(s, "BND_LABEL_FONT_SIZE", "menulook::kFont", 0)
s = rep(s, "bndIconLabelValue(vg, offset + 0.0, 0.0,", "bndIconLabelValue(vg, offset + 0.0, menulook::down(box.size.y),", 0)
s = rep(s, "bndIconLabelValue(vg, x, 0.0,", "bndIconLabelValue(vg, x, menulook::down(box.size.y),")
s = rep(s, "bndLabelWidth(vg, -1, ", "menulook::width(vg, ", 0)
s = rep(s, "bndLabelWidth(APP->window->vg, -1, ", "menulook::width(APP->window->vg, ", 0)
s = rep(s, "	box.size.x += 10.0;\n\n	Widget::step();\n", """	box.size.x += 10.0;

	if (waiting == this) {
		Menu* menu = dynamic_cast<Menu*>(parent);
		const bool kept = menu && isKept(menu->childMenu);
		if (!menu || APP->event->hoveredWidget != this)
			waiting = NULL;
		else if (system::getTime() - waitingSince > (kept ? 0.5 : 0.2)) {
			waiting = NULL;
			Menu* child = createChildMenu();
			if (child || !kept)
				openChild(this, menu, child);
		}
	}
	Widget::step();
""")
a0 = s.index("	parentMenu->activeEntry = NULL;\n")
a1 = s.index("}\n\nvoid MenuItem::onDragDrop")
s = s[:a0] + """	waiting = NULL;
	if (parentMenu->childMenu && parentMenu->activeEntry == this)
		return;
	if (parentMenu->childMenu)
		waiting = this, waitingSince = system::getTime();
	else
		openChild(this, parentMenu, createChildMenu());
""" + s[a1:]
s = rep(s, "		int mods = APP->window->getMods();\n		doAction(", """		Menu* menu = dynamic_cast<Menu*>(parent);
		// A row that opens a menu: the click opens it and leaves it open.
		if (menu && !(menu->childMenu && menu->activeEntry == this))
			if (Menu* child = createChildMenu())
				openChild(this, menu, child);
		if (menu && menu->childMenu && menu->activeEntry == this) {
			pinned = menu->childMenu;
			waiting = NULL;
			return;
		}
		int mods = APP->window->getMods();
		doAction(""")
put("MenuItem.cpp", s)

s = src("ui/MenuLabel.cpp")
s = rep(s, "#include <context.hpp>\n", "#include <context.hpp>\n#include \"ui/MenuLook.hpp\"\n")
s = rep(s, "bndMenuLabel(args.vg, 0.0, 0.0, box.size.x, box.size.y, -1, text.c_str());", "bndIconLabelValue(args.vg, 0.0, menulook::down(box.size.y), box.size.x, box.size.y, -1, bndGetTheme()->menuTheme.textColor, BND_LEFT, menulook::kFont, text.c_str(), NULL);")
s = rep(s, "bndLabelWidth(APP->window->vg, -1, ", "menulook::width(APP->window->vg, ")
put("MenuLabel.cpp", s)
s = src("ui/MenuEntry.cpp")
s = rep(s, "#include <ui/MenuEntry.hpp>\n", "#include <ui/MenuEntry.hpp>\n#include \"ui/MenuLook.hpp\"\n")
s = rep(s, "BND_WIDGET_HEIGHT", "menulook::kRow")
put("MenuEntry.cpp", s)

s = src("ui/Menu.cpp")
s = rep(s, "#include <ui/Menu.hpp>\n", "#include <ui/Menu.hpp>\n#include <app/Scene.hpp>\n#include <context.hpp>\n#include <window/Window.hpp>\n")
s = rep(s, "	assert(parent);\n	box = box.nudge(parent->box.zeroPos());\n", """	assert(parent);
	// Higher than the screen: it slides while the mouse is against the edge.
	if (box.size.y > parent->box.size.y && APP->scene) {
		const math::Vec m = APP->scene->getMousePos();
		if (m.x >= box.pos.x && m.x < box.getRight()) {
			const float by = 700.f * std::min(0.05, APP->window->getLastFrameDuration());
			if (m.y < kEdge)
				box.pos.y += by;
			else if (m.y > parent->box.size.y - kEdge)
				box.pos.y -= by;
		}
	}
	box = box.nudge(parent->box.zeroPos());
""")
s = rep(s, "Menu::Menu() {", """/// The band at the edge of the screen where a menu higher than it slides.
static const float kEdge = 26.f;

/// What is left above or below the screen.
static void drawMore(NVGcontext* vg, float y, float w, bool up) {
	const NVGcolor in = bndGetTheme()->menuTheme.innerColor, out = nvgTransRGBAf(in, 0.f);
	nvgBeginPath(vg);
	nvgRect(vg, 1, y, w - 2, kEdge);
	nvgFillPaint(vg, up ? nvgLinearGradient(vg, 0, y + kEdge * 0.6f, 0, y + kEdge, in, out) : nvgLinearGradient(vg, 0, y + kEdge * 0.4f, 0, y, in, out));
	nvgFill(vg);
	const float x = w / 2, m = y + kEdge / 2, d = up ? -4.f : 4.f;
	nvgBeginPath(vg);
	nvgMoveTo(vg, x - 7, m - d), nvgLineTo(vg, x + 7, m - d), nvgLineTo(vg, x, m + d);
	nvgClosePath(vg);
	nvgFillColor(vg, bndGetTheme()->menuTheme.textSelectedColor);
	nvgFill(vg);
}


Menu::Menu() {""")
s = rep(s, "	Widget::draw(args);\n}", """	Widget::draw(args);
	if (parent && box.pos.y < -0.5f)
		drawMore(args.vg, -box.pos.y, box.size.x, true);
	if (parent && box.getBottom() > parent->box.size.y + 0.5f)
		drawMore(args.vg, parent->box.size.y - box.pos.y - kEdge, box.size.x, false);
}""")
put("Menu.cpp", s)
import re
h = open(os.path.join(rack, "include", "rack.hpp"), encoding="utf-8").read().replace("\r\n", "\n")
os.makedirs(os.path.join(out, "inc"), exist_ok=True)
put("inc/rack.hpp", re.sub(r"(?m)^#define PRIVATE .*$", "#define PRIVATE", h))  # l'appli EST Rack : ses fonctions internes lui sont ouvertes
print("générés :", ", ".join(sorted(os.listdir(out))))
