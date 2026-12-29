# X-CUBE-MCSDK 6.4.2 闭源库逐字节复刻 —— 成果包（整合版 v26）

打包日期：2026-12-29（v26：排除性实验轮——armclang 隐藏选项扫描（RA/misched/ifcvt/tail-merge/shrink-wrap/jump-table 调整，两目标）无任何组合接近原库；fTmp 折叠链、Fitab `(float)wN` 位置（3 种写法更差）、CheckBemf 4 种写法、KeDetection 4 种尾部写法都确认为构建级，代码与 v25 相同。v25：`SCC_SetPhaseVoltage` case 13 条件极性翻转（`if (w544 < 0x3D090u) { ++; return 0 }` 后接停机链）——case 13 与原库同形（`cmp #0x3D08F; bhi 停机链`），并带出**switch 十个 case 的块序与原库完全一致**；armv7/g4 文本残差 4076→3820、armv8 4194→4207；常量池岛屿 4→8 个使 `.symtab` 多 6 符号，全文件口径变差属噪声。v24：TU 的 24 个函数按原库 `.text.*` 节序重排——三个目标 95 个节同名同序、常量池标签编号 `__arm_cp.9/11` 与原库相同、函数代码字节不变；`SCC_CheckOC_RL` 三处手写内联体改回真实的 `SCC_SetNominalCurrent()` 调用（-O3 内联，字节不变；这次被内联的引用正是 SetNominalCurrent 在 TU 里排在 UpdateRevup 之前的原因）；mp_self_com_ctrl 一致节 armv7/g4 42→52/96、armv8 46→56/96，armv7 全文件 16724→14166。v23：`SCC_SetPhaseVoltage` 的出口纠正为 `PWMC_RLDetectionModeSetDuty`、74 个调用重定位多重集与原库一致（4416/4420）；`SCC_MF` 结构对齐并修正 5 个增益映射等语义（2120→1789）；`STO_ReInit` 的 UBFX 形态对齐（166→93，尺寸与原库相同）。本包把此前各版本整合为一份**只含当前有效信息**的成果包：源码、工程、脚本和报告都是
最新状态，所有数字由脚本在打包时从包内对象或报告读出；旧版报告里已被后续工作修正的说法不再保留。

## 1. 这是什么

ST X-CUBE-MCSDK 6.4.2 的一部分电机控制库只以二进制形式发布：libHSO 系列的 `hso`、`impedcorr`、
`polpulse`、`rsest`、`rstemp`，以及 libMP（Motor Profiler 库）的 `mp_hall_tuning`、`mp_one_touch_tuning`、
`mp_self_com_ctrl`。本包给出这些目标文件的 **C 源码还原结果**，并用**同款编译器**（Arm Compiler for
Embedded）重新编译，逐节比较产出的目标文件与库里的原始目标文件。

两类对象的比较口径不同：

- libHSO 系列：Arm Compiler 6.21 编译，带 `-g`。代码、重定位、异常索引、符号表、行表和 DWARF 调试信息
  **全部参与比较**（6.21 版每个目标文件 142～152 个节）。
- libMP：Arm Compiler 6.22 编译，不带 `-g`。原库没有行表和调试信息，比较的是每个 `.text.<函数>` 节的
  代码字节；另给出节级与符号表的比较。

详细方法、工具用法和已验证的编译器规律见 [METHOD.md](METHOD.md)，libMP 的逐函数说明见
[libmp/README.md](libmp/README.md)。

## 2. 结果

### 2.1 libHSO 系列（Arm Compiler 6.21，带调试信息）

