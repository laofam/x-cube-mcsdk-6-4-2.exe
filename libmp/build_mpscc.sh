#!/bin/bash
# build_mpscc.sh -- compile the reconstructed mp_self_com_ctrl.c with Arm Compiler 6.22 (no -g, as
# the original libMP objects) for byte-exact comparison against orig_mp/mp_self_com_ctrl_o_<variant>.o.
# Option set deduced from the original .ARM.attributes / disassembly (same as build_mpott.sh):
#   -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
#   -fshort-enums, -fshort-wchar, -ffunction-sections, no -g, plain -O3 (its default partial
#   unrolling of the 256-element loops of SCC_DetectBemf gives the rolled-outer + literal-inner
#   shape of the original; UNROLLFLAG=-fno-unroll-loops is kept for experiments only).
# VARIANT selects the target flavour (default armv7):
#   armv7 -> -mcpu=cortex-m4               -> mpscc_rebuilt.o
#   armv8 -> -mcpu=cortex-m33+nodsp -mfpu=fpv5-sp-d16 -> mpscc_armv8.o
#   g4    -> like armv7                     -> mpscc_g4.o
# Environment: AC6_622 = Arm Compiler 6.22 directory (bin/armclang); EXTRA appends extra options
# (experiments); OPT selects the -O level (default -O3).
set -e
T="$(cd "$(dirname "$0")" && pwd)"
R="$T/project"
: "${AC6_622:?set AC6_622 to the Arm Compiler 6.22 directory}"
A="$AC6_622/bin"
SRC="$R/source/mp_self_com_ctrl/source/mp_self_com_ctrl.c"
INC="$R/source/mp_self_com_ctrl/include"
export ARM_TOOL_VARIANT=ult
OPT=${OPT:--O3}
VARIANT=${VARIANT:-armv7}
# UNROLLFLAG selects the unrolling flag (default none = plain -O3 unrolling;
# UNROLLFLAG=-fno-unroll-loops disables it for experiments)
UNROLLFLAG=${UNROLLFLAG:-none}
[ "$UNROLLFLAG" = "none" ] && UNROLLFLAG=""   # "none" = let -O3 unroll
case "$VARIANT" in
  armv7) CPU=cortex-m4;        FPU=fpv4-sp-d16; OUT="$R/mpscc_rebuilt.o" ;;
  armv8) CPU=cortex-m33+nodsp; FPU=fpv5-sp-d16; OUT="$R/mpscc_armv8.o" ;;
  g4)    CPU=cortex-m4;        FPU=fpv4-sp-d16; OUT="$R/mpscc_g4.o" ;;
  *) echo "unknown VARIANT $VARIANT (armv7|armv8|g4)"; exit 1 ;;
esac

"$A/armclang" --target=arm-arm-none-eabi -mcpu=$CPU -mthumb -mfpu=$FPU -mfloat-abi=hard \
    -std=c99 "$OPT" -fomit-frame-pointer -fshort-enums -fshort-wchar -ffunction-sections $UNROLLFLAG $EXTRA \
    -I"$INC" \
    -c "$SRC" -o "$OUT"
echo "built ($VARIANT, $OPT $EXTRA): $OUT"
