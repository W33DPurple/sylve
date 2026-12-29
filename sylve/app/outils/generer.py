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
s = rep(s, "		// Dispatch to children first and zoom only if they don't consume\n		OpaqueWidget::onHoverScroll(e);\n		if (e.isConsumed())\n			return;\n",
        "		// With Ctrl, over a step or a setting too\n		if (!(mods & RACK_MOD_CTRL)) {\n			OpaqueWidget::onHoverScroll(e);\n			if (e.isConsumed())\n				return;\n		}\n")
put("RackScrollWidget.cpp", s)

s = src("asset.cpp")
s = rep(s, '"Rack" + APP_VERSION_MAJOR', '"Sylve"', 0)
s = rep(s, 'oldUserDir = system::join(documentsDir, "Sylve");', '')
put("asset.cpp", s)

# --- les menus : une ligne à flèche s'ouvre au clic et reste ; l'allure, la recherche, le défilement : app/ui/Menus.cpp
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
		child->box.pos = math::Vec(menu->box.getRight(), menu->box.pos.y + item->box.pos.y);  // beside the menu: the row under the mouse is as wide as its own text
	menu->setChildMenu(child);
	if (!child)
		return;
	child->step();  // its size
	child->box.pos.y = menu->box.pos.y + item->box.pos.y - menulook::top(child);  // its first row beside this one
	child->step();
	const float left = menu->box.pos.x - child->box.size.x;
	if (menu->box.getRight() + child->box.size.x > menu->parent->box.size.x && left >= 0.f)
		child->box.pos.x = left;  // no room at the right: beside the menu all the same, never over it
}
}  // namespace ui
}  // namespace rack
void menulook::open(ui::MenuItem* item, ui::Menu* menu, ui::Menu* child) {
	ui::openChild(item, menu, child);
	ui::pinned = child;
}
namespace rack {
namespace ui {


void MenuItem::draw(const DrawArgs& args) {""")
d0 = s.index("	BNDwidgetState state = BND_DEFAULT;\n")
d1 = s.index("}\n\nvoid MenuItem::step()")
s = s[:d0] + "	menulook::row(vg, this, offset);\n" + s[d1:]
m0 = s.index("	// HACK use APP->window->vg from the window.\n")
m1 = s.index("	box.size.x += 10.0;\n")
s = s[:m0] + "	box.size.x = menulook::rowWidth(this);\n" + s[m1:]
s = rep(s, "	box.size.x += 10.0;\n\n	Widget::step();\n", """	if (waiting == this) {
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
s = rep(s, "	bndMenuLabel(args.vg, 0.0, 0.0, box.size.x, box.size.y, -1, text.c_str());", "	menulook::label(args.vg, this);")
s = rep(s, "	// Add 10 more pixels because Retina measurements are sometimes too small\n	const float rightPadding = 10.0;\n	// HACK use APP->window->vg from the window.\n	box.size.x = bndLabelWidth(APP->window->vg, -1, text.c_str()) + rightPadding;\n", "	box.size.x = menulook::labelWidth(this);\n")
put("MenuLabel.cpp", s)
s = src("ui/MenuEntry.cpp")
s = rep(s, "#include <ui/MenuEntry.hpp>\n", "#include <ui/MenuEntry.hpp>\n#include \"ui/MenuLook.hpp\"\n")
s = rep(s, "BND_WIDGET_HEIGHT", "menulook::kRow")
put("MenuEntry.cpp", s)

s = src("ui/Menu.cpp")  # sa place, son dessin, sa molette : app/ui/Menus.cpp
s = rep(s, "#include <ui/Menu.hpp>\n", "#include <ui/Menu.hpp>\n#include \"ui/MenuLook.hpp\"\n")
s = rep(s, "	setChildMenu(NULL);\n}", "	setChildMenu(NULL);\n	menulook::gone(this);\n}")
s0 = s.index("	// Set positions of children\n")
s1 = s.index("}\n\nvoid Menu::draw")
s = s[:s0] + "	menulook::layout(this);\n" + s[s1:]
s = rep(s, "	bndMenuBackground(args.vg, 0.0, 0.0, box.size.x, box.size.y, cornerFlags);\n	Widget::draw(args);\n", "	menulook::draw(this, args);\n")
s = rep(s, "	if (parent && !parent->box.contains(box))\n		box.pos.y += e.scrollDelta.y;\n", "	menulook::wheel(this, e);\n")
put("Menu.cpp", s)
import re
h = open(os.path.join(rack, "include", "rack.hpp"), encoding="utf-8").read().replace("\r\n", "\n")
os.makedirs(os.path.join(out, "inc"), exist_ok=True)
put("inc/rack.hpp", re.sub(r"(?m)^#define PRIVATE .*$", "#define PRIVATE", h))  # l'appli EST Rack : ses fonctions internes lui sont ouvertes
print("générés :", ", ".join(sorted(os.listdir(out))))
