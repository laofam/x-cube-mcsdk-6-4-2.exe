# X-CUBE-MCSDK 6.4.2 闭源库：逐字节复刻方法

目标：用**同款编译器**重新编译还原出的 C 源码，使产生的 ELF 目标文件与库里的原始目标文件**逐字节一致**。
当前结果见 [README.md](README.md) 第 2 节。这里分两条路线：libHSO 系列（带 DWARF，Arm Compiler 6.21）和
libMP（无 DWARF，Arm Compiler 6.22）。

## 1. 编译器与命令行

| 库 | 编译器 | 选项 | 入口脚本 |
|---|---|---|---|
| hso / impedcorr / polpulse / rsest / rstemp | Arm Compiler 6.21（clang 18.1.0，`__ARMCOMPILER_VERSION 6210000`） | `-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -std=c99 -O3 -fomit-frame-pointer -fshort-enums -fshort-wchar -ffunction-sections -g` | `tools/ac6.sh` |
| mp_hall_tuning | Arm Compiler 6.22 | 同上但**无 `-g`**；armv7/g4 `-mcpu=cortex-m4 -mfpu=fpv4-sp-d16`，armv8 `-mcpu=cortex-m33+nodsp -mfpu=fpv5-sp-d16`，`-mfloat-abi=hard` | `libmp/build_mpht.sh` |
| mp_one_touch_tuning / mp_self_com_ctrl | Arm Compiler 6.22 | 无 `-g`，`-mfloat-abi=hard`，其余同上 | `libmp/build_mpott.sh`、`libmp/build_mpscc.sh` |

两个版本都用社区版许可（`ARM_TOOL_VARIANT=ult`）。选项来自原始对象的 `.ARM.attributes` 逐 tag 对比和
反汇编验证（例如 armv8 对象没有 DSP 扩展 tag，所以要用 `cortex-m33+nodsp`，否则 `SXTH+ADDS` 与 `SXTAH`
差 13 个字节）。

libHSO 的实际命令（在 `<工程根>/<builddir.txt 里的目录>` 下执行，见 `tools/ac6.sh`）：

```
armclang --target=arm-arm-none-eabi -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard \
  -std=c99 -O3 -fomit-frame-pointer -fshort-enums -fshort-wchar -ffunction-sections -g \
  -nostdinc -isystem <工程根>/inc -isystem <编译器资源目录>/include \
  -I../source/<模块>/include -I../source/fixpmath \
  -fdebug-compilation-dir='C:\Motor_Control\Dev\Release_5.0\PRCR\ZEST\zestbuild\project_KEIL_STM_<Mod>_Lib' \
  -fdebug-prefix-map='<工程根>/inc=C:\Keil_v5\ARM\ARMCLANG\Bin\..\include' \
  -c ../source/<模块>/source/<模块>.c
```

要点：
- **不要加 `-ffreestanding`**：加了之后 `memset` 不再按内建函数处理，生成 `bl memset` 而不是原版的 `bl __aeabi_memclr`。
- 桩头文件里 `int32_t` 在第 58 行、`int64_t` 第 59 行、`size_t` 第 53 行等，必须与 Keil 自带头文件行号一致，否则 DWARF 的 typedef 行号不同。
- 源文件必须以相对路径 `../source/<模块>/source/<模块>.c` 编译（行表文件表里记录的就是它）。

## 2. 目录约定

