/* Minimal stub headers for rebuilding mp_hall_tuning.o (binary equality target).
 * Field offsets are chosen to match the original object's memory accesses:
 *  - HT_Handle_t: 6.2 public header layout (verified against disassembly)
 *  - HALL_Handle_t: 6.4.2 layout with SensorPeriod[20] (AvrElSpeedDpp@0xac, PinToComplement@0xd0)
 *  - MCI_Handle_t: State as 1-byte MCI_State_t (short enum), State@1 (pMCI->State = STOP writes strb [r0,#1])
 *  - OTT_Handle_t: 6.2 layout, bPI_Tuned@0x62
 *  - STO_PLL: _Super.hElAngle@4 (LDRH [pSTO,#4])
 */
#ifndef MPHT_STUBS_H
#define MPHT_STUBS_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* ---- MCI state machine types (short enums => 1 byte) ---- */
typedef enum { IDLE = 0, ALIGNMENT = 2, START = 4, RUN = 6, STOP = 8,
               FAULT_NOW = 10, FAULT_OVER = 11, ICLWAIT = 12, CHARGE_BOOT_CAP = 16,
               OFFSET_CALIB = 17, SWITCH_OVER = 19, WAIT_STOP_MOTOR = 20 } MCI_State_t;

typedef enum { MCI_NO_COMMAND = 0, MCI_START, MCI_ACK_FAULTS, MCI_MEASURE_OFFSETS,
               MCI_ALIGN_ENCODER, MCI_STOP } MCI_UserCommands_t;

/* Layout chosen so that State lands at offset 1 (strb [pMCI,#1] in the original). */
typedef struct {
  MCI_UserCommands_t lastCommand;  /* 0x00 */
  MCI_State_t State;               /* 0x01 */
} MCI_Handle_t;

MCI_State_t MCI_GetSTMState(MCI_Handle_t *pHandle);

void MC_ProgramSpeedRampMotor1(int16_t hFinalSpeed, uint16_t hDurationms);
int16_t MC_GetMecSpeedReferenceMotor1(void);
bool MC_HasRampCompletedMotor1(void);
void MC_StartMotor1(void);

/* ---- Trig components ---- */
typedef struct { int16_t hCos; int16_t hSin; } Trig_Components;
Trig_Components MCM_Trig_Functions(int16_t hAngle);

/* ---- SpeednPosFdbk super (6.2 layout, 0x20 bytes) ---- */
typedef struct {
  uint8_t bSpeedErrorNumber;
  uint8_t bElToMecRatio;
  uint8_t SpeedUnit;
  uint8_t bMaximumSpeedErrorsNumber;
  int16_t hElAngle;               /* @4 */
  int16_t hMecAngle;
  int32_t wMecAngle;
  int16_t hAvrMecSpeedUnit;
  int16_t hElSpeedDpp;
  int16_t InstantaneousElSpeedDpp;
  int16_t hMecAccelUnitP;
  uint16_t hMaxReliableMecSpeedUnit;
  uint16_t hMinReliableMecSpeedUnit;
  uint16_t hMaxReliableMecAccelUnitP;
  uint16_t hMeasurementFrequency;
  uint32_t DPPConvFactor;
} SpeednPosFdbk_Handle_t;

/* ---- STO PLL (only _Super.hElAngle used, @4) ---- */
typedef struct { SpeednPosFdbk_Handle_t _Super; } STO_PLL_Handle_t;

/* ---- OTT (6.2 layout; only bPI_Tuned@0x62 used) ---- */
typedef struct {
  void *pSpeedSensor;        /* 0x00 */
  void *pFOCVars;            /* 0x04 */
  void *pPIDSpeed;           /* 0x08 */
  void *pSTC;                /* 0x0c */
  void *pREMng;              /* 0x10 */
  int16_t hFDetIq[2];        /* 0x14 */
  float fFDetOmega[2];       /* 0x18 */
  float fF;                  /* 0x20 */
  float fOmegaTh;            /* 0x24 */
  float fTau;                /* 0x28 */
  float fJ;                  /* 0x2c */
  float fBW;                 /* 0x30 */
  uint8_t bState;            /* 0x34 (short enum) */
  int32_t wIqsum;            /* 0x38 */
  int32_t wSpeed01Hzsum;     /* 0x3c */
  uint16_t hIqCnt;           /* 0x40 */
  int32_t wCnt;              /* 0x44 */
  int16_t hSpeed01HzMean;    /* 0x48 */
  int16_t hSpeed01HzDelta;   /* 0x4a */
  uint16_t hCurRegStabCnt;   /* 0x4c */
  uint16_t hJdetCnt;         /* 0x4e */
  float fEstNominalSpdRPM;    /* 0x50 */
  int16_t hIqNominal;        /* 0x54 */
  int16_t hIqAcc;            /* 0x56 */
  int16_t hTargetLRPM;       /* 0x58 */
  int16_t hTargetHRPM;       /* 0x5a */
  uint16_t hMeasWinTicks;    /* 0x5c */
  uint16_t hCurRegStabTks;   /* 0x5e */
  uint16_t hSpeedStabTks;    /* 0x60 */
  bool bPI_Tuned;            /* 0x62 */
} OTT_Handle_t;

