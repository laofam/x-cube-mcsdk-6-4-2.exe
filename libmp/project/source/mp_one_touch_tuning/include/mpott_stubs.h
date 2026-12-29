/* Minimal stub headers for rebuilding mp_one_touch_tuning.o (binary equality target).
 * Every type below is laid out so that the field offsets hit by the original object
 * (ott_armv7.dis) match:
 *  - OTT_Handle_t / OTT_Params_t / OTT_State_t: 6.2 public header layout, verified
 *    against the 6.4.2 disassembly (all accesses listed in README_mpott.md).
 *  - RampExtMngr_Handle_t: 6.2 layout (FrequencyHz@0 used by OTT_Init / OTT_MF).
 *  - PID_Handle_t: 6.2 layout; OTT_MF writes hUpperOutputLimit@0x14 / hLowerOutputLimit@0x16.
 *  - FOCVars_t: 6.2 layout as far as it is used here (IqdHF.q@8, Iqd.q@0x0c) but with a
 *    ONE-BYTE field at 0x20: the original OTT_SR / OTT_IDLE do STRB [pFOCVars,#0x20].
 *    In the 6.1.2 / 6.2 headers 0x20 is int16 hElAngle and the byte bDriveInput is at
 *    0x24, so the 6.4.2 stub has moved the drive-input byte before hElAngle.
 */
#ifndef MPOTT_STUBS_H
#define MPOTT_STUBS_H
#include <stdint.h>
#include <stdbool.h>

/* ---- motor control types (short enums => 1 byte) ---- */
typedef enum {
  MCM_OBSERVING_MODE = 0, MCM_OPEN_LOOP_VOLTAGE_MODE, MCM_OPEN_LOOP_CURRENT_MODE,
  MCM_SPEED_MODE, MCM_TORQUE_MODE, MCM_PROFILING_MODE, MCM_SHORTED_MODE,
  MCM_POSITION_MODE, MCM_MODE_NUM
} MC_ControlMode_t;

typedef struct { int16_t q; int16_t d; } qd_t;
typedef struct { int16_t a; int16_t b; } ab_t;
typedef struct { int16_t alpha; int16_t beta; } alphabeta_t;

typedef enum { CURRENT_REF_MODE = 0, VOLTAGE_REF_MODE } CurrRefSource_t;

typedef struct {
  ab_t Iab;              /* 0x00 */
  alphabeta_t Ialphabeta; /* 0x04 */
  qd_t IqdHF;            /* 0x08 */
  qd_t Iqd;              /* 0x0c */
  qd_t Iqdref;           /* 0x10 */
  int16_t UserIdref;     /* 0x14 */
  qd_t Vqd;              /* 0x16 */
  alphabeta_t Valphabeta;/* 0x1a */
  int16_t hTeref;        /* 0x1e */
  CurrRefSource_t bDriveInput; /* 0x20 (one byte in 6.4.2, see file comment) */
  int16_t hElAngle;      /* 0x22 */
  uint16_t hCodeError;   /* 0x24 */
} FOCVars_t;

/* ---- PID (6.2 layout) ---- */
typedef struct {
  int16_t hDefKpGain;          /* 0x00 */
  int16_t hDefKiGain;
  int16_t hKpGain;
  int16_t hKiGain;
  int32_t wIntegralTerm;       /* 0x08 */
  int32_t wUpperIntegralLimit;
  int32_t wLowerIntegralLimit;
  int16_t hUpperOutputLimit;   /* 0x14 */
  int16_t hLowerOutputLimit;   /* 0x16 */
  uint16_t hKpDivisor;         /* 0x18 */
  uint16_t hKiDivisor;
  uint16_t hKpDivisorPOW2;     /* 0x1c */
  uint16_t hKiDivisorPOW2;
  int16_t hDefKdGain;          /* 0x20 */
  int16_t hKdGain;
  uint16_t hKdDivisor;         /* 0x24 */
  uint16_t hKdDivisorPOW2;
  int32_t wPrevProcessVarError;/* 0x28 */
} PID_Handle_t;
void PID_SetKP(PID_Handle_t *pHandle, int16_t hKpGain);
void PID_SetKI(PID_Handle_t *pHandle, int16_t hKiGain);
void PID_SetKPDivisorPOW2(PID_Handle_t *pHandle, uint16_t hKpDivisorPOW2);
void PID_SetKIDivisorPOW2(PID_Handle_t *pHandle, uint16_t hKiDivisorPOW2);
uint16_t PID_GetKIDivisor(PID_Handle_t *pHandle);
void PID_SetLowerIntegralTermLimit(PID_Handle_t *pHandle, int32_t wLowerLimit);
void PID_SetUpperIntegralTermLimit(PID_Handle_t *pHandle, int32_t wUpperLimit);

/* ---- speed / torque controller (opaque) ---- */
typedef struct { uint8_t dummy; } SpeednTorqCtrl_Handle_t;
void STC_SetControlMode(SpeednTorqCtrl_Handle_t *pHandle, MC_ControlMode_t bMode);
bool STC_ExecRamp(SpeednTorqCtrl_Handle_t *pHandle, int16_t hTargetFinal, uint32_t hDurationms);

/* ---- speed sensor (opaque) ---- */
typedef struct { uint8_t dummy; } SpeednPosFdbk_Handle_t;
int16_t SPD_GetAvrgMecSpeedUnit(const SpeednPosFdbk_Handle_t *pHandle);

