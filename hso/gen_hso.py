#!/usr/bin/env python3
"""Generate source/hso/include/hso.h and source/hso/source/hso.c for the byte-identical rebuild.

The original sources are not available.  Statements are placed on the line numbers
recorded in the DWARF of libHSO.lib's hso.o (private hso.h: struct at lines 27-70,
HSO_Handle at line 86; hso.c: functions at their DWARF declaration lines), and their
text is chosen so that the compiler records the original line/column for every
instruction.  The result (hso_rebuilt.o) differs from hso.o in 3 bytes only: the
compiler build id in .comment/.debug_str and the Windows path separator of the CU name
(see METHOD.md section 6).  What is certain and what is assumed is listed in
hso/NOTES.md.

Usage: gen_hso.py <output directory>
"""
import os
import sys

H = {}      # private hso.h
C = {}      # hso.c


def put(table, line, text):
    assert line not in table, (line, text)
    table[line] = text


def render(table):
    out = []
    for n in range(1, max(table) + 1):
        out.append(table.get(n, ''))
    return '\n'.join(out) + '\n'


# ====================================================================== private hso.h
put(H, 1, '/* hso.h -- private header used to build the HSO library (reconstructed) */')
put(H, 2, '')
put(H, 3, '#ifndef _HSO_H_')
put(H, 4, '#define _HSO_H_')
put(H, 5, '')
put(H, 6, '#include "fixpmath.h"')
put(H, 7, '#include <stdbool.h>')
put(H, 8, '#include <stddef.h>')
put(H, 9, '#include <string.h> /* memset */')
put(H, 10, '')
put(H, 11, 'typedef struct _HSO_Params_')
put(H, 12, '{')
put(H, 13, '    float_t Flux_Wb;')
put(H, 14, '    float_t CrossOver_Hz;')
put(H, 15, '    float_t isrTime_s;')
put(H, 16, '    float_t FullScaleVoltage_V;')
put(H, 17, '    float_t FullScaleFreq_Hz;')
put(H, 18, '    float_t speedPole_rps;')
put(H, 19, '    bool flag_FilterAdaptive;')
put(H, 20, '    float_t Filter_adapt_fmin_Hz;')
put(H, 21, '    float_t Filter_adapt_fmax_Hz;')
put(H, 22, '    float_t CheckDirBW_Hz;')
put(H, 23, '} HSO_Params;')
put(H, 24, '')
put(H, 25, '')
put(H, 26, '')
members = [
    (30, '    float_t isrTime_s;'),
    (31, '    float_t FullScaleFreq_Hz;'),
    (32, '    float_t FullScaleVoltage_V;'),
    (33, '    fixp30_t TsFSV;'),
    (34, '    fixp24_t FsperFSfreq;'),
    (35, '    fixp30_t CheckDirFilt_radps;'),
    (38, '    float_t K_rad_per_isr_to_freq;'),
    (39, '    float_t K_freq_to_rad_per_isr;'),
    (42, '    bool flag_TrackAngle;'),
    (43, '    bool flag_FilterAdaptive;'),
    (44, '    bool flag_EnableOffsetUpdate;'),
    (45, '    fixp30_t FluxRef_Wb;'),
    (46, '    fixp30_t SpeedPoleTs;'),
    (47, '    fixp30_t LPfiltcompPoleTs;'),
    (48, '    fixp30_t Filter_adapt_WminTs;'),
    (49, '    fixp30_t Filter_adapt_WmaxTs;'),
    (50, '    fixp30_t speed_pu_to_WTs;'),
    (51, '    fixp30_t WcrossTs;'),
    (52, '    fixp30_t Koffset;'),
    (53, '    fixp30_t EoffsetThresholdHz_pu;'),
    (54, '    fixp30_t E_offset_Limit;'),
    (57, '    Vector_ab_t FluxRef_ab_Wb;'),
    (58, '    Vector_ab_t Emf_ab_prev;'),
    (59, '    Vector_ab_t Flux_ab;'),
    (60, '    fixp30_t FluxAmpl_Wb;'),
    (61, '    FIXP_CosSin_t CosSinTh;'),
    (62, '    fixp30_t theta_pu;'),
    (63, '    fixp30_t speedLP_pu;'),
    (64, '    fixp30_t speedEqLP_pu;'),
    (65, '    fixp30_t DiffSpeedLP_pu;'),
    (66, '    fixp30_t CheckDir;'),
    (67, '    Vector_ab_t E_offset_ab;'),
    (68, '    fixp30_t dither;'),
    (69, '    fixp30_t Delta_theta_pu;'),
]
put(H, 27, 'typedef struct _HSO_Obj_')
put(H, 28, '{')
for n, t in members:
    put(H, n, t)
