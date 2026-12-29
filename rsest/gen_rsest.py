#!/usr/bin/env python3
"""gen_rsest.py <output root>

Writes <root>/source/rsest/include/rsest.h (the private header the library was
built with: struct members on the lines recorded in the DWARF of rsest.o) and
<root>/source/rsest/source/rsest.c (the reconstructed source; every statement
sits on the line the original DWARF records for it).
"""
import json
import os
import sys

H = {}
C = {}


def put(table, line, text):
    assert line not in table, (line, text)
    table[line] = text


def render(table, n):
    return '\n'.join(table.get(i, '') for i in range(1, n + 1)) + '\n'


# ====================================================================== rsest.h (private)
# The public header of the SDK already carries the real layout on the right lines.
# $FWPACK = extracted firmware pack (MotorControl.zip); otherwise the copy shipped with this package
pub = os.path.join(os.environ.get('FWPACK', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'fwpack')),
                 'libHSO', 'rsest.h')
with open(os.path.normpath(pub)) as f:
    for i, raw in enumerate(f.read().split('\n'), 1):
        if raw and i not in (187, 189):
            put(H, i, raw)

# internal helpers (defined in rsest.c after their first use)
put(H, 186, '/* Internal */')
put(H, 187, 'extern fixp30_t RSEST_calcThermalK(RSEST_Handle handle, const float_t m_copper_kg);')
put(H, 188, 'extern fixp30_t RSEST_calcThermalLeak(RSEST_Handle handle, const float_t coolingTau_s);')
put(H, 190, '#endif /* _RSEST_H_ */')

# ====================================================================== rsest.c
put(C, 1, '/* rsest.c -- stator resistance and temperature estimator (reconstructed from libRsEst.lib) */')
put(C, 3, '#include "rsest.h"')
put(C, 4, '#include <string.h> /* memset */')
put(C, 6, '#define CCMRAM __attribute__((section(".ccmram")))')

T = '\t'
put(C, 15, 'RSEST_Handle RSEST_init(void *pMemory, const size_t size)')
put(C, 16, '{')
put(C, 17, T + 'RSEST_Handle handle = NULL;')
put(C, 19, T + 'if (size >= sizeof(RSEST_Obj))')
put(C, 20, T + '{')
put(C, 21, T + T + 'handle = (RSEST_Handle)pMemory;')
put(C, 22, T + T + 'memset(pMemory, 0, size);')
put(C, 23, T + '}')
put(C, 25, T + 'return handle;')
put(C, 26, '}')

put(C, 28, 'void RSEST_setParams(RSEST_Handle handle, const RSEST_Params *pParams)')
put(C, 29, '{')
put(C, 30, T + 'RSEST_Obj *obj = (RSEST_Obj *)handle;')
put(C, 31, T + 'obj->SpecificHeat = 380.0f;')
put(C, 32, T + 'obj->HeatCoeff = 0.00386f;')
put(C, 33, T + 'obj->Tbackground = 1.0f / .25f / pParams->F_calculate_Hz;')
put(C, 34, T + 'obj->T_calc = FIXP30(obj->Tbackground);')
put(C, 35, T + 'obj->FullScaleCurrent_A = pParams->FullScaleCurrent_A;')
put(C, 36, T + 'obj->FullScaleImpedance_OHM = pParams->FullScaleVoltage_V / pParams->FullScaleCurrent_A;')
put(C, 37, T + 'obj->FullScaleAdmittance_MHO = pParams->FullScaleCurrent_A / pParams->FullScaleVoltage_V;')
put(C, 38, T + 'obj->FullScalePower_3ph_W = 1.5f * pParams->FullScaleVoltage_V * pParams->FullScaleCurrent_A;')
put(C, 40, T + 'obj->ratCelcius_pu = FIXP20(pParams->RatedCelcius);')
put(C, 41, T + 'RSEST_setAmbientCelcius_pu(handle, FIXP20(pParams->AmbientCelcius));')
put(C, 42, T + 'obj->incRateLimit = FIXP30_mpy(obj->T_calc, FIXP30(0.05f));')
put(C, 44, T + 'RSEST_setRsRatedOhm(handle, pParams->RsRatedOhm);')
put(C, 45, T + 'obj->rs_ohm = pParams->RsRatedOhm;')
put(C, 46, T + 'RSEST_setRsToRated(handle);')
put(C, 47, T + 'obj->TempRfactor = FIXP30(1.0f);')
put(C, 50, T + 'obj->maxRfactor = FIXP30(0.2f);')
put(C, 52, T + 'obj->SkinFactor = FIXP(pParams->MotorSkinFactor);')
put(C, 54, T + 'obj->correctionGain = FIXP(pParams->correctionGain * 4.0f);')
put(C, 55, T + 'obj->injectGain = FIXP(pParams->injectGain * 4.0f);')
put(C, 57, T + 'obj->flag_enableUpdate = true;')
put(C, 58, T + 'obj->lpShiftVI = 10;')
put(C, 59, T + 'obj->lpShiftI2t = 8;')
put(C, 61, T + 'handle->copper_mass_kg = pParams->m_copper_kg;')
put(C, 62, T + 'obj->Thermal_K = RSEST_calcThermalK(obj, pParams->m_copper_kg);')
put(C, 63, T + 'handle->coolingTau_s = pParams->coolingTau_s;')
put(C, 64, T + 'obj->Thermal_Leak = RSEST_calcThermalLeak(obj, pParams->coolingTau_s);')
put(C, 66, '}')

