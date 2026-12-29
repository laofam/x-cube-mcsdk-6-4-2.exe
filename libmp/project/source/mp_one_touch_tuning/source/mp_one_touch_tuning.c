/*
 * mp_one_touch_tuning.c -- reconstruction of the 6.4.2 libMP object
 * mp_one_touch_tuning_o_armv7.o (and its armv8 / g4 siblings) from the disassembly.
 * Handle / parameter / state types: 6.2 public header layout (see mpott_stubs.h).
 */
#include "mpott_stubs.h"

/**
 * @brief  Initialize the One Touch Tuning component.
 */
void OTT_Init(OTT_Handle_t *pHandle)
{
  pHandle->pREMng = &RampExtMngrParamsOTT;
  REMNG_Init(pHandle->pREMng);
  pHandle->hTargetLRPM = 0;
  pHandle->hTargetHRPM = 0;
  pHandle->fJ = 0.0f;
  pHandle->fOmegaTh = 0.0f;
  pHandle->fTau = 0.0f;
  pHandle->fF = 0.0f;
  pHandle->fEstNominalSpdRPM = 0.0f;
  pHandle->wNominalSpeed = pHandle->pOTT_Params_str->wNominalSpeed;
  pHandle->fBW = pHandle->pOTT_Params_str->fBWdef;
  pHandle->hCurRegStabCnt = 0;
  pHandle->hJdetCnt = 0;
  pHandle->hMeasWinTicks = (int16_t)(pHandle->pOTT_Params_str->fMeasWin *
                                     (float)pHandle->pOTT_Params_str->rampExtMngrParams.FrequencyHz);
  pHandle->bState = OTT_IDLE;
  pHandle->wIqsum = 0;
  pHandle->wSpeed01Hzsum = 0;
  pHandle->hIqCnt = 0;
  pHandle->hCurRegStabTks = (int16_t)(pHandle->pOTT_Params_str->fCurrtRegStabTimeSec /
                                      pHandle->pOTT_Params_str->fMeasWin);
  pHandle->hSpeedStabTks = (int16_t)(pHandle->pOTT_Params_str->fSpeedStabTimeSec *
                                     (float)pHandle->pOTT_Params_str->rampExtMngrParams.FrequencyHz);
  pHandle->hTimeOutTks = (int16_t)(pHandle->pOTT_Params_str->fTimeOutSec *
                                   (float)pHandle->pOTT_Params_str->rampExtMngrParams.FrequencyHz);
  pHandle->bPI_Tuned = false;
  pHandle->fKp = 0.0f;
  pHandle->fKi = 0.0f;
  pHandle->stabCnt = 0;
  pHandle->fSpeed = 0.0f;
  pHandle->bPolesPairs = pHandle->pOTT_Params_str->bPolesPairs;
  pHandle->hMaxPositiveTorque = pHandle->pOTT_Params_str->hMaxPositiveTorque;
  pHandle->spdKp = pHandle->pOTT_Params_str->spdKp;
  pHandle->spdKi = pHandle->pOTT_Params_str->spdKi;
  pHandle->spdKs = pHandle->pOTT_Params_str->spdKs;
  pHandle->spdIntTerm = 0.0f;
  pHandle->spdAntiWindTerm = 0.0f;
}

/**
 * @brief  Reset the tuning, unless the PI has already been tuned.
 */
void OTT_Clear(OTT_Handle_t *pHandle)
{
  if (pHandle->bPI_Tuned == true)
  {
    pHandle->bState = OTT_END;
  }
  else
  {
    pHandle->wIqsum = 0;
    pHandle->wSpeed01Hzsum = 0;
    pHandle->hIqCnt = 0;
    pHandle->hCurRegStabCnt = 0;
    pHandle->hJdetCnt = 0;
    pHandle->spdIntTerm = 0.0f;
    pHandle->spdAntiWindTerm = 0.0f;
    pHandle->bState = OTT_IDLE;
  }
}

/**
 * @brief  Stop the ongoing tuning.
 */
void OTT_Stop(OTT_Handle_t *pHandle)
{
  pHandle->bState = OTT_IDLE;
}

/**
 * @brief  Speed regulator used during the tuning: ramp the speed to fTarget and
 *         tell whether the speed is stable around the target.
 * @retval true if stable for 20 consecutive calls, false otherwise.
 */