put(H, 70, '} HSO_Obj;')
for n in range(71, 86):
    put(H, n, '')
put(H, 86, 'typedef HSO_Obj* HSO_Handle;')
protos = [
    'void HSO_setParams(HSO_Handle handle, const HSO_Params *pParams);',
    'void HSO_run(HSO_Handle handle, Voltages_Uab_t *pEmf_ab, const fixp30_t Correction);',
    'void HSO_adjustAngle_pu(HSO_Handle handle, const fixp30_t rotation_pu);',
    'void HSO_clear(HSO_Handle handle);',
    'void HSO_flip_angle(HSO_Handle handle);',
    'fixp30_t HSO_getAngle_pu(const HSO_Handle handle);',
    'fixp30_t HSO_getCheckDir(const HSO_Handle handle);',
    'void HSO_getCosSinTh_ab(const HSO_Handle handle, FIXP_CosSin_t *pCosSinTh);',
    'FIXP_CosSin_t HSO_getCosSin(const HSO_Handle handle);',
    'float_t HSO_getCrossOver_Hz(const HSO_Handle handle);',
    'fixp30_t HSO_getDelta_theta_pu(const HSO_Handle handle);',
    'fixp30_t HSO_getEmfSpeed_pu(const HSO_Handle handle);',
    'float_t HSO_getEoffsetThreshold_Hz(const HSO_Handle handle);',
    'bool HSO_getFlag_EnableOffsetUpdate(const HSO_Handle handle);',
    'bool HSO_getFlag_FilterAdaptive(const HSO_Handle handle);',
    'Vector_ab_t HSO_getFlux_ab_Wb(const HSO_Handle handle);',
    'fixp30_t HSO_getFluxAmpl_Wb(const HSO_Handle handle);',
    'fixp30_t HSO_getFluxRef_Wb(const HSO_Handle handle);',
    'fixp30_t HSO_getKoffset(const HSO_Handle handle);',
    'float_t HSO_getLPfiltcompPole_rps(const HSO_Handle handle);',
    'fixp30_t HSO_getOffsetLimit(const HSO_Handle handle);',
    'Vector_ab_t HSO_getOffset_ab_pu(const HSO_Handle handle);',
    'float_t HSO_getMaxCrossOver_Hz(const HSO_Handle handle);',
    'float_t HSO_getMinCrossOver_Hz(const HSO_Handle handle);',
    'fixp30_t HSO_getMinCrossOver_pu(const HSO_Handle handle);',
    'fixp30_t HSO_getSpeedLP_pu(const HSO_Handle handle);',
    'float_t HSO_getSpeedPole_rps(const HSO_Handle handle);',
    'void HSO_resetOffsetLimit(HSO_Handle handle);',
    'void HSO_setAngle_pu(HSO_Handle handle, const fixp30_t theta);',
    'void HSO_setCrossOver_Hz(HSO_Handle handle, const float_t CrossOver_Hz);',
    'void HSO_setCrossOver_pu(HSO_Handle handle, const fixp30_t CrossOver_pu);',
    'void HSO_setEoffsetThreshold_Hz(HSO_Handle handle, const float_t value);',
    'void HSO_setFlag_EnableOffsetUpdate(HSO_Handle handle, const bool value);',
    'void HSO_setFlag_FilterAdaptive(HSO_Handle handle, const bool value);',
    'void HSO_setFlag_TrackAngle(HSO_Handle handle, const bool value);',
    'void HSO_setFluxPolar_pu(HSO_Handle handle, const fixp30_t angle_pu, const fixp30_t magn_pu);',
    'void HSO_setFluxRef_ab_Wb(HSO_Handle handle, const Vector_ab_t *pFluxRef_ab_Wb);',
    'void HSO_setFluxRef_Wb(HSO_Handle handle, const fixp30_t Flux_Wb);',
    'void HSO_setKoffset(HSO_Handle handle, const fixp30_t value);',
    'void HSO_setLPfiltcompPole_rps(HSO_Handle handle, const float_t value);',
    'void HSO_setMaxCrossOver_Hz(HSO_Handle handle, const float_t value);',
    'void HSO_setMinCrossOver_Hz(HSO_Handle handle, const float_t value);',
    'void HSO_setMinCrossOver_pu(HSO_Handle handle, const fixp30_t value);',
    'void HSO_setObserverRatio(HSO_Handle handle, const float_t value);',
    'void HSO_setOffsetLimit(HSO_Handle handle, const fixp30_t value);',
    'void HSO_setSpeedPole_rps(HSO_Handle handle, const float_t value);',
]
n = 88
for p in protos:
    put(H, n, 'extern ' + p)
    n += 1
