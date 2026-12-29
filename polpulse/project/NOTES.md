# polpulse.o -- reconstruction notes

Reconstruction of the C source of `polpulse.o` (ST X-CUBE-MCSDK 6.4.2, `libPolPulse.lib`),
recompiled with the same compiler (Arm Compiler for Embedded 6.21, `ac6.sh`).

## Result

`cmpobj.py <original> <polpulse_rebuilt.o>` (full output in `compare_report.txt`):

```
DIFFER .debug_str                          1884 /  1884 bytes, 2 differing bytes
DIFFER .comment                              69 /    69 bytes, 1 differing bytes
sections identical: 105, different: 2 (of 107)
symbols identical (102)
line-table entries (file,line) with differing columns: 0 of 121
DIE #0: orig ('compile_unit', '../source/polpulse/source\\\\polpulse.c', ...) | built (..., '../source/polpulse/source/polpulse.c', ...)
DWARF DIEs differing: 1 (counts 225 / 225)
whole file: 23460 / 23460 bytes, 3 differing bytes -> different
```

All code sections (`.text.*`, `.ccmram`), all relocation sections, `.ARM.exidx*`, the symbol
table, the line table, `.debug_loc`, `.debug_ranges`, `.debug_frame` and `.debug_info` are
byte-identical.  The whole file differs in exactly the 3 known bytes:

| file offset | section  | original | rebuilt | reason |
|-------------|----------|----------|---------|--------|
| 0x1cdf      | .debug_str | `armclang [5ec1fd00]` | `armclang [5ec1f900]` | compiler build id |
| 0x1cfd      | .debug_str | `../source/polpulse/source\polpulse.c` | `.../source/polpulse.c` | Windows path separator in the CU name |
| 0x243c      | .comment   | `armclang [5ec1fd00]` | `armclang [5ec1f900]` | compiler build id |

The "DIE #0" line of `cmpobj.py` is the CU name, i.e. the path separator byte above; no other
DIE differs.

## Files

Paths relative to the package root.

* `polpulse/gen_polpulse.py` -- generator: writes `source/polpulse/include/polpulse.h` (private
  header) and `source/polpulse/source/polpulse.c`; applies `indent.json` when present.
* `indent.json` (in this directory) -- leading indentation per line, fitted by `fit.py` (the object
  file only records columns, so the leading whitespace is reconstructed, not recovered).
* `polpulse_rebuilt.o`, `compare_report.txt` -- final build and comparison.

Rebuild:

```
. ./env.sh                                  # AC6_HOME (Arm Compiler 6.21), LLVM_DWARFDUMP
python3 tools/fit.py polpulse/project polpulse orig/polpulse.o polpulse/gen_polpulse.py
python3 tools/cmpobj.py orig/polpulse.o polpulse/project/polpulse_rebuilt.o
```

`./verify.sh polpulse` does the same in a temporary copy without `indent.json`, so that the fitting
is re-derived from scratch.

## What is certain (taken from the DWARF of the original)

* Function order, names, return and parameter types, parameter names, declaration lines.
* All struct/enum/typedef names, member names, member order and declaration lines
  (`polpulse.h` lines 12-98), the `bool` (`_Bool`) members, the array bound 6.
* Names and declaration lines of all local variables (there is no local whose name the DWARF
  does not give); `POLPULSE_clear`, `POLPULSE_preparePulse`, `POLPULSE_takeSample` and
  `POLPULSE_postcalc` are `inline` functions with external linkage (out-of-line copies exist),
  inlined into `POLPULSE_runBackground` / `POLPULSE_run`; `POLPULSE_run`,
  `POLPULSE_preparePulse` and `POLPULSE_takeSample` live in `.ccmram`.
* Every statement sits on the line and (via `fit.py`) at the column the line table records.
* `POLPULSE_runBackground`: the local `state` has no location in the original DWARF and the
  common `obj->state` store carries a "line 0" location (the row `169, column 0`), which the
  compiler produces when it merges identical instructions that come from different source
  locations (seen in the pass dumps for the same kind of store in `POLPULSE_run`).  This is
  reproduced by giving each `switch` case its own `obj->state = ...` store as its last
  statement, with `state` only read; assigning the local and storing once after the `switch`
  gives a located variable and a located store instead.
