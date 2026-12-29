# SCC_MF 原库反汇编解码笔记（v23，2026-12-29）

原库 armv7 `.text.SCC_MF`（2260 字节）。地址为节内偏移。本轮把机器码结构对齐到与原库同形（state-0 主体
145 条、state-8 的移位搜索与级联、级联目标块都逐条一致，只差寄存器名与地址），并修正了几处语义。

## 1. 顶层

```
0x0: PUSH {r4-r10,lr}; mov r4,r0; ldr r0,[r0,#0xc]; ldr.w r8,[r4,#0x38](pREMng); bl MCI_GetSTMState
0x10: ldrb.w r1,[r4,#0x34]  (pHandle->bState)
0x14: cmp #8; beq.w 0x2bc | cmp #7; beq.w 0x2a0 | cmp #6; bne.w 0x404(pop)   ← switch 降低的降序链
state 6 (0x26): cmp r0,#0xb; beq.w 0x408(FaultAck 共享块) | cmp #4; beq.w 0x588 | cmp #0; bne.w 0x404
                 [0] 内联：0x38 … 0x29c
```

源码写法：外层 case 序 6/7/8（本机构建倒序摆放，机器序才是原库的 [6][7][8]）；**state-6 内层按源码
[0][4][11] 写**（同样倒序出机器码 [11][4][0] 且 [0] 内联；写成 switch 结果相同）；
**state-7 内层按源码 [0][11] 写**（机器码 `cmp 11; beq.w 共享块; [0] 内联`）。
原库 state 7 是 `cmp 11 → beq.w 0x408; cmp 0; it ne; popne; StartMotor; bState=0; b 0x404`——
`it ne; popne` 只在栈帧为纯 `push`（偶数个寄存器）时出现；重建是 7 个寄存器 + `sub sp,#4`，谓词化退化为
`bne.w`（微测：奇数 push 一律 `cbnz/bne`）。

## 2. state 0 主体（0x38…0x29c，145 条，重建逐条一致）

```
b540==0 → RLTurnOnLowSidesAndStart; h130=1000; h132=5000; wB8=0; b540=1; return (0x5dc)
h132==0 → 0x624（fT 公式）；否则 h132--; fSum=Σ fArr[0..255]（0x140 起，×0x80 步半缓冲交错，8×展开）
fMean=fSum/256; fVar=Σ(fArr[i]-fMean)²; fVar/256 > 0.01 → h130=1000; return (0x614)
h130!=0 → h130--; return (0x614)
fT = (1 - f64/(f68·fRS))·0.25; b540=0; fD4 = (fT+0.25-2)·fRS + f64/f68;
fD8 = f68·(fRS·(fRS·(fT·0.25 + (1-fT)-0.25))); MCI_StartMotor; b PWMC_SwitchOffPWM (尾调用 0x69a)
```

## 3. state 4（0x588…0x5be）与 state 7（0x2a0）、state 8 入口（0x2bc）

state 4：`bState=8; b3f=0; bF0=0; h11c=0; b11e=0; h120=0; w124=0; w13c=0; b128=1;
fBC=fC0=fC4=fC8=0(strd×2); wCC=0; pop`（14 个存储，顺序固定）。

state 8（b3f==2）入口：
```
s2=fD0(0xd0); s6=f6c(0x6c); s8=1.4142; s0=fRS(0x44); s1=f68(0x68); s6=s2·s6; s10=1732; s4=f64(0x64);
s14 = s6·s8/s10 (fS14); s6 = s1·s0; s3 = s64/(f68·fRS); s4=0.0; s12=32767;
r1=14 (wShift); r2=1; s6=0 (fD=0); s8=0 (fC=0); b 0x318
```
搜索循环（2× 展开，`subs r1,#2; beq 0x414`）每半轮：
```
r0 = 1 << wShift  (整型临时 wTemp) → vmov s10; vcvt.f32.s32 s7 = (float)wTemp
fA = s3·s7            > 32767 → continue        (s10)
fB = fD4/fRS·s7       |·|> 32767 → continue     (s4)
fC = fS14/(fRS·(f68·f50))·s7  > 32767 → continue (s8)
fD = (float)h4c/(fRS·(f68·f50))·s7 > 32767 → continue (s6)
成功：uxtb.w r12, r1 (bShift = (uint8)wShift)；循环后存 h2c = wTemp (strh r0,[r3,#0x2c])
循环耗尽（0x414）：r12=0 (bShift=0)，wTemp 的"最后值"=2
```
⇒ 源码：`uint8_t bShift = 0u; int32_t wTemp = 2; for (wShift = 14; wShift != 0; wShift--) { wTemp = 1 << wShift;
float fS7 = (float)wTemp; …; continue ×4; break; } bShift = (uint8_t)wShift;`——**bShift 在循环之后赋值**
（未命中时 wShift==0 → 常量 0），wTemp 是循环携带的整型。