```
tools/ac6.sh        编译脚本：ac6.sh <工程根> <模块名> <输出.o> [附加选项]
tools/fit.py        自动拟合每行缩进：fit.py <工程根> <模块名> <原始.o> <生成器.py>
tools/cmpobj.py     逐节比较：cmpobj.py <原始.o> <重建.o> [-v]
tools/secdiff.py    逐函数节比较：secdiff.py <原始.o> <重建.o> .text.<函数>...
tools/dtree.py      DWARF 结构/函数/变量树：dtree.py <.o> <llvm-dwarfdump>
tools/linetab.py    每行列号集合：linetab.py <.o> <llvm-dwarfdump> [--rows first last]
tools/rowsasm.py    反汇编 + 行表标注：rowsasm.py <.o> <节名>
tools/sbdis.py      两目标文件并排反汇编：sbdis.py <原始.o> <重建.o> <节名>
tools/locs2.py      某函数各变量的 DWARF 位置：locs2.py <.o> <函数名>
tools/exp.py        列号实验：exp.py <工程根> <模块名> <候选.txt>
<模块>/gen_<模块>.py       生成器：私有的头 + 源码，每条语句放在 DWARF 记录的行号上（范例：gen_impedcorr.py）
<模块>/project/            工程根：builddir.txt（Keil 工程目录名，决定 DWARF 里的 comp_dir）、
                           inc/（stdint.h / stddef.h / math.h / string.h 桩头文件，行号与 Keil 自带头一致）、
                           source/fixpmath/、source/<模块>/include/、source/<模块>/source/、indent.json、
                           <模块>_rebuilt.o、compare_report.txt
```

## 3. 还原步骤（libHSO，带 DWARF）

1. `dtree.py` 取出：结构体成员（偏移、声明行号）、函数（返回类型、参数、声明行号）、局部变量（类型、声明行号）、内联函数（call_line/call_column）。
2. `linetab.py` 取出每一行出现的**列号集合及出现次数**；`rowsasm.py` 看每条指令属于哪一行哪一列，据此反推语句。
3. 写生成器 `gen_<模块>.py`：用 `put(表, 行号, 文本)` 把每条语句放到原行号上；先写简单的 getter/setter，再逐个攻克复杂函数。
4. `rm indent.json; python3 fit.py ...` 自动试出每行缩进（列号只取决于列的相对位置，缩进无法从目标文件恢复，能复现列号即可）。
5. `cmpobj.py` 比较；代码不一致时用 `sbdis.py` 逐条对照，直到只剩第 6 节的 3 个字节。

`rstemp.o` 是 ORC 容器（魔数 `f7 4f 52 43`），LLVM 工具无法读取：用 `armlink --partial` 把它和一个引用了全部
RSTEMP 函数的锚点对象（`rstemp/project/anchor.o`）做部分链接得到普通 ELF，作为比较基准（`rstemp/build.sh`）。

## 4. 还原步骤（libMP，无 DWARF）

原始对象只有 `.text.<函数>` 节、重定位和符号表，没有行表和调试信息。

1. `llvm-objdump -d` 取反汇编，`llvm-nm` / `llvm-readelf -s` 取符号表（导出函数名、未定义的外部符号、
   `.L_MergedGlobals` 里的全局变量）。
2. 结构体布局从访问偏移反推：把字段按偏移写进桩头文件（`libmp/project/source/<模块>/include/*_stubs.h`），
   结构体总大小与成员顺序用 armclang 探针编译核对。外部句柄（如 `Mci`、`RampExtMngrParamsSCC`）在原库里是
   未定义符号，源码里必须写成 `extern`，否则符号表多出定义。
3. 逐函数读指令写出 C，用同款编译器编译，`tools/secdiff.py` 按 `.text.<函数>` 节比较；差异用两份反汇编
   按地址段并排对照，定位到寄存器分配或指令调度后，改写源码形态（局部变量、语句顺序、宏展开形状、
   `volatile`、`__builtin_assume` 屏障）去逼近原库。
4. `libmp/status.py` 一次输出三个模块 × 三个目标的逐函数状态（节的原始字节比较）。

## 5. 已用编译器验证的规律

**列号（libHSO）**
- 赋值/复合赋值 → 赋值运算符所在列；成员读取 → 最内层成员名的列；二元运算符 → 运算符列；`return X;` → `return` 的列；调用 → 被调函数名列。
- 宏调用内部（实参、嵌套宏）全部记为**最外层宏名**的列。
- 行表里 “line 0” 的行表示沿用上一行的行号；相邻且位置相同的指令合并成一行记录（所以“次数”会受调度影响）。
- `if (...) {` 与下一行单独的 `{` 产生的行表相同；`}` 放哪里要看行表。

