# libMP（Motor Profiler 库）重建说明

目标：用 Arm Compiler 6.22 从重建的 C 源码重编出与 ST X-CUBE-MCSDK 6.4.2 闭源对象
`orig_mp/mp_{hall_tuning,one_touch_tuning,self_com_ctrl}_o_{armv7,armv8,g4}.o` 字节一致的 ELF 目标文件。
版本：v26。

## 1. 编译与比较

编译选项（由原对象 `.ARM.attributes` 逐 tag 对比与反汇编反推，见 `build_*.sh`）：
`--target=arm-arm-none-eabi -mthumb -std=c99 -O3 -fomit-frame-pointer -fshort-enums -fshort-wchar
-ffunction-sections -mfloat-abi=hard`，不带 `-g`（原库没有行表与调试信息）；armv7 / g4
`-mcpu=cortex-m4 -mfpu=fpv4-sp-d16`，armv8 `-mcpu=cortex-m33+nodsp -mfpu=fpv5-sp-d16`（原库 armv8 对象没有
DSP 扩展 tag，带 DSP 的 cortex-m33 会在 `wSinSumk += hSin` 处选 `SXTH+ADDS` 而不是 `SXTAH`）。

```bash
. ./env.sh                                   # AC6_622、ARM_TOOL_VARIANT=ult
libmp/verify.sh                              # 三个模块 × 三个目标重编，输出 status.md
python3 libmp/status.py                       # 只比较（在 libmp/ 目录下运行，不带参数）
# 单独重编：VARIANT=armv7|armv8|g4 bash libmp/build_mpht.sh（build_mpott.sh / build_mpscc.sh 同）
```

`build_mpott.sh` 默认加 `-DOTT_RECONSTRUCT_BARRIER`（见 3.2），`NOBARRIER=1` 可关闭。
比较口径：`status.py` 对每个目标逐节比较原始字节（节名相同才算一对），并单独列出每个 `.text.<函数>` 节的
差异字节数。全文件不同字节数包含符号表顺序、调试帧等布局差异，仅供参考。

## 2. 当前状态（打包时对包内对象实测）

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


## 3. 各模块说明

### 3.1 mp_hall_tuning

- 源码依据：MCSDK 6.1.2 公开的 `mp_hall_tuning.c`（GitHub hujinpeng20099/STM32-Spindle-Servo 仓库）与
  MCSDK 6.2 公开头 `inc_v62/mp_hall_tuning.h`；`MCM_PhaseComputation` 在原对象里是 TU 内 static 的软件 CORDIC
  （328 字节，非 weak、非 extern），按 MCSDK 5.4.3 模板 `mc_math.c.ftl` 的非 G4 分支重建为 static 函数，
  `MCM_Trig_Functions` 是外部引用。6.4.2 的 libMP 版没有 4 个 `HT_Set*` setter，重建源里也没有。
- 结构偏移（从反汇编访问偏移反推 6.4.2 的布局）：`HALL_SPEED_FIFO_SIZE` = 20（`SensorPeriod[20]` 在 0x50..0x9f，
  随后 `SpeedFIFOIdx`@0xa0、`ElPeriodSum`@0xa4、`PrevRotorFreq`@0xa8、`Direction`@0xaa、`AvrElSpeedDpp`@0xac），
  `PinToComplement`@0xd0，`PhaseShift`@0x22；`ICx_Filter` 是 uint8_t（6.2 公开头里是 uint32_t）；
  `OTT_Handle.bPI_Tuned`@0x62；`MCI_Handle.State`@1；`STO_PLL._Super.hElAngle`@4。
- 源码形态要点：`HT_Init` 里 12 个 `wSinSum1..wCosSum6 = 0` 必须写成 12 条独立赋值（写成 `memset` 会把
  `__aeabi_memclr4` 调用排到所有存储之前）；`.L_MergedGlobals`（8 字节：`bIndexPTC`@0、`ShiftAngleCnt`@2、
  `Vector_PS`@4）是 armclang 对 TU 内私有全局的自动合并段，不需要任何选项。
