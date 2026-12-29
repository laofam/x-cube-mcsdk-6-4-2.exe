# hso.o rebuild notes

Original: `libHSO.lib` -> `hso.o` (32168 bytes, DWARF present, Arm Compiler for Embedded 6.21 `armclang [5ec1fd00]`).
Rebuilt with the same compiler from `source/hso/source/hso.c` + private `source/hso/include/hso.h`, both
written by `hso/gen_hso.py`; compiled with `tools/ac6.sh`, compared with `tools/cmpobj.py` (see `METHOD.md`,
section 6 for the 3 unavoidable bytes). Paths below are relative to the package root.

## Result (`compare_report.txt`)

| Item | Result |
|---|---|
| Sections | 140 of 142 identical (all code sections, relocations, `.ARM.exidx`, symbol table, `.debug_line`, `.debug_info`, `.debug_loc`, `.debug_frame`, `.debug_ranges`, `.debug_abbrev`, ...) |
| Sections that differ | `.debug_str` (2 bytes), `.comment` (1 byte) |
| Symbols | 148, identical |
| Line table | 0 of 148 (file, line) entries with differing columns |
| DWARF DIEs | 271; the only entry cmpobj reports is the compile unit, because of the path separator in its name |
| Whole file | 32168 / 32168 bytes, 3 differing bytes |

The 3 differing bytes are the unavoidable ones of METHOD.md section 6:

| File offset | Section | Original | Rebuilt | Reason |
|---|---|---|---|---|
| 0x2696 | `.debug_str` | `[5ec1fd00]` | `[5ec1f900]` | compiler build id |
| 0x26af | `.debug_str` | `../source/hso/source\hso.c` | `../source/hso/source/hso.c` | Windows compiler joins directory and file name with a backslash |
| 0x2ed8 | `.comment` | `[5ec1fd00]` | `[5ec1f900]` | compiler build id |

## Rebuild

```
. ./env.sh                                  # AC6_HOME (Arm Compiler 6.21), LLVM_DWARFDUMP
python3 tools/fit.py hso/project hso orig/hso.o hso/gen_hso.py     # writes hso/project/hso_rebuilt.o
python3 tools/cmpobj.py orig/hso.o hso/project/hso_rebuilt.o
```

(or `./verify.sh hso` from the package root, which re-derives the indentation in a temporary copy)

`fit.py` reports "lines differing before fitting: []": the indentation fitted for this generator is built into
`gen_hso.py` (table `INDENT`), so the generator is self-contained and does not need `indent.json`
(an `indent.json` in the project root, if present, still overrides the table).

## Algorithm (from the disassembly and the line table)

