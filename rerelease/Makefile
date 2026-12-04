# Night Hunters - Quake II Rerelease game module
#
# Linux / GCC build.  Produces game_x64.so.
#
# The official Quake II Rerelease (2023) is a Windows program, so for normal
# play build game_x64.dll with game.sln in Visual Studio 2019/2022 instead.
# This Makefile is mainly useful for compile checks and for Linux engines
# that load rerelease game modules.
#
# Requirements:
#   - g++ 11 or newer
#   - fmtlib and jsoncpp headers and libraries
#     (Debian/Ubuntu: apt install libfmt-dev libjsoncpp-dev)
#
# Overrides, if the libraries live somewhere unusual:
#   make DEPS_CFLAGS="-I/path/include -I/path/include/jsoncpp" DEPS_LIBS="-L/path/lib -lfmt -ljsoncpp"

CXX ?= g++
BUILD ?= release

DEPS_CFLAGS ?= $(shell pkg-config --cflags fmt jsoncpp 2>/dev/null || echo -I/usr/include/jsoncpp)
DEPS_LIBS   ?= $(shell pkg-config --libs fmt jsoncpp 2>/dev/null || echo -lfmt -ljsoncpp)

DEFINES  = -DKEX_Q2_GAME -DKEX_Q2GAME_EXPORTS -DKEX_Q2GAME_DYNAMIC \
           -DNO_FMT_SOURCE
CXXFLAGS_COMMON = -std=c++17 -fPIC -fvisibility=hidden -I. $(DEPS_CFLAGS) $(DEFINES) \
           -Wno-unused-result

ifeq ($(BUILD),debug)
CXXFLAGS_BUILD = -g -O0
else
CXXFLAGS_BUILD = -O2 -DNDEBUG
endif

CXXFLAGS += $(CXXFLAGS_COMMON) $(CXXFLAGS_BUILD)
LDFLAGS  += -shared $(DEPS_LIBS)

OBJDIR = build/$(BUILD)
TARGET = $(OBJDIR)/game_x64.so

SRCS = $(wildcard *.cpp) $(wildcard bots/*.cpp) $(wildcard ctf/*.cpp) \
       $(wildcard rogue/*.cpp) $(wildcard xatrix/*.cpp) $(wildcard nh/*.cpp)
OBJS = $(patsubst %.cpp,$(OBJDIR)/%.o,$(SRCS))
DEPS = $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) -o $@ $(OBJS) $(LDFLAGS)

$(OBJDIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -rf build

-include $(DEPS)

.PHONY: all clean
