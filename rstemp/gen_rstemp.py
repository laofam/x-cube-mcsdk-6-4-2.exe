#!/usr/bin/env python3
"""gen_rstemp.py <output root>

Writes the private header <root>/source/rstemp/include/rstemp.h (struct members and
enums on the lines recorded in the DWARF of the original rstemp.o), the reconstructed
source <root>/source/rstemp/source/rstemp.c (every statement sits on the line the
original DWARF records for it; leading whitespace is fitted by fit.py through
indent.json) and adjusts the three shared headers of the root (inc/stdint.h,
source/fixpmath/fixpmath.h, source/fixpmath/fixpmath_types.h) to the line numbers
of the typedefs that the DWARF of the original object records (this library was
built with a fixpmath.h that still contains the division macros).
"""
import os
import sys

H = {}
C = {}


def put(table, line, text):
    assert line not in table, (line, text)
    table[line] = text


def render(table, n):
    return '\n'.join(table.get(i, '') for i in range(1, n + 1)) + '\n'


# ---------------------------------------------------------------- shared headers
def fix_shared_headers(root):
    # stdint.h: uint32_t is declared on line 64 of the Keil header
    p = os.path.join(root, 'inc', 'stdint.h')
    L = open(p).read().split('\n')
    if L[63].strip() == '':
        L[63] = 'typedef unsigned int uint32_t;'
        open(p, 'w').write('\n'.join(L))
    # math.h: the original declares fabsf (Keil math.h); the stub needs the prototype
    p = os.path.join(root, 'inc', 'math.h')
    m = open(p).read()
    if 'fabsf' not in m:
        m = m.rstrip('\n') + '\n\nfloat fabsf(float x);\n'
        open(p, 'w').write(m)
    # fixpmath.h: the version used for libRsTemp has the 51 line "Division" block
    p = os.path.join(root, 'source', 'fixpmath', 'fixpmath.h')
    s = open(p).read()
    if 'FIXP_DIV' not in s:
        block = '''#define FIXP_DIV(a, b, n)\t((fixp_t)((((int64_t) (a)) << (n)) / (b)))
#define FIXP_div(a, b)\t\tFIXP_DIV((a), (b), FIXP_FMT)
#define FIXP20_div(a, b)\tFIXP_DIV((a), (b), 20)
#define FIXP24_div(a, b)\tFIXP_DIV((a), (b), 24)
#define FIXP30_div(a, b)\tFIXP_DIV((a), (b), 30)

/* ToDo Saturating mpy not implemented, using standard mpy instead */
#define FIXP_rsmpy(a, b)\tFIXP_MPY((a), (b), FIXP_FMT)
'''
        block += ''.join('#define FIXP%d_rsmpy(a, b)\tFIXP_MPY((a), (b), %d)\n' % (i, i) for i in range(0, 31))
        block += '''
/* Division by bitshift */
#define _FIXPdiv2(a)\t\t((a) >> 1)
#define _FIXPdiv4(a)\t\t((a) >> 2)
#define _FIXPdiv8(a)\t\t((a) >> 3)

/* Included after all the _FIXPNrsmpy() macros; #include "fixpmpyxufloat.h" (not needed by rstemp.c, not
   available in this rebuild) and the blank lines are left out so that fixp15_t/fixp20_t/fixp30_t fall on 309/314/324. */
/* Trigonometric
 * (All implemented as functions, below) */

'''
        s = s.replace('/* Division */\n', '/* Division */\n' + block)
        open(p, 'w').write(s)
    # Same file, older layout of this package: two blank lines more before the typedef block (typedefs on
    # 311/316/326); the DWARF of the original object has them on 309/314/324, so drop them.
    s = open(p).read()
    old = ('/* Included after all the _FIXPNrsmpy() macros */\n'
           '/* #include "fixpmpyxufloat.h" -- not needed by rstemp.c, not available in this rebuild */\n'
           '\n/* Trigonometric\n * (All implemented as functions, below) */\n\n')
    new = ('/* Included after all the _FIXPNrsmpy() macros; #include "fixpmpyxufloat.h" (not needed by rstemp.c, not\n'
           '   available in this rebuild) and the blank lines are left out so that fixp15_t/fixp20_t/fixp30_t fall on 309/314/324. */\n'
           '/* Trigonometric\n * (All implemented as functions, below) */\n')
    if old in s:
        open(p, 'w').write(s.replace(old, new))
    # fixpmath_types.h: _Vector_xy_s_ on line 45 (typedef Vector_xy 49), Currents_Iab_t on line 69
    p = os.path.join(root, 'source', 'fixpmath', 'fixpmath_types.h')
    s = open(p).read()
    if 'typedef Vector_ab_t Currents_Iab_t;' not in s.split('\n')[68]:
        s = s.replace('} Vector_dq_t;\ntypedef struct _Vector_xy_s_', '} Vector_dq_t;\n\ntypedef struct _Vector_xy_s_')
        s = s.replace('} Vector_ab_t;\ntypedef struct \n{\n    fixp30_t D;', '} Vector_ab_t;\n\ntypedef struct \n{\n    fixp30_t D;')
        s = s.replace('} Vector_xy;\ntypedef struct \n{\n    fixp30_t R;',
                      '} Vector_xy;\n\ntypedef struct \n{\n    fixp30_t R;')
        s = s.replace('typedef Vector_rst Currents_Irst_t;\ntypedef struct \n{\n    uint_least8_t',
                      'typedef Vector_rst Currents_Irst_t;\n\ntypedef struct \n{\n    uint_least8_t')
        s = s.replace('} CurrentReconstruction_t;\ntypedef Vector_rst Voltages_Urst_t;',
                      '} CurrentReconstruction_t;\n\ntypedef Vector_rst Voltages_Urst_t;')
        open(p, 'w').write(s)