```
HSO_setParams(handle, pParams)
    isrTime_s, FullScaleFreq_Hz, FullScaleVoltage_V        = pParams->...
    K_rad_per_isr_to_freq = 1 / (isrTime_s * 2pi);  K_freq_to_rad_per_isr = isrTime_s * 2pi
    FluxRef_Wb = FIXP30(pParams->Flux_Wb);  Koffset = FIXP30(0.05f);  flag_TrackAngle = true
    TsFSV = FIXP30(isrTime_s * FullScaleVoltage_V)
    Flux_ab = FluxRef_ab_Wb = { FluxRef_Wb, 0 }
    SpeedPoleTs = FIXP30(isrTime_s * speedPole_rps);  LPfiltcompPoleTs = SpeedPoleTs
    FsperFSfreq = FIXP24(1 / (isrTime_s * FullScaleFreq_Hz))
    CheckDirFilt_radps = FIXP30(isrTime_s * CheckDirBW_Hz * 2pi);  flag_FilterAdaptive = pParams->flag_FilterAdaptive
    HSO_setCrossOver_Hz(handle, CrossOver_Hz);  HSO_setMaxCrossOver_Hz(obj, Filter_adapt_fmax_Hz)
    HSO_setMinCrossOver_Hz(obj, Filter_adapt_fmin_Hz);  HSO_setObserverRatio(handle, 0.5f)
    HSO_setEoffsetThreshold_Hz(handle, 10.0f);  HSO_resetOffsetLimit(handle);  flag_EnableOffsetUpdate = true
    /* inlined setters: WcrossTs = FIXP30(K_freq_to_rad_per_isr * f);
       Filter_adapt_WmaxTs / WminTs likewise;  speed_pu_to_WTs = FIXP30(isrTime_s * FullScaleFreq_Hz * ratio * 2pi);
       EoffsetThresholdHz_pu = FIXP30(f / FullScaleFreq_Hz);
       E_offset_Limit = FIXP30(FIXP30_toF(FluxRef_Wb) * 0.25 * 2pi * 5 / FullScaleVoltage_V) */

HSO_run(handle, pEmf_ab, Correction)                               /* .ccmram, called every PWM period */
    theta_previous_pu = obj->theta_pu
    eps_corr     = (Correction * 2^24 * 2pi) >> 24                /* rotation correction, angle units */
    speedCorr_pu = (obj->FsperFSfreq * Correction) >> 24          /* the same, speed units */
    Emf_ab       = (pEmf_ab + obj->Emf_ab_prev) >> 1              /* average of two samples */
    obj->dither  = (obj->dither + 1) & 1                          /* 0/1 dithering bit */
    DfluxA = (FluxRef_ab_Wb.A - Flux_ab.A) * WcrossTs             /* flux pulled towards the reference */
    DfluxB = (FluxRef_ab_Wb.B - Flux_ab.B) * WcrossTs
    if (Koffset != 0) {
        if ((|speedLP_pu| > EoffsetThresholdHz_pu) && flag_EnableOffsetUpdate) {
            E_offset_ab.A += DfluxA * Koffset + dither;  E_offset_ab.B += DfluxB * Koffset + dither; } }
    else E_offset_ab = { 0, 0 }
    E_offset_ab = saturate(E_offset_ab, +/-E_offset_Limit)
    fluxIncrA = dither + (E_offset_ab.A + Emf_ab.A) * TsFSV - Flux_ab.B * eps_corr
    fluxIncrB = dither + (E_offset_ab.B + Emf_ab.B) * TsFSV + Flux_ab.A * eps_corr
    Flux_ab += fluxIncr + Dflux
    if (flag_TrackAngle) FIXP30_polar(Flux_ab.A, Flux_ab.B, &theta_pu, &FluxAmpl_Wb)
    FIXP30_CosSinPU(theta_pu, &CosSinTh)
    FluxRef_ab_Wb = { CosSinTh.cos, CosSinTh.sin } * FluxRef_Wb
    Delta_theta_pu = wrap(theta_pu - theta_previous_pu) * FsperFSfreq >> 24
    speedLP_pu     += (Delta_theta_pu - speedLP_pu) * LPfiltcompPoleTs + dither
    speedEq_pu      = Delta_theta_pu - speedCorr_pu
    speedEqLP_pu   += (speedEq_pu - speedEqLP_pu) * SpeedPoleTs + dither
    DiffSpeedLP_pu += (speedCorr_pu - DiffSpeedLP_pu) * CheckDirFilt_radps + dither
    CheckDir = |DiffSpeedLP_pu|
    if (flag_FilterAdaptive) WcrossTs = saturate(|speedLP_pu| * speed_pu_to_WTs, WminTs, WmaxTs)
    Emf_ab_prev = *pEmf_ab

HSO_adjustAngle_pu(handle, rotation_pu)                           /* .ccmram; also inlined into HSO_flip_angle */
    theta_pu = (theta_pu + rotation_pu) & 0x3FFFFFFF;  FIXP30_CosSinPU(theta_pu, &CosSinTh)
    Flux_ab = { CosSinTh.cos, CosSinTh.sin } * FluxRef_Wb;  DiffSpeedLP_pu = 0

HSO_clear(handle)        Flux_ab = { 0, 0 };  if (flag_FilterAdaptive) WcrossTs = Filter_adapt_WmaxTs;
HSO_flip_angle(handle)   HSO_adjustAngle_pu(handle, 0x20000000);      /* half a turn */
HSO_setFluxPolar_pu(handle, angle_pu, magn_pu)
    theta_pu = angle_pu;  FIXP30_CosSinPU(angle_pu, &CosSinTh);  Flux_ab = { cos, sin } * magn_pu;  DiffSpeedLP_pu = 0
```