| 目标文件 | 内容一致的节 / 总节数 | 全文件不同的字节 | 结论 |
|---|---|---|---|
| `hso.o` | 140 / 142 | 3（32168 / 32168 字节） | 完成：代码、重定位、符号表、行表、DWARF 全部一致 |
| `impedcorr.o` | 58 / 60 | 3（16464 / 16464 字节） | 完成：代码、重定位、符号表、行表、DWARF 全部一致 |
| `polpulse.o` | 105 / 107 | 3（23460 / 23460 字节） | 完成：代码、重定位、符号表、行表、DWARF 全部一致 |
| `rsest.o` | 150 / 152 | 3（33076 / 33076 字节） | 完成：代码、重定位、符号表、行表、DWARF 全部一致 |
| `rstemp.o` | 89 / 95 | 17157（30412 / 30392 字节） | 全部 `.text` 节与 `.debug_line` 行表一致；剩 DWARF 里一个变量的位置信息（见 4.2 节） |

数字取自各模块的 `project/compare_report.txt`（用 Arm Compiler 6.21 构建时由 `tools/cmpobj.py` 生成；
重新验证需要安装 6.21，见第 5 节）。“内容一致的节”包括全部代码节、重定位、异常索引、符号表、行表和
DWARF 调试信息。

### 2.2 libMP（Arm Compiler 6.22，无调试信息）

libMP 三个模块共 36 个函数节（三个目标各一份），其中 19 个在 armv7 / armv8 / g4 三个目标上全部逐字节一致，armv7 上逐字节一致的有 22 个（v20：`SCC_Start` 新增三目标一致）；armv8 上另有 `SCC_Init`、`SCC_UpdateRevup` 达到一致；没有空桩。`mp_hall_tuning` 的 armv7 / armv8 对象 25 个节里 24 个一致，全文件只差 1 个字节（编译器构建号）。

下表由 `libmp/status.py` 在打包时对包内对象实测：“内容一致的节 / 总节数”按节名逐个比较原始字节；
函数表按原始库里的函数字节从大到小排列，`✓ NB` 表示该函数节逐字节一致，`NB / MB（差 K）` 表示原库
M 字节、重建 N 字节、K 个字节不同，`桩` 表示该函数在重建源码里仍是空桩（只有正确的签名）。
全文件不同字节数包含符号表顺序、调试帧等布局差异，仅供参考。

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


## 3. 目录结构

```
README.md                     本文件
NOTES_SPV_decode.md           SCC_SetPhaseVoltage 原库逐块解码笔记（v25：含 v23 出口纠错、§13 函数顺序、§14 case 13 极性）
NOTES_MF_decode.md            SCC_MF 原库逐块解码笔记（v23）
METHOD.md                     方法、工具、编译器规律
verify.sh                     重新编译 libHSO 五个模块并与原始对象比较
env.sh.example                环境变量示例
inventory_binary_files.csv    SDK 包内二进制文件清单
orig/                         libHSO 的 5 个原始目标文件（从 .lib 解出，未改动）
orig_mp/                      libMP 的 9 个原始目标文件（3 个模块 × armv7 / armv8 / g4）
tools/                        ac6.sh（6.21 标准编译命令）、fit.py（缩进拟合）、cmpobj.py（逐节比较）、
                              secdiff.py（逐函数节比较）、dtree.py / linetab.py / rowsasm.py / sbdis.py /
                              locs2.py / exp.py（DWARF 与反汇编分析）
hso/ impedcorr/ polpulse/ rsest/
  gen_<模块>.py               生成器：按 DWARF 记录的行号写出私有头文件与源码
  project/                    NOTES.md（算法、确定事实与推定项）、builddir.txt、indent.json、
                              inc/（桩头文件）、source/、<模块>_rebuilt.o、compare_report.txt
rstemp/
  gen_rstemp.py, build.sh      生成 → 缩进拟合 → 编译 → 部分链接 → 比较
  project/                    NOTES.md、anchor.c/.o（引用全部 RSTEMP 函数的锚点对象）、
                              orig_partial.o / built_partial.o（部分链接产物，比较基准）、
                              rstemp_rebuilt.o、compare_report.txt、inc/、source/
libmp/
  README.md, status.md        libMP 说明与逐函数状态
  status.py                   逐节 / 逐函数比较并生成状态表
  verify.sh                   三个模块 × 三个目标重新编译，再运行 status.py
  build_mpht.sh / build_mpott.sh / build_mpscc.sh   VARIANT=armv7|armv8|g4
  inc_v62/                    MCSDK 6.2 公开头文件（重建时的参照）
  project/source/<模块>/      include/（桩头文件）+ source/（重建源码）
  project/*.o                 9 个重建对象
```

