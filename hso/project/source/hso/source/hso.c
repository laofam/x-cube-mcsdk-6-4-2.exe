/* hso.c -- High Sensitivity Observer (reconstructed from the binary library) */

#include "hso.h"

#define HSO_TWOPI 6.2831853f
#define CCMRAM __attribute__((section(".ccmram")))

#define HSO_POLAR_PU(x, y, pAngle_pu, pMagnitude)     FIXP30_polar((x), (y), (pAngle_pu), (pMagnitude))
#define HSO_CosSinPU(angle_pu, pCosSinTh)            FIXP30_CosSinPU((angle_pu), (pCosSinTh))







static inline fixp30_t HSO_AngleWrap30NPb(const fixp30_t angle)
{

    fixp_t value = angle & 0x3FFFFFFF;


    if (value >= 0x20000000) value -= 0x40000000;

    return value;
}

void HSO_setParams(HSO_Handle handle, const HSO_Params *pParams)
{
    HSO_Obj *obj = (HSO_Obj *)handle;


             obj->isrTime_s = pParams->isrTime_s;
      obj->FullScaleFreq_Hz = pParams->FullScaleFreq_Hz;
    obj->FullScaleVoltage_V = pParams->FullScaleVoltage_V;


    obj->K_rad_per_isr_to_freq = 1.0f / (pParams->isrTime_s * HSO_TWOPI);
    obj->K_freq_to_rad_per_isr = pParams->isrTime_s * HSO_TWOPI;

            obj->FluxRef_Wb = FIXP30(pParams->Flux_Wb);
    HSO_setCrossOver_Hz(handle, pParams->CrossOver_Hz);
    obj->Koffset = FIXP30(0.05f); /* original value 0x03333334 */
       obj->flag_TrackAngle = true;
                 obj->TsFSV = FIXP30(pParams->isrTime_s * pParams->FullScaleVoltage_V);

             obj->Flux_ab.A = obj->FluxRef_Wb;
    obj->Flux_ab.B = 0;

    obj->FluxRef_ab_Wb.A = obj->FluxRef_Wb;
    obj->FluxRef_ab_Wb.B = 0;

            obj->SpeedPoleTs = FIXP30(pParams->isrTime_s * pParams->speedPole_rps);
    obj->LPfiltcompPoleTs = obj->SpeedPoleTs;
            obj->FsperFSfreq = FIXP24(1.0f / (pParams->isrTime_s * pParams->FullScaleFreq_Hz));
     obj->CheckDirFilt_radps = FIXP30(pParams->isrTime_s * pParams->CheckDirBW_Hz * HSO_TWOPI);

    obj->flag_FilterAdaptive = pParams->flag_FilterAdaptive;
    HSO_setMaxCrossOver_Hz(obj, pParams->Filter_adapt_fmax_Hz);
    HSO_setMinCrossOver_Hz(obj, pParams->Filter_adapt_fmin_Hz);

    HSO_setObserverRatio(handle, 0.5f);


	HSO_setEoffsetThreshold_Hz(handle, 10.0f);
	HSO_resetOffsetLimit(handle);
	obj->flag_EnableOffsetUpdate = true;

}







