# 二维桁架结构受力分析软件（TAS）

> **Truss Analysis System**
> 工程软件工程与质量课程设计项目仓库
> 当前状态：**成员1（主界面 / 工程管理 / FastCAE 集成）、成员2（工程模型管理）、成员4（节点荷载与支座约束）、成员6（结果展示与数据管理）已完成并合入；成员7输入校验、错误与日志基础库已完成并独立测试**。材料/截面与 OpenRadioss 求解页面待成员3、成员5接入，成员7页面/求解联调与正式质量活动待推进。

![TAS 主界面](Documents/Images/TAS_MainWindow.png)

## 项目目标

基于国产开源 CAE 集成平台 **FastCAE**，开发面向二维线弹性桁架结构的分析与质量保障软件，完成最小闭环：

`模型导入/建立 → 材料与截面参数 → 节点荷载与支座约束 → 输入校验 → 求解器调用 → 结果解析 → 结果显示/导出`

课程要求：至少 5 项核心功能、至少 2 次正式技术评审、不少于 15 个测试用例、理论算例验证、组间交叉测试、缺陷清单与回归、V1.0/V2.0 两个版本及完整交付材料。

## 已确认信息

- 团队人数：**7 人**（名单与最终分工已收集）；
- 求解器：**OpenRadioss**（starter/engine 独立可执行程序；本工作区已验证支持 `/TRUSS` + `/PROP/TYPE2`）；
- 开发语言：**C++**；
- 开发环境：FastCAE 源码（`E:\FastCAE`）+ Qt 5.14.2 MSVC2017 64-bit + VS2022 + CMake；
- 当前 FastCAE/AppRadioss 前端没有 Truss 属性类、`/PROP/TYPE2` 适配器或 `/TRUSS` 读写适配器，因此 TAS 需要自行实现 Truss 前后处理或进行二次开发扩展。

## 已完成模块与交付内容

| 模块 | 负责人 | 状态 | 说明 |
|---|---|---|---|
| 数据结构、工程管理、主界面、FastCAE 集成 | 成员1 | 已完成初版 | `.tasproj` 工程读写、主界面、概览页、模块注册接口、FastCAE `FITKApplication` 接入 |
| 结果展示与数据管理 | 成员6 | 已完成并合入 | `SourceCode/Result`（TASResult 库）：结果统计/校验、变形图、位移与轴力表、CSV/`.tasres` 导入导出 |
| 模型管理 | 成员2 | 已完成并通过 PR #3 合入 | `SourceCode/Model`（TASModel 库）：CSV/Gmsh 几何导入、节点/杆件编号二维显示、信息表与画布联动、几何增删改和拓扑诊断 |
| 材料与截面 | 成员3 | 待接入 | 当前为占位页面 |
| 节点荷载/支座约束 | 成员4 | 已完成并合入 | `SourceCode/Load`（TASLoad 库）：多工况荷载、Fx/Fy 与极坐标输入、支座约束、刚体约束检查；`TASProject` 数据格式升级到 v2 并兼容 v1 |
| OpenRadioss 求解适配 | 成员5 | 待接入 | 当前为占位页面；需完成静态算例与结果格式联调 |
| 输入校验、错误日志与质量基础 | 成员7 | 基础库已完成，页面/求解联接待推进 | `SourceCode/Quality`（TASQuality）：结构化输入校验、连通分量刚度矩阵秩检查、统一错误转换、JSON Lines 日志与求解运行摘要；另有 T01～T24 测试计划、缺陷/评审/报告模板 |

### 成员1已交付内容

