# mp_self_com_ctrl（SCC）重建笔记与"残差根因"分析（v26）

`build_mpscc.sh` 用 AC6 6.22 编译 `project/source/mp_self_com_ctrl/source/mp_self_com_ctrl.c`，
`status.py` 出逐节状态。v20（2026-12-28 晚）：22 个函数里 **12 个三目标全字节一致**（v19 为 11，
另加 `SCC_Start`），`SCC_Init` / `SCC_UpdateRevup` 在 armv8 上也新达一致（armv8 上共 15 个一致）。其余函数的残差经本轮实验
进一步定性：**编译器内部构建差异**（不可从源码消除，与 `.comment` 的 `5ee92100` vs `5ee92200`
同源）与**真实结构差异**（本轮已消掉一批）。

## 一、编译器构建差异的形态（实验证据，v20/v23 增补；v24 另记前端发射规则）

原始对象 `.comment`：`armclang [5ee92100]`；本机：`armclang [5ee92200]`。

1. fcmp 操作数次序规范化（`SCC_CheckBemf`，3 字节）——见 v19 §1.1，不变。
2. 分支比较常数递减（`CMP #C; BCC` vs `CMP #C-1; BLS`）——v19 §1.2；本轮在 `SCC_CheckOC_RL`
   的 1..4 范围检查上再次出现（原 `subs;cmp #4;bhs`，重建 `subs;cmp #3;bhi`）。
3. 寄存器分配 / 调度（v19 §1.3）——本轮在 `SCC_Init`（f2c 装载位置 + s6 vs s4）、
   `SCC_UpdateRevup`（LDRD/字面值调度）、`SCC_CheckOC_RL`（f4c 装载 + 寄存器轮转）、
   `SCC_KeDetection`（s0↔s2）、`SCC_SetNominalCurrent`（f4c 加载位置）上各有出现。
4. **IfConverter 臂序/极性（v20 新证据）**：`SCC_CMD` case 5，原库 `itte ne`（NE 臂在前），
   本机恒 `itee eq`。4 种源码写法（if/else 两种极性、三元、bRet 变量）都不改变——IfConverter
   选臂顺序是构建级启发式。
5. **尾合并与谓词化的次序（v20 新证据，armv8）**：原库 armv8 的 `SCC_CMD` case 2/3/4 是 4 槽
   `iteee eq` 内联谓词化（return-2 在 IT 内物化），而 armv7 原库是 `cbz` 跳共享 return-2 块。
   同一份源码在两目标上给出不同形状。5ee92200 在 switch 语境里尾合并先于谓词化跑（单独函数
   探针两目标都谓词化），因此 armv8 的 213 字节无法与 armv7 的 6 字节同时兼得。
6. **展开器界值形态 + LVI 折叠（v20 新证据，`Fitab`）**：原库主循环界值是 `bic r3,r2,#3;
   rsb lr,r3,#0`（N&~3 取负），本机是 `lsrs lr,r2,#2; sub r4,r3,lr<<2`（N/4 再乘回）——
   同值异构，寄存器需求随之不同（原库 `PUSH {r4,r5,r7,lr}`，本机多占 r4 出
   `PUSH {r4-r6,lr}`）。原库第二循环前还留着死代码 `cmp r2,#0; beq 0x34`（N==0 二次
   检查——原库构建没把它折叠掉），本机被 LazyValuePropagation 折掉。二者皆构建级。
7. **谓词化接受的臂数（v20 新证据，`SCC_MF`）**：原库 `PUSH {r4-r10,lr}` 用满 r10，本机
   `PUSH {r4-r9,lr}` + `sub sp,#4`（栈槽只是对齐修正，函数内无栈访问）。v23 进一步：原库 state-7 的
   `cmp 0; it ne; popne` 只在栈帧为纯 `push`（偶数个寄存器）时出现；微测证实奇数个 push 时重建一律
   `cbnz/bne` 跳共享 pop，谓词化不发生。