/* ---- extended ramp manager (6.2 layout, 24 bytes) ---- */
typedef struct {
  uint32_t FrequencyHz;    /* 0x00 */
  int32_t TargetFinal;     /* 0x04 */
  int32_t Ext;             /* 0x08 */
  uint32_t RampRemainingStep; /* 0x0c */
  int32_t IncDecAmount;    /* 0x10 */
  uint32_t ScalingFactor;  /* 0x14 */
} RampExtMngr_Handle_t;
void REMNG_Init(RampExtMngr_Handle_t *pHandle);
int32_t REMNG_Calc(RampExtMngr_Handle_t *pHandle);
bool REMNG_ExecRamp(RampExtMngr_Handle_t *pHandle, int32_t TargetFinal, uint32_t Durationms);
bool REMNG_RampCompleted(const RampExtMngr_Handle_t *pHandle);
extern RampExtMngr_Handle_t RampExtMngrParamsOTT;

/* ---- one touch tuning ---- */
typedef const struct {
  RampExtMngr_Handle_t rampExtMngrParams; /* 0x00 */
  float fBWdef;                           /* 0x18 */
  float fMeasWin;                         /* 0x1c */
  uint8_t bPolesPairs;                    /* 0x20 */
  uint16_t hMaxPositiveTorque;            /* 0x22 */
  float fCurrtRegStabTimeSec;             /* 0x24 */
  float fOttLowSpeedPerc;                 /* 0x28 */
  float fOttHighSpeedPerc;                /* 0x2c */
  float fSpeedStabTimeSec;                /* 0x30 */
  float fTimeOutSec;                      /* 0x34 */
  float fSpeedMargin;                     /* 0x38 */
  int32_t wNominalSpeed;                  /* 0x3c */
  float spdKp;                            /* 0x40 */
  float spdKi;                            /* 0x44 */
  float spdKs;                            /* 0x48 */
  float fRshunt;                          /* 0x4c */
  float fAmplificationGain;               /* 0x50 */
} OTT_Params_t, *pOTT_Params_t;

typedef enum {
  OTT_IDLE  = 0,
  OTT_NOMINAL_SPEED_DET,
  OTT_DYNAMICS_DET_RAMP_DOWN,
  OTT_DYNAMICS_DET_SET_TORQUE,
  OTT_DYNAMICS_DETECTION,
  OTT_RAMP_DOWN_H_SPEED,
  OTT_H_SPEED_TEST,
  OTT_RAMP_DOWN_L_SPEED,
  OTT_L_SPEED_TEST,
  OTT_TORQUE_STEP,
  OTT_END
} OTT_State_t;

typedef struct {
  SpeednPosFdbk_Handle_t *pSpeedSensor; /* 0x00 */
  FOCVars_t *pFOCVars;                  /* 0x04 */
  PID_Handle_t *pPIDSpeed;              /* 0x08 */
  SpeednTorqCtrl_Handle_t *pSTC;       /* 0x0c */
  RampExtMngr_Handle_t *pREMng;         /* 0x10 */
  int16_t hFDetIq[2];                   /* 0x14 */
  float fFDetOmega[2];                  /* 0x18 */
  float fF;                             /* 0x20 */
  float fOmegaTh;                       /* 0x24 */
  float fTau;                           /* 0x28 */
  float fJ;                             /* 0x2c */
  float fBW;                            /* 0x30 */
  OTT_State_t bState;                   /* 0x34 */
  int32_t wIqsum;                       /* 0x38 */
  int32_t wSpeed01Hzsum;                /* 0x3c */
  uint16_t hIqCnt;                      /* 0x40 */
  int32_t wCnt;                         /* 0x44 */
  int16_t hSpeed01HzMean;               /* 0x48 */
  int16_t hSpeed01HzDelta;              /* 0x4a */
  uint16_t hCurRegStabCnt;              /* 0x4c */
  uint16_t hJdetCnt;                    /* 0x4e */
  float fEstNominalSpdRPM;              /* 0x50 */
  int16_t hIqNominal;                   /* 0x54 */
  int16_t hIqAcc;                       /* 0x56 */
  int16_t hTargetLRPM;                   /* 0x58 */
  int16_t hTargetHRPM;                  /* 0x5a */
  uint16_t hMeasWinTicks;               /* 0x5c */
  uint16_t hCurRegStabTks;              /* 0x5e */
  uint16_t hSpeedStabTks;               /* 0x60 */
  bool bPI_Tuned;                       /* 0x62 */
  float fKp;                            /* 0x64 */
  float fKi;                            /* 0x68 */
  int8_t stabCnt;                       /* 0x6c */
  float fSpeed;                         /* 0x70 */
  uint16_t hTimeOutTks;                 /* 0x74 */
  uint8_t bPolesPairs;                  /* 0x76 */
  uint16_t hMaxPositiveTorque;          /* 0x78 */
  float fRPMTh;                        /* 0x7c */
  int32_t wNominalSpeed;                /* 0x80 */
  float spdKp;                          /* 0x84 */
  float spdKi;                          /* 0x88 */
  float spdKs;                          /* 0x8c */
  float spdIntTerm;                     /* 0x90 */
  float spdAntiWindTerm;                /* 0x94 */
  float fKe;                            /* 0x98 */
  pOTT_Params_t pOTT_Params_str;        /* 0x9c */
} OTT_Handle_t;

void OTT_Init(OTT_Handle_t *pHandle);
void OTT_Clear(OTT_Handle_t *pHandle);
void OTT_Stop(OTT_Handle_t *pHandle);
void OTT_MF(OTT_Handle_t *pHandle);
void OTT_SR(OTT_Handle_t *pHandle);
void OTT_ForceTuning(OTT_Handle_t *pHandle);
float OTT_fGetNominalSpeedRPM(OTT_Handle_t *pHandle);

#endif /* MPOTT_STUBS_H */
