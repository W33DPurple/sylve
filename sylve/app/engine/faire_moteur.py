"""Engine.cpp de l'appli = celui de Rack 2.6.6 (GPL-3), ou la partie qui joue est remplacee par
app/engine/BlockCore.inl. Usage : python app/engine/faire_moteur.py <Rack> <sortie>"""
import re, sys
s = open(sys.argv[1] + "/src/engine/Engine.cpp", encoding="utf-8").read()
def cut(a, b, new):
    global s
    i = s.index(a); j = s.index(b, i)
    s = s[:i] + new + s[j:]
cut("struct EngineWorker {", "struct Engine::Internal {", "")
s = s.replace("std::vector<EngineWorker> workers;", "Core core;").replace("SpinBarrier engineBarrier;", "").replace("HybridBarrier workerBarrier;", "")
cut("/** Multiple-phase barrier based on C++", "struct Engine::Internal {", '#include "BlockTypes.inl"\n')
cut("static void Engine_relaunchWorkers", "static void Engine_refreshParamHandleCache", '#include "BlockCore.inl"\n')
s = s.replace("	Engine_relaunchWorkers(this, 0);\n", "	internal->core.stop();\n")
cut("void Engine::stepBlock(int frames) {", "void Engine::setMasterModule(Module* module) {", "void Engine::stepBlock(int frames) {\n	appeng::render(this, frames, NULL, appeng::Out());\n}\n\n\n")
# les places des machines suivent les listes
def after(sig, find, add):
    global s
    i = s.index(sig); j = s.index(find, i) + len(find)
    s = s[:j] + add + s[j:]
after("void Engine::addModule_NoLock(", "internal->modulesCache[module->id] = module;", "\n	internal->core.add(module);")
after("void Engine::removeModule_NoLock(", "internal->modulesCache.erase(module->id);", "\n	internal->core.remove(module);")
def fnend(sig, add):
    global s
    i = s.index(sig); j = s.index("\n}\n", i)
    s = s[:j] + add + s[j:]
fnend("void Engine::addCable_NoLock(", "\n	internal->core.wire(internal->cables);")
fnend("void Engine::removeCable_NoLock(", "\n	internal->core.wire(internal->cables);")
cut("void Engine::yieldWorkers() {", "\n}\n", "void Engine::yieldWorkers() {")
cut("void EngineWorker::run() {", "static void Engine_fallbackRun(", "")
cut("static void Engine_fallbackRun(", "void Engine::startFallbackThread() {", "")
cut("void Engine::startFallbackThread() {", "} // namespace engine", "void Engine::startFallbackThread() {\n\t// app/engine/Audio.cpp plays when no device does\n}\n\n\n")
s = s.replace("	internal = new Internal;\n", "	internal = new Internal;\n	appeng::gEngine = this;\n", 1)
s = s.replace("static void Engine_updateExpander_NoLock", "} }\nnamespace appeng { extern rack::engine::Engine* gEngine; }\nnamespace rack { namespace engine {\nstatic void Engine_updateExpander_NoLock", 1)
s = s.replace("	return internal->frame;", "	qt::Now* w = qt::now();\n	return internal->frame + (w ? w->offset : 0);")
for k in ("workerBarrier", "engineBarrier", "Engine_relaunchWorkers"):
    for m in re.finditer(k, s):
        print(k, "reste :", s[max(0, m.start()-150):m.end()+60].replace("\n", " | "))
open(sys.argv[2], "w", encoding="utf-8", newline="\n").write("// Produit par app/engine/faire_moteur.py, ne pas modifier.\n" + s)
