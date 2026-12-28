#!/usr/bin/env bash
# ---------------------------------------------------------------------------
# setup_toolchain.sh — prepare a working devkitSMS + SDCC build environment.
#
# Idempotent: safe to run repeatedly. On success it prints the paths you need
# and leaves a ready-to-use toolchain under $PREFIX (default: ~/.devkitsms).
#
#   PREFIX   install root for the devkitSMS libs/tools   (default ~/.devkitsms)
#   SKILL    path to this skill's root (auto-detected from the script location)
#
# What it does:
#   1. Ensures SDCC (Z80 cross-compiler) is available — installs 4.2 via apt if
#      missing. SDCC >= 4.2 is REQUIRED: the bundled SMSlib.lib is built with
#      the modern __sdcccall(1) convention and will not link against 3.x.
#   2. Builds the public-domain tools ihx2sms and folder2c from the bundled C
#      sources with the host gcc.
#   3. Installs the bundled, mutually-consistent SMSlib.lib / PSGlib.lib /
#      crt0_sms.rel / headers / peep-rules.txt into $PREFIX.
#   4. Builds the headless smstest emulator used for automated playtesting.
#   5. Runs a smoke build (a 3-line ROM) to prove the whole chain works.
#   6. Runs the smstest self-test (if Pillow is installed).
# ---------------------------------------------------------------------------
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SKILL="${SKILL:-$(cd "$SCRIPT_DIR/.." && pwd)}"
PREFIX="${PREFIX:-$HOME/.devkitsms}"
ASSETS="$SKILL/assets/devkitSMS"

mkdir -p "$PREFIX/lib" "$PREFIX/include" "$PREFIX/bin"

echo ">> devkitSMS setup"
echo "   skill  = $SKILL"
echo "   prefix = $PREFIX"

# 1. SDCC ---------------------------------------------------------------------
if ! command -v sdcc >/dev/null 2>&1; then
  echo ">> SDCC not found — attempting apt install (needs root/network)"
  if command -v sudo >/dev/null 2>&1; then SUDO=sudo; else SUDO=; fi
  # `apt-get update` exits non-zero if ANY configured source is broken (e.g. an
  # unrelated third-party repo whose key expired), which would silently skip the
  # install under `&&`. Tolerate a partial update: the Ubuntu archive usually
  # refreshed fine, and install will say clearly if sdcc still can't be found.
  $SUDO apt-get update -qq || echo "!! apt-get update reported errors (often an unrelated repo) — trying install anyway"
  $SUDO apt-get install -y sdcc >/dev/null || true
fi
if ! command -v sdcc >/dev/null 2>&1; then
  echo "!! SDCC is still not installed. Install SDCC >= 4.2 manually (apt/brew/sdcc.sourceforge.net) and re-run." >&2
  exit 1
fi
SDCC_VER="$(sdcc --version 2>/dev/null | head -1 | grep -oE '[0-9]+\.[0-9]+\.[0-9]+' | head -1 || true)"
echo ">> SDCC $SDCC_VER"
case "$SDCC_VER" in
  4.[2-9]*|[5-9].*) : ;;
  *) echo "!! WARNING: SDCC $SDCC_VER < 4.2 — the bundled SMSlib.lib may not link." ;;
esac

# 2. Tools --------------------------------------------------------------------
echo ">> building ihx2sms + folder2c"
gcc -O2 -w -o "$PREFIX/bin/ihx2sms"  "$ASSETS/ihx2sms.c"
gcc -O2 -w -o "$PREFIX/bin/folder2c" "$ASSETS/folder2c.c"
cp "$ASSETS/assets2banks.py" "$PREFIX/bin/assets2banks.py"

# 3. Libs / headers -----------------------------------------------------------
echo ">> installing SMSlib / PSGlib / crt0"
cp "$ASSETS"/SMSlib.lib "$ASSETS"/SMSlib_GG.lib "$ASSETS"/PSGlib.lib "$PREFIX/lib/"
cp "$ASSETS"/crt0_sms.rel "$PREFIX/lib/"
cp "$ASSETS"/SMSlib.h "$ASSETS"/PSGlib.h "$ASSETS"/peep-rules.txt "$PREFIX/include/"

# 4. Test harness -------------------------------------------------------------
echo ">> building smstest headless emulator"
gcc -O2 -w -o "$PREFIX/bin/smstest" "$SKILL/assets/smstest/smstest.c" "$SKILL/assets/smstest/z80.c"
install -m 755 "$SKILL/assets/smstest/prof_report.py" "$PREFIX/bin/prof_report.py"
install -m 755 "$SKILL/assets/smstest/prof2.py" "$PREFIX/bin/prof2.py"

# 5. Smoke build --------------------------------------------------------------
echo ">> smoke build"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
cat > "$TMP/smoke.c" <<'EOF'
#include "SMSlib.h"
void main(void){ SMS_displayOn(); for(;;) SMS_waitForVBlank(); }
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
EOF
sdcc -c -mz80 -I"$PREFIX/include" --peep-file "$PREFIX/include/peep-rules.txt" "$TMP/smoke.c" -o "$TMP/smoke.rel"
sdcc -o "$TMP/smoke.ihx" -mz80 --no-std-crt0 --data-loc 0xC000 \
     "$PREFIX/lib/crt0_sms.rel" "$TMP/smoke.rel" "$PREFIX/lib/SMSlib.lib"
"$PREFIX/bin/ihx2sms" "$TMP/smoke.ihx" "$TMP/smoke.sms" >/dev/null
test -s "$TMP/smoke.sms" && echo "   OK — produced a $(stat -c%s "$TMP/smoke.sms")-byte ROM"

# 6. Harness self-test (raster split, beam timing, pacing) — needs Pillow -----
if python3 -c 'import PIL' 2>/dev/null; then
  echo ">> smstest self-test"
  DEVKIT="$PREFIX" bash "$SKILL/assets/smstest/selftest/selftest.sh" "$PREFIX/bin/smstest" | sed 's/^/   /' \
    || echo "!! smstest self-test FAILED — screenshots of raster effects may be wrong"
else
  echo ">> skipping smstest self-test (python3 Pillow not installed)"
fi

cat <<EOF

>> Done. Add the tools to PATH and point SDCC at the devkit:
     export PATH="$PREFIX/bin:\$PATH"
   Build flags for a project:
     CFLAGS  = -mz80 -I$PREFIX/include --peep-file $PREFIX/include/peep-rules.txt
     LDFLAGS = -mz80 --no-std-crt0 --data-loc 0xC000
     LINK    = sdcc \$(LDFLAGS) $PREFIX/lib/crt0_sms.rel <your .rel files> \\
                    $PREFIX/lib/SMSlib.lib $PREFIX/lib/PSGlib.lib -o game.ihx
     ROM     = ihx2sms game.ihx game.sms
EOF