- **统一数据结构**：节点、杆件、节点荷载、支座约束、节点/杆件结果、求解器配置；
- **工程管理**：`.tasproj`（JSON，当前格式版本 v2，兼容读取 v1）新建/打开/保存/另存、未保存修改提示、命令行打开工程；
- **主界面**：菜单/工具栏、工程与模块导航树、工程概览页、模块占位页、状态栏；
- **FastCAE 集成**：`TASApp` 使用 `FITKApplication` + `TASMainWindowGenerator` + 全局数据/组件工厂；
- **模块接入接口**：`MainWindow::registerModulePage()`、`TASModuleInstaller` 集中注册、`ProjectManager` 信号与统一数据访问；
- **示例工程**：`Models/sample_three_bar_truss.tasproj`（三杆三角桁架草案）；
- **构建/运行/部署/测试**：CMake、`scripts/`、`SourceCode/Tests/`；
- **文档**：需求分析、总体设计说明书、待办流程清单、成员1工作记录。

### 成员6已交付内容（结果模块，2026-12-23 合入）

- `SourceCode/Result`（静态库 `TASResult`）：
  - `ResultAnalyzer`：结果摘要、最大位移/拉压轴力统计、变形坐标换算、自动放大系数、结果合法性校验；
  - `ResultFileIO`：`.tasres`（JSON v1）导入/导出、CSV 导出（UTF-8 BOM，节点位移/杆件轴力两节）；
  - `ResultDeformedView`：变形图（未变形虚线 + 按轴力着色变形线、图例、放大系数、节点编号）；
  - `ResultPage`：摘要区、导入/导出工具条、变形图/节点位移/杆件轴力三个页签、异常提示；
- `SourceCode/App/TASModuleInstaller`：将结果页注册到主窗口 `result` 模块，替换原占位页；
- `SourceCode/Tests/TASResultTests.cpp`：18 项自动化用例 + 1 项截图用例（默认跳过）；
- 示例：`Models/sample_three_bar_truss_solved.tasproj`、`Models/sample_three_bar_truss_result.tasres`；
- 理论算例 V-001：三杆三角桁架理论解与软件结果显示/导出校核，结果记录见 `Documents/Tests/成员6_结果模块测试记录.md`；
- 结果展示截图：`Documents/Images/成员6_结果展示_变形图.png`、`成员6_结果展示_节点位移.png`、`成员6_结果展示_杆件轴力.png`。

> 结果页与 `.tasres` 契约的设计说明见总体设计说明书 §6.4。成员6的测试记录为纯 Qt 模式（`TAS_ENABLE_FASTCAE=OFF`）执行；成员1在合并成员2/成员4模块后的 FastCAE 模式下重新构建并确认 8/8 测试套件通过（见下文测试结果）。

### 成员2已交付内容（工程模型管理，2026-12-23 通过 PR #3 合入）

- `SourceCode/Model`（静态库 `TASModel`）：`ModelImporter`（TAS 几何 CSV、Gmsh 2.2 ASCII 两节点线单元及错误码）、`ModelService`（节点/杆件增删改、引用级联、替换规则、长度/范围/连通性诊断）、`TrussModelView`（节点/杆件/编号绘制、适应窗口、缩放与选择高亮）、`ModelManagerPage`（信息表、编辑对话框、成功/失败反馈）；
- `SourceCode/App/TASModuleInstaller`：在 `installModulePages()` 中注册模型管理页，沿用成员1/6 的集中接入约定；
- 模型：`Models/truss_simple.tasproj`、`Models/truss_simple.tasmodel.csv`、`Models/truss_simple.msh`、`Models/truss_cantilever.tasmodel.csv`；新杆件 E/A 默认 0，材料/截面由成员3设置；
- 测试：`SourceCode/Tests/TASModelTests.cpp`（26 个核心测试方法）与 `TASModelGuiTests.cpp`（8 个界面/集成方法），覆盖导入、非法输入保留原数据、编辑、保存往返、选择/缩放与摘要；
- 文档与证据：[模型管理模块设计与使用说明](Documents/04_模型管理模块设计与使用说明.md)、[成员2工作记录](DevelopmentRecord/成员2_工作记录.md)、[成员2功能测试记录](DevelopmentRecord/成员2_功能测试记录.md)、[Excel版测试记录](Documents/Tests/成员2_模型管理功能测试记录.xlsx)，以及 `DevelopmentRecord/Images/Model/` 下 6 张真实运行截图和 `DevelopmentRecord/TestLogs/` 原始日志。