# ====================================================================== rstemp.h (private)
put(H, 1, '/* rstemp.h */')
put(H, 3, '#ifndef _RSTEMP_H_')
put(H, 4, '#define _RSTEMP_H_')
put(H, 6, '#include "fixpmath.h"')
put(H, 8, '#include <stddef.h>')
put(H, 9, '#include <stdbool.h>')
put(H, 11, 'typedef struct _RSTEMP_Params_')
put(H, 12, '{')
for n, t in [(13, 'float_t FullScaleCurrent_A'), (14, 'float_t FullScaleVoltage_V'), (15, 'float_t FullScaleFreq_Hz'),
             (16, 'float_t RatedCelcius'), (17, 'float_t RsRatedOhm'), (18, 'float_t LsHenry'),
             (19, 'float_t MotorMaxCurrent_A'), (20, 'float_t F_background_Hz'), (21, 'float_t F_interrupt_Hz')]:
    put(H, n, '    %s;' % t)
put(H, 22, '} RSTEMP_Params;')
put(H, 24, 'typedef enum _RSTEMP_State_e_')
put(H, 25, '{')
put(H, 26, '    RSTEMP_STATE_Idle,')
put(H, 27, '    RSTEMP_STATE_Starting,')
put(H, 28, '    RSTEMP_STATE_PreActive,')
put(H, 29, '    RSTEMP_STATE_Active,')
put(H, 30, '} RSTEMP_State_e;')
put(H, 32, 'typedef enum _RSTEMP_Direction_e_')
put(H, 33, '{')
put(H, 34, '    RSTEMP_DIRECTION_Forwards,')
put(H, 35, '    RSTEMP_DIRECTION_Reverse,')
put(H, 36, '} RSTEMP_Direction_e;')
put(H, 39, '#define RSTEMP_SIZE_WORDS\t\t(200)\t/* Size in words, plus a margin */')
put(H, 40, 'typedef struct _RSTEMP_Obj_')
put(H, 41, '{')
OBJ = [
    (42, 'uint32_t', 'preactive_countdown'), (43, 'uint32_t', 'preactive_delay'),
    (49, 'float_t', 'Tbackground'), (50, 'float_t', 'Ts'), (51, 'float_t', 'FullScaleCurrent_A'),
    (52, 'float_t', 'FullScaleVoltage_V'), (53, 'float_t', 'FullScaleFreq_Hz'), (54, 'float_t', 'MotorMaxCurrent_A'),
    (55, 'float_t', 'FullScaleImpedance_OHM'), (56, 'float_t', 'FullScaleAdmittance_MHO'),
    (57, 'float_t', 'oneoverRs_rated_Mho'), (60, 'float_t', 'TempCelcius'), (61, 'float_t', 'TempRated_C'),
    (62, 'float_t', 'Rs_rated_ohm'), (63, 'float_t', 'Rs_ohm'), (64, 'float_t', 'Rs_now_ohm'),
    (67, 'fixp30_t', 'dither'), (68, 'fixp30_t', 'ditherBG'), (69, 'fixp30_t', 'Freq_pu'),
    (70, 'fixp15_t', 'ErrRelmag_pu'), (71, 'fixp30_t', 'ErrMag_pu'), (72, 'fixp15_t', 'PIRelmag_pu'),
    (73, 'fixp15_t', 'IntRelMag_pu'), (74, 'fixp_t', 'GainMag'), (75, 'Vector_xy', 'IxyLP_pu'),
    (76, 'Vector_xy', 'UxyLP_pu'), (77, 'Vector_xy', 'IxyLP2_pu'), (78, 'Vector_xy', 'UxyLP2_pu'),
    (79, 'FIXP_CosSin_t', 'cossinLF'), (80, 'Vector_dq_t', 'IdqTotRef'), (81, 'Vector_xy', 'LFxyDuty'),
    (82, 'Vector_ab_t', 'LFabDuty'), (83, 'float_t', 'iLFref_A'), (84, 'fixp30_t', 'iLFref_pu'),
    (85, 'fixp15_t', 'oneoverIref'), (86, 'fixp30_t', 'iLFrefD_pu'), (87, 'fixp30_t', 'iLFrefQ_pu'),
    (88, 'fixp30_t', 'G'), (89, 'fixp30_t', 'OneMinusG'), (91, 'fixp30_t', 'Wi'), (92, 'fixp_t', 'Kp_duty'),
    (93, 'fixp_t', 'Kp_mag'), (94, 'fixp20_t', 'TempCelcius_pu'), (95, 'uint32_t', 'LPshift'),
    (96, 'float_t', 'Bandwidth'), (97, 'fixp30_t', 'WpostTbg'), (98, 'fixp30_t', 'WTs'),
    (99, 'fixp30_t', 'WpostTbg0'), (100, 'fixp30_t', 'WTs0'), (101, 'fixp_t', 'Wi_magts'),
    (102, 'fixp30_t', 'LowFreqLim'), (103, 'fixp30_t', 'HiFreqLim'), (104, 'fixp30_t', 'LimRamp'),
    (105, 'fixp30_t', 'DutyMax'), (107, 'float_t', 'iLFmag_A'), (108, 'float_t', 'Rs_estim_Ohm'),
    (109, 'fixp_t', 'Rs_estim_pu'), (110, 'fixp_t', 'Rs_estimLP_pu'), (111, 'float_t', 'Ls_estim_H'),
    (112, 'fixp30_t', 'Ls_estim_fixp_H'), (114, 'fixp30_t', 'iLFmag_pu'), (115, 'fixp30_t', 'angleXY'),
    (116, 'float_t', 'freqXY_Hz'), (117, 'fixp30_t', 'angle_delta_abs_pu'), (118, 'fixp30_t', 'FeLP_pu'),
    (119, 'fixp30_t', 'Fe_direction_threshold_pu'), (120, 'fixp30_t', 'FeWLPTbg'), (121, 'fixp_t', 'SettleFactor'),
    (122, 'fixp30_t', 'WsettleTbg'), (123, 'fixp_t', 'GainLimHi'), (124, 'fixp_t', 'GainLimLow'),
    (125, 'fixp30_t', 'DutyLimHi'), (126, 'fixp30_t', 'DutyLimLow'), (128, 'float_t', 'uLFpu_X'),
    (129, 'float_t', 'uLFpu_Y'), (130, 'float_t', 'iLFpu_X'), (131, 'float_t', 'iLFpu_Y'),
    (132, '_Bool', 'flag_enable'), (133, '_Bool', 'flag_OKtoGo'), (134, '_Bool', 'flag_updateEnable'),
    (135, '_Bool', 'flag_CalcFilters'), (136, '_Bool', 'flag_AutoTrqRipple'),
    (137, '_Bool', 'flag_AmplitudeControl_ON'), (138, 'RSTEMP_State_e', 'state'),
    (139, 'RSTEMP_Direction_e', 'inject_direction'),
]
for n, t, m in OBJ:
    put(H, n, '    %s %s;' % (t, m))