put(C, 68, 'fixp30_t RSEST_calcThermalK(RSEST_Handle handle, const float_t m_copper_kg)')
put(C, 69, '{')
put(C, 70, T + 'RSEST_Obj *obj = (RSEST_Obj *)handle;')
put(C, 71, T + 'return FIXP30(obj->Tbackground * (obj->rs_rated_ohm * (RSEST_getHeatCoeff(obj) * (obj->FullScaleCurrent_A * (obj->FullScaleCurrent_A * 1.5f)))) / (RSEST_getSpecificHeat(obj) * m_copper_kg));')
put(C, 72, '}')

put(C, 74, 'fixp30_t RSEST_calcThermalLeak(RSEST_Handle handle, const float_t coolingTau_s)')
put(C, 75, '{')
put(C, 76, T + 'RSEST_Obj *obj = (RSEST_Obj *)handle;')
put(C, 77, T + 'return FIXP30(obj->Tbackground / coolingTau_s);')
put(C, 78, '}')

put(C, 86, 'CCMRAM')
put(C, 87, 'void RSEST_run(RSEST_Handle handle, const Currents_Iab_t *pIab_pu, const Voltages_Uab_t *pUab_pu)')
put(C, 88, '{')
put(C, 89, T + 'RSEST_Obj *obj = (RSEST_Obj *)handle;')
put(C, 90, T + 'obj->dither = (obj->dither ^ 1) & 1;')
put(C, 93, T + 'fixp30_t Isquared = FIXP30_mpy(pIab_pu->A, pIab_pu->A) + FIXP30_mpy(pIab_pu->B, pIab_pu->B);')
put(C, 94, T + 'obj->IsquaredLPt += ((Isquared - obj->IsquaredLPt) >> obj->lpShiftI2t) + obj->dither;')
put(C, 97, T + 'fixp30_t Power = FIXP30_mpy(pUab_pu->A, pIab_pu->A)  + FIXP30_mpy(pUab_pu->B, pIab_pu->B);')
put(C, 98, T + 'obj->PowerLP += ((Power - obj->PowerLP) >> obj->lpShiftVI) + obj->dither;')
put(C, 99, T + 'obj->IsquaredLP += ((Isquared - obj->IsquaredLP) >> obj->lpShiftVI) + obj->dither;')
put(C, 100, '}')

