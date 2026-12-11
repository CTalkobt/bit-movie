# DISK FULL — a wordless story for the MEGA65 (cc45; DESIGN.md)
#
#   make              build/bitmovie.d81: the program BIT (first on the disk)
#                     and its data, BITDATA1..n
#   make run          build it and boot it in xemu-xmega65 (it runs BIT)
#   make act ACT=n    a build that starts at act n (1-9), run in xemu
#   make shot ACT=n AT=f     act n's build held still at frame f (50 a
#                     second from the start), headless: build/shots/act<n>_<f>.png
#   make preview      the art as PNGs (build/preview_*.png)
#   make music        the tunes as WAVs (build/music/*.wav)
#   make clean
#
# Variables: M65 (the M65Compiler tree, default ../m65compiler), XEMU.

M65     ?= ../m65compiler
CC45    := $(M65)/bin/cc45
CA45    := $(M65)/bin/ca45
LN45    := $(M65)/bin/ln45
DISK45  := $(M65)/bin/disk45
TUNE45  := $(M65)/bin/tune45
STDLIB  := $(M65)/lib/build/c45.lib
XEMU    ?= xemu-xmega65
PYTHON  ?= python3

BUILD   ?= build
DEFS    ?=
CFLAGS  := -Os -I$(M65)/lib/include -Isrc -I$(BUILD) $(DEFS)

C_MODS  := main video sound term bit map inter title act1 act2 act3 act4 act5 act6 act7 act8 act9
OBJS    := $(C_MODS:%=$(BUILD)/%.o45) $(BUILD)/load.o45
HEADERS := $(wildcard src/*.h) $(BUILD)/assets.h $(BUILD)/tunes.h
TARGET  := $(BUILD)/bit.prg
DISK    := $(BUILD)/bitmovie.d81
TOOLS   := $(wildcard tools/*.py)

.PHONY: all run act shot preview music clean

all: $(DISK)

$(BUILD):
	mkdir -p $@

$(BUILD)/tunes.h $(BUILD)/music.bin &: tools/gen_music.py assets/music.txt | $(BUILD)
	$(PYTHON) tools/gen_music.py $(BUILD)

$(BUILD)/assets.h $(BUILD)/data.lst &: $(TOOLS) $(BUILD)/music.bin | $(BUILD)
	$(PYTHON) tools/gen_assets.py $(BUILD)

$(BUILD)/%.o45: src/%.c $(HEADERS) | $(BUILD)
	$(CC45) $(CFLAGS) -c $< -o $@

# the acts are code overlays (one runs at a time), kept in attic RAM above
# the data and copied into bank 0 when called
OVERLAID := title inter act1 act2 act3 act4 act5 act6 act7 act8 act9
$(OVERLAID:%=$(BUILD)/%.o45): $(BUILD)/%.o45: src/%.c $(HEADERS) | $(BUILD)
	$(CC45) $(CFLAGS) -foverlay=$* -c $< -o $@

$(BUILD)/load.o45: src/load.s45 | $(BUILD)
	$(CA45) -c $< -o $@

$(TARGET): $(OBJS) $(STDLIB)
	$(LN45) -basic --stack-size=0x200 --overlay-store=0x8400000-0x840FFFF --overlay-name=BIT.OV1 --pack-overlays -M $(BUILD)/bit.map -o $@ $(OBJS) $(STDLIB)

$(STDLIB):
	$(MAKE) -C $(M65) lib

# BIT first: the program a LOAD "*" (or the MEGA65's boot) runs
$(DISK): $(TARGET) $(BUILD)/data.lst
	rm -f $@
	$(DISK45) create $@ -n "MY DISK" -i "01" > /dev/null
	$(DISK45) add $@ $(TARGET) BIT > /dev/null
	for f in $(BUILD)/bit.ov[1-9]; do [ -f $$f ] && $(DISK45) add $@ $$f BIT.$$(echo $${f##*.} | tr a-z A-Z) > /dev/null; done; true
	while read f n; do $(DISK45) add $@ $$f $$n > /dev/null || exit 1; done < $(BUILD)/data.lst
	$(DISK45) list $@

run: $(DISK)
	$(XEMU) -8 $(abspath $(DISK)) -autoload

ACT  ?= 1

act:
	$(MAKE) BUILD=build/act$(ACT) DEFS=-DFIRST_ACT=$(ACT) all
	$(XEMU) -8 $(abspath build/act$(ACT)/bitmovie.d81) -autoload

AT   ?= 300
SHOT := build/shot$(ACT)_$(AT)
shot:
	$(MAKE) BUILD=$(SHOT) DEFS="-DFIRST_ACT=$(ACT) -DFREEZE=$(AT)" all > /dev/null
	mkdir -p build/shots
	CAPTURE_DELAY=$$(( $(AT) / 50 + 4 )) $(PYTHON) tools/screenshot.py $(SHOT)/bit.prg $(abspath build/shots/act$(ACT)_$(AT).png) $(SHOT)/bitmovie.d81

preview: | $(BUILD)
	$(PYTHON) tools/gen_music.py $(BUILD)
	$(PYTHON) tools/gen_assets.py $(BUILD) --preview

music: | $(BUILD)
	mkdir -p $(BUILD)/music
	for t in platter bit busy rush full alone rescue home; do $(TUNE45) play assets/music.txt --tune $$t --wav $(BUILD)/music/$$t.wav > /dev/null; done

clean:
	rm -rf build