CCMRAM
void HSO_run(HSO_Handle handle, Voltages_Uab_t *pEmf_ab, const fixp30_t Correction)
{
    HSO_Obj *obj = (HSO_Obj *)handle;

    fixp30_t theta_previous_pu = obj->theta_pu;


    fixp30_t eps_corr     = FIXP_MPY_64(Correction, (fixp24_t)(HSO_TWOPI * 16777216.0f), 24);
    fixp30_t speedCorr_pu = FIXP_MPY_64(obj->FsperFSfreq, Correction, 24);


    {
        Voltages_Uab_t Emf_ab;
        Emf_ab.A = (pEmf_ab->A + obj->Emf_ab_prev.A) >> 1;
        Emf_ab.B = (pEmf_ab->B + obj->Emf_ab_prev.B) >> 1;



        obj->dither = (obj->dither + 1) & 1;

          fixp30_t DfluxA = FIXP_MPY(obj->FluxRef_ab_Wb.A - obj->Flux_ab.A, obj->WcrossTs, 30);
          fixp30_t DfluxB = FIXP_MPY(obj->FluxRef_ab_Wb.B - obj->Flux_ab.B, obj->WcrossTs, 30);



        if (obj->Koffset != 0)
        {
         if (((FIXP30_abs(obj->speedLP_pu)) > obj->EoffsetThresholdHz_pu) && (obj->flag_EnableOffsetUpdate))
            {
    obj->E_offset_ab.A += FIXP30_mpy(DfluxA, obj->Koffset) + obj->dither;
    obj->E_offset_ab.B += FIXP30_mpy(DfluxB, obj->Koffset) + obj->dither;
            }
        }
        else
        {
            obj->E_offset_ab.A = obj->E_offset_ab.B = 0;
        }

  fixp30_t limit = obj->E_offset_Limit;
  obj->E_offset_ab.A = FIXP_sat(obj->E_offset_ab.A, limit, -limit);
  obj->E_offset_ab.B = FIXP_sat(obj->E_offset_ab.B, limit, -limit);

    fixp30_t fluxIncrA = obj->dither + FIXP_MPY(obj->E_offset_ab.A + Emf_ab.A, obj->TsFSV, 30) + FIXP_MPY(-obj->Flux_ab.B, eps_corr, 30);
    fixp30_t fluxIncrB = obj->dither + FIXP_MPY(obj->E_offset_ab.B + Emf_ab.B, obj->TsFSV, 30) + FIXP_MPY(obj->Flux_ab.A, eps_corr, 30);
        obj->Flux_ab.A += fluxIncrA + DfluxA;
        obj->Flux_ab.B += fluxIncrB + DfluxB;
    }

    if (obj->flag_TrackAngle)
    {

     HSO_POLAR_PU(obj->Flux_ab.A, obj->Flux_ab.B, &obj->theta_pu, &obj->FluxAmpl_Wb);
    }

    HSO_CosSinPU(obj->theta_pu, &obj->CosSinTh);


    obj->FluxRef_ab_Wb.A = FIXP30_mpy(obj->CosSinTh.cos, obj->FluxRef_Wb);
    obj->FluxRef_ab_Wb.B = FIXP30_mpy(obj->CosSinTh.sin, obj->FluxRef_Wb);


     obj->Delta_theta_pu = FIXP_MPY_64(HSO_AngleWrap30NPb(obj->theta_pu - theta_previous_pu), obj->FsperFSfreq, 24);
        obj->speedLP_pu += FIXP30_mpy(obj->Delta_theta_pu - obj->speedLP_pu, obj->LPfiltcompPoleTs) + obj->dither;


    fixp30_t speedEq_pu = obj->Delta_theta_pu - speedCorr_pu;
      obj->speedEqLP_pu += FIXP30_mpy(-obj->speedEqLP_pu + speedEq_pu, obj->SpeedPoleTs) + obj->dither;


    obj->DiffSpeedLP_pu += FIXP30_mpy(speedCorr_pu -obj->DiffSpeedLP_pu, obj->CheckDirFilt_radps) + obj->dither;
    obj->CheckDir = FIXP_abs(obj->DiffSpeedLP_pu);


    if (obj->flag_FilterAdaptive)
    {

        fixp30_t speedFrac = FIXP30_mpy(FIXP_abs(obj->speedLP_pu), obj->speed_pu_to_WTs);
        obj->WcrossTs = FIXP_sat(speedFrac, obj->Filter_adapt_WmaxTs, obj->Filter_adapt_WminTs);
    }

     obj->Emf_ab_prev.A = pEmf_ab->A; obj->Emf_ab_prev.B = pEmf_ab->B;


}







CCMRAM
void HSO_adjustAngle_pu(HSO_Handle handle, const fixp30_t rotation_pu)
{
    HSO_Obj *obj = (HSO_Obj *)handle;

    obj->theta_pu = (obj->theta_pu + rotation_pu) & 0x3FFFFFFF;
    HSO_CosSinPU(obj->theta_pu, &obj->CosSinTh);
    obj->Flux_ab.A = FIXP30_mpy(obj->FluxRef_Wb, obj->CosSinTh.cos);
    obj->Flux_ab.B = FIXP30_mpy(obj->CosSinTh.sin, obj->FluxRef_Wb);
    obj->DiffSpeedLP_pu = 0;
}

