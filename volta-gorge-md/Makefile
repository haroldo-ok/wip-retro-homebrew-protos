GENDEV ?= /opt/toolchains/sega
SH = $(GENDEV)/sh-elf/bin/sh-elf-
MD = $(GENDEV)/m68k-elf/bin/m68k-elf-
SHF = -std=gnu11 -m2 -mb -fomit-frame-pointer -fno-common -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections -DMARS -Isrc/core -Wall -Wno-misleading-indentation -Wno-parentheses -Wno-unused
ifdef BENCH
SHF += -DBENCH
endif
OBJ = build/crt0.o build/main.o build/render.o build/game.o build/data.o build/pcm.o
all: rom/volta_gorge.32x
gen/data.c: tools/bake.cpp
	mkdir -p gen shots && g++ -O2 -w -ffast-math $< -o bake && TK=1 TM=1 T2=1 ./bake
gen/songs.c gen/pcm.c: tools/audio.py tools/arrange.py tools/songs.py tools/themes.py
	python3 tools/audio.py
build/m68k.bin: src/md/crt0.s src/md/main.c gen/songs.c
	mkdir -p build rom
	$(MD)gcc -m68000 -Os -fomit-frame-pointer -fno-builtin -Wall -Wno-misleading-indentation -nostdlib -T $(GENDEV)/ldscripts/mars-md.ld src/md/crt0.s src/md/main.c gen/songs.c -lgcc -L$(GENDEV)/m68k-elf/lib/gcc/m68k-elf/12.1.0 -o build/m68k.elf
	$(MD)objcopy -O binary build/m68k.elf $@
build/crt0.o: src/mars/crt0.s build/m68k.bin
	$(SH)as --big $< -o $@
build/main.o: src/mars/main.c src/core/r32.h
	$(SH)gcc -c -O2 $(SHF) $< -o $@
build/render.o: src/core/render.c src/core/r32.h
	$(SH)gcc -c -O2 $(SHF) $< -o $@
build/game.o: src/core/game.c src/core/r32.h
	$(SH)gcc -c -Os $(SHF) $< -o $@
build/%.o: gen/%.c
	$(SH)gcc -c -O1 $(SHF) $< -o $@
rom/volta_gorge.32x: $(OBJ) src/mars/mars.ld
	$(SH)gcc -T src/mars/mars.ld -nostdlib -Wl,--gc-sections -Wl,-Map=build/vg.map $(OBJ) -L$(GENDEV)/sh-elf/lib/gcc/sh-elf/12.1.0 -lgcc -o build/vg.elf
	$(SH)size build/vg.elf
	$(SH)objcopy -O binary build/vg.elf build/vg.raw
	cp build/vg.raw $@ && python3 tools/romfix.py $@
