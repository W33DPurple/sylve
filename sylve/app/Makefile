# Sylve : l'application autonome. Depuis la racine de la copie :
#   make -f app/Makefile -j3        (voir app/BUILDING.md)
RACK ?= ../appli_dep/Rack
# vide = Windows
SYS := $(filter Linux Darwin,$(shell uname -s))
ifeq ($(SYS),)
LIB := $(or $(LIB),$(shell cygpath -m -F 40)/appli_lib)
else
LIB := $(or $(LIB),$(HOME)/appli_lib)
endif
B := build_app
ifeq ($(SYS),)
CC := gcc
CXX := g++
OPT := -O3 -march=x86-64-v3 -mtune=alderlake -funsafe-math-optimizations -fno-omit-frame-pointer
COMMON := -g1 $(OPT) -MMD -MP -Wall -Wextra -Wno-unused-parameter -Wno-vla-extension -D_USE_MATH_DEFINES -DUNICODE -D_UNICODE \
  -D_WIN32_WINNT=0x0A00 -DPUSHRACK_APP -ffile-prefix-map=$(LIB)=appli_lib -I$(RACK)/include -I$(RACK)/dep/include -I$(LIB)/include
PY := python
else
# --- Linux, macOS (app/BUILDING.md) : make CC=... CXX=... pour un autre compilateur, ARCH=... pour un autre processeur
ifeq ($(filter grouped-target,$(.FEATURES)),)
$(error GNU Make 4.3 or newer is needed (macOS: brew install make, then gmake))
endif
PY := python3
CPU := $(shell uname -m)
ARCH := $(if $(filter x86_64,$(CPU)),-march=x86-64-v3,$(if $(filter Darwin,$(SYS)),-mcpu=apple-m1,-mcpu=native))
ifeq ($(SYS),Linux)
CC := gcc
CXX := g++
HERE :=
WARN := -Wall -Wextra -Wno-unused-parameter
else
CC := clang
CXX := clang++
HERE := -mmacosx-version-min=11.0
# clang refuse ce que gcc accepte (int dans des accolades de float), et arrête plus tôt les tables calculées à la compilation
WARN := -Wno-c++11-narrowing -Wno-invalid-constexpr -fconstexpr-steps=100000000 -fbracket-depth=1024
endif
OPT := -O3 $(ARCH) $(HERE) -funsafe-math-optimizations -fno-omit-frame-pointer
COMMON := -g1 $(OPT) -MMD -MP -DPUSHRACK_APP -DGLEW_NO_GLU -ffile-prefix-map=$(LIB)=appli_lib -I$(RACK)/include -I$(RACK)/dep/include -I$(LIB)/include
endif
CXXFLAGS := -std=c++17 $(COMMON)
CFLAGS := $(COMMON) -w
ifneq ($(SYS),)
CXXFLAGS += $(WARN) -include app/unix/Std.hpp
endif

RACK_SKIP := engine/Engine.cpp app/Scene.cpp app/MenuBar.cpp app/Browser.cpp app/TipWindow.cpp library.cpp network.cpp plugin.cpp \
  patch.cpp window/Window.cpp app/RackScrollWidget.cpp asset.cpp ui/MenuItem.cpp ui/MenuLabel.cpp ui/MenuEntry.cpp ui/Menu.cpp
