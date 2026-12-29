/* rstemp.h */

#ifndef _RSTEMP_H_
#define _RSTEMP_H_

#include "fixpmath.h"

#include <stddef.h>
#include <stdbool.h>

typedef struct _RSTEMP_Params_
{
    float_t FullScaleCurrent_A;
    float_t FullScaleVoltage_V;
    float_t FullScaleFreq_Hz;
    float_t RatedCelcius;
    float_t RsRatedOhm;
    float_t LsHenry;
    float_t MotorMaxCurrent_A;
    float_t F_background_Hz;
    float_t F_interrupt_Hz;
} RSTEMP_Params;

typedef enum _RSTEMP_State_e_
{
    RSTEMP_STATE_Idle,
    RSTEMP_STATE_Starting,
    RSTEMP_STATE_PreActive,
    RSTEMP_STATE_Active,
} RSTEMP_State_e;

typedef enum _RSTEMP_Direction_e_
{
    RSTEMP_DIRECTION_Forwards,
    RSTEMP_DIRECTION_Reverse,
} RSTEMP_Direction_e;


#define RSTEMP_SIZE_WORDS		(200)	/* Size in words, plus a margin */
typedef struct _RSTEMP_Obj_
{
    uint32_t preactive_countdown;
    uint32_t preactive_delay;





    float_t Tbackground;
    float_t Ts;
    float_t FullScaleCurrent_A;
    float_t FullScaleVoltage_V;
    float_t FullScaleFreq_Hz;
    float_t MotorMaxCurrent_A;
    float_t FullScaleImpedance_OHM;
    float_t FullScaleAdmittance_MHO;
    float_t oneoverRs_rated_Mho;


    float_t TempCelcius;
    float_t TempRated_C;
    float_t Rs_rated_ohm;
    float_t Rs_ohm;
    float_t Rs_now_ohm;


    fixp30_t dither;
    fixp30_t ditherBG;
    fixp30_t Freq_pu;
    fixp15_t ErrRelmag_pu;
    fixp30_t ErrMag_pu;
    fixp15_t PIRelmag_pu;
    fixp15_t IntRelMag_pu;
    fixp_t GainMag;
    Vector_xy IxyLP_pu;
    Vector_xy UxyLP_pu;
    Vector_xy IxyLP2_pu;
    Vector_xy UxyLP2_pu;
    FIXP_CosSin_t cossinLF;
    Vector_dq_t IdqTotRef;
    Vector_xy LFxyDuty;
    Vector_ab_t LFabDuty;
    float_t iLFref_A;
    fixp30_t iLFref_pu;
    fixp15_t oneoverIref;
    fixp30_t iLFrefD_pu;
    fixp30_t iLFrefQ_pu;
    fixp30_t G;
    fixp30_t OneMinusG;

    fixp30_t Wi;
    fixp_t Kp_duty;
    fixp_t Kp_mag;
    fixp20_t TempCelcius_pu;
    uint32_t LPshift;
    float_t Bandwidth;
    fixp30_t WpostTbg;
    fixp30_t WTs;
    fixp30_t WpostTbg0;
    fixp30_t WTs0;
    fixp_t Wi_magts;
    fixp30_t LowFreqLim;
    fixp30_t HiFreqLim;
    fixp30_t LimRamp;
    fixp30_t DutyMax;

    float_t iLFmag_A;
    float_t Rs_estim_Ohm;
    fixp_t Rs_estim_pu;
    fixp_t Rs_estimLP_pu;
    float_t Ls_estim_H;
    fixp30_t Ls_estim_fixp_H;

    fixp30_t iLFmag_pu;
    fixp30_t angleXY;
    float_t freqXY_Hz;
    fixp30_t angle_delta_abs_pu;
    fixp30_t FeLP_pu;
    fixp30_t Fe_direction_threshold_pu;
    fixp30_t FeWLPTbg;
    fixp_t SettleFactor;
    fixp30_t WsettleTbg;
    fixp_t GainLimHi;
    fixp_t GainLimLow;
    fixp30_t DutyLimHi;
    fixp30_t DutyLimLow;

    float_t uLFpu_X;
    float_t uLFpu_Y;
    float_t iLFpu_X;
    float_t iLFpu_Y;
    _Bool flag_enable;
    _Bool flag_OKtoGo;
    _Bool flag_updateEnable;
    _Bool flag_CalcFilters;
    _Bool flag_AutoTrqRipple;
    _Bool flag_AmplitudeControl_ON;
    RSTEMP_State_e state;
    RSTEMP_Direction_e inject_direction;






} RSTEMP_Obj;













typedef RSTEMP_Obj* RSTEMP_Handle;

RSTEMP_Handle RSTEMP_init(void *pMemory, const size_t size);

void RSTEMP_setParams(RSTEMP_Handle handle, const RSTEMP_Params *pParams);

void RSTEMP_run(RSTEMP_Handle handle, const Vector_ab_t *pUab, const Currents_Iab_t *pIab, const FIXP_CosSin_t *pCossinPark, const fixp30_t freq_pu);

void RSTEMP_runBackground(RSTEMP_Handle handle, const float_t active_Rs_ohm, const bool flag_OKtoGo);

void RSTEMP_setFilterStates(const RSTEMP_Handle handle, bool running);

void RSTEMP_updateState(RSTEMP_Handle handle);

void RSTEMP_updateInjectionDirection(RSTEMP_Handle handle);

void RSTEMP_setBandwidth(RSTEMP_Handle handle, const float_t value);

void RSTEMP_setIref_A(RSTEMP_Handle handle, const float_t value);

void RSTEMP_setRsRatedOhm(RSTEMP_Handle handle, const float_t value);

#endif /* _RSTEMP_H_ */