put(C, 102, 'void RSEST_runBackground(RSEST_Handle handle)')
put(C, 103, '{')
put(C, 104, T + 'RSEST_Obj *obj = (RSEST_Obj *)handle;')
put(C, 106, T + 'if (obj->decimationCounter <= 3)')
put(C, 107, T + '{')
put(C, 108, T + T + 'obj->decimationCounter += 1;')
put(C, 109, T + '}')
put(C, 110, T + 'else')
put(C, 111, T + '{')
put(C, 112, T + T + 'obj->decimationCounter = 1;')
put(C, 113, T + T + 'obj->doBackground = true;')
put(C, 114, T + '}')
put(C, 115, '}')

put(C, 117, 'void RSEST_runBackSlowed(RSEST_Handle handle, const bool injectActive, const fixp30_t CheckRs, const float_t Rsdelta)')
put(C, 118, '{')
put(C, 119, T + 'RSEST_Obj *obj = (RSEST_Obj *)handle;')
put(C, 121, T + 'obj->doBackground = false;')
put(C, 124, T + 'obj->rs_power_ohm = obj->FullScaleImpedance_OHM * FIXP30_toF(obj->PowerLP) / FIXP30_toF(obj->IsquaredLP);')
put(C, 126, T + 'obj->TerminalPowerWatt = obj->FullScalePower_3ph_W * FIXP30_toF(obj->PowerLP);')
put(C, 128, T + 'obj->rs_inject_ohm = Rsdelta + obj->rs_ohm;')
put(C, 129, T + 'if (Rsdelta < obj->rs_rated_ohm)')
put(C, 130, T + '{')
put(C, 131, T + 'float_t Rsinject_pur = obj->rs_inject_ohm * obj->oneoverRs_rated_Mho;')
put(C, 132, T + 'obj->rs_inject_pur = FIXP30(Rsinject_pur);')
put(C, 133, T + '}')
put(C, 134, T + 'else')
put(C, 135, T + '{')
put(C, 136, T + 'obj->rs_inject_pur = FIXP30(1.0f);')
put(C, 137, T + '}')
put(C, 139, T + 'if (obj->flag_enableUpdate)')
put(C, 140, T + '{')
put(C, 141, T + 'fixp30_t incFactR = 0;')
put(C, 143, T + 'if (injectActive)')
put(C, 144, T + '{')
put(C, 145, T + 'if (!CheckRs)')
put(C, 146, T + '{')
put(C, 148, T + 'fixp30_t Racdc = obj->rs_inject_pur - FIXP24_mpy(obj->SkinFactor, obj->TempRfactor);')
put(C, 149, T + 'incFactR = FIXP24_mpy(Racdc, obj->injectGain);')
put(C, 150, T + 'obj->current_is_low = true;')
put(C, 151, T + '}')
put(C, 152, T + 'else')
put(C, 153, T + '{')
put(C, 154, T + 'incFactR = FIXP24_mpy(obj->correctionGain, CheckRs); obj->current_is_low = false;')
put(C, 155, T + '}')
put(C, 156, T + 'fixp30_t IncLimit = obj->incRateLimit;')
put(C, 157, T + 'incFactR = FIXP_sat(incFactR, IncLimit, -IncLimit);')
put(C, 158, T + 'obj->maxRfactor = FIXP_sat(obj->deltaRfactor + FIXP30(0.05f), FIXP30(0.99f), FIXP30(-0.99f));')
put(C, 159, T + '}')

