# SCC_SetPhaseVoltage 原库反汇编解码笔记（2026-12-29 更新；v24 轮加 §13 函数顺序，v25 轮加 §14 case 13 极性）

供下轮继续收敛用。原库 armv7 对象 `.text.SCC_SetPhaseVoltage`（4420 字节）逐块解码结果。
地址均为节内偏移。

## 1. 顶层分派（已对齐 ✓）

```
0x0:  PUSH {r4-r11,lr}; sub sp,#4; VPUSH {d8-d10}; sub sp,#0x18
0xc:  mov r4, r0; ldrb r0, [r0,#0x34]   (bState)
0x12: cmp r0, #0xd; bhi 0x648           (单层范围检查；>13 与 7/10 同到默认)
0x18: ldr r9, [r4,#0x38]                (pREMng → r9；我们出 r11，RA)
0x1c: TBH 表（基址 0x20）:
      state 0→0x454   1,3,11→0x3c   2→0x290   4→0x340   5→0x3dc
      6→0x45e   7,10→0x648(默认)   8→0x4cc   9→0x4b4   12→0x1fc   13→0x324
```

v21 修正：删掉了源码里 `if (bState > 13) return PWMC_SetPhaseVoltage(pPWM,0)` 的显式 guard
（它制造了双层范围检查）——switch 的 default 已经处理。

## 2. 共享出口（重要：源码里大量 `return 0u` 实为 fallthrough！）

**v23 纠错：被调函数是 `PWMC_RLDetectionModeSetDuty`，不是 `PWMC_SetPhaseVoltage`。** 依据：原库
`.rel.text.SCC_SetPhaseVoltage` 在 0x730 有 `R_ARM_THM_JUMP24 PWMC_RLDetectionModeSetDuty`，而
`PWMC_SetPhaseVoltage` 的重定位只有两处（0x55c FOC 路径的 `bl`、0x658 默认出口的 `b.w`）。v21/v22 写成
`PWMC_SetPhaseVoltage(pPWM, h3c)` 并注"原库无 SetDuty 调用"是误读（只看了 disassembly 的 `b.w` 目标，没看重定位）。

- **0x720 出口**：`ldr r0,[r4](pPWM); ldrh r1,[r4,#0x3c](h3c 重读); add sp/vpop/pop; b.w PWMC_RLDetectionModeSetDuty`
  — 到达：0xdc（case1/3/11 的 bDC<0 且 h3c==60000 内层，**h3c 刚被写成 0，所以必须重读**）、0x148、
  0x1ac、0x1d4（case 1/3/11 分派出口）、0x1f8（state 11 路径）、0x6ea/0x71c（case 2 的两出口）、
  0x8c4（case 4 的 b90≤3 完成路径）、0x970（b40≠0 停机路径）。
- **0x724 出口**（跳入上面尾块的 epilogue）：0xf7a `ldr r0,[r4]; uxth r1, r5; b 0x724`（case 4：寄存器里的
  局部 h3c，**不重读**；到达 0x862、0x8c4 之前等）、0x1088 `ldr r0,[r4]; mov r1, r6; b 0x724`（case 5：r6 =
  b3e==2 时的 h3c、否则 0；LS 路径 r6=0（0x101c 置）；b3e 其他值 r6=0）。
  ⇒ 源码：case 1/3/11 与 case 2 用 `PWMC_RLDetectionModeSetDuty(pPWM, pHandle->u3c.s3c.w3c2)`，
  case 4 用局部 `h3c`，case 5 用 `h3cRet`，LS/b40≠0/b3e 其他传 0u。
- **0x6a0**：`movs r0,#0; pop` — 真 return 0（state 12 的 RampCompleted→state13 路径）。
- **0xf32**：`mov r0, r8; pop` — 返回 r8 = state 8 FOC 路径里 PWMC_SetPhaseVoltage 的返回值（=源码 hRet）。
- **0x648**：默认出口 = `PWMC_SetPhaseVoltage(pPWM, 0)`。

⇒ 源码 cases 1/3/11、4、5 的 `return 0u` 应改为 `break` 到公共尾
`return PWMC_SetPhaseVoltage(pHandle->pPWM, <h3c 入口局部>)`；
case 1/3/11 的三条路径用**重读** pHandle->u3c.s3c.w3c2（块内 h3c 有写）。
v21 尚未做这一步（会全局改变布局，值得单独一轮做）。