void HSO_clear(HSO_Handle handle)
{
    HSO_Obj *obj = (HSO_Obj *)handle;


 obj->Flux_ab.A = 0;
 obj->Flux_ab.B = 0;


 if (obj->flag_FilterAdaptive)
    {
  obj->WcrossTs = obj->Filter_adapt_WmaxTs;
    }
}

void HSO_flip_angle(HSO_Handle handle)
{
    HSO_adjustAngle_pu(handle, (fixp30_t)0x20000000);
}







CCMRAM
fixp30_t HSO_getAngle_pu(const HSO_Handle handle)
{
    return handle->theta_pu;
}







CCMRAM
fixp30_t HSO_getCheckDir(const HSO_Handle handle)
{
    return handle->CheckDir;
}







CCMRAM
void HSO_getCosSinTh_ab(const HSO_Handle handle, FIXP_CosSin_t *pCosSinTh)
{
    pCosSinTh->cos = handle->CosSinTh.cos; pCosSinTh->sin = handle->CosSinTh.sin;

}

FIXP_CosSin_t HSO_getCosSin(const HSO_Handle handle)
{
    return handle->CosSinTh;
}

float_t HSO_getCrossOver_Hz(const HSO_Handle handle)
{
 return FIXP30_toF(handle->WcrossTs) * handle->K_rad_per_isr_to_freq;
}

fixp30_t HSO_getDelta_theta_pu(const HSO_Handle handle)
{
    return handle->Delta_theta_pu;
}







CCMRAM
fixp30_t HSO_getEmfSpeed_pu(const HSO_Handle handle)
{
    return handle->speedEqLP_pu;
}

float_t HSO_getEoffsetThreshold_Hz(const HSO_Handle handle)
{
 return FIXP30_toF(handle->EoffsetThresholdHz_pu) * handle->FullScaleFreq_Hz;
}

bool HSO_getFlag_EnableOffsetUpdate(const HSO_Handle handle)
{
 return handle->flag_EnableOffsetUpdate;
}

bool HSO_getFlag_FilterAdaptive(const HSO_Handle handle)
{
 return handle->flag_FilterAdaptive;
}

Vector_ab_t HSO_getFlux_ab_Wb(const HSO_Handle handle)
{
    return handle->Flux_ab;
}







CCMRAM
fixp30_t HSO_getFluxAmpl_Wb(const HSO_Handle handle)
{
    return handle->FluxAmpl_Wb;
}

fixp30_t HSO_getFluxRef_Wb(const HSO_Handle handle)
{
 return handle->FluxRef_Wb;
}

fixp30_t HSO_getKoffset(const HSO_Handle handle)
{
    return handle->Koffset;
}

float_t HSO_getLPfiltcompPole_rps(const HSO_Handle handle)
{
    return FIXP30_toF(handle->LPfiltcompPoleTs) / handle->isrTime_s;
}

fixp30_t HSO_getOffsetLimit(const HSO_Handle handle)
{
 return handle->E_offset_Limit;
}

Vector_ab_t HSO_getOffset_ab_pu(const HSO_Handle handle)
{
    return handle->E_offset_ab;
}

float_t HSO_getMaxCrossOver_Hz(const HSO_Handle handle)
{
 return FIXP30_toF(handle->Filter_adapt_WmaxTs) * handle->K_rad_per_isr_to_freq;
}

float_t HSO_getMinCrossOver_Hz(const HSO_Handle handle)
{
 return FIXP30_toF(handle->Filter_adapt_WminTs) * handle->K_rad_per_isr_to_freq;
}

fixp30_t HSO_getMinCrossOver_pu(const HSO_Handle handle)
{
 return handle->Filter_adapt_WminTs;
}







CCMRAM
fixp30_t HSO_getSpeedLP_pu(const HSO_Handle handle)
{
    return handle->speedLP_pu;
}