put(C, 162, T + 'obj->inject_term = incFactR;')
put(C, 163, T + 'obj->power_term = FIXP30_mpy(FIXP30_mpy(obj->IsquaredLPt, obj->Thermal_K), obj->TempRfactor);')
put(C, 164, T + 'obj->leak_term = FIXP30_mpy(obj->deltaRfactor - obj->ambRfactor, obj->Thermal_Leak);')
put(C, 165, T + 'obj->incRfactor = obj->inject_term + obj->power_term - obj->leak_term;')
put(C, 167, T + 'fixp30_t deltaRfactor = obj->deltaRfactor + obj->incRfactor;')
put(C, 168, T + 'obj->deltaRfactor = FIXP_sat(deltaRfactor, obj->maxRfactor, FIXP30(-0.99f));')
put(C, 170, T + 'obj->TempRfactor = FIXP30(1.0f) + obj->deltaRfactor;')
put(C, 171, T + 'obj->TempCelcius = FIXP30_mpy(FIXP20(1.0f / RSEST_getHeatCoeff(handle)), obj->deltaRfactor) + obj->ratCelcius_pu;')
put(C, 173, T + 'if (obj->flag_enableTuning)')
put(C, 174, T + '{')
put(C, 176, T + 'obj->tuning_deltaRfactor += FIXP30_mpy(FIXP30_mpy(obj->IsquaredLPt, obj->Thermal_K), obj->tuning_TempRfactor) - FIXP30_mpy(obj->tuning_deltaRfactor, obj->Thermal_Leak);')
put(C, 177, T + 'obj->tuning_deltaRfactor = FIXP_sat(obj->tuning_deltaRfactor, FIXP30(0.99f), FIXP30(-0.99f));')
put(C, 178, T + 'obj->tuning_TempRfactor = FIXP30(1.0f) + obj->tuning_deltaRfactor;')
put(C, 179, T + 'obj->tuning_TempCelcius = FIXP30_mpy(obj->tuning_deltaRfactor, FIXP20(1.0f / RSEST_getHeatCoeff(handle))) + obj->ratCelcius_pu;')
put(C, 180, T + 'if (obj->flag_tuningSynchronize)')
put(C, 181, T + '{')
put(C, 182, T + 'obj->flag_tuningSynchronize = false;')
put(C, 183, T + 'obj->tuning_deltaRfactor = obj->deltaRfactor;')
put(C, 184, T + '}')
put(C, 185, T + 'obj->tuning_incRfactor_LP += (obj->incRfactor - (obj->tuning_incRfactor_LP)) >> 5;')
put(C, 186, T + 'obj->tuningTestCounter += 4;')
put(C, 187, T + '}')
put(C, 189, T + '}')
put(C, 190, T + 'obj->rs_ohm = FIXP30_toF(obj->TempRfactor) * obj->rs_rated_ohm;')
put(C, 193, T + 'float_t rs_pu = obj->rs_ohm * obj->FullScaleAdmittance_MHO;')
put(C, 194, '    FIXPSCALED_floatToFIXPscaled(rs_pu, &obj->Rs_pu_fps); }')

put(C, 199, 'bool RSEST_getCurrentIsLow(const RSEST_Handle handle)')
put(C, 200, '{')
put(C, 201, T + 'return handle->current_is_low;')
put(C, 202, '}')

put(C, 204, 'float_t RSEST_getCopperMass_Kg(const RSEST_Handle handle)')
put(C, 205, '{')
put(C, 206, T + 'return handle->copper_mass_kg;')
put(C, 207, '}')

put(C, 209, 'float_t RSEST_getCoolingTau_s(const RSEST_Handle handle)')
put(C, 210, '{')
put(C, 211, T + 'return handle->coolingTau_s;')
put(C, 212, '}')

put(C, 214, 'fixp30_t RSEST_getDeltaRFactor(const RSEST_Handle handle)')
put(C, 215, '{')
put(C, 216, T + 'return handle->deltaRfactor;')
put(C, 217, '}')

put(C, 219, 'bool RSEST_getDoBackGround(const RSEST_Handle handle)')
put(C, 220, '{')
put(C, 221, T + 'return handle->doBackground;')
put(C, 222, '}')

put(C, 224, 'float RSEST_getHeatCoeff(const RSEST_Handle handle)')
put(C, 225, '{')
put(C, 226, T + 'return handle->HeatCoeff;')
put(C, 227, '}')

put(C, 229, 'fixp_t RSEST_getRsInjectGain(const RSEST_Handle handle)')
put(C, 230, '{')
put(C, 231, T + 'return handle->injectGain;')
put(C, 232, '}')

put(C, 234, 'float RSEST_getRsInjectOhm(const RSEST_Handle handle)')
put(C, 235, '{')
put(C, 236, T + 'return handle->rs_inject_ohm;')
put(C, 237, '}')

