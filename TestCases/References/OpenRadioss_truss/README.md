# OpenRadioss truss 参考输入（成员1环境验证记录）

本目录保存的是此前在 FastCAE 工作区的 OpenRadioss 求解器上做过的 **truss 接受性验证输入**，用于给成员5的求解器适配层和团队测试提供参考，**不是 TAS 软件生成的输入，也不代表已完成带载荷/约束的工程算例**。

- `truss_0000.rad`：Starter 输入（3 节点、3 个 `/TRUSS` 杆件、`/PROP/TYPE2 (TRUSS)`、`/MAT/LAW1 (ELAST)`，节点在 z=0 平面）。
- `truss_0001.rad`：Engine 输入（`/RUN/TRUSS2D/1`，Tstop=0.0001 s，最小输出控制）。
- 原验证环境：`E:\FastCAE\可执行程序\AppRadioss\OpenRadioss`（starter/engine；构建日期 2025-03-18，CommitID `8ab5ac0f...`）。
- 原验证结果：starter NORMAL TERMINATION（0 error/0 warning，日志出现 `3D TRUSS ELEMENTS`），engine 完成 2 个 cycle、NORMAL TERMINATION。该算例没有节点荷载和边界条件。
- 使用前需设置 OpenRadioss 的 `RAD_CFG_PATH`、`RAD_H3D_PATH`、`OMP_STACKSIZE` 及 PATH 中的 `hm_reader`、`h3d`、`intelOneAPI_runtime` 路径；运行命令：
  ```
  starter_win64.exe -i truss_0000.rad -nt 1
  engine_win64.exe -i truss_0001.rad -nt 1
  ```

成员5请基于此参考确认并实现 TAS 的正式求解器输入模板、单位、荷载/约束与轴力结果解析；不要直接把本目录当作 TAS 的最终标准算例。