> 成员2的模块级记录不替代团队正式评审、组间交叉测试和总体质量报告；成员1已在合并后的 FastCAE 模式 Release 构建中复验全部 8/8 测试套件。

### 成员4已交付内容（节点荷载与支座约束，2026-12-23 合入）

- `SourceCode/Load`（静态库 `TASLoad`）：
  - `LoadPage`：工况新建/切换/重命名/删除，节点荷载 Fx/Fy 或“大小/方向角”输入，表格显示合力与方向，同一工况同一节点只保留一条合力，修改后清空结果；
  - `BoundaryPage`：铰支座、X 向滚动支座、Y 向滚动支座预设，节点约束增删改及状态提示；
  - `LoadConditionService`：荷载、约束、工况的统一写入与校验接口，失败不修改工程，成功调用 `markModified()`；
  - `LoadMath`：纯 C++17 极坐标换算、荷载合法性检查与刚体约束检查（不替代刚度矩阵奇异/内部机构检查）；
- 数据模型升级：`TASProject::FormatVersion = 2`，新增 `LoadCase`、`activeLoadCaseName`、`inactiveLoadCases`；只有一个默认工况时仍写 version 1，存在多工况/自定义工况名时写 version 2，读取兼容 v1；
- 模块接入：成员4原先在 `TASMainWindow` 构造函数中直接注册荷载/约束页；成员1集成时统一迁移到 `TASModuleInstaller::installModulePages()`；
- 测试：`TASLoadMathTests`（独立数学检查）、`TASLoadTests`（8 个 QTest 方法）、`TASLoadGuiTests`（1 个 GUI 方法），在合并后的 FastCAE 模式 CTest 8/8 中通过；
- 文档与证据：[荷载与约束模块设计与使用说明](Documents/05_荷载与约束模块设计与使用说明.md)、[成员4工作记录](DevelopmentRecord/成员4_工作记录.md)、[成员4荷载约束模块集成测试记录](Documents/Tests/成员4_荷载与约束模块集成测试记录.md)。

> 成员4的代码最初由 10 个提交直接推送到 `main`（未走 PR）；成员1已将成员2的 PR #3 与这些提交合并，使 `main`/`develop` 统一，并补齐注册与文档。

### 成员7已交付内容（输入校验与日志基础）

- `SourceCode/Quality`（静态库 `TASQuality`，只依赖 TASCore/Qt Core）：
  - `InputValidator`：检查单位、空模型、节点/杆件 ID、坐标、引用、长度、`E/A`、当前/非当前工况、荷载、支座、OpenRadioss 配置与可选文件系统路径；输出带问题码、对象、字段、用户建议的结构化 `ValidationIssue`；
  - 结构秩检查：按杆件连通分量组装约束后的有效刚度矩阵并选主元消去，定位刚体约束不足、未约束分量和支座看似足够时的内部机构；不替代真实求解；
  - `ErrorHandler`：统一生成模块、问题码、用户消息、技术详情和修正建议，并限制多条提示长度；
  - `AppLogger`：内存与 UTF-8 JSON Lines 日文件日志；`logSolverRun()` 记录命令、工作目录、退出码、正常/超时、耗时及截断到 64 KiB 的 stdout/stderr；写盘失败仍保留内存记录；
