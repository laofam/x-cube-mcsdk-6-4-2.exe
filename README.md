# X-CUBE-MCSDK 两版本技术对比分析（6.4.2 标准版 vs 6.3.0-FUL）

> 技术视角专项分析。基于对两个安装包的完整解包与逐文件比对（约 4400 个文件/包），数据全部来自实测。本文只讨论技术内容。
> 6.3.0-FUL： https://www.st.com/content/ccc/resource/technical/software/middleware/group0/ad/c7/2e/eb/70/68/45/67/x-cube-mcsdk-6-3-0/files/x-cube-mcsdk-ful.zip/jcr:content/translations/en.x-cube-mcsdk-ful.zip

## 0. 核查对象与方法

| 项目 | 6.4.2 标准版 | 6.3.0-FUL 版 |
|---|---|---|
| 安装包文件名 | x-cube-mcsdk-6-4-2.exe | X-CUBE-MCSDK-FUL_6.3.0.exe |
| 文件大小 | 418 MB | 511 MB（+93 MB） |
| SHA-256（已独立校验，与 release 页一致） | e6049c d7…（前 32 位） | 0a709f 8d…（前 32 位） |
| 安装器格式 | Inno Setup 6（数据版本 6.3.0） | Inno Setup 6（数据版本 6.3.0） |
| 解包后总大小 | 1.17 GB | 1.34 GB |
| 固件包 MotorControl.zip 时间戳 | 2026 年 3 月 | 2024 年 5 月 |

来源：GitHub 仓库 laofam/x-cube-mcsdk-6-4-2.exe 的两个 release。标签中的版本号代表固件库大版本线；包内时间戳表明这两个 release 对应 ST 持续更新到上述日期的安装包。

**方法**：Inno Setup 6.3.0 数据格式超出 innoextract 1.9 支持范围，故从源码构建主线版 innoextract 无损解包（全程未执行安装代码）；解包后逐文件清点源码（.c/.h）与预编译库（.a/.lib）；交叉核对 Workbench 生成配置（MotorControl_Configs.xml）的库引用与包内实存文件；逐文件对齐两包目录树做容量归因。中间数据存于 report_data.json / size_delta.json / buckets.json。

## 1. 固件库技术对比

### 1.1 源码规模

固件库位于 `STMCWB/assets/MotorControlPack/MotorControl.zip` 内，两版结构相同：`MCSDK/MCLib`（FOC 主库，按芯片系列分目录）、`MCSDK/MCLibACIM`（交流感应电机库）、`libHSO`/`libMP`（预编译算法库目录）。

| 统计项 | 6.4.2 标准版 | 6.3.0-FUL 版 |
|---|---|---|
| .c 源文件数 / 总行数 | 79 个 / 57,633 行 | 85 个 / 56,757 行 |
| .h 头文件数 / 总行数 | 104 个 / 19,701 行 | 109 个 / 20,014 行 |
| FOC 主库（MCLib/Any） | 46 个 .c 全源码 | 49 个 .c 全源码 |
| 芯片适配层 | 11 个系列，全部 .c 源码 | 11 个系列，全部 .c 源码 |
| ACIM 库（MCLibACIM） | 8 个 .c 全源码 | 8 个 .c 全源码（同一批文件） |

![图1 固件源码规模](images/fig1_source_lines.png)

**图 1：两版固件库 C 源码规模对比**（行数 5.76 万 vs 5.68 万，属版本演进而非范围差异）

### 1.2 版本迭代带来的具体差异

同一文件在两版中的内容逐行相同（仅头部注释年份不同），差异来自版本演进：

- **6.4.2 新增**：U5 系列适配层、STDRIVE102P/BP 两块板的门驱动源码、HSO 场景下 hall/ipd/otf 六步组件重构、libRsTemp 电阻-温度补偿库；
- **6.3.0-FUL 保有旧版结构**：open_loop_sixstep、pwmc_sixstep 等旧版 6-step 文件与 G4 BEMF 反馈源码，这些在 6.4.2 中被重构合并。

### 1.3 预编译二进制库清点（无源码部分）

两包均存在无源码、仅 .a（GCC/IAR）与 .lib（Keil）双格式交付的预编译库：

| 算法库 | 功能 | 6.4.2 | 6.3.0-FUL |
|---|---|---|---|
| libHSO | 高灵敏度观测器（无传感器低速观测） | 有 | 有 |
| libImpedCorr | 阻抗修正（Rs/Ls 在线估计） | 有 | 有 |
| libPolPulse | 极脉冲（初始位置检测） | 有 | 有 |
| libRsEst | 定子电阻在线估计 | 有 | 有 |
| libRsTemp | 电阻-温度补偿 | 有（新增） | 无 |
| libZEST / libZeST | 零速满转矩（ZeST） | **实带 6 个文件** | **包内无任何文件** |
| libmp 系列 | 电机参数辨识（Motor Profiler） | 有（6 格式） | 有（6 格式） |