put(H, n + 1, '#endif /* _HSO_H_ */')

# ====================================================================== hso.c
put(C, 1, '/* hso.c -- High Sensitivity Observer (reconstructed from the binary library) */')
put(C, 2, '')
put(C, 3, '#include "hso.h"')
put(C, 4, '')
put(C, 5, '#define HSO_TWOPI 6.2831853f')
put(C, 6, '#define CCMRAM __attribute__((section(".ccmram")))')

# The original calls FIXP30_polar / FIXP30_CosSinPU through function-like macros: the
# object file records a single column per call site (that of the call), whereas a plain
# call also records the column of every &obj->member argument.  The real macro names
# are not recoverable (the DWARF carries no macro information); these are inventions.
put(C, 8, '#define HSO_POLAR_PU(x, y, pAngle_pu, pMagnitude)     FIXP30_polar((x), (y), (pAngle_pu), (pMagnitude))')
put(C, 9, '#define HSO_CosSinPU(angle_pu, pCosSinTh)            FIXP30_CosSinPU((angle_pu), (pCosSinTh))')

# 17..25 : angle wrap (static inline, always inlined)
put(C, 17, 'static inline fixp30_t HSO_AngleWrap30NPb(const fixp30_t angle)')
put(C, 18, '{')
put(C, 20, '    fixp_t value = angle & 0x3FFFFFFF;')
put(C, 23, '    if (value >= 0x20000000) value -= 0x40000000;')
put(C, 25, '    return value;')
put(C, 26, '}')

# 28..69 : HSO_setParams
# lines 59/60: the inlined setters are recorded with call column 5 and member column 42,
# which only fits when the object pointer is passed as `obj` (3 characters)
put(C, 28, 'void HSO_setParams(HSO_Handle handle, const HSO_Params *pParams)')
put(C, 29, '{')
put(C, 30, '    HSO_Obj *obj = (HSO_Obj *)handle;')
put(C, 33, '    obj->isrTime_s = pParams->isrTime_s;')
put(C, 34, '    obj->FullScaleFreq_Hz = pParams->FullScaleFreq_Hz;')
put(C, 35, '    obj->FullScaleVoltage_V = pParams->FullScaleVoltage_V;')
put(C, 38, '    obj->K_rad_per_isr_to_freq = 1.0f / (pParams->isrTime_s * HSO_TWOPI);')
put(C, 39, '    obj->K_freq_to_rad_per_isr = pParams->isrTime_s * HSO_TWOPI;')
put(C, 41, '    obj->FluxRef_Wb = FIXP30(pParams->Flux_Wb);')
put(C, 42, '    HSO_setCrossOver_Hz(handle, pParams->CrossOver_Hz);')
put(C, 43, '    obj->Koffset = FIXP30(0.05f); /* original value 0x03333334 */')
put(C, 44, '    obj->flag_TrackAngle = true;')
put(C, 45, '    obj->TsFSV = FIXP30(pParams->isrTime_s * pParams->FullScaleVoltage_V);')
put(C, 47, '    obj->Flux_ab.A = obj->FluxRef_Wb;')
put(C, 48, '    obj->Flux_ab.B = 0;')
put(C, 50, '    obj->FluxRef_ab_Wb.A = obj->FluxRef_Wb;')
put(C, 51, '    obj->FluxRef_ab_Wb.B = 0;')
put(C, 53, '    obj->SpeedPoleTs = FIXP30(pParams->isrTime_s * pParams->speedPole_rps);')
put(C, 54, '    obj->LPfiltcompPoleTs = obj->SpeedPoleTs;')
put(C, 55, '    obj->FsperFSfreq = FIXP24(1.0f / (pParams->isrTime_s * pParams->FullScaleFreq_Hz));')
put(C, 56, '    obj->CheckDirFilt_radps = FIXP30(pParams->isrTime_s * pParams->CheckDirBW_Hz * HSO_TWOPI);')
put(C, 58, '    obj->flag_FilterAdaptive = pParams->flag_FilterAdaptive;')
put(C, 59, '    HSO_setMaxCrossOver_Hz(obj, pParams->Filter_adapt_fmax_Hz);')
put(C, 60, '    HSO_setMinCrossOver_Hz(obj, pParams->Filter_adapt_fmin_Hz);')
put(C, 62, '    HSO_setObserverRatio(handle, 0.5f);')
put(C, 65, '\tHSO_setEoffsetThreshold_Hz(handle, 10.0f);')
put(C, 66, '\tHSO_resetOffsetLimit(handle);')
put(C, 67, '\tobj->flag_EnableOffsetUpdate = true;')
put(C, 69, '}')

