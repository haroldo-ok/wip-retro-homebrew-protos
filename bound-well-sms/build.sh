set -e; cd "$(dirname "$0")"; export PATH=$HOME/.devkitsms/bin:$PATH; D=$HOME/.devkitsms; mkdir -p build shots
[ -f build/views.bin ] || { g++ -O3 -march=native -ffast-math -o build/render tools/render.cpp; ./build/render 12 148 0 7; python3 tools/sprites.py; }
cd build; sdcc -c -mz80 -I$D/include --opt-code-speed --max-allocs-per-node 20000 --peep-file $D/include/peep-rules.txt ../src/main.c -o main.rel
sdcc -o game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $D/lib/crt0_sms.rel main.rel $D/lib/SMSlib.lib
cd ..; python3 tools/mkrom.py
