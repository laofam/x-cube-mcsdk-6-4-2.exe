#ifndef MPSCC_STUBS_H
#define MPSCC_STUBS_H
/*
 * mpscc_stubs.h -- reconstruction support header for mp_self_com_ctrl.c
 * (ST X-CUBE-MCSDK 6.4.2 closed-source libMP member).
 *
 * All struct offsets below were verified against the original objects
 * orig_mp/mp_self_com_ctrl_o_{armv7,armv8,g4}.o (field access offsets in the
 * disassembly). External prototypes are the same set the original relocation table imports.
 */
#include <stdint.h>
#include <stdbool.h>

/* ---- external API (imported symbols) ---------------------------------- */
typedef struct REMNG_Handle_t { uint32_t w[8]; } RampExtMngr_Handle_t;
void REMNG_Init(RampExtMngr_Handle_t *pREMng);

typedef struct { /* SpeedSensor handle */
  uint16_t wElToMecRatio;          /* 0x00 */
  /* opaque tail */
} SPD_Handle_t;

/* short enums (-fshort-enums => 1 byte) as in the SDK */
typedef enum { CURRENT_REF_MODE = 0, VOLTAGE_REF_MODE } CurrRefSource_t;

typedef struct { int16_t q; int16_t d; } qd_t;
typedef struct { int16_t alpha; int16_t beta; } alphabeta_t;

/* 6.4.2 FOCVars_t layout (same as the OTT stub, verified by KeDetection reads:
 * IqdHF.q@0x08 signed, Iqdref.d@0x12 signed, UserIdref@0x14 signed) */
typedef struct {
  int16_t hIa;                  /* 0x00 */
  int16_t hIb;                  /* 0x02 */
  alphabeta_t Ialphabeta;       /* 0x04 */
  qd_t IqdHF;                   /* 0x08 */
  qd_t Iqd;                     /* 0x0c */
  qd_t Iqdref;                  /* 0x10 */
  int16_t UserIdref;            /* 0x14 */
  qd_t Vqd;                     /* 0x16 */
  alphabeta_t Valphabeta;       /* 0x1a */
  int16_t hTeref;               /* 0x1e */
  CurrRefSource_t bDriveInput;  /* 0x20 (one byte in 6.4.2) */
  int16_t hElAngle;             /* 0x22 */
  uint16_t hCodeError;          /* 0x24 */
} FOCVars_t;

/* speed/position feedback block shared by the SPD handles (KeDetection reads
 * hElAngleDpp@+2 and hElAngle@+6 through the pointer at SCC+0x04, both unsigned) */
typedef struct {
  int16_t hAvrgElSpeedDpp;      /* 0x00 */
  uint16_t hElAngleDpp;         /* 0x02 */
  int16_t hMecAngle;            /* 0x04 */
  uint16_t hElAngle;            /* 0x06 */
} SpeednPosFdbk_t;

/* Revup controller handle, as far as KeDetection touches it: h04 (16-bit store),
 * w08 (32-bit store) and p6c (a SPD_Handle_t* at 0x6c) */
typedef struct {
  uint8_t pad00[0x04];
  uint16_t h04;                  /* 0x04 */
  uint16_t pad06;                /* 0x06 */
  uint32_t w08;                  /* 0x08 */
  uint8_t pad0c[0x6c - 0x0c];
  SPD_Handle_t *p6c;             /* 0x6c */
} RUC_Handle_t;

typedef struct {
  uint8_t pad00[0x2a];             /* 0x00..0x29 */
  int16_t hKpGain;                 /* 0x2a */
  int16_t hKpDivisorPOW2;          /* 0x2c */
} PID_Handle_t;

typedef struct {
  uint8_t pad00[0x78];             /* 0x00..0x77 */
  int16_t hUpperOutputLimit_0x78;  /* 0x78 */
} STC_Limits_t;