## 3. case 1/3/11（共享块 0x3c..0x1fc，448 字节）

入口：fInv = f4c/(f18·65536·f1c)；fTmp = (−fIb·fInv − fIa·fInv)·0.5（**原库形态**，vnmul+vsub+×0.5；
本机构建恒折叠为 (a+b)·−0.5 — 构建级，4 种源码写法都不改变）。

```
fTmp < f54 ?
 ├─ 是：h3c≤59999→h3c+1；fDiff=f54−fTmp；fDiff<0.2 ? →0x168(bDC++ sat20) : →0xb8(bDC−− sat−20)
 └─ 否：h3c≠0→h3c−1；fDiff=fTmp−f54；fDiff<0.2 ? →0x168 : →0xb8
之后（bDC 已存）：
 ├─ bDC<0 → 0xd4：
 │    h3c==60000 ? ≠→出口。=：
 │    【重算 fInv】（重新 vldr f18/f1c/f4c——不是复用入口的！）
 │    h3c=0; bDC=−20; f54 = fTmp2 × 0.5 × 0.5（两个 ×0.5！=×0.25，v19 写的单 ×0.5 是错的）
 │    b9c++；b9c≥3 → bState=9
 │    → 0x720（h3c 重读出口）
 └─ bDC≥0 → 0x180：bState 分派（r0=入口 bState，寄存器里还活着）：
      ├─ ==1：bState=2; REMNG_Init(pREMng); REMNG_ExecRamp(pREMng, 60000, pParams->h32)
      ├─ ==3：→0x1b4: bState=4; REMNG_Init; REMNG_ExecRamp(pREMng, h3c, pParams->h34)
      └─ ==11：→0x1d8: bState=12; w544=0; REMNG_Init; REMNG_ExecRamp(pREMng, h3c, pParams->h34)
      **三条 if 是对 `pHandle->bState`（内存）的顺序判断**：第一次比较用入口寄存器 r0（无调用，CSE 掉装载），
      0x1a0/0x1ce 在 REMNG 调用之后 `ldrb` 重读；三条路径各有自己的 Init/ExecRamp（0x18c/0x19c、0x1bc/0x1ca、
      0x1e6/0x1f4，共 3 对，不被尾合并）。⇒ 源码写 `if (pHandle->bState == 1u) {...} if (pHandle->bState == 3u) {...}
      if (pHandle->bState == 11u) {...}`，不用局部 bState。
```

## 4. case 2 / case 12（0x290 / 0x1fc，各自 148 字节，不共享入口）

同款带宽比较序列；state 12 的续接块被块布局挪到 0x65c/0x678/0x686：
- 0x686 后：REMNG_Calc; REMNG_RampCompleted; 完成→bState=13; `movs r0,#0; return 0`（0x6a0 真 0 返回）
- state 2 的对应续接在 0x6b0 区（同样结构）

## 5. case 4（0x340..0x3dc + 续接 0x784..0x8f4）