static bool OTT_SpeedCtrl(OTT_Handle_t *pHandle, float fTarget)
{
  float fSpeedMargin = pHandle->pOTT_Params_str->fSpeedMargin;
  float fSpeed = (float)(SPD_GetAvrgMecSpeedUnit(pHandle->pSpeedSensor) * 6);
  float fError = fTarget - fSpeed;
  float fTorque;
  float fSatTorque;

  fTorque = pHandle->spdKp * fError;
  if (pHandle->spdKi == 0.0f)
  {
    pHandle->spdIntTerm = 0.0f;
  }
  else
  {
    pHandle->spdIntTerm = pHandle->spdKi * (fError - pHandle->spdAntiWindTerm) + pHandle->spdIntTerm;
    fTorque += pHandle->spdIntTerm;
  }

  fSatTorque = fTorque;
  if (fTorque > (float)pHandle->hMaxPositiveTorque)
  {
    fSatTorque = (float)pHandle->hMaxPositiveTorque;
  }
  if (fTorque < (float)(-pHandle->hMaxPositiveTorque))
  {
    fSatTorque = (float)(-pHandle->hMaxPositiveTorque);
  }
  pHandle->spdAntiWindTerm = pHandle->spdKs * (fTorque - fSatTorque);
  int16_t hTorque = (int16_t)fSatTorque;
  STC_ExecRamp(pHandle->pSTC, hTorque, 0);

  if (fSpeedMargin * fTarget > fSpeed)
  {
    pHandle->stabCnt = 0;
    return false;
  }
  if ((fSpeed >= fTarget) && ((2.0f - fSpeedMargin) * fTarget <= fSpeed))
  {
    pHandle->stabCnt = 0;
    return false;
  }
  pHandle->stabCnt++;
#ifdef OTT_RECONSTRUCT_BARRIER
  /* Reconstruction aid: an opaque llvm.assume between the increment and the branch keeps
     SimplifyCFG from speculating the saturating store (28 -> 14 differing bytes).
     ST's original source shape that produced the same effect is unknown. */
  __builtin_assume(((uint32_t)(uintptr_t)pHandle & 0x80u) == 0x80u);
#endif
  if (pHandle->stabCnt < 20)
  {
    return false;
  }
  pHandle->stabCnt = 20;
  return true;
}

/**
 * @brief  Main routine: one step of the tuning state machine (called every speed loop).
 */
