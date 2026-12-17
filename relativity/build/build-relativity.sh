#!/bin/bash
# Relativity toolkit (Lorentz + Galileo + constants/formulas) add-in builder.
set -e
# Self-locating: works from wherever this script lives (src/ inside 05 LORENTZ).
cd "$(dirname "$0")"
ROOT="$(cd .. && pwd)"

GCC=/c/sh-elf/bin/sh-elf-gcc.exe
OBJCOPY=/c/sh-elf/bin/sh-elf-objcopy.exe
FXGXA=/c/fxsdk/bin/fxgxa.exe
LIB=/c/sh-elf/lib/gcc/sh-elf/13.3.0

cp /c/fxsdk/bin/libpng16-16.dll . 2>/dev/null || true

CFLAGS="-DFXCG50 -DTARGET_FXCG50 -O3 -DNDEBUG -m4-nofpu -mb -ffreestanding -nostdlib -Wa,--dsp -Wall -Wextra -Os -fstrict-volatile-bitfields -IC:/fxsdk/include -IC:/fxsdk/share/fxsdk/sysroot/sh3eb-elf/include"

SRCS="solve.c galileo.c dilation.c views.c solver_screen.c tables.c main.c"
OBJS="solve.o galileo.o dilation.o views.o solver_screen.o tables.o main.o"

echo "[1/5] compile ($(echo $SRCS | wc -w) units)"
for s in $SRCS; do
  o="${s%.c}.o"
  echo "  CC $s"
  $GCC $CFLAGS -c "$s" -o "$o"
done

echo "[2/5] link"
$GCC -nostdlib -Wl,--no-warn-rwx-segments -T "$LIB/fxcg50.ld" \
  $OBJS -o relativity.elf \
  -lgcc "$LIB/libgint-cg.a" "$LIB/libc.a" "$LIB/libgint-cg.a" "$LIB/libc.a" \
  -lopenlibm -lgcc

echo "[3/5] objcopy"
$OBJCOPY -O binary -R .bss -R .gint_bss relativity.elf relativity.bin

echo "[4/5] pack g3a"
$FXGXA --g3a -n "Relativity" \
  --icon-uns="$ROOT/icons/icon-relativity-uns.png" --icon-sel="$ROOT/icons/icon-relativity-sel.png" \
  relativity.bin -o "$ROOT/RELATIVITY.g3a"

echo "[5/5] verify"
$FXGXA -d "$ROOT/RELATIVITY.g3a" > "$ROOT/build/verify.txt" 2>&1 || true
echo -n "OK count: "; grep -a -o "OK" "$ROOT/build/verify.txt" | wc -l
echo -n "FAIL count: "; grep -a -o "FAIL" "$ROOT/build/verify.txt" | wc -l
grep -a -i -E "Program name|Internal name" "$ROOT/build/verify.txt" | head -10
ls -l "$ROOT/RELATIVITY.g3a"
md5sum "$ROOT/RELATIVITY.g3a"
