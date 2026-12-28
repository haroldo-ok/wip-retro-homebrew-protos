set -e
cd "$(dirname "$0")"; DK=$HOME/.devkitsms; SK=$(ls -d $HOME/.claude/skills/synced/*/sega-master-system-devkitsms 2>/dev/null|head -1)
F="-mz80 -I$DK/include --peep-file $DK/include/peep-rules.txt -Igen --opt-code-speed"
sdcc -c $F src/main.c -o build/main.rel; sdcc -c $F gen/data.c -o build/data.rel
sdcc -o build/game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $DK/lib/crt0_sms.rel build/main.rel build/data.rel $DK/lib/SMSlib.lib $DK/lib/PSGlib.lib
$DK/bin/ihx2sms build/game.ihx build/code.sms
python3 tools/mkrom.py build/code.sms gen/banks.bin DeepVector3D.sms