- 结果：armv7 与 armv8 的 4 个函数全部逐字节一致，`.ARM.attributes` 一致，25 个节里 24 个一致，全文件只差
  `.comment` 里 1 个字节的构建号。g4：`HT_Init`、`HT_GetPhaseShift` 一致；`HT_MF`（2328 字节）差 2154 字节——
  g4 库用 STM32G4 的 CORDIC 硬件外设（`CRR`@0x40020C00 写 0x100062，`WDATA`@0x40020C04 写两个参数，
  `RDATA`@0x40020C08 读结果，取高 16 位为角度），重建源用 `-DHT_HW_CORDIC` 的 `*(volatile uint32_t *)`
  三写一读形式复现了 13 处 MMIO 序列，MMIO 序列与原库同构；剩余差异是寄存器分配：原库把 12 个
  `wXxxSum /= hShiftAngleDepth/6` 的商放在 r4–r11 和栈上再统一回存（`PUSH {r4-r11,lr}`），试过的三种源码形态
  （逐条 `/=`、局部变量先算后存、结构体次序）都编译成 `PUSH {r4-r7,lr}` 的低寄存器版本，记录为 g4 残留。

### 3.2 mp_one_touch_tuning

没有公开源码，全量反汇编重建：`project/source/mp_one_touch_tuning/source/mp_one_touch_tuning.c` + 桩头
`include/mpott_stubs.h`（`OTT_Handle_t` 0xa0 字节、`OTT_Params_t`、`OTT_State_t` IDLE 0 … END 10，按 6.2 公开
头布局 = 6.4.2 对象布局重建）。

源码写法要点（都经过编译验证）：

- `OTT_SpeedCtrl`：`(float)(SPD_GetAvrgMecSpeedUnit(pSpeedSensor) * 6)` 与 `int16_t hTorque = (int16_t)fSatTorque;`；
  饱和保持 `if (fTorque > max) fSatTorque = max;` 形态；尾部 `if (stabCnt < 20) return false; stabCnt = 20;
  return true;`；`pHandle->stabCnt++;` 与 `if (pHandle->stabCnt < 20)` 之间的 `__builtin_assume` 屏障挡住
  SimplifyCFG 对自增 store 的投机执行（没有它差异从 8 涨到 14 字节）。
- `OTT_MF`：`RampExtMngr_Handle_t *pREMng = pHandle->pREMng;` 为函数级局部变量（NewGVN 的
  performScalarPRE 不做入口块提升）；`PID_Handle_t *pPID = pHandle->pPIDSpeed;` 声明在提前退出判断之后、
  for 之前；循环体开头 `int32_t wI = i - 1;`，`1 << wI`、`hKpDiv = wI`、`hKiDiv = wI` 用它；
  `abs(hSpeed01HzDelta)` 写成 `((int16_t)(...)) < 5`；
  `uint16_t hMaxTorque = pHandle->hMaxPositiveTorque;` 后接 `hUpperOutputLimit = hMaxTorque; hLowerOutputLimit =
  -hMaxTorque; wKiLimit = PID_GetKIDivisor(pPID) * hMaxTorque;`（原库只装载一次 0x78 字段）。
- `OTT_Init` 的字段赋值顺序必须让 `fBW` 赋值先于 `hCurRegStabCnt`/`hJdetCnt`（RA 后 ARMLoadStoreOpt 会把相邻
  零存储合成 STRD，除非中间夹着不同 opcode 的访存指令）。

残差：

- `OTT_SpeedCtrl` 8 字节（armv7/g4，0x102 起）/ 7 字节（armv8，0xf2 起）：MI 调度器的出口边机制——比较指令
  所在块经出口边离开时，块内 STRB 在 cycle 0 被 pickOnlyChoice 选中而排到 CMP 之前；试过 20 种源码尾部写法
  都不低于 8 字节，接受。
- `OTT_MF` 125 / 155 字节：全部是同一指令序列的寄存器轮换（r1→r7→r3→r2 的 4-循环置换）与个别指令换位；
  9 种源码改写（累加局部变量、语句换序、声明换序、mean-first 等）都不改变结果，判定为 greedy RA 的 vreg
  编号伪影，接受。
