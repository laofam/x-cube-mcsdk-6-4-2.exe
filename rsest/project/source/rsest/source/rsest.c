/* rsest.c -- stator resistance and temperature estimator (reconstructed from libRsEst.lib) */

#include "rsest.h"
#include <string.h> /* memset */

#define CCMRAM __attribute__((section(".ccmram")))








RSEST_Handle RSEST_init(void *pMemory, const size_t size)
{
	RSEST_Handle handle = NULL;

    if (size >= sizeof(RSEST_Obj))
	{
		handle = (RSEST_Handle)pMemory;
        memset(pMemory, 0, size);
	}

    return handle;
}

void RSEST_setParams(RSEST_Handle handle, const RSEST_Params *pParams)
{
	RSEST_Obj *obj = (RSEST_Obj *)handle;
	obj->SpecificHeat = 380.0f;
    obj->HeatCoeff = 0.00386f;
    obj->Tbackground = 1.0f / .25f / pParams->F_calculate_Hz;
    obj->T_calc = FIXP30(obj->Tbackground);
    obj->FullScaleCurrent_A = pParams->FullScaleCurrent_A;
     obj->FullScaleImpedance_OHM = pParams->FullScaleVoltage_V / pParams->FullScaleCurrent_A;
    obj->FullScaleAdmittance_MHO = pParams->FullScaleCurrent_A / pParams->FullScaleVoltage_V;
    obj->FullScalePower_3ph_W = 1.5f * pParams->FullScaleVoltage_V * pParams->FullScaleCurrent_A;

    obj->ratCelcius_pu = FIXP20(pParams->RatedCelcius);
    RSEST_setAmbientCelcius_pu(handle, FIXP20(pParams->AmbientCelcius));
    obj->incRateLimit = FIXP30_mpy(obj->T_calc, FIXP30(0.05f));

    RSEST_setRsRatedOhm(handle, pParams->RsRatedOhm);
    obj->rs_ohm = pParams->RsRatedOhm;
    RSEST_setRsToRated(handle);
    obj->TempRfactor = FIXP30(1.0f);


    obj->maxRfactor = FIXP30(0.2f);

    obj->SkinFactor = FIXP(pParams->MotorSkinFactor);

     obj->correctionGain = FIXP(pParams->correctionGain * 4.0f);
         obj->injectGain = FIXP(pParams->injectGain * 4.0f);

    obj->flag_enableUpdate = true;
     obj->lpShiftVI = 10;
    obj->lpShiftI2t = 8;

	handle->copper_mass_kg = pParams->m_copper_kg;
    obj->Thermal_K = RSEST_calcThermalK(obj, pParams->m_copper_kg);
	handle->coolingTau_s = pParams->coolingTau_s;
    obj->Thermal_Leak = RSEST_calcThermalLeak(obj, pParams->coolingTau_s);

}

fixp30_t RSEST_calcThermalK(RSEST_Handle handle, const float_t m_copper_kg)
{
	RSEST_Obj *obj = (RSEST_Obj *)handle;
	return FIXP30(obj->Tbackground * (obj->rs_rated_ohm * (RSEST_getHeatCoeff(obj) * (obj->FullScaleCurrent_A * (obj->FullScaleCurrent_A * 1.5f)))) / (RSEST_getSpecificHeat(obj) * m_copper_kg));
}

fixp30_t RSEST_calcThermalLeak(RSEST_Handle handle, const float_t coolingTau_s)
{
	RSEST_Obj *obj = (RSEST_Obj *)handle;
	return FIXP30(obj->Tbackground / coolingTau_s);
}







CCMRAM
void RSEST_run(RSEST_Handle handle, const Currents_Iab_t *pIab_pu, const Voltages_Uab_t *pUab_pu)
{
	RSEST_Obj *obj = (RSEST_Obj *)handle;
    obj->dither = (obj->dither ^ 1) & 1;


     fixp30_t Isquared = FIXP30_mpy(pIab_pu->A, pIab_pu->A) + FIXP30_mpy(pIab_pu->B, pIab_pu->B);
    obj->IsquaredLPt += ((Isquared - obj->IsquaredLPt) >> obj->lpShiftI2t) + obj->dither;


     fixp30_t Power = FIXP30_mpy(pUab_pu->A, pIab_pu->A)  + FIXP30_mpy(pUab_pu->B, pIab_pu->B);
       obj->PowerLP += ((Power - obj->PowerLP) >> obj->lpShiftVI) + obj->dither;
    obj->IsquaredLP += ((Isquared - obj->IsquaredLP) >> obj->lpShiftVI) + obj->dither;
}

void RSEST_runBackground(RSEST_Handle handle)
{
	RSEST_Obj *obj = (RSEST_Obj *)handle;

    if (obj->decimationCounter <= 3)
	{
       obj->decimationCounter += 1;
	}
	else
	{
		obj->decimationCounter = 1;
        obj->doBackground = true;
	}
}

