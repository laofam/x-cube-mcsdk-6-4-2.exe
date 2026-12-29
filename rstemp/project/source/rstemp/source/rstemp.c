#define FIXP_PRECISION_FLOAT /* the original uses float (not long double) constants in the FIXP macros */

#include "rstemp.h"
#include <string.h> /* memset */


















RSTEMP_Handle RSTEMP_init(void *pMemory, const size_t size)
{
	RSTEMP_Handle handle = NULL;

    if (size >= sizeof(RSTEMP_Obj))
		{
			handle = (RSTEMP_Handle)pMemory;

        memset(pMemory, 0, size);
		}
    return handle;
}

void RSTEMP_setParams(RSTEMP_Handle handle, const RSTEMP_Params *pParams)
{
	RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;

    obj->Ts = 1.0f / pParams->F_interrupt_Hz;
    obj->Tbackground = 1.0f / pParams->F_background_Hz;
    obj->FullScaleVoltage_V = pParams->FullScaleVoltage_V;
    obj->FullScaleCurrent_A = pParams->FullScaleCurrent_A;
    obj->FullScaleFreq_Hz = pParams->FullScaleFreq_Hz;
    obj->MotorMaxCurrent_A = pParams->MotorMaxCurrent_A;
     obj->FullScaleImpedance_OHM = pParams->FullScaleVoltage_V / pParams->FullScaleCurrent_A;
    obj->FullScaleAdmittance_MHO = pParams->FullScaleCurrent_A / pParams->FullScaleVoltage_V;

    obj->preactive_delay = (uint32_t) (0.8f * pParams->F_background_Hz);

    obj->LPshift = 5;

    obj->TempRated_C = pParams->RatedCelcius;
    RSTEMP_setRsRatedOhm(handle, pParams->RsRatedOhm);
    obj->Rs_ohm = pParams->RsRatedOhm;
    RSTEMP_setBandwidth(handle, 4.0f);
    obj->DutyMax = FIXP30(pParams->MotorMaxCurrent_A * pParams->RsRatedOhm / pParams->FullScaleVoltage_V / 2.0f + 0.01f);

    obj->LowFreqLim = FIXP30(100.0f / pParams->FullScaleFreq_Hz);
     obj->HiFreqLim = FIXP30(200.0f / pParams->FullScaleFreq_Hz);
    handle->LimRamp = FIXP20_div(FIXP30(1.0f), handle->HiFreqLim - handle->LowFreqLim);

	obj->Kp_mag = FIXP(0.02f);
    obj->Kp_duty = FIXP(5.0f);
    obj->Wi_magts = obj->WsettleTbg;
    obj->Fe_direction_threshold_pu = FIXP30(0.25f / pParams->FullScaleFreq_Hz);
    obj->FeWLPTbg = FIXP30(obj->Tbackground * (2.0f * 3.1415927f * 5.0f));

     obj->GainLimHi = FIXP(3.0f);
	obj->GainLimLow = FIXP(0.5f);
     obj->DutyLimHi = obj->DutyMax;
    obj->DutyLimLow = FIXP(0.0f);

    obj->flag_AutoTrqRipple = true; obj->flag_AmplitudeControl_ON = true;

}