typedef struct {
  uint8_t pad00;                    /* 0x00 */
  uint8_t State;                    /* 0x01 (MCI STM state, byte) */
  uint8_t pad02[0x02];              /* 0x02..0x03 */
  int16_t hFDetIErrInt1;            /* 0x04 */
  int16_t hFDetIErrInt2;            /* 0x06 */
  int16_t hFDetIErrInt3;            /* 0x08 */
  int16_t hFDetIErrInt4;            /* 0x0a */
  int16_t hFDetIErrInt5;            /* 0x0c */
  uint8_t bIqdHFq_0x11;            /* 0x11 */
  uint8_t b8_0x13;                  /* 0x13 */
} MCI_Handle_t;

typedef struct {
  uint8_t pad00[0x11];
  uint8_t b11_0x11;                /* 0x11 */
  uint8_t pad12;
  uint8_t b13_0x13;                /* 0x13 */
  uint8_t b14_0x14;                /* 0x14 */
} OTT_Handle_t;

typedef struct {
  uint8_t pad00[0x14];            /* 0x00..0x13 */
  const void *pX14;               /* 0x14: points to a block whose [4] is the Park angle */
  uint8_t pad18[0x34 - 0x18];     /* 0x18..0x33 */
  uint8_t bState_0x34;            /* 0x34 */
  uint8_t pad01[0x43];            /* 0x35..0x77 */
  int16_t hUpperOutputLimit_0x78; /* struct 0x78 */
  uint8_t pad7a[0x06];            /* struct 0x7a..0x7f */
  int32_t wNominalSpeed01Hz_0x80; /* struct 0x80 */
} STC_Handle_t;

typedef struct {
  uint8_t bState;                   /* 0x34 */
  uint8_t bIsRunningMEA;            /* 0x138 */
  uint8_t bPBCharacterization;     /* 0x541 */
} SCC_Handle_t;

typedef struct {
  uint8_t b11_0x11;
  uint8_t b13_0x13;
} VSS_Handle_t;

typedef struct {
  uint16_t w00;                    /* 0x00 */
  uint16_t aw02[2];                /* 0x02..0x05 (accessed as 4 bytes at +2) */
  uint16_t aw06[2];                /* 0x06..0x09 */
  uint16_t w0a;                    /* 0x0a */
  int16_t  h0c;                    /* 0x0c */
  uint16_t aw0e[2];                /* 0x0e..0x11 (4 bytes at +0xe) */
} STO_Params_t;

typedef struct {
  uint8_t pad00[0x20];
  uint16_t h20;                    /* 0x20 */
  uint16_t aw22[2];                /* 0x22..0x25 */
  uint16_t aw26[2];                /* 0x26..0x29 */
  uint16_t h2a;                    /* 0x2a */
  uint16_t h2c;                    /* 0x2c */
  int16_t h2e;                     /* 0x2e */
  uint16_t h30;                    /* 0x30 */
  uint16_t h32;                    /* 0x32 */
  uint8_t pad34[0x11c - 0x34];
  uint16_t aw11c[2];                /* 0x11c..0x11f */
} STO_Handle_t;

void STO_ReInit(STO_Handle_t *pHandle, STO_Params_t *pParams);
int16_t STO_PLL_CalcElAngle(STO_Handle_t *pHandle, const void *pLocal);
void STO_PLL_CalcAvrgElSpeedDpp(STO_Handle_t *pHandle);
void VSS_CalcElAngle(SPD_Handle_t *pSPD, int16_t *phElAngle);
uint16_t PWMC_SetPhaseVoltage(void *pPWM, uint32_t wValphabeta);
uint16_t PWMC_RLDetectionModeSetDuty(void *pPWM, uint16_t wDuty);
typedef struct { int16_t q; int16_t d; } qd_pair_t;
int32_t MCM_Clarke(int32_t wIab);
int32_t MCM_Park(int32_t wIalphabeta, int16_t hElAngle);
int32_t MCM_Rev_Park(int32_t wVqd, int16_t hElAngle);
uint32_t Circle_Limitation(void *pCLM, uint32_t wVqd);
int16_t PI_Controller(void *pPID, int16_t hTorqueError);
void REMNG_Calc(RampExtMngr_Handle_t *pREMng);
uint8_t REMNG_RampCompleted(RampExtMngr_Handle_t *pREMng);
void REMNG_StopRamp(RampExtMngr_Handle_t *pREMng);
void REMNG_ExecRamp(RampExtMngr_Handle_t *pREMng, int32_t wTarget, uint16_t hDurationms);
void PID_SetKPDivisorPOW2(PID_Handle_t *pPID, uint16_t hKpDivisorPOW2);
void PID_SetKIDivisorPOW2(PID_Handle_t *pPID, uint16_t hKiDivisorPOW2);
extern uint32_t pwmcHandle[1];
void MC_StopMotor1(void);
float Fitab(const float *pfX, const float *pfY, uint32_t wN);

