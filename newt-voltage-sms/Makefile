# Needs SDCC >= 4.2 and devkitSMS installed in $(DEVKIT)
DEVKIT ?= $(HOME)/.devkitsms
PATH := $(DEVKIT)/bin:$(PATH)
export PATH
CF := -mz80 -I$(DEVKIT)/include --peep-file $(DEVKIT)/include/peep-rules.txt -Isrc -Igen --opt-code-speed $(EXTRA)
-include gen/banks.mk
HEXBANK = $(shell printf '%X' $(1))
BF := $(foreach b,$(BANKS) 28 29 30,-Wl-b_BANK$(b)=0x$(call HEXBANK,$(b))8000)
all: newt-voltage.sms
gen/assets.h: $(addprefix tools/,gen.py art.py bg.py levels.py audio.py)
	mkdir -p gen shots && python3 tools/gen.py
action.rel: SEG := --codeseg BANK28 --constseg BANK28
boss.rel: SEG := --codeseg BANK29 --constseg BANK29
screens.rel: SEG := --codeseg BANK30 --constseg BANK30
%.rel: src/%.c src/player.h src/game.h gen/assets.h
	sdcc $(CF) $(SEG) -c $< -o $@
bank%.rel: gen/assets.h
	sdcc -mz80 --constseg BANK$* -c gen/bank$*.c -o $@
newt-voltage.sms: main.rel player.rel action.rel boss.rel screens.rel $(foreach b,$(BANKS),bank$(b).rel)
	sdcc -o game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $(BF) $(DEVKIT)/lib/crt0_sms.rel main.rel player.rel $(DEVKIT)/lib/SMSlib.lib $(DEVKIT)/lib/PSGlib.lib $(foreach b,$(BANKS),bank$(b).rel) action.rel boss.rel screens.rel
	ihx2sms game.ihx $@
	python3 -c "d=open('$@','rb').read(); open('$@','wb').write(d.ljust(524288,b'\xff'))"
reach: gen/assets.h
	gcc -O2 -w -o tools/reach tools/reach.c && ./tools/reach
clean:
	rm -f *.rel *.ihx *.sym *.lst *.map *.noi *.lk *.asm *.rst
.PHONY: all clean reach
