#!/bin/bash
# ac6.sh <project root> <module> <out.o> [extra armclang options...]
#
# Compiles <root>/source/<module>/source/<module>.c with Arm Compiler 6.21 using the
# options of the original Keil MDK build, from <root>/project_KEIL_STM_<Mod>_Lib so
# that the relative source path is the one recorded in the original DWARF.
# The build directory name is taken from the file <root>/builddir.txt (one line).
set -e
T="$(cd "$(dirname "$0")" && pwd)"
# AC6_HOME: directory of Arm Compiler for Embedded 6.21 (bin/armclang, bin/armlink)
: "${AC6_HOME:?set AC6_HOME to the Arm Compiler 6.21 directory (bin/armclang)}"
AC="$AC6_HOME"
ROOT="$1"; MOD="$2"; OUT="$3"; shift 3
BD=$(cat "$ROOT/builddir.txt")
# compilation directory recorded in the DWARF (default: the Release_5.0 tree of the libHSO libraries)
CD="C:\\Motor_Control\\Dev\\Release_5.0\\PRCR\\ZEST\\zestbuild\\$BD"
if [ -f "$ROOT/compdir.txt" ]; then CD=$(cat "$ROOT/compdir.txt"); fi
export ARM_TOOL_VARIANT=ult
mkdir -p "$ROOT/$BD"
cd "$ROOT/$BD"
"$AC/bin/armclang" --target=arm-arm-none-eabi -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard \
    -std=c99 -O3 -fomit-frame-pointer -fshort-enums -fshort-wchar -ffunction-sections -g \
    -nostdinc -isystem "$ROOT/inc" -isystem "$("$AC/bin/armclang" -print-resource-dir)/include" \
    -I"../source/$MOD/include" -I../source/fixpmath \
    -fdebug-compilation-dir="$CD" \
    -fdebug-prefix-map="$ROOT/inc=C:\\Keil_v5\\ARM\\ARMCLANG\\Bin\\..\\include" \
    "$@" -c "../source/$MOD/source/$MOD.c" -o "$OUT"