![图2 预编译库数量](images/fig2_prebuilt_libs.png)

**图 2：预编译库数量对比**（HSO 套件与 libmp 两版同在；ZeST 仅 6.4.2 实带二进制，FUL 为零）

### 1.4 关键发现：FUL 版的 ZeST 库引用落空

Workbench 的生成配置 MotorControl_Configs.xml 声明了链接库引用：6.3.0-FUL 的 XML 明确写有 6 条指向 `libHSO/libZEST.a` 与 `libHSO/libZEST.lib` 的引用（条件为勾选 ZEST 功能）。但整个安装包翻遍不存在任何 libZEST 文件——引用落空，勾选后链接必然失败。FUL 的差异仅在于 Workbench 的功能配置面更全，不在实际分发的文件。

对照 6.4.2：XML 同样引用 libZEST（含 S_LIBFW_libZest 替代路径），包内实带 `libZEST_STM32G4_468_128K_2` 与 `libZeST_STM32G4_469/479_512K` 两代命名共 6 个文件，覆盖三档 G4 芯片配置 × IAR/Keil 双格式。就 ZeST 二进制可得性而言，6.4.2 反而更全（两版 XML 中通用的 libZEST.a/.lib 占位引用在 6.4.2 同样落空，实际文件名是带芯片后缀的变体）。

## 2. PC 上位机工具链对比

四个 GUI 工具的技术栈与版本：

| 工具 | 技术栈 | 6.4.2 | 6.3.0-FUL |
|---|---|---|---|
| ST MotorPilot | C++/Qt | Qt 5.12.12，原生 QML 渲染（108.5 MiB） | Qt 5.12.12，QtWebEngine 渲染（245.0 MiB） |
| ST MC Workbench | Java + 内嵌 JRE | BellSoft JRE 11.0.24（2024-07），jxbrowser 7.37.2，React 前端 | BellSoft JRE 11.0.20.1（2023-08），jxbrowser 7.36.3，React 前端 |
| ST MC BoardDesigner | Electron | v1.2.2 | v1.0.0 |
| ST MC BoardManager | Electron | v1.3.2 | v1.2.1 |

要点：两版 MotorPilot 的 Qt 主版本相同（5.12.12），差异纯在渲染层选型；Workbench 前端两版都是 React（bundle 内 175 处特征串 vs 139 处），6.4.2 的 index bundle 3.7 MB，FUL 版拆分为多个步骤模块文件；Electron 工具各自前进了一到两个小版本。

## 3. 容量差异归因（多出的 93 MB 是什么）

安装器层面差 93 MB（511 vs 418 MB），解包后差异放大为 161 MiB（1274 vs 1114 MiB，按 2 的幂计；按十进制为 1336 vs 1168 MB，差 168 MB）。逐文件对齐归因如下：

| 组件 | FUL (MiB) | 6.4.2 (MiB) | 净差 | 主要构成 |
|---|---|---|---|---|
| MotorPilot | 245.0 | 108.5 | **+136.5** | QtWebEngine 浏览器内核 99.7；内嵌 STM32CubeProgrammer 23.9；Qt 运行库零散差 12.9 |
| Workbench (STMCWB) | 477.0 | 442.0 | **+35.0** | hwTypeImg 高清图 51.4；板卡照片 33.9；被 JRE −26.1 与板卡 JSON −23.4 部分抵消 |
| BoardDesigner (STMCBD) | 254.9 | 245.2 | +9.8 | app.asar 资源包 22.8 vs 12.7 MiB |
| BoardManager (STMCBM) | 268.8 | 269.1 | −0.4 | 基本持平 |
| Documentation | 28.3 | 48.5 | −20.2 | 6.4.2 反而更大（新增 11.8 MiB CHM + 索引） |
| 固件 MotorControl.zip | 1.6 | 1.4 | **+0.2** | 几乎相同 |
| **合计** | **1274** | **1114** | **+161** | 安装器压缩后 511 vs 418 MB（差 93 MB） |

![图3 容量归因](images/fig3_size_attribution.png)

**图 3：逐组件归因**（正=FUL 多，负=6.4.2 多；净值 +161 MiB）

### 3.1 MotorPilot +136.5 MiB：最大头是 Chromium 内核

6.3-FUL 的 MotorPilot 用 QtWebEngine（内嵌 Chromium）渲染 GUI，因此携带 `Qt5WebEngineCore.dll`（81.8 MB）、`Qt5WebEngine.dll`、`QtWebEngineProcess.exe`、`resources/`（icudtl.dat 10.2 MB、devtools 资源 8.4 MB）、`position/` 等整套浏览器运行时（合计 99.7 MiB）——6.4.2 完全没有这些文件（迁移回原生 QML）。此外 6.3-FUL 内嵌了完整版 STM32CubeProgrammer 烧录器（24.0 vs 0.1 MiB）。

