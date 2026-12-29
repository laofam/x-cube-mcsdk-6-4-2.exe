/* polpulse.h */

#ifndef _POLPULSE_H_
#define _POLPULSE_H_

#include "fixpmath.h"

#include <stddef.h>

#define POLPULSE_NUMSAMPLES 6

typedef enum _POLPULSE_State_e_
{
	POLPULSE_STATE_Idle,
	POLPULSE_STATE_Clear,
	POLPULSE_STATE_Precalcs,
	POLPULSE_STATE_WaitDecay,
	POLPULSE_STATE_WaitPulse,
	POLPULSE_STATE_Postcalcs,
	POLPULSE_STATE_PostcalcsComplete,
} POLPULSE_State_e;

typedef struct _POLPULSE_Params_
{
    float_t         VoltageScale;
    float_t         Ts;
    float_t         Lsd;
    float_t         PulseCurrentGoal_A;
    uint16_t        N;                   /* Number of pulse-periods */
    uint16_t        Nd;                  /* Number of decay-periods */
    uint16_t        N_Angles;            /* Number of directions to pulse in */
} POLPULSE_Params;


typedef struct _POLPULSE_Angles_
{
    /* Direction of one pulse of the polarity pulse train */
    FIXP_CosSin_t Phasor;
    fixp30_t PulseAngle;
} POLPULSE_Angles;

typedef struct _POLPULSE_Data_
{
    /* Current sampled during one pulse */
    Currents_Iab_t IabSample;
} POLPULSE_Data;


typedef struct _POLPULSE_Obj_
{
    POLPULSE_State_e state;
    bool trigger;
    bool busy;

    Currents_Iab_t Iab_in_pu;
    fixp30_t angle_in_pu;

    fixp_t oneoverUdc_in_pu;

    float_t VoltageScale;
    float_t Ts;
    float_t Lsd;
    float_t PulseCurrentGoal_A;
    bool OverruleDuty;
    bool flagFollowObserverAngle;
    uint16_t counter;
    uint16_t N;
    uint16_t Nd;
    uint16_t SampleNr;
    uint16_t N_Angles;
    fixp30_t AnglePulse_offset;
    float_t PulseDuty_flt;
    fixp_t PulseDuty;
    Duty_Dab_t DutyPulseAB;
    POLPULSE_Data Data[POLPULSE_NUMSAMPLES];
    POLPULSE_Angles Angles[POLPULSE_NUMSAMPLES];
    Currents_Iab_t SumCurrent;
    fixp30_t Angle_Estimated;
    fixp30_t Magn_Estimated;

    bool TriggerPulse;
    bool pulse_done;

} POLPULSE_Obj;

#define POLPULSE_SIZE_WORDS		(120)	/* Size in words, plus a margin */

/* Internal helpers (defined in polpulse.c, inlined into their callers) */
extern void POLPULSE_takeSample(POLPULSE_Obj *obj);
extern void POLPULSE_preparePulse(POLPULSE_Obj *obj);
extern void POLPULSE_clear(POLPULSE_Obj *obj);
extern void POLPULSE_postcalc(POLPULSE_Obj *obj);
extern void POLPULSE_precalc(POLPULSE_Obj *obj);
/* The contents of POLPULSE_Obj are not part of the public API of the Motor Control SDK;
 * the public polpulse.h ships an opaque placeholder of the same size. */


typedef POLPULSE_Obj* POLPULSE_Handle;

/* Initialization */

extern POLPULSE_Handle POLPULSE_init(void *pMemory, const size_t size);
extern void POLPULSE_setParams(POLPULSE_Obj *obj, const POLPULSE_Params *pParams);

/* Functional */
extern void POLPULSE_run(POLPULSE_Obj *obj, const Currents_Iab_t *pIab_pu, const Voltages_Uab_t *pUab_pu, const fixp30_t angle);
extern void POLPULSE_runBackground(POLPULSE_Obj *obj, const fixp_t oneoverUdc_pu, const fixp30_t Udc_pu);

extern void POLPULSE_clearTriggerPulse(POLPULSE_Obj *obj);
extern bool POLPULSE_isBusy(POLPULSE_Obj *obj);
extern void POLPULSE_resetState(POLPULSE_Obj *obj);
extern void POLPULSE_stopPulse(POLPULSE_Obj *obj);
extern void POLPULSE_trigger(POLPULSE_Obj *obj);

/* Accessors */

extern fixp30_t POLPULSE_getAngleEstimated(const POLPULSE_Obj *obj);
extern float_t POLPULSE_getCurrentGoal(const POLPULSE_Obj *obj);
extern uint16_t POLPULSE_getDecayPeriods(const POLPULSE_Obj *obj);
extern Duty_Dab_t POLPULSE_getDutyAB(const POLPULSE_Obj *obj);
extern uint16_t POLPULSE_getNumAngles(const POLPULSE_Obj *obj);
extern bool POLPULSE_getOverruleDuty(const POLPULSE_Obj *obj);
extern fixp30_t POLPULSE_getPulseDuty(const POLPULSE_Obj *obj);
extern uint16_t POLPULSE_getPulsePeriods(const POLPULSE_Obj *obj);
extern POLPULSE_State_e POLPULSE_getState(const POLPULSE_Obj *obj);
extern bool POLPULSE_getTriggerPulse(const POLPULSE_Obj *obj);

extern void POLPULSE_setCurrentGoal(POLPULSE_Obj *obj, const float_t currentgoal);
extern void POLPULSE_setDecayPeriods(POLPULSE_Obj *obj, const uint16_t periods);
extern void POLPULSE_setLsd(POLPULSE_Obj *obj, const float_t Lsd);
extern void POLPULSE_setNumAngles(POLPULSE_Obj *obj, const uint16_t angles);
extern void POLPULSE_setPulseDone(POLPULSE_Obj *obj);
extern void POLPULSE_setPulsePeriods(POLPULSE_Obj *obj, const uint16_t periods);

#endif /* _POLPULSE_H_ */