* `POLPULSE_precalc` line 207: `memset(obj->Data, ...)` with the callee at column 2 and the
  address at column 14.  The `__aeabi_memclr4` libcall needs an aligned `llvm.memset`; the
  zero-fill loop alternatives would need a loop variable, which the DWARF does not have.
* `POLPULSE_precalc`: `limit` is a plain (non-const) `float_t` (its DIE refers to `float_t`,
  and `const float_t` is first emitted with the setters).

## Assumptions (not recoverable from the object file)

Headers (project skeleton, modified for this module only):

1. `source/fixpmath/fixpmath.h`: copy of the SDK header without `FIXP_mpyFIXPscaled_sat32`
   (7 lines), so that `FIXP30_polar` is declared at line 305 as the original DWARF records.
2. `inc/stdint.h`: `uint16_t` typedef moved to line 63 (DWARF: `stdint.h:63`).
3. `inc/string.h`: `memset(void *, int, size_t)`.  With the skeleton's `unsigned long` the
   compiler does not treat `memset` as a builtin, loses the alignment of the destination and
   emits `__aeabi_memclr` instead of `__aeabi_memclr4`.
4. `source/polpulse/include/polpulse.h` (private header): the type/enum definitions are
   certain, but the include order, comment texts, blank lines, `POLPULSE_SIZE_WORDS` (not
   used by `polpulse.c`, placed at line 86), the `extern` declarations of the inline helpers
   and of `POLPULSE_precalc`, and the prototypes (lines 100-135) are reconstructions.  The
   public `polpulse.h` of the SDK differs (opaque `POLPULSE_Obj`).

Macro names:

5. `CCMRAM` for the `.ccmram` section attribute (the original macro name is unknown).
6. `POLPULSE_NUMSAMPLES` for the array bound (name taken from the public header).
7. `FIXP30()`, `FIXP_toF()`, `FIXP30_mpy()`, `FIXP30_CosSinPU()`, `FIXP30_polar()` as in the
   SDK `fixpmath.h`.

Spelling of expressions that give the same code and the same columns:

8. Lines 250/251: `obj->SumCurrent.A +=(*pData).IabSample.A;` -- the original has `+=` at
   column 24 and the member at column 45; `+= pData->IabSample.A` (44) and
   `+= (*pData).IabSample.A` (46) do not fit.  Any spelling with one more character between
   `+=` and `A` than ` pData->IabSample.A` gives the same object.
9. Line 200: `FIXP_toF((obj->oneoverUdc_in_pu)) * PulseDuty_flt` (double parentheses give
   the recorded column).
10. Line 220: `for(k = 0; k < (obj->N_Angles / 2); k++)`; line 58: `switch(obj->state)`;
    line 397: `a &= ~1;`; line 202: `if (duty > limit) duty = limit;` on one line.
11. Line 231: `k * angle_step_pu + FIXP30(0.5f) + obj->AnglePulse_offset`.
12. Lines 147, 158, 170: the three `obj->state = ...` stores of `POLPULSE_runBackground`.
    Their position as the last statement of each case is certain (it is what produces the
    merged store); their line numbers are not observable, 147/158/170 was chosen as the line
    following the last located statement of each case.
13. Indentation is fitted by `fit.py`; alignment spaces inside a line (e.g. the aligned `=`
    signs of `POLPULSE_setParams`) and the use of tabs versus spaces in the original are
    unknown.
14. Comment lines, blank lines and braces that enclose no declared variable leave no trace in
    the object; the text of such lines (e.g. the braces around the `switch` cases, the
    comment on line 1) is free.

## Experiments kept for reference

`scratch/t/*.c` (small test programs compiled with the `ac6.sh` options) and
`scratch/exp*.txt` cover: the `memset` variants (`__aeabi_memclr` versus `__aeabi_memclr4`),
the zero-fill loop variants, the loop/idiom and merged-store locations, and the column
experiments for lines 200, 220, 225, 231.  `../polpulse_dies.py` prints the DIE sequences of
two objects side by side.