### 3.2 Workbench +35.0 MiB：一半是三张高清图

- `assets/www/resources/board/hwTypeImg/` 下三张超高清硬件分类图：pack.jpg 24.0 MB、modular.jpg 23.0 MB、inverter.png 2.97 MB，加缩略图共 51.4 MiB——6.4.2 无此目录；
- 板卡照片图库 img/（110 张 37.8 MiB）——6.4.2 重组为 imgs+recoveryImg 仅 3.8 MiB（多数图改用 webp 压缩）；
- 反向项：6.4.2 的内置 JRE 多 26.1 MiB（含 classes.jsa 预缓存）、板卡 JSON/示例工程多 23.4 MiB（新增 EVLPWD-FAN-P 等板卡与 .ioc/.stwb6 示例）。

### 3.3 单一文件贡献榜（MiB）

| # | 文件（仅 FUL 有或更大） | 大小 | 说明 |
|---|---|---|---|
| 1 | STMCWB/lib/jxbrowser-win64-7.36.3.jar | 88.3 | 6.4.2 同名 93.4（v7.37.2），实际抵消 |
| 2 | STMotorPilot/Qt5WebEngineCore.dll | 81.8 | Chromium 内核，6.4.2 无此文件 |
| 3 | hwTypeImg/pack.jpg | 24.0 | 功率板分类高清图 |
| 4 | hwTypeImg/modular.jpg | 23.0 | 模块化方案分类高清图 |
| 5 | STM32CubeProgrammer/xerces-c_3_2.dll 等 | 24.0（合计） | 6.3-FUL 内嵌完整烧录器 |
| 6 | board/img/ 板卡照片（110 张） | 37.8 | 6.4.2 改 webp 后仅 3.8 MiB |
| 7 | STMCBD/resources/app.asar | 22.8 | 6.4.2 为 12.7，版本差 |
| 8 | STMotorPilot/resources/icudtl.dat | 10.2 | Chromium ICU 数据 |
| 9 | CubeProgrammer 附带 Qt5Core.dll | 6.4 | 随烧录器引入 |
| 10 | board/img/nucleo-f3*.png 等 | 3.8（3 张） | 旧版页面大图，6.4.2 已移除 |

### 3.4 小结：大 ≠ 功能多

多出的部分没有一行是电机控制算法。93 MB = MotorPilot 的 Chromium 渲染层（约 100 MiB）+ Workbench 的两张高清图与旧版板卡照片（约 85 MiB）+ BoardDesigner 资源包版本差（约 10 MiB），再减去 6.4.2 自身新增（JRE 缓存、板卡 JSON/示例、CHM 文档，合计约 50 MiB）。固件层两版几乎等大（+0.2 MiB），且 FUL 的算法库反而更少（无任何 ZeST 文件）。安装包大小反映的是 ST 前端技术栈的演进（Web 渲染 vs 原生 QML、图片压缩策略），不能作为功能丰富度的判断依据。

## 4. 技术选型建议

- **要做 FOC/六步/感应机控制开发**：两版固件源码交付范围一致（均全量 .c 源码，约 5.7 万行），建议选 6.4.2——版本更新、芯片覆盖更广（U5、STDRIVE102）、实带 ZeST 二进制、文档更全（CHM）；
- **要在 STM32G4 上跑通 ZeST**：6.4.2 是两者中唯一可直接链接的（6 个 G4 配置库文件）；FUL 6.3.0 需另行索取 libZEST，否则 XML 引用落空、链接失败；
- **需要审计 HSO/Profiler 等黑箱算法行为**：两版均只有头文件 API（hso.h 等）与 .a/.lib 二进制，无源码，只能黑盒测试或逆向分析；
- **只关心安装包大小**：选 6.4.2（418 vs 511 MB），且解包后也小 161 MiB；差异全部来自上位机工具打包方式，与固件能力无关。

## 附：复现方法

| 步骤 | 工具/命令 | 输出 |
|---|---|---|
| 下载校验 | curl 下载两个 exe；sha256sum | 与 release 页一致 |
| 解包安装器 | innoextract 主线版（源码构建，支持 Inno 6.3.0 数据） | app/ 目录 1.2–1.3 GB |
| 解包固件 | unzip STMCWB/assets/MotorControlPack/MotorControl.zip | MCSDK 源码树 + libHSO/libMP |
| 库引用核对 | 解析 MotorControl_Configs.xml 的 library 条目 × 磁盘实存 | FUL 引用 libZEST 落空；6.4.2 实带 6 个 |
| 容量归因 | 逐文件对齐两包 app/ 树按组件分桶 | 表 3、图 3（buckets.json） |
| 图表 | matplotlib（Noto Sans SC） | 图 1–3（download/images/） |
