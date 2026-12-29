/* hso.h -- private header used to build the HSO library (reconstructed) */

#ifndef _HSO_H_
#define _HSO_H_

#include "fixpmath.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h> /* memset */

typedef struct _HSO_Params_
{
    float_t Flux_Wb;
    float_t CrossOver_Hz;
    float_t isrTime_s;
    float_t FullScaleVoltage_V;
    float_t FullScaleFreq_Hz;
    float_t speedPole_rps;
    bool flag_FilterAdaptive;
    float_t Filter_adapt_fmin_Hz;
    float_t Filter_adapt_fmax_Hz;
    float_t CheckDirBW_Hz;
} HSO_Params;



typedef struct _HSO_Obj_
{

    float_t isrTime_s;
    float_t FullScaleFreq_Hz;
    float_t FullScaleVoltage_V;
    fixp30_t TsFSV;
    fixp24_t FsperFSfreq;
    fixp30_t CheckDirFilt_radps;


    float_t K_rad_per_isr_to_freq;
    float_t K_freq_to_rad_per_isr;


    bool flag_TrackAngle;
    bool flag_FilterAdaptive;
    bool flag_EnableOffsetUpdate;
    fixp30_t FluxRef_Wb;
    fixp30_t SpeedPoleTs;
    fixp30_t LPfiltcompPoleTs;
    fixp30_t Filter_adapt_WminTs;
    fixp30_t Filter_adapt_WmaxTs;
    fixp30_t speed_pu_to_WTs;
    fixp30_t WcrossTs;
    fixp30_t Koffset;
    fixp30_t EoffsetThresholdHz_pu;
    fixp30_t E_offset_Limit;


    Vector_ab_t FluxRef_ab_Wb;
    Vector_ab_t Emf_ab_prev;
    Vector_ab_t Flux_ab;
    fixp30_t FluxAmpl_Wb;
    FIXP_CosSin_t CosSinTh;
    fixp30_t theta_pu;
    fixp30_t speedLP_pu;
    fixp30_t speedEqLP_pu;
    fixp30_t DiffSpeedLP_pu;
    fixp30_t CheckDir;
    Vector_ab_t E_offset_ab;
    fixp30_t dither;
    fixp30_t Delta_theta_pu;
} HSO_Obj;















typedef HSO_Obj* HSO_Handle;

extern void HSO_setParams(HSO_Handle handle, const HSO_Params *pParams);
extern void HSO_run(HSO_Handle handle, Voltages_Uab_t *pEmf_ab, const fixp30_t Correction);
extern void HSO_adjustAngle_pu(HSO_Handle handle, const fixp30_t rotation_pu);
extern void HSO_clear(HSO_Handle handle);
extern void HSO_flip_angle(HSO_Handle handle);
extern fixp30_t HSO_getAngle_pu(const HSO_Handle handle);
extern fixp30_t HSO_getCheckDir(const HSO_Handle handle);
extern void HSO_getCosSinTh_ab(const HSO_Handle handle, FIXP_CosSin_t *pCosSinTh);
extern FIXP_CosSin_t HSO_getCosSin(const HSO_Handle handle);
extern float_t HSO_getCrossOver_Hz(const HSO_Handle handle);
extern fixp30_t HSO_getDelta_theta_pu(const HSO_Handle handle);
extern fixp30_t HSO_getEmfSpeed_pu(const HSO_Handle handle);
extern float_t HSO_getEoffsetThreshold_Hz(const HSO_Handle handle);
extern bool HSO_getFlag_EnableOffsetUpdate(const HSO_Handle handle);
extern bool HSO_getFlag_FilterAdaptive(const HSO_Handle handle);
extern Vector_ab_t HSO_getFlux_ab_Wb(const HSO_Handle handle);
extern fixp30_t HSO_getFluxAmpl_Wb(const HSO_Handle handle);
extern fixp30_t HSO_getFluxRef_Wb(const HSO_Handle handle);
extern fixp30_t HSO_getKoffset(const HSO_Handle handle);
extern float_t HSO_getLPfiltcompPole_rps(const HSO_Handle handle);
extern fixp30_t HSO_getOffsetLimit(const HSO_Handle handle);
extern Vector_ab_t HSO_getOffset_ab_pu(const HSO_Handle handle);
extern float_t HSO_getMaxCrossOver_Hz(const HSO_Handle handle);
extern float_t HSO_getMinCrossOver_Hz(const HSO_Handle handle);
extern fixp30_t HSO_getMinCrossOver_pu(const HSO_Handle handle);
extern fixp30_t HSO_getSpeedLP_pu(const HSO_Handle handle);
extern float_t HSO_getSpeedPole_rps(const HSO_Handle handle);
extern void HSO_resetOffsetLimit(HSO_Handle handle);
extern void HSO_setAngle_pu(HSO_Handle handle, const fixp30_t theta);
extern void HSO_setCrossOver_Hz(HSO_Handle handle, const float_t CrossOver_Hz);
extern void HSO_setCrossOver_pu(HSO_Handle handle, const fixp30_t CrossOver_pu);
extern void HSO_setEoffsetThreshold_Hz(HSO_Handle handle, const float_t value);
extern void HSO_setFlag_EnableOffsetUpdate(HSO_Handle handle, const bool value);
extern void HSO_setFlag_FilterAdaptive(HSO_Handle handle, const bool value);
extern void HSO_setFlag_TrackAngle(HSO_Handle handle, const bool value);
extern void HSO_setFluxPolar_pu(HSO_Handle handle, const fixp30_t angle_pu, const fixp30_t magn_pu);
extern void HSO_setFluxRef_ab_Wb(HSO_Handle handle, const Vector_ab_t *pFluxRef_ab_Wb);
extern void HSO_setFluxRef_Wb(HSO_Handle handle, const fixp30_t Flux_Wb);
extern void HSO_setKoffset(HSO_Handle handle, const fixp30_t value);
extern void HSO_setLPfiltcompPole_rps(HSO_Handle handle, const float_t value);
extern void HSO_setMaxCrossOver_Hz(HSO_Handle handle, const float_t value);
extern void HSO_setMinCrossOver_Hz(HSO_Handle handle, const float_t value);
extern void HSO_setMinCrossOver_pu(HSO_Handle handle, const fixp30_t value);
extern void HSO_setObserverRatio(HSO_Handle handle, const float_t value);
extern void HSO_setOffsetLimit(HSO_Handle handle, const fixp30_t value);
extern void HSO_setSpeedPole_rps(HSO_Handle handle, const float_t value);

#endif /* _HSO_H_ */