void RSTEMP_run(RSTEMP_Handle handle, const Vector_ab_t *pUab, const Currents_Iab_t *pIab, const FIXP_CosSin_t *pCossinPark, const fixp30_t freq_pu)
{
	RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;

    obj->dither = (obj->dither + 1) & 1;


     switch (obj->inject_direction)
	{
		case RSTEMP_DIRECTION_Forwards:
      obj->angleXY += obj->angle_delta_abs_pu;
			break;

		case RSTEMP_DIRECTION_Reverse:
      obj->angleXY -= obj->angle_delta_abs_pu;
			break;
	}
  FIXP30_CosSinPU(obj->angleXY, &obj->cossinLF);


    fixp30_t cosLF = obj->cossinLF.cos;
    fixp30_t sinLF = obj->cossinLF.sin;


    obj->Freq_pu += (freq_pu - obj->Freq_pu) >> obj->LPshift;

    if (obj->flag_CalcFilters)
    {

        obj->IxyLP_pu.X += FIXP30_mpy (FIXP30_mpy (cosLF, pIab->A) + FIXP30_mpy (pIab->B, sinLF) - obj->IxyLP_pu.X, obj->WTs) + obj->dither;
        obj->IxyLP_pu.Y += FIXP30_mpy (FIXP30_mpy (pIab->A,-sinLF) + FIXP30_mpy (pIab->B, cosLF) - obj->IxyLP_pu.Y, obj->WTs) + obj->dither;
        obj->UxyLP_pu.X += FIXP30_mpy (FIXP30_mpy (pUab->A, cosLF) + FIXP30_mpy (pUab->B, sinLF) - obj->UxyLP_pu.X, obj->WTs) + obj->dither;
        obj->UxyLP_pu.Y += FIXP30_mpy (FIXP30_mpy (pUab->A,-sinLF) + FIXP30_mpy (pUab->B, cosLF) - obj->UxyLP_pu.Y, obj->WTs) + obj->dither;


        obj->IxyLP2_pu.X += FIXP30_mpy(obj->IxyLP_pu.X - obj->IxyLP2_pu.X, obj->WTs) + obj->dither;
        obj->IxyLP2_pu.Y += FIXP30_mpy(obj->IxyLP_pu.Y - obj->IxyLP2_pu.Y, obj->WTs) + obj->dither;
        obj->UxyLP2_pu.X += FIXP30_mpy(obj->UxyLP_pu.X - obj->UxyLP2_pu.X, obj->WTs) + obj->dither;
        obj->UxyLP2_pu.Y += FIXP30_mpy(obj->UxyLP_pu.Y - obj->UxyLP2_pu.Y, obj->WTs) + obj->dither;

	}
     fixp30_t cosP = pCossinPark->cos;
	fixp30_t sinP = pCossinPark->sin;


    fixp30_t cosD = FIXP30_mpy (cosLF, cosP) - FIXP30_mpy (sinLF, -sinP);
    fixp30_t sinD = FIXP30_mpy (cosLF,-sinP) + FIXP30_mpy (sinLF, cosP);


	obj->IdqTotRef.D = FIXP30_mpy(cosD, obj->iLFrefD_pu);
	obj->IdqTotRef.Q = FIXP30_mpy(sinD, obj->iLFrefQ_pu);
}

