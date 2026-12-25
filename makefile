CXX = clang++
WINDRES = windres
BASE_CXXFLAGS = -Wall -std=c++20 -MMD -MP -I./src -I/ucrt64/include -I/ucrt64/include/SDL3
LDFLAGS_COMMON = -L/ucrt64/lib

# Debug build flags (default)
CXXFLAGS = $(BASE_CXXFLAGS) -g -O2

# Release build flags (no debug symbols, max optimization, defines NDEBUG)
RELEASE_CXXFLAGS = $(BASE_CXXFLAGS) -O3 -DNDEBUG

# Profile build flags
PROFILE_CXXFLAGS = $(BASE_CXXFLAGS) -g -gcodeview -O2
PROFILE_LDFLAGS = $(LDFLAGS_COMMON) -fuse-ld=lld -Wl,--pdb=

RC = game.rc
RES_OBJ = obj/game_res.o

SRC = \
	src/main.cpp \
	$(wildcard src/engine/*.cpp) \
	$(wildcard src/engine/bsp/*.cpp) \
	$(wildcard src/engine/resource/*.cpp) \
	$(wildcard src/engine/world/*.cpp) \
	$(wildcard src/engine/raycast/*.cpp) \
	$(wildcard src/engine/collision/*.cpp) \
	$(wildcard src/engine/core/*.cpp) \
	$(wildcard src/engine/sprite/*.cpp) \
	$(wildcard src/renderer/*.cpp) \
	$(wildcard src/game/*.cpp) \
	$(wildcard src/game/actors/*.cpp) \
	$(wildcard src/engine/math/*.cpp) \
	$(wildcard src/globals/*.cpp) \
	$(wildcard src/third_party/*.cpp)

OBJ = $(SRC:src/%.cpp=obj/%.o)
DEP = $(OBJ:.o=.d)

RELEASE_OBJ = $(SRC:src/%.cpp=obj_release/%.o)
RELEASE_DEP = $(RELEASE_OBJ:.o=.d)

DEMO_OBJ = $(SRC:src/%.cpp=obj_demo/%.o)
DEMO_DEP = $(DEMO_OBJ:.o=.d)

PROFILE_OBJ = $(SRC:src/%.cpp=obj_profile/%.o)
PROFILE_DEP = $(PROFILE_OBJ:.o=.d)

TARGET = bin/game.exe
RELEASE_DIR = dist/game_release
RELEASE_TARGET = $(RELEASE_DIR)/game.exe

DEMO_DIR = dist/game_demo
DEMO_TARGET = $(DEMO_DIR)/game_demo.exe

PROFILE_TARGET = bin/game_profile.exe

LIBS = -lSDL3 -lSDL3_image -lSDL3_ttf

GLSLC = glslc
SHADER_SRC = $(wildcard src/shaders/*.vert) $(wildcard src/shaders/*.frag)
SPV = $(SHADER_SRC:src/shaders/%=shaders/%.spv)

.DEFAULT_GOAL := all

shaders/%.spv: src/shaders/%
	mkdir -p $(dir $@)
	$(GLSLC) $< -o $@


SHADERCROSS = shadercross
DXBC = $(SPV:.spv=.dxbc)

shaders/%.vert.dxbc: shaders/%.vert.spv
	$(SHADERCROSS) $< -s SPIRV -d DXBC -t vertex -o $@

shaders/%.frag.dxbc: shaders/%.frag.spv
	$(SHADERCROSS) $< -s SPIRV -d DXBC -t fragment -o $@

shaders: $(SPV) $(DXBC)

# --- Resource Compilation ---
$(RES_OBJ): $(RC)
	mkdir -p $(dir $@)
	$(WINDRES) $< -O coff -o $@

# --- Default Debug Build ---
all: $(TARGET) $(SPV) $(DXBC)

$(TARGET): $(OBJ) $(RES_OBJ)
	mkdir -p bin
	$(CXX) $(CXXFLAGS) $(LDFLAGS_COMMON) $(OBJ) $(RES_OBJ) -o $(TARGET) $(LIBS) -mconsole

obj/%.o: src/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# --- Release Build (Packaged for Friends) ---
release: $(RELEASE_TARGET) $(SPV) $(DXBC)
	cp -r assets $(RELEASE_DIR)/ 2>/dev/null || true
	cp -r maps $(RELEASE_DIR)/ 2>/dev/null || true
	cp -r shaders $(RELEASE_DIR)/    
	ldd $(RELEASE_TARGET) | grep '/ucrt64/bin/' | awk '{print $$3}' | xargs -I {} cp {} $(RELEASE_DIR)/

$(RELEASE_TARGET): $(RELEASE_OBJ) $(RES_OBJ)
	mkdir -p $(RELEASE_DIR)
	$(CXX) $(RELEASE_CXXFLAGS) $(LDFLAGS_COMMON) -s $(RELEASE_OBJ) $(RES_OBJ) -o $(RELEASE_TARGET) $(LIBS) -mwindows

obj_release/%.o: src/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(RELEASE_CXXFLAGS) -c $< -o $@

# --- Demo Build (Uses #ifdef DEMO_BUILD in C++) ---
demo: $(DEMO_TARGET) $(SPV) $(DXBC)
	cp -r assets $(DEMO_DIR)/ 2>/dev/null || true
	cp -r maps $(DEMO_DIR)/ 2>/dev/null || true
	cp -r shaders $(DEMO_DIR)/ 
	ldd $(DEMO_TARGET) | grep '/ucrt64/bin/' | awk '{print $$3}' | xargs -I {} cp {} $(DEMO_DIR)/

$(DEMO_TARGET): $(DEMO_OBJ) $(RES_OBJ)
	mkdir -p $(DEMO_DIR)
	$(CXX) $(RELEASE_CXXFLAGS) $(LDFLAGS_COMMON) -DDEMO_BUILD -s $(DEMO_OBJ) $(RES_OBJ) -o $(DEMO_TARGET) $(LIBS) -mwindows

obj_demo/%.o: src/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(RELEASE_CXXFLAGS) -DDEMO_BUILD -c $< -o $@

# --- Profile Build & Run ---
$(PROFILE_TARGET): $(PROFILE_OBJ) $(RES_OBJ)
	mkdir -p bin
	$(CXX) $(PROFILE_LDFLAGS) $(PROFILE_OBJ) $(RES_OBJ) -o $(PROFILE_TARGET) $(LIBS) -mconsole

obj_profile/%.o: src/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(PROFILE_CXXFLAGS) -c $< -o $@

profile: $(PROFILE_TARGET) $(SPV) $(DXBC)
	samply record ./$(PROFILE_TARGET)

run: all
	./$(TARGET)

clean:
	rm -rf obj obj_release obj_demo obj_profile bin dist
	rm -f $(SPV)

-include $(DEP)
-include $(RELEASE_DEP)
-include $(DEMO_DEP)
-include $(PROFILE_DEP)
