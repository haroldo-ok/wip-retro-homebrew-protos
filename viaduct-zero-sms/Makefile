DK ?= $(HOME)/.devkitsms
export PATH := $(DK)/bin:$(PATH)
CF = -mz80 -I$(DK)/include --peep-file $(DK)/include/peep-rules.txt -Isrc
P = viaduct_zero
all: $(P).sms
src/data.h: tools/gen.py tools/music.py tools/scenes.py
	python3 tools/gen.py
main.rel: src/main.c src/data.h
	sdcc -c $(CF) --opt-code-speed --max-allocs-per-node 20000 $< -o $@
gfx.rel: src/data.h
	sdcc -c $(CF) src/gfx.c -o $@
bank%.rel: src/data.h
	sdcc -c $(CF) --constseg BANK$* src/bank$*.c -o $@
$(P).sms: main.rel gfx.rel bank2.rel bank3.rel bank4.rel bank5.rel bank6.rel bank7.rel bank8.rel bank9.rel bank10.rel bank11.rel bank12.rel bank13.rel bank14.rel bank15.rel
	sdcc -o $(P).ihx -mz80 --no-std-crt0 --data-loc 0xC000 -Wl-b_BANK2=0x28000 -Wl-b_BANK3=0x38000 -Wl-b_BANK4=0x48000 -Wl-b_BANK5=0x58000 -Wl-b_BANK6=0x68000 -Wl-b_BANK7=0x78000 -Wl-b_BANK8=0x88000 -Wl-b_BANK9=0x98000 -Wl-b_BANK10=0xA8000 -Wl-b_BANK11=0xB8000 -Wl-b_BANK12=0xC8000 -Wl-b_BANK13=0xD8000 -Wl-b_BANK14=0xE8000 -Wl-b_BANK15=0xF8000 $(DK)/lib/crt0_sms.rel $^ $(DK)/lib/SMSlib.lib $(DK)/lib/PSGlib.lib
	ihx2sms $(P).ihx $@
	truncate -s 256K $@
# same game, driven by the built-in road follower (tests only)
auto.sms: src/main.c gfx.rel bank2.rel bank3.rel bank4.rel bank5.rel bank6.rel bank7.rel bank8.rel bank9.rel bank10.rel bank11.rel bank12.rel bank13.rel bank14.rel bank15.rel
	sdcc -c $(CF) --opt-code-speed --max-allocs-per-node 20000 -DAUTOPILOT $< -o auto_main.rel
	sdcc -o auto.ihx -mz80 --no-std-crt0 --data-loc 0xC000 -Wl-b_BANK2=0x28000 -Wl-b_BANK3=0x38000 -Wl-b_BANK4=0x48000 -Wl-b_BANK5=0x58000 -Wl-b_BANK6=0x68000 -Wl-b_BANK7=0x78000 -Wl-b_BANK8=0x88000 -Wl-b_BANK9=0x98000 -Wl-b_BANK10=0xA8000 -Wl-b_BANK11=0xB8000 -Wl-b_BANK12=0xC8000 -Wl-b_BANK13=0xD8000 -Wl-b_BANK14=0xE8000 -Wl-b_BANK15=0xF8000 $(DK)/lib/crt0_sms.rel auto_main.rel $(filter %.rel,$^) $(DK)/lib/SMSlib.lib $(DK)/lib/PSGlib.lib
	ihx2sms auto.ihx $@
	truncate -s 256K $@
test: $(P).sms auto.sms
	mkdir -p shots; smstest $(P).sms tests/playtest.txt
	smstest auto.sms tests/auto.txt
clean:
	rm -f *.rel *.ihx *.sym *.lst *.map *.noi *.lk *.asm *.rst *.sms