void RSTEMP_runBackground(RSTEMP_Handle handle, const float_t active_Rs_ohm, const bool flag_OKtoGo)
{
	RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;

    obj->flag_OKtoGo = flag_OKtoGo;
     obj->Rs_now_ohm = active_Rs_ohm;

	if (!flag_OKtoGo)
	{


  obj->iLFref_pu = 0;


  obj->flag_updateEnable = false;
	obj->flag_CalcFilters = false;


  obj->state = RSTEMP_STATE_Idle;
	}

    RSTEMP_updateState(handle);

    obj->ditherBG = (obj->ditherBG + 1) & 1;
    obj->FeLP_pu += FIXP30_mpy(obj->Freq_pu - obj->FeLP_pu, obj->FeWLPTbg);







    RSTEMP_updateInjectionDirection(handle);










    if (obj->flag_AutoTrqRipple)
	{

        fixp_t FreqAbs = FIXP_abs(obj->Freq_pu);
        if (FreqAbs > obj->HiFreqLim)
	{
	obj->G = 0;
	}
	else
	{
            if (FreqAbs > obj->LowFreqLim)
	{
                obj->G = FIXP30(1.0f) - FIXP20_mpy(FreqAbs - obj->LowFreqLim, obj->LimRamp);
	}
	else
	{
	obj->G = FIXP30(1.0f);
	}
	}
	}
    obj->OneMinusG = FIXP30(1.0f) - (obj->G);

	float_t Rs_ohm;

	if (obj->flag_updateEnable)
	{

  Rs_ohm = FIXP_toF((obj->Rs_estimLP_pu)) * obj->FullScaleImpedance_OHM;







	} else Rs_ohm = active_Rs_ohm;
    if (Rs_ohm < 0.5f * obj->Rs_rated_ohm)
	Rs_ohm = 0.5f * obj->Rs_rated_ohm;


    if (Rs_ohm > 2.0f * obj->Rs_rated_ohm)
	Rs_ohm = 2.0f * obj->Rs_rated_ohm;



    obj->Rs_ohm = Rs_ohm;


    obj->TempCelcius = (obj->Rs_ohm - obj->Rs_rated_ohm) / (obj->Rs_rated_ohm * 0.0038600000f) + obj->TempRated_C;
    obj->TempCelcius_pu = FIXP20(obj->TempCelcius);


    fixp30_t G_iLFref = FIXP30_mpy(obj->G, obj->iLFref_pu);
     obj->iLFrefD_pu = FIXP_mpy(obj->iLFref_pu + G_iLFref, obj->GainMag);
     obj->iLFrefQ_pu = FIXP_mpy(obj->iLFref_pu - G_iLFref, obj->GainMag);



    obj->iLFmag_pu = FIXP30_mag(obj->IxyLP2_pu.X, obj->IxyLP2_pu.Y);

    obj->uLFpu_X = FIXP30_toF(obj->UxyLP2_pu.X);
    obj->uLFpu_Y = FIXP30_toF(obj->UxyLP2_pu.Y);
    obj->iLFpu_X = FIXP30_toF(obj->IxyLP2_pu.X);
    obj->iLFpu_Y = FIXP30_toF(obj->IxyLP2_pu.Y);

    if (obj->flag_CalcFilters)
	{


         fixp30_t errorMag = obj->iLFref_pu;


	fixp30_t Limit = errorMag;
              errorMag = FIXP_sat(errorMag - obj->iLFmag_pu, Limit, -Limit);



         obj->ErrRelmag_pu = FIXP_mpy(errorMag, obj->oneoverIref);
	obj->ErrMag_pu = errorMag;
        if (obj->flag_AmplitudeControl_ON)
	{

            obj->Wi = FIXP30_toFIXP(obj->Wi_magts);
            if (obj->Wi != 0)
	{
                obj->IntRelMag_pu += FIXP24_mpy(obj->Wi, obj->ErrRelmag_pu) + obj->ditherBG;
	}
	else
	{
	obj->IntRelMag_pu = 0;
	}
            obj->IntRelMag_pu = FIXP_sat(obj->IntRelMag_pu, FIXP30(0.99f), 0);

            obj->PIRelmag_pu = obj->ErrRelmag_pu + obj->IntRelMag_pu;



             fixp_t Kpg = FIXP30_mpy(obj->Kp_mag, obj->G);
            fixp_t Gain = FIXP(1.0f) + FIXP15_mpy(Kpg, obj->PIRelmag_pu);



               fixp_t Kpd = FIXP30_mpy(obj->Kp_duty, obj->OneMinusG);
	fixp30_t PIRabs_pu = FIXP30_mpy(obj->iLFref_pu, obj->PIRelmag_pu);
            fixp30_t Duty = FIXP15_mpy(Kpd, PIRabs_pu);



             if ((Gain > obj->GainLimHi) || (Duty > obj->DutyLimHi))
	{
                obj->IntRelMag_pu -= obj->IntRelMag_pu >> 5;
	}
             if ((Gain < obj->GainLimLow) || (Duty < obj->DutyLimLow))
	{
                obj->IntRelMag_pu += obj->IntRelMag_pu >> 5;
	}
             obj->GainMag = FIXP_sat(Gain, obj->GainLimHi, obj->GainLimLow);
            obj->LFxyDuty.X = FIXP_sat(Duty, obj->DutyLimHi, obj->DutyLimLow);
	obj->LFxyDuty.Y = 0;
	}
	else
	{
	obj->IntRelMag_pu = 0;
	obj->GainMag = FIXP(1.0f);
	obj->LFxyDuty.X = 0;
	obj->LFxyDuty.Y = 0;
	}
	}
	else
	{
	obj->IntRelMag_pu = 0;
	obj->GainMag = FIXP(1.0f);
	obj->LFxyDuty.X = 0;
	obj->LFxyDuty.Y = 0;
	}

    fixp30_t cosLF = obj->cossinLF.cos;
	fixp30_t sinLF = obj->cossinLF.sin;

    fixp30_t dutyA = FIXP30_mpy(obj->LFxyDuty.X, cosLF);
    fixp30_t dutyB = FIXP30_mpy(obj->LFxyDuty.X, sinLF);

    obj->LFabDuty.A = FIXP_sat(dutyA, obj->DutyMax, -obj->DutyMax);
    obj->LFabDuty.B = FIXP_sat(dutyB, obj->DutyMax, -obj->DutyMax);


    if (obj->flag_CalcFilters)
	{

    float_t isquared_pu = obj->iLFpu_X * obj->iLFpu_X + obj->iLFpu_Y*obj->iLFpu_Y;
        float_t RsOhm_estim_pu = (obj->uLFpu_X * obj->iLFpu_X + obj->uLFpu_Y*obj->iLFpu_Y) / isquared_pu;
      float_t Ls_estim_pu = (obj->uLFpu_Y * obj->iLFpu_X - obj->uLFpu_X * obj->iLFpu_Y) / isquared_pu;

        obj->Rs_estim_Ohm = obj->FullScaleImpedance_OHM * RsOhm_estim_pu;
        obj->Rs_estim_pu = FIXP(RsOhm_estim_pu);
        obj->Rs_estimLP_pu += FIXP30_mpy(obj->Rs_estim_pu - obj->Rs_estimLP_pu, obj->WpostTbg) + obj->ditherBG;

     switch (obj->inject_direction)
	{
	case RSTEMP_DIRECTION_Forwards:
     obj->Ls_estim_H = (Ls_estim_pu * obj->FullScaleImpedance_OHM) / (obj->freqXY_Hz * 6.2831855f);
	break;

	case RSTEMP_DIRECTION_Reverse:
     obj->Ls_estim_H = (Ls_estim_pu * obj->FullScaleImpedance_OHM) / (obj->freqXY_Hz * -6.2831855f);
	break;
	}
          obj->Ls_estim_fixp_H = FIXP30(obj->Ls_estim_H);
	}
	else
	{
        obj->Rs_estim_Ohm = obj->Rs_rated_ohm;
        obj->Rs_estim_pu = FIXP(obj->Rs_rated_ohm * obj->FullScaleAdmittance_MHO);
        obj->Rs_estimLP_pu = obj->Rs_estim_pu;




}
}

