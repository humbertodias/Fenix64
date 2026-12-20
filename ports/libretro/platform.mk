# Docker sets PLATFORM explicitly. Also accept the traditional platform= option.
platform ?= $(shell uname -s)
PLATFORM ?= $(platform)
LINK = $(CC)
DEPS_FLAGS = -DCMAKE_C_COMPILER=$(CC)

ifneq ($(filter windows win MINGW% MSYS%,$(PLATFORM)),)
EXT = dll
RETROARCH ?= retroarch.exe
TRIPLE = x86_64-w64-mingw32
LINK = $(TRIPLE)-gcc
TOOLCHAIN = $(PORT)/deps/mingw.cmake
DEPS_FLAGS = -DCMAKE_TOOLCHAIN_FILE=$(abspath $(TOOLCHAIN))
OSFLAGS = --target=$(TRIPLE) -isystem /usr/$(TRIPLE)/include -DTARGET_Win32 -DWIN32
LINK_SCRIPT = $(PORT)/mingw.ld
SHARED = -shared -static -Wl,--exclude-all-symbols,-T,$(LINK_SCRIPT)
SYSTEM_LIBS = -lmingw32 -lsetupapi -lwinmm -limm32 -lversion -loleaut32 -lole32 \
              -luuid -lgdi32 -luser32 -lshell32 -ladvapi32 -lcfgmgr32 -lhid -lrpcrt4
# Clang 14 cannot name COFF sections with #pragma clang section.
$(ENGINE): SECTION_FIX = $(TRIPLE)-objcopy --rename-section .data=fxdata --rename-section .bss=fxzero $@
else ifneq ($(filter Darwin macos osx,$(PLATFORM)),)
EXT = dylib
RETROARCH ?= /Applications/RetroArch.app/Contents/MacOS/RetroArch
OSFLAGS = -DTARGET_MAC
SHARED = -dynamiclib -Wl,-dead_strip,-exported_symbol,'_retro_*'
SYSTEM_LIBS = -framework Cocoa -framework IOKit -framework CoreVideo -framework Carbon \
              -framework CoreAudio -framework AudioToolbox -framework AVFoundation \
              -framework GameController -framework CoreHaptics -framework ForceFeedback -lm -ldl
ifneq ($(ARCH),)
ARCH_FLAGS = -arch $(ARCH)
DEPS_FLAGS += -DCMAKE_OSX_ARCHITECTURES=$(ARCH)
endif
else
EXT = so
RETROARCH ?= retroarch
OSFLAGS = -DTARGET_Linux
SHARED = -shared -Wl,--exclude-libs,ALL,-z,defs
SYSTEM_LIBS = -pthread -lrt -lm -ldl
endif