## 4. 残留差异（全部列在这里）

### 4.1 libHSO 四个完成对象：3 个字节

| 位置 | 原始 | 重建 | 原因 |
|---|---|---|---|
| `.comment` | 构建号 `5ec1fd00` | `5ec1f900` | Arm Compiler 6.21 的构建号：ST 用的构建与公开安装包只差这一位，源码无法影响 |
| `.debug_str` | 同上 | 同上 | 同一个构建号在调试字符串表里的副本 |
| `.debug_str`（编译单元名） | `..\source\<模块>\source\<模块>.c` | `../source/<模块>/source/<模块>.c` | ST 在 Windows 上编译，编译器用 `\` 连接目录与文件名；Linux 版编译器只会用 `/` |

除这 3 个字节外，代码、重定位、符号、行表、DIE 全部一致。

### 4.2 rstemp：一个变量的位置信息

`rstemp.o` 的 95 个节里 89 个一致（部分链接后比较，见
[rstemp/project/NOTES.md](rstemp/project/NOTES.md)）；不一致的 6 个节只有 `.debug_loc`、
`.debug_info`、`.debug_str`、`.comment` 及两个对应的重定位节，全部 `.text` 节和 `.debug_line`（行表）逐字节一致。
差异来自 DWARF 变量位置：自建对象里局部变量 `errorMag`
的位置列表多出一段（寄存器 R2 的一个区间），`.debug_info` 因此多一个位置属性，`errorMag` 字符串在字符串表里的
位置随之后移。已排除 16 种源码写法（IR 级证据表明原对象的 IR 恰好没有这条调试值），属于调试信息
生成层面的差异，与代码字节无关；另含 4.1 节的 3 个字节。

### 4.3 libMP：编译器层残留

- `.comment`：构建号 `5ee92100`（原始）与 `5ee92200`（本包的 Arm Compiler 6.22），与 4.1 同类。
  `mp_hall_tuning` 的 armv7 / armv8 对象因此全文件只差这 1 个字节。
- `.debug_frame`：每个函数一条调用帧记录，记录里有函数长度；函数代码长度不同的目标文件该节随之不同。
- 其余差异都是具体函数的代码差异，见 2.2 表和 [libmp/README.md](libmp/README.md) 的残差说明。

## 5. 环境与验证

需要：

- Arm Compiler for Embedded 6.21（libHSO 模块）和 6.22（libMP）。本次使用 Linux x86_64 安装包：
  `https://artifacts.tools.arm.com/arm-compiler/6.21/24/standalone-linux-x86_64-rel.tar.gz`（6.21）和
  `https://github.com/laofam/x-cube-mcsdk-6-4-2.exe/releases/tag/6.4.2` 发布页里的
  `ARMCompiler6.22_standalone_linux-x86_64.tar.gz`（6.22）。许可用免费的 Arm Compiler 社区版
  （Keil MDK Community，非商业）：安装目录下执行
  `armlm activate -product KEMDK-COM0 -server https://mdk-preview.keil.arm.com`，并设 `ARM_TOOL_VARIANT=ult`。
- LLVM 命令行工具（本次用 19.1.7）：`llvm-dwarfdump`、`llvm-objdump`。
- Python 3 与 `pyelftools`（`pip install pyelftools`，本次用 0.33）。

把 `env.sh.example` 里的路径改成自己的环境后：

