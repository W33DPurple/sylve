# Sylve : l'application autonome. Depuis la racine de la copie :
#   make -f app/Makefile -j3        (voir app/BUILDING.md)
RACK ?= ../appli_dep/Rack
LIB := $(or $(LIB),$(shell cygpath -m -F 40)/appli_lib)
B := build_app
CC := gcc
CXX := g++
OPT := -O3 -march=x86-64-v3 -mtune=alderlake -funsafe-math-optimizations -fno-omit-frame-pointer
COMMON := -g1 $(OPT) -MMD -MP -Wall -Wextra -Wno-unused-parameter -Wno-vla-extension -D_USE_MATH_DEFINES -DUNICODE -D_UNICODE \
  -D_WIN32_WINNT=0x0A00 -DPUSHRACK_APP -ffile-prefix-map=$(LIB)=appli_lib -I$(RACK)/include -I$(RACK)/dep/include -I$(LIB)/include
CXXFLAGS := -std=c++17 $(COMMON)
CFLAGS := $(COMMON) -w

RACK_SKIP := engine/Engine.cpp app/Scene.cpp app/MenuBar.cpp app/Browser.cpp app/TipWindow.cpp library.cpp network.cpp plugin.cpp \
  patch.cpp window/Window.cpp app/RackScrollWidget.cpp asset.cpp ui/MenuItem.cpp ui/MenuLabel.cpp ui/MenuEntry.cpp ui/Menu.cpp
RACK_CPP := $(patsubst $(RACK)/src/%,%,$(wildcard $(RACK)/src/*.cpp $(RACK)/src/*/*.cpp))
RACK_CPP := $(filter-out $(RACK_SKIP) core/%,$(RACK_CPP))
RACK_C := $(patsubst $(RACK)/src/%,%,$(wildcard $(RACK)/src/*.c $(RACK)/src/*/*.c))
DEP_C := nanovg/src/nanovg.c osdialog/osdialog.c osdialog/osdialog_win.c oui-blendish/blendish.c pffft/pffft.c pffft/fftpack.c tinyexpr/tinyexpr.c
GEN := Engine patch Window RackScrollWidget asset MenuItem MenuLabel MenuEntry Menu
MACHINES := Foret Chant Racine Spore Canopee Orage Rosee Brume Ecorce Recolte Sentier Seve Liane Epine Graine Atelier Lisiere Luciole Session SampleFolders Chords Keys Steps Turing Chance Grain Keybed Knobs
APP_CPP := $(wildcard app/engine/*.cpp app/host/*.cpp app/ui/*.cpp) $(wildcard src/core/*.cpp src/push/*.cpp) $(MACHINES:%=src/instruments/%.cpp) src/link/LinkClock.cpp

OBJ_RACK := $(RACK_CPP:%=$(B)/rack/%.o) $(RACK_C:%=$(B)/rack/%.o) $(DEP_C:%=$(B)/dep/%.o) $(GEN:%=$(B)/gen/%.cpp.o)
OBJ_APP := $(APP_CPP:%=$(B)/%.o)
LIBS := $(addprefix $(LIB)/lib/,$(shell cat app/bibliotheques.txt))

all: $(B)/Sylve.exe
rack: $(OBJ_RACK)
machines: $(filter $(B)/src/%,$(OBJ_APP))

$(B)/sylve.res.o: app/res/sylve.rc app/res/sylve.ico
	cd app/res && windres sylve.rc -O coff -o ../../$@
$(B)/Sylve.exe: $(OBJ_RACK) $(OBJ_APP) $(B)/sylve.res.o
	$(CXX) -o $@ $^ -municode -mwindows -static -static-libstdc++ -static-libgcc -Wl,--stack,0x200000 \
	  -Wl,--start-group $(LIBS) -Wl,--end-group -lpthread -lopengl32 -lgdi32 -lws2_32 -lcomdlg32 -lole32 -luuid -ldsound -lwinmm -lksuser -lshlwapi \
	  -lshell32 -lmfplat -lmfuuid -lwmcodecdspuuid -ldbghelp -lcrypt32 -lbcrypt -liphlpapi -lavrt -lsynchronization -lwinhttp

$(B)/gen/Engine.cpp: app/engine/faire_moteur.py $(RACK)/src/engine/Engine.cpp
	@mkdir -p $(@D)
	python app/engine/faire_moteur.py $(RACK) $@
$(B)/gen/Engine.cpp.o: app/engine/BlockTypes.inl app/engine/BlockCore.inl
$(B)/gen/patch.cpp $(B)/gen/Window.cpp $(B)/gen/RackScrollWidget.cpp $(B)/gen/asset.cpp $(B)/gen/MenuItem.cpp $(B)/gen/MenuLabel.cpp $(B)/gen/MenuEntry.cpp $(B)/gen/Menu.cpp &: app/outils/generer.py
	python app/outils/generer.py $(RACK) $(B)/gen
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
$(B)/src/link/LinkClock.cpp.o: CXXFLAGS += -Idep/link/include -Idep/link/modules/asio-standalone/include -Wno-multichar -Wno-subobject-linkage -Wno-suggest-override -DLINK_PLATFORM_WINDOWS=1
$(B)/app/%.cpp.o: CXXFLAGS := -I$(B)/gen/inc $(CXXFLAGS)
# dit « processeur trop ancien » avant tout le reste : lui seul est compilé pour n'importe quel x86-64
$(B)/app/host/Cpu.cpp.o: CXXFLAGS := -std=c++17 -O2 -march=x86-64 -MMD -MP -DUNICODE -D_UNICODE
$(filter $(B)/app/%,$(OBJ_APP)): | $(B)/gen/patch.cpp
$(B)/%.cpp.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

-include $(shell find $(B) -name '*.d' 2>/dev/null)
.PHONY: all rack machines
