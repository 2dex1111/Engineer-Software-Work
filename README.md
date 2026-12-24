# TAS：二维桁架结构受力分析软件

> 基于 FastCAE 应用框架的 Windows 桌面工具，用于建立二维线弹性桁架模型、施加节点荷载与支座约束，并调用 OpenRadioss 计算节点位移和杆件轴力。

![TAS 主界面](Documents/Images/TAS_MainWindow.png)

TAS（Truss Analysis System）是一项工程软件课程设计。程序使用 FastCAE 的 `FITKApplication`、主窗口注册和组件扩展接口作为应用入口，工程数据、界面、前后处理由本仓库实现；有限元计算由外部 OpenRadioss/OpenCourant 的 Starter 与 Engine 完成。

当前发布版本为 **V2.0**。V1.0 到 V2.0 的测试、评审和缺陷闭环记录见[V2.0 发布说明](Version_V2.0/README.md)。

## 功能

- 导入或编辑节点、杆件，支持 TAS 几何 CSV 和 Gmsh 2.2 ASCII 线单元；
- 设置杆件 `E`、`A`、可选泊松比 `nu` 和节点坐标；
- 管理多个荷载工况，输入 `Fx/Fy` 或大小与方向角，设置 X/Y 向支座约束；
- 求解前检查模型、材料、荷载、约束、求解器配置及机构/刚度矩阵奇异风险；
- 生成 OpenRadioss Starter/Engine 输入，异步启动求解器，记录状态、耗时和输出；
- 解析 `.sty` 位移，计算杆件轴力，显示变形图和数据表，导出 `.tasres` 或 CSV。

## 快速开始

### 环境要求

- Windows 10/11 x64；
- CMake 3.16 或更高版本；
- Qt 5.14 或更高版本，需与编译器匹配；
- C++17 编译器；仓库脚本默认使用 Visual Studio 2022 和 Qt 5.14.2 MSVC2017 64-bit；
- FastCAE 模式的源码/预编译库，或只构建纯 Qt 模式；
- 求解时另行配置兼容 OpenRadioss 的 Starter、Engine。

### 构建纯 Qt 版

没有 FastCAE 环境时先使用纯 Qt 模式：

```powershell
git clone https://github.com/chuyu2356/Engineer-Software-Work.git
cd Engineer-Software-Work
scripts\build.cmd -NoFastCAE
```

`build.ps1` 默认假设 Qt 位于 `C:/Qt/Qt5.14.2/5.14.2/msvc2017_64`。Qt 安装在其他位置时显式指定：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build.ps1 `
  -NoFastCAE -QtPrefix D:/Qt/5.15.2/msvc2019_64
```

构建完成后：

```powershell
$env:PATH = "C:\Qt\Qt5.14.2\5.14.2\msvc2017_64\bin;$env:PATH"
scripts\run_dev.cmd -ProjectFile Models\sample_three_bar_truss_solved.tasproj
```

`sample_three_bar_truss_solved.tasproj` 已包含三杆桁架的位移和轴力，可直接查看结果页。新建分析时，从“工程”菜单创建工程，再依次完成模型、材料、荷载、约束和求解。

### 构建 FastCAE 版

已安装 FastCAE APPRadioss 源码与预编译库时：

```powershell
scripts\build.cmd -FastCAERoot E:\FastCAE\FITK_Apps\APPRadioss
```

也可以通过环境变量 `FASTCAE_ROOT` 指定源码目录。FastCAE 版需要 `FITKCore.lib/.dll`、`FITKAppFramework.lib/.dll`，运行时还需将 Qt 的 `bin` 目录加入 `PATH`。

### 运行测试

```powershell
$env:PATH = "C:\Qt\Qt5.14.2\5.14.2\msvc2017_64\bin;$env:PATH"
ctest --test-dir build -C Release --output-on-failure
```

当前主工程包含 12 个测试目标：

```text
MaterialTests               TASCoreTests
MaterialIntegrationTests    TASGuiTests
TASResultTests              TASModelTests
TASModelGuiTests            TASLoadMathTests
TASLoadTests                TASLoadGuiTests
TASSolverTests              TASQualityTests
```

