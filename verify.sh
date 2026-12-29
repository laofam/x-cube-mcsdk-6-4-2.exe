#!/bin/bash
# verify.sh [module ...]   -- regenerate, rebuild each libHSO module with Arm Compiler 6.21 and
# compare it with the original object (default: hso impedcorr polpulse rsest rstemp).
# Environment: AC6_HOME (Arm Compiler 6.21 directory), LLVM_DWARFDUMP (llvm-dwarfdump),
#              python3 with pyelftools (see env.sh.example).
set -e
T="$(cd "$(dirname "$0")" && pwd)"
: "${AC6_HOME:?set AC6_HOME to the Arm Compiler 6.21 directory}"
export LLVM_DWARFDUMP="${LLVM_DWARFDUMP:-llvm-dwarfdump}"
PY="${PYTHON:-python3}"
[ $# -gt 0 ] || set -- hso impedcorr polpulse rsest rstemp
for m in "$@"; do
  if [ "$m" = rstemp ]; then
    # the build script works relative to a package root: stage orig/ and tools/ next to a copy
    d=$(mktemp -d); mkdir -p "$d/orig" "$d/tools"
    cp -r "$T/rstemp" "$d/rstemp"; cp "$T/orig/rstemp.o" "$d/orig/"; cp "$T/tools/"*.py "$T/tools/ac6.sh" "$d/tools/"
    rm -f "$d/rstemp/project/indent.json"
    ( cd "$d/rstemp" && bash build.sh )
    rm -rf "$d"
    continue
  fi
  d=$(mktemp -d); cp -r "$T/$m/project/." "$d/"; rm -f "$d/indent.json"
  ( cd "$T/tools" && "$PY" fit.py "$d" "$m" "$T/orig/$m.o" "$T/$m/gen_$m.py" | tail -2 )
  "$PY" "$T/tools/cmpobj.py" "$T/orig/$m.o" "$d/${m}_rebuilt.o" | tail -4
  rm -rf "$d"
done