inline void RSTEMP_updateInjectionDirection(RSTEMP_Handle handle)
{
    RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;

    fixp30_t Fe_threshold_pu = obj->Fe_direction_threshold_pu;




    switch (obj->inject_direction)
    {
        case RSTEMP_DIRECTION_Forwards:
        {
   bool motor_rotating_positive_with_hysteresis = (obj->FeLP_pu > Fe_threshold_pu);
    if (motor_rotating_positive_with_hysteresis)
            obj->inject_direction = RSTEMP_DIRECTION_Reverse;
        }
        break;

        case RSTEMP_DIRECTION_Reverse: {
   bool motor_rotating_negative_with_hysteresis = (obj->FeLP_pu < -Fe_threshold_pu);
    if (motor_rotating_negative_with_hysteresis)
            obj->inject_direction = RSTEMP_DIRECTION_Forwards;
        }
    }
}

inline void RSTEMP_setFilterStates(const RSTEMP_Handle handle, bool running)
{
    RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;

    if (running)
    {
        obj->IxyLP_pu.X = obj->iLFref_pu;
        obj->UxyLP_pu.X = FIXP30(obj->Rs_ohm * obj->iLFref_A / obj->FullScaleVoltage_V);
    }
    else
    {
        obj->IxyLP_pu.X = 0;
        obj->UxyLP_pu.X = 0;
    }
    obj->IxyLP_pu.Y = 0;
    obj->UxyLP_pu.Y = 0;
    obj->IxyLP2_pu.X = obj->IxyLP_pu.X;
    obj->IxyLP2_pu.Y = 0;
    obj->UxyLP2_pu.X = obj->UxyLP_pu.X;
    obj->UxyLP2_pu.Y = 0;
}



float_t RSTEMP_getBandwidth(const RSTEMP_Handle handle)
{
 return handle->Bandwidth;
}

bool RSTEMP_getFlagEnable(const RSTEMP_Handle handle)
{
 return handle->flag_enable;
}

bool RSTEMP_getFlagUpdateEnable(const RSTEMP_Handle handle)
{
 return handle->flag_updateEnable;
}

float_t RSTEMP_getFreqXY_Hz(const RSTEMP_Handle handle)
{
 return handle->freqXY_Hz;
}

float_t RSTEMP_getIref_A(const RSTEMP_Handle handle)
{
    return handle->iLFref_A;
}

float RSTEMP_getRsOhm(const RSTEMP_Handle handle)
{
    return handle->Rs_ohm;
}

RSTEMP_State_e RSTEMP_getState(const RSTEMP_Handle handle)
{
 return handle->state;
}

float_t RSTEMP_getTempCelcius(const RSTEMP_Handle handle)
{
    return handle->TempCelcius;
}

fixp20_t RSTEMP_getTempCelcius_pu(const RSTEMP_Handle handle)
{
    return handle->TempCelcius_pu;
}

Vector_ab_t RSTEMP_getLFabDuty(const RSTEMP_Handle handle)
{
    return handle->LFabDuty;
}