All other functions are one-line getters and setters.

## Certain facts

Read directly from the DWARF of `hso.o`, from its line table or from its instruction stream; the rebuilt
object reproduces all of them:

* Function names, order, return and parameter types and **parameter names** (`pEmf_ab`, `Correction`,
  `pParams`, `rotation_pu`, `theta`, `CrossOver_Hz`, `CrossOver_pu`, `value`, `Flux_Wb`, `pFluxRef_ab_Wb`,
  `angle_pu`, `magn_pu`, `pCosSinTh`) and declaration lines.
* `_HSO_Params_` (lines 11-23) and `_HSO_Obj_` (lines 27-70): member names, types, offsets and declaration
  lines; `HSO_Handle` at line 86 of the private `hso.h`.
* Every local variable name, type, declaration line and scope (`obj`, `theta_previous_pu`, `eps_corr`,
  `speedCorr_pu`, `speedEq_pu`, `Emf_ab`, `DfluxA`, `DfluxB`, `limit`, `fluxIncrA`, `fluxIncrB`, `speedFrac`,
  and `value` of the static inline `HSO_AngleWrap30NPb`, line 17).  **No local name had to be invented.**
* Which functions are placed in `.ccmram`: `HSO_run`, `HSO_adjustAngle_pu`, `HSO_getAngle_pu`,
  `HSO_getCheckDir`, `HSO_getCosSinTh_ab`, `HSO_getEmfSpeed_pu`, `HSO_getFluxAmpl_Wb`, `HSO_getSpeedLP_pu`,
  `HSO_setAngle_pu`, `HSO_setFlag_TrackAngle`.
* The inlined calls and their call line/column: `HSO_setCrossOver_Hz` (42), `HSO_setMaxCrossOver_Hz` (59),
  `HSO_setMinCrossOver_Hz` (60), `HSO_setObserverRatio` (62), `HSO_setEoffsetThreshold_Hz` (65),
  `HSO_resetOffsetLimit` (66, which inlines `HSO_setOffsetLimit` from line 356), `HSO_adjustAngle_pu` (198)
  and `HSO_AngleWrap30NPb` (139).
* The line of every statement and the column of every expression that produces code, hence the instruction
  stream, the register allocation and the scheduling.
* Values that the debug information states explicitly: `speedEq_pu = Delta_theta_pu - speedCorr_pu`
  (`.debug_loc`), and the constants of the literal pool (`2pi = 6.2831853f`, `0.25`, `5`, `10`, `0.5`,
  `2^24`, `2^30`, the masks `0x3FFFFFFF` / `0x40000000` / `0x20000000`, `Koffset = 0x03333334`).
* Line 43 is a direct store (`obj->Koffset = FIXP30(0.05f)`), not a call of `HSO_setKoffset`.
* Lines 129, 132, 175 and 413 call `FIXP30_polar` / `FIXP30_CosSinPU` through a function-like macro:
  each of these lines records a single column, while a plain call also records the column of every
  `&obj->member` argument (verified with `exp.py`).
* Line 143 produces no code (its subtraction is folded into the expression of line 144), lines 158 and 234
  copy a structure member by member on one line (two columns: the first assignment and the first source
  member).

## Assumptions (none of them changes the object file)