- armv8 `OTT_Init` 54 字节（0x54 起）：STRD 未合并 + 一个 store 位置 + 两个 STRH 次序，同为 Cortex-M33 的
  调度顺序伪影。

### 3.3 mp_self_com_ctrl

没有公开源码，全量反汇编重建：`project/source/mp_self_com_ctrl/source/mp_self_com_ctrl.c` + 桩头
`include/mpscc_stubs.h`（`SCC_Handle_T` 字段按偏移 0x00…0x548 排列，`SCC_Params_t`、`STO_Handle`、
`STO_PLL_Params`、`STC_Handle_t`（`bState`@0x34）、`FOCVars`（`hIa`@0x00、`hIb`@0x02）等）。

**TU 函数顺序（v24）**：原库 24 个函数的 `.text.<fn>` 节顺序就是原源码的定义顺序
（`-ffunction-sections` 按 IR 顺序建节；原库常量池标签 `__arm_cp.9_*`/`__arm_cp.11_*` 的 9/11 也正是
`SCC_SetPhaseVoltage`/`SCC_MF` 的 0 基序号）。v23 及之前的源码顺序不同（SPV 是第 20 个），v24 按原库节序
重排了全部 24 个定义，三个目标的 95 个节序、节名都与原库完全一致，每个函数的代码字节不变。重排时要注意
clang 的发射规则：函数定义的 `llvm::Function` 在**首次被已发射代码引用处**创建，否则在自己的顶层声明处
创建——所以原库的 `[CheckOC_RL, SetNominalCurrent, UpdateRevup]` 顺序意味着 `SCC_CheckOC_RL` 在引用
`SCC_UpdateRevup` 之前先引用了 `SCC_SetNominalCurrent`（反汇编证实是 -O3 内联的调用，无重定位）；
v24 之前手写的内联体因此改回真实调用，字节不变。`.symtab`/`.strtab` 现在只剩常量池岛屿位置
（`__arm_cp.9_20/21/25`、`__arm_cp.11_*`）与 `$t/$d` 编号的差异，随 SPV/MF/KeDetection 的代码形状走。

结构要点（都来自原库指令）：

- 事件计数器 `ocEvent` / `stillEvent` / `loseControlEvent` 是 `volatile uint16_t` 全局变量：armclang 默认隐藏
  可见性使它们成为 GLOBAL HIDDEN 符号，GlobalMerge 把三者合并进 `.bss..L_MergedGlobals`（6 字节）；
  volatile 阻断同值存储融合，才与原库的 3×STRH 一致。
- `Mci`、`RampExtMngrParamsSCC` 在原库里是未定义符号（定义在别处），源码里是 `extern`。
- 65536.0f（0x47800000）是 U16→S16 定标常数；0x3c..0x3f 是 union（`w3c` / `h3e` 半字 / 字节视图）；
  0x54 / 0x58 是 float 字段，`SCC_Start` 里按位拷贝（LDR/STR），返回的是 f58 的原始位。
- `SCC_DetectBemf`：一条 STR 写 0x130 = 0x138803e8，即 `h130` = 1000、`h132` = 5000；256 项缓冲（0x140 起
  跨步 0x80 的半缓冲求均值，全缓冲求方差，2⁻²⁴ 定标），0.01f 阈值。需要 `-O3` 默认的部分展开。
- `SCC_CMD`：6 个参数，`switch (bCommand)` 以 0..6 直接分派（TBB，无 SUBS 归一化），`OTT_ForceTuning` 的
  句柄实参是 `pSTC`（0x2c）而不是 `pOTT`（0x30）。
- `SCC_UpdateRevup`：`wE8` 有符号、`wEC` 无符号的两条除法链，四次 `RUC_SetPhaseFinalMecSpeedUnit(1..4)`
  传 raw 32 位，尾调用 `RUC_SetPhaseDurationms(pRUC, 1, (int32_t)fSpeed)`（限幅时 fSpeed=65000.0f）。
- `STO_ReInit`：六段参数块拷贝、0x0FEA5E 归一化除法、级联折半归一化循环、尾部 `SMULBB`+`SMMUL` 的 2π 定标
  （0x6488DC5 = 2π·2²⁴，`(t>>8)+(t>>31)` 舍入）。