void PWMC_SwitchOffPWM(void *pPWM);
void PWMC_RLDetectionModeEnable(void *pPWM);
void PWMC_RLDetectionModeDisable(void *pPWM);
void PWMC_RLTurnOnLowSidesAndStart(void *pPWM);
uint16_t PWMC_IsFaultOccurred(void *pPWM);

void MCI_FaultProcessing(MCI_Handle_t *pMCI, uint16_t SW_Fault, uint16_t hFaultCodes);
uint8_t MCI_GetSTMState(MCI_Handle_t *pMCI);
void MCI_StartMotor(MCI_Handle_t *pMCI);
void MCI_FaultAcknowledged(MCI_Handle_t *pMCI);

uint16_t SPD_GetElToMecRatio(SPD_Handle_t *pSPD);
int16_t SPD_GetAvrgMecSpeedUnit(SPD_Handle_t *pSPD);
int16_t SPD_GetElSpeedDpp(SPD_Handle_t *pSPD);

void PID_SetKP(PID_Handle_t *pPID, int16_t hKP);
void PID_SetKI(PID_Handle_t *pPID, int16_t hKI);
int16_t PID_GetKIDivisor(PID_Handle_t *pPID);
void PID_SetIntegralTerm(PID_Handle_t *pPID, int32_t wITerm);

void REMNG_ExecRamp(RampExtMngr_Handle_t *pREMng, int32_t wTarget, uint16_t hDurationms);

void RUC_SetPhaseFinalMecSpeedUnit(void *pRUC, uint8_t bPhase, int32_t wFinalMecSpeed);
void RUC_SetPhaseFinalTorque(void *pRUC, uint8_t bPhase, int16_t hFinalTorque);
void RUC_SetPhaseDurationms(void *pRUC, uint8_t bPhase, int32_t wDurationms);
uint8_t RUC_FirstAccelerationStageReached(void *pRUC);
void VSS_SetMecAcceleration(SPD_Handle_t *pSPD, int16_t hMecAcc, uint16_t hDurationms);
void OTT_ForceTuning(OTT_Handle_t *pOTT);
float MCM_floatToIntBit(float f);
void __aeabi_memclr4(void *ptr, unsigned int n);

/* motor-control integration hooks named in the original relocations */
void MC_AcknowledgeFaultMotor1(void);
void MC_StartMotor1(void);
void MC_StopMotor1(void);

typedef struct {
  uint32_t w4;                      /* 0x00 FrequencyHz */
  uint8_t pad04[0x14];              /* 0x04..0x17 */
  float f18;                         /* 0x18 */
  float f1c;                         /* 0x1c */
  uint8_t pad20[0x04];              /* 0x20..0x23 */
  float f24;                         /* 0x24 */
  float f28;                         /* 0x28 ResistorOffset */
  float f2c;                         /* 0x2c */
  uint8_t pad30[0x02];              /* 0x30..0x31 */
  uint16_t h32;                     /* 0x32 */
  uint16_t h34;                     /* 0x34 */
  uint8_t pad36[0x02];              /* 0x36..0x37 */
  uint32_t w38;                     /* 0x38 */
  uint32_t w3c;                     /* 0x3c */
  uint8_t b40;                      /* 0x40 PBCharacterization */
  uint8_t pad41[0x03];              /* 0x41..0x43 */
  uint32_t w44;                     /* 0x44 */
  uint8_t pad48[0x04];              /* 0x48..0x4b */
  float f4c;                         /* 0x4c */
} SCC_Params_t;

