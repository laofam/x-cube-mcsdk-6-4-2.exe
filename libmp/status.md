### mp_hall_tuning.o

| 目标 | 内容一致的节 / 总节数 | 全文件不同字节（原 / 重建 字节） |
|---|---|---|
| armv7 | 24 / 25 | 1（5424 / 5424） |
| armv8 | 24 / 25 | 1（5452 / 5452） |
| g4 | 17 / 22 | 3413（5004 / 5036） |

| 函数 | 原库字节 | armv7 | armv8 | g4 |
|---|---|---|---|---|
| `HT_MF` | 2036 | ✓ 2036B | ✓ 2062B | 2360B / 2328B（差 2154） |
| `MCM_PhaseComputation` | 328 | ✓ 328B | ✓ 328B | 原库无此节 |
| `HT_Init` | 176 | ✓ 176B | ✓ 176B | ✓ 176B |
| `HT_GetPhaseShift` | 36 | ✓ 36B | ✓ 36B | ✓ 36B |

三个目标中不一致的节：`.comment`、`.debug_frame`、`.symtab`、`.text.HT_MF`（另有 1 个与之对应的重定位 / 异常索引节随之不同）

### mp_one_touch_tuning.o

| 目标 | 内容一致的节 / 总节数 | 全文件不同字节（原 / 重建 字节） |
|---|---|---|
| armv7 | 33 / 37 | 135（6500 / 6500） |
| armv8 | 32 / 37 | 218（6476 / 6476） |
| g4 | 33 / 37 | 135（6500 / 6500） |

| 函数 | 原库字节 | armv7 | armv8 | g4 |
|---|---|---|---|---|
| `OTT_MF` | 1744 | 1744B / 1744B（差 125） | 1736B / 1736B（差 155） | 1744B / 1744B（差 125） |
| `OTT_SpeedCtrl` | 302 | 302B / 302B（差 8） | 286B / 286B（差 7） | 302B / 302B（差 8） |
| `OTT_Init` | 200 | ✓ 200B | 200B / 200B（差 54） | ✓ 200B |
| `OTT_SR` | 62 | ✓ 62B | ✓ 62B | ✓ 62B |
| `OTT_Clear` | 38 | ✓ 38B | ✓ 38B | ✓ 38B |
| `OTT_ForceTuning` | 8 | ✓ 8B | ✓ 8B | ✓ 8B |
| `OTT_Stop` | 8 | ✓ 8B | ✓ 8B | ✓ 8B |
| `OTT_fGetNominalSpeedRPM` | 6 | ✓ 6B | ✓ 6B | ✓ 6B |

三个目标中不一致的节：`.comment`、`.text.OTT_Init`、`.text.OTT_MF`、`.text.OTT_SpeedCtrl`（另有 1 个与之对应的重定位 / 异常索引节随之不同）

### mp_self_com_ctrl.o

| 目标 | 内容一致的节 / 总节数 | 全文件不同字节（原 / 重建 字节） |
|---|---|---|
| armv7 | 52 / 96 | 14840（23928 / 23944） |
| armv8 | 55 / 96 | 17338（23964 / 23848） |
| g4 | 52 / 96 | 14840（23928 / 23944） |

| 函数 | 原库字节 | armv7 | armv8 | g4 |
|---|---|---|---|---|
| `SCC_SetPhaseVoltage` | 4420 | 4424B / 4420B（差 3820） | 4416B / 4432B（差 4207） | 4424B / 4420B（差 3820） |
| `SCC_MF` | 2260 | 2216B / 2260B（差 1789） | 2216B / 2260B（差 1845） | 2216B / 2260B（差 1789） |
| `SCC_KeDetection` | 968 | 968B / 968B（差 97） | 976B / 976B（差 123） | 968B / 968B（差 97） |
| `SCC_CheckOC_RL` | 728 | 728B / 728B（差 64） | 720B / 720B（差 100） | 728B / 728B（差 64） |
| `SCC_DetectBemf` | 696 | ✓ 696B | ✓ 696B | ✓ 696B |
| `Fitab` | 608 | 604B / 608B（差 515） | 604B / 608B（差 519） | 604B / 608B（差 515） |
| `SCC_CMD` | 292 | 292B / 292B（差 6） | 296B / 308B（差 213） | 292B / 292B（差 6） |
| `SCC_Init` | 284 | 284B / 284B（差 29） | ✓ 284B | 284B / 284B（差 29） |
| `SCC_UpdateRevup` | 228 | 228B / 228B（差 28） | ✓ 228B | 228B / 228B（差 28） |
| `STO_ReInit` | 204 | 204B / 204B（差 93） | 202B / 206B（差 158） | 204B / 204B（差 93） |
| `SCC_GetState` | 112 | 112B / 112B（差 29） | 112B / 112B（差 29） | 112B / 112B（差 29） |
| `SCC_Start` | 112 | ✓ 112B | ✓ 112B | ✓ 112B |
| `SCC_SetNominalCurrent` | 92 | 92B / 92B（差 9） | ✓ 92B | 92B / 92B（差 9） |
| `SCC_ForceProfile` | 86 | ✓ 86B | ✓ 86B | ✓ 86B |
| `SCC_CheckBemf` | 84 | 84B / 84B（差 3） | 84B / 84B（差 3） | 84B / 84B（差 3） |
| `SCC_GetStartupCurrentS16` | 60 | ✓ 60B | ✓ 60B | ✓ 60B |
| `SCC_SetNominalSpeed` | 56 | ✓ 56B | ✓ 56B | ✓ 56B |
| `SCC_Stop` | 40 | ✓ 40B | ✓ 40B | ✓ 40B |
| `SCC_InitKeDetRevup` | 32 | ✓ 32B | ✓ 32B | ✓ 32B |
| `SCC_StopProfile` | 22 | ✓ 22B | ✓ 22B | ✓ 22B |
| `SCC_GetResistorOffset` | 10 | ✓ 10B | ✓ 10B | ✓ 10B |
| `SCC_SetPBCharacterization` | 10 | ✓ 10B | ✓ 10B | ✓ 10B |
| `SCC_SetResistorOffset` | 10 | ✓ 10B | ✓ 10B | ✓ 10B |
| `SCC_GetEstNominalSpeed` | 8 | ✓ 8B | ✓ 8B | ✓ 8B |

三个目标中不一致的节：`.comment`、`.debug_frame`、`.strtab`、`.symtab`、`.text.Fitab`、`.text.SCC_CMD`、`.text.SCC_CheckBemf`、`.text.SCC_CheckOC_RL`、`.text.SCC_GetState`、`.text.SCC_Init`、`.text.SCC_KeDetection`、`.text.SCC_MF`、`.text.SCC_SetNominalCurrent`、`.text.SCC_SetPhaseVoltage`、`.text.SCC_UpdateRevup`、`.text.STO_ReInit`（另有 28 个与之对应的重定位 / 异常索引节随之不同）