8. **`switch` 的降序比较链（v23）**：本机构建对 `switch` 的少量 case 发降序比较链并让最后一个 case 内联
   （{2,1,0} → `cmp 2; beq; cmp 1; beq; cmp 0; bne 默认; [0] 内联`），与原库同形；同样的 case 序写成
   if/else-if 链则出现别的内联臂（SPV case 5 的 b3e 分派三种源码序都不对，改 `switch` 后同形）。
   小 case 集合的 if 链则是"机器序 = 源码序倒序"（v20 经验），两种形态都已在源码里按需选用。
9. **除法→移位的可证性（v23，`SCC_MF`）**：`0x0FEA5E / (uint16_t)(1 << bShift2)`，本机证明除数非零后
   发 `lsr`，原库是真正的 `udiv`（除数 `(0x10000 << s) >> 16`，范围未知）；`1 + (y>>k) < 3` 被本机
   代数化简成直接比较（原库保持 `ADD #1; ASR; CMP #3`）。`-O2/-Ofast/-ffast-math/-funroll-loops/
   -fno-strict-aliasing` 等 8 种开关都不改变这些形态。
10. **前端发射规则（v24，不是构建差异，而是可用的结构指纹）**：clang 19/20 的 `llvm::Function` 对象在
   函数定义**首次被已发射代码引用处**创建，未被提前引用的定义在自己的顶层声明处创建；`-O0/-O3`
   探针（`A(){C();} B(){} C(){}` → IR 序 `A C B`）证实。`.text.<fn>` 节序 = 这个创建顺序，所以原库的
   节序就是原源码的定义顺序（24 个函数全部据此重排），并且**同时约束引用结构**：原库
   `[CheckOC_RL, SetNominalCurrent, UpdateRevup]` 要求 CheckOC_RL 先引用 SetNominalCurrent（它是
   -O3 内联掉的调用，无重定位——反汇编 0x3e/0xc6/0x254 的内联体证实）。未定义符号的顺序则是 -O3 之后
   IR 文本顺序（≈机器块布局），不是源码序指纹。
11. **分支极性是块布局的杠杆（v25，`SCC_SetPhaseVoltage` case 13）**：对二路分支，本机构建让源码 `if` 的
   true 后继落空、跳转指令测反条件；原库 case 13 是 `cmp #0x3D08F; bhi 停机链`（++ 路径落空）。源码把
   "++ 路径"写成 true 分支（`if (w544 < 0x3D090u) { ++; return 0 }` 停机链…）后立即同形，且整个 switch 的
   case 块序与原库一致（此前 13 排在 6 之后）。**经验**：遇到原库 `cmp #C; bcc` 对我们 `cmp #C-1; bls`
   且落空块不同时，先翻转源码极性再下结论；若两边落空块相同而常数仍差 1（`CheckOC_RL`/`STO_ReInit`），
   才是构建级。
12. **隐藏选项扫描（v26，排除性）**：用 armclang 的 `-mllvm` 隐藏开关重编整个 TU 并统计文本残差
   （armv7 基线 6482 = SPV 3820 + MF 1789 + Fitab 515 + …；armv8 基线 7197）。`-greedy-reverse-local-assignment`
   （SPV −5、MF −2，但 KeDetection 97→337）、`-greedy-regclass-priority-trumps-globalness`、`-enable-post-misched`、
   `-misched-regpressure`、`-misched-bottomup`、`-old-thumb2-ifcvt`、`-disable-ifcvt-*`、`-enable-tail-merge=false`
   （9031）、`-disable-machine-sink`（8098）、`-disable-postra-machine-sink`、`-arm-adjust-jump-tables=false`
   （armv8 SPV 4207→4092，但该选项默认开启，原库没有用它）都没有任何组合接近原库——原库差异不是选项差异。
   `-enable-shrink-wrap=false` 只影响 Fitab（push 移到 `cbz r2` 之前，原库形态，但残差 515→518，N==0 块仍排在末尾）。
