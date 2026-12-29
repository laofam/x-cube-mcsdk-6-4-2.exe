#!/bin/bash
# build.sh -- regenerate, compile and compare rstemp (the original object is an ORC container).
#
#   rstemp/build.sh [cmpobj options...] [--nofit] [--noorig]
#
# 1. gen_rstemp.py writes the sources into <pkg>/rstemp/project
# 2. ac6.sh compiles them with Arm Compiler 6.21 (project_KEIL_STM_RsTemp_Lib)
# 3. armlink --partial links both the original and the rebuilt object with the same anchor object
#    (same command line, both staged as plink/in.o) into plain ELF files
# 4. cmpobj.py compares the two partial-link outputs
# Environment: AC6_HOME, LLVM_DWARFDUMP (see env.sh); PYTHONPATH with pyelftools.
set -e
T="$(cd "$(dirname "$0")" && pwd)"
R=$T/project
export ARM_TOOL_VARIANT=ult
A=${AC6_HOME:?AC6_HOME not set}/bin
export LLVM_DWARFDUMP=${LLVM_DWARFDUMP:-llvm-dwarfdump}
ARGS=(); NOFIT=0; NOORIG=0
for a in "$@"; do
  case "$a" in --nofit) NOFIT=1 ;; --noorig) NOORIG=1 ;; *) ARGS+=("$a") ;; esac
done
python3 "$T/gen_rstemp.py" "$R"
if [ $NOFIT = 0 ]; then
  rm -f "$R/indent.json"
  (cd "$T/../tools" && python3 fit.py "$R" rstemp "$R/orig_partial.o" "$T/gen_rstemp.py" | grep -vE '^(lines differing before|indents fixed)' || true)
fi
(cd "$T/../tools" && ./ac6.sh "$R" rstemp "$R/rstemp_rebuilt.o")
mkdir -p "$R/plink"
cp "$R/anchor.o" "$R/plink/anchor.o"
pl() { cp "$1" "$R/plink/in.o"; (cd "$R/plink" && "$A/armlink" --partial --cpu=Cortex-M4 --fpu=FPv4-SP --output=out.o anchor.o in.o >/dev/null 2>&1) \
        || { echo "partial link of $1 failed"; exit 2; }; mv "$R/plink/out.o" "$2"; }
[ $NOORIG = 1 ] || pl "$T/../orig/rstemp.o" "$R/orig_partial.o"
pl "$R/rstemp_rebuilt.o" "$R/built_partial.o"
python3 "$T/../tools/cmpobj.py" "$R/orig_partial.o" "$R/built_partial.o" "${ARGS[@]}" | tee "$R/compare_report.txt"
