# The source list is supplied by src/sources.sh via build.sh.
.DEFAULT_GOAL := all
OUT := build/fast
# Exercise Alarm (enabled by the RAITH NULL/desktop profiles) without bringing in external rendering dependencies.
FLAGS := -std=c++17 -O1 -DPOCKET_OS_APP_ALARM=1 -Wall -Wextra -Werror -pedantic -Isrc -Isrc/platform/linux_sdl
OBJECTS := $(patsubst ./%,%,$(SOURCES))
OBJECTS := $(addprefix $(OUT)/,$(OBJECTS:.cpp=.o))

.PHONY: all
all: $(OUT)/unit $(OUT)/time_display

$(OUT)/unit: $(OBJECTS) $(OUT)/configuration
	$(CXX) $(OBJECTS) -o $@

$(OUT)/%.o: %.cpp $(OUT)/configuration
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) -MMD -MP -c $< -o $@

$(OUT)/time_display: $(OUT)/tests/time_display.o
	$(CXX) $< -o $@

-include $(OBJECTS:.o=.d) $(OUT)/tests/time_display.d