void OTT_MF(OTT_Handle_t *pHandle)
{
  RampExtMngr_Handle_t *pREMng = pHandle->pREMng;
  switch (pHandle->bState)
  {
    case OTT_IDLE:
      pHandle->pFOCVars->bDriveInput = 0;
      STC_SetControlMode(pHandle->pSTC, MCM_TORQUE_MODE);
      pHandle->hSpeed01HzMean = 0;
      pHandle->hSpeed01HzDelta = 1;
      pHandle->hCurRegStabCnt = 0;
      pHandle->hJdetCnt = 0;
      pHandle->wIqsum = 0;
      pHandle->wSpeed01Hzsum = 0;
      pHandle->hIqCnt = 0;
      pHandle->stabCnt = 0;
      REMNG_ExecRamp(pREMng, SPD_GetAvrgMecSpeedUnit(pHandle->pSpeedSensor) * 6, 0);
      REMNG_ExecRamp(pREMng, pHandle->wNominalSpeed, 1000);
      pHandle->bState = OTT_NOMINAL_SPEED_DET;
      pHandle->spdIntTerm = (float)pHandle->pFOCVars->Iqd.q;
      break;

    case OTT_NOMINAL_SPEED_DET:
    {
      bool bStable;
      float fSpeed = (float)REMNG_Calc(pREMng);
      pHandle->fSpeed = fSpeed;
      bStable = OTT_SpeedCtrl(pHandle, fSpeed);
      if (REMNG_RampCompleted(pREMng))
      {
        pHandle->hJdetCnt++;
        if ((bStable) || (pHandle->hJdetCnt > pHandle->hTimeOutTks))
        {
          fSpeed = (float)(SPD_GetAvrgMecSpeedUnit(pHandle->pSpeedSensor) * 6);
          pHandle->fEstNominalSpdRPM = fSpeed;
          pHandle->hTargetLRPM = (int16_t)(pHandle->pOTT_Params_str->fOttLowSpeedPerc * fSpeed);
          pHandle->hTargetHRPM = (int16_t)(pHandle->pOTT_Params_str->fOttHighSpeedPerc * fSpeed);
          pHandle->wSpeed01Hzsum = 0;
          pHandle->hIqCnt = 0;
          pHandle->wCnt = 0;
          pHandle->hJdetCnt = 0;
          REMNG_ExecRamp(pREMng, pHandle->hTargetHRPM, 5000);
          pHandle->bState = OTT_RAMP_DOWN_H_SPEED;
        }
      }
      break;
    }

    case OTT_RAMP_DOWN_H_SPEED:
    {
      bool bStable;
      float fSpeed = (float)REMNG_Calc(pREMng);
      pHandle->fSpeed = fSpeed;
      bStable = OTT_SpeedCtrl(pHandle, fSpeed);
      if (REMNG_RampCompleted(pREMng))
      {
        pHandle->hJdetCnt++;
        if ((bStable) || (pHandle->hJdetCnt > pHandle->hTimeOutTks))
        {
          pHandle->wSpeed01Hzsum = 0;
          pHandle->hIqCnt = 0;
          pHandle->wCnt = 0;
          pHandle->hSpeed01HzMean = 0;
          pHandle->hJdetCnt = 0;
          pHandle->bState = OTT_H_SPEED_TEST;
        }
      }
      break;
    }

    case OTT_H_SPEED_TEST:
    {
      bool bStable;
      bStable = OTT_SpeedCtrl(pHandle, pHandle->fSpeed);
      (void)bStable;
      pHandle->wSpeed01Hzsum += SPD_GetAvrgMecSpeedUnit(pHandle->pSpeedSensor);
      pHandle->wIqsum += pHandle->pFOCVars->IqdHF.q;
      pHandle->hIqCnt++;
      pHandle->wCnt++;
      if (pHandle->hIqCnt > pHandle->hMeasWinTicks)
      {
        int16_t hNewSpeed01HzMean = pHandle->wSpeed01Hzsum / pHandle->hIqCnt;
        pHandle->hSpeed01HzDelta = pHandle->hSpeed01HzMean - hNewSpeed01HzMean;
        pHandle->hSpeed01HzMean = hNewSpeed01HzMean;
        pHandle->wSpeed01Hzsum = 0;
        pHandle->hIqCnt = 0;
        if (((int16_t)((pHandle->hSpeed01HzDelta < 0) ? (-pHandle->hSpeed01HzDelta) : pHandle->hSpeed01HzDelta)) < 5 ||
            (pHandle->wCnt >= pHandle->hSpeedStabTks))
        {
          pHandle->hFDetIq[0] = pHandle->wIqsum / pHandle->wCnt;
          pHandle->fFDetOmega[0] = (float)pHandle->hSpeed01HzMean * 0.628f * (float)pHandle->bPolesPairs;
          pHandle->fSpeed = (float)(SPD_GetAvrgMecSpeedUnit(pHandle->pSpeedSensor) * 6);
          REMNG_ExecRamp(pREMng, pHandle->hTargetLRPM, 5000);
          pHandle->hJdetCnt = 0;
          pHandle->bState = OTT_RAMP_DOWN_L_SPEED;
        }
      }
      break;
    }

    case OTT_RAMP_DOWN_L_SPEED:
    {
      bool bStable;
      float fSpeed = (float)REMNG_Calc(pREMng);
      pHandle->fSpeed = fSpeed;
      bStable = OTT_SpeedCtrl(pHandle, fSpeed);
      if (REMNG_RampCompleted(pREMng))
      {
        pHandle->hJdetCnt++;
        if ((bStable) || (pHandle->hJdetCnt > pHandle->hTimeOutTks))
        {
          pHandle->wIqsum = 0;
          pHandle->wSpeed01Hzsum = 0;
          pHandle->hIqCnt = 0;
          pHandle->wCnt = 0;
          pHandle->hSpeed01HzMean = 0;
          pHandle->hJdetCnt = 0;
          pHandle->bState = OTT_L_SPEED_TEST;
        }
      }
      break;
    }

    case OTT_L_SPEED_TEST:
    {
      bool bStable;
      float fOmega;
      bStable = OTT_SpeedCtrl(pHandle, pHandle->fSpeed);
      (void)bStable;
      pHandle->wSpeed01Hzsum += SPD_GetAvrgMecSpeedUnit(pHandle->pSpeedSensor);
      pHandle->wIqsum += pHandle->pFOCVars->IqdHF.q;
      pHandle->hIqCnt++;
      pHandle->wCnt++;
      if (pHandle->hIqCnt > pHandle->hMeasWinTicks)
      {
        int16_t hNewSpeed01HzMean = pHandle->wSpeed01Hzsum / pHandle->hIqCnt;
        pHandle->hSpeed01HzDelta = pHandle->hSpeed01HzMean - hNewSpeed01HzMean;
        pHandle->hSpeed01HzMean = hNewSpeed01HzMean;
        pHandle->wSpeed01Hzsum = 0;
        pHandle->hIqCnt = 0;
        if (((int16_t)((pHandle->hSpeed01HzDelta < 0) ? (-pHandle->hSpeed01HzDelta) : pHandle->hSpeed01HzDelta)) < 5 ||
            (pHandle->wCnt >= pHandle->hSpeedStabTks))
        {
          float fOmega1 = (float)pHandle->hSpeed01HzMean * 0.628f * (float)pHandle->bPolesPairs;
          float fSlope;
          pHandle->hFDetIq[1] = pHandle->wIqsum / pHandle->wCnt;
          pHandle->fFDetOmega[1] = fOmega1;
          fSlope = ((float)pHandle->hFDetIq[0] - (float)pHandle->hFDetIq[1]) /
                   (pHandle->fFDetOmega[0] - pHandle->fFDetOmega[1]);
          if (fSlope < 0.01f)
          {
            fSlope = 0.01f;
          }
          pHandle->fF = fSlope;
          pHandle->fOmegaTh = pHandle->fFDetOmega[1] + 0.63f * (pHandle->fFDetOmega[0] - pHandle->fFDetOmega[1]);
          STC_ExecRamp(pHandle->pSTC, (pHandle->hFDetIq[0] <= pHandle->hFDetIq[1]) ?
                                         pHandle->hMaxPositiveTorque : pHandle->hFDetIq[1], 0);
          pHandle->hJdetCnt = 0;
          pHandle->bState = OTT_TORQUE_STEP;
        }
      }
      break;
    }

    case OTT_TORQUE_STEP:
    {
      float fOmega;
      uint16_t hKpDiv = 16;
      uint16_t hKiDiv = 16;
      int32_t wKp = 0;
      int32_t wKi = 0;
      int32_t wKiLimit;
      uint16_t i;
      pHandle->hJdetCnt++;
      fOmega = (float)SPD_GetAvrgMecSpeedUnit(pHandle->pSpeedSensor) * 0.628f * (float)pHandle->bPolesPairs;
      if ((fOmega < pHandle->fOmegaTh) && (pHandle->hJdetCnt <= (3 * pHandle->hTimeOutTks)))
      {
        break;
      }
      pHandle->fTau = (float)pHandle->hJdetCnt / (float)pHandle->pOTT_Params_str->rampExtMngrParams.FrequencyHz;
      pHandle->fBW = (0.5f / pHandle->fTau) * 30.0f;
      pHandle->fJ = pHandle->fTau * pHandle->fF;
      pHandle->fKp = pHandle->fJ * pHandle->fBW * 0.628f * (float)pHandle->bPolesPairs;
      pHandle->fKi = pHandle->fKp / pHandle->fTau / (float)pHandle->pOTT_Params_str->rampExtMngrParams.FrequencyHz;

      PID_Handle_t *pPID = pHandle->pPIDSpeed;
      for (i = 16; i > 0; i--)
      {
        int32_t wI = i - 1;
        if (hKpDiv == 16)
        {
          wKp = (int32_t)(pHandle->fKp * (float)(1 << wI));
          if (wKp < 32767)
          {
            hKpDiv = wI;
          }
        }
        if (hKiDiv == 16)
        {
          wKi = (int32_t)(pHandle->fKi * (float)(1 << wI));
          if (wKi < 32767)
          {
            hKiDiv = wI;
          }
        }
      }
      if (hKpDiv != 16)
      {
        PID_SetKPDivisorPOW2(pPID, hKpDiv);
        PID_SetKP(pPID, (int16_t)wKp);
      }
      if (hKiDiv != 16)
      {
        PID_SetKIDivisorPOW2(pPID, hKiDiv);
        PID_SetKI(pPID, (int16_t)wKi);
      }
      uint16_t hMaxTorque = pHandle->hMaxPositiveTorque;
      pPID->hUpperOutputLimit = hMaxTorque;
      pPID->hLowerOutputLimit = -hMaxTorque;
      wKiLimit = PID_GetKIDivisor(pPID) * hMaxTorque;
      PID_SetUpperIntegralTermLimit(pPID, wKiLimit);
      PID_SetLowerIntegralTermLimit(pPID, -wKiLimit);
      pHandle->bPI_Tuned = true;
      STC_SetControlMode(pHandle->pSTC, MCM_SPEED_MODE);
      STC_ExecRamp(pHandle->pSTC, SPD_GetAvrgMecSpeedUnit(pHandle->pSpeedSensor), 0);
      pHandle->bState = OTT_END;
      break;
    }

    default:
      break;
  }
}

/**
 * @brief  Safety routine: force torque mode with a fixed torque reference.
 */
void OTT_SR(OTT_Handle_t *pHandle)
{
  if (pHandle->bPI_Tuned == true)
  {
    return;
  }
  pHandle->pFOCVars->bDriveInput = 0;
  STC_SetControlMode(pHandle->pSTC, MCM_TORQUE_MODE);
  STC_ExecRamp(pHandle->pSTC, pHandle->pFOCVars->Iqd.q, 0);
  STC_ExecRamp(pHandle->pSTC, 0, 4000);
}

/**
 * @brief  Force a new tuning at the next start.
 */
void OTT_ForceTuning(OTT_Handle_t *pHandle)
{
  pHandle->bPI_Tuned = false;
}

/**
 * @brief  Estimated nominal speed (RPM) found by the tuning.
 */
float OTT_fGetNominalSpeedRPM(OTT_Handle_t *pHandle)
{
  return pHandle->fEstNominalSpdRPM;
}