13. **折叠链的精确性（v26，SPV case 1/3/11 的 fTmp）**：原库保留 `fneg(fmul hIb,fInv)`（`vnmul`）→ `fsub` → `×0.5`；
   本机把 `fmul(fneg x),y→fneg(fmul)`、`fsub(fneg p),q→fneg(fadd)`、`fmul(fneg x),C→fmul x,−C` 三步都做了
   （每步在严格 IEEE 下都精确，包括 ±0），得到 `(p+q)·(−0.5)`。源码任何写法都会经过同一组折叠，`0.0f−p`
   形态虽能挡住 fneg 但原库的 `vnmul` 证明原源码用的是一元负号——构建级。
14. **Fitab 的 `(float)wN` 位置（v26）**：原库在入口块就 `vcvt.f32.u32`（N==0 路径与主路径共用），我们在各分支各算
   一次。把 `float fN = (float)wN;` 提到函数顶部（3 种写法）都变成 596 B、残差 561（比 515 差）——原库的入口块
   vcvt 是 LICM/GVN 的结果而非源码形态。常量池内容一致（0.0 与 NaN：N==0 路径是 `(0.0 − 0.0·NaN)/fN`）。
   `SCC_CheckBemf` 的 4 种比较写法（含 `fLim < fB`、`!(fB <= fLim)`、bool 变量）恒 3 字节（`itt gt` vs `itt lt`）。

**外层 if/case 链的机器序 = 源码序的倒序（v20 重要经验）**：本机构建（5ee92200）把外层
case 链倒序摆放。`SCC_CheckOC_RL` 源码 [8][5] 出机器码 [5][8]；`SCC_MF` 源码 [6][7][8] 出
机器码 [8][7][6]。要对齐原库的机器序，源码要反着写（`SCC_MF` 原库机器序 [8][7][6] ⇒ 源码
[6][7][8]）。内层小链不受此影响（`SCC_MF` state-6 内层 STM 检查：源码 [11][4][0] 出机器码
[0][4][11]，与原库 [11][4][0] 相反——内层的摆放另有启发式，else-if 重写亦不变，记录为残留）。

## 二、本轮消除的"真实结构差异"（v19 → v20 修正清单）

| 函数 | v19 | v20 | 消掉的结构差异 |
|---|---|---|---|
| `SCC_Start` | 102 | **0** | 返回值是 1 不是 `(uint8_t)wRet`（f58 位拷贝只进 f54）；`bState=1` 在源码里先于 f54=f58 位拷贝（v19 顺序反了）；w3c=1 后 `return 1` |
| `SCC_UpdateRevup` | 166/161/166 | 28/**0**/28 | 限幅分支乘 65 的是 `wEC`；两处 `(float)(int32_t)` 有符号转换；RUC 第三参 int32_t（原型改，无 SXTH）；4 次调用（相 1..4）；限幅 `fSpeed=65000.0f`（尾调用 vcvt.s32 消费） |
| `SCC_Init` | 141/180/141 | 29/**0**/29 | `memclr` 基址 0xa0（wA0）不是 0xb8；`wE0=pParams->w38`（与 wE4=w44 配 strd）；f54/f58 是 f2c 纯 float 拷贝（无 uint32 往返）；f94/f98 显式清零（strd）；pParams 声明块放在 REMNG_Init / SPD 调用之后（消掉跨调用存活→shrink-wrap 问题）；w3c 用 `(char*)` pun 挡 ldrd 合并提升 |
| `SCC_CMD` | 235/262/235 | 6/213/6 | TBB 表逐字节解码的 case 映射（1=SCC 全局状态检查、2/3/4=pOTT.b11/b13/b14=1、5=pOTT.b11=0、6=b3f/b541）；返回 uint8_t（`*pOutRef` 恒 0，2 是返回值）；case 0 条件 `(bState>10)\|\|(mask==0)`（>10 也清 bState）；case 2/3/4 用 `break` 跳共享 ret2（出 `cbz`）；case 5 是 rejoin 菱形；case 1/6 共享 `b3f==4\|\|bState==10` 的第二比较块 |
| `SCC_CheckOC_RL` | 686 | 64/100/64 | 三个 case 的计算链各自复制（不共享）；PID/STC 换算共享一次 `vcvt`（hIq 局部变量）；case 8 的 state=6/SwitchOffPWM/MCI_FaultProcessing 排在测量+RUC×5+bF0 之后；默认 case 什么都不做（v19 把默认也接到"按相电流估算"，错）；case 1..4 的 PWMC==0 才走相电流路径，case 5/8 的 PWMC==0 直接返回；源码 case 序 [1..4][8][5] |
| `SCC_GetState` | 39 | 29 | `if (bState > 13) return 0;` 前置（出 `it hi; pophi` + 11/12 共享裸 pop） |
| `SCC_MF` | 2137/2152/2137 | 2120/2124/2120 | 源码外层 case 序改 [6][7][8]（机器码出 [8][7][6]） |

