# Wii U Controller Tester — Wii U (Aroma .wuhb) + host tests
.DEFAULT_GOAL := all
TARGET := WiiUControllerTester
BUILD  := build
SRC_DIRS := src src/core src/platform src/ui

# ---------------------------------------------------------------- host tests
ifeq ($(strip $(DEVKITPRO)),)
CXX_HOST ?= g++
TEST_SRCS := $(wildcard tests/*.cpp)
CORE_SRCS := $(wildcard src/core/*.cpp)
.PHONY: test all clean preview music
all:
	@echo "Use scripts/docker-build.sh to build the Wii U app (needs devkitPro)."
test: $(BUILD)/tests
	$(BUILD)/tests
$(BUILD)/tests: $(TEST_SRCS) $(CORE_SRCS) $(wildcard src/core/*.hpp src/core/*.inc tests/*.hpp)
	@mkdir -p $(BUILD)
	$(CXX_HOST) -std=c++17 -Wall -Wextra -g -Isrc $(TEST_SRCS) $(CORE_SRCS) -o $@
music: $(CORE_SRCS) tools/music/render_main.cpp
	@mkdir -p $(BUILD)/music
	$(CXX_HOST) -std=c++17 -Wall -Wextra -O2 -Isrc tools/music/render_main.cpp $(CORE_SRCS) -o $(BUILD)/music_render
	$(BUILD)/music_render

preview: $(BUILD)/preview_app
	@mkdir -p $(BUILD)/preview
	$(BUILD)/preview_app
$(BUILD)/preview_app: $(wildcard tools/preview/*.cpp src/ui/*.cpp src/ui/*.hpp src/core/*.hpp src/core/*.inc) $(CORE_SRCS)
	@mkdir -p $(BUILD)
	$(CXX_HOST) -std=c++17 -Wall -Wextra -O1 -Isrc $(wildcard tools/preview/*.cpp src/ui/*.cpp) $(CORE_SRCS) \
		$(shell pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf) -o $@
clean:
	rm -rf $(BUILD)
else
# --------------------------------------------------------------- Wii U build
APP_NAME      := Wii U Controller Tester
APP_SHORTNAME := Wii U Controller Tester
APP_AUTHOR    := Wii U Controller Tester
APP_ICON      := meta/icon.png
APP_TV_SPLASH := meta/splash_tv.png
APP_DRC_SPLASH := meta/splash_drc.png
APP_CONTENT   := romfs

include $(DEVKITPRO)/wut/share/wut_rules

CPPFILES := $(foreach d,$(SRC_DIRS),$(wildcard $(d)/*.cpp))
OFILES   := $(patsubst %.cpp,$(BUILD)/obj/%.o,$(CPPFILES))

SDL_CFLAGS := $(shell $(PORTLIBS_PATH)/wiiu/bin/sdl2-config --cflags)
INCLUDE := -Isrc -I$(WUT_ROOT)/include $(SDL_CFLAGS) $(foreach p,$(PORTLIBS),-I$(p)/include)
CXXFLAGS := -std=gnu++17 -O2 -Wall -Wextra -ffunction-sections -fdata-sections $(MACHDEP) $(INCLUDE) -D__WIIU__ -D__WUT__
LDFLAGS  := -g $(RPXSPECS) -Wl,-Map,$(BUILD)/$(TARGET).map
LIBPATHS := $(foreach p,$(PORTLIBS),-L$(p)/lib) -L$(WUT_ROOT)/lib
# Static libs come with many dependencies; let pkg-config list them. The group resolves circular refs.
LIBS := -Wl,--start-group $(shell $(PORTLIBS_PATH)/wiiu/bin/powerpc-eabi-pkg-config --static --libs SDL2_image SDL2_ttf) -lwut -lm -Wl,--end-group

.PHONY: all clean
all: $(BUILD)/$(TARGET).wuhb

$(BUILD)/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo $<
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OFILES)
	@echo linking ... $(notdir $@)
	$(CXX) $(LDFLAGS) $(OFILES) $(LIBPATHS) $(LIBS) -o $@

$(BUILD)/$(TARGET).rpx: $(BUILD)/$(TARGET).elf
	elf2rpl $< $@

$(BUILD)/$(TARGET).wuhb: $(BUILD)/$(TARGET).rpx $(APP_ICON) $(APP_TV_SPLASH) $(APP_DRC_SPLASH) $(shell find romfs -type f 2>/dev/null)
	wuhbtool $< $@ $(WUHB_OPTIONS)
	@echo built ... $(notdir $@)

clean:
	rm -rf $(BUILD)
-include $(OFILES:.o=.d)
endif
