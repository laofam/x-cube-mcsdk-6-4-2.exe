/* Reconstructed mp_hall_tuning.c for X-CUBE-MCSDK 6.4.2 libMP (armv7 build).
 * Source based on MCSDK 6.1.2 mp_hall_tuning.c with the software CORDIC
 * MCM_PhaseComputation (MCSDK <=5.x mc_math template, non-G4 branch) as a
 * static function in this TU, matching the original object's local symbol.
 */
#include "mpht_stubs.h"

/* ATAN constants (s16degrees) */
#define ATAN1DIV1     (int16_t)8192
#define ATAN1DIV2     (int16_t)4836
#define ATAN1DIV4     (int16_t)2555
#define ATAN1DIV8     (int16_t)1297
#define ATAN1DIV16    (int16_t)651
#define ATAN1DIV32    (int16_t)326
#define ATAN1DIV64    (int16_t)163
#define ATAN1DIV128   (int16_t)81

/*-----global variables section begin-------*/
uint8_t bIndexPTC;
uint16_t ShiftAngleCnt;
Trig_Components Vector_PS;
/*-----global variables section end---------*/

/**
  * @brief  Hall Tuning Initialization.
  * @param  pHandleHT pointer on related component instance.
  * @retval none
  */
void HT_Init( HT_Handle_t * pHandleHT, bool pRST )
{
  MCI_State_t MCI_State = MCI_GetSTMState ( pHandleHT->pMCI );

  bIndexPTC = 0;
  ShiftAngleCnt = 0;

  pHandleHT->pHALL_M1->PinToComplement = NO_COMPLEMENT;
  pHandleHT->pHALL_M1->PhaseShift = 0;
  pHandleHT->pHALL_M1->AvrElSpeedDpp = 0;

  pHandleHT->userWantsToAbort = false;

  pHandleHT->flagState0 = false;
  pHandleHT->flagState1 = false;
  pHandleHT->H1Connected = false;
  pHandleHT->H2Connected = false;
  pHandleHT->H3Connected = false;
  pHandleHT->PTCWellPositioned = false;
  pHandleHT->waitHallFlagCompleted = false;
  pHandleHT->reliable = false;

  pHandleHT->bPinToComplement = NO_COMPLEMENT;
  pHandleHT->bNewH1 = 0;
  pHandleHT->bNewH2 = 0;
  pHandleHT->bNewH3 = 0;
  pHandleHT->previousH1 = 0;
  pHandleHT->previousH2 = 0;
  pHandleHT->previousH3 = 0;
  pHandleHT->bMechanicalWantedDirection = 0;

  pHandleHT->hPhaseShiftInstantaneous = 0;
  pHandleHT->hWaitRampCnt = 0;
  pHandleHT->hHallFlagCnt = 0;
  pHandleHT->bProgressPercentage = 0;

  pHandleHT->wSinMean = 0;
  pHandleHT->wCosMean = 0;

  pHandleHT->wSinSum1 = 0;
  pHandleHT->wCosSum1 = 0;
  pHandleHT->wSinSum2 = 0;
  pHandleHT->wCosSum2 = 0;
  pHandleHT->wSinSum3 = 0;
  pHandleHT->wCosSum3 = 0;
  pHandleHT->wSinSum4 = 0;
  pHandleHT->wCosSum4 = 0;
  pHandleHT->wSinSum5 = 0;
  pHandleHT->wCosSum5 = 0;
  pHandleHT->wSinSum6 = 0;
  pHandleHT->wCosSum6 = 0;

  if ( pRST == false )
  {
    pHandleHT->bPlacement = 0;
    pHandleHT->edgeAngleDirPos = true;

    pHandleHT->hPhaseShiftCircularMean = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg = 0;
    pHandleHT->hPhaseShiftCircularMeanNeg = 0;
    pHandleHT->hPhaseShiftCircularMeanNegDeg = 0;

    pHandleHT->hPhaseShiftCircularMean5_1 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg5_1 = 0;
    pHandleHT->hPhaseShiftCircularMean1_3 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg1_3 = 0;
    pHandleHT->hPhaseShiftCircularMean3_2 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg3_2 = 0;
    pHandleHT->hPhaseShiftCircularMean2_6 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg2_6 = 0;
    pHandleHT->hPhaseShiftCircularMean6_4 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg6_4 = 0;
    pHandleHT->hPhaseShiftCircularMean4_5 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg4_5 = 0;

    pHandleHT->hPhaseShiftCircularMean5_4 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg5_4 = 0;
    pHandleHT->hPhaseShiftCircularMean4_6 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg4_6 = 0;
    pHandleHT->hPhaseShiftCircularMean6_2 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg6_2 = 0;
    pHandleHT->hPhaseShiftCircularMean2_3 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg2_3 = 0;
    pHandleHT->hPhaseShiftCircularMean3_1 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg3_1 = 0;
    pHandleHT->hPhaseShiftCircularMean1_5 = 0;
    pHandleHT->hPhaseShiftCircularMeanDeg1_5 = 0;

    pHandleHT->HT_Start = false;
    pHandleHT->directionAlreadyChosen = false;
    pHandleHT->userWantsToRestart = false;
    pHandleHT->sm_state = HT_IDLE;
    pHandleHT->shiftEdge_state = SHIFT_EDGE_IDLE;
    if (MC_GetMecSpeedReferenceMotor1() < 0)
    {
      MC_ProgramSpeedRampMotor1(-MC_GetMecSpeedReferenceMotor1(), 0);
    }
  }
  else
  {
    if ( pHandleHT->pOTT->bPI_Tuned == true )
    {
      pHandleHT->pMCI->State = STOP;
      if ( MCI_State == IDLE ) /* Buffered version of pMCI->State*/
      {
        pHandleHT->userWantsToRestart = false;
        pHandleHT->sm_state = HT_START_RAMP;
      }
    }
  }
}