## 二之二、v23 消除的"真实结构差异"（v22 → v23）

| 函数 | v22 | v23 | 消掉的结构/语义差异 |
|---|---|---|---|
| `SCC_SetPhaseVoltage` | 4198/4231/4198 | 4076/4194/4076 | **出口被调函数**：带 h3c 的出口全部是 `PWMC_RLDetectionModeSetDuty` 尾调用（原库 0x730 的重定位；v22 误写成 `PWMC_SetPhaseVoltage(pWM, h3c)`、v21 误标"无此调用"）；case 1/3/11 分派改为 `pHandle->bState` 内存重读的三条顺序 if（3 对 Init/ExecRamp 不被尾合并）；case 5 的 b3e 与 state 8 的 bRes 分派改为 `switch`（降序比较链同形）；LS 路径的 Init/ExecRamp 与 case 5 公共尾共享（`hDuration`、`h3cRet=0`）；**74 个调用重定位多重集与原库完全一致**，尺寸 4416/4420 |
| `SCC_MF` | 2120/2124/2120 | 1789/1845/1789 | state-6 内层源码 [0][4][11]、state-7 内层 [0][11]（机器序同原库）；两循环的变量形态：`wTemp = 1 << wShift` 整型临时（`vcvt.f32.s32`，`strh r0,[0x2c]`）、`bShift`/`bShift2` 循环后赋值、`h2e`/`fScaled` 循环携带且测试前赋值；pSTO 5 个增益存储映射纠正为 `fB/fScaled/fC/fD/fA`；除数与 h2a 用 bShift2；除数循环修正项对负数应为 +3/+7/+15（v22 写的 `wL2base >> 13/12` 得 −1，语义错误）；state-0 主体、state-8 搜索/级联、级联目标块、PID 尾块与原库逐条一致 |
| `STO_ReInit` | 166/173/166 | 93/158/93 | 修正项写成原库形态：`(hBase >> 29) & 3` → `UBFX #29,#2`，`hSign = (uint16_t)((uint32_t)hBase >> 15)` → `UBFX #15,#16` + `LSR #13/#12`；`PUSH {r4,r5,r7,lr}` 一致；尺寸 204 B 与原库相同 |

## 二之三、v24 消除的结构差异（v23 → v24）

| 项 | v23 | v24 | 说明 |
|---|---|---|---|
| TU 函数顺序 | 24 个函数顺序与原库不同（SPV `__arm_cp.20`，MF `__arm_cp.22`） | **节序与原库完全一致**（`__arm_cp.9` / `__arm_cp.11`） | 按原库 `.text.*` 节序重排全部定义；三个目标 95 个节同名同序；每个函数代码字节不变（md5 核对） |
| `SCC_CheckOC_RL` 内联体 | 手写 3 份 SetNominalCurrent 的内联代码 | 真实调用 `SCC_SetNominalCurrent(pHandle, f12c*0.9f)` | -O3 内联后字节与手写版相同（64/100/64）；但引用顺序决定了 SetNominalCurrent 在 TU 里排在 UpdateRevup 之前 |
| 一致节 / 全文件 | 42/96 · 16724（armv7） | **52/96 · 14166**（armv8 56/96 · 16607，g4 52/96 · 14166） | 重排带来的 `.symtab`/`.strtab`/节头表对齐；剩余 symtab 差异只是常量池岛屿位置 |

