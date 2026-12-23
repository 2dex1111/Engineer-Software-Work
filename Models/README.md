# Models

- `sample_three_bar_truss.tasproj`：成员1工程管理模块使用的示例工程文件（草案）。
  - 三节点、三杆平面三角桁架；
  - 左端节点1铰支（fixX、fixY），右端节点2滚动支座（仅 fixY）；
  - 顶部节点3承受竖向荷载 `Fy = -10000 N`；
  - 单位体系 `m-N-Pa`，`E = 200 GPa`、`A = 0.001 m²`；
  - 参数来自前期讨论草案，**不能视为已经冻结的标准算例**，需由团队设计评审确认。

该文件使用 TAS 工程文件 v1（JSON，扩展名 `.tasproj`），用于验证工程打开、保存和界面展示。

## 结果模块（成员6）相关样例

- `sample_three_bar_truss_solved.tasproj`：在上述三杆桁架基础上写入 `results` 字段（nodeResults / elementResults），数值来自节点法与位移法**手算理论解**，用于结果页演示与数值校核（答辩演示可直接打开）。
  - 轴力：杆1 `+3333.3 N`（拉）、杆2/杆3 `-6009.3 N`（压）；
  - 位移：节点2 `ux = 6.667e-5 m`；节点3 `ux = 3.333e-5 m`、`uy = -1.5243e-4 m`；最大合位移 `1.5603e-4 m`（节点3）。
- `sample_three_bar_truss_result.tasres`：独立结果文件（格式 `TAS-Result` v1），演示“求解结果 → 导入结果页 → 显示/导出”的交接流程；可用结果页“导入结果文件...”载入到 `sample_three_bar_truss.tasproj`。

理论解推导与校核记录见 `DevelopmentRecord/成员6_工作记录.md` §4 与 `Documents/Tests/成员6_结果模块测试记录.md` §4。
