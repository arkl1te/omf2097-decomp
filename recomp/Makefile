# Native build of the statically recompiled One Must Fall 2097 (MASTER.DAT).
#   make            build ./omf
#   make trace      build ./omf-trace (OMF_TRACE: function tracing, coverage, snapshots), in build-trace/
#   make regen      re-run the translator (needs ../C/OMF/MASTER.DAT and ../.venv)
B ?= build
OUT ?= omf
CC ?= cc
CFLAGS ?= -O2 -g -fno-strict-aliasing -fwrapv
CFLAGS += $(EXTRA_CFLAGS) -Iruntime -Igen -Wall -Wno-unused-label -Wno-unused-variable -Wno-unused-but-set-variable -Wno-parentheses -Wno-tautological-compare
LDLIBS = $(shell pkg-config --libs sdl3 epoxy libopenmpt) -lm
RUNTIME_CFLAGS = $(shell pkg-config --cflags sdl3 epoxy libopenmpt)

include gen/sources.mk
GEN_OBJS = $(addprefix $(B)/gen/,$(GEN_SRCS:.c=.o))
RT_SRCS = cpu.c dos.c io.c host.c masi.c net.c discord.c hooks.c selftest.c
RT_OBJS = $(addprefix $(B)/rt/,$(RT_SRCS:.c=.o))
SRC_SRCS = $(notdir $(wildcard src/*.c))
SRC_OBJS = $(addprefix $(B)/src/,$(SRC_SRCS:.c=.o))

$(OUT): $(GEN_OBJS) $(RT_OBJS) $(SRC_OBJS)
	$(CC) $(CFLAGS) $(SRC_CFLAGS) -o $@ $^ $(LDLIBS)

$(B)/gen/%.o: gen/%.c runtime/cpu.h gen/funcs.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(B)/src/%.o: src/%.c $(wildcard src/*.h) runtime/cpu.h gen/funcs.h gen/symbols.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc $(RUNTIME_CFLAGS) $(SRC_CFLAGS) -c -o $@ $<

$(B)/rt/%.o: runtime/%.c runtime/cpu.h runtime/runtime.h gen/funcs.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(RUNTIME_CFLAGS) -Ibuild -c -o $@ $<

$(B)/rt/host.o: build/omf_ico.h src/particles.h src/mouse.h src/presence.h

build/omf_ico.h: OMF.ICO
	@mkdir -p $(dir $@)
	xxd -i -n OMF_ICO $< > $@

trace:
	$(MAKE) B=build-trace OUT=omf-trace EXTRA_CFLAGS=-DOMF_TRACE

regen:
	../.venv/bin/python ../tools/recomp/translate.py ../C/OMF/MASTER.DAT gen

clean:
	rm -rf build build-trace omf omf-trace

.PHONY: trace regen clean
