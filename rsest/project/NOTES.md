# rsest.o -- reconstruction notes

Object: `libRsEst.lib(rsest.o)`, ST X-CUBE-MCSDK 6.4.2, Arm Compiler 6.21.
Rebuilt with the same compiler and flags (`-std=c99 -O3 -fomit-frame-pointer -fshort-enums
-fshort-wchar -ffunction-sections -g`) from the sources written by `rsest/gen_rsest.py`.
Paths below are relative to the package root.

## Result (compare_report.txt)

```
DIFFER .debug_str                          2316 /  2316 bytes, 2 differing bytes
DIFFER .comment                              69 /   69 bytes, 1 differing bytes
sections identical: 150, different: 2 (of 152)
symbols identical (145)
line-table entries (file,line) with differing columns: 0 of 151
DWARF DIEs differing: 1 (counts 306 / 306)   <- only DW_AT_name of the compile unit
whole file: 33076 / 33076 bytes, 3 differing bytes -> different
```

The 3 remaining bytes are the ones that cannot be reproduced on Linux:

| section / offset | original | rebuilt | reason |
|---|---|---|---|
| `.comment` 0x40 | `armclang [5ec1fd00]` | `armclang [5ec1f900]` | compiler build number |
| `.debug_str` 0x3f | same string | same string | compiler build number |
| `.debug_str` 0x5a | `../source/rsest/source\rsest.c` | `../source/rsest/source/rsest.c` | Windows path separator in the CU name |

All code sections (including `.ccmram`), all `.rel.*`, `.ARM.exidx*`, the symbol table, the
line table (151 rows, all columns) and the remaining 305 DIEs are byte-identical.

## Certain (read from the object's DWARF, and confirmed by the rebuild)

- Function list, order, signatures (parameter types, `const`, names) and line numbers.
- Layout and declaration lines of `RSEST_Obj` / `RSEST_Params` (the public SDK header
  `rsest.h` of the libHSO libraries already matches them; it is copied as is into
  `source/rsest/include/`, only the internal prototypes are appended before the `#endif`).
- The line of every statement and the column of every token that carries a location.
- All numeric constants (380.0f, 0.00386f, 0.05f, 0.99f, 1.5f, 0.2f, shifts 10 / 8 / 5, ...).
- Names and types of all locals (`incFactR`, `Racdc`, `IncLimit`, `Isquared`, `Power`,
  `Rsinject_pur`, `deltaRfactor`, `rs_pu`, `Rfactor`, `rs_ohm`, `Rrated_ohm_fps`).
- `incFactR` is a *constant 0* on the `!injectActive` path: its location list has
  `DW_OP_lit0` entries and the code has `movs r1,#0` -> the declaration initialises it.
- `RSEST_run` is placed in `.ccmram` by an attribute on the line before the definition.
- The fixed-point helpers are the real SDK macros: the genuine `fixpmath.h` from the SDK
  (`source/fixpmath/`) reproduces every constant, helper call and column.

## Assumed (not recoverable from the object)

- Leading whitespace of every line is *fitted* by `fit.py` (`indent.json`); only the
  resulting columns are known, so the tab/space mix is not the original one.
- Comments (lines 1, 4, header line 186), the position of blank lines, and
  `#include <string.h>` on line 4 (a header that contributes no type or inline function
  leaves no trace in the file table, so its presence cannot be checked).
- The macro name `CCMRAM` (line 6).
- Header lines 186-188 (`/* Internal */` + prototypes of `RSEST_calcThermalK` /
  `RSEST_calcThermalLeak`, which are defined after their first use): the prototypes are
  required, their spelling is a guess.
- Several spellings give identical code and columns; the one in the generator was chosen:
  - 33: left operand must be 12 characters (`1.0f / .25f /` == `4.0f / 1.0f /` == `(float)4.0f /`).
  - 61, 63: a 6-character pointer name (`handle->`) is forced by the columns (`obj->` shifts them).
  - 90: `obj->dither = (obj->dither ^ 1) & 1;` (the `and` is located at the `&`, column 37).
  - 97: two spaces before the `+`.
  - 148: `FIXP24_mpy(obj->SkinFactor, obj->TempRfactor)` -- the multiplication is
    commutative but the `smull` operand order (0xc0) fixes the textual order.
  - 154: two statements on one line (`incFactR = ...; obj->current_is_low = false;`).
  - 171, 179: `FIXP20(1.0f / RSEST_getHeatCoeff(handle))` (inlined call, 2^20 literal in the pool).
  - 176: compound assignment `obj->tuning_deltaRfactor += ... - ...;`.
  - 194: `FIXPSCALED_floatToFIXPscaled(...); }` -- the closing brace shares the line.
  - 252: `(handle->rs_rated_ohm)*(handle->FullScaleAdmittance_MHO)`.
  - 296: `FIXP20_mpy(a, b)` (same expansion as `FIXP_MPY(a, b, 20)`).
  - 364, 369: `(bool)value` (the `cmp` sits at the cast column; `value != 0` would put it on the `!=`).
- Stubs: `inc/` holds minimal stand-ins for the compiler headers (`stdint.h` typedef lines
  moved to 63/64 to match the DWARF declaration lines, `string.h`, `stddef.h`, `math.h`).

## Compiler behaviour the reconstruction relies on (found by experiment)

- A merged `strd` / `ldrd` gets the location of the lowest-address member.
- `if` / compare locations use the column where the condition expression starts.
- For `a + b - c` the reassociated `sub` carries the `+` location and the `add` the `-` location;
  for `x += a - b` the `add` carries the `-` location and the `sub` the `+=` location.
- Identical tails of an if/else are merged and lose their location (`L0 C0` rows).
- `handle->flag = value != 0;` locates the compare at the `!=`, `(bool)value` at the cast.

## Regenerate

Paths relative to the package root (`rsest/gen_rsest.py` writes the header and the source; the
fitted indentation is in `indent.json` next to this file).

```
. ./env.sh                                  # AC6_HOME (Arm Compiler 6.21), LLVM_DWARFDUMP
python3 tools/fit.py rsest/project rsest orig/rsest.o rsest/gen_rsest.py    # writes indent.json, rsest.c, rsest.h, rsest_rebuilt.o
python3 tools/cmpobj.py orig/rsest.o rsest/project/rsest_rebuilt.o
```

`./verify.sh rsest` does the same in a temporary copy without `indent.json`, so that the fitting
is re-derived from scratch.