# 78..161 : HSO_run
# 105: columns 14/16/52/75/84 need the abs() call in extra parentheses
# 143: declaration only; its subtraction is folded into line 144 (no code on line 143),
#      speedEq_pu = Delta_theta_pu - speedCorr_pu (value from .debug_loc)
# 144: '+=' at column 25, FIXP30_mpy at 28, the '+' before obj->dither at 90: the
#      argument list must be 49 characters wide, hence the leading negated member
# 147: the '+' before obj->dither sits at column 99, one left of the regular spelling:
#      the argument list is 58 characters wide (assumption, see NOTES.md)
# 158: two member assignments on one line (columns 25 and 36)
# 129/132/175/413: one column per call site -> the calls go through the macros above
put(C, 77, 'CCMRAM')
put(C, 78, 'void HSO_run(HSO_Handle handle, Voltages_Uab_t *pEmf_ab, const fixp30_t Correction)')
put(C, 79, '{')
put(C, 80, '    HSO_Obj *obj = (HSO_Obj *)handle;')
put(C, 82, '    fixp30_t theta_previous_pu = obj->theta_pu;')
put(C, 85, '    fixp30_t eps_corr     = FIXP_MPY_64(Correction, (fixp24_t)(HSO_TWOPI * 16777216.0f), 24);')
put(C, 86, '    fixp30_t speedCorr_pu = FIXP_MPY_64(obj->FsperFSfreq, Correction, 24);')
put(C, 89, '    {')
put(C, 90, '        Voltages_Uab_t Emf_ab;')
put(C, 91, '        Emf_ab.A = (pEmf_ab->A + obj->Emf_ab_prev.A) >> 1;')
put(C, 92, '        Emf_ab.B = (pEmf_ab->B + obj->Emf_ab_prev.B) >> 1;')
put(C, 96, '        obj->dither = (obj->dither + 1) & 1;')
put(C, 98, '          fixp30_t DfluxA = FIXP_MPY(obj->FluxRef_ab_Wb.A - obj->Flux_ab.A, obj->WcrossTs, 30);')
put(C, 99, '          fixp30_t DfluxB = FIXP_MPY(obj->FluxRef_ab_Wb.B - obj->Flux_ab.B, obj->WcrossTs, 30);')
put(C, 103, '        if (obj->Koffset != 0)')
put(C, 104, '        {')
put(C, 105, '          if (((FIXP30_abs(obj->speedLP_pu)) > obj->EoffsetThresholdHz_pu) && (obj->flag_EnableOffsetUpdate))')
put(C, 106, '            {')
put(C, 107, '    obj->E_offset_ab.A += FIXP30_mpy(DfluxA, obj->Koffset) + obj->dither;')
put(C, 108, '    obj->E_offset_ab.B += FIXP30_mpy(DfluxB, obj->Koffset) + obj->dither;')
put(C, 109, '            }')
put(C, 110, '        }')
put(C, 111, '        else')
put(C, 112, '        {')
put(C, 113, '            obj->E_offset_ab.A = obj->E_offset_ab.B = 0;')
put(C, 114, '        }')
put(C, 116, '  fixp30_t limit = obj->E_offset_Limit;')
put(C, 117, '  obj->E_offset_ab.A = FIXP_sat(obj->E_offset_ab.A, limit, -limit);')
put(C, 118, '  obj->E_offset_ab.B = FIXP_sat(obj->E_offset_ab.B, limit, -limit);')
put(C, 120, '    fixp30_t fluxIncrA = obj->dither + FIXP_MPY(obj->E_offset_ab.A + Emf_ab.A, obj->TsFSV, 30) + FIXP_MPY(-obj->Flux_ab.B, eps_corr, 30);')
put(C, 121, '    fixp30_t fluxIncrB = obj->dither + FIXP_MPY(obj->E_offset_ab.B + Emf_ab.B, obj->TsFSV, 30) + FIXP_MPY(obj->Flux_ab.A, eps_corr, 30);')
put(C, 122, '        obj->Flux_ab.A += fluxIncrA + DfluxA;')
put(C, 123, '        obj->Flux_ab.B += fluxIncrB + DfluxB;')
put(C, 124, '    }')
put(C, 126, '    if (obj->flag_TrackAngle)')
put(C, 127, '    {')
put(C, 129, '     HSO_POLAR_PU(obj->Flux_ab.A, obj->Flux_ab.B, &obj->theta_pu, &obj->FluxAmpl_Wb);')
put(C, 130, '    }')
put(C, 132, '    HSO_CosSinPU(obj->theta_pu, &obj->CosSinTh);')
put(C, 135, '    obj->FluxRef_ab_Wb.A = FIXP30_mpy(obj->CosSinTh.cos, obj->FluxRef_Wb);')
put(C, 136, '    obj->FluxRef_ab_Wb.B = FIXP30_mpy(obj->CosSinTh.sin, obj->FluxRef_Wb);')
put(C, 139, '      obj->Delta_theta_pu = FIXP_MPY_64(HSO_AngleWrap30NPb(obj->theta_pu - theta_previous_pu), obj->FsperFSfreq, 24);')
put(C, 140, '        obj->speedLP_pu += FIXP30_mpy(obj->Delta_theta_pu - obj->speedLP_pu, obj->LPfiltcompPoleTs) + obj->dither;')
put(C, 143, '    fixp30_t speedEq_pu = obj->Delta_theta_pu - speedCorr_pu;')
put(C, 144, '      obj->speedEqLP_pu += FIXP30_mpy(-obj->speedEqLP_pu + speedEq_pu, obj->SpeedPoleTs) + obj->dither;')
put(C, 147, '    obj->DiffSpeedLP_pu += FIXP30_mpy(speedCorr_pu -obj->DiffSpeedLP_pu, obj->CheckDirFilt_radps) + obj->dither;')
put(C, 148, '    obj->CheckDir = FIXP_abs(obj->DiffSpeedLP_pu);')
put(C, 151, '    if (obj->flag_FilterAdaptive)')
put(C, 152, '    {')
put(C, 154, '        fixp30_t speedFrac = FIXP30_mpy(FIXP_abs(obj->speedLP_pu), obj->speed_pu_to_WTs);')
put(C, 155, '        obj->WcrossTs = FIXP_sat(speedFrac, obj->Filter_adapt_WmaxTs, obj->Filter_adapt_WminTs);')
put(C, 156, '    }')
put(C, 158, '     obj->Emf_ab_prev.A = pEmf_ab->A; obj->Emf_ab_prev.B = pEmf_ab->B;')
put(C, 161, '}')