put(C, 239, 'float RSEST_getRsOhm(const RSEST_Handle handle)')
put(C, 240, '{')
put(C, 241, T + 'return handle->rs_ohm;')
put(C, 242, '}')

put(C, 244, 'float RSEST_getRsPowerOhm(const RSEST_Handle handle)')
put(C, 245, '{')
put(C, 246, T + 'return handle->rs_power_ohm;')
put(C, 247, '}')

put(C, 249, 'FIXP_scaled_t RSEST_getRsRated_fps(const RSEST_Handle handle)')
put(C, 250, '{')
put(C, 251, T + 'FIXP_scaled_t Rrated_ohm_fps;')
put(C, 252, T + 'FIXPSCALED_floatToFIXPscaled((handle->rs_rated_ohm)*(handle->FullScaleAdmittance_MHO), &Rrated_ohm_fps);')
put(C, 253, T + 'return Rrated_ohm_fps;')
put(C, 254, '}')

put(C, 256, 'FIXP_scaled_t RSEST_getRs_pu_fps(const RSEST_Handle handle)')
put(C, 257, '{')
put(C, 258, T + 'return handle->Rs_pu_fps;')
put(C, 259, '}')

put(C, 261, 'fixp_t RSEST_getSkinFactor(const RSEST_Handle handle)')
put(C, 262, '{')
put(C, 263, T + 'return handle->SkinFactor;')
put(C, 264, '}')

put(C, 266, 'float RSEST_getSpecificHeat(const RSEST_Handle handle)')
put(C, 267, '{')
put(C, 268, T + 'return handle->SpecificHeat;')
put(C, 269, '}')

put(C, 271, 'fixp20_t RSEST_getTempCelcius_pu(const RSEST_Handle handle)')
put(C, 272, '{')
put(C, 273, T + 'return handle->TempCelcius;')
put(C, 274, '}')

put(C, 276, 'fixp20_t RSEST_getTuningTempCelcius_pu(const RSEST_Handle handle)')
put(C, 277, '{')
put(C, 278, T + 'return handle->tuning_TempCelcius;')
put(C, 279, '}')

put(C, 281, 'bool RSEST_getTuningState(RSEST_Handle handle)')
put(C, 282, '{')
put(C, 283, T + 'return handle->flag_enableTuning;')
put(C, 284, '}')

put(C, 286, 'bool RSEST_getTuningSync(RSEST_Handle handle)')
put(C, 287, '{')
put(C, 288, T + 'return handle->flag_tuningSynchronize;')
put(C, 289, '}')

put(C, 293, 'void RSEST_setAmbientCelcius_pu(RSEST_Handle handle, const fixp20_t value)')
put(C, 294, '{')
put(C, 295, T + 'handle->ambCelcius_pu = value;')
put(C, 296, T + 'handle->ambRfactor = FIXP20_mpy(FIXP30(handle->HeatCoeff), value - handle->ratCelcius_pu);')
put(C, 297, '}')

put(C, 299, 'void RSEST_setCopperMass_Kg(RSEST_Handle handle, const float_t value)')
put(C, 300, '{')
put(C, 301, T + 'handle->copper_mass_kg = value;')
put(C, 302, T + 'handle->Thermal_K = RSEST_calcThermalK(handle, value);')
put(C, 303, '}')

put(C, 305, 'void RSEST_setCoolingTau_s(RSEST_Handle handle, const float_t value)')
put(C, 306, '{')
put(C, 307, T + 'handle->coolingTau_s = value;')
put(C, 308, T + 'handle->Thermal_Leak = RSEST_calcThermalLeak(handle, value);')
put(C, 309, '}')

put(C, 311, 'void RSEST_setHeatCoeff(const RSEST_Handle handle, const float_t value)')
put(C, 312, '{')
put(C, 313, T + 'handle->HeatCoeff = value;')
put(C, 314, '}')

put(C, 316, 'void RSEST_setInjectGain(RSEST_Handle handle, const fixp_t value)')
put(C, 317, '{')
put(C, 318, T + 'handle->injectGain = value;')
put(C, 319, '}')