- `SCC_KeDetection`：五点线性回归（`fSumY` 在第一个循环里随 `fSumX` 一起累加）、`hElAngleDpp`/`hElAngle`
  先存入局部变量再相乘、`h120 = (hIdx > 3u) ? 0u : hIdx` 与 `if (hIdx >= 4u) return 3u;` 共用一次比较、
  `bF0` 在 `RUC_SetPhaseFinalTorque` 之后再读。
- `Fitab`：线性回归拟合（不是抛物线）：slope = Σ(X−mX)·Y / Σ(X−mX)²，截距 = (ΣY − slope·ΣX)/N，N = 0 返回
  NaN（0x7fc00000，由 `0×inf` 得到）。

残差（都已定位到编译器机制，结构同构）：

- `SCC_KeDetection` 97 字节（armv8 123）：fC8 累加与 fCnt 的寄存器 s0↔s2 互换（12 条指令只差寄存器名），
  以及 `return 3` 尾块布局：原库是 `BLS` 跳到 RUC 块、`return 3` 顺落，重建被 ARM block placement 翻成
  `BHI`，分支目标随之差 8 字节。
- `Fitab` 515 / 519 字节：原库 `PUSH {r4,r5,r7,lr}`（r7 是对齐垫，r6 不用），重建 `PUSH {r4-r6,lr}`；×4 展开
  循环的交错次序不同。两边都把 N 当无符号（`VCVT.F32.U32`、`CBZ`）。判读（2026-12-28 深挖）：第二循环前的
  `cmp r2,#0; beq`（N==0 二次检查）在原库构建里没被 LazyValuePropagation 折掉（重建被折叠掉了），加上
  展开器的界值计算 `bic+rsb`（原库）vs `lsr+sub`（重建）——两个机制都是 5ee92100/5ee92200 两构建间的
  行为差，寄存器命名波纹随界值形式走。
- `SCC_CheckOC_RL` 64 字节（armv8 100）：三分支状态机（1..4 / 5 / 8 / 默认）、每 case 复制的计算链、
  case 5 的 `it eq; pop`、`ittt ne` PID 写、共享 ocEvent++ 尾块都已与原库同构。原库在 0x3e/0xc6/0x254
  三处含 `SCC_SetNominalCurrent` 的完整内联体（pParams→f18/f1c/f4c、vdiv、写 f54/f58/f5c、`ittt ne`
  PID/STC 写）——源码就是 `SCC_SetNominalCurrent(pHandle, pHandle->f12c * 0.9f)` 的真实调用，-O3 内联
  （v24 把 v20 起手写的内联体改回真实调用，字节不变；这次调用同时决定了 TU 里 SetNominalCurrent 排在
  UpdateRevup 之前）；case 8 的
  state=6/SwitchOffPWM/MCI_FaultProcessing 排在测量与 RUC×5 之后、bF0 分支之后；默认 case 什么都不做；
  case 1..4 的 PWMC==0 才走"按相电流估算"路径，case 5/8 的 PWMC==0 直接返回）。源码 case 顺序是
  1..4 / 8 / 5（本机构建把外层 if 链倒序摆放，[8][5] 源码序出 [5][8] 机器序）。剩余差异是
  `cmp #4;bhs` vs `cmp #3;bhi`（分支常数递减）、f4c 装载的寄存器选择（s4 vs s8）与 case 8 计算链的
  寄存器轮转。
- `SCC_CMD` 6 字节（armv7/g4；armv8 213）：case 映射已按 TBB 表逐字节纠正（1=SCC 全局状态检查、
  2=pOTT.b11=1、3=pOTT.b13=1、4=pOTT.b14=1、5=pOTT.b11=0、6=b3f/b541），返回类型 uint8_t（`*pOutRef`
  恒写 0，2 是返回值），case 0 的条件是 `(bState > 10) || (mask == 0)`（>10 也清 bState——v19 版只清
  ≤10 是语义错误）。case 2/3/4 用 break 跳共享 return-2 块（`cbz`），case 5 是 rejoin 菱形。剩余 6 字节是
  case 5 的 IT 极性：原库 `itte ne`（NE 臂在前），重建恒 `itee eq`（4 种源码写法都不改变极性——
  IfConverter 的臂序选择属构建差异）。armv8 的 213 字节：原库 armv8 对 case 2/3/4 用 4 槽 `iteee eq`
  谓词化（内联 ret-2 物化，不跳共享块），重建按 armv7 形状出 `cbz` 跳共享块——同一源码在两个目标上
  原库给了不同形状，5ee9220 的谓词化判定与 5ee92100 不同（独立探针：单独函数两目标都谓词化，进
  switch 后尾合并先于谓词化运行）。