# 170..179 : adjustAngle
put(C, 169, 'CCMRAM')
put(C, 170, 'void HSO_adjustAngle_pu(HSO_Handle handle, const fixp30_t rotation_pu)')
put(C, 171, '{')
put(C, 172, '    HSO_Obj *obj = (HSO_Obj *)handle;')
put(C, 174, '    obj->theta_pu = (obj->theta_pu + rotation_pu) & 0x3FFFFFFF;')
put(C, 175, '    HSO_CosSinPU(obj->theta_pu, &obj->CosSinTh);')
put(C, 176, '    obj->Flux_ab.A = FIXP30_mpy(obj->FluxRef_Wb, obj->CosSinTh.cos);')
put(C, 177, '    obj->Flux_ab.B = FIXP30_mpy(obj->CosSinTh.sin, obj->FluxRef_Wb);')
put(C, 178, '    obj->DiffSpeedLP_pu = 0;')
put(C, 179, '}')

# 181..194 : clear
put(C, 181, 'void HSO_clear(HSO_Handle handle)')
put(C, 182, '{')
put(C, 183, '    HSO_Obj *obj = (HSO_Obj *)handle;')
put(C, 186, '    obj->Flux_ab.A = 0;')
put(C, 187, '    obj->Flux_ab.B = 0;')
put(C, 190, '    if (obj->flag_FilterAdaptive)')
put(C, 191, '    {')
put(C, 192, '        obj->WcrossTs = obj->Filter_adapt_WmaxTs;')
put(C, 193, '    }')
put(C, 194, '}')