- `SourceCode/Tests/TASQualityTests.cpp`：19 个功能测试方法（QTest 统计 21 passed），原始输出见 `DevelopmentRecord/TestLogs/TASQualityTests.log`，包括方形四杆机构检出和增加斜杆恢复满秩；
- 质量文档与模板：
  - [输入校验与日志基础设计](Documents/06_输入校验与日志基础设计.md)
  - [团队测试计划与用例清单](Documents/Tests/团队测试计划与用例清单.md)（T01～T24）
  - [团队缺陷清单](Documents/Defects/缺陷清单.md)（已录入成员6的 3 个真实缺陷）
  - [评审记录模板](Documents/Reviews/评审记录模板.md)、[测试报告模板](Documents/Tests/测试报告模板.md)、[质量改进报告模板](Documents/Quality/质量改进报告模板.md)
  - [成员7工作记录](DevelopmentRecord/成员7_工作记录.md)

> 当前边界：`TASQuality` 已编入全量构建和 CTest，但尚未替换模型/荷载/结果页面已有局部提示，也未在求解按钮前接入；真实 OpenRadioss 与成员3/5模块进入后需要做 GUI 与端到端联调。模板不代表评审二、V1.0 测试或质量改进报告已经完成。

## 文档索引

| 文档 | 说明 |
|---|---|
| [需求分析](Documents/01_需求分析.md) | 范围、功能/非功能需求、数据接口、质量和验收标准（v0.5） |
| [待办流程清单](Documents/02_待办流程清单.md) | 当前进展、团队待办、工作阶段、评审/测试/交付与 Git 流程（v0.7） |
| [总体设计说明书](Documents/03_总体设计说明书.md) | 架构、TASCore/TASGui/TASModel/TASLoad/TASResult/TASQuality/TASApp 设计、工程文件 v2、`.tasres` 与成员7校验日志接口（v0.6） |
| [输入校验与日志基础设计](Documents/06_输入校验与日志基础设计.md) | 成员7问题码、统一校验规则、连通分量刚度矩阵秩检查、错误与 JSON Lines 日志契约 |
| [团队测试计划与用例清单](Documents/Tests/团队测试计划与用例清单.md) | T01～T24 正式用例计划、已有模块证据与待执行边界 |
| [团队缺陷清单](Documents/Defects/缺陷清单.md) | 真实缺陷登记、状态定义和新增缺陷模板 |
| [评审记录模板](Documents/Reviews/评审记录模板.md) / [测试报告模板](Documents/Tests/测试报告模板.md) / [质量改进报告模板](Documents/Quality/质量改进报告模板.md) | 评审二、V1.0/V2.0 测试与质量改进的待填写模板 |
| [成员7工作记录](DevelopmentRecord/成员7_工作记录.md) | 成员7实现、测试、文档与后续交接 |
| [成员1工作记录](DevelopmentRecord/成员1_工作记录.md) | 成员1任务记录、实现决策与集成同步记录 |
| [成员6工作记录](DevelopmentRecord/成员6_工作记录.md) | 结果模块实现清单、设计决策与交接说明 |
| [成员6结果模块测试记录](Documents/Tests/成员6_结果模块测试记录.md) | 18 项自动化用例、V-001 理论解校核、3 个缺陷整改记录 |
| [模型管理模块设计与使用说明](Documents/04_模型管理模块设计与使用说明.md) | 成员2模块架构、格式、规则、操作流程和接口边界 |
| [荷载与约束模块设计与使用说明](Documents/05_荷载与约束模块设计与使用说明.md) | 成员4模块数据模型、多工况、校验、界面操作与格式 v2 兼容说明 |
| [成员2工作记录](DevelopmentRecord/成员2_工作记录.md) / [成员2功能测试记录](DevelopmentRecord/成员2_功能测试记录.md) | 成员2实现、真实测试、截图与自检改进证据 |
| [成员4工作记录](DevelopmentRecord/成员4_工作记录.md) / [成员4集成测试记录](Documents/Tests/成员4_荷载与约束模块集成测试记录.md) | 成员4提交内容整理与合并后 FastCAE 模式验证证据 |
| [二维桁架课程设计_对话归纳与AI交接文档](Documents/References/二维桁架课程设计_对话归纳与AI交接文档.md) | 前期需求与讨论记录 |
| [FastCAE_开发环境交接](Documents/References/FastCAE_开发环境交接.md) | FastCAE 构建环境、已验证能力与限制 |