**函数结尾（ret）的位置（clang 18）**
- 函数体最后一条语句是 `return`，且函数**只有一个** return → ret 记在该 `return` 所在行/列。
- 否则（多个 return，或函数末尾没有 return）→ ret 记在函数结尾 `}` 所在行、第 1 列。
- 尾部提前返回（卫语句）会被收缩包装成 `it le; bxle lr`，并与函数收尾共用同一位置。
- 当 return 块**恰好只有一个使用者**（函数中唯一一条显式 `return;`）时，clang 删掉那条 br，把 `ret` 直接放进
  return 语句所在的块，并把 `ret` 的调试位置设成 return 语句的位置（`CodeGenFunction::EmitReturnBlock`）。

**优化器会改写的写法（必须按原样，否则指令调度/寄存器分配不同）**
- `x / 2`（有符号）会生成舍入修正，原库用的是 `>> 1`；注意优先级要加括号。
- `a - b - c` 与 `a - (b + c)` 等价；`(int64_t)(x << 2)` 与 `(int64_t)x << 2` 生成的代码不同。
- 结构体局部变量是否被后续语句使用，会改变寄存器分配和调度（例如 `pHandle->Emf_lp = EmfTemp_lp;`）。
- 赋值语句相对函数调用的先后，会改变 `.debug_loc` 中变量的位置区间。
- SimplifyCFG 的 `HoistThenElseCodeToIf` 会把两个分支的首条相同指令提升到 if 之前；分支尾合并
  （`BranchFolding::mergeCommonTails`）会给合并尾里每条指令一个合并后的调试位置。
- `A || B`：A 的比较和分支标在 `||` 列，B 的比较标在条件起始列；`if` 的分支取条件起点列，`while` 取
  `while` 关键字列，`switch` 的全部分支取 `switch` 关键字列。
- 空体的 `if` 被第一个 SimplifyCFG 折叠后，它留下的加载能活到 EarlyCSE，成为后面相同加载的位置来源。

**代码生成（libMP，clang 16）**
- `static`/全局变量默认隐藏可见性；全局变量由 GlobalMerge 合并进 `.bss..L_MergedGlobals`（原库的三个
  事件计数器 2+2+2 = 6 字节）。
- 三个相邻的同值 `uint16_t` 零存储会被合并成更宽的存储；要复现原库的 3×STRH 需要变量是 `volatile`。
- `SimplifyCFG` 的 store 投机：自增 store 与饱和 store 同指针、同类型且分支块只有这一条指令时被合成
  select-store；`__builtin_assume` 屏障可以阻断（`OTT_RECONSTRUCT_BARRIER`）。
- `-O3` 默认把 256 元素循环部分展开（SCC_DetectBemf 的滚动外层 + 字面内层形态）；`-fno-unroll-loops` 反而不对。
- 常量：`65536.0f`（0x47800000）是 U16→S16 定标常数；`-mfloat-abi=hard` 使对象带 `Tag_ABI_VFP_args`。

## 6. 无法消除的 3 个字节（libHSO）

| 位置 | 原始 | 重建 | 原因 |
|---|---|---|---|
| `.comment` 偏移 0x40 | `[5ec1fd00]` | `[5ec1f900]` | 编译器构建号（公开的 6.21 安装包与 ST 使用的构建不同） |
| `.debug_str` 偏移 0x3f | 同上 | 同上 | 同上 |
| `.debug_str`（CU 名） | `../source/<模块>/source\<模块>.c` | `.../source/<模块>.c` | Windows 版编译器用反斜杠连接目录与文件名；Linux 版无法复现（`-fdebug-prefix-map` 能改 CU 名，但会同时破坏行表文件表） |

libMP 对象只带 `.comment` 里的构建号差异（`5ee92100` 与 `5ee92200`）。

## 7. 经验

- 先让“每行列号集合”全部吻合，再比对代码；列号全对而代码不同，说明表达式写法/操作数类型/语句顺序不同。
- IAR 构建的 `.a`（`lib*_a`）没有行表，只有命令行记录，无法用此法逐字节复刻。
- libMP 没有 DWARF 可依赖时，先用 `.text` 的尺寸和外部符号表判断结构是否同构，再逐指令对照；差异只在
  寄存器编号时，先试源码形态（局部变量、语句顺序、声明顺序），多次试验都不改变就记录为编译器伪影。