# 196..199 : flip
put(C, 196, 'void HSO_flip_angle(HSO_Handle handle)')
put(C, 197, '{')
put(C, 198, '    HSO_adjustAngle_pu(handle, (fixp30_t)0x20000000);')
put(C, 199, '}')

# getters
simple_getters = [
    (208, 210, 'fixp30_t', 'HSO_getAngle_pu', 'theta_pu'),
    (220, 222, 'fixp30_t', 'HSO_getCheckDir', 'CheckDir'),
    (260, 262, 'fixp30_t', 'HSO_getEmfSpeed_pu', 'speedEqLP_pu'),
    (270, 272, 'bool', 'HSO_getFlag_EnableOffsetUpdate', 'flag_EnableOffsetUpdate'),
    (275, 277, 'bool', 'HSO_getFlag_FilterAdaptive', 'flag_FilterAdaptive'),
    (280, 282, 'Vector_ab_t', 'HSO_getFlux_ab_Wb', 'Flux_ab'),
    (292, 294, 'fixp30_t', 'HSO_getFluxAmpl_Wb', 'FluxAmpl_Wb'),
    (297, 299, 'fixp30_t', 'HSO_getFluxRef_Wb', 'FluxRef_Wb'),
    (302, 304, 'fixp30_t', 'HSO_getKoffset', 'Koffset'),
    (312, 314, 'fixp30_t', 'HSO_getOffsetLimit', 'E_offset_Limit'),
    (317, 319, 'Vector_ab_t', 'HSO_getOffset_ab_pu', 'E_offset_ab'),
    (332, 334, 'fixp30_t', 'HSO_getMinCrossOver_pu', 'Filter_adapt_WminTs'),
    (344, 346, 'fixp30_t', 'HSO_getSpeedLP_pu', 'speedLP_pu'),
    (248, 250, 'fixp30_t', 'HSO_getDelta_theta_pu', 'Delta_theta_pu'),
]
CCM_GET = {'HSO_getAngle_pu', 'HSO_getCheckDir', 'HSO_getEmfSpeed_pu', 'HSO_getFluxAmpl_Wb', 'HSO_getSpeedLP_pu'}
for d, b, t, name, mem in simple_getters:
    put(C, d, '%s %s(const HSO_Handle handle)' % (t, name))
    if name in CCM_GET:
        put(C, d - 1, 'CCMRAM')
    put(C, d + 1, '{')
    put(C, b, '    return handle->%s;' % mem)
    put(C, b + 1, '}')
put(C, 231, 'CCMRAM')
put(C, 232, 'void HSO_getCosSinTh_ab(const HSO_Handle handle, FIXP_CosSin_t *pCosSinTh)')
put(C, 233, '{')
put(C, 234, '    pCosSinTh->cos = handle->CosSinTh.cos; pCosSinTh->sin = handle->CosSinTh.sin;')  # columns 20 and 39
put(C, 236, '}')
put(C, 238, 'FIXP_CosSin_t HSO_getCosSin(const HSO_Handle handle)')
put(C, 239, '{')
put(C, 240, '    return handle->CosSinTh;')
put(C, 241, '}')
put(C, 243, 'float_t HSO_getCrossOver_Hz(const HSO_Handle handle)')
put(C, 244, '{')
put(C, 245, '    return FIXP30_toF(handle->WcrossTs) * handle->K_rad_per_isr_to_freq;')
put(C, 246, '}')
put(C, 265, 'float_t HSO_getEoffsetThreshold_Hz(const HSO_Handle handle)')
put(C, 266, '{')
put(C, 267, '    return FIXP30_toF(handle->EoffsetThresholdHz_pu) * handle->FullScaleFreq_Hz;')
put(C, 268, '}')
put(C, 307, 'float_t HSO_getLPfiltcompPole_rps(const HSO_Handle handle)')
put(C, 308, '{')
put(C, 309, '    return FIXP30_toF(handle->LPfiltcompPoleTs) / handle->isrTime_s;')
put(C, 310, '}')
put(C, 322, 'float_t HSO_getMaxCrossOver_Hz(const HSO_Handle handle)')
put(C, 323, '{')
put(C, 324, '    return FIXP30_toF(handle->Filter_adapt_WmaxTs) * handle->K_rad_per_isr_to_freq;')
put(C, 325, '}')
put(C, 327, 'float_t HSO_getMinCrossOver_Hz(const HSO_Handle handle)')
put(C, 328, '{')
put(C, 329, '    return FIXP30_toF(handle->Filter_adapt_WminTs) * handle->K_rad_per_isr_to_freq;')
put(C, 330, '}')
put(C, 349, 'float_t HSO_getSpeedPole_rps(const HSO_Handle handle)')
put(C, 350, '{')
put(C, 351, '    return FIXP30_toF(handle->SpeedPoleTs) / handle->isrTime_s;')
put(C, 352, '}')