void RSEST_runBackSlowed(RSEST_Handle handle, const bool injectActive, const fixp30_t CheckRs, const float_t Rsdelta)
{
	RSEST_Obj *obj = (RSEST_Obj *)handle;

	obj->doBackground = false;


         obj->rs_power_ohm = obj->FullScaleImpedance_OHM * FIXP30_toF(obj->PowerLP) / FIXP30_toF(obj->IsquaredLP);

    obj->TerminalPowerWatt = obj->FullScalePower_3ph_W * FIXP30_toF(obj->PowerLP);

    obj->rs_inject_ohm = Rsdelta + obj->rs_ohm;
    if (Rsdelta < obj->rs_rated_ohm)
	{
        float_t Rsinject_pur = obj->rs_inject_ohm * obj->oneoverRs_rated_Mho;
        obj->rs_inject_pur = FIXP30(Rsinject_pur);
	}
	else
	{
	obj->rs_inject_pur = FIXP30(1.0f);
	}

    if (obj->flag_enableUpdate)
	{
	fixp30_t incFactR = 0;

        if (injectActive)
	{
            if (!CheckRs)
	{

                 fixp30_t Racdc = obj->rs_inject_pur - FIXP24_mpy(obj->SkinFactor, obj->TempRfactor);
                 incFactR = FIXP24_mpy(Racdc, obj->injectGain);
	obj->current_is_low = true;
	}
	else
	{
                 incFactR = FIXP24_mpy(obj->correctionGain, CheckRs); obj->current_is_low = false;
	}
            fixp30_t IncLimit = obj->incRateLimit;
            incFactR = FIXP_sat(incFactR, IncLimit, -IncLimit);
            obj->maxRfactor = FIXP_sat(obj->deltaRfactor + FIXP30(0.05f), FIXP30(0.99f), FIXP30(-0.99f));
	}


  obj->inject_term = incFactR;
  obj->power_term = FIXP30_mpy(FIXP30_mpy(obj->IsquaredLPt, obj->Thermal_K), obj->TempRfactor);
  obj->leak_term = FIXP30_mpy(obj->deltaRfactor - obj->ambRfactor, obj->Thermal_Leak);
  obj->incRfactor = obj->inject_term + obj->power_term - obj->leak_term;

  fixp30_t deltaRfactor = obj->deltaRfactor + obj->incRfactor;
   obj->deltaRfactor = FIXP_sat(deltaRfactor, obj->maxRfactor, FIXP30(-0.99f));

    obj->TempRfactor = FIXP30(1.0f) + obj->deltaRfactor;
    obj->TempCelcius = FIXP30_mpy(FIXP20(1.0f / RSEST_getHeatCoeff(handle)), obj->deltaRfactor) + obj->ratCelcius_pu;

  if (obj->flag_enableTuning)
	{

   obj->tuning_deltaRfactor += FIXP30_mpy(FIXP30_mpy(obj->IsquaredLPt, obj->Thermal_K), obj->tuning_TempRfactor) - FIXP30_mpy(obj->tuning_deltaRfactor, obj->Thermal_Leak);
    obj->tuning_deltaRfactor = FIXP_sat(obj->tuning_deltaRfactor, FIXP30(0.99f), FIXP30(-0.99f));
     obj->tuning_TempRfactor = FIXP30(1.0f) + obj->tuning_deltaRfactor;
     obj->tuning_TempCelcius = FIXP30_mpy(obj->tuning_deltaRfactor, FIXP20(1.0f / RSEST_getHeatCoeff(handle))) + obj->ratCelcius_pu;
  if (obj->flag_tuningSynchronize)
	{
    obj->flag_tuningSynchronize = false;
    obj->tuning_deltaRfactor = obj->deltaRfactor;
	}
   obj->tuning_incRfactor_LP += (obj->incRfactor - (obj->tuning_incRfactor_LP)) >> 5;
   obj->tuningTestCounter += 4;
	}

	}
	obj->rs_ohm = FIXP30_toF(obj->TempRfactor) * obj->rs_rated_ohm;


	float_t rs_pu = obj->rs_ohm * obj->FullScaleAdmittance_MHO;
 FIXPSCALED_floatToFIXPscaled(rs_pu, &obj->Rs_pu_fps); }




bool RSEST_getCurrentIsLow(const RSEST_Handle handle)
{
    return handle->current_is_low;
}

float_t RSEST_getCopperMass_Kg(const RSEST_Handle handle)
{
	return handle->copper_mass_kg;
}

float_t RSEST_getCoolingTau_s(const RSEST_Handle handle)
{
	return handle->coolingTau_s;
}

fixp30_t RSEST_getDeltaRFactor(const RSEST_Handle handle)
{
    return handle->deltaRfactor;
}

