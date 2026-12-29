#!/bin/bash
# build_mpott.sh -- compile the reconstructed mp_one_touch_tuning.c with Arm Compiler 6.22 (no -g,
# as the original libMP objects) for byte-exact comparison against orig_mp/mp_one_touch_tuning_o_<variant>.o.
# Option set deduced from the original .ARM.attributes / disassembly:
#   -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard: the original carries
#   Tag_ABI_VFP_args="VFP registers" and OTT_SpeedCtrl receives its float argument in s0
#   (hard-float ABI); softfp changes OTT_fGetNominalSpeedRPM to LDR r0 and the SpeedCtrl prologue.
#   -fshort-enums, -fshort-wchar, -ffunction-sections, no -g, -O3.
# -DOTT_RECONSTRUCT_BARRIER is defined by default: the __builtin_assume barrier in OTT_SpeedCtrl
# keeps SimplifyCFG from speculating the stabCnt store (8 differing bytes instead of 14);
# build with NOBARRIER=1 to compile the plain source.
# VARIANT selects the target flavour (default armv7):
#   armv7 -> -mcpu=cortex-m4               -> mpott_rebuilt.o
#   armv8 -> -mcpu=cortex-m33+nodsp -mfpu=fpv5-sp-d16 -> mpott_armv8.o
#   g4    -> like armv7 (no CORDIC use in this module) -> mpott_g4.o
# Environment: AC6_622 = Arm Compiler 6.22 directory (bin/armclang); OPT selects the -O level;
# EXTRA appends extra options (experiments).
set -e
T="$(cd "$(dirname "$0")" && pwd)"
R="$T/project"
: "${AC6_622:?set AC6_622 to the Arm Compiler 6.22 directory}"
A="$AC6_622/bin"
SRC="$R/source/mp_one_touch_tuning/source/mp_one_touch_tuning.c"
INC="$R/source/mp_one_touch_tuning/include"
export ARM_TOOL_VARIANT=ult
FLAG=-DOTT_RECONSTRUCT_BARRIER
[ "${NOBARRIER:-0}" = 1 ] && FLAG=
OPT=${OPT:--O3}
VARIANT=${VARIANT:-armv7}
case "$VARIANT" in
  armv7) CPU=cortex-m4;        FPU=fpv4-sp-d16; OUT="$R/mpott_rebuilt.o" ;;
  armv8) CPU=cortex-m33+nodsp; FPU=fpv5-sp-d16; OUT="$R/mpott_armv8.o" ;;
  g4)    CPU=cortex-m4;        FPU=fpv4-sp-d16; OUT="$R/mpott_g4.o" ;;
  *) echo "unknown VARIANT $VARIANT (armv7|armv8|g4)"; exit 1 ;;
esac

"$A/armclang" --target=arm-arm-none-eabi -mcpu=$CPU -mthumb -mfpu=$FPU -mfloat-abi=hard \
    -std=c99 "$OPT" -fomit-frame-pointer -fshort-enums -fshort-wchar -ffunction-sections $FLAG $EXTRA \
    -I"$INC" \
    -c "$SRC" -o "$OUT"
echo "built ($VARIANT, $OPT $FLAG $EXTRA): $OUT"