put(C, 321, 'void RSEST_setRsOhm(RSEST_Handle handle, const float_t rs_ohm)')
put(C, 322, '{')
put(C, 324, T + 'float_t Rfactor = rs_ohm / handle->rs_rated_ohm;')
put(C, 325, T + 'RSEST_setTempRfactor(handle, Rfactor);')
put(C, 326, '}')
put(C, 328, 'void RSEST_setRsRatedOhm(RSEST_Handle handle, const float_t value)')
put(C, 329, '{')
put(C, 330, T + 'handle->rs_rated_ohm = value;')
put(C, 331, T + 'handle->oneoverRs_rated_Mho = 1.0f / value;')
put(C, 332, '}')
put(C, 334, 'void RSEST_setRsToRated(RSEST_Handle handle)')
put(C, 335, '{')
put(C, 336, T + 'handle->deltaRfactor = 0;')
put(C, 337, '}')
put(C, 339, 'void RSEST_setRs_pu_fps(RSEST_Handle handle, const FIXP_scaled_t rs_pu_fps)')
put(C, 340, '{')
put(C, 342, T + 'float_t rs_ohm = FIXPSCALED_FIXPscaledToFloat(&rs_pu_fps);')
put(C, 343, T + 'RSEST_setRsOhm(handle, rs_ohm);')
put(C, 344, '}')
put(C, 346, 'void RSEST_setSkinFactor(RSEST_Handle handle, const float_t value)')
put(C, 347, '{')
put(C, 348, T + 'handle->SkinFactor = FIXP(value);')
put(C, 349, '}')
put(C, 351, 'void RSEST_setSpecificHeat(const RSEST_Handle handle, const float_t value)')
put(C, 352, '{')
put(C, 353, T + 'handle->SpecificHeat = value;')
put(C, 354, '}')
put(C, 356, 'void RSEST_setTempRfactor(RSEST_Handle handle, const float_t value)')
put(C, 357, '{')
put(C, 358, T + 'handle->deltaRfactor = FIXP30(value - 1.0f);')
put(C, 359, T + 'handle->maxRfactor = FIXP_sat(handle->deltaRfactor + FIXP30(0.05f), FIXP30(0.99f), FIXP30(-0.99f));')
put(C, 360, '}')
put(C, 362, 'void RSEST_setTuning_ON(RSEST_Handle handle, const float_t value)')
put(C, 363, '{')
put(C, 364, T + 'handle->flag_enableTuning = (bool)value;')
put(C, 365, '}')
put(C, 367, 'void RSEST_setTuningSync(RSEST_Handle handle, const float_t value)')
put(C, 368, '{')
put(C, 369, T + 'handle->flag_tuningSynchronize = (bool)value;')
put(C, 370, '}')
put(C, 372, 'void RSEST_setUpdate_ON(RSEST_Handle handle, const bool value)')
put(C, 373, '{')
put(C, 374, T + 'handle->flag_enableUpdate = value;')
put(C, 375, '}')

root = sys.argv[1]
# lines that carry no row of their own in the line table (only the inlined callee's rows),
# so the fitter cannot place them: indentation known from DW_AT_call_column
for k, v in {46: 4, 325: 4, 343: 4}.items():
    C[k] = ' ' * v + C[k].lstrip(' \t')
# leading whitespace of a line is not recoverable from the object file; indent.json
# (written by fit.py) holds, per line, the indentation that reproduces the original columns
ov = os.path.join(root, 'indent.json')
if os.path.exists(ov):
    for k, v in json.load(open(ov)).items():
        if int(k) in C:
            C[int(k)] = ' ' * int(v) + C[int(k)].lstrip(' \t')
os.makedirs(os.path.join(root, 'source/rsest/include'), exist_ok=True)
os.makedirs(os.path.join(root, 'source/rsest/source'), exist_ok=True)
open(os.path.join(root, 'source/rsest/include/rsest.h'), 'w').write(render(H, 191))
open(os.path.join(root, 'source/rsest/source/rsest.c'), 'w').write(render(C, 376))
print('written')
