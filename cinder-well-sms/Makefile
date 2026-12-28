# Cinderwell. Most changes need only:   edit game/   then   make play   or   make
# make setup      once: gets the compiler and builds the console tools
# make check      looks over game/ and explains any mistake        make play       play in this terminal, no console tools needed
# make            build cinderwell.sms                             make try ROOM=altar   a test ROM where every door is that room
# make room NAME=kitchen   start a new room from a template        make art        use the pictures in art/ (see MODDING.md)
# make bot        balance: 92,000 simulated runs in a few seconds  make test       scripted playtests of the ROM
# For deeper work: make footage (render every missing animation, ~20 min), make encode (QUAL, QSCENE: higher = smaller, rougher),
# make gallery (compare every clip in the ROM with its footage)
DK ?= $(HOME)/.devkitsms
export PATH := $(DK)/bin:$(PATH)
CF = -mz80 -Ibuild/gen -Ibuild/content -Isrc -I$(DK)/include --peep-file $(DK)/include/peep-rules.txt --max-allocs-per-node $(ALLOCS) --disable-warning 196 --disable-warning 283 --disable-warning 110 --disable-warning 126 --disable-warning 158
ALLOCS ?= 20000
HDR = src/game.h src/video.h src/video_data.h src/audio_data.h src/ui_data.h build/content/content.h
REST = build/content.rel build/video.rel build/video_data.rel build/rooms.rel build/meta.rel
LINK = -mz80 --no-std-crt0 --data-loc 0xC000 -Wl-b_CODE2=0x28000 -Wl-b_CODE3=0x38000 $(DK)/lib/crt0_sms.rel
LIBS = $(DK)/lib/SMSlib.lib $(DK)/lib/PSGlib.lib
QUAL ?= 3.8
QSCENE ?= 2.4
GAME = $(wildcard game/*.txt game/rooms/*.txt) tools/content.py
SRC = src/main.c src/engine.h src/rooms.c src/meta.c
cinderwell.sms: build/main.rel $(REST) build/audio.bin build/text.stamp build/streams.bin build/tiles.bin tools/mkrom.py $(wildcard game/changes.json)
	@sdcc -o build/game.ihx $(LINK) build/main.rel $(REST) $(LIBS)
	@ihx2sms build/game.ihx build/code.sms >/dev/null
	@python3 tools/mkrom.py build/code.sms $@ build/game.noi
build/content/ok: $(GAME) $(SRC) tools/config.py
	@mkdir -p build/content
	@python3 tools/content.py
build/content/content.h: build/content/ok ;
build/text.stamp: build/content/ok $(SRC) tools/text.py $(wildcard game/changes.json)
	@python3 tools/text.py
	@touch $@
build/gen/%: build/text.stamp ;
build/main.rel: build/gen/main.c build/gen/engine.h $(HDR)
	@command -v sdcc >/dev/null || { echo; echo "The console compiler is not installed yet. Run: make setup"; echo; exit 1; }
	@echo "compiling the engine (the slow part, about half a minute)"
	@sdcc -c $(CF) build/gen/main.c -o $@
build/content.rel: src/content.c build/gen/content_main.h $(HDR)
	@sdcc -c $(CF) src/content.c -o $@
build/rooms.rel: build/gen/rooms.c build/gen/content_rooms.h build/gen/content_tables.h $(HDR)
	@sdcc -c $(CF) --codeseg CODE2 --constseg CODE2 build/gen/rooms.c -o $@
build/meta.rel: build/gen/meta.c build/gen/content_meta.h $(HDR)
	@sdcc -c $(CF) --codeseg CODE3 --constseg CODE3 build/gen/meta.c -o $@
build/%.rel: src/%.c src/video.h src/video_data.h
	@sdcc -c $(CF) $< -o $@
build/sprites.bin: tools/sprites.py src/ui_data.h
	python3 tools/sprites.py
src/audio_data.h build/audio.bin &: tools/audio.py tools/config.py src/ui_data.h build/sprites.bin
	python3 tools/audio.py
src/ui_data.h: tools/font.py
	python3 tools/font.py
setup:
	bash toolchain/scripts/setup_toolchain.sh
	-python3 -c "import numpy,scipy,PIL" 2>/dev/null || pip3 install numpy scipy Pillow || pip3 install --break-system-packages numpy scipy Pillow
check:
	@python3 tools/content.py
HOSTCC = gcc -w -DHOST -Isim -Isrc -Ibuild/content
play: build/content/ok
	@$(HOSTCC) -O1 sim/play.c -o build/play && ./build/play $(ROOM) $(SEED)
bot: build/content/ok
	$(HOSTCC) -O2 -fsanitize=address,undefined sim/bot.c -o build/bot && ./build/bot
room:
	@python3 tools/newroom.py $(NAME)
try: cinderwell.sms
	@python3 tools/tryrom.py $(ROOM)
render:
	gcc -O3 -march=native -ffast-math -w tools/render.c -o build/render -lm
	gcc -O3 -march=native -ffast-math -w tools/dither.c -o build/dither -lm
footage: render
	python3 tools/render_all.py
	$(MAKE) encode
encode art:
	@mkdir -p build/frames; [ -x build/dither ] || gcc -O3 -ffast-math -w tools/dither.c -o build/dither -lm
	@QUAL=$(QUAL) QSCENE=$(QSCENE) python3 tools/art.py
	$(MAKE) cinderwell.sms
test: cinderwell.sms
	for t in tests/*.txt; do echo "== $$t"; smstest $< $$t | grep "FAIL\|RESULT"; smstest $< $$t >/dev/null || exit 1; done
gallery: cinderwell.sms
	sdcc -c $(CF) -DGALLERY build/gen/main.c -o build/gal_main.rel
	sdcc -o build/gal.ihx $(LINK) build/gal_main.rel $(REST) $(LIBS)
	ihx2sms build/gal.ihx build/gal_code.sms
	python3 tools/mkrom.py build/gal_code.sms build/gallery.sms build/gal.noi
	python3 tools/verify.py
.PHONY: setup check play bot room try render footage encode art test gallery
