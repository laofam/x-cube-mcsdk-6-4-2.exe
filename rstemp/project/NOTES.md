# rstemp.o 复刻说明（当前状态）

生成器 `rstemp/gen_rstemp.py`（写出 `source/rstemp/include/rstemp.h` 与 `source/rstemp/source/rstemp.c`）。
构建与比较 `rstemp/build.sh`：生成 → `fit.py` 缩进拟合 → `ac6.sh` 编译（Arm Compiler 6.21）→ `armlink --partial`
部分链接 → `cmpobj.py` 比较，结果写入 `project/compare_report.txt`。

原始 `rstemp.o` 是 ORC 容器，LLVM 工具读不了；比较基准是它与锚点对象 `anchor.o`（引用全部 RSTEMP 函数）
做部分链接得到的普通 ELF `orig_partial.o`，重建侧对应 `built_partial.o`。

## 比较结果（部分链接产物的比较报告）

- 节一致 89 个，不同 6 个（共 95 个）。
- **全部 `.text` 节逐字节一致**，`.debug_line` 行表逐字节一致（206 个文件/行条目的列号全部相同）。
- 不同的 6 个节：`.debug_loc`、`.debug_info`、`.debug_str`、`.comment`、`.rel.debug_loc`、
  `.rel.debug_info`。全文件 30412 / 30392 字节，17157 个字节不同（含布局位移，仅作参考）。

## 剩余差异与原因

1. **`errorMag` 的变量位置**（唯一的 DWARF 残留）：`RSTEMP_runBackground` 里局部变量 `errorMag` 在原始对象中
   没有 DW_AT_location；自建对象里多一条位置列表项 `[0x1e8, 0x20c): DW_OP_reg2 R2`（寄存器 R2 的一段区间）。
   来源是 247 行 `FIXP_sat` 结果的那条调试值经 LiveDebugValues 传播出来的范围；原对象的 IR 恰好没有这条
   调试值（IR 级验证：删掉它之后 `.debug_loc` 逐字节一致）。连带后果：`.debug_info` 多一个位置属性（4 字节），
   `errorMag` 字符串在字符串表里的插入位置不同，使后面的字符串偏移整体移动（`.debug_str` 的 66 字节差异）。
   已试 16 种源码写法（声明与赋值拆行、反向嵌套、if/else 双臂赋值、逗号表达式、volatile 等）都不改变这一行为，
   结论：属于调试值追踪层面的差异，在 C 源码层面无法消除，不影响任何代码字节。
2. **3 个已知字节**（与其他 libHSO 模块相同）：`.comment` 与 `.debug_str` 里的编译器构建号
   （原始 `5ec1fd00`，公开安装包 `5ec1f900`）、编译单元名里的反斜杠（ST 在 Windows 上编译）。

## 已经解决的行表难点（供理解源码里的不寻常写法）

- 582 行写作 `   return; }`：给 Starting case 出口的 `pop {r7,pc}` 一个 `582:4 is_stmt epilogue_begin` 行表行。
  机制是 clang 在 return 块只有一个使用者时把 `ret` 直接放进 return 语句所在块，并取 return 语句的调试位置。
- 570 行是两个 `if`：`if (obj->iLFmag_pu > FIXP30(0.0005f));`（空体，源码里保留的“空语句”警告就是它）
  后接第二个 `if (... & ...)`。空体 if 留下的加载活到 EarlyCSE，成为真条件里相同加载的位置来源（第 15 列），
  四条比较指令取第二个 if 的条件起点（第 68 列）。
- 三个 case 的 flag 检查是取反形式 `if (!flag_enable) { state = Idle; } else { 主体 }`：正序写法会触发
  BranchFolding 的尾部合并级联，把 Active 分支谓词化，代码字节随之改变；Idle case 必须保持正序。
- 209 行 `} else Rs_ohm = active_Rs_ohm;` 必须在同一行：空的 else 块被 SimplifyCFG 连同它的调试值一起折叠，
  Rs_ohm 的位置列表才能与原始一致。
- 107/109/110 行按 `(cosLF*A - X) + B*sin` 形状写：宏实参里的列号记在最外层宏名上，首个乘法把 cosLF 放在
  前面会触发 SimplifyCFG 的首指令提升，`umull/mla` 计数才与原始一致。

## 推定项（目标文件无法证明）

- `#define FIXP_PRECISION_FLOAT` 放在 rstemp.c 第 1 行（原始用的是 float 而不是 long double 常量；原工程里
  这个定义写在哪里不可知）。
- 桩头文件的行号：`stdint.h`（`uint32_t` 在 64 行）、`math.h`（`fabsf` 原型）、`fixpmath.h` / `fixpmath_types.h`
  的行号用于复现 DWARF 的文件/行号。
- 每行缩进由 `fit.py` 拟合（`indent.json`）；原始缩进不规则（例如 rstemp.c 的 119/120 与 127/128 行）。
- 在代码等价的写法中选定了以下形式：抖动翻转写成 `(x + 1) & 1`；`FIXP30_mpy (` 的括号前空格与
  `pIab->A,-sinLF` 这类逗号后不加空格的写法（为了复现运算符列）；`setParams` 里折叠常量
  `(2.0f * 3.1415927f * 5.0f)`（= 31.4159279f）；`obj->Kp_mag` / `obj->Kp_duty` 分行（63/64 行）、两个 flag
  同一行（74 行）；123/124 行 `cosD = FIXP30_mpy (cosLF, cosP) - FIXP30_mpy (sinLF, -sinP)`、
  `sinD = FIXP30_mpy (cosLF,-sinP) + FIXP30_mpy (sinLF, cosP)`。
- `RSTEMP_setRsOhm`、`RSTEMP_setRsToRated`、`RSTEMP_setTempRfactor`、`RSTEMP_setFilterStart` 不在目标文件里
  （是未定义符号）。

## 重建

```bash
. ./env.sh                    # AC6_HOME 指向 Arm Compiler 6.21
cd rstemp && bash build.sh     # 或在包根目录：./verify.sh rstemp
```