# 354..357 : resetOffsetLimit
put(C, 354, 'void HSO_resetOffsetLimit(HSO_Handle handle)')
put(C, 355, '{')
put(C, 356, '\tHSO_setOffsetLimit(handle, FIXP30(FIXP30_toF(handle->FluxRef_Wb) * 0.25f * HSO_TWOPI * 5.0f / handle->FullScaleVoltage_V));')
put(C, 357, '}')

# setters
put(C, 365, 'CCMRAM')
put(C, 366, 'void HSO_setAngle_pu(HSO_Handle handle, const fixp30_t theta)')
put(C, 367, '{')
put(C, 368, '    handle->theta_pu = theta;')
put(C, 369, '}')
put(C, 371, 'void HSO_setCrossOver_Hz(HSO_Handle handle, const float_t CrossOver_Hz)')
put(C, 372, '{')
put(C, 373, '    handle->WcrossTs = FIXP30(handle->K_freq_to_rad_per_isr * CrossOver_Hz);')
put(C, 374, '}')
put(C, 376, 'void HSO_setCrossOver_pu(HSO_Handle handle, const fixp30_t CrossOver_pu)')
put(C, 377, '{')
put(C, 378, '    handle->WcrossTs = CrossOver_pu;')
put(C, 379, '}')
put(C, 381, 'void HSO_setEoffsetThreshold_Hz(HSO_Handle handle, const float_t value)')
put(C, 382, '{')
put(C, 383, '    handle->EoffsetThresholdHz_pu = FIXP30(value / handle->FullScaleFreq_Hz);')
put(C, 384, '}')
put(C, 386, 'void HSO_setFlag_EnableOffsetUpdate(HSO_Handle handle, const bool value)')
put(C, 387, '{')
put(C, 388, '    handle->flag_EnableOffsetUpdate = value;')
put(C, 389, '}')
put(C, 391, 'void HSO_setFlag_FilterAdaptive(HSO_Handle handle, const bool value)')
put(C, 392, '{')
put(C, 393, '    handle->flag_FilterAdaptive = value;')
put(C, 394, '}')
put(C, 402, 'CCMRAM')
put(C, 403, 'void HSO_setFlag_TrackAngle(HSO_Handle handle, const bool value)')
put(C, 404, '{')
put(C, 405, '    handle->flag_TrackAngle = value;')
put(C, 406, '}')
put(C, 408, 'void HSO_setFluxPolar_pu(HSO_Handle handle, const fixp30_t angle_pu, const fixp30_t magn_pu)')
put(C, 409, '{')
put(C, 410, '    HSO_Obj *obj = (HSO_Obj *)handle;')
put(C, 412, '    obj->theta_pu = angle_pu;')
put(C, 413, '    HSO_CosSinPU(angle_pu, &obj->CosSinTh);')
put(C, 414, '    obj->Flux_ab.A = FIXP30_mpy(obj->CosSinTh.cos, magn_pu);')
put(C, 415, '    obj->Flux_ab.B = FIXP30_mpy(obj->CosSinTh.sin, magn_pu);')
put(C, 416, '    obj->DiffSpeedLP_pu = 0;')
put(C, 417, '}')
put(C, 419, 'void HSO_setFluxRef_ab_Wb(HSO_Handle handle, const Vector_ab_t *pFluxRef_ab_Wb)')
put(C, 420, '{')
put(C, 421, '    handle->FluxRef_ab_Wb = *pFluxRef_ab_Wb;')
put(C, 422, '}')
put(C, 424, 'void HSO_setFluxRef_Wb(HSO_Handle handle, const fixp30_t Flux_Wb)')
put(C, 425, '{')
put(C, 426, '    handle->FluxRef_Wb = Flux_Wb;')
put(C, 427, '}')
put(C, 429, 'void HSO_setKoffset(HSO_Handle handle, const fixp30_t value)')
put(C, 430, '{')
put(C, 431, '    handle->Koffset = value;')
put(C, 432, '}')
put(C, 434, 'void HSO_setLPfiltcompPole_rps(HSO_Handle handle, const float_t value)')
put(C, 435, '{')
put(C, 436, '    handle->LPfiltcompPoleTs = FIXP30(handle->isrTime_s * value);')
put(C, 437, '}')
put(C, 439, 'void HSO_setMaxCrossOver_Hz(HSO_Handle handle, const float_t value)')
put(C, 440, '{')
put(C, 441, '    handle->Filter_adapt_WmaxTs = FIXP30(handle->K_freq_to_rad_per_isr * value);')
put(C, 442, '}')
put(C, 444, 'void HSO_setMinCrossOver_Hz(HSO_Handle handle, const float_t value)')
put(C, 445, '{')
put(C, 446, '    handle->Filter_adapt_WminTs = FIXP30(handle->K_freq_to_rad_per_isr * value);')
put(C, 447, '}')
put(C, 449, 'void HSO_setMinCrossOver_pu(HSO_Handle handle, const fixp30_t value)')
put(C, 450, '{')
put(C, 451, '    handle->Filter_adapt_WminTs = value;')
put(C, 452, '}')
put(C, 454, 'void HSO_setObserverRatio(HSO_Handle handle, const float_t value)')
put(C, 455, '{')
put(C, 456, '    handle->speed_pu_to_WTs = FIXP30(handle->isrTime_s * (handle->FullScaleFreq_Hz * value * HSO_TWOPI));')
put(C, 457, '}')
put(C, 459, 'void HSO_setOffsetLimit(HSO_Handle handle, const fixp30_t value)')
put(C, 460, '{')
put(C, 461, '    handle->E_offset_Limit = value;')
put(C, 462, '}')
put(C, 464, 'void HSO_setSpeedPole_rps(HSO_Handle handle, const float_t value)')
put(C, 465, '{')
put(C, 466, '    handle->SpeedPoleTs = FIXP30(handle->isrTime_s * value);')
put(C, 467, '}')