bool RSEST_getDoBackGround(const RSEST_Handle handle)
{
    return handle->doBackground;
}

float RSEST_getHeatCoeff(const RSEST_Handle handle)
{
    return handle->HeatCoeff;
}

fixp_t RSEST_getRsInjectGain(const RSEST_Handle handle)
{
        return handle->injectGain;
}

float RSEST_getRsInjectOhm(const RSEST_Handle handle)
{
    return handle->rs_inject_ohm;
}

float RSEST_getRsOhm(const RSEST_Handle handle)
{
    return handle->rs_ohm;
}

float RSEST_getRsPowerOhm(const RSEST_Handle handle)
{
    return handle->rs_power_ohm;
}

FIXP_scaled_t RSEST_getRsRated_fps(const RSEST_Handle handle)
{
	FIXP_scaled_t Rrated_ohm_fps;
    FIXPSCALED_floatToFIXPscaled((handle->rs_rated_ohm)*(handle->FullScaleAdmittance_MHO), &Rrated_ohm_fps);
    return Rrated_ohm_fps;
}

FIXP_scaled_t RSEST_getRs_pu_fps(const RSEST_Handle handle)
{
    return handle->Rs_pu_fps;
}

fixp_t RSEST_getSkinFactor(const RSEST_Handle handle)
{
	return handle->SkinFactor;
}

float RSEST_getSpecificHeat(const RSEST_Handle handle)
{
    return handle->SpecificHeat;
}

fixp20_t RSEST_getTempCelcius_pu(const RSEST_Handle handle)
{
    return handle->TempCelcius;
}

fixp20_t RSEST_getTuningTempCelcius_pu(const RSEST_Handle handle)
{
    return handle->tuning_TempCelcius;
}

bool RSEST_getTuningState(RSEST_Handle handle)
{
	return handle->flag_enableTuning;
}

bool RSEST_getTuningSync(RSEST_Handle handle)
{
	return handle->flag_tuningSynchronize;
}



void RSEST_setAmbientCelcius_pu(RSEST_Handle handle, const fixp20_t value)
{
    handle->ambCelcius_pu = value;
    handle->ambRfactor = FIXP20_mpy(FIXP30(handle->HeatCoeff), value - handle->ratCelcius_pu);
}

void RSEST_setCopperMass_Kg(RSEST_Handle handle, const float_t value)
{
	handle->copper_mass_kg = value;
	handle->Thermal_K = RSEST_calcThermalK(handle, value);
}

void RSEST_setCoolingTau_s(RSEST_Handle handle, const float_t value)
{
	handle->coolingTau_s = value;
	handle->Thermal_Leak = RSEST_calcThermalLeak(handle, value);
}

void RSEST_setHeatCoeff(const RSEST_Handle handle, const float_t value)
{
    handle->HeatCoeff = value;
}

void RSEST_setInjectGain(RSEST_Handle handle, const fixp_t value)
{
    handle->injectGain = value;
}

void RSEST_setRsOhm(RSEST_Handle handle, const float_t rs_ohm)
{

    float_t Rfactor = rs_ohm / handle->rs_rated_ohm;
    RSEST_setTempRfactor(handle, Rfactor);
}

void RSEST_setRsRatedOhm(RSEST_Handle handle, const float_t value)
{
	handle->rs_rated_ohm = value;
	handle->oneoverRs_rated_Mho = 1.0f / value;
}

void RSEST_setRsToRated(RSEST_Handle handle)
{
   handle->deltaRfactor = 0;
}

void RSEST_setRs_pu_fps(RSEST_Handle handle, const FIXP_scaled_t rs_pu_fps)
{

     float_t rs_ohm = FIXPSCALED_FIXPscaledToFloat(&rs_pu_fps);
    RSEST_setRsOhm(handle, rs_ohm);
}

void RSEST_setSkinFactor(RSEST_Handle handle, const float_t value)
{
    handle->SkinFactor = FIXP(value);
}

void RSEST_setSpecificHeat(const RSEST_Handle handle, const float_t value)
{
    handle->SpecificHeat = value;
}

void RSEST_setTempRfactor(RSEST_Handle handle, const float_t value)
{
    handle->deltaRfactor = FIXP30(value - 1.0f);
      handle->maxRfactor = FIXP_sat(handle->deltaRfactor + FIXP30(0.05f), FIXP30(0.99f), FIXP30(-0.99f));
}

void RSEST_setTuning_ON(RSEST_Handle handle, const float_t value)
{
	handle->flag_enableTuning = (bool)value;
}

void RSEST_setTuningSync(RSEST_Handle handle, const float_t value)
{
	handle->flag_tuningSynchronize = (bool)value;
}

void RSEST_setUpdate_ON(RSEST_Handle handle, const bool value)
{
    handle->flag_enableUpdate = value;
}