- `SCC_UpdateRevup` 28 字节（armv8 一致）：语义修正已落源码（限幅分支里乘 65 的是 wEC 不是 wE8、两处
  `(float)(int32_t)` 有符号转换、`RUC_SetPhaseFinalMecSpeedUnit`/`RUC_SetPhaseDurationms` 第三参改
  int32_t（桩头原型同步改，无 SXTH 截断，实参传 raw 32 位）、只有 4 次 SetPhaseFinalMecSpeedUnit（相 1..4）、
  限幅分支 fSpeed=65000.0f 由尾部 vcvt.s32 消费）。剩余 28 字节是 LDRD(pSTO/pRUC) 与 1.1f 字面值的调度
  位置（M4 调度器，与 `SCC_SetNominalCurrent` 的 f4c 加载同类）。
- `STO_ReInit` 93 / 158 字节（v23；armv7、g4 重建 204 B 与原库同尺寸，armv8 202 B 对 206 B）：函数结构（六段
  参数拷贝、0x0FEA5E 归一化除法、16 位判零、`h32` 的两处赋值、级联折半循环、出口块、`SMULBB`+`SMMUL` 尾部）与
  原库一致；v23 把级联折半循环的取整修正项写成原库形态（除 4：`(hBase >> 29) & 3` → `UBFX #29,#2`；除 8 / 除 16
  共用 `hSign = (uint16_t)((uint32_t)hBase >> 15)` → `UBFX #15,#16` + `LSR #13` / `#12`），`PUSH {r4,r5,r7,lr}` 也
  已一致。剩余差异：(1) 三个 `< 3` 测试原库是 `CMP rX,#3; BCC`，重建是 `CMP rX,#2; BLS`（分支常数递减，
  探针验证只要循环尾更新 `d <<= 4; n += 4` 就恒为 `CMP #2; BLS`）；(2) 本机构建把 `1 + (y >> k) < 3` 代数化简成
  直接比较（原库保持 `ADD rX,#1; ASR; CMP #3`，多种写法都不改变）；(3) 入口处原库逐字段"装载即存储"，重建流水装载。
- `SCC_Init` 29 字节（armv8 一致）：v19 的语义错误已修——`memclr` 基址是 0xa0（wA0）不是 0xb8（wB8），
  仍清 61 字节（0xa0..0xdc）；`wE0 = pParams->w38`（与 wE4=w44 配 strd）而不是 0.4×w44；f54/f58 是 f2c 的
  纯 float 拷贝（v19 的 (uint32_t) 往返是错的）；f94/f98 显式清零（strd）在 memclr 区之外；
  `(float)(int32_t)w44` 有符号。源码里 pParams 的两个声明块分别放在 REMNG_Init 调用之后与 SPD 调用之后
  （原库在这两处之后才装载 pParams，r6 只跨 memclr 存活——这也消掉了 v19 记录的 shrink-wrap 失效）；
  w3c 的装载用 `(char*)` pun 挡住 5ee92200 的 ldrd 合并提升。剩余 29 字节是 f2c 装载的调度位置
  （0x84 提前 vs 0x90 贴近首用）与寄存器名（s6 vs s4）。
- `SCC_Start` 三个目标逐字节一致（2026-12-28 修正：返回值是 1 而不是 f58 的位拷贝——v19 源码返回
  `(uint8_t)wRet` 是错的；`bState=1` 在源码里先于 f54=f58 位拷贝；w3c=1 之后 `return 1`）。
