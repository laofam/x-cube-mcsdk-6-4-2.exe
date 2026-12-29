#!/bin/bash
# libmp/verify.sh -- rebuild the three libMP modules for armv7 / armv8 / g4 with Arm Compiler 6.22
# and print the byte-exact status against the original objects in ../orig_mp/.
# Environment: AC6_622 = Arm Compiler 6.22 directory, ARM_TOOL_VARIANT=ult (Community licence),
# python3 with pyelftools.  The rebuilt objects are written next to the sources (project/*.o).
set -e
T="$(cd "$(dirname "$0")" && pwd)"
P="$(cd "$T/.." && pwd)"
: "${AC6_622:?set AC6_622 to the Arm Compiler 6.22 directory}"
for v in armv7 armv8 g4; do
  (cd "$T" && VARIANT=$v bash build_mpht.sh)
  (cd "$T" && VARIANT=$v bash build_mpott.sh)
  (cd "$T" && VARIANT=$v bash build_mpscc.sh)
done
python3 "$T/status.py" "$P" --md "$T/status.md"