#if defined(HT_HW_CORDIC)
/* STM32G4 build: the closed libMP object uses the CORDIC peripheral (CSR = FUNC phase |
   PRECISION 6 | NARGS=1) instead of the software successive-approximation loop below. */
static int16_t MCM_PhaseComputation( int32_t wBemf_alfa_est, int32_t wBemf_beta_est )
{
  uint32_t wRes;
  /* CSR = FUNC_1 (phase) | PRECISION 6 | SCALE 0 | NARGS (1 argument: cos is written to
     WDATA as MOD, sin as ARG); the result is read from RDATA, angle = bits 31..16. */
  *(volatile uint32_t *)0x40020C00 = 0x100062u;
  *(volatile uint32_t *)0x40020C04 = wBemf_alfa_est;
  *(volatile uint32_t *)0x40020C04 = wBemf_beta_est;
  wRes = *(volatile uint32_t *)0x40020C08;

  return ( int16_t ) ( wRes >> 16 );
}
#else
static int16_t MCM_PhaseComputation( int32_t wBemf_alfa_est, int32_t wBemf_beta_est )
{
  int16_t hAngle;
  int32_t wXi, wYi, wXold;

  /*Determining quadrant*/
  if ( wBemf_alfa_est < 0 )
  {
    if ( wBemf_beta_est < 0 )
    {
      /*Quadrant III, add 90 degrees so as to move to quadrant IV*/
      hAngle = 16384;
      wXi = - ( wBemf_beta_est / 2 );
      wYi = wBemf_alfa_est / 2;
    }
    else
    {
      /*Quadrant II, subtract 90 degrees so as to move to quadrant I*/
      hAngle = -16384;
      wXi = wBemf_beta_est / 2;
      wYi = - ( wBemf_alfa_est / 2 );
    }
  }
  else
  {
    /* Quadrant I or IV*/
    hAngle = 0;
    wXi = wBemf_alfa_est / 2;
    wYi = wBemf_beta_est / 2;
  }
  wXold = wXi;

  /*begin the successive approximation process*/
  /*iteration0*/
  if ( wYi < 0 )
  {
    /*vector is in Quadrant IV*/
    hAngle += ATAN1DIV1;
    wXi = wXi - wYi;
    wYi = wXold + wYi;
  }
  else
  {
    /*vector is in Quadrant I*/
    hAngle -= ATAN1DIV1;
    wXi = wXi + wYi;
    wYi = -wXold + wYi;
  }
  wXold = wXi;

  /*iteration1*/
  if ( wYi < 0 )
  {
    /*vector is in Quadrant IV*/
    hAngle += ATAN1DIV2;
    wXi = wXi - wYi / 2;
    wYi = wXold / 2 + wYi;
  }
  else
  {
    /*vector is in Quadrant I*/
    hAngle -= ATAN1DIV2;
    wXi = wXi + wYi / 2;
    wYi = -wXold / 2 + wYi;
  }
  wXold = wXi;

  /*iteration2*/
  if ( wYi < 0 )
  {
    /*vector is in Quadrant IV*/
    hAngle += ATAN1DIV4;
    wXi = wXi - wYi / 4;
    wYi = wXold / 4 + wYi;
  }
  else
  {
    /*vector is in Quadrant I*/
    hAngle -= ATAN1DIV4;
    wXi = wXi + wYi / 4;
    wYi = -wXold / 4 + wYi;
  }
  wXold = wXi;

  /*iteration3*/
  if ( wYi < 0 )
  {
    /*vector is in Quadrant IV*/
    hAngle += ATAN1DIV8;
    wXi = wXi - wYi / 8;
    wYi = wXold / 8 + wYi;
  }
  else
  {
    /*vector is in Quadrant I*/
    hAngle -= ATAN1DIV8;
    wXi = wXi + wYi / 8;
    wYi = -wXold / 8 + wYi;
  }
  wXold = wXi;

  /*iteration4*/
  if ( wYi < 0 )
  {
    /*vector is in Quadrant IV*/
    hAngle += ATAN1DIV16;
    wXi = wXi - wYi / 16;
    wYi = wXold / 16 + wYi;
  }
  else
  {
    /*vector is in Quadrant I*/
    hAngle -= ATAN1DIV16;
    wXi = wXi + wYi / 16;
    wYi = -wXold / 16 + wYi;
  }
  wXold = wXi;

  /*iteration5*/
  if ( wYi < 0 )
  {
    /*vector is in Quadrant IV*/
    hAngle += ATAN1DIV32;
    wXi = wXi - wYi / 32;
    wYi = wXold / 32 + wYi;
  }
  else
  {
    /*vector is in Quadrant I*/
    hAngle -= ATAN1DIV32;
    wXi = wXi + wYi / 32;
    wYi = -wXold / 32 + wYi;
  }
  wXold = wXi;

  /*iteration6*/
  if ( wYi < 0 )
  {
    /*vector is in Quadrant IV*/
    hAngle += ATAN1DIV64;
    wXi = wXi - wYi / 64;
    wYi = wXold / 64 + wYi;
  }
  else
  {
    /*vector is in Quadrant I*/
    hAngle -= ATAN1DIV64;
    wXi = wXi + wYi / 64;
    wYi = -wXold / 64 + wYi;
  }
  wXold = wXi;

  /*iteration7*/
  if ( wYi < 0 )
  {
    /*vector is in Quadrant IV*/
    hAngle += ATAN1DIV128;
    wXi = wXi - wYi / 128;
    wYi = wXold / 128 + wYi;
  }
  else
  {
    /*vector is in Quadrant I*/
    hAngle -= ATAN1DIV128;
    wXi = wXi + wYi / 128;
    wYi = -wXold / 128 + wYi;
  }

  return ( -hAngle );
}
#endif /* HT_HW_CORDIC */