put(H, 146, '} RSTEMP_Obj;')
put(H, 160, 'typedef RSTEMP_Obj* RSTEMP_Handle;')
put(H, 162, 'RSTEMP_Handle RSTEMP_init(void *pMemory, const size_t size);')
put(H, 164, 'void RSTEMP_setParams(RSTEMP_Handle handle, const RSTEMP_Params *pParams);')
put(H, 166, 'void RSTEMP_run(RSTEMP_Handle handle, const Vector_ab_t *pUab, const Currents_Iab_t *pIab, const FIXP_CosSin_t *pCossinPark, const fixp30_t freq_pu);')
put(H, 168, 'void RSTEMP_runBackground(RSTEMP_Handle handle, const float_t active_Rs_ohm, const bool flag_OKtoGo);')
put(H, 170, 'void RSTEMP_setFilterStates(const RSTEMP_Handle handle, bool running);')
put(H, 172, 'void RSTEMP_updateState(RSTEMP_Handle handle);')
put(H, 174, 'void RSTEMP_updateInjectionDirection(RSTEMP_Handle handle);')
put(H, 176, 'void RSTEMP_setBandwidth(RSTEMP_Handle handle, const float_t value);')
put(H, 178, 'void RSTEMP_setIref_A(RSTEMP_Handle handle, const float_t value);')
put(H, 180, 'void RSTEMP_setRsRatedOhm(RSTEMP_Handle handle, const float_t value);')
put(H, 182, '#endif /* _RSTEMP_H_ */')

# ====================================================================== rstemp.c
T = '\t'
put(C, 1, '#define FIXP_PRECISION_FLOAT /* the original uses float (not long double) constants in the FIXP macros */')
put(C, 3, '#include "rstemp.h"')
put(C, 4, '#include <string.h> /* memset */')


def stmts(pairs, indent=T):
    for n, s in pairs:
        put(C, n, indent + s)


# ---- init
put(C, 23, 'RSTEMP_Handle RSTEMP_init(void *pMemory, const size_t size)')
put(C, 24, '{')
put(C, 25, T + 'RSTEMP_Handle handle = NULL;')
put(C, 27, T + T + 'if (size >= sizeof(RSTEMP_Obj))')
put(C, 28, T + T + '{')
put(C, 29, T + T + T + 'handle = (RSTEMP_Handle)pMemory;')
put(C, 31, T + T + T + 'memset(pMemory, 0, size);')
put(C, 32, T + T + '}')
put(C, 33, T + 'return handle;')
put(C, 34, '}')

# ---- setParams
put(C, 36, 'void RSTEMP_setParams(RSTEMP_Handle handle, const RSTEMP_Params *pParams)')
put(C, 37, '{')
put(C, 38, T + 'RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;')
stmts([
    (40, 'obj->Ts = 1.0f / pParams->F_interrupt_Hz;'),
    (41, 'obj->Tbackground = 1.0f / pParams->F_background_Hz;'),
    (42, 'obj->FullScaleVoltage_V = pParams->FullScaleVoltage_V;'),
    (43, 'obj->FullScaleCurrent_A = pParams->FullScaleCurrent_A;'),
    (44, 'obj->FullScaleFreq_Hz = pParams->FullScaleFreq_Hz;'),
    (45, 'obj->MotorMaxCurrent_A = pParams->MotorMaxCurrent_A;'),
    (46, 'obj->FullScaleImpedance_OHM = pParams->FullScaleVoltage_V / pParams->FullScaleCurrent_A;'),
    (47, 'obj->FullScaleAdmittance_MHO = pParams->FullScaleCurrent_A / pParams->FullScaleVoltage_V;'),
    (49, 'obj->preactive_delay = (uint32_t) (0.8f * pParams->F_background_Hz);'),
    (51, 'obj->LPshift = 5;'),
    (53, 'obj->TempRated_C = pParams->RatedCelcius;'),
    (54, 'RSTEMP_setRsRatedOhm(handle, pParams->RsRatedOhm);'),
    (55, 'obj->Rs_ohm = pParams->RsRatedOhm;'),
    (56, 'RSTEMP_setBandwidth(handle, 4.0f);'),
    (57, 'obj->DutyMax = FIXP30(pParams->MotorMaxCurrent_A * pParams->RsRatedOhm / pParams->FullScaleVoltage_V / 2.0f + 0.01f);'),
    (59, 'obj->LowFreqLim = FIXP30(100.0f / pParams->FullScaleFreq_Hz);'),
    (60, 'obj->HiFreqLim = FIXP30(200.0f / pParams->FullScaleFreq_Hz);'),
    (61, 'handle->LimRamp = FIXP20_div(FIXP30(1.0f), handle->HiFreqLim - handle->LowFreqLim);'),
    (63, 'obj->Kp_mag = FIXP(0.02f);'),
    (64, 'obj->Kp_duty = FIXP(5.0f);'),
    (65, 'obj->Wi_magts = obj->WsettleTbg;'),
    (66, 'obj->Fe_direction_threshold_pu = FIXP30(0.25f / pParams->FullScaleFreq_Hz);'),
    (67, 'obj->FeWLPTbg = FIXP30(obj->Tbackground * (2.0f * 3.1415927f * 5.0f));'),
    (69, 'obj->GainLimHi = FIXP(3.0f);'),
    (70, 'obj->GainLimLow = FIXP(0.5f);'),
    (71, 'obj->DutyLimHi = obj->DutyMax;'),
    (72, 'obj->DutyLimLow = FIXP(0.0f);'),
    (74, 'obj->flag_AutoTrqRipple = true; obj->flag_AmplitudeControl_ON = true;'),
])
put(C, 76, '}')

