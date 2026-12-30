# The ROM itself. Run through the top-level Makefile, which prepares generated/ first.
BLOCKSDS    ?= /opt/wonderful/thirdparty/blocksds/core
WONDERFUL_TOOLCHAIN ?= /opt/wonderful
NAME         := SpooderMoon
GAME_TITLE   := Spooder Moon
GAME_SUBTITLE := The Great Lunar Heist
GAME_AUTHOR  := Synth Centric
GAME_ICON    := generated/icon.gif
SOURCEDIRS   := source generated
INCLUDEDIRS  := source generated
BINDIRS      := generated/bin
CXXFLAGS     := -std=gnu++20 -Wno-misleading-indentation
CXXFLAGS     += -Wno-format
LIBS         := -lmm9 -lnds9
LIBDIRS      := $(BLOCKSDS)/libs/maxmod
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
.DELETE_ON_ERROR:
