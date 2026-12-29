/* impedcorr.c -- impedance correction / back-EMF reconstruction (reconstructed from libImpedCorr.lib) */

#include "impedcorr.h"
#include <string.h> /* memset */

#define CCMRAM __attribute__((section(".ccmram")))

/* lines 8..18 of the original file hold no compiled code (comments or blank lines) */










IMPEDCORR_Handle IMPEDCORR_init(void *pMemory, const size_t size)
{
	IMPEDCORR_Handle pHandle = NULL;

 if (size >= sizeof(IMPEDCORR_Obj))
     {

  pHandle = (IMPEDCORR_Handle)pMemory;
  memset(pMemory, 0, size);

     }
 return pHandle;
}

void IMPEDCORR_setParams(IMPEDCORR_Handle pHandle, const IMPEDCORR_Params *pParams)
{

	pHandle->cycleFreq_Hz = pParams->cycleFreq_Hz;
	pHandle->fullScaleFreq_Hz = pParams->fullScaleFreq_Hz;
	pHandle->fullScaleCurrent_A = pParams->fullScaleCurrent_A;
	pHandle->fullScaleVoltage_V = pParams->fullScaleVoltage_V;

	IMPEDCORR_setVoltageFilterPole_rps(pHandle, pParams->voltageFilterPole_rps);
	pHandle->KsampleDelay = FIXP30(pParams->KsampleDelay);


	pHandle->L_fullscale = pParams->fullScaleVoltage_V / pParams->fullScaleCurrent_A / pParams->voltageFilterPole_rps;


	pHandle->R_fullscale = pParams->fullScaleVoltage_V / pParams->fullScaleCurrent_A;
}









CCMRAM
Voltages_Uab_t IMPEDCORR_run(IMPEDCORR_Handle pHandle,
	const Currents_Iab_t* pIab_pu,
	const Voltages_Uab_t* pUab_pu,
	const fixp30_t Fe_pu
)
{
	Currents_Iab_t Iab = *pIab_pu;
	Voltages_Uab_t Uab = *pUab_pu;
	Voltages_Uab_t Uab_lp;
	Voltages_Uab_t EmfTemp_lp;
	Currents_Iab_t Iab_hp;
	Currents_Iab_t Itustin;

	fixp30_t voltagePole_Ts = pHandle->voltagePole_Ts;

  fixp30_t KdelayPrev = pHandle->KsampleDelay;
  fixp30_t KdelayNow = FIXP30(1.0f) - KdelayPrev;


	Uab_lp.A = FIXP30_mpy(Uab.A, KdelayNow) + FIXP30_mpy(pHandle->Uab_prev.A, KdelayPrev);
	Uab_lp.B = FIXP30_mpy(Uab.B, KdelayNow) + FIXP30_mpy(pHandle->Uab_prev.B, KdelayPrev);


	Itustin.A = (Iab.A + pHandle->Iab_prev.A) >> 1;
	Itustin.B = (Iab.B + pHandle->Iab_prev.B) >> 1;

	pHandle->Iab_lp.A += FIXP30_mpy(Itustin.A - pHandle->Iab_lp.A, voltagePole_Ts);
           Iab_hp.A = Iab.A - pHandle->Iab_lp.A;

	pHandle->Iab_lp.B += FIXP30_mpy(Itustin.B - pHandle->Iab_lp.B, voltagePole_Ts);
           Iab_hp.B = Iab.B - pHandle->Iab_lp.B;


	EmfTemp_lp.A = Uab_lp.A - FIXP_mpyFIXPscaled(Iab_hp.A, &pHandle->Ls_fps) - FIXP_mpyFIXPscaled(pHandle->Iab_lp.A, &pHandle->Rs_fps);
	EmfTemp_lp.B = Uab_lp.B - FIXP_mpyFIXPscaled(Iab_hp.B, &pHandle->Ls_fps) - FIXP_mpyFIXPscaled(pHandle->Iab_lp.B, &pHandle->Rs_fps);

	pHandle->Emf_lp = EmfTemp_lp;




	pHandle->Emf.A = EmfTemp_lp.A - FIXP24_mpy(FIXP_MPY((int64_t)Fe_pu << 2, EmfTemp_lp.B, 32), pHandle->voltagePole_timeconst);
	pHandle->Emf.B = EmfTemp_lp.B + FIXP24_mpy(FIXP_MPY((int64_t)Fe_pu << 2, EmfTemp_lp.A, 32), pHandle->voltagePole_timeconst);

	pHandle->Iab_prev = Iab;
	pHandle->Uab_prev = Uab;
	pHandle->Uab_lp = Uab_lp;

	return pHandle->Emf;
}




void IMPEDCORR_getEmf_ab_pu(const IMPEDCORR_Handle pHandle, Voltages_Uab_t *pEmf_ab)
{
	pEmf_ab->A = pHandle->Emf.A; pEmf_ab->B = pHandle->Emf.B;

}







CCMRAM
void IMPEDCORR_getEmf_ab_filt_pu(const IMPEDCORR_Handle pHandle, Voltages_Uab_t *pE_ab)
{
	pE_ab->A = pHandle->Emf_lp.A; pE_ab->B = pHandle->Emf_lp.B;

}







CCMRAM
Voltages_Uab_t IMPEDCORR_getEmf_ab_filt(const IMPEDCORR_Handle pHandle)
{
	return pHandle->Emf_lp;
}







CCMRAM
void IMPEDCORR_getIab_filt_pu(const IMPEDCORR_Handle pHandle, Currents_Iab_t *pIab_filt)
{
	pIab_filt->A = pHandle->Iab_lp.A; pIab_filt->B = pHandle->Iab_lp.B;

}







CCMRAM
Currents_Iab_t IMPEDCORR_getIab_filt(const IMPEDCORR_Handle pHandle)
{
	return pHandle->Iab_lp;
}

float_t IMPEDCORR_getKSampleDelay(const IMPEDCORR_Handle pHandle)
{
	return FIXP30_toF(pHandle->KsampleDelay);
}

float_t IMPEDCORR_getLs_si(const IMPEDCORR_Handle pHandle)
{
	return pHandle->L_actual;
}

FIXP_scaled_t IMPEDCORR_getRs_pu_fps(const IMPEDCORR_Handle pHandle)
{
	return pHandle->Rs_fps;
}

float_t IMPEDCORR_getRs_si(const IMPEDCORR_Handle pHandle)
{
	return pHandle->R_actual;
}

Voltages_Uab_t IMPEDCORR_getUab_filt(const IMPEDCORR_Handle pHandle)
{
	return pHandle->Uab_lp;
}

float_t IMPEDCORR_getVoltageFilterPole_rps(const IMPEDCORR_Handle pHandle)
{
	return pHandle->VoltageFilterPole_rps_actual;
}

void IMPEDCORR_setKSampleDelay(IMPEDCORR_Handle pHandle, const float_t value)
{
	pHandle->KsampleDelay = FIXP30(value);
}







CCMRAM
void IMPEDCORR_setLs(IMPEDCORR_Handle pHandle, const fixp_t Ls_pu, const fixpFmt_t fmt)
{
	pHandle->Ls_fps.value = Ls_pu;
	pHandle->Ls_fps.fixpFmt = fmt;
}







CCMRAM
void IMPEDCORR_setLs_si(IMPEDCORR_Handle pHandle, const float_t Ls_H)
{
	float_t Ls_pu = Ls_H / pHandle->L_fullscale;
	FIXPSCALED_floatToFIXPscaled(Ls_pu, &pHandle->Ls_fps);
	pHandle->L_actual = Ls_H;
}







CCMRAM
void IMPEDCORR_setRs(IMPEDCORR_Handle pHandle, const fixp_t Rs_pu, const fixpFmt_t fmt)
{
	pHandle->Rs_fps.value = Rs_pu;
	pHandle->Rs_fps.fixpFmt = fmt;
}







CCMRAM
void IMPEDCORR_setRs_si(IMPEDCORR_Handle pHandle, const float_t Rs_Ohm)
{
	float_t Rs_pu = Rs_Ohm / pHandle->R_fullscale;
	FIXPSCALED_floatToFIXPscaled(Rs_pu, &pHandle->Rs_fps);
	pHandle->R_actual = Rs_Ohm;
}

inline void IMPEDCORR_setVoltageFilterPole_rps(IMPEDCORR_Handle pHandle, const float_t voltageFilterPole_rps)
{
 if (voltageFilterPole_rps <= 0)
         return;
 pHandle->VoltageFilterPole_rps_actual = voltageFilterPole_rps;

 float_t wxh = voltageFilterPole_rps / pHandle->cycleFreq_Hz;
 pHandle->voltagePole_Ts = FIXP30(2.0f * wxh / (wxh + 2.0f));
 pHandle->voltagePole_timeconst = FIXP24(pHandle->fullScaleFreq_Hz * 6.2831853f / voltageFilterPole_rps);

 pHandle->L_fullscale = pHandle->fullScaleVoltage_V / pHandle->fullScaleCurrent_A / voltageFilterPole_rps;
}