真实求解器用例默认跳过。配置 Starter、Engine 后可单独运行：

```powershell
$env:TAS_OPENRADIOSS_STARTER = "E:\FastCAE\可执行程序\AppRadioss\OpenRadioss\exec\starter_win64.exe"
$env:TAS_OPENRADIOSS_ENGINE  = "E:\FastCAE\可执行程序\AppRadioss\OpenRadioss\exec\engine_win64.exe"
.\build\bin\Release\TASSolverTests.exe realSolverIfAvailable
```

## 求解设置

| 设置 | 默认值 | 说明 |
|---|---|---|
| 求解器 | `OpenRadioss` | 支持 OpenRadioss 及输入格式兼容的 OpenCourant |
| Starter | 自动探测 | `starter_win64.exe`，也可填写所在目录 |
| Engine | 与 Starter 同目录 | `engine_win64.exe` |
| 分析方式 | `dynamic-relaxation` | 显式动力松弛；`implicit-linear` 需要带 MUMPS 的求解器 |
| 单位体系 | `m-N-Pa` | 可选 `mm-N-MPa`，输入卡中同步声明质量、长度、时间单位 |
| 密度 | 自动取钢材值 | `m-N-Pa` 为 `7850 kg/m³`，`mm-N-MPa` 为 `7.85e-9 t/mm³` |
| 阻尼周期/总时长 | 自动估算 | 仅在动力松弛方式下使用 |
| 线程数/超时 | `1` / `300 s` | 用于求解进程启动和超时终止 |

求解器路径留空时，会从 `OPENRADIOSS_PATH`、`OPENCOURANT_PATH`、`FASTCAE_ROOT` 和 `PATH` 中查找。求解结束会在工作目录生成输入卡、`.sty`、`.tasres`、`solver_run.log` 和 `tas-YYYYMMDD.log`。

## 已验证版本

| 版本 | Git 标签 | 代码基线 | 自动测试 | 真实求解器 | 编译警告 |
|---|---|---|---|---|---:|
| V1.0 | `v1.0` | `c943906` | 12/12 | m-N-Pa、mm-N-MPa 均通过 | 6 |
| V2.0 | `v2.0` | `5409743`（修复提交 `f87f559`） | 12/12 | m-N-Pa、mm-N-MPa 均通过 | 0 |

V2.0 从空目录完成 108 个构建步骤，0 error、0 warning；12 个 CTest 目标全部通过。三杆三角桁架在两种单位体系下均与理论值比较，位移与轴力最大相对误差约 **0.012%**。

仓库中的标准算例由 OpenCourant 20261011 运行并保存原始结果；OpenRadioss 2025-03 Starter/Engine 也完成了同算例的两套单位回归。完整记录：

- [V1.0 正式测试报告](Documents/Tests/TAS_V1.0_正式测试报告.md)
- [V2.0 正式测试与回归报告](Documents/Tests/TAS_V2.0_正式测试报告.md)
- [V1.0 → V2.0 质量改进报告](Documents/Quality/TAS_V1.0_V2.0_质量改进报告.md)
- [三杆桁架标准算例](TestCases/Solver/standard_three_bar_truss/README.md)

## 使用流程

1. 打开已有工程，或新建一个 `.tasproj` 工程；
2. 在“模型管理”中导入 CSV/Gmsh 或手工编辑节点、杆件；
3. 在“材料与截面”中填写每根杆件的 `E`、`A`，按需设置泊松比；
4. 在“节点荷载”和“支座约束”中设置当前工况与边界条件；
5. 在“求解设置”中选择 Starter/Engine，检查输入并开始求解；
6. 在“结果”中查看节点位移、杆件轴力和变形图，导出 `.tasres` 或 CSV。

结果模块截图：[变形图](Documents/Images/成员6_结果展示_变形图.png)、[节点位移](Documents/Images/成员6_结果展示_节点位移.png)、[杆件轴力](Documents/Images/成员6_结果展示_杆件轴力.png)。

