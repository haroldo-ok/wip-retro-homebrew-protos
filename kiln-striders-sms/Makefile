D=$(HOME)/.devkitsms
S=$(D)/lib/SMSlib.lib $(D)/lib/PSGlib.lib
O?=20000
F=--opt-code-speed -mz80 -I$(D)/include -Igen -Isrc --peep-file $(D)/include/peep-rules.txt
export PATH:=$(D)/bin:$(PATH)
kilnstriders.sms: gen/main.rel gen/combat.rel gen/menus.rel gen/assets.rel gen/data.bin
	sdcc -mz80 --no-std-crt0 --data-loc 0xC000 -Wl-b_BANK2=0x28000 -Wl-b_BANK3=0x38000 -o gen/game.ihx $(D)/lib/crt0_sms.rel gen/main.rel gen/assets.rel $(S) gen/combat.rel gen/menus.rel
	ihx2sms gen/game.ihx gen/code.sms
	python3 tools/join.py
gen/main.rel: src/main.c src/common.h gen/assets.h
	sdcc $(F) --max-allocs-per-node $(O) -c $< -o $@
gen/combat.rel: src/combat.c src/common.h gen/assets.h
	sdcc $(F) --max-allocs-per-node $(O) --codeseg BANK2 --constseg BANK2 -c $< -o $@
gen/menus.rel: src/menus.c src/common.h gen/assets.h
	sdcc $(F) --codeseg BANK3 --constseg BANK3 -c $< -o $@
gen/assets.rel: gen/assets.c
	sdcc $(F) -c $< -o $@
art: ; mkdir -p gen shots; gcc -O3 -march=native -ffast-math -fopenmp -shared -fPIC tools/render.c -o gen/render.so -lm; python3 tools/floor.py; python3 tools/assets.py