## 4. 级联（0x41e…0x586，14 级全部展开）

```
s1 = fD8·f50/fS14/fRS (fX)
对 s = 14..1：|fX·2^s| ≤ 32767 → (r9 = s, lr = 1<<s, 乘积留在 s14)，b 0x71c；16/8/4 用 vmov 立即数，×2 用 vadd
最后一级：mov.w lr,#2; mov.w r9,#1 在比较之前；ble → 0x71c(mov r10,r9)；否则 mov.w r10,#0; b 0x71e
0x71c: mov r10, r9 (bShift2 = (uint8)wShift)
```
⇒ 源码：`uint8_t bShift2; uint16_t h2e; float fScaled; for (wShift = 14; wShift != 0; wShift--) {
fScaled = fX * (float)(1 << wShift); h2e = (uint16_t)(1 << wShift); if (fabsf(fScaled) <= 32767.0f) break; }
bShift2 = (uint8_t)wShift;`——fScaled 与 h2e 是**测试之前赋值**的循环携带变量（未命中时取最后一级的值
fX·2 / 2），bShift2 循环后赋值（未命中为 0）。原库目标块一律 `mov.w r9,#N; mov.w lr,#M`（高寄存器），
重建是 `movs r2/movs-mov.w r3`，属寄存器分配差异。

## 5. pSTO 存储与除数链（0x71c…0x8c6）

```
strh r0,[r3,#0x2c]  = wTemp (h2c)          strh r1,[r3,#0x22] = (int16)fB   (aw22[0])
strh r2,[r3,#0x24]  = (int16)fC (aw22[1])   strh r6,[r3,#0x26] = (int16)fScaled (aw26[0])
strh r7,[r3,#0x28]  = (int16)fD (aw26[1])   strh r5,[r3,#0x20] = (int16)fA (h20)
strh.w r12,[r3,#0x11c] = bShift              strh.w lr,[r3,#0x2e] = h2e
strh.w r10,[r3,#0x11e] = bShift2             strh r1(=0),[r3,#0x32] / strh r2 (h32)
r12 = (0x10000 << bShift2) >> 16 ; udiv r7, 0xFEA5E, r12   ← 0x0FEA5E / (1 << bShift2)，用 bShift2（不是 bShift）
除数循环（0x784…0x7d0）：hL0=(uint16)(x+1)<3 → d<<1|1；hL1=1+(int16)(x+((uint16)x>>15))>>1 <3 → d<<2|2；
  hL2 = 1 + (int16)(x + ((wL2base>>29)&3)) >> 2 <3 → d<<3|3   （UBFX #29,#2）
  hSign = (wL2base >> 15) & 0xffff (UBFX #15,#16)；
  hL3 = 1 + (int16)(x + (hSign>>13)) >> 3 ;  x = (int16)(x + (hSign>>12)) >> 4 ; d<<=4; n+=4; hL3≥3 → 循环
h2a = ((int16)d × (1<<bShift2) × 0x6488DC5 >> 32 >> 8) + 符号修正    ← 也用 bShift2
PID_SetKP((int)(fD0·532.0f·f48/fRS)); PID_SetKI((int)(fD0·1506742.0f·f48/fRS²·0.25)) (pPID = pSTO+0x34)
hElSpeedDpp = SPD_GetElSpeedDpp(pSPD); PID_SetIntegralTerm(pPID, KIDivisor·hElSpeedDpp); pSTO[+4] = pSPD[+4]
REMNG_Init(pREMng); REMNG_ExecRamp(pREMng, 60000, 250); b3f = 3; pop
```
v22 的映射错误：aw22[0]/aw26[0]/aw22[1]/aw26[1]/h20 曾写成 fC/fD/fB/fS14/fA，正确是 fB/fScaled/fC/fD/fA；
除数与 h2a 曾用 bShift；除数循环的修正项曾写 `wL2base >> 13`（负数得 −1，正确是 +7）。

## 6. 剩余差异（构建级）

- `PUSH {r4-r10,lr}` vs `{r4-r9,lr}+sub sp,#4`：原库用 r9/lr/r10 存级联的 (shift, h2e) 与 bShift2 副本
  （`mov r10,r9` 是 (uint8) 转换未折叠的拷贝），重建用 r2/r3 并把转换折叠进常量。
- 级联目标块 `mov.w`（原库）vs `movs`（重建）。
- `udiv`（原库，除数 `(0x10000 << s) >> 16`）vs 重建证明 `1<<bShift2` 非零后的 `lsr`。
- 除数循环里 `1 + (y>>k) < 3` 被本机构建代数化简成直接比较；`< 3` 发 `cmp #2; bls` 而非 `cmp #3; blo`。
- 装载/存储交错位置（`vmov s6,s4 / s8,s4` 先后等）。
