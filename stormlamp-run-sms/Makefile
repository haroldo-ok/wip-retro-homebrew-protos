# Needs: gcc, python3 (numpy, pillow), SDCC >= 4.2 and devkitSMS in $(DK)
DK ?= $(HOME)/.devkitsms
CF = -mz80 -DCALIB_PAL=895 -I$(DK)/include -Igen --peep-file $(DK)/include/peep-rules.txt --max-allocs-per-node 20000
R = gen/main.rel gen/assets.rel gen/sfx.rel
stormlamp.sms: $(R) gen/data.bin
	sdcc -o gen/game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $(DK)/lib/crt0_sms.rel $(R) $(DK)/lib/SMSlib.lib $(DK)/lib/PSGlib.lib
	$(DK)/bin/ihx2sms gen/game.ihx gen/code.sms
	python3 tools/mkrom.py gen/code.sms gen/data.bin $@
gen/main.rel: src/main.c gen/data.bin ; sdcc -c $(CF) $< -o $@
gen/%.rel: gen/%.c gen/data.bin ; sdcc -c $(CF) $< -o $@
gen/data.bin: tools/render.c tools/art.py tools/film.py tools/encode.c tools/assets.py tools/music.py tools/palettes.py
	mkdir -p gen shots
	gcc -O3 -march=native -ffast-math -w -o render tools/render.c -lm && ./render && python3 tools/film.py
	gcc -O3 -march=native -w -o encode tools/encode.c && ./encode 8 6 172
	python3 tools/assets.py && python3 tools/music.py
	cat gen/video.bin gen/music.bin > $@
gen/assets.c gen/sfx.c: gen/data.bin ;
playtest: stormlamp.sms ; python3 tests/mk.py && for t in west east hard nocues broken fail hold; do $(DK)/bin/smstest $< tests/$$t.txt || exit 1; done
.PHONY: playtest
