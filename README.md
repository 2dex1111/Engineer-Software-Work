# 二维桁架结构受力分析软件（TAS）

> **Truss Analysis System**
> 工程软件工程与质量课程设计项目仓库
> 当前状态：D1 需求与仓库准备阶段（v0.1 草案，尚未进入代码开发）

## 项目目标

基于国产开源 CAE 集成平台 **FastCAE**，开发面向二维线弹性桁架结构的分析与质量保障软件，完成最小闭环：

`模型导入/建立 → 材料与截面参数 → 节点荷载与支座约束 → 输入校验 → 求解器调用 → 结果解析 → 结果显示/导出`

项目同时按课程要求落实：至少 5 项核心功能、至少 2 次正式技术评审、不少于 15 个测试用例、理论算例验证、组间交叉测试、缺陷清单与回归、V1.0/V2.0 两个版本及完整交付材料。

## 重要技术背景（务必先读）

- **用户已确认**：FastCAE 已安装并可正常打开；已有现成桁架求解器；使用 C++ 开发。
- **当前工作区已验证**：
  - FastCAE 的 C++ 开发环境已配置完成（Qt 5.14.2 MSVC2017 64-bit、VS2022、CMake），可构建并运行 `APPRadioss`；
  - 当前环境发现的求解器是 **OpenRadioss**，支持 `/TRUSS` 单元和 `/PROP/TYPE2 (TRUSS)`，已跑通最小平面桁架 starter/engine 测试；
  - 当前 FastCAE/AppRadioss 前端**不支持** Truss 属性与 `/TRUSS` 读写，因此若采用 OpenRadioss，需要在 TAS 中实现独立输入生成/结果解析，或扩展 FastCAE 的 Truss 数据/属性/适配器。
- **待确认**：课程所说的“现成桁架求解器”是否就是 OpenRadioss；其名称、路径、调用方式、输入输出格式必须以课程/老师提供的信息为准。

> 详细说明见 [需求分析](Documents/01_需求分析.md) 与参考资料。

## 文档索引

| 文档 | 说明 |
|---|---|
| [需求分析](Documents/01_需求分析.md) | 项目范围、功能/非功能需求、数据接口、质量和验收标准 |
| [待办流程清单](Documents/02_待办流程清单.md) | 成员1职责、D1～D7 计划、评审/测试/交付核对表和 Git 工作流 |
| [二维桁架课程设计_对话归纳与AI交接文档](Documents/References/二维桁架课程设计_对话归纳与AI交接文档.md) | 课程设计任务摘要与前期讨论记录（原始参考） |
| [FastCAE_开发环境交接](Documents/References/FastCAE_开发环境交接.md) | 当前 FastCAE 环境、构建验证与已知限制 |

## 目录结构

```text
TrussAnalysisSystem/
├── README.md
├── .gitignore
├── .gitattributes
├── Documents/                 # 需求/设计/评审/测试/会议记录/参考资料
│   ├── 01_需求分析.md
│   ├── 02_待办流程清单.md
│   ├── References/
│   ├── Reviews/
│   ├── Tests/
│   └── Meetings/
├── SourceCode/                # TAS 源代码（按模块组织）
│   ├── Common/
│   ├── MainWindow/
│   ├── Model/
│   ├── Parameter/
│   ├── Load/
│   ├── Solver/
│   └── Result/
├── Models/                    # 工程模型与标准算例
├── TestCases/                 # 测试输入/输出/用例记录
├── Version_V1.0/              # V1.0 交付材料/构建说明
├── Version_V2.0/              # V2.0 交付材料/构建说明
├── DevelopmentRecord/         # 开发过程记录
├── PPT/                       # 答辩 PPT
└── Video/                     # 演示视频
```

## Git 协作

- 远程仓库地址：`https://github.com/chuyu2356/Engineer-Software-Work.git`
- 当前状态：远程连接已完成，`main` 与 `develop` 已于 2026-12-21 首次推送（默认分支 `main`）；成员邀请/权限/分支保护等待办。
- 分支约定：
  - `main`：稳定基线/正式交付；
  - `develop`：日常集成；
  - `feature/<成员>/<主题>`：功能开发；
  - `bugfix/<缺陷编号>-<简述>`：缺陷修复。
- 提交信息建议使用：`feat(model): ...`、`fix(solver): ...`、`test(result): ...`、`docs(req): ...`。
- 不要把构建产物/个人 IDE 配置/大安装包提交到普通 Git；大文件使用 Releases、Git LFS 或按老师要求处理。

### 首次连接远程（成员1）

```powershell
cd E:\FastCAE\TrussAnalysisSystem
git remote add origin https://github.com/chuyu2356/Engineer-Software-Work.git
git push -u origin main
git push -u origin develop
```

### 成员克隆（远程连接完成后）

```powershell
git clone https://github.com/chuyu2356/Engineer-Software-Work.git
cd Engineer-Software-Work
git checkout develop
git checkout -b feature/<你的名字>/<任务名>
```

> `E:\FastCAE` 是 FastCAE 基础源码仓库，不是本课程项目仓库；本课程项目在本目录 `TrussAnalysisSystem` 中独立管理。

## 当前最重要的待办

1. **确认桁架求解器**：名称、版本、程序路径、调用方式、输入输出格式及最小样例；
2. 确认团队名单、分工、联系方式；
3. 完成远程仓库首次推送并邀请成员；
4. 获取/核对原始任务书、时间节点与提交要求；
5. 冻结单位体系、坐标/符号约定、标准算例参数和接口/数据格式；
6. 组织需求与总体设计评审（评审一）。

详见 [待办流程清单](Documents/02_待办流程清单.md)。

## 参考环境

- FastCAE 工作区：`E:\FastCAE`
- 新构建可运行目录：`E:\FastCAE\AppRadiossDev`
- 开发环境交接（Qt/VS/CMake/Tools、构建命令、限制）：见 [FastCAE_开发环境交接](Documents/References/FastCAE_开发环境交接.md)

---

*本仓库为课程设计用途；需求/设计等内容以评审确认后的版本为准。AI 辅助生成的内容必须经人工检查和验证。*