# ---- run
put(C, 78, 'void RSTEMP_run(RSTEMP_Handle handle, const Vector_ab_t *pUab, const Currents_Iab_t *pIab, const FIXP_CosSin_t *pCossinPark, const fixp30_t freq_pu)')
put(C, 79, '{')
put(C, 80, T + 'RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;')
put(C, 82, T + 'obj->dither = (obj->dither + 1) & 1;')
put(C, 85, T + 'switch (obj->inject_direction)')
put(C, 86, T + '{')
put(C, 87, T + T + 'case RSTEMP_DIRECTION_Forwards:')
put(C, 88, T + T + T + 'obj->angleXY += obj->angle_delta_abs_pu;')
put(C, 89, T + T + T + 'break;')
put(C, 91, T + T + 'case RSTEMP_DIRECTION_Reverse:')
put(C, 92, T + T + T + 'obj->angleXY -= obj->angle_delta_abs_pu;')
put(C, 93, T + T + T + 'break;')
put(C, 94, T + '}')
put(C, 95, '  FIXP30_CosSinPU(obj->angleXY, &obj->cossinLF);')
put(C, 98, '    fixp30_t cosLF = obj->cossinLF.cos;')
put(C, 99, '    fixp30_t sinLF = obj->cossinLF.sin;')
put(C, 102, '    obj->Freq_pu += (freq_pu - obj->Freq_pu) >> obj->LPshift;')
put(C, 104, '    if (obj->flag_CalcFilters)')
put(C, 105, '    {')
stmts([
    # 107/109/110: 'mpy(a) + mpy(b) - old' (not 'a - old + b'): inside the outer macro every token is
    # reported at the macro column, but this order decides the IR order and hence schedule / registers
    (107, 'obj->IxyLP_pu.X += FIXP30_mpy (FIXP30_mpy (cosLF, pIab->A) + FIXP30_mpy (pIab->B, sinLF) - obj->IxyLP_pu.X, obj->WTs) + obj->dither;'),
    (108, 'obj->IxyLP_pu.Y += FIXP30_mpy (FIXP30_mpy (pIab->A,-sinLF) + FIXP30_mpy (pIab->B, cosLF) - obj->IxyLP_pu.Y, obj->WTs) + obj->dither;'),
    (109, 'obj->UxyLP_pu.X += FIXP30_mpy (FIXP30_mpy (pUab->A, cosLF) + FIXP30_mpy (pUab->B, sinLF) - obj->UxyLP_pu.X, obj->WTs) + obj->dither;'),
    (110, 'obj->UxyLP_pu.Y += FIXP30_mpy (FIXP30_mpy (pUab->A,-sinLF) + FIXP30_mpy (pUab->B, cosLF) - obj->UxyLP_pu.Y, obj->WTs) + obj->dither;'),
    (113, 'obj->IxyLP2_pu.X += FIXP30_mpy(obj->IxyLP_pu.X - obj->IxyLP2_pu.X, obj->WTs) + obj->dither;'),
    (114, 'obj->IxyLP2_pu.Y += FIXP30_mpy(obj->IxyLP_pu.Y - obj->IxyLP2_pu.Y, obj->WTs) + obj->dither;'),
    (115, 'obj->UxyLP2_pu.X += FIXP30_mpy(obj->UxyLP_pu.X - obj->UxyLP2_pu.X, obj->WTs) + obj->dither;'),
    (116, 'obj->UxyLP2_pu.Y += FIXP30_mpy(obj->UxyLP_pu.Y - obj->UxyLP2_pu.Y, obj->WTs) + obj->dither;'),
    (118, '}'),
    (119, 'fixp30_t cosP = pCossinPark->cos;'),
    (120, 'fixp30_t sinP = pCossinPark->sin;'),
    (123, 'fixp30_t cosD = FIXP30_mpy (cosLF, cosP) - FIXP30_mpy (sinLF, -sinP);'),
    (124, 'fixp30_t sinD = FIXP30_mpy (cosLF,-sinP) + FIXP30_mpy (sinLF, cosP);'),
    (127, 'obj->IdqTotRef.D = FIXP30_mpy(cosD, obj->iLFrefD_pu);'),
    (128, 'obj->IdqTotRef.Q = FIXP30_mpy(sinD, obj->iLFrefQ_pu);'),
])
put(C, 129, '}')

