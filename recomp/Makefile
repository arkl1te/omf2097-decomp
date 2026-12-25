# Native build of the statically recompiled One Must Fall 2097 (MASTER.DAT).
#   make            build ./omf
#                   also with MinGW-w64, on Windows (MSYS2) or for it (CC=x86_64-w64-mingw32-gcc
#                   WINDRES=x86_64-w64-mingw32-windres): ./omf.exe
#   make trace      build ./omf-trace (OMF_TRACE: function tracing, coverage, snapshots), in build-trace/; only on Linux
#   make regen      re-run the translator (needs ../C/OMF/MASTER.DAT and ../.venv)
B ?= build
CC ?= cc
WINDOWS := $(findstring mingw,$(shell $(CC) -dumpmachine))
OUT ?= omf$(if $(WINDOWS),.exe)
CFLAGS ?= -O2 -g -fno-strict-aliasing -fwrapv
CFLAGS += $(EXTRA_CFLAGS) -Iruntime -Igen -Wall -Wno-unused-label -Wno-unused-variable -Wno-unused-but-set-variable -Wno-parentheses -Wno-tautological-compare
LDLIBS = $(shell pkg-config --libs sdl3 epoxy libopenmpt) -lm
RUNTIME_CFLAGS = $(shell pkg-config --cflags sdl3 epoxy libopenmpt)

include gen/sources.mk
GEN_OBJS = $(addprefix $(B)/gen/,$(GEN_SRCS:.c=.o))
RT_SRCS = cpu.c dos.c io.c host.c bloom.c masi.c net.c discord.c hooks.c $(if $(WINDOWS),windows.c,posix.c selftest.c)
RT_OBJS = $(addprefix $(B)/rt/,$(RT_SRCS:.c=.o))
ifdef WINDOWS
# No console window; as much stack as on Linux; the game's icon for the file.
WINDRES ?= windres
CFLAGS += -D_POSIX_C_SOURCE=200809L
LDLIBS += -mwindows -lws2_32 -Wl,--stack,8388608
RT_OBJS += $(B)/rt/icon.o
endif
SRC_SRCS = $(notdir $(wildcard src/*.c))
SRC_OBJS = $(addprefix $(B)/src/,$(SRC_SRCS:.c=.o))

$(OUT): $(GEN_OBJS) $(RT_OBJS) $(SRC_OBJS)
	$(CC) $(CFLAGS) $(SRC_CFLAGS) -o $@.new $^ $(LDLIBS)
	mv -f $@.new $@  # the old one stays when this fails

$(B)/gen/%.o: gen/%.c runtime/cpu.h gen/funcs.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(B)/src/%.o: src/%.c $(wildcard src/*.h) runtime/cpu.h gen/funcs.h gen/symbols.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc $(RUNTIME_CFLAGS) $(SRC_CFLAGS) -c -o $@ $<

$(B)/rt/%.o: runtime/%.c runtime/cpu.h runtime/runtime.h runtime/os.h gen/funcs.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(RUNTIME_CFLAGS) -Ibuild -c -o $@ $<

$(B)/rt/host.o: build/omf_ico.h src/particles.h src/mouse.h src/presence.h src/glow.h src/dents.h runtime/bloom.h
$(B)/rt/bloom.o: src/glow.h src/particles.h runtime/bloom.h

build/omf_ico.h: OMF.ICO
	@mkdir -p $(dir $@)
	(echo 'static const unsigned char OMF_ICO[] = {'; od -An -v -tx1 $< | sed 's/[0-9a-f][0-9a-f]/0x&,/g'; \
	 echo '};'; echo 'static const unsigned OMF_ICO_len = sizeof OMF_ICO;') > $@

$(B)/rt/icon.o: OMF.ICO
	@mkdir -p $(dir $@)
	echo '1 ICON "OMF.ICO"' | $(WINDRES) -o $@

trace:
	$(MAKE) B=build-trace OUT=omf-trace EXTRA_CFLAGS=-DOMF_TRACE

regen:
	../.venv/bin/python ../tools/recomp/translate.py ../C/OMF/MASTER.DAT gen

clean:
	rm -rf build build-trace omf omf-trace

.PHONY: trace regen clean
