# make            build volt-orchard.sms
# make preview    draw every table with walls, sensors and ramps marked (preview/ folder)
# make editor     rebuild editor.html, the visual table editor, from the current tables
# make new        copy a table into a new folder:  make new FROM=2-frost TO=4-mytable
# make test       run the automatic tests (needs the smstest emulator)
DK ?= $(HOME)/.devkitsms
export PATH := $(DK)/bin:$(PATH)
CFLAGS = -mz80 --opt-code-speed --max-allocs-per-node 20000 -I$(DK)/include -Ibuild -Isrc --peep-file $(DK)/include/peep-rules.txt $(EXTRA)
TABLES := $(sort $(patsubst %/,%,$(dir $(wildcard tables/*/table.ini))))
BINS := $(foreach t,$(TABLES),build/$(notdir $t).stamp)
GAME ?= volt-orchard.sms
# remember which tables there were, so adding, removing or renaming one rebuilds the rest
$(shell mkdir -p build; echo '$(TABLES)' | cmp -s - build/tables.list || { rm -f build/*.stamp; echo '$(TABLES)' > build/tables.list; })
all: $(GAME)
build/config.h: build/tables.list settings/game.ini $(wildcard tables/*/table.ini) $(wildcard tables/*/layout.txt) tools/config.py tools/layout.py $(wildcard music/*.txt)
	@mkdir -p build && python3 tools/config.py build
build/snd.h: tools/music.py $(wildcard music/*.txt)
	@mkdir -p build && python3 tools/music.py build
number = $(words $(shell for t in $(TABLES); do echo $$t; [ $$t = $(1) ] && break; done))
.SECONDEXPANSION:
build/%.stamp: tables/$$*/layout.txt tables/$$*/art.py tools/gen.py tools/layout.py tools/kit.py tools/art.py build/config.h
	@echo "== table $*" && python3 tools/gen.py build tables/$* $(call number,tables/$*) | grep -E "slots|streamed|\*\*\*" ; test $${PIPESTATUS:-0} = 0 && touch $@
build/banks.h: build/tables.list $(BINS) build/snd.h tools/pack.py
	@python3 tools/pack.py build $(words $(TABLES))
build/main.rel: $(wildcard src/*) build/banks.h build/config.h build/snd.h
	sdcc -c $(CFLAGS) src/main.c -o $@
build/trig.rel: build/banks.h
	sdcc -c $(CFLAGS) build/trig.c -o $@
$(GAME): build/main.rel build/trig.rel tools/mkrom.py
	sdcc -o build/game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $(DK)/lib/crt0_sms.rel build/main.rel build/trig.rel $(DK)/lib/SMSlib.lib $(DK)/lib/PSGlib.lib
	ihx2sms build/game.ihx build/code.sms
	python3 tools/mkrom.py build/code.sms $@ build/data.bin
preview: build/config.h
	@n=0; for t in $(TABLES); do n=$$((n+1)); python3 tools/gen.py build $$t $$n --preview | grep wrote || exit 1; done
editor: preview
	@python3 tools/mkeditor.py
new:
	@test -n "$(FROM)" && test -n "$(TO)" && test ! -e tables/$(TO) && cp -r tables/$(FROM) tables/$(TO) && echo "created tables/$(TO) - edit it, then run make"
test: all
	@mkdir -p shots && python3 tools/mktest.py && for t in tests/*.txt; do echo "$$t: $$(smstest $(GAME) $$t | tail -1)"; done
clean:
	rm -rf build shots preview $(GAME)
build/tables.list: ;
.PHONY: all preview editor new test clean