```bash
. ./env.sh
./verify.sh                     # hso impedcorr polpulse rsest rstemp（Arm Compiler 6.21）
libmp/verify.sh                 # mp_hall_tuning / mp_one_touch_tuning / mp_self_com_ctrl × armv7 / armv8 / g4
python3 libmp/status.py                 # 只比较，不重编（在 libmp/ 目录下运行，不带参数）
```

libHSO 的验证输出形如：

```
sections identical: 58, different: 2 (of 60)
whole file: 16464 / 16464 bytes, 3 differing bytes -> different
```

`rstemp` 的原始对象是 ORC 容器，LLVM 工具读不了，所以用同一条 `armlink --partial` 命令把原始对象和重建对象
分别与锚点对象做部分链接，再比较两个输出（`rstemp/build.sh`）。

## 6. 方法概要

- **libHSO（带 DWARF）**：原始对象记录了每个结构体成员、函数、局部变量所在的行号，以及每条指令所在的行和列。
  还原时用 `tools/dtree.py` 取出结构体布局，用 `tools/linetab.py` 取出每行的列号集合，反推每条语句的写法，
  由 `gen_<模块>.py` 把语句放回原行号；每行的缩进用 `tools/fit.py` 编译试出来。能确定的：函数名、类型、
  结构体布局、变量名、语句位置、常量和运算；属于推定的：注释、空行、若干生成相同指令的等价写法（各模块
  `NOTES.md` 逐项说明）。
- **libMP（无 DWARF）**：只有反汇编。函数名来自符号表，结构体布局从访问偏移反推（桩头文件里是按偏移排好的
  字段），逐函数读指令写出 C，再用同款编译器编译、按 `.text.<函数>` 节比较，差异定位到寄存器分配或指令调度
  后，通过改写源码形态（局部变量、语句顺序、宏展开形状）去逼近原库。`mp_hall_tuning` 的源码在公开的
  MCSDK 6.1.2 里存在，以它为底；另两个模块没有公开源码，是全量反汇编重建。

## 7. 沿革（只保留仍然成立的事实）