- `SCC_GetState` 29 字节：`if (bState > 13) return 0;` 前置（v19 无此前置）让 `it hi; pophi` 与
  11/12 共享裸 pop 出现；剩余是 `movhi r0,#0`（重建 IT 内物化）vs `movs r0,#0` 无条件提前（原库
  IfConverter 的常量投机提升）与 case-1 返回值的机器级尾合并选择（重建把 case 1 的 1 提前物化共享
  裸 pop）——同属构建级布局启发式。
- `SCC_CheckBemf` 3 字节（VCMP 操作数序）、`SCC_SetNominalCurrent` 9 字节（armv8 一致）。

`SCC_MF`（原库 2260 字节，v23 重建 2216 B，差 1789 / 1845 / 1789）：`MCI_GetSTMState(pHandle->pMCI)` 驱动的
状态机（`b34` 取值 6/7/8），源码外层 case 序 6/7/8（本机构建把外层 if 链倒序摆放，机器序才是原库的
[6][7][8]）。state-6 内层按 **源码 [0][4][11]** 写（本机构建同样倒序出机器码 [11][4][0]，与原库一致）、
state-7 内层源码 [0][11]。state-0 主体（256 项表 0x140…0x540 的均值 ×1/256 与方差 ×0.01 统计，h132/h130
递减，fT 公式）、state-4 的 14 个字段清零、state-8 的 14→0 位移搜索（阈值 32767，√2 与 1732.0，
`wTemp = 1 << wShift` 整型临时、`bShift = (uint8_t)wShift` 在**循环之后**赋值）和 14 级级联
（`fScaled = fX * (float)(1 << wShift)`、`h2e` 在**测试之前**赋值的循环携带变量，`bShift2` 循环后赋值）
的指令序列都已与原库逐条一致（只差寄存器名）。v23 修正的语义：pSTO 的 5 个增益存储映射是
`aw22[0]=fB、aw26[0]=fScaled（级联乘积）、aw22[1]=fC、aw26[1]=fD、h20=fA`（v22 映射错位）；`h2c` 来自整型
临时 `wTemp`（`vcvt.f32.s32`）；`0x0FEA5E / (uint16_t)(1 << bShift2)` 与 `h2a` 用的是 **bShift2**（第二级级联的
移位，v22 误用 bShift）；除数循环的取整修正项对负数应是 +3 / +7 / +15（`(wL2base >> 29) & 3`、`hSign >> 13`、
`hSign >> 12`，`hSign = (uint16_t)((uint32_t)wL2base >> 15)`），v22 写的 `wL2base >> 13` / `>> 12` 对负数是 −1，
语义错误；`PID_SetKP/KI` 常数 532.0f / 1506742.0f、`REMNG_ExecRamp(60000, 250)`。
残差是寄存器分配与布局：原库 `PUSH {r4-r10,lr}` 用 r9/r10/lr 存级联的 (shift, h2e) 并一律 `mov.w` 物化，重建用
r2/r3 + `movs`；state-7 的 `it ne; popne` 需要偶数个 push 寄存器（重建 7 个 + `sub sp,#4`，谓词化退化为 `bne.w`）；
`0x0FEA5E / (1 << bShift2)` 重建证明除数非零后变成 `LSR`（原库是 `udiv`，除数 `(0x10000 << s) >> 16`）；除数循环
里 `1 + (y>>k) < 3` 被代数化简。微测试证实这些形态在 `-O2/-Ofast/-ffast-math/-funroll-loops` 等开关下都不变。

