#!/usr/bin/env bash
# SPDX-License-Identifier: MIT -- Copyright (c) 2026 Haroldo-OK. See LICENSE.
# Regression test for the smstest harness itself: builds raster.c, runs it in
# both render modes, and checks the pixels (see raster.c for what is expected).
#   bash selftest.sh [path/to/smstest]   (default: smstest on PATH)
# Needs SDCC + devkitSMS (DEVKIT, default ~/.devkitsms) and Python 3 + Pillow.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEVKIT="${DEVKIT:-$HOME/.devkitsms}"
SMSTEST="${1:-smstest}"
W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
cd "$W"
sdcc -c -mz80 -I"$DEVKIT/include" --peep-file "$DEVKIT/include/peep-rules.txt" "$HERE/raster.c" -o raster.rel >/dev/null
sdcc -o raster.ihx -mz80 --no-std-crt0 --data-loc 0xC000 "$DEVKIT/lib/crt0_sms.rel" raster.rel "$DEVKIT/lib/SMSlib.lib" >/dev/null 2>&1 || true
test -s raster.ihx
"$DEVKIT/bin/ihx2sms" raster.ihx raster.sms >/dev/null
cat > t.txt << 'EOF'
symbols raster.noi
run 60
expectvdp display 1
expectpace 0
waituntil frames_done > 40 60
print camera w1
screenshot default.ppm
liverender 1
run 2
print camera w1
screenshot live.ppm
liverender 0
hold 1+p2up+p21
run 3
expect port_dc == 0xAF w1
expect port_dd == 0xFB w1
hold right+p2down+p2right+p22
run 3
expect port_dc == 0x77 w1
expect port_dd == 0xF5 w1
hold none
run 3
expect port_dc == 0xFF w1
expect port_dd == 0xFF w1
expect 0x3800 == 1 v2
expect 0x3802 == 0 v2
expect frames_done > 50
pressuntil frames_done > 200 1 40 10
reset
run 20
expectvdp display 1
expect frames_done < 30
EOF
"$SMSTEST" raster.sms t.txt > log.txt || { cat log.txt; exit 1; }
python3 -I - "$W" << 'PY'
import re, sys
from PIL import Image
w = sys.argv[1]
cams = [int(c) for c in re.findall(r'print: camera = (\d+)', open(w + '/log.txt').read())]
fails = []
def chk(cond, msg):
    if not cond: fails.append(msg)
WHITE, RED = (255, 255, 255), (255, 0, 0)
def stripes_ok(im, y, scroll):        # even columns of the (scrolled) map are white
    for x in range(256):
        want = WHITE if (((x - scroll) & 255) >> 3) % 2 == 0 else (0, 0, 0)
        got = im.getpixel((x, y))
        if got not in (want, RED): return False
    return True
def red_in(im, y0, y1):
    return any(im.getpixel((x, y)) == RED for y in range(y0, y1 + 1) for x in range(256))
for name, cam, live in (('default', cams[0], False), ('live', cams[1], True)):
    im = Image.open(f'{w}/{name}.ppm').convert('RGB')
    top = (cam - 3) & 255           # the frame IRQ advanced the camera after the frame was drawn
    chk(stripes_ok(im, 40, top), f'{name}: top half not scrolled by {top}')
    chk(stripes_ok(im, 120, 0) and stripes_ok(im, 150, 0), f'{name}: bottom half not fixed by the line-interrupt split')
    chk(not red_in(im, 16, 23), f'{name}: row 2 shows a write made after the beam passed it')
    if live:
        chk(all(im.getpixel((x, y)) == RED for y in range(160, 168) for x in range(8)),
            'live: row 20 does not show the write made before the beam reached it')
    else:
        chk(not red_in(im, 160, 167), 'default: row 20 should show end-of-frame VRAM (reset in VBlank)')
    chk(all(im.getpixel((x, y)) == RED for y in range(120, 136) for x in range(200, 216)),
        f'{name}: magnified sprite does not cover 16x16 at (200,120)')
    chk(im.getpixel((216, 128)) != RED and im.getpixel((208, 136)) != RED,
        f'{name}: magnified sprite is larger than 16x16')
print('\n'.join(fails) if fails else 'selftest: ALL PASSED (HUD split, beam timing, pacing, sprite zoom, both joypads, VRAM reads, pressuntil, reset)')
sys.exit(1 if fails else 0)
PY
