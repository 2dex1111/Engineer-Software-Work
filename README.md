# 二维桁架结构受力分析软件（TAS）

> **Truss Analysis System**
> 工程软件工程与质量课程设计项目仓库
> 当前状态：**成员1（主界面 / 工程管理 / FastCAE 集成）与成员6（结果展示 / 数据管理）已合入；成员2（工程模型管理）已完成并提交评审，待成员1/组长合入**；材料、荷载约束和求解模块待成员3～成员5接入，输入校验/测试待成员7推进。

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
| 模型管理 | 成员2 | 已完成，待评审合入 | `SourceCode/Model`（TASModel 库）：CSV/Gmsh 几何导入、节点/杆件/编号二维显示、信息表与画布联动、几何增删改和拓扑诊断 |
| 材料与截面 | 成员3 | 待接入 | 当前为占位页面 |
| 节点荷载/支座约束 | 成员4 | 待接入 | 当前为占位页面 |
| OpenRadioss 求解适配 | 成员5 | 待接入 | 当前为占位页面；需完成静态算例与结果格式联调 |
| 输入校验、日志与质量保障 | 成员7 | 待推进 | 输入校验框架、测试用例、缺陷管理等 |

### 成员1已交付内容

- **统一数据结构**：节点、杆件、节点荷载、支座约束、节点/杆件结果、求解器配置；
- **工程管理**：`.tasproj`（JSON v1）新建/打开/保存/另存、未保存修改提示、命令行打开工程；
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

> 结果页与 `.tasres` 契约的设计说明见总体设计说明书 §6.4。成员6的测试记录为纯 Qt 模式（`TAS_ENABLE_FASTCAE=OFF`）执行；成员1已在 FastCAE 模式下重新构建并确认 3/3 测试套件通过（见下文测试结果）。

### 成员2已交付内容（工程模型管理，待评审合入）

- `SourceCode/Model`（静态库 `TASModel`）：`ModelImporter`（TAS 几何 CSV、Gmsh 2.2 ASCII 两节点线单元及错误码）、`ModelService`（节点/杆件增删改、引用级联、替换规则、长度/范围/连通性诊断）、`TrussModelView`（节点/杆件/编号绘制、适应窗口、缩放与选择高亮）、`ModelManagerPage`（信息表、编辑对话框、成功/失败反馈）；
- `SourceCode/App/TASModuleInstaller`：在 `installModulePages()` 中注册模型管理页，沿用成员1/6 的集中接入约定；
- 模型：`Models/truss_simple.tasproj`、`Models/truss_simple.tasmodel.csv`、`Models/truss_simple.msh`、`Models/truss_cantilever.tasmodel.csv`；新杆件 E/A 默认 0，材料/截面由成员3设置；
- 测试：`SourceCode/Tests/TASModelTests.cpp`（26 个核心测试方法）与 `TASModelGuiTests.cpp`（8 个界面/集成方法），覆盖导入、非法输入保留原数据、编辑、保存往返、选择/缩放与摘要；
- 文档与证据：[模型管理模块设计与使用说明](Documents/04_模型管理模块设计与使用说明.md)、[成员2工作记录](DevelopmentRecord/成员2_工作记录.md)、[成员2功能测试记录](DevelopmentRecord/成员2_功能测试记录.md)、[Excel版测试记录](Documents/Tests/成员2_模型管理功能测试记录.xlsx)，以及 `DevelopmentRecord/Images/Model/` 下 6 张真实运行截图和 `DevelopmentRecord/TestLogs/` 原始日志。

> 成员2的模块级记录不替代团队正式评审、组间交叉测试和总体质量报告；FastCAE 模式需由成员1在原来的开发环境复验后合入。

## 文档索引

| 文档 | 说明 |
|---|---|
| [需求分析](Documents/01_需求分析.md) | 范围、功能/非功能需求、数据接口、质量和验收标准（v0.4） |
| [待办流程清单](Documents/02_待办流程清单.md) | 当前进展、团队待办、工作阶段、评审/测试/交付与 Git 流程（v0.5） |
| [总体设计说明书](Documents/03_总体设计说明书.md) | 架构、TASCore/TASGui/TASResult/TASApp 设计、工程文件与 `.tasres` 格式、接口与部署（v0.4） |
| [成员1工作记录](DevelopmentRecord/成员1_工作记录.md) | 成员1任务记录、实现决策与集成同步记录 |
| [成员6工作记录](DevelopmentRecord/成员6_工作记录.md) | 结果模块实现清单、设计决策与交接说明 |
| [成员6结果模块测试记录](Documents/Tests/成员6_结果模块测试记录.md) | 18 项自动化用例、V-001 理论解校核、3 个缺陷整改记录 |
| [模型管理模块设计与使用说明](Documents/04_模型管理模块设计与使用说明.md) | 成员2模块架构、格式、规则、操作流程和接口边界 |
| [成员2工作记录](DevelopmentRecord/成员2_工作记录.md) / [成员2功能测试记录](DevelopmentRecord/成员2_功能测试记录.md) | 成员2实现、真实测试、截图与自检改进证据 |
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
│   ├── MainWindow/        # TASGui：主界面、概览页、新建对话框、占位页
│   ├── Result/            # TASResult：结果分析/文件读写/结果页（成员6）
│   ├── App/               # TASApp：main + FastCAE FITKApplication 适配 + TASModuleInstaller
│   ├── Tests/             # TASCoreTests、TASGuiTests、TASResultTests、TASModelTests、TASModelGuiTests
│   ├── Model/             # TASModel：模型导入、二维显示、节点/杆件管理（成员2）
│   ├── Parameter/         # 待成员3
│   ├── Load/              # 待成员4
│   └── Solver/            # 待成员5
├── Models/
│   ├── sample_three_bar_truss.tasproj
│   ├── sample_three_bar_truss_solved.tasproj
│   ├── sample_three_bar_truss_result.tasres
│   └── README.md
├── scripts/               # build / run_dev / deploy（.ps1 + .cmd）
├── Documents/
│   ├── 01_需求分析.md
│   ├── 02_待办流程清单.md
│   ├── 03_总体设计说明书.md
│   ├── Images/            # 主界面与结果模块截图
│   ├── Tests/             # 成员6结果模块测试记录
│   ├── References/
│   ├── Reviews/
│   └── Meetings/
├── DevelopmentRecord/     # 成员1/成员6工作记录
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