/* ---- HALL handle (6.4.2 layout, FIFO=20) ---- */
#define HALL_SPEED_FIFO_SIZE 20
typedef struct {
  SpeednPosFdbk_Handle_t _Super;   /* 0x00 */
  uint8_t SensorPlacement;          /* 0x20 */
  int16_t PhaseShift;               /* 0x22 */
  uint16_t SpeedSamplingFreqHz;     /* 0x24 */
  uint8_t SpeedBufferSize;           /* 0x26 */
  uint32_t TIMClockFreq;            /* 0x28 */
  void *TIMx;                       /* 0x2c */
  void *H1Port;                     /* 0x30 */
  uint32_t H1Pin;                   /* 0x34 */
  void *H2Port;                     /* 0x38 */
  uint32_t H2Pin;                   /* 0x3c */
  void *H3Port;                     /* 0x40 */
  uint32_t H3Pin;                   /* 0x44 */
  uint8_t ICx_Filter;               /* 0x48 */
  bool SensorIsReliable;            /* 0x49 */
  volatile bool RatioDec;           /* 0x4a */
  volatile bool RatioInc;           /* 0x4b */
  volatile uint8_t FirstCapt;       /* 0x4c */
  volatile uint8_t BufferFilled;    /* 0x4d */
  volatile uint8_t OVFCounter;      /* 0x4e */
  int32_t SensorPeriod[HALL_SPEED_FIFO_SIZE]; /* 0x50..0x9f */
  uint8_t SpeedFIFOIdx;             /* 0xa0 */
  int32_t ElPeriodSum;              /* 0xa4 */
  int16_t PrevRotorFreq;            /* 0xa8 */
  int8_t Direction;                 /* 0xaa */
  int16_t AvrElSpeedDpp;            /* 0xac */
  uint8_t HallState;                /* 0xae */
  int16_t DeltaAngle;               /* 0xb0 */
  int16_t MeasuredElAngle;          /* 0xb2 */
  int16_t IncrementElAngle;         /* 0xb4 */
  int16_t CompSpeed;                /* 0xb6 */
  uint16_t HALLMaxRatio;            /* 0xb8 */
  uint16_t SatSpeed;                /* 0xba */
  uint32_t PseudoFreqConv;          /* 0xbc */
  uint32_t MaxPeriod;               /* 0xc0 */
  uint32_t MinPeriod;               /* 0xc4 */
  uint16_t HallTimeout;             /* 0xc8 */
  uint16_t OvfFreq;                 /* 0xca */
  uint16_t PWMNbrPSamplingFreq;     /* 0xcc */
  uint8_t PWMFreqScaling;           /* 0xcd */
  bool HallMtpa;                    /* 0xce */
  int8_t PinToComplement;           /* 0xcf */
} HALL_Handle_t;

/* ---- HT state enums (6.2 public header; short enums => 1 byte) ---- */
typedef enum {
  HT_IDLE, HT_PRIOR_CHECK, HT_START_RAMP, HT_WAIT_RAMP, HT_WAIT_HALL_FLAG,
  HT_CHECK_HALL_RELIABILITY, HT_WAIT_USER_DIRECTION_CHOICE, HT_ERROR_RELIABILITY,
  HT_ERROR_PINS_READING, HT_WARNING_PHASES_NEED_SWAP, HT_DETECTING_CONF,
  HT_DETERMINE_PTC, HT_DETECTING_SWAP, HT_WAIT_STABILIZATION,
  HT_DETECTING_EDGE, HT_GET_ANGLE_EDGE, HT_CALC_EDGE_ANGLE, HT_EDGE_COMPUTATION,
  HT_RST, HT_RESULT
} HT_State_t;

typedef enum {
  SHIFT_EDGE_IDLE, SHIFT_EDGE_1, SHIFT_EDGE_2, SHIFT_EDGE_3,
  SHIFT_EDGE_4, SHIFT_EDGE_5, SHIFT_EDGE_6, SHIFT_EDGE_END
} ShiftEdge_State_t;

