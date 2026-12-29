/* anchor: references every RSTEMP function so that armlink must load the library member */
void RSTEMP_init(void); void RSTEMP_setParams(void); void RSTEMP_run(void); void RSTEMP_runBackground(void);
void RSTEMP_setFilterStates(void); void RSTEMP_setFilterStart(void); void RSTEMP_getBandwidth(void);
void RSTEMP_getFlagEnable(void); void RSTEMP_getFlagUpdateEnable(void); void RSTEMP_getFreqXY_Hz(void);
void RSTEMP_getIref_A(void); void RSTEMP_getRsOhm(void); void RSTEMP_getState(void); void RSTEMP_getTempCelcius(void);
void RSTEMP_getTempCelcius_pu(void); void RSTEMP_getLFabDuty(void); void RSTEMP_getIdqLFref(void);
void RSTEMP_setBandwidth(void); void RSTEMP_setFlagEnable(void); void RSTEMP_setFreqXY_Hz(void);
void RSTEMP_setIref_A(void); void RSTEMP_setRsOhm(void); void RSTEMP_setRsRatedOhm(void); void RSTEMP_setRsToRated(void);
void RSTEMP_setTempRfactor(void);
void *const anchor[] = { RSTEMP_init, RSTEMP_setParams, RSTEMP_run, RSTEMP_runBackground, RSTEMP_setFilterStates,
  RSTEMP_setFilterStart, RSTEMP_getBandwidth, RSTEMP_getFlagEnable, RSTEMP_getFlagUpdateEnable, RSTEMP_getFreqXY_Hz,
  RSTEMP_getIref_A, RSTEMP_getRsOhm, RSTEMP_getState, RSTEMP_getTempCelcius, RSTEMP_getTempCelcius_pu, RSTEMP_getLFabDuty,
  RSTEMP_getIdqLFref, RSTEMP_setBandwidth, RSTEMP_setFlagEnable, RSTEMP_setFreqXY_Hz, RSTEMP_setIref_A, RSTEMP_setRsOhm,
  RSTEMP_setRsRatedOhm, RSTEMP_setRsToRated, RSTEMP_setTempRfactor };