RACK_CPP := $(patsubst $(RACK)/src/%,%,$(wildcard $(RACK)/src/*.cpp $(RACK)/src/*/*.cpp))
RACK_CPP := $(filter-out $(RACK_SKIP) core/%,$(RACK_CPP))
RACK_C := $(patsubst $(RACK)/src/%,%,$(wildcard $(RACK)/src/*.c $(RACK)/src/*/*.c))
DEP_C := nanovg/src/nanovg.c osdialog/osdialog.c osdialog/osdialog_win.c oui-blendish/blendish.c pffft/pffft.c pffft/fftpack.c tinyexpr/tinyexpr.c
ifneq ($(SYS),)
DEP_C := $(filter-out osdialog/osdialog_win.c,$(DEP_C)) $(if $(filter Linux,$(SYS)),osdialog/osdialog_zenity.c)
endif
GEN := Engine patch Window RackScrollWidget asset MenuItem MenuLabel MenuEntry Menu
MACHINES := Foret Chant Racine Spore Canopee Orage Rosee Brume Ecorce Recolte Sentier Seve Liane Epine Graine Atelier Lisiere Confluence Luciole Session SampleFolders Chords Keys Steps Turing Chance Grain Keybed Knobs
APP_CPP := $(wildcard app/engine/*.cpp app/host/*.cpp app/ui/*.cpp) $(wildcard src/core/*.cpp src/push/*.cpp) $(MACHINES:%=src/instruments/%.cpp) $(wildcard src/machines/confluence/*.cpp) src/link/LinkClock.cpp

OBJ_RACK := $(RACK_CPP:%=$(B)/rack/%.o) $(RACK_C:%=$(B)/rack/%.o) $(DEP_C:%=$(B)/dep/%.o) $(GEN:%=$(B)/gen/%.cpp.o)
OBJ_APP := $(APP_CPP:%=$(B)/%.o)
LIBS := $(addprefix $(LIB)/lib/,$(shell cat app/bibliotheques.txt))
ifneq ($(SYS),)
OBJ_APP += $(patsubst %,$(B)/%.o,$(wildcard app/unix/*.cpp))
LIBS := $(LIBS:%/libglew32.a=%/libGLEW.a)
endif
ifeq ($(SYS),Darwin)
OBJ_RACK += $(B)/rack/asset.mm.o $(B)/rack/rtaudio.mm.o $(B)/dep/osdialog/osdialog_mac.m.o
endif

ifeq ($(SYS),)
all: $(B)/Sylve.exe
else
all: $(B)/Sylve
endif
rack: $(OBJ_RACK)
machines: $(filter $(B)/src/%,$(OBJ_APP))

$(B)/sylve.res.o: app/res/sylve.rc app/res/sylve.ico
	cd app/res && windres sylve.rc -O coff -o ../../$@
$(B)/Sylve.exe: $(OBJ_RACK) $(OBJ_APP) $(B)/sylve.res.o
	$(CXX) -o $@ $^ -municode -mwindows -static -static-libstdc++ -static-libgcc -Wl,--stack,0x200000 \
	  -Wl,--start-group $(LIBS) -Wl,--end-group -lpthread -lopengl32 -lgdi32 -lws2_32 -lcomdlg32 -lole32 -luuid -ldsound -lwinmm -lksuser -lshlwapi \
	  -lshell32 -lmfplat -lmfuuid -lwmcodecdspuuid -ldbghelp -lcrypt32 -lbcrypt -liphlpapi -lavrt -lsynchronization -lwinhttp -lwinusb -lsetupapi

# Linux : la bibliothèque de C++ dedans ; le reste (OpenGL, X11, ALSA, PulseAudio) est au système, JACK se cherche au lancement
ifeq ($(SYS),Linux)
$(B)/Sylve: $(OBJ_RACK) $(OBJ_APP)
	$(CXX) -o $@ $^ -static-libstdc++ -static-libgcc -Wl,--start-group $(LIBS) -Wl,--end-group \
	  -lpthread -lGL -ldl -lX11 -lasound -lpulse-simple -lpulse
endif
# macOS : Cpu.cpp.o d'abord, les constructeurs y passent dans l'ordre des fichiers
ifeq ($(SYS),Darwin)
FIRST := $(B)/app/host/Cpu.cpp.o
$(B)/Sylve: $(OBJ_RACK) $(OBJ_APP)
	$(CXX) $(HERE) -o $@ $(FIRST) $(filter-out $(FIRST),$^) $(LIBS) -lpthread -ldl $(addprefix -framework ,CoreFoundation CoreServices \
	  SystemConfiguration Cocoa OpenGL IOKit CoreVideo CoreAudio CoreMIDI AVFoundation AudioToolbox)
endif

$(B)/gen/Engine.cpp: app/engine/faire_moteur.py $(RACK)/src/engine/Engine.cpp
	@mkdir -p $(@D)
	$(PY) app/engine/faire_moteur.py $(RACK) $@
$(B)/gen/Engine.cpp.o: app/engine/BlockTypes.inl app/engine/BlockCore.inl
$(B)/gen/patch.cpp $(B)/gen/Window.cpp $(B)/gen/RackScrollWidget.cpp $(B)/gen/asset.cpp $(B)/gen/MenuItem.cpp $(B)/gen/MenuLabel.cpp $(B)/gen/MenuEntry.cpp $(B)/gen/Menu.cpp &: app/outils/generer.py
	$(PY) app/outils/generer.py $(RACK) $(B)/gen
$(B)/gen/%.cpp.o: $(B)/gen/%.cpp
	$(CXX) $(CXXFLAGS) -Iapp -Iapp/engine -c -o $@ $<
$(B)/rack/%.cpp.o: $(RACK)/src/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -w -D_RACK_VERSION=2.6.6 -c -o $@ $<
$(B)/rack/%.c.o: $(RACK)/src/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<
$(B)/dep/%.c.o: $(RACK)/dep/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -DTE_POW_FROM_RIGHT -DTE_NAT_LOG -c -o $@ $<
ifeq ($(SYS),Linux)
# zenity absent : l'enfant de fork() s'en va sans défaire ce que l'appli a ouvert
$(B)/dep/osdialog/osdialog_zenity.c.o: CFLAGS += -Dexit=_exit
endif
ifeq ($(SYS),Darwin)
$(B)/rack/%.mm.o: $(RACK)/src/%.mm
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -w -c -o $@ $<
$(B)/dep/%.m.o: $(RACK)/dep/%.m
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<
endif
LINK := WINDOWS
ifneq ($(SYS),)
LINK := $(if $(filter Darwin,$(SYS)),MACOSX,LINUX)
endif
$(B)/src/link/LinkClock.cpp.o: CXXFLAGS += -Idep/link/include -Idep/link/modules/asio-standalone/include -Wno-multichar -Wno-subobject-linkage -Wno-suggest-override -DLINK_PLATFORM_$(LINK)=1
$(B)/app/%.cpp.o: CXXFLAGS := -I$(B)/gen/inc $(CXXFLAGS)
# dit « processeur trop ancien » avant tout le reste : lui seul est compilé pour n'importe quel x86-64
ifeq ($(SYS),)
$(B)/app/host/Cpu.cpp.o: CXXFLAGS := -std=c++17 -O2 -march=x86-64 -MMD -MP -DUNICODE -D_UNICODE
else
$(B)/app/host/Cpu.cpp.o: CXXFLAGS := -std=c++17 -O2 $(HERE) $(if $(filter x86_64,$(CPU)),-march=x86-64) -MMD -MP
endif
$(filter $(B)/app/%,$(OBJ_APP)): | $(B)/gen/patch.cpp
# le moteur des pages : les nombres exacts, sans les raccourcis de calcul du son
$(B)/%.cpp.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(if $(filter app/ui/Js.cpp,$<),-fno-unsafe-math-optimizations) -c -o $@ $<

-include $(shell find $(B) -name '*.d' 2>/dev/null)
.PHONY: all rack machines