typedef struct {
  MCI_Handle_t *pMCI;               /* 0x00 */
  OTT_Handle_t *pOTT;               /* 0x04 */
  HALL_Handle_t *pHALL_M1;          /* 0x08 */
  STO_PLL_Handle_t *pSTO_PLL_M1;    /* 0x0c */
  HT_State_t sm_state;              /* 0x10 */
  bool HT_Start;                    /* 0x11 */
  bool directionAlreadyChosen;     /* 0x12 */
  bool userWantsToRestart;          /* 0x13 */
  bool userWantsToAbort;            /* 0x14 */
  bool flagState0;                  /* 0x15 */
  bool flagState1;                  /* 0x16 */
  bool H1Connected;                 /* 0x17 */
  bool H2Connected;                 /* 0x18 */
  bool H3Connected;                 /* 0x19 */
  bool PTCWellPositioned;           /* 0x1a */
  bool waitHallFlagCompleted;       /* 0x1b */
  bool reliable;                    /* 0x1c */
  bool edgeAngleDirPos;             /* 0x1d */
  uint8_t bPlacement;               /* 0x1e */
  uint8_t bMechanicalWantedDirection; /* 0x1f */
  uint8_t bNewH1;                   /* 0x20 */
  uint8_t bNewH2;                   /* 0x21 */
  uint8_t bNewH3;                   /* 0x22 */
  uint8_t bProgressPercentage;      /* 0x23 */
  int8_t bPinToComplement;          /* 0x24 */
  uint16_t hHallFlagCnt;            /* 0x26 */
  uint16_t hWaitRampCnt;            /* 0x28 */
  uint16_t hShiftAngleDepth;        /* 0x2a */
  int16_t hPhaseShiftInstantaneous; /* 0x2c */
  int16_t hPhaseShiftCircularMean; /* 0x2e */
  int16_t hPhaseShiftCircularMeanDeg; /* 0x30 */
  int16_t hPhaseShiftCircularMeanNeg; /* 0x32 */
  int16_t hPhaseShiftCircularMeanNegDeg; /* 0x34 */
  uint32_t previousH1;              /* 0x38 */
  uint32_t previousH2;              /* 0x3c */
  uint32_t previousH3;              /* 0x40 */
  int32_t wSinMean;                 /* 0x44 */
  int32_t wCosMean;                 /* 0x48 */
  ShiftEdge_State_t shiftEdge_state; /* 0x4c */
  int32_t wSinSum1;                 /* 0x50 */
  int32_t wCosSum1;                 /* 0x54 */
  int32_t wSinSum2;                 /* 0x58 */
  int32_t wCosSum2;                 /* 0x5c */
  int32_t wSinSum3;                 /* 0x60 */
  int32_t wCosSum3;                 /* 0x64 */
  int32_t wSinSum4;                 /* 0x68 */
  int32_t wCosSum4;                 /* 0x6c */
  int32_t wSinSum5;                 /* 0x70 */
  int32_t wCosSum5;                 /* 0x74 */
  int32_t wSinSum6;                 /* 0x78 */
  int32_t wCosSum6;                 /* 0x7c */
  int16_t hPhaseShiftCircularMean5_1;   /* 0x80 */
  int16_t hPhaseShiftCircularMeanDeg5_1; /* 0x82 */
  int16_t hPhaseShiftCircularMean1_3;   /* 0x84 */
  int16_t hPhaseShiftCircularMeanDeg1_3; /* 0x86 */
  int16_t hPhaseShiftCircularMean3_2;   /* 0x88 */
  int16_t hPhaseShiftCircularMeanDeg3_2; /* 0x8a */
  int16_t hPhaseShiftCircularMean2_6;   /* 0x8c */
  int16_t hPhaseShiftCircularMeanDeg2_6; /* 0x8e */
  int16_t hPhaseShiftCircularMean6_4;   /* 0x90 */
  int16_t hPhaseShiftCircularMeanDeg6_4; /* 0x92 */
  int16_t hPhaseShiftCircularMean4_5;   /* 0x94 */
  int16_t hPhaseShiftCircularMeanDeg4_5; /* 0x96 */
  int16_t hPhaseShiftCircularMean5_4;   /* 0x98 */
  int16_t hPhaseShiftCircularMeanDeg5_4; /* 0x9a */
  int16_t hPhaseShiftCircularMean4_6;   /* 0x9c */
  int16_t hPhaseShiftCircularMeanDeg4_6; /* 0x9e */
  int16_t hPhaseShiftCircularMean6_2;   /* 0xa0 */
  int16_t hPhaseShiftCircularMeanDeg6_2; /* 0xa2 */
  int16_t hPhaseShiftCircularMean2_3;   /* 0xa4 */
  int16_t hPhaseShiftCircularMeanDeg2_3; /* 0xa6 */
  int16_t hPhaseShiftCircularMean3_1;   /* 0xa8 */
  int16_t hPhaseShiftCircularMeanDeg3_1; /* 0xaa */
  int16_t hPhaseShiftCircularMean1_5;   /* 0xac */
  int16_t hPhaseShiftCircularMeanDeg1_5; /* 0xae */
} HT_Handle_t;

void HT_Init(HT_Handle_t *pHandleHT, bool pRST);
void HT_MF(HT_Handle_t *pHandleHT);
void HT_GetPhaseShift(HT_Handle_t *pHandleHT);

#define NO_COMPLEMENT 0x0
#define H1 0x1
#define H2 0x2
#define H3 0x4
#define HALL_FLAG_TIMEOUT 1000
#define WAIT_RAMP_TIMEOUT 10000

#endif /* MPHT_STUBS_H */