## 目录结构

```text
TrussAnalysisSystem/
├── CMakeLists.txt
├── README.md
├── .gitignore / .gitattributes
├── SourceCode/
│   ├── Common/            # TASCore：数据结构、工程文件、ProjectManager
│   ├── Quality/           # TASQuality：输入校验、结构秩检查、错误转换、日志（成员7）
│   ├── MainWindow/        # TASGui：主界面、概览页、新建对话框、占位页
│   ├── Result/            # TASResult：结果分析/文件读写/结果页（成员6）
│   ├── App/               # TASApp：main + FastCAE FITKApplication 适配 + TASModuleInstaller
│   ├── Tests/             # 原有 8 个测试目标 + TASQualityTests
│   ├── Model/             # TASModel：模型导入、二维显示、节点/杆件管理（成员2）
│   ├── Parameter/         # 待成员3
│   ├── Load/              # TASLoad：节点荷载、工况与支座约束（成员4）
│   └── Solver/            # 待成员5
├── Models/
│   ├── sample_three_bar_truss.tasproj
│   ├── sample_three_bar_truss_solved.tasproj
│   ├── sample_three_bar_truss_result.tasres
│   ├── truss_simple.tasproj / truss_simple.tasmodel.csv / truss_simple.msh
│   ├── truss_cantilever.tasmodel.csv
│   └── README.md
├── scripts/               # build / run_dev / deploy（.ps1 + .cmd）
├── Documents/
│   ├── 01_需求分析.md
│   ├── 02_待办流程清单.md
│   ├── 03_总体设计说明书.md
│   ├── 06_输入校验与日志基础设计.md
│   ├── Defects/           # 团队缺陷清单
│   ├── Quality/           # 质量改进报告模板
│   ├── 04_模型管理模块设计与使用说明.md
│   ├── 05_荷载与约束模块设计与使用说明.md
│   ├── Images/            # 主界面与结果模块截图
│   ├── Tests/             # 成员6结果记录、成员2模型测试记录、成员4集成测试记录
│   ├── References/
│   ├── Reviews/
│   └── Meetings/
├── DevelopmentRecord/     # 成员1/2/4/6工作记录与成员2测试证据
├── TestCases/
├── Version_V1.0/
├── Version_V2.0/
├── PPT/
└── Video/
```

## 构建与运行

### 依赖

- Qt 5.14.2 MSVC2017 64-bit（本机：`C:\Qt\Qt5.14.2\5.14.2\msvc2017_64`）；
- Visual Studio 2022（MSVC 19.44）；
- CMake ≥ 3.16（本机：`C:\mingw64\bin\cmake.exe`）；
- FastCAE APPRadioss 源码/已构建框架库（本机：`E:\FastCAE\FITK_Apps\APPRadioss`，输出库在 `output\bin`）。

### 使用脚本构建（推荐）

Windows PowerShell 默认可能禁止执行 `.ps1`，可用 `.cmd` 包装或显式指定执行策略：

```powershell
scripts\build.cmd
# 或
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build.ps1
```

脚本会自动探测 `..\FITK_Apps\APPRadioss`（也可用 `-FastCAERoot` 或环境变量 `FASTCAE_ROOT` 指定）。仅构建纯 Qt 界面开发版（已验证可构建、通过测试并启动）：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build.ps1 -NoFastCAE
```

### 手动 CMake 构建

```powershell
cmake -S E:\FastCAE\TrussAnalysisSystem -B E:\FastCAE\TrussAnalysisSystem\build ^
  -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_PREFIX_PATH=C:/Qt/Qt5.14.2/5.14.2/msvc2017_64 ^
  -DTAS_FASTCAE_ROOT=E:/FastCAE/FITK_Apps/APPRadioss
