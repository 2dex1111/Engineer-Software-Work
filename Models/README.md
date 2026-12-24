# Models

- `sample_three_bar_truss.tasproj`：成员1工程管理模块使用的示例工程文件（草案）。
  - 三节点、三杆平面三角桁架；
  - 左端节点1铰支（fixX、fixY），右端节点2滚动支座（仅 fixY）；
  - 顶部节点3承受竖向荷载 `Fy = -10000 N`；
  - 单位体系 `m-N-Pa`，`E = 200 GPa`、`A = 0.001 m²`；
  - 参数来自前期讨论草案，**不能视为已经冻结的标准算例**，需由团队设计评审确认。

该文件使用 TAS 工程文件 v1（JSON，扩展名 `.tasproj`），用于验证工程打开、保存和界面展示。成员4合入后 `TASProject::FormatVersion` 已升级为 2，读取兼容 v1；本样例仍可直接打开，只有存在自定义工况名或多工况时才写出 v2。

## 结果模块（成员6）相关样例

- `sample_three_bar_truss_solved.tasproj`：在上述三杆桁架基础上写入 `results` 字段（nodeResults / elementResults），数值来自节点法与位移法**手算理论解**，用于结果页演示与数值校核（答辩演示可直接打开）。
  - 轴力：杆1 `+3333.3 N`（拉）、杆2/杆3 `-6009.3 N`（压）；
  - 位移：节点2 `ux = 6.667e-5 m`；节点3 `ux = 3.333e-5 m`、`uy = -1.5243e-4 m`；最大合位移 `1.5603e-4 m`（节点3）。
- `sample_three_bar_truss_result.tasres`：独立结果文件（格式 `TAS-Result` v1），演示“求解结果 → 导入结果页 → 显示/导出”的交接流程；可用结果页“导入结果文件...”载入到 `sample_three_bar_truss.tasproj`。

理论解推导与校核记录见 `DevelopmentRecord/成员6_工作记录.md` §4 与 `Documents/Tests/成员6_结果模块测试记录.md` §4。

## 模型管理用的两个模型（张德雪，成员2）

- `truss_simple.tasproj`：五节点双斜杆平面桁架，下面 3 个节点在 y=0、上面 2 个在 y=1.5，一共 7 根杆。它是模型管理的基准工程，单位 `m-N-Pa`。**E、A 都是 0，只有几何；要到成员3的“材料与截面”里填了才能算。**
- `truss_simple.tasmodel.csv`：同一个模型的几何 CSV，分 `[NODES]` 和 `[ELEMENTS]` 两段，只有节点坐标和连接关系。
- `truss_simple.msh`：同一个模型的 Gmsh 2.2 ASCII 版本，5 个节点、7 个 type 1 的两节点线单元。拿它和上面的 CSV 对照，看两种文件进来后是不是同一个模型。
- `truss_cantilever.tasmodel.csv`：六节点、九杆的悬臂矩形桁架，形状和基准模型不同，用来试别的模型能不能正常导入、显示。

CSV 和 Gmsh 都只读几何，E、A 进来自动是 0。怎样替换旧模型、怎么编辑、文件格式具体是什么，写在 `Documents/04_模型管理模块设计与使用说明.md` 里。

## 荷载与约束（成员4）和工程格式 v2

- 现有 `.tasproj` 样例均为 v1，仍可被当前程序读取；成员4的 `TASProject` 写入规则为：
  - 只有默认单工况（`activeLoadCaseName = "默认工况"` 且 `inactiveLoadCases` 为空）时，仍写 `version = 1`，旧版程序可读；
  - 存在自定义工况名或多工况时，写 `version = 2`，新增顶层 `activeLoadCaseName`、`inactiveLoadCases`，当前工况荷载仍存于 `loads`；
  - 读取 v1 时，顶层 `loads` 自动迁移为当前工况，其余工况为空；
- 支座约束由所有工况共享；同一工况同一节点只允许一条合力，同一节点只允许一条约束；
- 在“节点荷载”页面可新建/切换/重命名/删除工况，并输入 Fx/Fy 或大小/方向角；在“支座约束”页面选择铰支座/滚动支座预设；
- 当前 `TASLoad*Tests` 覆盖荷载/工况/约束操作、刚体约束检查、v1/v2 持久化与 GUI 操作；2026-12-23 合并后 FastCAE 模式 CTest 8/8 通过；
- 详细说明见 `Documents/05_荷载与约束模块设计与使用说明.md`；该模块不包含求解器输入生成和完整刚度矩阵奇异性检查，需成员5/成员7继续接入。
