# impedcorr.o 复刻说明

原始文件：`libImpedCorr.lib` → `impedcorr.o`（17124 字节，Arm Compiler 6.21）。

## 结果

| 项目 | 结果 |
|---|---|
| 代码节（`.text.*`、`.ccmram`）、重定位、`.ARM.exidx` | 完全一致 |
| 符号表（61 个符号） | 完全一致 |
| DWARF 行表（每行每列） | 完全一致 |
| DWARF 类型/变量/内联信息（DIE）、`.debug_loc`、`.debug_frame`、`.debug_ranges`、`.debug_abbrev` | 完全一致 |
| 全文件 | 16464 / 16464 字节，仅 3 字节不同（见 METHOD.md 第 6 节） |

## 算法（依据反汇编 + 行表还原）

```c
IMPEDCORR_init(pMemory, size)
    if (size >= sizeof(IMPEDCORR_Obj)) { pHandle = pMemory; memset(pMemory, 0, size); }
    return pHandle;

IMPEDCORR_setVoltageFilterPole_rps(pHandle, pole)        /* 内联到 setParams */
    if (pole <= 0) return;
    pHandle->VoltageFilterPole_rps_actual = pole;
    wxh = pole / pHandle->cycleFreq_Hz;                              /* 连续域极点 × 采样周期 */
    pHandle->voltagePole_Ts = FIXP30(2·wxh / (wxh + 2));             /* 双线性（Tustin）变换 */
    pHandle->voltagePole_timeconst = FIXP24(pHandle->fullScaleFreq_Hz * 2π / pole);
    pHandle->L_fullscale = fullScaleVoltage_V / fullScaleCurrent_A / pole;

IMPEDCORR_run(pHandle, pIab_pu, pUab_pu, Fe_pu)          /* 放在 .ccmram，每个 PWM 周期调用 */
    /* 1. 电压采样延迟补偿：Uab_now·(1−K) + Uab_prev·K */
    KdelayNow = 1 − pHandle->KsampleDelay;
    Uab_lp = Uab·KdelayNow + Uab_prev·KdelayPrev;

    /* 2. 电流的梯形（Tustin）平均 + 一阶低通 */
    Itustin = (Iab + Iab_prev) >> 1;
    Iab_lp += FIXP30_mpy(Itustin − Iab_lp, voltagePole_Ts);
    Iab_hp  = Iab − Iab_lp;                                          /* 高频电流分量 */

    /* 3. 反电势：e = u − L·di/dt − R·i（电流低频分量流过 R，高频分量流过 L） */
    EmfTemp = Uab_lp − FIXP_mpyFIXPscaled(Iab_hp,  &Ls_fps)
                      − FIXP_mpyFIXPscaled(Iab_lp,  &Rs_fps);
    pHandle->Emf_lp = EmfTemp;                                       /* 滤波后的反电势 */

    /* 4. 旋转补偿：反电势矢量在一个采样周期内转过 Fe·Ts，e^{jθ} ≈ 1 + jθ，
          即 A 分量减去 B 分量的小角度项，B 分量加上 A 分量的小角度项 */
    Emf.A = EmfTemp.A − FIXP24_mpy(FIXP_MPY((int64_t)Fe_pu << 2, EmfTemp.B, 32), voltagePole_timeconst);
    Emf.B = EmfTemp.B + FIXP24_mpy(FIXP_MPY((int64_t)Fe_pu << 2, EmfTemp.A, 32), voltagePole_timeconst);

    Iab_prev = Iab;  Uab_prev = Uab;  Uab_lp(handle) = Uab_lp;
    return pHandle->Emf;
```

## 确定 / 推定

**由 DWARF 和代码直接确定**：全部函数名与原型；`IMPEDCORR_Obj` / `IMPEDCORR_Params` 的成员、类型、偏移和声明行号；
所有局部变量的名字、类型、声明行；每条语句所在行与列；全部常量（`0x40000000` = 1、`2π`、`2^24`、`2^30`、`0x70` 字节的对象大小）与运算。

**属于推定（不影响生成的目标文件）**：
- 注释内容、空行里原本有什么；每行的前导空白（列号一致即可）。
- 节属性宏的名字 `CCMRAM`（原文件里必然有等价的 `__attribute__((section(".ccmram")))`）。
- 等价写法：`FIXP30(1.0f)` 也可能写成常量；`6.2831853f` 可能来自某个宏；`(int64_t)Fe_pu << 2` 的具体拼写；
  `(Iab.A + Iab_prev.A) >> 1` 的括号形式等。这些写法生成完全相同的指令。