# ---- updateInjectionDirection (inline)
put(C, 355, 'inline void RSTEMP_updateInjectionDirection(RSTEMP_Handle handle)')
put(C, 356, '{')
put(C, 357, '    RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;')
put(C, 359, '    fixp30_t Fe_threshold_pu = obj->Fe_direction_threshold_pu;')
put(C, 364, '    switch (obj->inject_direction)')
put(C, 365, '    {')
put(C, 366, '        case RSTEMP_DIRECTION_Forwards:')
put(C, 367, '        {')
put(C, 368, '        bool motor_rotating_positive_with_hysteresis = (obj->FeLP_pu > Fe_threshold_pu);')
put(C, 369, '    if (motor_rotating_positive_with_hysteresis)')
put(C, 370, '            obj->inject_direction = RSTEMP_DIRECTION_Reverse;')
put(C, 371, '        }')
put(C, 372, '        break;')
put(C, 374, '        case RSTEMP_DIRECTION_Reverse: {')
put(C, 375, '        bool motor_rotating_negative_with_hysteresis = (obj->FeLP_pu < -Fe_threshold_pu);')
put(C, 376, '    if (motor_rotating_negative_with_hysteresis)')
put(C, 377, '            obj->inject_direction = RSTEMP_DIRECTION_Forwards;')
put(C, 378, '        }')
put(C, 379, '    }')
put(C, 380, '}')

# ---- setFilterStates (inline)
put(C, 382, 'inline void RSTEMP_setFilterStates(const RSTEMP_Handle handle, bool running)')
put(C, 383, '{')
put(C, 384, '    RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;')
put(C, 386, '    if (running)')
put(C, 387, '    {')
put(C, 388, '        obj->IxyLP_pu.X = obj->iLFref_pu;')
put(C, 389, '        obj->UxyLP_pu.X = FIXP30(obj->Rs_ohm * obj->iLFref_A / obj->FullScaleVoltage_V);')
put(C, 390, '    }')
put(C, 391, '    else')
put(C, 392, '    {')
put(C, 393, '        obj->IxyLP_pu.X = 0;')
put(C, 394, '        obj->UxyLP_pu.X = 0;')
put(C, 395, '    }')
stmts([
    (396, 'obj->IxyLP_pu.Y = 0;'),
    (397, 'obj->UxyLP_pu.Y = 0;'),
    (398, 'obj->IxyLP2_pu.X = obj->IxyLP_pu.X;'),
    (399, 'obj->IxyLP2_pu.Y = 0;'),
    (400, 'obj->UxyLP2_pu.X = obj->UxyLP_pu.X;'),
    (401, 'obj->UxyLP2_pu.Y = 0;'),
])
put(C, 402, '}')

# ---- getters
GET = [
    (406, 'float_t', 'RSTEMP_getBandwidth', 'Bandwidth'),
    (411, 'bool', 'RSTEMP_getFlagEnable', 'flag_enable'),
    (416, 'bool', 'RSTEMP_getFlagUpdateEnable', 'flag_updateEnable'),
    (421, 'float_t', 'RSTEMP_getFreqXY_Hz', 'freqXY_Hz'),
    (426, 'float_t', 'RSTEMP_getIref_A', 'iLFref_A'),
    (431, 'float', 'RSTEMP_getRsOhm', 'Rs_ohm'),
    (436, 'RSTEMP_State_e', 'RSTEMP_getState', 'state'),
    (441, 'float_t', 'RSTEMP_getTempCelcius', 'TempCelcius'),
    (446, 'fixp20_t', 'RSTEMP_getTempCelcius_pu', 'TempCelcius_pu'),
    (451, 'Vector_ab_t', 'RSTEMP_getLFabDuty', 'LFabDuty'),
    (456, 'Vector_dq_t', 'RSTEMP_getIdqLFref', 'IdqTotRef'),
]
for n, ty, fn, mem in GET:
    put(C, n, '%s %s(const RSTEMP_Handle handle)' % (ty, fn))
    put(C, n + 1, '{')
    put(C, n + 2, ('    return handle->%s;' if ty.startswith('Vector') else ' return handle->%s;') % mem)
    put(C, n + 3, '}')

# ---- setFlagEnable
put(C, 475, 'void RSTEMP_setFlagEnable(RSTEMP_Handle handle, const bool value)')
put(C, 476, '{')
put(C, 477, '  handle->flag_enable = value;')
put(C, 478, '}')

# ---- setFreqXY_Hz
put(C, 480, 'void RSTEMP_setFreqXY_Hz(RSTEMP_Handle handle, const float_t value)')
put(C, 481, '{')
put(C, 482, '    float_t freq_Hz = fabsf(value);')
put(C, 483, '    handle->freqXY_Hz = freq_Hz;')
put(C, 484, '   handle->angle_delta_abs_pu = FIXP30(freq_Hz * handle->Ts);')
put(C, 488, '}')

# ---- setIref_A (inline)
put(C, 490, 'inline void RSTEMP_setIref_A(RSTEMP_Handle handle, const float_t value)')
put(C, 491, '{')
put(C, 492, '    float_t I_ref_A = fabsf(value);')
put(C, 493, '    handle->iLFref_A = I_ref_A;')
put(C, 494, '    handle->iLFref_pu = FIXP30(I_ref_A / handle->FullScaleCurrent_A);')
put(C, 495, '    handle->oneoverIref = FIXP15(handle->FullScaleCurrent_A / I_ref_A);')
put(C, 496, '    RSTEMP_setFilterStates(handle, true);')
put(C, 500, '}')

