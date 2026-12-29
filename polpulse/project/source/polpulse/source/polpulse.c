/* polpulse.c -- polarity pulse injection (reconstructed from libPolPulse.lib) */

#include "polpulse.h"
#include <string.h> /* memset */

#define CCMRAM __attribute__((section(".ccmram")))







POLPULSE_Handle POLPULSE_init(void *pMemory, const size_t size)
{
	POLPULSE_Handle handle = NULL;

	if (size >= sizeof(POLPULSE_Obj))
	{
		handle = (POLPULSE_Handle)pMemory;
  memset(pMemory, 0, size);
	}
	return handle;
}

void POLPULSE_setParams(POLPULSE_Obj *obj, const POLPULSE_Params *pParams)
{
 obj->VoltageScale       = pParams->VoltageScale;
 obj->Ts                 = pParams->Ts;
 obj->Lsd                = pParams->Lsd;
 obj->N                  = pParams->N;
   obj->Nd                 = pParams->Nd;
 obj->N_Angles           = pParams->N_Angles;
 obj->PulseCurrentGoal_A = pParams->PulseCurrentGoal_A;
 obj->counter            = 0;
 obj->OverruleDuty       = false;

 obj->state              = POLPULSE_STATE_Idle;
}







CCMRAM
void POLPULSE_run(POLPULSE_Obj *obj,
	const Currents_Iab_t *pIab_pu,
	const Voltages_Uab_t *pUab_pu,
	const fixp30_t angle)
{


	obj->Iab_in_pu = *pIab_pu;
	obj->angle_in_pu = angle;

	switch(obj->state)
	{
		case POLPULSE_STATE_Idle:

		if (obj->trigger)
		{




			obj->OverruleDuty = true;


			obj->state = POLPULSE_STATE_Clear;
			obj->trigger = false;
		}
		break;

		case POLPULSE_STATE_WaitDecay:
		if (obj->counter < obj->Nd)
		{
			obj->counter++;
		}
		else
		{



			if (obj->SampleNr >= obj->N_Angles)
			{
				obj->state = POLPULSE_STATE_Postcalcs;
			}
			else
			{



    POLPULSE_preparePulse(obj);


    obj->OverruleDuty = true;


    obj->TriggerPulse = true;

    obj->state = POLPULSE_STATE_WaitPulse;
			}
		}
		break;

		case POLPULSE_STATE_WaitPulse:

		if (obj->pulse_done)
		{



   POLPULSE_takeSample(obj);
   obj->SampleNr++;


   obj->counter = 0;
			obj->state = POLPULSE_STATE_WaitDecay;
		}
		break;

		default:
			break;
	}






	obj->pulse_done = false;
}

void POLPULSE_runBackground(POLPULSE_Obj *obj, const fixp_t oneoverUdc_pu, const fixp30_t Udc_pu)
{
 obj->oneoverUdc_in_pu = oneoverUdc_pu;

	POLPULSE_State_e state = obj->state;

	switch (state)
	{
		case POLPULSE_STATE_Clear:
		{
  POLPULSE_clear(obj);
    obj->state = POLPULSE_STATE_Precalcs;
			break;
		}

		case POLPULSE_STATE_Precalcs:
		{

  POLPULSE_precalc(obj);


  obj->counter = 0;
    obj->state = POLPULSE_STATE_WaitDecay;
			break;
		}
		case POLPULSE_STATE_Postcalcs:
		{
  POLPULSE_postcalc(obj);


  obj->OverruleDuty = false;


  obj->busy = false;
    obj->state = POLPULSE_STATE_PostcalcsComplete;
			break;
		}

		default:
			return;
	}


}



inline void POLPULSE_clear(POLPULSE_Obj *obj)
{
 obj->DutyPulseAB.A = 0;
   obj->DutyPulseAB.B = 0;
 obj->SampleNr = 0;
}

void POLPULSE_precalc(POLPULSE_Obj *obj)
{



	float_t limit = 0.98f;

	float_t PulseDuty_flt = 2.0f * obj->PulseCurrentGoal_A * obj->Lsd / (obj->VoltageScale * obj->Ts * obj->N);
	obj->PulseDuty_flt = PulseDuty_flt;

	float_t duty = FIXP_toF((obj->oneoverUdc_in_pu)) * PulseDuty_flt;

	if (duty > limit) duty = limit;

	obj->PulseDuty = FIXP30(duty);


	memset(obj->Data, 0, sizeof(obj->Data));

	if (obj->flagFollowObserverAngle)
	{
  obj->AnglePulse_offset = obj->angle_in_pu;
	}



	fixp30_t angle_step_pu = FIXP30(1.0f / obj->N_Angles);
	int index = 0;
	POLPULSE_Angles *pAngle;
	int k;
 for(k = 0; k < (obj->N_Angles / 2); k++)
	{
		pAngle = &obj->Angles[index++];


  pAngle->PulseAngle = k * angle_step_pu + obj->AnglePulse_offset;
  FIXP30_CosSinPU(pAngle->PulseAngle, &pAngle->Phasor);



		pAngle = &obj->Angles[index++];
  pAngle->PulseAngle = k * angle_step_pu + FIXP30(0.5f) + obj->AnglePulse_offset;
  FIXP30_CosSinPU(pAngle->PulseAngle, &pAngle->Phasor);

	}
 obj->DutyPulseAB.A = 0;
   obj->DutyPulseAB.B = 0;
}

