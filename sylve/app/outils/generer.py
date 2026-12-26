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

# --- les menus : une ligne à flèche s'ouvre au clic et reste ouverte (Rack ne l'ouvre qu'au survol, et le clic ferme tout)
s = src("ui/MenuItem.cpp")
s = rep(s, "#include <ui/MenuOverlay.hpp>\n", "#include <ui/MenuOverlay.hpp>\n#include <system.hpp>\n")
s = rep(s, "void MenuItem::draw(const DrawArgs& args) {", """/// The menu opened by a click: only another row that opens one takes its place.
static Menu* pinned = NULL;
/// The row under the mouse while a menu kept by a click is open: it waits, the mouse may only be passing.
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
}


void MenuItem::draw(const DrawArgs& args) {""")
s = rep(s, "	box.size.x += 10.0;\n\n	Widget::step();\n", """	box.size.x += 10.0;

	if (waiting == this) {
		Menu* menu = dynamic_cast<Menu*>(parent);
		if (!menu || APP->event->hoveredWidget != this)
			waiting = NULL;
		else if (system::getTime() - waitingSince > 0.5) {
			waiting = NULL;
			if (Menu* child = createChildMenu())
				openChild(this, menu, child);
		}
	}
	Widget::step();
""")
a0 = s.index("	parentMenu->activeEntry = NULL;\n")
a1 = s.index("}\n\nvoid MenuItem::onDragDrop")
s = s[:a0] + """	waiting = NULL;
	if (isKept(parentMenu->childMenu)) {
		if (parentMenu->activeEntry != this)
			waiting = this, waitingSince = system::getTime();
		return;
	}
	openChild(this, parentMenu, createChildMenu());
""" + s[a1:]
s = rep(s, "		int mods = APP->window->getMods();\n		doAction(", """		Menu* menu = dynamic_cast<Menu*>(parent);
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
import re
h = open(os.path.join(rack, "include", "rack.hpp"), encoding="utf-8").read().replace("\r\n", "\n")
os.makedirs(os.path.join(out, "inc"), exist_ok=True)
put("inc/rack.hpp", re.sub(r"(?m)^#define PRIVATE .*$", "#define PRIVATE", h))  # l'appli EST Rack : ses fonctions internes lui sont ouvertes
print("générés :", ", ".join(sorted(os.listdir(out))))
