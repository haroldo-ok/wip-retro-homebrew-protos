D=$(HOME)/.devkitsms
B=2 3 4 5 6 7 8 9 10 11
BF=-Wl-b_BANK12=0xc8000 $(foreach b,$(B),-Wl-b_BANK$(b)=0x$(shell printf %x $(b))8000)
CF=$(X) -mz80 -I$(D)/include --peep-file $(D)/include/peep-rules.txt
drift.sms: src/main.c src/ui.c src/drift.h src/engine.s gen/gfx.c gen/bank5.c
	mkdir -p o
	sdcc $(CF) --opt-code-speed --max-allocs-per-node 5000 -c src/main.c -o o/main.rel
	sdcc $(CF) --codeseg BANK12 --constseg BANK12 -c src/ui.c -o o/ui.rel
	sdasz80 -plosgff -o o/engine.rel src/engine.s
	sdasz80 -plosgff -o o/tables.rel gen/tables.s
	for f in models planpal; do sdcc $(CF) -c gen/$$f.c -o o/$$f.rel || exit 1; done
	cat gen/bank3data.c gen/gfx.c > gen/bank3.c
	for b in $(B); do sdcc -mz80 --constseg BANK$$b -c gen/bank$$b.c -o o/bank$$b.rel || exit 1; done
	cd o && sdcc -Wl-u -o drift.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $(BF) $(D)/lib/crt0_sms.rel main.rel engine.rel tables.rel models.rel planpal.rel $(D)/lib/SMSlib.lib $(D)/lib/PSGlib.lib $(foreach b,$(B),bank$(b).rel) ui.rel
	$(D)/bin/ihx2sms o/drift.ihx drift.sms
	@grep -E "^_(CODE|DATA|HOME|INITIALIZED|GSINIT|TABS|INITIALIZER|GSFINAL) " o/drift.map