void HT_MF( HT_Handle_t * pHandleHT )
{
    MCI_State_t MCI_State = MCI_GetSTMState ( pHandleHT->pMCI );

    switch ( pHandleHT->sm_state )
    {
      case HT_IDLE:
      {
        if ( pHandleHT->pOTT->bPI_Tuned == true )
        {
          if ( MCI_State == IDLE )
          {
            if ( pHandleHT->HT_Start == true )
            {
              pHandleHT->hShiftAngleDepth = pHandleHT->pHALL_M1->_Super.bElToMecRatio * 60;
              pHandleHT->sm_state = HT_START_RAMP;
            }
          }
          else
          {}
        }
      }
      break;

      case HT_START_RAMP:
      {
        if ( pHandleHT->pHALL_M1->AvrElSpeedDpp == 0 )
        {
          if ( pHandleHT->edgeAngleDirPos )
          {
            if (MC_GetMecSpeedReferenceMotor1() > 0)
            {
              MC_ProgramSpeedRampMotor1(MC_GetMecSpeedReferenceMotor1(), 0);
            }
            else
            {
              MC_ProgramSpeedRampMotor1(-MC_GetMecSpeedReferenceMotor1(), 0);
            }
          }
          else
          {
            if (MC_GetMecSpeedReferenceMotor1() > 0)
            {
              MC_ProgramSpeedRampMotor1(-MC_GetMecSpeedReferenceMotor1(), 0);
            }
            else
            {
              MC_ProgramSpeedRampMotor1(MC_GetMecSpeedReferenceMotor1(), 0);
            }
          }

          MC_StartMotor1();
          pHandleHT->sm_state = HT_WAIT_RAMP;
        }
      }
      break;

      case HT_WAIT_RAMP:
      {
        if ( MC_HasRampCompletedMotor1() )
        {
          pHandleHT->hHallFlagCnt = 0;

          if ( pHandleHT->edgeAngleDirPos )
          {
            pHandleHT->sm_state = HT_CHECK_HALL_RELIABILITY;
          }
          else
          {
            pHandleHT->sm_state = HT_WAIT_STABILIZATION;
          }
        }
      }
      break;

      case HT_CHECK_HALL_RELIABILITY:
      {
        if ( MCI_State == RUN && pHandleHT->waitHallFlagCompleted == true )
        {
          if ( !pHandleHT->H1Connected && !pHandleHT->H2Connected && !pHandleHT->H3Connected )
          {
            pHandleHT->pMCI->State = STOP ;
            pHandleHT->sm_state = HT_ERROR_RELIABILITY;
            pHandleHT->pHALL_M1->AvrElSpeedDpp = 0;
            pHandleHT->hHallFlagCnt = 0;
            pHandleHT->reliable = false;
          }
          else if ( !pHandleHT->H1Connected || !pHandleHT->H2Connected || !pHandleHT->H3Connected )
          {
            pHandleHT->pMCI->State = STOP;
            pHandleHT->sm_state = HT_ERROR_RELIABILITY;
            pHandleHT->pHALL_M1->AvrElSpeedDpp = 0;
            pHandleHT->hHallFlagCnt = 0;
            pHandleHT->reliable = false;
          }
          else
          {
            pHandleHT->reliable = true;
            if ( pHandleHT->directionAlreadyChosen == false )
            {
              pHandleHT->waitHallFlagCompleted = false;
              pHandleHT->sm_state = HT_WAIT_USER_DIRECTION_CHOICE;
            }
            else
            {
              pHandleHT->waitHallFlagCompleted = false;
              pHandleHT->hHallFlagCnt = 0;
              pHandleHT->sm_state = HT_DETECTING_CONF;
            }
          }
        }
        else if ( MCI_State == RUN )
        {
          if ( pHandleHT->hHallFlagCnt == 0 )
          {
            pHandleHT->H3Connected = false;
            pHandleHT->H2Connected = false;
            pHandleHT->H1Connected = false;
            pHandleHT->flagState0 = false;
            pHandleHT->flagState1 = false;
          }
          else if ( pHandleHT->hHallFlagCnt >= HALL_FLAG_TIMEOUT ) {
            pHandleHT->waitHallFlagCompleted = true;
          }
          pHandleHT->hHallFlagCnt++;
        }
      }
      break;

      case HT_WAIT_USER_DIRECTION_CHOICE: /*Pop-Up with 2 buttons : yes & no*/
      {
        if ( pHandleHT->bMechanicalWantedDirection == 1 )
        {
          pHandleHT->hHallFlagCnt = 0;
          pHandleHT->directionAlreadyChosen = true;
          pHandleHT->sm_state = HT_DETECTING_CONF;
        }
        else if ( pHandleHT->bMechanicalWantedDirection == 2 )
        {
          pHandleHT->directionAlreadyChosen = true;
          pHandleHT->pMCI->State = STOP;
          pHandleHT->sm_state = HT_WARNING_PHASES_NEED_SWAP;
        }
      }
      break;

      case HT_ERROR_RELIABILITY: /*Pop-Up with 2 buttons : retry & abort*/
      {
        if ( pHandleHT->userWantsToRestart == true || pHandleHT->userWantsToAbort == true )
        {
          pHandleHT->sm_state = HT_RST;
        }
      }
      break;

      case HT_ERROR_PINS_READING: /*Pop-Up with 2 buttons : retry & abort*/
      {
        if ( pHandleHT->userWantsToRestart == true || pHandleHT->userWantsToAbort == true )
        {
          pHandleHT->sm_state = HT_RST;
        }
      }
      break;

      case HT_WARNING_PHASES_NEED_SWAP: /*Pop-Up with 2 buttons : retry & abort*/
      {
        if ( pHandleHT->userWantsToRestart == true || pHandleHT->userWantsToAbort == true )
        {
          pHandleHT->sm_state = HT_RST;
        }
      }
      break;

      case HT_DETECTING_CONF:
      {
        if ( MCI_State == RUN && pHandleHT->waitHallFlagCompleted == true )
        {
          if ( pHandleHT->flagState0 == 1 && pHandleHT->flagState1 == 1 )
          {
            pHandleHT->bPlacement = 60;
            pHandleHT->sm_state = HT_DETERMINE_PTC;
          }
          else
          {
            if (pHandleHT->bPlacement == 0)
            {
              pHandleHT->bPlacement = 120;
              pHandleHT->bPinToComplement = NO_COMPLEMENT;
            }
            else
            {
              if ( pHandleHT->bPinToComplement == H2 )
              {
                pHandleHT->PTCWellPositioned = true;
              }
            }
            pHandleHT->sm_state = HT_DETECTING_SWAP;
          }
        }
        else if ( MCI_State == RUN )
        {
          if ( pHandleHT->hHallFlagCnt == 0 )
          {
            pHandleHT->flagState0 = false;
            pHandleHT->flagState1 = false;
          }
          else if ( pHandleHT->hHallFlagCnt >= HALL_FLAG_TIMEOUT ) {
            pHandleHT->waitHallFlagCompleted = true;
          }
          pHandleHT->hHallFlagCnt++;
        }
      }
      break;

      case HT_DETERMINE_PTC:
      {
        if ( MCI_State == RUN )
        {
          switch (bIndexPTC)
          {
            case 0:
            {
              pHandleHT->pHALL_M1->PinToComplement = H1;
              pHandleHT->bPinToComplement = H1;
              bIndexPTC++;
              pHandleHT->hHallFlagCnt = 0;
              pHandleHT->waitHallFlagCompleted = false;
              pHandleHT->sm_state = HT_DETECTING_CONF;
            }
            break;
            case 1:
            {
              pHandleHT->pHALL_M1->PinToComplement = H2;
              pHandleHT->bPinToComplement = H2;
              bIndexPTC++;
              pHandleHT->hHallFlagCnt = 0;
              pHandleHT->waitHallFlagCompleted = false;
              pHandleHT->sm_state = HT_DETECTING_CONF;
            }
            break;
            case 2:
            {
              pHandleHT->pHALL_M1->PinToComplement = H3;
              pHandleHT->bPinToComplement = H3;
              pHandleHT->hHallFlagCnt = 0;
              pHandleHT->waitHallFlagCompleted = false;
              pHandleHT->sm_state = HT_DETECTING_CONF;
            }
            break;
            default:
            break;
          }
        }
      }
      break;

      case HT_DETECTING_SWAP:
      {
        if ( MCI_State == RUN )
        {
          if ( pHandleHT->bPlacement == 60 && pHandleHT->PTCWellPositioned == false )
          {
            if ( pHandleHT->bPinToComplement == H1 )
            {
              if ( pHandleHT->pHALL_M1->AvrElSpeedDpp < 0 )
              {
                pHandleHT->bNewH1 = 2;
                pHandleHT->bNewH2 = 1;
                pHandleHT->bNewH3 = 3;
              }
              else
              {
                pHandleHT->bNewH1 = 3;
                pHandleHT->bNewH2 = 1;
                pHandleHT->bNewH3 = 2;
              }
            }
            else
            {
              if ( pHandleHT->pHALL_M1->AvrElSpeedDpp < 0 )
              {
                pHandleHT->bNewH1 = 1;
                pHandleHT->bNewH2 = 3;
                pHandleHT->bNewH3 = 2;
              }
              else
              {
                pHandleHT->bNewH1 = 2;
                pHandleHT->bNewH2 = 3;
                pHandleHT->bNewH3 = 1;
              }
            }
            pHandleHT->pMCI->State=STOP;

            pHandleHT->sm_state = HT_ERROR_PINS_READING;
          }
          else if ( pHandleHT->bPlacement == 60 && pHandleHT->PTCWellPositioned == true )
          {
            if ( pHandleHT->pHALL_M1->AvrElSpeedDpp < 0 )
            {
              pHandleHT->pMCI->State=STOP;

              pHandleHT->bNewH1 = 3;
              pHandleHT->bNewH2 = 2;
              pHandleHT->bNewH3 = 1;

              pHandleHT->sm_state = HT_ERROR_PINS_READING;
            }
            else
            {
              pHandleHT->bNewH1 = 1;
              pHandleHT->bNewH2 = 2;
              pHandleHT->bNewH3 = 3;

              pHandleHT->sm_state = HT_WAIT_STABILIZATION;
            }
          }
          else if ( pHandleHT->bPlacement == 120 )
          {
            if ( pHandleHT->pHALL_M1->AvrElSpeedDpp < 0 )
            {
              pHandleHT->pMCI->State=STOP;

              pHandleHT->bNewH1 = 2;
              pHandleHT->bNewH2 = 1;
              pHandleHT->bNewH3 = 3;

              pHandleHT->sm_state = HT_ERROR_PINS_READING;
            }
            else
            {
              pHandleHT->bNewH1 = 1;
              pHandleHT->bNewH2 = 2;
              pHandleHT->bNewH3 = 3;

              pHandleHT->sm_state = HT_WAIT_STABILIZATION;
            }
          }
        }
      }
      break;

      case HT_WAIT_STABILIZATION:
      {
        if ( MCI_State == RUN && pHandleHT->pHALL_M1->AvrElSpeedDpp != 0 )
        {
          if ( pHandleHT->hWaitRampCnt < WAIT_RAMP_TIMEOUT )
          {
            pHandleHT->bProgressPercentage = (pHandleHT->hWaitRampCnt * 100) / WAIT_RAMP_TIMEOUT;
            pHandleHT->hWaitRampCnt++;
          }
          else
          {
            pHandleHT->sm_state = HT_DETECTING_EDGE;
          }
        }
      }
      break;

      case HT_CALC_EDGE_ANGLE:
      {

        Vector_PS = MCM_Trig_Functions ( pHandleHT->hPhaseShiftInstantaneous );

        switch (pHandleHT->shiftEdge_state) {
          case SHIFT_EDGE_1:
          {
            pHandleHT->wSinSum1 += Vector_PS.hSin;
            pHandleHT->wCosSum1 += Vector_PS.hCos;
          }
          break;

          case SHIFT_EDGE_2:
          {
            pHandleHT->wSinSum2 += Vector_PS.hSin;
            pHandleHT->wCosSum2 += Vector_PS.hCos;
          }
          break;

          case SHIFT_EDGE_3:
          {
            pHandleHT->wSinSum3 += Vector_PS.hSin;
            pHandleHT->wCosSum3 += Vector_PS.hCos;
          }
          break;

          case SHIFT_EDGE_4:
          {
            pHandleHT->wSinSum4 += Vector_PS.hSin;
            pHandleHT->wCosSum4 += Vector_PS.hCos;
          }
          break;

          case SHIFT_EDGE_5:
          {
            pHandleHT->wSinSum5 += Vector_PS.hSin;
            pHandleHT->wCosSum5 += Vector_PS.hCos;
          }
          break;

          case SHIFT_EDGE_6:
          {
            pHandleHT->wSinSum6 += Vector_PS.hSin;
            pHandleHT->wCosSum6 += Vector_PS.hCos;
          }
          break;

          default:
          break;
        }

        pHandleHT->bProgressPercentage = ((ShiftAngleCnt * 100) / pHandleHT->hShiftAngleDepth);
        ShiftAngleCnt++;

        if ( ShiftAngleCnt < pHandleHT->hShiftAngleDepth )
        {
          pHandleHT->sm_state = HT_DETECTING_EDGE;
        }
        else /*end of acquisition, we can compute the result*/
        {
          pHandleHT->shiftEdge_state = SHIFT_EDGE_END;
          pHandleHT->sm_state = HT_EDGE_COMPUTATION;
        }

      }
      break;

      case HT_EDGE_COMPUTATION:
      {
        /* The divided sums are kept in locals: armclang 6.22 (build 5ee92200) treats
           the CORDIC volatile stores as clobbering *pHandleHT, so without the locals
           the products below are re-loaded from the struct after every CORDIC access,
           whereas the original g4 object keeps all 12 quotients live. The armv7 and
           armv8 code is byte-identical with or without these locals. */
        int32_t wCosSum1, wCosSum2, wCosSum3, wCosSum4, wCosSum5, wCosSum6;
        int32_t wSinSum1, wSinSum2, wSinSum3, wSinSum4, wSinSum5, wSinSum6;
        wCosSum1 = ( pHandleHT->wCosSum1 /= pHandleHT->hShiftAngleDepth/6 );
        wSinSum1 = ( pHandleHT->wSinSum1 /= pHandleHT->hShiftAngleDepth/6 );
        wCosSum2 = ( pHandleHT->wCosSum2 /= pHandleHT->hShiftAngleDepth/6 );
        wSinSum2 = ( pHandleHT->wSinSum2 /= pHandleHT->hShiftAngleDepth/6 );
        wCosSum3 = ( pHandleHT->wCosSum3 /= pHandleHT->hShiftAngleDepth/6 );
        wSinSum3 = ( pHandleHT->wSinSum3 /= pHandleHT->hShiftAngleDepth/6 );
        wCosSum4 = ( pHandleHT->wCosSum4 /= pHandleHT->hShiftAngleDepth/6 );
        wSinSum4 = ( pHandleHT->wSinSum4 /= pHandleHT->hShiftAngleDepth/6 );
        wCosSum5 = ( pHandleHT->wCosSum5 /= pHandleHT->hShiftAngleDepth/6 );
        wSinSum5 = ( pHandleHT->wSinSum5 /= pHandleHT->hShiftAngleDepth/6 );
        wCosSum6 = ( pHandleHT->wCosSum6 /= pHandleHT->hShiftAngleDepth/6 );
        wSinSum6 = ( pHandleHT->wSinSum6 /= pHandleHT->hShiftAngleDepth/6 );

        /*positive direction*/
        if( pHandleHT->edgeAngleDirPos ) {
          /*Phase shift at state 5 for positive direction*/
          pHandleHT->hPhaseShiftCircularMean = MCM_PhaseComputation(wCosSum5, wSinSum5);

          pHandleHT->hPhaseShiftCircularMeanDeg = pHandleHT->hPhaseShiftCircularMean * 180 / 32768;
          if ( pHandleHT->hPhaseShiftCircularMeanDeg < 0)
          {
            pHandleHT->hPhaseShiftCircularMeanDeg += 360;
          }

          /*Shift between each state*/
          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum1 * wCosSum5) + (wSinSum1 * wSinSum5);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum1 * wCosSum5) - (wSinSum5 * wCosSum1);

          pHandleHT->hPhaseShiftCircularMean5_1 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg5_1 = pHandleHT->hPhaseShiftCircularMean5_1 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum3 * wCosSum1) + (wSinSum3 * wSinSum1);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum3 * wCosSum1) - (wSinSum1 * wCosSum3);

          pHandleHT->hPhaseShiftCircularMean1_3 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg1_3 = pHandleHT->hPhaseShiftCircularMean1_3 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum2 * wCosSum3) + (wSinSum2 * wSinSum3);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum2 * wCosSum3) - (wSinSum3 * wCosSum2);

          pHandleHT->hPhaseShiftCircularMean3_2 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg3_2 = pHandleHT->hPhaseShiftCircularMean3_2 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum6 * wCosSum2) + (wSinSum6 * wSinSum2);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum6 * wCosSum2) - (wSinSum2 * wCosSum6);

          pHandleHT->hPhaseShiftCircularMean2_6 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg2_6 = pHandleHT->hPhaseShiftCircularMean2_6 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum4 * wCosSum6) + (wSinSum4 * wSinSum6);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum4 * wCosSum6) - (wSinSum6 * wCosSum4);

          pHandleHT->hPhaseShiftCircularMean6_4 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg6_4 = pHandleHT->hPhaseShiftCircularMean6_4 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum5 * wCosSum4) + (wSinSum5 * wSinSum4);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum5 * wCosSum4) - (wSinSum4 * wCosSum5);

          pHandleHT->hPhaseShiftCircularMean4_5 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg4_5 = pHandleHT->hPhaseShiftCircularMean4_5 * 180 / 32768;

          /*transition for negative direction measurements*/
          ShiftAngleCnt = 0;
          pHandleHT->edgeAngleDirPos = false;
          pHandleHT->userWantsToRestart = true;
          pHandleHT->sm_state = HT_RST;
        }
        /*negative direction*/
        else
        {
          /*Phase shift at state 5 for negative direction*/
          pHandleHT->hPhaseShiftCircularMeanNeg = MCM_PhaseComputation(wCosSum4, wSinSum4);

          pHandleHT->hPhaseShiftCircularMeanNegDeg = pHandleHT->hPhaseShiftCircularMeanNeg * 180 / 32768;
          if ( pHandleHT->hPhaseShiftCircularMeanNegDeg < 0)
          {
            pHandleHT->hPhaseShiftCircularMeanNegDeg += 360;
          }

          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum4 * wCosSum5) + (wSinSum4 * wSinSum5);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum4 * wCosSum5) - (wSinSum5 * wCosSum4);

          pHandleHT->hPhaseShiftCircularMean5_4 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg5_4 = pHandleHT->hPhaseShiftCircularMean5_4 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum6 * wCosSum4) + (wSinSum6 * wSinSum4);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum6 * wCosSum4) - (wSinSum4 * wCosSum6);

          pHandleHT->hPhaseShiftCircularMean4_6 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg4_6 = pHandleHT->hPhaseShiftCircularMean4_6 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum2 * wCosSum6) + (wSinSum2 * wSinSum6);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum2 * wCosSum6) - (wSinSum6 * wCosSum2);

          pHandleHT->hPhaseShiftCircularMean6_2 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg6_2 = pHandleHT->hPhaseShiftCircularMean6_2 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum3 * wCosSum2) + (wSinSum3 * wSinSum2);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum3 * wCosSum2) - (wSinSum2 * wCosSum3);

          pHandleHT->hPhaseShiftCircularMean2_3 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg2_3 = pHandleHT->hPhaseShiftCircularMean2_3 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum1 * wCosSum3) + (wSinSum1 * wSinSum3);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum1 * wCosSum3) - (wSinSum3 * wCosSum1);

          pHandleHT->hPhaseShiftCircularMean3_1 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg3_1 = pHandleHT->hPhaseShiftCircularMean3_1 * 180 / 32768;


          /*cos(a - b) = cos a cos b + sin a sin b*/
          pHandleHT->wCosMean = (wCosSum5 * wCosSum1) + (wSinSum5 * wSinSum1);
          /*sin(a - b) = sin a cos b - sin b cos a*/
          pHandleHT->wSinMean = (wSinSum5 * wCosSum1) - (wSinSum1 * wCosSum5);

          pHandleHT->hPhaseShiftCircularMean1_5 = MCM_PhaseComputation( pHandleHT->wCosMean, pHandleHT->wSinMean);
          pHandleHT->hPhaseShiftCircularMeanDeg1_5 = pHandleHT->hPhaseShiftCircularMean1_5 * 180 / 32768;

          pHandleHT->sm_state = HT_RESULT;
        }
      }
      break;

      case HT_RST:
      {
        if ( pHandleHT->userWantsToRestart == true )
        {
          HT_Init( pHandleHT, true );
        }
        else
        {
          HT_Init( pHandleHT, false );
        }
      }
      break;

      case HT_RESULT:
      {
        /*Waiting for the GUI to get the data: PhaseShift + Placement*/
        if ( pHandleHT->HT_Start == 0 )
        {
          pHandleHT->pMCI->State=STOP;
          HT_Init( pHandleHT, false );
        }
      }
      break;

      default:
        break;
    }
}

/**
  * @brief  It is used to calculate the instantaneous difference between the
  *             the PLL and the Hall Sensors electrical angles.
  * @param  pHandleHT pointer on related component instance.
  * @retval none
  */
void HT_GetPhaseShift( HT_Handle_t * pHandleHT )
{
  MCI_State_t MCI_State = MCI_GetSTMState ( pHandleHT->pMCI );
  switch ( pHandleHT->sm_state )
  {
    case HT_GET_ANGLE_EDGE:
    {
      if ( MCI_State == RUN )
      {
        pHandleHT->hPhaseShiftInstantaneous = pHandleHT->pSTO_PLL_M1->_Super.hElAngle;
        pHandleHT->sm_state = HT_CALC_EDGE_ANGLE;
      }
    }
    default:
    break;
  }
}