求解页面截图：[求解完成](Documents/Images/成员5_求解设置_求解完成.png)。

## 工程与结果格式

- 工程文件使用 JSON，扩展名 `.tasproj`。当前格式版本为 2，并兼容读取 v1；
- 旧工程没有 `nu` 时表示“未设置”，显式 `nu = 0` 会保留；求解卡中缺省泊松比按 0.3 写入；
- 有多个工况或自定义工况名时写 v2，仅默认单工况时继续写 v1；
- `.tasres` 是 UTF-8 JSON 结果文件，保存节点位移、杆件轴力和工程/求解器元信息；
- 位移沿用工程长度单位，轴力采用**受拉为正、受压为负**；
- CSV 导出包含节点位移与杆件轴力两节，可直接用 Excel 打开。

模型样例和格式说明见 [Models/README.md](Models/README.md)。

## 目录

```text
SourceCode/
├── Common/       工程数据、ProjectManager、格式 v1/v2
├── MainWindow/   主窗口、概览页、模块注册
├── App/          FastCAE FITKApplication 与模块安装器
├── Model/        CSV/Gmsh 导入、几何编辑、二维显示
├── Parameter/    材料/截面、可选 nu、独立编辑器
├── Load/         多工况荷载与支座约束
├── Solver/       OpenRadioss 输入、进程、结果解析、求解页
├── Result/       `.tasres`/CSV、结果表、变形图
├── Quality/      统一校验、结构秩检查、错误和日志
└── Tests/        主工程自动化测试

Models/           示例工程和几何文件
TestCases/        标准算例参考输入/输出
Documents/        需求、设计、测试、评审、缺陷与质量报告
DevelopmentRecord/ 工作记录和原始测试日志
Version_V1.0/     V1.0 发布说明
Version_V2.0/     V2.0 发布说明
scripts/          构建、运行、部署脚本
```

## 更多文档

- [需求分析](Documents/01_需求分析.md)
- [总体设计](Documents/03_总体设计说明书.md)
- [模型管理说明](Documents/04_模型管理模块设计与使用说明.md)
- [荷载与约束说明](Documents/05_荷载与约束模块设计与使用说明.md)
- [输入校验与日志设计](Documents/06_输入校验与日志基础设计.md)
- [测试用例清单](Documents/Tests/团队测试计划与用例清单.md)
- [缺陷清单](Documents/Defects/缺陷清单.md)
- [V1.0 项目级评审记录](Documents/Reviews/REV-02_20261224_TAS_V1.0项目级代码与集成评审.md)
- [V1.0 发布说明](Version_V1.0/README.md)

各成员的具体实现和原始证据保存在 [DevelopmentRecord](DevelopmentRecord/)。

## 已知限制

- 仓库不包含 FastCAE、OpenRadioss 或 OpenCourant 二进制，需要使用者自行安装并配置路径；
- 支持二维、线弹性、小变形、静力等效的桁架分析；不包含动力学、非线性、接触、优化等功能；
- Gmsh 导入只接受 2.2 ASCII 的两节点线单元，不做实体网格或高版本格式转换；
- 动力松弛结果是有限时间近似；隐式线性方式依赖求解器是否包含 MUMPS；
- 主工程界面以 Windows/Qt Widgets 为主，其他平台未验证；
- 本仓库是课程设计项目，目前未放置开源许可证文件；FastCAE、OpenRadioss/OpenCourant 及第三方组件遵循各自许可。

## 参与开发

从最新 `main` 创建独立分支，避免直接修改稳定分支：

```powershell
git switch -c feature/<成员>/<主题> origin/main
```

提交前至少完成项目构建和 `ctest`，涉及界面或求解流程时同时保存对应测试日志。模块注册集中在 `SourceCode/App/TASModuleInstaller.cpp`，工程文件字段变化必须同步更新 `TASProject`、测试和总体设计。

下一步可查看 [待办流程清单](Documents/02_待办流程清单.md) 和 [V2.0 发布说明](Version_V2.0/README.md)。