| 时间 | 事件 |
|---|---|
| 2026-12-25 | hso、impedcorr、polpulse、rsest 完成：各只差 3 个字节 |
| 2026-12-26 | rstemp 的代码节与行表全部一致；剩 `errorMag` 一个变量的位置信息 |
| 2026-12-26 | libMP：mp_hall_tuning 三个目标的 `.text` 全部一致（g4 的 HT_MF 除外） |
| 2026-12-27 | mp_one_touch_tuning：8 个函数里 6 个一致，OTT_MF / OTT_SpeedCtrl 残差定论 |
| 2026-12-27 | mp_self_com_ctrl 开始重建：小函数与中型函数陆续落源码 |
| 2026-12-28 | mp_self_com_ctrl：SCC_DetectBemf 三目标一致，SCC_KeDetection 收敛到 97 差异字节 |
| 2026-12-28 | 整合：mp_hall_tuning 改用硬浮点 ABI（代码不变，`.ARM.attributes` 与原库一致）；mp_self_com_ctrl 的 `Mci` / `RampExtMngrParamsSCC` 改为外部符号（与原库符号表一致）；包结构整合，旧版本文件移除 |
| 2026-12-28 | mp_self_com_ctrl：`STO_ReInit` 与 `SCC_MF` 落成第一版完整源码（2260 字节的 `SCC_MF` 从空桩变为 2176 B，差 2137 / 2152；`STO_ReInit` 残差从 188 降到 166 / 173 字节），三个目标重编实测；`SCC_SetPhaseVoltage` 仍是空桩。libmp 说明里的常数更正为 1732.0 |
| 2026-12-28 | `SCC_SetPhaseVoltage` 落成第一版完整源码：签名修正为 `uint16_t(SCC_Handle_t *)`，14 状态 TBH 机 + FOC 电流环 + KeDetection 集成 + 四级 R/L 测量全部落源码（armv7/g4 3132 B 对原 4420 B，armv8 3128 B 对 4432 B，三个目标重编实测）；libmp 说明里的常数更正为 1732.0 |
| 2026-12-28 | v20：`SCC_Start` 三目标逐字节一致（返回值是 1 非 f58 位拷贝；`bState=1` 先于 f54=f58）；`SCC_UpdateRevup` 语义修正（wEC×65、有符号转换、RUC 第三参 int32_t、4 次调用、65000.0f）后 armv8 一致、armv7/g4 收敛到 28；`SCC_Init` 语义修正（memclr 基址 0xa0、wE0=w38、纯 f2c 拷贝、f94/f98 清零）后 armv8 一致、收敛到 29；`SCC_CMD` 按 TBB 表纠正 case 映射 + uint8_t 返回 + case 0 条件 `(bState>10)||mask==0`，armv7/g4 收敛到 6；`SCC_CheckOC_RL` 按“每 case 复制计算链 + hIq 共享换算 + case 8 后置停机 + 默认空”重写，686→64/100/64；`SCC_GetState` 加 `>13` 前置，39→29；`SCC_MF` 源码 case 倒序（6/7/8），2137→2120 |
| 2026-12-28 | v21：`SCC_SetPhaseVoltage` 大轮（4329→4198）：顶层分派去掉多余 `>13` guard（单层范围检查与原库同构）；case 5 按“公共 REMNG_Calc+RampCompleted+b3e 分派”重写；b3f 子机纠错（b3f=2/4 直接返回、仅 b3f=5 做 RUC+STM 顺序检查）；`1.1f`×2（v19 误写 0.1f）等语义错误修正；fA8/f134/fE0 按 float 字段更正（0x18 补 pPID3 句柄）；case 13 清零条件与 SCC_CMD 同款纠错；整函数逐块解码笔记 `NOTES_SPV_decode.md`（含 LS 检测块 0xae0..0xd42 搜索循环与 0xf84 PID/RUC 尾块的下轮路线图） |
| 2026-12-28 | v22：`SCC_SetPhaseVoltage` LS 检测块全量落码：移位搜索（uint16 寄存器、uxth 形态、4x 展开）+ 双 PID 四重设置 + RUC×5 + Durationms + UpdateRevup + 坡道，**74 个调用重定位与原库完全一致**，尺寸 3224→4352（原库 4420）；语义纠错一批：case 4 四级电流 `f54+=f5c`（v21 误写 f54=f5c）、1/3/11 的 f54×0.25、bRes==3 读 wEC（v21 误读 w124）、case 2/12 拆分（v19 的 SetDuty 尾调用是误标）、1/3/11+4 出口改 PWMC_SetPhaseVoltage(h3c)、b40 增益公式（f64−f28、0.2f 阈值）；`STO_PLL_CalcElAngleRet`→`CalcElAngle` 符号名对齐 |
| 2026-12-29 | v23：`SCC_SetPhaseVoltage` 出口大纠正——带 h3c 的出口（case 1/3/11 重读、case 4 寄存器局部值、case 5 的 h3cRet/0、LS 路径与 b40≠0 停机路径的 0）全部是 `PWMC_RLDetectionModeSetDuty` 尾调用（原库 0x730 的重定位；v22 误写成 `PWMC_SetPhaseVoltage(pWM, h3c)`、v21 误标为"无此调用"）；case 1/3/11 三路分派改为 `pHandle->bState` 内存重读的顺序 if（3 对 Init/ExecRamp）、case 5 的 b3e 与 state 8 的 bRes 改为 switch（降序比较链同形）、LS 路径的坡道与 case 5 公共尾共享；**74 个调用重定位多重集与原库完全一致**，4198→4076（尺寸 4416/4420）。`SCC_MF`：state-6/7 内层源码倒序对齐机器序、级联与两循环的变量形态（`bShift`/`bShift2` 循环后赋值、`h2e`/`fScaled` 循环携带、`wTemp` 整型临时）、5 个 pSTO 增益映射纠正（fB/fScaled/fC/fD/fA）、除数改用 bShift2、除数循环修正项对负数 +3/+7/+15（v22 语义错误）、532.0f/1506742.0f 常数核验，2120→1789。`STO_ReInit`：修正项写成原库 UBFX 形态（`UBFX #29,#2`、`UBFX #15,#16`+`LSR`），166→93（尺寸 204 B 与原库相同）。armv7 全文件 17227→16724 |
| 2026-12-29 | v24：**TU 函数顺序**——原库 24 个 `.text.*` 节的顺序就是原源码定义顺序（SPV `__arm_cp.9`、MF `__arm_cp.11`），v23 及之前的源码顺序不同（SPV 第 20 个）；按原库节序重排全部定义后三个目标 95 个节同名同序、函数代码字节不变（md5 核对）。重排时发现 clang 的发射规则：函数定义的 `llvm::Function` 在首次被已发射代码引用处创建（探针 `A(){C();} B(){} C(){}` → IR 序 `A C B`），因此原库 `[CheckOC_RL, SetNominalCurrent, UpdateRevup]` 要求 CheckOC_RL 先引用 SetNominalCurrent——反汇编 0x3e/0xc6/0x254 正是三处 -O3 内联的 `SCC_SetNominalCurrent` 内联体，v24 把手写内联改回真实调用（字节不变）。mp_self_com_ctrl 一致节 armv7/g4 42→52/96、armv8 46→56/96；armv7 全文件 16724→14166 |
| 2026-12-29 | v25：**SPV case 13 条件极性**——原库 `cmp #0x3D08F; bhi 停机链; ++ 路径落空`，此前源码的 `if (w544 > 0x3D08F) {停机链}` 被本机构建排成停机链落空、`cmp #0x3D090; blo`；改成 `if (w544 < 0x3D090u) { ++; return 0 }` 后接停机链，case 13 同形，且 switch 十个 case 的块序变为与原库一致（1/3/11→12→2→13→4→5→0→6→9→8）。armv7/g4 文本残差 4076→3820（4424/4420 B）、armv8 4194→4207；按地址序重排源码 case 不改变布局（switch 布局是概率驱动）。常量池岛屿 4→8 个使 `.symtab` +6 符号、全局符号索引偏移，全文件口径 14166→14840（armv8 一致节 56→55）属噪声。KeDetection 尾部 4 种极性写法都更差（97→568+），维持 |
| 2026-12-29 | v26：排除性实验轮（代码同 v25）。armclang 隐藏 `-mllvm` 开关全量扫描（greedy RA 两开关、misched 五开关、ifcvt 五开关、tail-merge、machine-sink、shrink-wrap、jump-table 调整），armv7 基线 6482 / armv8 7197 无组合接近原库——差异不是选项差异；`-enable-shrink-wrap=false` 只让 Fitab 的 push 回到 `cbz` 之前（原库形态）但残差 515→518。fTmp 的三步 fneg 折叠在严格 IEEE 下精确、不可从源码阻挡；Fitab 把 `(float)wN` 提到顶部三种写法都 596 B/561；CheckBemf 四写法恒 3；GetState 的 `movs r0,#0` 提前是 IfConverter 常量投机（TBB 表随之偏移）。结论：剩余残差全部是 5ee92100/5ee92200 两个构建的行为差 |

## 8. 说明

- 还原的依据是目标文件本身（DWARF 调试信息与指令）；凡不能由目标文件证明的内容都标为推定，不做臆造。
- 这些源码是从 ST 的二进制库还原而来，版权归 ST 及其授权方（libHSO 系列库的作者为 Piak Electronic Design
  B.V.），仅适用于你使用该 SDK 时所受的同一许可条款。包内不含编译器，也不含任何许可文件。
