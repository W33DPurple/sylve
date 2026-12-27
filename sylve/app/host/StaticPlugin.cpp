// The application's own rack::plugin: one plugin, PushRack, linked in, with the
// ultimate machines, Push Core and the Session.
#include <rack.hpp>
#include <plugin.hpp>
#include <library.hpp>
#include "StaticPlugin.hpp"
#include <set>

using rack::plugin::Model;
using rack::plugin::Plugin;
extern Plugin* pluginInstance;
Plugin* pluginInstance = nullptr;

#define MACHINES(X) \
	X(PushCore) X(Session) X(Foret) X(Chant) X(Racine) X(Spore) X(Canopee) X(Pollen) X(Source) X(Orage) X(Rosee) \
	X(Brume) X(Friche) X(Ecorce) X(Recolte) X(Sentier) X(Seve) X(Liane) X(Epine) X(Graine) X(Atelier) X(Lisiere) X(Confluence) X(Luciole) \
	X(Turing) X(Chords) X(Keys) X(Steps) X(Chance) X(Grain) X(Keybed) X(Knobs)
#define X(m) extern Model* model##m;
MACHINES(X)
#undef X

namespace rack {
namespace plugin {

std::string pluginsPath;
std::vector<Plugin*> plugins;

void init() {
	Plugin* p = new Plugin;
	p->path = asset::system("machines");
	pluginInstance = p;
#define X(m) p->addModel(model##m);
	MACHINES(X)
#undef X
	const std::string manifest = system::join(p->path, "plugin.json");
	FILE* f = std::fopen(manifest.c_str(), "r");
	if (!f) throw Exception("Missing file: %s", manifest.c_str());
	DEFER({std::fclose(f);});
	json_error_t error;
	json_t* root = json_loadf(f, 0, &error);
	if (!root) throw Exception("%s:%d %s", manifest.c_str(), error.line, error.text);
	DEFER({json_decref(root);});
	// Only the entries of the machines linked in: Plugin::modulesFromJson refuses the others.
	json_t* all = json_object_get(root, "modules");
	json_t* kept = json_array();
	size_t i;
	json_t* m;
	json_array_foreach(all, i, m) {
		const char* slug = json_string_value(json_object_get(m, "slug"));
		if (slug && p->getModel(slug)) json_array_append(kept, m);
	}
	json_object_set_new(root, "modules", kept);
	p->fromJson(root);
	plugins.push_back(p);
}
void destroy() {
	for (Plugin* p : plugins) delete p;
	plugins.clear();
}
void settingsMergeJson(json_t*) {}

Plugin* getPlugin(const std::string& slug) {
	for (Plugin* p : plugins)
		if (p->slug == slug) return p;
	return nullptr;
}
Plugin* getPluginFallback(const std::string& slug) { return getPlugin(slug); }
Model* getModel(const std::string& pluginSlug, const std::string& modelSlug) {
	Plugin* p = getPlugin(pluginSlug);
	return p ? p->getModel(modelSlug) : nullptr;
}
Model* getModelFallback(const std::string& pluginSlug, const std::string& modelSlug) { return getModel(pluginSlug, modelSlug); }
Model* modelFromJson(json_t* j) {
	const char* p = json_string_value(json_object_get(j, "plugin"));
	const char* m = json_string_value(json_object_get(j, "model"));
	if (!p || !m) throw Exception("Module without a name in the session");
	Model* model = getModel(normalizeSlug(p), normalizeSlug(m));
	if (!model) throw Exception("Module %s/%s is not in this app", p, m);
	return model;
}
bool isSlugValid(const std::string& slug) {
	for (char c : slug)
		if (!(std::isalnum(uint8_t(c)) || c == '-' || c == '_')) return false;
	return true;
}
std::string normalizeSlug(const std::string& slug) {
	std::string s;
	for (char c : slug)
		if (std::isalnum(uint8_t(c)) || c == '-' || c == '_') s += c;
	return s;
}

}  // namespace plugin

// Rack's shop and its browser are not in the application.
namespace library {
void init() {}
void destroy() {}
bool isAppUpdateAvailable() { return false; }
bool isLoggedIn() { return false; }
std::string appVersion, appDownloadUrl, appChangelogUrl, loginStatus, updateStatus, updateSlug;
std::map<std::string, UpdateInfo> updateInfos;
float updateProgress = 0.f;
bool isSyncing = false, restartRequested = false, refreshRequested = false;
}  // namespace library
namespace app {
void browserInit() {}
}  // namespace app
}  // namespace rack

namespace host {
static std::vector<std::string> gMissing;
static bool gOurs = false;
bool ours() { return gOurs; }
void noteMissing(json_t* rootJ) {
	gOurs = json_is_true(json_object_get(rootJ, "sylve"));
	std::set<std::string> s;
	size_t i;
	json_t* m;
	json_array_foreach(json_object_get(rootJ, "modules"), i, m) {
		const char* p = json_string_value(json_object_get(m, "plugin"));
		const char* n = json_string_value(json_object_get(m, "model"));
		if (p && n && !rack::plugin::getModel(p, n)) s.insert(std::string(p) + " / " + n);
	}
	gMissing.assign(s.begin(), s.end());
}
std::vector<std::string>& missing() { return gMissing; }
}  // namespace host
