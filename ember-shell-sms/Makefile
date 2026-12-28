DK=$(HOME)/.devkitsms
SK=$(wildcard /root/.claude/skills/synced/*/sega-master-system-devkitsms)
all: embershell.sms
gen/data.h: gen/enc.pkl gen/spr.pkl gen/scr.pkl tools/build.py tools/music.py
	python3 tools/build.py
embershell.sms: src/main.c gen/data.h
	sdcc -c -mz80 -I$(DK)/include --peep-file $(DK)/include/peep-rules.txt --opt-code-speed --max-allocs-per-node 15000 src/main.c -o gen/main.rel
	-sdcc -Wl-u -o gen/game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 gen/crt0_sms.rel gen/main.rel $(DK)/lib/SMSlib.lib
	$(DK)/bin/ihx2sms gen/game.ihx gen/code.sms
	python3 tools/mkrom.py gen/code.sms gen/bank.bin $@
