# 二维桁架结构受力分析软件（TAS）

> **Truss Analysis System**
> 工程软件工程与质量课程设计项目仓库
> 当前状态：**成员1（主界面 / 工程管理 / FastCAE 集成）、成员4（荷载与约束）、成员6（结果展示 / 数据管理）已完成；成员5（求解计算）已实现并完成标准算例验证**；模型管理、材料/截面与统一输入校验待成员2、3、7推进。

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
| 模型管理 | 成员2 | 待接入 | 当前为占位页面 |
| 材料与截面 | 成员3 | 待接入 | 当前为占位页面 |
| 节点荷载/支座约束 | 成员4 | 已接入 | `SourceCode/Load`：节点荷载、支座约束、工况管理及 Test 用例 |
| OpenRadioss 求解适配 | 成员5 | 已实现并验证 | `SourceCode/Solver`：输入生成、Starter/Engine 调用、结果解析、轴力换算、求解页面；标准算例 V-002 |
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

> 结果页与 `.tasres` 契约的设计说明见总体设计说明书 §6.4。成员6的测试记录为纯 Qt 模式（`TAS_ENABLE_FASTCAE=OFF`）执行；加入成员5求解模块后，纯 Qt 模式下共有 7 个测试套件通过（见下文测试结果）；FastCAE 模式需合并后由成员1重新构建确认。

### 成员5已交付内容（求解模块）

- `SourceCode/Solver`（静态库 `TASSolver`）：
  - `OpenRadiossDeck`：生成 Starter/Engine 输入卡；支持 `/TRUSS`、`/PROP/TYPE2`、`/MAT/LAW1`、`/BCS`、`/CLOAD`；按 E/A 组合拆分为多个材料/截面/部件；支持 `m-N-Pa` 和 `mm-N-MPa` 单位声明；
  - `SolverInputValidator`：求解前最小校验（编号、E/A、节点引用、约束数量、单位体系等）；
  - `OpenRadiossResult`：解析 `.sty` 节点位移，按 `N = EA/L·ΔL` 计算杆件轴力，受拉为正、受压为负；
  - `SolverService`：异步调用 Starter/Engine、自动探测运行环境、日志保存、超时/取消、失败原因提取、`.tasres` 结果回填；
  - `SolverPage`：求解器路径/工作目录/分析方式配置、输入检查、运行/取消、状态与日志、结果页跳转；
- `SourceCode/App/TASModuleInstaller`：注册 `solver` 页面并连接结果页跳转；
- `SourceCode/Tests/TASSolverTests.cpp`：输入生成、结果解析、轴力计算、假求解器集成、失败/超时/取消、页面注册等自动化用例；真实求解器用例在未配置环境变量时自动跳过；
- `SourceCode/Tests/TASFakeRadioss.cpp`：无求解器环境下用于回归的假 Starter/Engine；
- 标准算例：`TestCases/Solver/standard_three_bar_truss/`（m-N-Pa 与 mm-N-MPa 两套输入/结果），实测节点 2 ux 相对误差约 0.0108%，杆件轴力最大相对误差约 0.0108%；
- 说明：本次实际验证使用 OpenCourant 20261011（OpenRadioss 社区续作，输入格式兼容）；默认采用显式动力松弛逼近静力解；隐式线性方式需要求解器带 MUMPS；
- 详细记录见成员5测试记录与工作记录。

![求解设置页面](Documents/Images/成员5_求解设置_求解完成.png)

## 文档索引

| 文档 | 说明 |
|---|---|
| [需求分析](Documents/01_需求分析.md) | 范围、功能/非功能需求、数据接口、质量和验收标准（v0.4） |
| [待办流程清单](Documents/02_待办流程清单.md) | 当前进展、团队待办、工作阶段、评审/测试/交付与 Git 流程（v0.5） |
| [总体设计说明书](Documents/03_总体设计说明书.md) | 架构、TASCore/TASGui/TASResult/TASSolver/TASApp 设计、工程文件与 `.tasres` 格式、接口与部署（v0.5） |
| [成员1工作记录](DevelopmentRecord/成员1_工作记录.md) | 成员1任务记录、实现决策与集成同步记录 |
| [成员6工作记录](DevelopmentRecord/成员6_工作记录.md) | 结果模块实现清单、设计决策与交接说明 |
| [成员6结果模块测试记录](Documents/Tests/成员6_结果模块测试记录.md) | 18 项自动化用例、V-001 理论解校核、3 个缺陷整改记录 |
| [成员5求解模块测试记录](Documents/Tests/成员5_求解模块测试记录.md) | 求解器输入生成、结果解析、轴力计算、V-002 标准算例、失败场景与回归记录 |
| [成员5工作记录](DevelopmentRecord/成员5_工作记录.md) | 求解模块实现清单、设计决策、接口与交接说明 |
| [成员5标准算例](TestCases/Solver/standard_three_bar_truss/README.md) | 三杆桁架理论解、真实求解结果、相对误差与复现方式 |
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
│   ├── Tests/             # TASCore/TASGui/TASResult/TASLoad/TASSolver 测试与假求解器
│   ├── Model/             # 待成员2
│   ├── Parameter/         # 待成员3
│   ├── Load/              # 待成员4
│   └── Solver/            # TASSolver：输入生成、校验、进程调用、结果解析、求解页面（成员5）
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
│   ├── Images/            # 主界面、求解与结果模块截图
│   ├── Tests/             # 成员5/6 测试记录
│   ├── References/
│   ├── Reviews/
│   └── Meetings/
├── DevelopmentRecord/     # 成员1/成员6工作记录
├── TestCases/
│   └── Solver/            # 成员5标准算例输入、结果与说明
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

