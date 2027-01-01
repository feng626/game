# Run from the root of the game, using make -f Web/Makefile -j 2
WORK := .work/weblab
OUT := Web/dist
EMXX ?= $(abspath $(WORK)/toolchain/emscripten/em++)
ifneq ($(wildcard $(WORK)/emscripten.cfg),)
export EM_CONFIG := $(abspath $(WORK)/emscripten.cfg)
endif
export EMCC_CORES := 2
export BINARYEN_CORES := 2
export EM_CACHE := $(abspath $(WORK)/toolchain/emscripten/cache)
export EMCC_TEMP_DIR := $(abspath $(WORK)/tmp)
SOURCES := $(sort $(wildcard Game/*.cpp)) Web/engine/view.cpp Web/engine/bridge.cpp
OBJECTS := $(patsubst %.cpp,$(WORK)/wasm/%.o,$(SOURCES))
FLAGS := -O3 -DNDEBUG -std=c++20 -msimd128 -ffp-contract=fast -fno-math-errno -IWeb/engine -I$(WORK) -IGame -IMacPlayer -IAssets
STARTS := Assets/Starts/1.bin Assets/Starts/2.bin Assets/Starts/3.bin
LINK := -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=OldStreet -sENVIRONMENT=web,worker,node \
    -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=8388608 -sINITIAL_MEMORY=419430400 -sMAXIMUM_MEMORY=1073741824 \
    -sEXPORTED_FUNCTIONS='["_malloc","_free"]' -sEXPORTED_RUNTIME_METHODS='["HEAPU8","HEAPU32","HEAPF32","UTF8ToString"]' \
    --no-entry $(foreach start,$(STARTS),--embed-file $(start)@/Starts/$(notdir $(start)))
.PHONY: game shaders
game: $(OUT)/town.mjs $(OUT)/speaker.wasm
$(OUT)/speaker.wasm: Web/engine/speaker.cpp Web/engine/acoustic.hpp Game/Mixer.hpp Game/Acoustics.hpp Game/SoundField.hpp
	@mkdir -p $(@D) $(WORK)/tmp
	@$(EMXX) $(FLAGS) $< -sSTANDALONE_WASM=1 -sFILESYSTEM=0 -sINITIAL_MEMORY=75497472 -sSTACK_SIZE=2097152 --no-entry -o $@
$(OUT)/town.mjs: $(OBJECTS) $(STARTS) Web/Makefile
	@mkdir -p $(@D)
	@echo 'Linking WebAssembly'
	@$(EMXX) $(FLAGS) $(OBJECTS) $(LINK) -o $@
	@ls -lh $@ $(OUT)/town.wasm
$(WORK)/wasm/%.o: %.cpp
	@mkdir -p $(@D) $(WORK)/tmp
	@echo $<
	@$(EMXX) $(FLAGS) -MMD -MP -c $< -o $@
$(WORK)/wasm/Web/engine/view.o: $(WORK)/camera.inc
$(WORK)/camera.inc: MacPlayer/Renderer.mm Web/tools/export_scene.py
	python3 Web/tools/export_scene.py
shaders: Assets/Street.metal Assets/GPU.hpp Web/tools/shaders.py
	python3 Web/tools/shaders.py
-include $(OBJECTS:.o=.d)
