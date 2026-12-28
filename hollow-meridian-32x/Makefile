# HOLLOW MERIDIAN 32X. Needs Chilly Willy's 32XDK (GENDEV) for both processors; `make art` also needs gcc, Python 3, numpy, scipy, Pillow.
GENDEV ?= /opt/toolchains/sega
SH = $(GENDEV)/sh-elf/bin/sh-elf-
MD = $(GENDEV)/m68k-elf/bin/m68k-elf-
OBJ ?= obj
ROM ?= rom/HollowMeridian32X.32x
SF = -m2 -mb -std=gnu11 -O2 -fomit-frame-pointer -fno-common -fno-strict-aliasing -fwrapv -Wall -Wno-unused-function -Wno-misleading-indentation -Wno-parentheses $(EXTRA)
HOT = $(addprefix $(OBJ)/,render.o geom.o sound.o view.o)
OBJS = $(OBJ)/crt0.o $(OBJ)/loops.o $(HOT) $(OBJ)/main.o $(OBJ)/game.o $(OBJ)/assets.o $(OBJ)/blobs.o
$(ROM): $(OBJS) src/mars.ld
	@mkdir -p rom
	$(SH)gcc -m2 -mb -nostdlib -T src/mars.ld -Wl,-Map=$(OBJ)/map.txt -o $(OBJ)/game.elf $(OBJS) -L$(GENDEV)/sh-elf/sh-elf/lib -L$(GENDEV)/sh-elf/lib/gcc/sh-elf/12.1.0 -lc -lgcc
	$(SH)size $(OBJ)/game.elf
	$(SH)objcopy -O binary $(OBJ)/game.elf $@
	python3 tools/romfix.py $@ --title "HOLLOW MERIDIAN 32X"
$(OBJ)/crt0.o: src/crt0.s $(OBJ)/m68k.bin
	@mkdir -p $(OBJ)
	sed 's#obj/m68k.bin#$(OBJ)/m68k.bin#' src/crt0.s > $(OBJ)/crt0_.s
	$(SH)as --small -I. $(OBJ)/crt0_.s -o $@
# hot files run from SDRAM: their code and constants are assembled into .data
RAMSEC = sed -E -e 's/^[[:space:]]*\.text[[:space:]]*$$/\t.section .data.code,"awx"/' -e 's/^[[:space:]]*\.section[[:space:]]+\.(text|rodata)[^,]*,.*$$/\t.section .data.code,"awx"/'
$(HOT): $(OBJ)/%.o: src/%.c src/*.h Makefile
	@mkdir -p $(OBJ)
	$(SH)gcc $(SF) -fno-section-anchors -S $< -o $(OBJ)/$*.s
	$(RAMSEC) $(OBJ)/$*.s > $(OBJ)/$*_.s
	$(SH)as --small $(OBJ)/$*_.s -o $@
$(OBJ)/%.o: src/%.c src/*.h
	@mkdir -p $(OBJ)
	$(SH)gcc $(SF) -c $< -o $@
$(OBJ)/loops.o: src/loops.s
	$(SH)as --small $< -o $@
$(OBJ)/assets.o: res/assets.c src/assets.h
	$(SH)gcc $(SF) -Isrc -c $< -o $@
$(OBJ)/blobs.o: res/blobs.s $(wildcard res/*.bin)
	$(SH)as -I. $< -o $@
$(OBJ)/m68k.bin: md/main.c md/crt0.s md/md.ld res/music.bin
	@mkdir -p $(OBJ)
	$(MD)as -m68000 --register-prefix-optional md/crt0.s -o $(OBJ)/mdcrt.o
	$(MD)gcc -m68000 -O2 -std=gnu11 -fomit-frame-pointer -ffreestanding -fno-store-merging -Wall $(EXTRA) -S md/main.c -o $(OBJ)/mdmain.s
	$(RAMSEC) $(OBJ)/mdmain.s > $(OBJ)/mdmain_.s
	$(MD)as -m68000 $(OBJ)/mdmain_.s -o $(OBJ)/mdmain.o
	$(MD)gcc -m68000 -nostdlib -T md/md.ld -o $(OBJ)/md.elf $(OBJ)/mdcrt.o $(OBJ)/mdmain.o -L$(GENDEV)/m68k-elf/lib/gcc/m68k-elf/12.1.0 -lgcc
	$(MD)objcopy -O binary $(OBJ)/md.elf $@
.PHONY: art sound clean
art:
	gcc -O3 -march=native -ffast-math -fopenmp -shared -fPIC tools/rt.c -o tools/rt.so -lm
	python3 tools/art.py && python3 tools/vgm2md.py
sound:
	python3 tools/sfx.py
clean:
	rm -rf obj rom