### 求解器配置

- 在“求解设置”页填写 Starter（`starter_win64.exe`）和 Engine（`engine_win64.exe`）路径；留空时尝试从 `OPENRADIOSS_PATH`、`OPENCOURANT_PATH`、`FASTCAE_ROOT` 或 `PATH` 自动探测；
- 默认分析方式为**显式动力松弛**（`/DYREL`），自动按模型质量/刚度估算阻尼周期；若求解器带 MUMPS，可选择隐式线性静力；
- 支持 `m-N-Pa`（`kg/m/s`）与 `mm-N-MPa`（`Mg/mm/s`）；材料密度留空/为 0 时使用对应单位体系的默认钢材密度；
- 每次求解会生成 `Runname_0000.rad`、`Runname_0001.rad`、`.sty` 位移输出、`solver_run.log` 与 `.tasres` 结果文件；
- 当前验证环境使用 OpenCourant（OpenRadioss 社区续作，输入格式兼容）；团队机器可直接指向 `E:\FastCAE\...\OpenRadioss` 下的 Starter/Engine。

### 测试

```powershell
$env:PATH = 'C:\Qt\Qt5.14.2\5.14.2\msvc2017_64\bin;' + $env:PATH
ctest --test-dir build -C Release --output-on-failure
```

当前成员5分支验证状态（2026-12-23，纯 Qt 模式 `TAS_ENABLE_FASTCAE=OFF`，Qt 5.15.17 MinGW，Release）：

```text
TASCoreTests    Passed
TASGuiTests     Passed
TASResultTests  Passed
TASLoadMathTests Passed
TASLoadTests     Passed
TASLoadGuiTests  Passed
TASSolverTests   Passed
100% tests passed out of 7
```

- `TASSolverTests`：16 passed、0 failed、2 skipped；跳过项为页面截图用例（需设置 `TAS_SHOT_DIR`）和真实求解器用例（需设置 `TAS_OPENRADIOSS_STARTER` 与 `TAS_OPENRADIOSS_ENGINE`）；在 OpenCourant 上运行真实用例时，m-N-Pa 与 mm-N-MPa 两个算例均通过；
- 真实求解器用例会验证三杆三角桁架位移、轴力与理论值的误差，并在 `TestCases/Solver/standard_three_bar_truss/` 保留标准算例文件；
- 本次未在 FastCAE 模式下重新构建，合并后需由成员1在团队构建环境补做一次 FastCAE 模式构建与测试。

### 部署

```powershell
scripts\deploy.cmd
```

输出到 `dist\TAS\`（不提交到 Git）。脚本复制 FastCAE DLL、运行 `windeployqt` 并补充 `Qt5Network.dll`；成员1此前已验证 `dist\TAS\TASApp.exe` 在未设置 Qt `PATH` 的最小环境中启动。同步成员6结果模块后，本地 `build` 目录已重新构建；如需生成包含结果模块的最新部署包，重新执行 `scripts\deploy.cmd` 即可。

## 模块接入约定

- 所有模块注册集中在 `SourceCode/App/TASModuleInstaller.cpp` 的 `installModulePages()` 中；已完成的结果页在此注册，后续成员在该函数中补一行注册即可；
- 页面仍可通过 `TAS::MainWindow::registerModulePage(key, page)` 替换占位页；
- 模块键：`model`、`material`、`load`、`constraint`、`solver`、`result`；
- 数据访问：`window->projectManager()`；修改 `mutableProject()` 后必须调用 `markModified()`；
- 保留 `TASProject` v1 字段兼容性；新增字段请同步更新序列化、测试和设计说明书；
- 求解器路径等使用 `SolverSettings`，不要硬编码个人电脑路径；
- 结果模块的参考实现与接口见 `SourceCode/Result/`、`Documents/03_总体设计说明书.md` §6.4；
- 详细接口和分工见 [总体设计说明书](Documents/03_总体设计说明书.md)。

## Git 协作

- 远程仓库：`https://github.com/chuyu2356/Engineer-Software-Work.git`（默认分支 `main`）；
- 当前状态：本分支基于 `main` 的 `019c36a`，成员5工作在 `feature/member5/solver-module`（包含求解模块、测试与标准算例）；合并前需由团队在 `develop` 上完成集成评审；
- 分支约定：
  - `main`：稳定基线/正式交付；
  - `develop`：日常集成；
  - `feature/<成员>/<主题>`：功能开发；
  - `bugfix/<缺陷编号>-<简述>`：缺陷修复；
- 提交信息示例：`feat(model): ...`、`fix(solver): ...`、`test(result): ...`、`docs(req): ...`；
- 构建产物、Qt 运行时、`dist/` 不提交；大文件使用 Releases/Git LFS 或按老师要求处理；
- 协作状态：团队成员协作者邀请与 `main` 分支保护已完成。

## 当前下一步

1. 成员5求解模块提 PR，完成代码评审后在团队构建环境做 FastCAE 模式回归；
2. 成员2、成员3接入模型管理、材料/截面页面，并与求解输入的单位/密度约定对齐；
3. 成员7推进统一输入校验、日志规范、团队测试用例、缺陷管理和回归；
4. 团队冻结标准算例，完成 ≥15 个正式测试用例、评审、交叉测试、质量改进报告和 V1.0/V2.0 版本。

---

*AI 辅助生成的内容必须经人工检查和验证；需求/设计最终以评审确认版本为准。*