/* ---- SCC handle layout (offsets verified) -----------------------------
 * 0x00 pPWM, 0x08 pFOCVars, 0x0c pMCI, 0x10 pSPD, 0x14/0x18 RUC pair?,
 * 0x1c pVSS?, 0x20 pRUC, 0x28 pPID, 0x2c pSTC, 0x30 pOTT,
 * 0x34 bState, 0x38 pREMng, 0x548 pParams
 */
typedef struct {
  void *pPWM;                       /* 0x00 */
  SpeednPosFdbk_t *pFdbk;           /* 0x04 (speed/angle feedback block) */
  FOCVars_t *pFOCVars;              /* 0x08 */
  MCI_Handle_t *pMCI;               /* 0x0c */
  SPD_Handle_t *pSPD;               /* 0x10 */
  void *pCLM;                       /* 0x14 (circle limitation) */
  PID_Handle_t *pPID3;              /* 0x18 (second PID; SetPhaseVoltage LS block tunes it) */
  PID_Handle_t *pPID2;              /* 0x1c (Id PI) */
  void *pRUC;                       /* 0x20 */
  STO_Handle_t *pSTO;                       /* 0x24 (STO_PLL handle; h114 lives at +0x114) */
  PID_Handle_t *pPID;               /* 0x28 */
  STC_Handle_t *pSTC;               /* 0x2c */
  OTT_Handle_t *pOTT;               /* 0x30 */
  uint8_t bState;                   /* 0x34 */
  uint8_t pad35[0x03];              /* 0x35..0x37 */
  RampExtMngr_Handle_t *pREMng;     /* 0x38 */
  union {
    uint32_t w3c;                    /* 0x3c 4-byte view (STR w3c) */
    struct { uint16_t w3c2; uint16_t h3e_pair; } s3c;   /* 0x3e halfword */
    struct { uint8_t b3c; uint8_t b3d; uint8_t h3e; uint8_t b3f; } s3b;
  } u3c;
  float fIPDfactor;                 /* 0x40 */
  float fRS;                        /* 0x44 */
  float f48;                        /* 0x48 */
  int16_t h4c;                      /* 0x4c */
  float f50;                        /* 0x50 */
  float f54;                        /* 0x54 */
  float f58;                        /* 0x58 */
  float f5c;                        /* 0x5c */
  float f60;                        /* 0x60 */
  float f64;                        /* 0x64 */
  float f68;                        /* 0x68 */
  float f6c;                        /* 0x6c */
  float f70;                        /* 0x70 */
  uint8_t pad74[0x1c];              /* 0x74..0x8f */
  uint8_t b90;                      /* 0x90 */
  uint8_t pad91[0x03];              /* 0x91..0x93 */
  float f94;                        /* 0x94 */
  float f98;                        /* 0x98 */
  uint8_t b9c;                      /* 0x9c */
  uint8_t pad9d[0x02];              /* 0x9d..0x9e */
  uint8_t b9f;                      /* 0x9f */
  uint32_t wA0;                     /* 0xa0 */
  uint32_t wA4;                     /* 0xa4 */
  float fA8;                        /* 0xa8 (LS-detection accumulator, float in orig) */
  float fAC;                        /* 0xac */
  float fB0;                        /* 0xb0 */
  uint32_t wB4;                     /* 0xb4 */
  uint32_t wB8;                     /* 0xb8 (sample ring index, wraps at 256) */
  float fBC;                         /* 0xbc */
  float fC0;                         /* 0xc0 */
  float fC4;                         /* 0xc4 */
  float fC8;                         /* 0xc8 (running sum of (speed/10)*f48, see KeDetection) */
  uint32_t wCC;                     /* 0xcc (sample counter) */
  float fD0;                         /* 0xd0 */
  float fD4;                         /* 0xd4 */
  float fD8;                         /* 0xd8 */
  int8_t bDC;                       /* 0xdc (duty-cycle PI counter, signed byte) */
  uint8_t paddd[0x03];               /* 0xdd..0xdf */
  uint32_t wE0;                      /* 0xe0 */
  uint32_t wE4;                      /* 0xe4 */
  uint32_t wE8;                      /* 0xe8 */
  uint32_t wEC;                     /* 0xec */
  uint8_t bF0;                      /* 0xf0 */
  uint8_t padf1[0xf4 - 0xf1];       /* 0xf1..0xf3 */
  float afRadius[5];                /* 0xf4: KeDetection regression ring (y) */
  float afSpeed[5];                /* 0x108: KeDetection regression ring (x = avg*2pi) */
  uint16_t h11c;                    /* 0x11c (ring index) */
  uint8_t b11e;                     /* 0x11e */
  uint16_t h120;                    /* 0x120 */
  uint32_t w124;                    /* 0x124 */
  uint8_t b128;                     /* 0x128 */
  uint8_t pad129[0x03];              /* 0x129..0x12b */
  float f12c;                        /* 0x12c */
  uint16_t h130;                     /* 0x130 */
  uint16_t h132;                     /* 0x132 */
  uint32_t w134;                    /* 0x134 */
  uint8_t b138;                     /* 0x138 */
  uint32_t w13c;                    /* 0x13c */
  float fArr[256];                  /* 0x140: 0x400 bytes of sample buffer */
  uint8_t b540;                     /* 0x540 */
  uint8_t b541;                     /* 0x541 */
  uint8_t pad542[0x02];             /* 0x542..0x543 */
  uint32_t w544;                    /* 0x544 */
  SCC_Params_t *pParams;            /* 0x548 */
} SCC_Handle_T;