inline void POLPULSE_postcalc(POLPULSE_Obj *obj)
{

	obj->SumCurrent.A = 0;
	obj->SumCurrent.B = 0;

	int k;
 for (k = 0; k < obj->N_Angles; ++k)
	{
  POLPULSE_Data *pData = &obj->Data[k];

     obj->SumCurrent.A +=(*pData).IabSample.A;
     obj->SumCurrent.B +=(*pData).IabSample.B;


	}
 FIXP30_polar(obj->SumCurrent.A, obj->SumCurrent.B, &obj->Angle_Estimated, &obj->Magn_Estimated);
}








CCMRAM
inline void POLPULSE_preparePulse(POLPULSE_Obj *obj)
{


	POLPULSE_Angles *pAngles = &obj->Angles[obj->SampleNr];
 obj->DutyPulseAB.A = FIXP30_mpy(pAngles->Phasor.cos, obj->PulseDuty);
 obj->DutyPulseAB.B = FIXP30_mpy(pAngles->Phasor.sin, obj->PulseDuty);
}







CCMRAM
inline void POLPULSE_takeSample(POLPULSE_Obj *obj)
{
	POLPULSE_Data *pData = &obj->Data[obj->SampleNr];


  pData->IabSample = obj->Iab_in_pu;
}



void POLPULSE_clearTriggerPulse(POLPULSE_Obj *obj)
{
	obj->TriggerPulse = false;
}

bool POLPULSE_isBusy(POLPULSE_Obj *obj)
{
	return obj->busy;
}

void POLPULSE_resetState(POLPULSE_Obj *obj)
{
 if (obj->state == POLPULSE_STATE_PostcalcsComplete)
	{
  obj->state = POLPULSE_STATE_Idle;
	}
}

void POLPULSE_stopPulse(POLPULSE_Obj *obj)
{
	obj->state = POLPULSE_STATE_Idle;
	obj->OverruleDuty = false;
	obj->TriggerPulse = false;
	obj->busy = false;
	obj->counter = 0;
}

void POLPULSE_trigger(POLPULSE_Obj *obj)
{
	obj->trigger = true;
	obj->busy = true;
}



fixp30_t POLPULSE_getAngleEstimated(const POLPULSE_Obj *obj)
{
	return obj->Angle_Estimated;
}

float_t POLPULSE_getCurrentGoal(const POLPULSE_Obj *obj)
{
    return obj->PulseCurrentGoal_A;
}

uint16_t POLPULSE_getDecayPeriods(const POLPULSE_Obj *obj)
{
    return obj->Nd;
}

Duty_Dab_t POLPULSE_getDutyAB(const POLPULSE_Obj *obj)
{
	return obj->DutyPulseAB;
}

uint16_t POLPULSE_getNumAngles(const POLPULSE_Obj *obj)
{
    return obj->N_Angles;
}

bool POLPULSE_getOverruleDuty(const POLPULSE_Obj *obj)
{
	return obj->OverruleDuty;
}

fixp30_t POLPULSE_getPulseDuty(const POLPULSE_Obj *obj)
{
	return obj->PulseDuty;
}

uint16_t POLPULSE_getPulsePeriods(const POLPULSE_Obj *obj)
{
    return obj->N;
}

POLPULSE_State_e POLPULSE_getState(const POLPULSE_Obj *obj)
{
	return obj->state;
}

bool POLPULSE_getTriggerPulse(const POLPULSE_Obj *obj)
{
	return obj->TriggerPulse;
}

void POLPULSE_setCurrentGoal(POLPULSE_Obj *obj, const float_t currentgoal)
{
 obj->PulseCurrentGoal_A = currentgoal;
}

void POLPULSE_setDecayPeriods(POLPULSE_Obj *obj, const uint16_t periods)
{
	obj->Nd = periods;
}

void POLPULSE_setLsd(POLPULSE_Obj *obj, const float_t Lsd)
{
	obj->Lsd = Lsd;
}

void POLPULSE_setNumAngles(POLPULSE_Obj *obj, const uint16_t angles)
{
	uint16_t a = angles;
 if (a > POLPULSE_NUMSAMPLES) a = POLPULSE_NUMSAMPLES;

	a &= ~1;
 if (a < 2) a = 2;
	obj->N_Angles = a;
}

void POLPULSE_setPulseDone(POLPULSE_Obj *obj)
{
	obj->pulse_done = true;
}

void POLPULSE_setPulsePeriods(POLPULSE_Obj *obj, const uint16_t periods)
{
	obj->N = periods;
}

