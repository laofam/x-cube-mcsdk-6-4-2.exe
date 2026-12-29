#!/bin/bash
# build_mpht.sh -- compile the reconstructed mp_hall_tuning.c with Arm Compiler 6.22 (no -g, as
# the original libMP objects) for byte-exact comparison against orig_mp/mp_hall_tuning_o_<variant>.o.
#
# Options deduced from the original .ARM.attributes / disassembly:
#   -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard (the original .ARM.attributes carries Tag 28 ABI_VFP_args=1)
#   -fshort-enums (Tag_ABI_enum_size=1), -fshort-wchar (Tag_ABI_PCS_wchar_t=2)
#   -ffunction-sections; no -g (no DWARF line info in the original)
# Remaining differences with the original objects: .comment (armclang build id 5ee92200 vs
# 5ee92100) and .ARM.attributes (the original carries an extra Tag_ABI_opt_size=1; every option
# that emits it (-Os/-Oz/-O2/-Ofast) changes the code bytes, so it is a documented residual).
#
# Environment: AC6_622 = Arm Compiler 6.22 directory (bin/armclang); the licence comes from
# Arm's compiler management (armlm), ARM_TOOL_VARIANT=ult = Keil MDK Community licence.
#   OPT selects the optimiser level (default -O3), EXTRA appends extra options (experiments).
set -e
T="$(cd "$(dirname "$0")" && pwd)"
R="$T/project"
: "${AC6_622:?set AC6_622 to the Arm Compiler 6.22 directory}"
A="$AC6_622/bin"
SRC="$R/source/mp_hall_tuning/source/mp_hall_tuning.c"
INC="$R/source/mp_hall_tuning/include"
export ARM_TOOL_VARIANT=ult
OPT=${OPT:--O3}
# VARIANT selects the target flavour (default armv7):
#   armv7 -> -mcpu=cortex-m4    -mfpu=fpv4-sp-d16  -> mpht_rebuilt.o    (all .text byte-exact)
#   armv8 -> -mcpu=cortex-m33+nodsp -mfpu=fpv5-sp-d16 -> mpht_armv8.o   (all .text byte-exact; +nodsp
#             because the original armv8 object has no DSP-extension tag and plain cortex-m33
#             picks SXTH+ADDS instead of SXTAH at the wSinSumk += hSin sites, 13 bytes off)
#   g4    -> same CPU/FPU as armv7 plus -DHT_HW_CORDIC -> mpht_g4.o. The original g4 object
#             inlines the STM32G4 CORDIC peripheral (CRR=0x100062, WDATA 0x40020C04,
#             RDATA 0x40020C08) at the 13 MCM_PhaseComputation sites. HT_Init and
#             HT_GetPhaseShift are byte-exact; HT_MF differs in register allocation (see README.md).
VARIANT=${VARIANT:-armv7}
case "$VARIANT" in
  armv7) CPU=cortex-m4;        FPU=fpv4-sp-d16; OUT="$R/mpht_rebuilt.o"; DEF= ;;
  armv8) CPU=cortex-m33+nodsp; FPU=fpv5-sp-d16; OUT="$R/mpht_armv8.o";  DEF= ;;
  g4)    CPU=cortex-m4;        FPU=fpv4-sp-d16; OUT="$R/mpht_g4.o";     DEF="-DHT_HW_CORDIC" ;;
  *) echo "unknown VARIANT $VARIANT (armv7|armv8|g4)"; exit 1 ;;
esac

"$A/armclang" --target=arm-arm-none-eabi -mcpu=$CPU -mthumb -mfpu=$FPU -mfloat-abi=hard \
    -std=c99 "$OPT" -fomit-frame-pointer -fshort-enums -fshort-wchar -ffunction-sections $DEF $EXTRA \
    -I"$INC" \
    -c "$SRC" -o "$OUT"
echo "built ($VARIANT, $OPT $DEF $EXTRA): $OUT"