# ---- setRsRatedOhm (inline)
put(C, 502, 'inline void RSTEMP_setRsRatedOhm(RSTEMP_Handle handle, const float_t value)')
put(C, 503, '{')
put(C, 504, ' handle->Rs_rated_ohm = value;')
put(C, 505, ' handle->oneoverRs_rated_Mho = 1.0f / value;')
put(C, 506, '}')

# ---- setBandwidth (inline)
put(C, 463, 'inline void RSTEMP_setBandwidth(RSTEMP_Handle handle, const float_t value)')
put(C, 464, '{')
stmts([
    (465, 'handle->Bandwidth = value;'),
    (466, 'handle->WTs0 = FIXP30(handle->Ts * value);'),
    (467, 'handle->WTs = handle->WTs0;'),
    (468, 'handle->WpostTbg0 = FIXP30(2.0f * value * handle->Tbackground);'),
    (469, 'handle->WsettleTbg = FIXP30(0.5f * value * handle->Tbackground);'),
])
put(C, 473, '}')

# ---- runBackground
put(C, 131, 'void RSTEMP_runBackground(RSTEMP_Handle handle, const float_t active_Rs_ohm, const bool flag_OKtoGo)')
put(C, 132, '{')
put(C, 133, T + 'RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;')
stmts([
    (135, 'obj->flag_OKtoGo = flag_OKtoGo;'),
    (136, 'obj->Rs_now_ohm = active_Rs_ohm;'),
    (138, 'if (!flag_OKtoGo)'),
    (139, '{'),
    (142, 'obj->iLFref_pu = 0;'),
    (145, 'obj->flag_updateEnable = false;'),
    (146, 'obj->flag_CalcFilters = false;'),
    (149, 'obj->state = RSTEMP_STATE_Idle;'),
    (150, '}'),
    (152, 'RSTEMP_updateState(handle);'),
    (154, 'obj->ditherBG = (obj->ditherBG + 1) & 1;'),
    (155, 'obj->FeLP_pu += FIXP30_mpy(obj->Freq_pu - obj->FeLP_pu, obj->FeWLPTbg);'),
    (163, 'RSTEMP_updateInjectionDirection(handle);'),
    (174, 'if (obj->flag_AutoTrqRipple)'),
    (175, '{'),
    (177, 'fixp_t FreqAbs = FIXP_abs(obj->Freq_pu);'),
    (178, 'if (FreqAbs > obj->HiFreqLim)'),
    (179, '{'),
    (180, 'obj->G = 0;'),
    (181, '}'),
    (182, 'else'),
    (183, '{'),
    (184, 'if (FreqAbs > obj->LowFreqLim)'),
    (185, '{'),
    (186, 'obj->G = FIXP30(1.0f) - FIXP20_mpy(FreqAbs - obj->LowFreqLim, obj->LimRamp);'),
    (187, '}'),
    (188, 'else'),
    (189, '{'),
    (190, 'obj->G = FIXP30(1.0f);'),
    (191, '}'),
    (192, '}'),
    (193, '}'),
    (194, 'obj->OneMinusG = FIXP30(1.0f) - (obj->G);'),
    (196, 'float_t Rs_ohm;'),
    (198, 'if (obj->flag_updateEnable)'),
    (199, '{'),
    (201, 'Rs_ohm = FIXP_toF((obj->Rs_estimLP_pu)) * obj->FullScaleImpedance_OHM;'),
    (209, '} else Rs_ohm = active_Rs_ohm;'),
    (210, 'if (Rs_ohm < 0.5f * obj->Rs_rated_ohm)'),
    (211, 'Rs_ohm = 0.5f * obj->Rs_rated_ohm;'),
    (214, 'if (Rs_ohm > 2.0f * obj->Rs_rated_ohm)'),
    (215, 'Rs_ohm = 2.0f * obj->Rs_rated_ohm;'),
    (219, 'obj->Rs_ohm = Rs_ohm;'),
    (222, 'obj->TempCelcius = (obj->Rs_ohm - obj->Rs_rated_ohm) / (obj->Rs_rated_ohm * 0.0038600000f) + obj->TempRated_C;'),
    (223, 'obj->TempCelcius_pu = FIXP20(obj->TempCelcius);'),
    (226, 'fixp30_t G_iLFref = FIXP30_mpy(obj->G, obj->iLFref_pu);'),
    (227, 'obj->iLFrefD_pu = FIXP_mpy(obj->iLFref_pu + G_iLFref, obj->GainMag);'),
    (228, 'obj->iLFrefQ_pu = FIXP_mpy(obj->iLFref_pu - G_iLFref, obj->GainMag);'),
    (232, 'obj->iLFmag_pu = FIXP30_mag(obj->IxyLP2_pu.X, obj->IxyLP2_pu.Y);'),
    (234, 'obj->uLFpu_X = FIXP30_toF(obj->UxyLP2_pu.X);'),
    (235, 'obj->uLFpu_Y = FIXP30_toF(obj->UxyLP2_pu.Y);'),
    (236, 'obj->iLFpu_X = FIXP30_toF(obj->IxyLP2_pu.X);'),
    (237, 'obj->iLFpu_Y = FIXP30_toF(obj->IxyLP2_pu.Y);'),
    (239, 'if (obj->flag_CalcFilters)'),
    (240, '{'),
    (243, 'fixp30_t errorMag = obj->iLFref_pu;'),
    (246, 'fixp30_t Limit = errorMag;'),
    (247, 'errorMag = FIXP_sat(errorMag - obj->iLFmag_pu, Limit, -Limit);'),
    (251, 'obj->ErrRelmag_pu = FIXP_mpy(errorMag, obj->oneoverIref);'),
    (252, 'obj->ErrMag_pu = errorMag;'),
    (253, 'if (obj->flag_AmplitudeControl_ON)'),
    (254, '{'),
    # '>> 6' written with the header macro: the (long) cast keeps the 'long' base type as an
    # unreferenced retained type in the DWARF, exactly like in the original object
    (256, 'obj->Wi = FIXP30_toFIXP(obj->Wi_magts);'),
    (257, 'if (obj->Wi != 0)'),
    (258, '{'),
    (259, 'obj->IntRelMag_pu += FIXP24_mpy(obj->Wi, obj->ErrRelmag_pu) + obj->ditherBG;'),
    (260, '}'),
    (261, 'else'),
    (262, '{'),
    (263, 'obj->IntRelMag_pu = 0;'),
    (264, '}'),
    (265, 'obj->IntRelMag_pu = FIXP_sat(obj->IntRelMag_pu, FIXP30(0.99f), 0);'),
    (267, 'obj->PIRelmag_pu = obj->ErrRelmag_pu + obj->IntRelMag_pu;'),
    (271, 'fixp_t Kpg = FIXP30_mpy(obj->Kp_mag, obj->G);'),
    (272, 'fixp_t Gain = FIXP(1.0f) + FIXP15_mpy(Kpg, obj->PIRelmag_pu);'),
    (276, 'fixp_t Kpd = FIXP30_mpy(obj->Kp_duty, obj->OneMinusG);'),
    (277, 'fixp30_t PIRabs_pu = FIXP30_mpy(obj->iLFref_pu, obj->PIRelmag_pu);'),
    (278, 'fixp30_t Duty = FIXP15_mpy(Kpd, PIRabs_pu);'),
    (282, 'if ((Gain > obj->GainLimHi) || (Duty > obj->DutyLimHi))'),
    (283, '{'),
    (284, 'obj->IntRelMag_pu -= obj->IntRelMag_pu >> 5;'),
    (285, '}'),
    (286, 'if ((Gain < obj->GainLimLow) || (Duty < obj->DutyLimLow))'),
    (287, '{'),
    (288, 'obj->IntRelMag_pu += obj->IntRelMag_pu >> 5;'),
    (289, '}'),
    (290, 'obj->GainMag = FIXP_sat(Gain, obj->GainLimHi, obj->GainLimLow);'),
    (291, 'obj->LFxyDuty.X = FIXP_sat(Duty, obj->DutyLimHi, obj->DutyLimLow);'),
    (292, 'obj->LFxyDuty.Y = 0;'),
    (293, '}'),
    (294, 'else'),
    (295, '{'),
    (296, 'obj->IntRelMag_pu = 0;'),
    (297, 'obj->GainMag = FIXP(1.0f);'),
    (298, 'obj->LFxyDuty.X = 0;'),
    (299, 'obj->LFxyDuty.Y = 0;'),
    (300, '}'),
    (301, '}'),
    (302, 'else'),
    (303, '{'),
    (304, 'obj->IntRelMag_pu = 0;'),
    (305, 'obj->GainMag = FIXP(1.0f);'),
    (306, 'obj->LFxyDuty.X = 0;'),
    (307, 'obj->LFxyDuty.Y = 0;'),
    (308, '}'),
    (310, 'fixp30_t cosLF = obj->cossinLF.cos;'),
    (311, 'fixp30_t sinLF = obj->cossinLF.sin;'),
    (313, 'fixp30_t dutyA = FIXP30_mpy(obj->LFxyDuty.X, cosLF);'),
    (314, 'fixp30_t dutyB = FIXP30_mpy(obj->LFxyDuty.X, sinLF);'),
    (316, 'obj->LFabDuty.A = FIXP_sat(dutyA, obj->DutyMax, -obj->DutyMax);'),
    (317, 'obj->LFabDuty.B = FIXP_sat(dutyB, obj->DutyMax, -obj->DutyMax);'),
    (320, 'if (obj->flag_CalcFilters)'),
    (321, '{'),
    (323, 'float_t isquared_pu = obj->iLFpu_X * obj->iLFpu_X + obj->iLFpu_Y*obj->iLFpu_Y;'),
    (324, 'float_t RsOhm_estim_pu = (obj->uLFpu_X * obj->iLFpu_X + obj->uLFpu_Y*obj->iLFpu_Y) / isquared_pu;'),
    (325, 'float_t Ls_estim_pu = (obj->uLFpu_Y * obj->iLFpu_X - obj->uLFpu_X * obj->iLFpu_Y) / isquared_pu;'),
    (327, 'obj->Rs_estim_Ohm = obj->FullScaleImpedance_OHM * RsOhm_estim_pu;'),
    (328, 'obj->Rs_estim_pu = FIXP(RsOhm_estim_pu);'),
    (329, 'obj->Rs_estimLP_pu += FIXP30_mpy(obj->Rs_estim_pu - obj->Rs_estimLP_pu, obj->WpostTbg) + obj->ditherBG;'),
    (331, 'switch (obj->inject_direction)'),
    (332, '{'),
    (333, 'case RSTEMP_DIRECTION_Forwards:'),
    (334, 'obj->Ls_estim_H = (Ls_estim_pu * obj->FullScaleImpedance_OHM) / (obj->freqXY_Hz * 6.2831855f);'),
    (335, 'break;'),
    (337, 'case RSTEMP_DIRECTION_Reverse:'),
    (338, 'obj->Ls_estim_H = (Ls_estim_pu * obj->FullScaleImpedance_OHM) / (obj->freqXY_Hz * -6.2831855f);'),
    (339, 'break;'),
    (340, '}'),
    (341, 'obj->Ls_estim_fixp_H = FIXP30(obj->Ls_estim_H);'),
    (342, '}'),
    (343, 'else'),
    (344, '{'),
    (345, 'obj->Rs_estim_Ohm = obj->Rs_rated_ohm;'),
    (346, 'obj->Rs_estim_pu = FIXP(obj->Rs_rated_ohm * obj->FullScaleAdmittance_MHO);'),
    (347, 'obj->Rs_estimLP_pu = obj->Rs_estim_pu;'),

])
put(C, 352, '}')
put(C, 353, '}')

