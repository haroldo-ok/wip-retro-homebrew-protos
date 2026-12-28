DEVKIT ?= $(HOME)/.devkitsms
export PATH := $(DEVKIT)/bin:$(PATH)
CF = -mz80 -I$(DEVKIT)/include --peep-file $(DEVKIT)/include/peep-rules.txt --opt-code-speed --max-allocs-per-node 20000
all: Leviadrift.sms
src/assets.c banks.bin: $(wildcard tools/*.py)
	python3 tools/build_assets.py
%.rel: src/%.c src/assets.c
	sdcc $(CF) -c $< -o $@
Leviadrift.sms: main.rel assets.rel banks.bin
	sdcc -o game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $(DEVKIT)/lib/crt0_sms.rel main.rel assets.rel $(DEVKIT)/lib/SMSlib.lib $(DEVKIT)/lib/PSGlib.lib
	ihx2sms game.ihx fixed.sms
	python3 tools/join.py
playtest: Leviadrift.sms
	mkdir -p shots && smstest Leviadrift.sms tests/playtest.txt && smstest Leviadrift.sms tests/features.txt
clean:
	rm -f *.rel *.ihx *.sym *.lst *.map *.noi *.lk *.asm *.rst fixed.sms banks.bin
