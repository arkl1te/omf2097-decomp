# Native build of the statically recompiled One Must Fall 2097 (MASTER.DAT).
#   make            build ./omf
#   make regen      re-run the translator (needs ../C/OMF/MASTER.DAT and ../.venv)
CC ?= cc
CFLAGS ?= -O2 -g -fno-strict-aliasing -fwrapv
CFLAGS += $(EXTRA_CFLAGS) -Iruntime -Igen -Wall -Wno-unused-label -Wno-unused-variable -Wno-unused-but-set-variable -Wno-parentheses -Wno-tautological-compare
LDLIBS = $(shell pkg-config --libs sdl3 epoxy libopenmpt) -lm
RUNTIME_CFLAGS = $(shell pkg-config --cflags sdl3 epoxy libopenmpt)

include gen/sources.mk
GEN_OBJS = $(addprefix build/gen/,$(GEN_SRCS:.c=.o))
RT_SRCS = cpu.c dos.c io.c host.c masi.c hooks.c
RT_OBJS = $(addprefix build/rt/,$(RT_SRCS:.c=.o))
SRC_SRCS = $(notdir $(wildcard src/*.c))
SRC_OBJS = $(addprefix build/src/,$(SRC_SRCS:.c=.o))

omf: $(GEN_OBJS) $(RT_OBJS) $(SRC_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/gen/%.o: gen/%.c runtime/cpu.h gen/funcs.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

build/src/%.o: src/%.c src/guest.h runtime/cpu.h gen/funcs.h gen/symbols.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc $(RUNTIME_CFLAGS) -c -o $@ $<

build/rt/%.o: runtime/%.c runtime/cpu.h runtime/runtime.h gen/funcs.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(RUNTIME_CFLAGS) -Ibuild -c -o $@ $<

build/rt/host.o: build/omf_ico.h

build/omf_ico.h: OMF.ICO
	@mkdir -p $(dir $@)
	xxd -i -n OMF_ICO $< > $@

regen:
	../.venv/bin/python ../tools/recomp/translate.py ../C/OMF/MASTER.DAT gen

clean:
	rm -rf build omf

.PHONY: regen clean