float_t HSO_getSpeedPole_rps(const HSO_Handle handle)
{
 return FIXP30_toF(handle->SpeedPoleTs) / handle->isrTime_s;
}

void HSO_resetOffsetLimit(HSO_Handle handle)
{
	HSO_setOffsetLimit(handle, FIXP30(FIXP30_toF(handle->FluxRef_Wb) * 0.25f * HSO_TWOPI * 5.0f / handle->FullScaleVoltage_V));
}







CCMRAM
void HSO_setAngle_pu(HSO_Handle handle, const fixp30_t theta)
{
    handle->theta_pu = theta;
}

void HSO_setCrossOver_Hz(HSO_Handle handle, const float_t CrossOver_Hz)
{
 handle->WcrossTs = FIXP30(handle->K_freq_to_rad_per_isr * CrossOver_Hz);
}

void HSO_setCrossOver_pu(HSO_Handle handle, const fixp30_t CrossOver_pu)
{
     handle->WcrossTs = CrossOver_pu;
}

void HSO_setEoffsetThreshold_Hz(HSO_Handle handle, const float_t value)
{
 handle->EoffsetThresholdHz_pu = FIXP30(value / handle->FullScaleFreq_Hz);
}

void HSO_setFlag_EnableOffsetUpdate(HSO_Handle handle, const bool value)
{
 handle->flag_EnableOffsetUpdate = value;
}

void HSO_setFlag_FilterAdaptive(HSO_Handle handle, const bool value)
{
 handle->flag_FilterAdaptive = value;
}







CCMRAM
void HSO_setFlag_TrackAngle(HSO_Handle handle, const bool value)
{
    handle->flag_TrackAngle = value;
}

void HSO_setFluxPolar_pu(HSO_Handle handle, const fixp30_t angle_pu, const fixp30_t magn_pu)
{
    HSO_Obj *obj = (HSO_Obj *)handle;

    obj->theta_pu = angle_pu;
    HSO_CosSinPU(angle_pu, &obj->CosSinTh);
    obj->Flux_ab.A = FIXP30_mpy(obj->CosSinTh.cos, magn_pu);
    obj->Flux_ab.B = FIXP30_mpy(obj->CosSinTh.sin, magn_pu);
    obj->DiffSpeedLP_pu = 0;
}

void HSO_setFluxRef_ab_Wb(HSO_Handle handle, const Vector_ab_t *pFluxRef_ab_Wb)
{
 handle->FluxRef_ab_Wb = *pFluxRef_ab_Wb;
}

void HSO_setFluxRef_Wb(HSO_Handle handle, const fixp30_t Flux_Wb)
{
       handle->FluxRef_Wb = Flux_Wb;
}

void HSO_setKoffset(HSO_Handle handle, const fixp30_t value)
{
    handle->Koffset = value;
}

void HSO_setLPfiltcompPole_rps(HSO_Handle handle, const float_t value)
{
    handle->LPfiltcompPoleTs = FIXP30(handle->isrTime_s * value);
}

void HSO_setMaxCrossOver_Hz(HSO_Handle handle, const float_t value)
{
 handle->Filter_adapt_WmaxTs = FIXP30(handle->K_freq_to_rad_per_isr * value);
}

void HSO_setMinCrossOver_Hz(HSO_Handle handle, const float_t value)
{
 handle->Filter_adapt_WminTs = FIXP30(handle->K_freq_to_rad_per_isr * value);
}

void HSO_setMinCrossOver_pu(HSO_Handle handle, const fixp30_t value)
{
 handle->Filter_adapt_WminTs = value;
}

void HSO_setObserverRatio(HSO_Handle handle, const float_t value)
{
 handle->speed_pu_to_WTs = FIXP30(handle->isrTime_s * (handle->FullScaleFreq_Hz * value * HSO_TWOPI));
}

void HSO_setOffsetLimit(HSO_Handle handle, const fixp30_t value)
{
 handle->E_offset_Limit = value;
}

void HSO_setSpeedPole_rps(HSO_Handle handle, const float_t value)
{
 handle->SpeedPoleTs = FIXP30(handle->isrTime_s * value);
}