extern SCC_Handle_T SCC;
extern RampExtMngr_Handle_t RampExtMngrParamsSCC;

typedef enum {
  SCC_IDLE = 0, SCC_STATE_1 = 1, SCC_STATE_2 = 2, SCC_STATE_3 = 3,
  SCC_STATE_4 = 4, SCC_STATE_5 = 5, SCC_STATE_6 = 6, SCC_STATE_7 = 7,
  SCC_STATE_8 = 8, SCC_STATE_9 = 9, SCC_STATE_10 = 9 + 1,
  SCC_STATE_11, SCC_STATE_12, SCC_STATE_13
} SCC_State_t;

/* ---- module events: non-static globals of this object (GLOBAL HIDDEN in the original,
   merged by GlobalMerge into .bss..L_MergedGlobals) ------------------- */
/* (ocEvent / stillEvent / loseControlAtRPMEvent are defined in the .c file) */
void SCC_Init(SCC_Handle_T *pHandle);
void SCC_Stop(SCC_Handle_T *pHandle);
uint8_t SCC_Start(SCC_Handle_T *pHandle);
bool SCC_CheckBemf(SCC_Handle_T *pHandle, float fA, float fB, float fC, float fD, float fE);
void SCC_StopProfile(SCC_Handle_T *pHandle);
void SCC_ForceProfile(SCC_Handle_T *pHandle);
uint8_t SCC_GetState(SCC_Handle_T *pHandle);
float SCC_GetEstNominalSpeed(SCC_Handle_T *pHandle);
float SCC_GetResistorOffset(SCC_Handle_T *pHandle);
void SCC_SetResistorOffset(SCC_Handle_T *pHandle, float fValue);
void SCC_SetPBCharacterization(SCC_Handle_T *pHandle, uint8_t bValue);
void SCC_SetNominalCurrent(SCC_Handle_T *pHandle, float fNominalCurrent);
void SCC_SetNominalSpeed(SCC_Handle_T *pHandle, uint16_t hSpeed01Hz);
void SCC_InitKeDetRevup(SCC_Handle_T *pHandle);
int16_t SCC_GetStartupCurrentS16(SCC_Handle_T *pHandle);
void SCC_UpdateRevup(SCC_Handle_T *pHandle);
void SCC_CheckOC_RL(SCC_Handle_T *pHandle);
uint8_t SCC_DetectBemf(SCC_Handle_T *pHandle);
uint8_t SCC_CMD(SCC_Handle_T *pHandle, uint8_t bArg1, uint8_t *pCmd, uint16_t wArg3, uint16_t *pOutRef);
uint16_t SCC_SetPhaseVoltage(SCC_Handle_T *pHandle);
void SCC_MF(SCC_Handle_T *pHandle);
uint8_t SCC_KeDetection(SCC_Handle_T *pHandle);

#endif