当前最新验证状态（2026-12-23，`main`/`develop` = `3b3903a`，FastCAE 模式 Release 构建）：

```text
TASCoreTests    Passed
TASGuiTests     Passed
TASResultTests  Passed
100% tests passed out of 3
```

- `TASCoreTests`：9 个测试方法（QTest 统计 11 passed）；
- `TASGuiTests`：4 个测试方法（QTest 统计 6 passed）；
- `TASResultTests`：QTest 统计 20 passed、0 failed、1 skipped；跳过项为仅在设置 `TAS_SHOT_DIR` 时运行的文档截图用例；成员6的测试记录另含 1 项应用集成冒烟与 V-001 理论解校核；
- 成员6测试记录中的环境为纯 Qt 模式；本次成员1在同步后使用 FastCAE 模式重新构建并运行了 3/3 测试套件，均已通过。

成员2的模型管理提交已重放到最新 `develop`（`347acb3`）并按集中接入约定合并到 `TASModuleInstaller`。在该集成基线上，成员2于 2026-12-23 用纯 Qt Release 模式重新完整构建并执行全部测试：新增 `TASModelTests`（26 个核心测试方法，QTest 统计 28 passed）与 `TASModelGuiTests`（8 个界面/集成方法，QTest 统计 11 passed，含初始化/清理及未设置证据环境时提前返回的截图入口），连同原有 `TASCoreTests`、`TASGuiTests`、`TASResultTests` 共 **5/5 套件通过**；成员2还实际启动集成后的 `TASApp.exe` 并验证模型页正常显示。详细的成员2纯 Qt 复验记录见 `DevelopmentRecord/成员2_功能测试记录.md` 和原始日志；FastCAE 模式的最终复验仍由成员1完成。

### 部署

```powershell
scripts\deploy.cmd
```

输出到 `dist\TAS\`（不提交到 Git）。脚本复制 FastCAE DLL、运行 `windeployqt` 并补充 `Qt5Network.dll`；成员1此前已验证 `dist\TAS\TASApp.exe` 在未设置 Qt `PATH` 的最小环境中启动。同步成员6结果模块后，本地 `build` 目录已重新构建；如需生成包含结果模块的最新部署包，重新执行 `scripts\deploy.cmd` 即可。

## 模块接入约定

- 所有模块注册集中在 `SourceCode/App/TASModuleInstaller.cpp` 的 `installModulePages()` 中；已完成的结果页、模型页在此注册，后续成员在该函数中补一行注册即可；
- 模型模块的参考实现与接口见 `SourceCode/Model/`、`Documents/04_模型管理模块设计与使用说明.md`；
- 页面仍可通过 `TAS::MainWindow::registerModulePage(key, page)` 替换占位页；
- 模块键：`model`、`material`、`load`、`constraint`、`solver`、`result`；
- 数据访问：`window->projectManager()`；修改 `mutableProject()` 后必须调用 `markModified()`；
- 保留 `TASProject` v1 字段兼容性；新增字段请同步更新序列化、测试和设计说明书；
- 求解器路径等使用 `SolverSettings`，不要硬编码个人电脑路径；
- 结果模块的参考实现与接口见 `SourceCode/Result/`、`Documents/03_总体设计说明书.md` §6.4；
- 详细接口和分工见 [总体设计说明书](Documents/03_总体设计说明书.md)。

## Git 协作

- 远程仓库：`https://github.com/chuyu2356/Engineer-Software-Work.git`（默认分支 `main`）；
- 当前状态：`main` 与 `develop` 已同步到 `3b3903a`（包含成员6结果模块的 PR #1）；功能分支 `feature/member6/result-module` 仍保留在远程；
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
2. 成员1/组长评审并合入成员2的模型管理分支；成员3、成员4接入材料/截面、节点荷载与支座约束页面；
3. 成员7推进输入校验、日志规范、团队测试用例、缺陷管理和回归；
4. 团队冻结标准算例，完成 ≥15 个正式测试用例、评审、交叉测试、质量改进报告和 V1.0/V2.0 版本。

---

*AI 辅助生成的内容必须经人工检查和验证；需求/设计最终以评审确认版本为准。*