1. **Invented macro names.**  The DWARF carries no macro information.
   `HSO_POLAR_PU` and `HSO_CosSinPU` (wrappers of `FIXP30_polar` / `FIXP30_CosSinPU`, lines 129, 132, 175,
   413), `HSO_TWOPI`, `CCMRAM` (the `__attribute__((section(".ccmram")))` behind it is certain) and the
   macro parameter names are inventions; any other names reproduce the same bytes.
2. **Layout of the source text.**  Leading whitespace is not recoverable, only the relative column
   distances are; the indentation in `hso.c` is whatever reproduces the original columns (table `INDENT`
   of `gen_hso.py`).  Comments, blank lines, the order and the wording of the prototypes in the private
   header and its include lines are free.
3. **Equivalent spellings.**  Where several texts give the same columns and the same instructions, one was
   chosen:
   * line 105: `if (((FIXP30_abs(obj->speedLP_pu)) > obj->EoffsetThresholdHz_pu) && (obj->flag_EnableOffsetUpdate))`.
     The positions are fixed (`FIXP30_abs` two columns after the start of the condition,
     `EoffsetThresholdHz_pu` 36 columns after `FIXP30_abs`, single `&&`); `>=` is excluded by the
     generated `ble`.  The parentheses follow the style of the SDK sources; spellings with extra spaces
     instead of the inner parentheses give the same object.
   * line 144: `obj->speedEqLP_pu += FIXP30_mpy(-obj->speedEqLP_pu + speedEq_pu, obj->SpeedPoleTs) + obj->dither;`
     The compound assignment (column 25), the macro (column 28), the `+` before `obj->dither` (column 90) and
     the operands are fixed; the argument list must be 49 characters wide, hence the leading negated member.
   * line 147: `obj->DiffSpeedLP_pu += FIXP30_mpy(speedCorr_pu -obj->DiffSpeedLP_pu, obj->CheckDirFilt_radps) + obj->dither;`
     The `+` before `obj->dither` is recorded at column 99, one column left of the regular spelling
     `speedCorr_pu - obj->DiffSpeedLP_pu`.  The argument list must be 58 characters wide; the missing
     space after the minus sign is an assumption, `...,obj->CheckDirFilt_radps` and `...) +obj->dither`
     give the same object.
   * line 234: `pCosSinTh->cos = handle->CosSinTh.cos; pCosSinTh->sin = handle->CosSinTh.sin;`
     (`(*pCosSinTh).cos = ...; (*pCosSinTh).sin = ...;` with another indentation gives the same columns).
   * lines 59 and 60 pass `obj` (forced by the call column 5 and the member column 42).
   * Numeric literals: `FIXP30(0.05f)` (the `f` suffix is needed to obtain `0x03333334`), `(fixp30_t)0x20000000`,
     `HSO_TWOPI * 16777216.0f`, `0x20000000` / `0x40000000` / `0x3FFFFFFF` instead of the equivalent
     `FIXP30(...)` forms, `>> 1` instead of `/ 2`.
4. **Rebuild aids.**  `inc/` holds stub headers whose typedefs sit on the lines of the Keil headers, and
   `source/fixpmath/` the SDK `fixpmath.h` / `fixpmath_types.h` with the line numbers of the version the
   library was built with (without `<arm_math.h>`, which `hso.c` does not need).

## Files

| Path | Content |
|---|---|
| `../gen_hso.py` | generator of `source/hso/include/hso.h` and `source/hso/source/hso.c` |
| `hso_rebuilt.o` | rebuilt object (32168 bytes) |
| `compare_report.txt` | output of `cmpobj.py hso.o hso_rebuilt.o` |
| `source/hso/include/hso.h`, `source/hso/source/hso.c` | reconstructed sources |
| `exp1.txt` | example input of the column experiment (`../exp.py`) |
| `../hso_rows.py` | helper added for this rebuild: disassembly of a section with the line/column tags of the original and of the rebuilt object side by side (one line-table sequence per function) |
