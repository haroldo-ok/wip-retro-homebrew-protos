DK?=$(HOME)/.devkitsms
ALLOCS?=60000
CF=$(DEFS) -mz80 -I$(DK)/include --peep-file $(DK)/include/peep-rules.txt --max-allocs-per-node $(ALLOCS) --opt-code-speed
monsoon_lance.sms: src/main.c gen/data.c gen/data.bin tools/mkrom.py
	sdcc $(CF) -c src/main.c -o gen/main.rel
	sdcc $(CF) -c gen/data.c -o gen/data.rel
	sdcc -mz80 --no-std-crt0 --data-loc 0xC000 -o gen/game.ihx $(DK)/lib/crt0_sms.rel gen/main.rel gen/data.rel $(DK)/lib/SMSlib.lib $(DK)/lib/PSGlib.lib
	$(DK)/bin/ihx2sms gen/game.ihx gen/code.sms
	python3 tools/mkrom.py gen/code.sms gen/data.bin $@
gen/enc.pkl: tools/world.py tools/encode.py tools/intro.py
	python3 tools/encode.py
gen/data.c gen/data.bin: gen/enc.pkl tools/pack.py tools/sprites.py tools/models.py tools/music.py tools/title.py
	python3 tools/pack.py