Vector_dq_t RSTEMP_getIdqLFref(const RSTEMP_Handle handle)
{
    return handle->IdqTotRef;
}



inline void RSTEMP_setBandwidth(RSTEMP_Handle handle, const float_t value)
{
    handle->Bandwidth = value;
    handle->WTs0 = FIXP30(handle->Ts * value);
     handle->WTs = handle->WTs0;
    handle->WpostTbg0 = FIXP30(2.0f * value * handle->Tbackground);
    handle->WsettleTbg = FIXP30(0.5f * value * handle->Tbackground);



}

void RSTEMP_setFlagEnable(RSTEMP_Handle handle, const bool value)
{
 handle->flag_enable = value;
}

void RSTEMP_setFreqXY_Hz(RSTEMP_Handle handle, const float_t value)
{
 float_t freq_Hz = fabsf(value);
    handle->freqXY_Hz = freq_Hz;
    handle->angle_delta_abs_pu = FIXP30(freq_Hz * handle->Ts);



}

inline void RSTEMP_setIref_A(RSTEMP_Handle handle, const float_t value)
{
 float_t I_ref_A = fabsf(value);
    handle->iLFref_A = I_ref_A;
    handle->iLFref_pu = FIXP30(I_ref_A / handle->FullScaleCurrent_A);
    handle->oneoverIref = FIXP15(handle->FullScaleCurrent_A / I_ref_A);
    RSTEMP_setFilterStates(handle, true);



}

inline void RSTEMP_setRsRatedOhm(RSTEMP_Handle handle, const float_t value)
{
 handle->Rs_rated_ohm = value;
 handle->oneoverRs_rated_Mho = 1.0f / value;
}

void RSTEMP_updateState(RSTEMP_Handle handle)
{
	RSTEMP_Obj *obj = (RSTEMP_Obj *)handle;
    RSTEMP_State_e state = obj->state;

    bool flag_enable = obj->flag_enable;

    if (!obj->flag_OKtoGo)
	{
	flag_enable = false;
	}


 switch (state)
 {

    case RSTEMP_STATE_Idle:
    {
   obj->flag_updateEnable = false;
	obj->flag_CalcFilters = false;

   if (flag_enable)
     {

    RSTEMP_updateInjectionDirection(handle);


    RSTEMP_setIref_A(handle, obj->iLFref_A);


    RSTEMP_setFilterStates(handle, false);
    obj->SettleFactor = FIXP(10.0f);
    obj->flag_CalcFilters = true;

    obj->state = RSTEMP_STATE_Starting;
     }
     else
     {

    obj->Rs_ohm = obj->Rs_now_ohm;


    obj->iLFref_pu = 0;
     }

       break;
     }

    case RSTEMP_STATE_Starting:
   if (!flag_enable)
     {
obj->state = RSTEMP_STATE_Idle;
     }
     else
     {
   if (obj->SettleFactor > FIXP(1.1f))
     {
    obj->SettleFactor += FIXP30_mpy(FIXP(1.0f) - obj->SettleFactor, obj->WsettleTbg);
     }
     else
     {
    obj->SettleFactor = FIXP(1.0f);
     if (obj->iLFmag_pu > FIXP30(0.0005f));                    if (obj->iLFmag_pu > FIXP30(0.0005f) & obj->iLFmag_pu > obj->iLFref_pu >> 1)
     {

     obj->Rs_estimLP_pu = obj->Rs_estim_pu;


     obj->state = RSTEMP_STATE_PreActive;
     obj->preactive_countdown = obj->preactive_delay;
     }
     }
   obj->WTs = FIXP_mpy(obj->SettleFactor, obj->WTs0);
   obj->WpostTbg = FIXP_mpy(obj->WpostTbg0, obj->SettleFactor);
   return; }
       break;
    case RSTEMP_STATE_PreActive:
   if (!flag_enable)
     {
obj->state = RSTEMP_STATE_Idle;
     }
     else {
   if (obj->preactive_countdown == 0)
     {

    obj->flag_updateEnable = true;

    obj->state = RSTEMP_STATE_Active;
     }
     else
     {
    obj->preactive_countdown--;
     }
     }
       break;
    case RSTEMP_STATE_Active:
   if (!flag_enable)
     {
obj->state = RSTEMP_STATE_Idle;
     }
     else
     {
   RSTEMP_updateInjectionDirection(handle);
     }
       break;



















 }

}