# Leading whitespace is not recoverable from the object file (only the relative column
# distances are); what matters is that every statement reproduces the original columns.
# INDENT holds, per line, the indentation fitted with fit.py for this generator (so the
# generator is self-contained); <root>/indent.json, when present, overrides it (fit.py
# writes that file while trying indentations for lines whose text changed).
import json
INDENT = {
    186: 1, 187: 1, 190: 1, 245: 1, 267: 1, 272: 1, 277: 1, 299: 1, 314: 1, 324: 1, 329: 1, 334: 1,
    351: 1, 373: 1, 383: 1, 388: 1, 393: 1, 421: 1, 441: 1, 446: 1, 451: 1, 456: 1, 461: 1, 466: 1,
    192: 2,
    56: 5, 139: 5, 378: 5,
    34: 6,
    44: 7, 426: 7,
    105: 9,
    41: 12, 53: 12, 55: 12,
    33: 13, 47: 13,
    45: 17,
}
_ov = os.path.join(sys.argv[1], 'indent.json')
if os.path.exists(_ov):
    INDENT.update({int(k): int(v) for k, v in json.load(open(_ov)).items()})
for _k, _v in INDENT.items():
    C[_k] = ' ' * _v + C[_k].lstrip(' \t')

out = sys.argv[1]
os.makedirs(os.path.join(out, 'source', 'hso', 'include'), exist_ok=True)
os.makedirs(os.path.join(out, 'source', 'hso', 'source'), exist_ok=True)
open(os.path.join(out, 'source', 'hso', 'include', 'hso.h'), 'w').write(render(H))
open(os.path.join(out, 'source', 'hso', 'source', 'hso.c'), 'w').write(render(C))
print('generated hso.h (%d lines) and hso.c (%d lines)' % (max(H), max(C)))
