# make          build dist/SpooderMoon.nds
# make test     host-side physics, mission and save tests, plus the traversal bots
# make emu      build the headless emulator driver;  make play  runs the ROM through it
# make art      redraw the vector illustrations (needs Node, Playwright and Chromium)
# make sound    resynthesise the sound effects and tunes
BLOCKSDS ?= /opt/wonderful/thirdparty/blocksds/core
PY       ?= python3
ASSETS   := $(shell find assets tools/asset_conversion tools/city_generation tools/*.py -type f 2>/dev/null)
.PHONY: all rom test emu play art sound clean
all: rom
generated/.stamp: $(ASSETS)
	$(PY) tools/build_assets.py
	$(BLOCKSDS)/tools/mmutil/mmutil $(wildcard assets/audio/*.wav assets/audio/*.mod assets/audio/*.xm assets/audio/*.s3m assets/audio/*.it) -d -ogenerated/bin/soundbank.bin -hgenerated/soundbank.h >/dev/null
	touch $@
rom: generated/.stamp
	@mkdir -p dist
	$(MAKE) --no-print-directory -f rom.mk BLOCKSDS=$(BLOCKSDS) -j$(shell nproc)
	mv SpooderMoon.nds dist/SpooderMoon.nds
test:
	tools/run_tests.sh
emu:
	tools/emu/build.sh
play:
	$(PY) tools/emu/play.py
art:
	$(PY) tools/asset_conversion/comic.py
sound:
	$(PY) tools/asset_conversion/audio.py
clean:
	rm -rf build generated