cmake --build E:\FastCAE\TrussAnalysisSystem\build --config Release --parallel 8
```

### 运行

```powershell
scripts\run_dev.cmd Models\sample_three_bar_truss.tasproj
```

- 已求解示例（含理论解）：`Models\sample_three_bar_truss_solved.tasproj`；
- 结果文件示例（导入/显示演示）：`Models\sample_three_bar_truss_result.tasres`；
- 或直接运行 `build\bin\Release\TASApp.exe`（FastCAE 模式需要 Qt `bin` 目录在 `PATH` 中）；
- 也支持命令行传入 `.tasproj` 工程文件；
- 纯 Qt 启动模式可用 `TAS_START_PAGE=result` 直接打开结果页；FastCAE 模式当前需在主窗口中手动切换页面（该环境变量目前仅在独立 Qt 启动分支处理）。

### 测试

```powershell
$env:PATH = 'C:\Qt\Qt5.14.2\5.14.2\msvc2017_64\bin;' + $env:PATH
ctest --test-dir build -C Release --output-on-failure
```

原主线验证状态（2026-12-23，合并成员2 PR #3、成员4荷载/约束模块与成员6结果模块后，FastCAE 模式 Release 构建）：

```text
TASCoreTests     Passed
TASGuiTests      Passed
TASResultTests   Passed
TASModelTests    Passed
TASModelGuiTests Passed
TASLoadMathTests Passed
TASLoadTests     Passed
TASLoadGuiTests  Passed
100% tests passed out of 8
```

- `TASCoreTests`：9 个测试方法（QTest 统计 11 passed）；
- `TASGuiTests`：4 个测试方法（QTest 统计 6 passed）；
- `TASResultTests`：QTest 统计 20 passed、0 failed、1 skipped；跳过项为仅在设置 `TAS_SHOT_DIR` 时运行的文档截图用例；成员6的测试记录另含 1 项应用集成冒烟与 V-001 理论解校核；
- `TASModelTests` / `TASModelGuiTests`：成员2记录为 26 个核心测试方法（QTest 统计 28 passed）与 8 个界面/集成方法（QTest 统计 11 passed），覆盖 CSV/Gmsh 导入、非法输入、编辑、保存往返、显示与界面集成；
- `TASLoadMathTests`：独立 C++ 数学检查（极坐标换算、合法性、刚体约束）；
- `TASLoadTests`：8 个 QTest 方法，覆盖荷载/工况/支座增删改、约束检查、v1/v2 持久化迁移与非法工况元数据；
- `TASLoadGuiTests`：1 个 GUI 测试方法，覆盖 LoadPage/BoundaryPage 操作与状态刷新；
- 以上 8/8 为成员1在合并后 FastCAE 模式 Release 构建中实际执行的结果；成员2/成员6记录中的纯 Qt 或模块级结果见对应文档。成员2/4 相关文档与证据见 `Documents/04_模型管理模块设计与使用说明.md`、`Documents/05_荷载与约束模块设计与使用说明.md`、`DevelopmentRecord/成员2_功能测试记录.md`、`Documents/Tests/成员4_荷载与约束模块集成测试记录.md`。

### 成员7基础库验证（2026-12-23，纯 Qt Release）

在包含 `TASQuality` 的成员7分支独立重建并执行：

```text
TASCoreTests / TASGuiTests / TASResultTests / TASModelTests / TASModelGuiTests
TASLoadMathTests / TASLoadTests / TASLoadGuiTests / TASQualityTests
100% tests passed, 0 tests failed out of 9
```

- `TASQualityTests`：19 个功能测试方法，QTest 统计 `21 passed、0 failed、0 skipped`；
- 覆盖合法/非法节点杆件、`E/A`、荷载/工况、支座、求解器/路径、刚体不足、内部机构、未约束连通分量、错误格式和日志落盘；
- 本次未重新执行 FastCAE/MSVC 模式；该模式需在完整 MSVC/Qt MSVC/FastCAE 开发环境中复验。

### 部署

```powershell
scripts\deploy.cmd
```

输出到 `dist\TAS\`（不提交到 Git）。脚本复制 FastCAE DLL、运行 `windeployqt` 并补充 `Qt5Network.dll`；成员1此前已验证 `dist\TAS\TASApp.exe` 在未设置 Qt `PATH` 的最小环境中启动。合并成员2/4/6模块后，本地 `build` 目录已重新构建并通过 8/8 测试；如需生成包含最新页面与数据库格式的最新部署包，重新执行 `scripts\deploy.cmd` 即可。

## 模块接入约定

- 所有模块注册集中在 `SourceCode/App/TASModuleInstaller.cpp` 的 `installModulePages()` 中；已完成的模型、节点荷载、支座约束、结果页均在此注册，后续成员在该函数中补一行注册即可；
- 模型模块的参考实现与接口见 `SourceCode/Model/`、`Documents/04_模型管理模块设计与使用说明.md`；
- 荷载/约束模块的参考实现与接口见 `SourceCode/Load/`、`Documents/05_荷载与约束模块设计与使用说明.md`；
- 页面仍可通过 `TAS::MainWindow::registerModulePage(key, page)` 替换占位页；
- 模块键：`model`、`material`、`load`、`constraint`、`solver`、`result`；
- 数据访问：`window->projectManager()`；修改 `mutableProject()` 后必须调用 `markModified()`；
- `TASProject` 当前格式版本为 v2（兼容读取 v1；仅默认工况时仍写 v1，多工况/自定义工况名写 v2）；新增字段请同步更新序列化、测试和设计说明书；
- 求解器路径等使用 `SolverSettings`，不要硬编码个人电脑路径；
- 结果模块的参考实现与接口见 `SourceCode/Result/`、`Documents/03_总体设计说明书.md` §6.4；
- 详细接口和分工见 [总体设计说明书](Documents/03_总体设计说明书.md)。

## Git 协作

- 远程仓库：`https://github.com/chuyu2356/Engineer-Software-Work.git`（默认分支 `main`）；
- 当前状态：`main` 与 `develop` 已合并统一到同一集成提交（包含成员6 PR #1、成员2 PR #3、成员4荷载/约束模块及其文档）；后续请通过功能分支 + PR 合并，避免直接向 `main` 推送；
- 分支约定：
  - `main`：稳定基线/正式交付；
  - `develop`：日常集成；
  - `feature/<成员>/<主题>`：功能开发；
  - `bugfix/<缺陷编号>-<简述>`：缺陷修复；
- 提交信息示例：`feat(model): ...`、`fix(solver): ...`、`test(result): ...`、`docs(req): ...`；
- 构建产物、Qt 运行时、`dist/` 不提交；大文件使用 Releases/Git LFS 或按老师要求处理；
- 协作状态：团队成员协作者邀请与 `main` 分支保护已完成。

## 当前下一步

1. 成员5确认 OpenRadioss 静态桁架输入/调用/结果解析接口，并与成员6的 `.tasres` 结果格式联调；
2. 成员3接入材料/截面页面；成员1/成员5将成员7的 `InputValidator`、`ErrorHandler`、`AppLogger` 接入求解前校验和运行日志；
3. 成员7在 V1.0 构建冻结后执行 T01～T24 中待办项，完成评审二、缺陷回归、交叉测试和质量改进报告的真实记录；
4. 成员1推进代码/集成评审与文档同步；后续成员的修改请统一走分支/PR 流程；
5. 团队冻结标准算例，填写模板并形成 V1.0/V2.0 版本。

---

*AI 辅助生成的内容必须经人工检查和验证；需求/设计最终以评审确认版本为准。*