`SCC_SetPhaseVoltage`（原库 4420 字节，v25 重建 4424 B，差 3820 / 4207 / 3820）：v25 轮（2026-12-29）——**case 13 的条件极性**：原库是 `cmp #0x3D08F; bhi.w 停机链; ++路径落空`，此前源码写成 `if (w544 > 0x3D08F) {停机链; return 0} ++; return 0`，本机构建把它排成停机链落空、`cmp #0x3D090; blo ++路径`（这里的"常数递减"其实只是另一极性）。改成 `if (w544 < 0x3D090u) { ++; return 0 } 停机链…; return 0` 后，case 13 与原库同形，且**switch 十个 case 的块布局顺序变得与原库完全一致**（TBH 表：1/3/11 → 12 → 2 → 13 → 4 → 5 → 0 → 6 → 9 → 8；此前 13 排在 6 之后、5 排在 4 之前），armv7/g4 文本残差 4076→3820（4424/4420 B）；armv8 4194→4207。按原库地址序重排源码 case 顺序不改变布局（switch 的机器布局由分支概率驱动，不是源码序），源码保持 0/6、1/3/11、2、12、13、4、5、8、9 的顺序即可。代价：常量池岛屿从 4 个变 8 个（原库 7 个），`.symtab` 多 6 个 `$t/$d`/`__arm_cp` 符号，所有引用未定义符号的重定位节索引随之偏移，所以全文件口径反而变差（armv7 14166→14840、armv8 一致节 56→55）；以文本与布局为准。
v23 轮（2026-12-29）——
**带 h3c 的出口全部是 `PWMC_RLDetectionModeSetDuty` 尾调用**（原库 0x730 的 `b.w` 重定位，共享尾块：case 1/3/11
重读 `[0x3c]`、case 4 用寄存器局部 h3c、case 5 用 h3cRet/0、LS 路径与 b40≠0 停机路径传 0；v22 把它们写成
`PWMC_SetPhaseVoltage(pWM, h3c)` 是错的）；默认出口（state 7/10/>13、state 8 的其他 STM 状态、case 0 的
MCI≠20）才是 `PWMC_SetPhaseVoltage(pWM, 0)`；case 1/3/11 的三路分派改写为对 **`pHandle->bState` 内存重读**的三条
顺序 if（REMNG 调用之后各有一对 Init/ExecRamp，共 3 对）；case 5 的 b3e 分派与 state 8 的 bRes 分派写成
`switch`（本机构建对 switch 出降序比较链 2/1/0、4/3/2，与原库同形）；LS 路径末尾的 Init/ExecRamp(60000,100)
与 case 5 公共尾共享（时长变量 `hDuration`）。**74 个调用重定位与原库多重集完全一致**（1 SetDuty、
2 SetPhaseVoltage、5 对 Init/ExecRamp、6 SwitchOffPWM、3 UpdateRevup…）。
v22 轮（2026-12-28 深夜）——**LS 检测块全部落源码**
（fA8/wA4 均值 → f68/f60 → 三个 PID 增益候选 → 15..0 移位搜索（uint16 移位寄存器，uxth 形态）→
pPID3-KP/pPID2-KI/双 KI 四重设置 → 失败置 bState=9 → RUC_SetPhaseFinalTorque×5（hTorque =
(int16)((int32)(f54×fInv2)−1)）→ RUC_SetPhaseDurationms(0, h32) → SCC_UpdateRevup → 坡道）；
尺寸 4352 对 4420（v22）。语义修正：case 4 的四级电流是 `f54 += f5c`（v21 误写 f54=f5c——每级加 25% 额定电流，四级 R/L 测量）；
case 1/3/11 的 h3c==60000 路径 f54 ×0.25（原库两个 ×0.5，v21 误写单个）；`wEC = wEC×0.5f`（bRes==3 读
wEC——v21 的 w124 是误读 0x1090 的 [r4,#236]=0xec）；bRes==4 的 (int32) 截断；b3f==2/4 什么都不做直接返回
（仅 b3f==5 做 RUC+8/STM==6 检查且为顺序 if）；case 2/12 拆成独立块（12：完成→bState=13，恒真返 0；
2：完成→b541?11:3 + f54=f5c=f54×0.25 + 清零 + bDC=−20；两块未完成都出口
PWMC_RLDetectionModeSetDuty(pWM, h3c 重读)——v21 曾误标为"原库无此调用"，v23 由 0x730 的重定位纠正）；
case 1/3/11 的 5 个出口与 case 4 的全部出口是 PWMC_RLDetectionModeSetDuty(pPWM, h3c)（4 用寄存器局部值，1/3/11 用
重读）；case 0/6 与 case 12 的正常结束是真 `return 0`（0x6a0）；b40==0 增益公式 `fD = f64−f28；
fD<0.2 ? 0.1f : fD×0.5f`（v21 的 f28−f64 与 0.0f 阈值都是错的）；`STO_PLL_CalcElAngleRet` 更名
`STO_PLL_CalcElAngle`（与原库符号表一致）；0x18 = pPID3（PID 句柄）。v21 轮：顶层分派的单层范围检查已对齐
（删掉源码里多余的 `bState > 13` guard）；case 5 按"公共 REMNG_Calc + RampCompleted + b3e 三路分派"
的真实结构重写（b3e==2 才做 f98 比较，wA0++ 在 StopRamp 的 else 里，REMNG_ExecRamp 时长 b3e==0 为 10、
其余 100）；b3f 子机纠错（b3f==2/4 什么都不做直接返回，只有 b3f==5 做 RUC+8/STM 检查且是顺序 if）；
两处 `0.1f` 常数纠正为 `1.1f`（KeDetection 结果 2/3 的 h114 公式）；`wEC = w124×0.5f`（不是 wEC/=2）；
fA8（0xa8）/f134（0x134）/fE0（0xe0）确认是 float 字段（stub 已改，w134 用 use-site pun 保住 Init 的
strd）；case 13 停机链的 bState 清零条件改 `(bState>10)||(mask==0)`（与 SCC_CMD 同款错误）；0x18 确认
是 PID 句柄（pPID3）。逐块解码见 [NOTES_SPV_decode.md](../NOTES_SPV_decode.md)。签名修正为
`uint16_t SCC_SetPhaseVoltage(SCC_Handle_t *)`（原桩的四参签名是错的）；顶层的 14 状态 TBH 分派、
`MCI_GetSTMState` 内层 TBH（状态 4/6/18 走 FOC 电流环）、`SCC_KeDetection` 结果分派、状态 1/3/11 的
RL 电流 ±0.2A 带宽调节（bDC ±20 饱和）、状态 2/12 的 REMNG 坡道与 `PWMC_RLDetectionModeSetDuty` 尾调用、
状态 4 的四级 R/L 测量（f70..f8c 数组、LdLq 比值）、状态 5 的 LS 检测时序链、状态 13 的 w544 计数器与
`pwmcHandle` 停机链，以及状态 8 的完整 FOC 路径（MCM_Clarke → MCM_Park → 双 PI_Controller →
Circle_Limitation → MCM_Rev_Park → PWMC_SetPhaseVoltage → STO_PLL_CalcElAngle/CalcAvrgElSpeedDpp →
VSS_CalcElAngle → SCC_KeDetection）都已按反汇编落成源码。调用 `STO_PLL_CalcElAngle`、
`STO_PLL_CalcAvrgElSpeedDpp`、`VSS_CalcElAngle`、`MCM_Clarke`/`MCM_Park`/`MCM_Rev_Park`、
`Circle_Limitation`、`PID_SetKPDivisorPOW2`/`PID_SetKIDivisorPOW2`、`PI_Controller`、
`PWMC_SetPhaseVoltage`/`PWMC_RLDetectionModeSetDuty`、`REMNG_Calc`/`REMNG_RampCompleted`/`REMNG_StopRamp`、
`MC_StopMotor1`，并引用全局 `pwmcHandle`（0x734 停机链）。
剩余 3820 / 4207 / 3820 字节是整函数范围的寄存器分配与子块布局差异（case 级顺序已一致）：入口
`mov r4,r0` 与 `ldrb r0,[r0,#0x34]` 的次序（原库 bState 进 r0，重建因 `ldrb` 先于拷贝而进 r1，之后全函数寄存器
编号整体错位）、装载相对存储的调度位置（原库"装载即用"，重建提前流水装载）、case 13 的 `w544 > 0x3D08F`
的 `cmp #0x3D090; blo` 分支极性（v25 已修正，见上）、state 8 的 bRes 3/4 块、`cmp #C;bcc` vs
`cmp #C-1;bls` 等，多为 5ee92200 后端的调度/分配选择；v25 的经验是先看原库分支极性（见 case 13），再判为不可控。

## 4. 工具链注意

- armclang 需要 `ARM_TOOL_VARIANT=ult`（社区版许可）；`AC6_622` 指向 6.22 安装目录。
- armclang 的警告（例如 `MCI_FaultProcessing` 的指针类型）不影响代码，桩头只保证偏移与原型。