# ---- updateState
put(C, 508, 'void RSTEMP_updateState(RSTEMP_Handle handle)')
put(C, 509, '{')
stmts([
    (510, 'RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;'),
    (511, 'RSTEMP_State_e state = obj->state;'),
    (513, 'bool flag_enable = obj->flag_enable;'),
    (515, 'if (!obj->flag_OKtoGo)'),
    (516, '{'),
    (517, 'flag_enable = false;'),
    (518, '}'),
])
put(C, 521, ' switch (state)')
put(C, 522, ' {')
put(C, 524, '    case RSTEMP_STATE_Idle:')
put(C, 525, '    {')
stmts([
    (526, 'obj->flag_updateEnable = false;'),
    (527, 'obj->flag_CalcFilters = false;'),
])
put(C, 529, '   if (flag_enable)')
put(C, 530, '     {')
stmts([
    (532, 'RSTEMP_updateInjectionDirection(handle);'),
    (535, 'RSTEMP_setIref_A(handle, obj->iLFref_A);'),
    (538, 'RSTEMP_setFilterStates(handle, false);'),
    (539, 'obj->SettleFactor = FIXP(10.0f);'),
    (540, 'obj->flag_CalcFilters = true;'),
    (542, 'obj->state = RSTEMP_STATE_Starting;'),
])
put(C, 543, '     }')
put(C, 544, '     else')
put(C, 545, '     {')
stmts([
    (547, 'obj->Rs_ohm = obj->Rs_now_ohm;'),
    (550, 'obj->iLFref_pu = 0;'),
])
put(C, 551, '     }')
put(C, 553, '       break;')
put(C, 554, '     }')
put(C, 556, '    case RSTEMP_STATE_Starting:')
put(C, 557, '   if (!flag_enable)')
put(C, 558, '     {')
put(C, 559, 'obj->state = RSTEMP_STATE_Idle;')
put(C, 560, '     }')
put(C, 561, '     else')
put(C, 562, '     {')
put(C, 563, '   if (obj->SettleFactor > FIXP(1.1f))')
put(C, 564, '     {')
put(C, 565, '     obj->SettleFactor += FIXP30_mpy(FIXP(1.0f) - obj->SettleFactor, obj->WsettleTbg);')
put(C, 566, '     }')
put(C, 567, '     else')
put(C, 568, '     {')
put(C, 569, '     obj->SettleFactor = FIXP(1.0f);')
put(C, 570, '     if (obj->iLFmag_pu > FIXP30(0.0005f));                    if (obj->iLFmag_pu > FIXP30(0.0005f) & obj->iLFmag_pu > obj->iLFref_pu >> 1)')
put(C, 571, '     {')
put(C, 573, 'obj->Rs_estimLP_pu = obj->Rs_estim_pu;')
put(C, 576, 'obj->state = RSTEMP_STATE_PreActive;')
put(C, 577, 'obj->preactive_countdown = obj->preactive_delay;')
put(C, 578, '     }')
put(C, 579, '     }')
put(C, 580, '   obj->WTs = FIXP_mpy(obj->SettleFactor, obj->WTs0);')
put(C, 581, '   obj->WpostTbg = FIXP_mpy(obj->WpostTbg0, obj->SettleFactor);')
put(C, 582, '   return; }')
put(C, 583, '       break;')
put(C, 584, '    case RSTEMP_STATE_PreActive:')
put(C, 585, '   if (!flag_enable)')
put(C, 586, '     {')
put(C, 587, 'obj->state = RSTEMP_STATE_Idle;')
put(C, 588, '     }')
put(C, 589, '     else {')
put(C, 590, '   if (obj->preactive_countdown == 0)')
put(C, 591, '     {')
put(C, 593, 'obj->flag_updateEnable = true;')
put(C, 595, 'obj->state = RSTEMP_STATE_Active;')
put(C, 596, '     }')
put(C, 597, '     else')
put(C, 598, '     {')
put(C, 599, 'obj->preactive_countdown--;')
put(C, 600, '     }')
put(C, 601, '     }')
put(C, 602, '       break;')
put(C, 603, '    case RSTEMP_STATE_Active:')
put(C, 604, '   if (!flag_enable)')
put(C, 605, '     {')
put(C, 606, 'obj->state = RSTEMP_STATE_Idle;')
put(C, 607, '     }')
put(C, 608, '     else')
put(C, 609, '     {')
put(C, 610, '   RSTEMP_updateInjectionDirection(handle);')
put(C, 611, '     }')
put(C, 612, '       break;')
put(C, 632, ' }')
put(C, 634, '}')

root = sys.argv[1]
fix_shared_headers(root)
import json  # noqa: E402
ov = os.path.join(root, 'indent.json')
if os.path.exists(ov):
    for k, v in json.load(open(ov)).items():
        if int(k) in C:
            C[int(k)] = ' ' * int(v) + C[int(k)].lstrip(' \t')
os.makedirs(os.path.join(root, 'source/rstemp/include'), exist_ok=True)
os.makedirs(os.path.join(root, 'source/rstemp/source'), exist_ok=True)
open(os.path.join(root, 'source/rstemp/include/rstemp.h'), 'w').write(render(H, 182))
open(os.path.join(root, 'source/rstemp/source/rstemp.c'), 'w').write(render(C, 640))
print('written')