## 二之四、v25 消除的结构差异（v24 → v25）

| 项 | v24 | v25 | 说明 |
|---|---|---|---|
| `SCC_SetPhaseVoltage` case 13 | `cmp #0x3D090; blo ++路径`、停机链落空 | `cmp #0x3D08F; bhi 停机链`、++ 路径落空（与原库同形） | 源码极性翻转：`if (w544 < 0x3D090u) { ++; return 0 }` 后接停机链；++ 路径的 `return 0` 写成 break/return 都一样（编译器已做同样合并） |
| switch 块序 | 1/3/11 → 12 → 2 → 5 → 4 → 0 → 6 → 13 → 9 → 8 | **1/3/11 → 12 → 2 → 13 → 4 → 5 → 0 → 6 → 9 → 8（= 原库）** | 由 case 13 极性带出；按地址序重排源码 case 不改变布局（o1 实验 TBH 表不变） |
| 文本残差 | 4076 / 4194 / 4076 | 3820 / 4207 / 3820 | armv7/g4 改善 256，armv8 退 13；尺寸 4424 / 4416 B |
| 全文件口径 | 14166 / 16607 / 14166 | 14840 / 17338 / 14840（armv8 55/96） | 常量池岛屿 4→8 个（原库 7 个），`.symtab` +6 符号，全局符号索引整体偏移——口径噪声，不代表代码更远 |

## 三、仍属"真实结构差异"、值得继续解码的函数（v25 状态）

| 函数 | 残差 | 判断 |
|---|---|---|
| `SCC_SetPhaseVoltage` | 3820/4207/3820 | v25：case 级块序与原库一致；74 个调用重定位多重集一致；出口、分派、共享尾全部按原库结构落码。残差 = 整函数范围的寄存器分配（入口 `mov r4,r0` 与 `ldrb r0` 先后决定 bState 在 r0 还是 r1，之后全函数寄存器编号错位）、装载/存储调度位置、子块级布局（v25 已修正 case 13 极性）、state 8 的 bRes 3/4 块布局——均为 5ee92200 后端选择 |
| `SCC_MF` | 1789/1845/1789 | 指令序列同形；残差 = `PUSH {r4-r10,lr}` vs `{r4-r9,lr}+sub sp`、级联目标块 `mov.w` vs `movs`、`it ne; popne` vs `bne.w`（偶数 push 条件）、`udiv` vs `lsr`、除数循环的 `1+(y>>k)<3` 化简、`cmp #3;blo` vs `cmp #2;bls`。逐块解码见 `NOTES_MF_decode.md` |
| `Fitab` | 515/519 | 见 §1.6（判读为构建级：界值形态 + LVI 折叠；展开形态已同构） |
| `STO_ReInit` | 93/158/93 | 尺寸与原库相同；残差 = 入口"装载即存储"交错（本机流水装载）、`cmp #3;blo` vs `cmp #2;bls` ×4、`1+(y>>k)<3` 化简、`sxtah`/`uxth` 合并形态 |
| `SCC_KeDetection` | 97/123 | RA + 尾块翻转（v19 §3 保留） |
| `SCC_GetState` | 29 | IfConverter 常量投机提升 + 尾合并选择（§1.4/§1.5 类） |
| `SCC_Init` | 29 | f2c 装载调度位置（§1.3 类） |
| `SCC_CMD` | 6/213/6 | §1.4（armv7/g4 的 IT 极性）与 §1.5（armv8 的谓词化次序） |
| `SCC_UpdateRevup` | 28 | LDRD/字面值调度位置（§1.3 类） |
| `SCC_SetNominalCurrent` | 9 | 纯 RA（f4c 加载位置） |
| `SCC_CheckBemf` | 3 | 纯 fcmp 操作数次序（§1.1） |

经验法则：改动前先用 `tools/sbdis.py orig.o rebuilt.o .text.<函数>` 看指令级差异；
若差异仅限 §1 各形态且方向与本文一致，标为构建残差，把精力投给 §3 的结构差。