入口同款带宽块（bInc/bDec 判定）→ REMNG_Calc → wB4++ → fAC += fTmp；f60 = hDpp·hAng·1.5259e-5；
fB0 += f60·f60? （0x84e: vmul s0, s2, s0 — fB0 += (h3c2f×2^-14)×f60）→ REMNG_RampCompleted：
- 未完成 → 0xf7a 出口
- 完成：fIMean=fAC/(float)wB8?（[r4,#180]=0xb4 wB4? 需再核）；fBMean=fB0/…；
  b90++ → f94=fIMean；fArr[0x70+b90*4]=fIMean；fArr2[0x80+b90*4]=fBMean；
  b90>3 → bState=5; b3e=0; REMNG_Init; REMNG_ExecRamp(60000,100)；b90≤3 →
  f54=f5c=f54·0.25；fAC=fB0=wB4=0；bDC=−20；（0x6f0：b3e=3 或 11 的选择：cmp r0,#0—
  待查 r0 来源）bState=3 或 11 → 出口

## 6. case 5（0x3dc + 0x8cc..0xa2c，v21 已按此重写 ✓）

```
fTmp 计算（同上）；b3e = [0x3e]
b3e==2：fTmp ≥ f98 → REMNG_StopRamp；否则 wA0++
b3e==0：fTmp < 0.01 → REMNG_StopRamp
b3e==1：无
公共：REMNG_Calc；REMNG_RampCompleted==0 → 出口；否则 b3e 分派：
  ==2：b3e=0；fA8 += fIPDfactor·(float)wA0·f64；wA4++；
       wA4==20 → bState=6; MCI->State=8; SwitchOffPWM; RLDetectionModeDisable; →LS 检测（§7）
       wA4≠20 → r5=100 尾
  ==1：b3e=2; wA0=0 → r5=100 尾
  ==0：b3e=1 → r5=10 尾
  其他 → 出口
尾（0x1076）：REMNG_Init; REMNG_ExecRamp(pREMng, 60000, r5)
```
注意 fA8（0xa8）是 **float 字段**（v21 已改 stub）；wA4（0xa4）uint32。

## 7. LS 检测块（0xa36..0xad8 起，**v22 已落源码 ✓**）

wA4==20 之后：
```
pFdbk = [r4,#4]
fMean = fA8 / (float)wA4        → f68 = fMean（[r4,#104]）
fProd = (float)pFdbk[+2] × (float)pFdbk[+6] × 6.103515625e-05f (2^-14, 0x9dc=0x37800000)
        → f60 = fProd（[r4,#96]）
fDen  = fProd × f18 × f1c / f4c
fRate = f134（0x134 按float读；stub 已改 w134+use-site pun）
candA = (fMean × fRate) / fDen
candB = (fRate × f64 × fIPDfactor) / fDen
candC = fE0（0xe0 按float读）× candA
```
然后 **16→0 移位搜索循环**（0xae0..0xd42，4x 展开：r1=12,8,4,0 各测 r1+3..r1+0）——
【v22 已按此落码：三对 uint16 移位寄存器（uxth 形态），每对配套 int32 值寄存器，测试序
A→C→B；`subs r1,#4; adds rX,r1,#4; beq` 的 4x 倒数展开，`(int32)(cand×(float)(1<<s)) < 32767`，
移位寄存器初值 16=未找到】：

候选映射（v22 从 0xb1e/0xb52 的 vmul 操作数确认）：
- candA = (fMean×fRate)/den → (r0,r11) 对 → pPID3 的 KP（PID_SetKPDivisorPOW2 + PID_SetKP）
- candC = fE0×candA → (r5,r10) 对 → pPID2 的 KP
- candB = (fRate×f64×fIPDfactor)/den → (r9,r8) 对 → 两个 PID 的 KI（同一个除数与值喂 pPID3+pPID2）
三个检查各自独立失败→bState=9 并继续后面的检查（不中止）；KI 失败直接跳到 RUC 块（跳过 KI 四连设）。
对每个 shift（15..0 降序）：若某候选的 shiftReg==16（未找到）且
`(int32_t)(cand × (float)(1u << shift)) < 32767` → shiftReg = shift。
6 个移位寄存器：r0, r5, r8, r9, r10, r11（各对应一个增益候选；r12=16 常量）。
循环完成（0xf84）：
```
shift1==16 → bState=9 → 0xfc4（跳过 PID 设置）
否则 PID_SetKPDivisorPOW2(pPID3@0x18, shiftA); PID_SetKP(pPID3, (int16)(cand×2^shiftA))
再查 shift2==16 → bState=9
PID_SetKPDivisorPOW2(pPID2@0x1c, …); PID_SetKP(pPID2, …)
PID_SetKIDivisorPOW2(pPID3, r5); PID_SetKI(pPID3, r5)
PID_SetKIDivisorPOW2(pPID2, r5); PID_SetKI(pPID2, r5)
RUC 块（0xff8）：fInv2 = f18·65536·f1c/f4c（注意：倒数！不是 fInv）
  hTorque = (int16)((int32_t)(f54 × fInv2) − 1)
  RUC_SetPhaseFinalTorque(pRUC, 0..4, hTorque)
  SCC_UpdateRevup(pHandle)
  REMNG_Init; REMNG_ExecRamp(pREMng, 60000, 100)
  → 0x1088 出口（h3c 用寄存器 r6）
```
stub 已补：0x18 = pPID3（PID 句柄；v19 误标为 pad18）。

## 8. case 8 + b3f 子机（部分修正 ✓，v21）

```
0x4cc: MCI_GetSTMState → 4/6/18 走 FOC（0x50c..0x5ce: Clarke→Park→双PI→Circle_Lim→Rev_Park
       →PWMC_SetPhaseVoltage（结果存 r8）→STO_PLL×2→VSS）
0x5b0: b3f>5 → 0xf32（return r8）
0x5ba: TBH 表（基址 0x5be）:
      b3f 0→0x5cc(SCC_KeDetection 调用)  1→0xda0(积累)  2→0xf32(直接返回!)
      3→0xd44(REMNG 链)  4→0xf32(直接返回!)  5→0xf14(RUC+STM 检查)
```
- **b3f==2 和 ==4 什么都不做，直接返回**（v19/v20 源码里 b3f==2 做 RUC/STM 检查是错的）
- **b3f==5**：`if (RUC+8 == 0) b3f = 3; if (STM == 6) b3f = 4;`（顺序 if，不是 else-if！）
- b3f==3：REMNG_Calc; 完成 → h114 = |(int32_t)(hSpd·0.5f)·1.1f|（**1.1f 不是 0.1f**，
  (int32) 不是 (int16)）；b3f=4
- b3f==0（KeDetection 结果，0x5cc）：
  - ==4：wE8=(uint32)((float)w124·0.8f); UpdateRevup; bState=6; MCI->State=8; SwitchOffPWM;
         loseControlEvent++ → return hRet
  - ==3：wEC=(uint32)((float)w124·0.5f)（**不是 wEC/=2！**）; UpdateRevup; bState=6; …;
         stillEvent++ → return hRet
  - ==2：wE8 = hSpd·6; h114 = |hSpd2·1.1f|（**1.1f 不是 0.1f**）; b3f=1; fBC=fC0=fC4=fC8=0; wCC=0
  - 其他 → return hRet
- b3f==1（0xda0）：积累（fBC += IqdHF·fInv…，注意 ldrsh 的是 pFV+8/0x12/0x14）；
  wCC≥10000 → 均值→sqrt 半径→f6c=(…)·1.2266·1000/(fSpd10·60)（[pSTC+0x98]=f6c）；
  fD0 = f60/1.7325·(fSpd10·60/半径)（[r4,#208]=0xd0）；b3f=2

## 9. 其他已修正（v21）

- case 13 停机链的 bState 清零条件：`(bState > 10) || (mask == 0)`（与 SCC_CMD 同款，
  v20 的 `≤10` 嵌套是错的）
- 0x18 字段是 PID 句柄（pPID3）

## 10. 构建级残差形态（SPV 内确认）

- r9（pREMng）vs r11：RA
- 入口 s0/s4 常数槽、fInv 寄存器编排：RA
- (−a·c−b·c)·d → (a·c+b·c)·−d 折叠：构建级（独立实验 4 种写法全折叠）
- `cmp #0; bpl` vs `cmp #-1; bgt`（bDC≥0 测试）：分支常数递减，构建级


## 11. v22 新增解码（全部已落码）

- **case 2 / case 12 是独立块**（入口 0x290 / 0x1fc，各自 148 字节带宽跟踪 + 各自的 REMNG 续接）：
  - case 12 续接（0x686）：REMNG_Calc; REMNG_RampCompleted; 完成→bState=13；**恒真返 0**（0x6a0
    直落 pop pc，无尾调用）。未完成也返 0。
  - case 2 续接（0x6da）：REMNG_Calc; RampCompleted; 完成→bState = b541 ? 11 : 3、f54=f5c=f54×0.25、
    fAC=fB0=wB4=0、bDC=−20；**未完成与完成都出口 0x720**（PWMC_SetPhaseVoltage(pPWM, h3c 重读)）。
  - v19 标注的 "PWMC_RLDetectionModeSetDuty 尾调用" 是误标——原库 SPV 无此调用（重定位表证明）。
- **case 4 四级电流公式：f54 = f54 + f5c**（0x8ae 的 vadd s0,s2,s0；每级加 25% 额定电流，b90=0..3
  四级 R/L 测量；v21 误写 f54=f5c）。
- **case 1/3/11 的 h3c==60000 内层：f54 = fTmp2 × 0.5 × 0.5**（0x12e+0x132 两个 vmul s2,s0,s2，
  s2=0.5 寄存器复用；v21 误写单个 ×0.5——值差 2 倍）。
- **bRes==3（KeDetection）：wEC = (uint32)((float)wEC × 0.5f)**（0x1090 读 [r4,#236]=0xec=wEC，
  vcvt.u32 收尾；v21 误读成 w124——那是 bRes==4 的 0x10d0 [r4,#292]=0x124）。
- **b40==0 增益公式**（0xf40）：`fD = f64 − fParams[0x28]`（LdLq 均值减 ResistorOffset，方向！）；
  `fGain = fD < 0.2f ? 0.1f : fD × 0.5f`（s16=0.5 来自 case 4 入口的 0x37e——跨块复用！）；
  f64 = fGain；f98 = f94×0.63；wA4=fA8=0（strd）。
- **0x18 = pPID3**（PID 句柄，v19 误标 pad）；`STO_PLL_CalcElAngleRet` 应名 `STO_PLL_CalcElAngle`
  （原库符号表；带 (pSTO, ptr) 双参返回 int16）。
- **出口总表**（v23 已按此落码；被调函数见 §2 的纠正——是 `PWMC_RLDetectionModeSetDuty`）：
  - 0x720/0x724（尾调用 SetDuty）：case 1/3/11 与 case 2 用 h3c **重读**（0x720）；case 4 用 r5=局部 h3c、
    case 5 用 r6（b3e==2 为 h3c、否则 0；LS 路径 r6=0）、b3e 其他值 r6=0（0x1088）、b40≠0 停机路径 r5=0
  - 0x6a0（真返 0）：case 0/6、case 9、case 12 恒返、case 13 的 w544++ 路径
  - 0xf32（真返 r8）：state 8 FOC 路径与 bRes 2/3/4、b3f 2/4/5（返回 PWMC_SetPhaseVoltage 的结果）
  - 0x648（默认）：PWMC_SetPhaseVoltage(pWM, 0)——state 7/10/>13、state 8 的其他 STM 状态、case 0 的 MCI≠20


## 12. v23 新增解码（已落码）

- **出口被调函数纠正**（见 §2）：h3c 出口全部 `PWMC_RLDetectionModeSetDuty`；默认出口（state 7/10/>13、
  state 8 的其他 STM 状态、case 0 的 MCI≠20）才是 `PWMC_SetPhaseVoltage(pWM, 0)`（0x648）。
- **case 1/3/11 分派**：`pHandle->bState` 内存重读的三条顺序 if（见 §3）。重建机器码现与原库同形：
  `cmp r0,#1; bne → [cmp 3 → …; cmp 11 → …; b → 出口]`。
- **case 5 的 b3e 分派是 `switch`**：原库 `cmp 2 → beq.w 0x9e0; cmp 1 → beq.w 0x9c8; cmp 0 → bne.w 0x1088;
  [0] 内联`——降序比较链是 switch 降低的签名（if 链写法在 5ee92200 上出 `[2] 内联` 或 `[1] 内联`，三种源码序都不对）。
  同理 **state 8 的 bRes 分派是 `switch`**（`cmp 4; beq → 0x10d0; cmp 3; beq → 0x1090; cmp 2; bne → 0xf32; [2] 内联`）。
- **LS 路径的 Init/ExecRamp 与 case 5 公共尾共享**：原库 0x1074 `movs r5,#0x64; 0x1076: Init; ExecRamp(60000, r5)`
  同时是 b3e==2/1 路径（r5=100）、b3e==0 路径（r5=10，从 0x9c4 跳 0x1076）和 LS 路径（0x1070 UpdateRevup 后顺落）
  的尾块；LS 块在 0x101c 置 r6=0。⇒ 源码：LS 块末尾不写 Init/ExecRamp，只置 `h3cRet = 0`，落到公共尾
  `REMNG_Init; REMNG_ExecRamp(60000, hDuration); return SetDuty(pWM, h3cRet)`，`hDuration` 默认 100、b3e==0 为 10。
- b3e==2 的 f98 比较：`fTmp >= f98 → REMNG_StopRamp` 的 StopRamp 调用被原库放到 0x994（与 Calc/RampCompleted
  同一块，由 0x8da `bge 0x994` 进入）；wA0++ 路径（0x8dc）跳过它到 0x99a。两处 StopRamp（0x44a 的 `bllt` 是
  b3e==0 的 fTmp<0.01）与原库重定位一致。
- case 4 的 b90>3 路径：`bState=5; b3e=0; Init; ExecRamp(60000,100)` 后**顺落**进 3 个 LdLq 比值 → f64 的计算，
  再 `b40==0 → 0xf40（增益公式）` / 否则 `bState=10; MCI->State=8; SwitchOffPWM; Disable; SetDuty(0)`（0x970）。
- case 13：`w544 > 0x3D08F` → 停机链（0x734：`pwmcHandle` 全局、SwitchOffPWM、Disable、MC_StopMotor1、
  bState 清零条件 `(bState>10)||(mask==0)`、w544=0、b541=0）；否则 `w544++; b 0x6a0`（真 return 0）。
- 重定位多重集（74 项）与原库完全一致后的剩余差异是 RA/布局：入口 `mov r4,r0`/`ldrb r0` 的先后、
  装载提前、case 13 的 `cmp #0x3D090; blo`（常数递减导致分支概率翻转、停机链内联）。

## 13. v24：TU 函数顺序（已按原库重排）

原库 `.text.*` 节序 = 原源码定义顺序：Init, InitKeDetRevup, CMD, ForceProfile, Stop, Start, CheckOC_RL,
SetNominalCurrent, UpdateRevup, **SetPhaseVoltage**, KeDetection, MF, DetectBemf, STO_ReInit, GetState,
GetEstNominalSpeed, StopProfile, Fitab, CheckBemf, SetNominalSpeed, GetResistorOffset, GetStartupCurrentS16,
SetPBCharacterization, SetResistorOffset（SPV 第 10 个 → `__arm_cp.9_*`，MF 第 12 个 → `__arm_cp.11_*`）。
clang 的发射规则：函数定义的 `llvm::Function` 在首次被已发射代码引用处创建，否则在自己的顶层声明处创建。
所以 SPV 紧跟 KeDetection 之前（SPV 引用 KeDetection，创建于 SPV 体内）；`[CheckOC_RL, SNC, UR]` 要求
CheckOC_RL 先引用 SNC（内联掉的调用）。v23 及之前把 SPV 放在第 20 个是错的；v24 源码已按此顺序重排，
三个目标 95 个节同名同序。`.symtab` 剩余差异只是 SPV/MF/KeDetection 内常量池岛屿的 `__arm_cp` 位置
与随之而来的 `$t/$d` 编号。

## 14. v25：case 13 极性与 switch 块序（已落码）

原库 case 13（0x324）：`ldr.w r0,[r4,#0x544]; movw r1,#0xd08f; movt r1,#3; cmp r0,r1; bhi.w 0x734(停机链);
adds r0,#1; str.w r0,[r4,#0x544]; b 0x6a0`。v24 及之前源码写成 `if (w544 > 0x3D08F) {停机链; return 0}
w544++; return 0`，本机构建输出 `cmp #0x3D090; blo.w ++路径` + 停机链落空，并让整个 switch 的块序偏离原库
（13 排到 6 之后、5 排到 4 之前）。v25 源码：
```c
if (pHandle->w544 < 0x0003D090u) { pHandle->w544 = pHandle->w544 + 1u; return 0u; }
PWMC_SwitchOffPWM(pwmcHandle[0]); PWMC_RLDetectionModeDisable(...); /* bState 清零 */ MC_StopMotor1();
pHandle->w544 = 0u; pHandle->b541 = 0u; return 0u;
```
编译后 case 13 与原库同形，TBH 表变成 1/3/11→12→2→13→4→5→0→6→9→8（= 原库）。实验记录：
- `if (w544 < C) {++}` / `if (w544 <= 0x3D08F) {++} else {}` / 带局部 w544 的写法：结果相同（3820）。
- ++ 路径的 `return 0u` 改成 `break` 到 switch 后的 `return 0u`（0/6、12 也改 break）：字节完全相同——
  编译器已做同样的合并；原库 `b 0x6a0` 跳共享出口块只是布局差异（我们仍内联 epilogue）。
- 按原库地址序重排源码 case（1/3/11,12,2,13,4,5,0/6,9,8）：TBH 表不变、3866——switch 的机器布局不是
  源码序，是分支概率/链合并驱动的；源码 case 顺序不可控也不必控。
- 停机链在 c1 下位于 0x68c（原库 0x734），`b 0x6a0` vs 内联：仍是布局层差异。
- 常量池岛屿：v24 4 个、v25 8 个、原库 7 个 → `.symtab` 多 6 符号，全文件口径变差属噪声。
