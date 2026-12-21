# FastCAE / APPRadioss 项目交接文档

> 生成时间：2026-12-21（本机时间）
> 用途：让后续 AI 或开发者快速理解本项目做过什么、当前可用环境在哪、结论是什么、还有哪些坑。
> 工作区：`E:\FastCAE`

## 0. 一句话结论

- 已将 `https://atomgit.com/fastcaecodebase/FastCAECodeBase` 克隆到 `E:\FastCAE`（master，HEAD `49de9af`），含全部 165 个子模块。
- 已将 `可执行程序/AppRadioss-v1.6.7z` 解压并配置为可运行的 `AppRadioss` 预编译程序。
- 已完成 C++ 开发环境配置：Qt 5.14.2 MSVC2017 64-bit + VS2022 + CMake，**成功编译出新的 APPRadioss.exe（48 个 DLL）**，并单独部署为 `E:\FastCAE\AppRadiossDev`。
- OpenRadioss 求解器支持二维桁架：已用 `/TRUSS` + `/PROP/TYPE2` 的 3 杆平面桁架模型跑通 starter/engine（NORMAL TERMINATION）。
- **FastCAE/AppRadioss 的 GUI 和数据层目前没有 Truss 属性/单元支持**：只能读/写 `/BEAM`（1D 线单元映射为 Beam），没有 `/PROP/TYPE2` 属性类、没有 `/TRUSS` 单元读写适配器。要端到端在 FastCAE 里做二维桁架，需要二次开发扩展，或手工准备 `.rad` 文件交给 OpenRadioss 求解。
- 当前实际可用求解器只有 OpenRadioss（及 gmsh 网格工具）；没有其他已部署的结构/CFD 求解器。

---

## 1. 用户的对话脉络与最终需求

1. 用户要求将 AtomGit 仓库 `fastcaecodebase/FastCAECodeBase` 安装到工作区。
2. 用户要求开始解压配置 `可执行程序/AppRadioss-v1.6.7z`。
3. 用户要求测试是否能直接使用及二次开发。
4. 用户要求继续配置完整 C++ 开发环境，并在结束后回答：
   - FastCAE 现有环境能否支持二维桁架计算；
   - 有哪些可用求解器；
   - 有哪些二次开发接口。

本文件就是上述工作的交接记录。

---

## 2. 当前环境速查

| 项目 | 路径 / 说明 |
|---|---|
| 工作区 | `E:\FastCAE` |
| 源码仓库 | AtomGit `fastcaecodebase/FastCAECodeBase`，master，HEAD `49de9af` |
| Git | `E:\git\cmd\git.exe`（用户后来安装；注意 Git 可能在 PATH 中显示为 `E:\Git\cmd\git.exe`） |
| 原预编译运行目录 | `E:\FastCAE\可执行程序\AppRadioss`（AppRadioss v1.6 解压结果） |
| 原始运行包 | `E:\FastCAE\可执行程序\AppRadioss-v1.6.7z`（Git LFS，约 272 MB，保留） |
| 新构建运行目录 | `E:\FastCAE\AppRadiossDev`（= 原运行目录拷贝 + 新编译 exe/DLL 覆盖） |
| 新构建输出 | `E:\FastCAE\FITK_Apps\APPRadioss\output\bin` |
| C++ 构建目录 | `E:\FastCAE\APPRadiossBuild`（CMake VS2022 解决方案、日志、脚本） |
| Qt | `C:\Qt\Qt5.14.2\5.14.2\msvc2017_64`（Qt 5.14.2，MSVC2017 64-bit） |
| Visual Studio | VS2022 Community，安装于 `D:\Microsoft Visual Studio\download`；MSVC 19.44 |
| CMake | `C:\mingw64\bin\cmake.exe`（4.4.4） |
| 第三方库 Tools | `E:\FastCAE\FITK_Apps\APPFlow\Tools`（较新 Tools 提交 `e6c3ad2`；`Win64` 已解压，约 7.53 GB） |
| 应用工作目录 | `E:\FastCAE\AppRadiossWork`（`IGAAPP.ini` 中 WorkingDir） |
| DSH 自带 Python | `C:\Users\57574\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe` |

> 注意：本机 Qt 是通过 Qt 官方在线仓库归档手动下载、校验后解压安装的，没有使用官方在线安装器。
> aqtinstall 并发下载曾出现 checksum 错误；如果重新安装，建议直接用官方归档或可靠镜像逐个下载。
> `AppRadiossWork\devtools` 中保留了 aqtinstall 及 Qt 下载缓存，可删。

---

## 3. 仓库克隆与子模块状态

### 3.1 克隆结果

- 主仓库：`master`，HEAD `49de9af`（提交说明“更新索引”）。
- 递归子模块总数：**165**（顶层 50 个）。
  - 已确认所有子模块工作区有文件（0 个空索引、0 个缺失）。
- `可执行程序/AppRadioss-v1.6.7z` 的 Git LFS 内容已实际下载（285,373,493 字节）。
- 仓库及子模块总计约 20 GB（后续又增加 Tools 解压、Qt 安装、构建目录、开发部署等）。

### 3.2 子模块特殊情况（后续 AI 不要重新踩坑）

1. 顶层 3 个应用的 `Tools` 子模块记录的旧提交在远端已不存在：
   - `FITK_Apps/APPFlow/Tools`：记录 `be846f84`，实际检出 `e6c3ad2`
   - `FITK_Apps/APPGeomOCC/Tools`：记录 `be846f84`，实际检出 `e6c3ad2`
   - `FITK_Apps/AppFlowPHengLEI/Tools`：记录 `53c58841`，实际检出 `e6c3ad2`
   - 原因为 Tools 仓库历史变化，旧提交不可达；改用当前 master。
   因此 `git status` 会显示 `APPFlow`、`APPGeomOCC`、`AppFlowPHengLEI` 为 modified content（`m`）。
2. 部分子模块克隆后对象已下载但工作区未检出（索引为空），已逐一 `git reset --hard HEAD` 补齐。
3. APPRadioss 自己的 `.gitmodules` 没有 `FITKServerFramework`，但 `FITK_Kernel/CMakeLists.txt` 引用了它；公开 AtomGit/GitHub 均未找到其源码。
4. 不要执行根目录的 `InitSubmodules.bat` / `add_gitmodules.bat`：它们会 `pause` 并对子模块 `git pull`/`git checkout master`，可能改写当前子模块状态。
5. 当前 APPRadioss 源码有本地构建补丁（见第 5 节），`git -C E:\FastCAE\FITK_Apps\APPRadioss diff --stat` 应只有：
   - `CMakeLists.txt`
   - `FITK_Kernel/CMakeLists.txt`

### 3.3 根仓库当前状态概览

- 未提交任何 commit。
- 根目录新增未跟踪目录/文件：
  - `APPRadiossBuild/`（CMake 构建目录）
  - `AppRadiossDev/`（新构建部署）
  - `AppRadiossWork/`（工作/测试/截图目录）
  - `可执行程序/AppRadioss/`（解压出的旧预编译程序）
  - `可执行程序/使用说明.txt`（从 AppRadioss 7z 解压出来的原始说明：“双击 AppRadioss.exe”）
- `FITK_Apps/APPFlow/Tools/Win64/` 是从 Tools 仓库 LFS 的 `Win64.zip` 解出的未跟踪目录。
- 由于上面的 Tools 子模块提交差异，`git status` 可能显示若干应用子模块 modified content；不要盲目 `git submodule update`。

---

## 4. AppRadioss 预编译运行环境

### 4.1 解压与配置

- 解压命令（Windows 自带 bsdtar）：
  ```
  tar.exe -xf E:\FastCAE\可执行程序\AppRadioss-v1.6.7z -C E:\FastCAE\可执行程序
  ```
- 解压结果约 1.33 GB。
- 修改 `E:\FastCAE\可执行程序\AppRadioss\IGAAPP.ini`：
  - `WorkingDir=E:/FastCAE/AppRadiossWork`（原值是别人机器上的旧路径）。
  - 该文件由程序 QSettings 读写，退出时可能重写，保持该 WorkingDir 即可。

### 4.2 MS-MPI 运行时补充（关键！）

原解压包缺少 `msmpi.dll`，运行 `AppRadioss.exe` 会以退出码 `0xC0000135`（DLL 找不到）立刻退出，退出码为空/无日志。
依赖链已确认：
`AppRadioss.exe → FITKRenderWindowVTK.dll → vtkFiltersExtraction-9.4.dll → msmpi.dll`

解决办法：
- 从 conda-forge `msmpi 10.1.2` 的 win-64 包（构建 `h3502643_2`）中取 **x64** 版本：
  - `msmpi.dll`（1,631,000 字节，PE machine `0x8664`）
  - `msmpires.dll`（443,160 字节）
- 复制到 `E:\FastCAE\可执行程序\AppRadioss\`。
- 复制时曾误用 x86 版本导致 `0xC000007B`；必须使用 x64 版本。
- 相关许可已放在 `AppRadioss\licenses\MS-MPI\`：
  - `MicrosoftMPI-Redistributable-EULA.rtf`
  - `MSMPI-SDK-EULA.rtf` 等
- 说明文件：`AppRadioss\MS-MPI_RUNTIME.txt`。
- 注意：本机没有安装 MS-MPI 系统运行时，是把 DLL 放在程序同目录解决加载的；如果重新部署 AppRadioss，必须一并复制这两个 x64 DLL。

### 4.3 旧预编译包已验证

- 主窗口正常启动（标题 `FastCAE-OpenRadioss`）。
- OpenRadioss：
  - `starter_win64.exe -version`：退出 0；构建日期 `Mar 18 2025`，提交 `8ab5ac0fc0f9cdaf7683808ff4821640f7943617`
  - `engine_win64.exe -version`：退出 0
- gmsh：`4.5.4`，可生成网格。
- Python 控制台可用（PythonQt）。但**旧 v1.6 预编译包没有 `PythonInterface*.dll`**，因此没有新版源码中的 FastCAE 专用 Python 类。这一点已被实际测试：`from PythonQt.Global import Files` 报错。
- 该旧包里有 `FastCAERadiossServer.exe`、`FITKServerFramework.dll` 等预编译文件。

---

## 5. C++ 开发环境配置与构建

### 5.1 工具链安装/准备

- Qt 5.14.2 MSVC2017 64-bit 安装到 `C:\Qt\Qt5.14.2\5.14.2\msvc2017_64`。
  - 使用的归档：qtbase、qttools、qtsvg、qtdeclarative、qtmultimedia、qtxmlpatterns、qtimageformats、qt 元归档。
  - 校验和来自 Qt 官方 `.sha256`；全部 SHA-256 校验通过后解压。
- Tools 解压：
  - 源：`E:\FastCAE\FITK_Apps\APPFlow\Tools\Win64.zip`（Tools 仓库新版本 `e6c3ad2`，含 `cmake` 配置和 `SogouWorkflow`、`QCefView`、`OpenCV` 等较新依赖）。
  - 目标：`E:\FastCAE\FITK_Apps\APPFlow\Tools\Win64`，解压约 7.53 GB，约 23 个顶层条目。
- CMake 配置使用：
  ```
  cmake -S E:/FastCAE/FITK_Apps/APPRadioss -B E:/FastCAE/APPRadiossBuild ^
    -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_PREFIX_PATH=C:/Qt/Qt5.14.2/5.14.2/msvc2017_64 ^
    -DTOOLS_DIR=E:/FastCAE/FITK_Apps/APPFlow/Tools
  ```

> 说明：`APPRadioss/Tools` 自身指向旧提交 `0f315e7`，其中没有 `cmake` 配置目录，但 APPRadioss 当前根 CMakeLists 需要 `${TOOLS_DIR}/cmake/VTKConfig.cmake` 及 `SogouWorkflowConfig.cmake`。因此构建时把 `TOOLS_DIR` 指向较新的 `APPFlow/Tools`。这是有意为之。

### 5.2 构建过程中发现的问题与修复

1. **FITKServerFramework 缺失**
   - `FITK_Kernel/CMakeLists.txt` 第 5 行 `add_subdirectory(FITKServerFramework)` 导致配置失败：目录不存在。
   - 只存在于预编译运行包的 `FITKServerFramework.dll/.lib/.exp` 中，无头文件/源码。
   - 修改：
     - `FITK_Kernel/CMakeLists.txt`：仅当 `${CMAKE_CURRENT_SOURCE_DIR}/FITKServerFramework/CMakeLists.txt` 存在时才 `add_subdirectory`。
     - 根 `CMakeLists.txt`：仅当 `FITK_Kernel/FITKServerFramework/CMakeLists.txt` 存在时才加入 `FastCAERadiossServer`。
   - 结果：`FastCAERadiossServer` 目标不构建；APPRadioss 客户端可正常构建。

2. **旧组件没有 CMakeLists**
   - `FITKAbaqusData`、`FITKAbaqusIOINP`、`FITKAbaqusRadiossDataMapper`、`FITKNastranBDFIO` 的源码目录没有 CMakeLists/build 文件，只有预编译 `lib/`、`libd/`。
   - 它们被 AppRadioss/OperatorsModel 的 `link_fitk_library` 引用。
   - 处理：把各组件 `lib/` 下的 Release `.lib/.dll` 复制到 `E:\FastCAE\FITK_Apps\APPRadioss\output\bin`；CMakeLists 保持上游注释状态（曾临时启用过，后已 `git checkout -- FITK_Component/CMakeLists.txt` 还原）。
   - 同样，`FITKInterfaceStructural` 没有 CMakeLists，使用它自己 `lib/` 下的预编译 DLL/LIB。
   - 注意：`FITK_Component/CMakeLists.txt` 中这些组件的 add_subdirectory 仍是注释状态，这是当前可成功构建的状态。

3. **CMake 前向依赖未声明**
   - 各 CMakeLists 的 `link_fitk_library` 宏只在目标已存在时 `add_dependencies`；而根 CMakeLists 先 add AppRadioss 等子目录、后 add Kernel，导致首次 `cmake --build` 时 AppRadioss、GUIFrame、FITKInterfaceMesh、FITKGmshExeDriver 等出现 `LNK1181: 无法打开输入文件 *.lib`。
   - 处理：**重复执行 `cmake --build ... --config Release --parallel 8` 直到成功**。第二次构建即完成全部链接。
   - 已写自动重试脚本：`E:\FastCAE\APPRadiossBuild\build_release.cmd`（会在构建前重新复制旧组件预编译库）。

4. **DLL 混用导致启动失败（0xC0000139）**
   - 新构建与预编译运行目录混用时，最初 `AppRadiossDev` 启动报 `0xC0000139`（ENTRYPOINT_NOT_FOUND）。
   - 原因：旧预编译 `FITKInterfaceStructural.dll` 需要旧版 `FITKCore/FITKInterfaceModel` 的导出符号；而新构建的 `FITKCore/FITKInterfaceModel` 导出的符号集合已变化；同时较新的预编译 `FITKAbaqusData/IOINP` 又需要较新的 `FITKInterfaceStructural` 导出。
   - 解决：在 `APPRadioss/output/bin` 和 `AppRadiossDev` 中使用 `FITK_Interface/FITKInterfaceStructural/lib/FITKInterfaceStructural.dll`（仓库版本，1,053,184 字节，比旧运行包的 1,022,976 字节新），导入扫描后可达导出缺口为 0 个，新程序可启动。
   - 如果将来更换/重编 APPRadioss 相关库，注意保持这组接口版本一致。
   - 另一个教训：旧运行包中预编译的 `FITKServerFramework.dll` 可能和新建 `FITKCore` 符号不兼容；新程序不加载它，不要强行替换进来。

### 5.3 构建结果

- Release 目标全部构建成功，输出 `E:\FastCAE\FITK_Apps\APPRadioss\output\bin`：
  - `AppRadioss.exe`（约 390 KB）
  - `SimpleHttpClient.exe`
  - 48 个 DLL（含 `PythonInterfaceGlobal.dll`、`PythonInterfaceProperties.dll`、`PythonInterfaceSolution.dll`、`FITKHttpPythonDriver.dll`、`FITKAIAssistant.dll` 等）
  - 相应 `.lib/.exp`
- `FastCAERadiossServer.exe` 未重新构建；运行目录中的旧副本仍来自预编译运行包。
- 新构建部署：`E:\FastCAE\AppRadiossDev`（先复制旧运行目录，再覆盖 `output/bin` 中的新 exe/DLL；之后补入了 `python.exe/pythonw.exe` 到运行目录以缓解 AI 助手找不到 Python 的问题）。
- 新构建验证：
  - `E:\FastCAE\AppRadiossDev\AppRadioss.exe` 能正常显示主窗口（标题 `FastCAE-OpenRadioss`，右侧有 AI Assistant 停靠窗口）。
  - Python 控制台能执行 Python/Qt 代码；已成功执行 `from PythonQt import QtCore` 并写文件。
  - Python 控制台启动历史中可见 FastCAE 专用类导入行：
    - `from PythonQt.Connection import RigidBody`
    - `from PythonQt.RWall import RWallCylinder / RWallPlane`
    - `from PythonQt.AI import AI_Solution`
    - `from PythonQt.Solve import SolverSetting / ResultRequest`
    - `from PythonQt import *`
  - AI Assistant 停靠窗口仍提示缺少 `FastCAEAssistantPy\FastCAEAssistant.py`（助手脚本不在当前公开仓库）；需要外部补该脚本才能完整使用 AI 助手。
  - 旧包和新包都保留了 `.rad` 求解器运行文件；新构建没有重新编译 `FastCAERadiossServer.exe`。

### 5.4 相关文件

- 开发环境说明：`E:\FastCAE\APPRadiossBuild\README_DEV.md`
- 可重复构建脚本：`E:\FastCAE\APPRadiossBuild\build_release.cmd`
- 新构建运行：`E:\FastCAE\AppRadiossDev\AppRadioss.exe`
- 旧预编译运行：`E:\FastCAE\可执行程序\AppRadioss\AppRadioss.exe`

---

## 6. 已完成的测试与证据

### 6.1 主程序与工具

- 旧预编译 AppRadioss UI：`E:\FastCAE\AppRadiossWork\AppRadioss_UI.png`
- 旧预编译 Python 控制台（PythonQt 可用，但没有 FastCAE 专用类）：`AppRadiossWork\AppRadioss_PythonConsole.png`
- 新构建 UI：`AppRadiossWork\AppRadiossDev_UI.png`
- 新构建 Python 控制台执行结果：`AppRadiossWork\AppRadiossDev_PythonConsole.png`
- 新构建 Python API 启动导入历史：`AppRadiossWork\AppRadiossDev_PythonAPI_History.png`
- gmsh 测试：
  - 输入：`AppRadiossWork\gmsh_test\square.geo`
  - 输出：`AppRadiossWork\gmsh_test\square.msh`
  - 结果：142 个节点，286 个单元，成功。

### 6.2 OpenRadioss 版本测试

在 `E:\FastCAE\可执行程序\AppRadioss\OpenRadioss\exec` 下：
- `starter_win64.exe -version`：退出 0，构建日期 `Mar 18 2025`，CommitID `8ab5ac0fc0f9cdaf7683808ff4821640f7943617`
- `engine_win64.exe -version`：退出 0
- `gmsh.exe --version`：`4.5.4`
- `anim_to_vtk_win64.exe`：能启动（无输入文件时返回预期错误）。

### 6.3 二维桁架求解器验证（重要）

目录：`E:\FastCAE\AppRadiossWork\truss_test`

- `truss_0000.rad`（Starter）：
  - 3 个节点在 z=0 平面
  - 3 个 `/TRUSS` 单元组成三角形
  - `/PROP/TYPE2/1`（TRUSS）属性，`/MAT/LAW1/1`（ELAST）材料
  - 使用 `starter_win64.exe -i truss_0000.rad -nt 1`
  - 结果：**NORMAL TERMINATION**，0 errors，0 warnings；列出 `3D TRUSS ELEMENTS`
- `truss_0001.rad`（Engine）：
  - `/RUN/TRUSS2D/1` + Tstop `0.0001`
  - `engine_win64.exe -i truss_0001.rad -nt 1`
  - 结果：**NORMAL TERMINATION**，共 2 个 cycle
- 说明：该算例没有边界条件和载荷，是求解器接受性验证，不是工程计算验证。
- 运行环境变量（与源码/runscript 一致）：
  ```
  RAD_CFG_PATH=<OpenRadioss>\hm_cfg_files
  RAD_H3D_PATH=<OpenRadioss>\extlib\h3d\lib\win64
  OMP_STACKSIZE=400m
  PATH=<OpenRadioss>\extlib\hm_reader\win64;<OpenRadioss>\extlib\h3d\lib\win64;<OpenRadioss>\extlib\intelOneAPI_runtime\win64;%PATH%
  ```
- 输入经验：
  - Starter 必须以 `#RADIOSS STARTER` 开头，后面必须有 `/BEGIN` 块（run name、版本行、两组单位行），否则报 `INPUT FORMAT ... NOT SUPPORTED` / mandatory first card missing。
  - `/PART` 和 `/TRUSS` 的数据行按 RADIOSS 固定 10 字符列宽格式更可靠（例如 `%10d%10d`）。
  - `/TRUSS` 的节点拓扑在 Starter 日志里会被显示为 `3D TRUSS ELEMENTS`；平面桁架通过 z=0 与面外约束实现。

---

## 7. 二维桁架计算结论

### 7.1 求解器侧：支持

- OpenRadioss 官方参考文档：
  - `/TRUSS`：一维 truss 单元，只承受轴向载荷，配合 `/PROP/TYPE2 (TRUSS)`。
  - `/MAT/LAW1 (ELAST)`：文档明确可用于 truss、beam (type 3 only)、shell、solid 单元。
  - 官方“Implicit Features and Compatibility”文档将 `/TRUSS` + `/PROP/TYPE2 (TRUSS)` 列入隐式分析支持的元素类型，因此二维桁架静态/隐式分析在求解器能力范围内。
  - 文档链接：
    - https://help.altair.com/2026/hwsolvers/rad/topics/solvers/rad/truss_starter_r.htm
    - https://help.altair.com/2026/hwsolvers/rad/topics/solvers/rad/prop_type2_truss_starter_r.htm
    - https://help.altair.com/2026/hwsolvers/rad/topics/solvers/rad/implicit_features_compatibility_intro_c.htm
- 已用 OpenRadioss 2025-03 版二进制实际跑通 starter + engine 的平面 truss 模型。
- 本机可用的二元桁架求解路径：手工准备 `.rad` 输入文件，调用 `starter_win64.exe` + `engine_win64.exe`；或用 OpenRadioss 隐式分析卡片做静态分析（本次未建立 loaded implicit 算例，仅验证了元素/求解器接受性）。

### 7.2 FastCAE/AppRadioss 前端：不能直接端到端做桁架

- `FITKRadiossData` 属性类只有：`Beam`、`BeamSPR`、`Shell`、`SandwichShell`、`Solid`、`SPH`（`FITKPropAbstract.hpp` 的 `RadPropType` 枚举）。**没有 Truss 属性类，也没有 `/PROP/TYPE2` 适配器**。
- `FITKRadiossRadIO` 中：
  - 单元适配器注册：`/BEAM`（Beams and Trusses 注释，但读写的都是 Line2 → BEAM）、`/SPRING`、`/SHELL`、`/SH3N`、`/BRICK`、`/TETRA10`、`/TETRA4`、`/PART`、`/SPHCEL`
  - 读单元时只识别 `/SPRING`、`/SHELL`、`/SH3N`、`/BRICK`、`/TETRA10`、`/TETRA4`、`/BEAM`、`/SPHCEL`，**不识别 `/TRUSS`**
  - 属性适配器：`/PROP/TYPE1`（Shell）、`/PROP/TYPE11`（SandwichShell）、`/PROP/TYPE13` + `/PROP/BEAM`（Beam）、`/PROP/SPR_BEAM` + `/PROP/TYPE13`（BeamSPR）、`/PROP/TYPE14`（Solid）、`/PROP/TYPE34`（SPH）；**没有 `/PROP/TYPE2`**
  - 另外注意：Beam 与 BeamSPR 适配器都注册了 `/PROP/TYPE13`，并且 Beam 头文件里写的 keyword 是 `/PROP/TYPE3` 但适配器注册的是 `/PROP/BEAM`/`TYPE13`，这是上游源码里的不一致；扩展 Truss 时需要注意避免注册冲突。
- Gmsh 导入器支持 `Line2/Line3` 线单元，因此能把一维网格导入 FastCAE，但只能赋 Beam 属性，没有纯 Truss 属性。
- 结果请求支持 `/ANIM/TRUSS/FORC`，GUI 中有 “Truss FORC” 复选项，说明后处理/结果请求部分支持桁架。
- 结论：**FastCAE/AppRadioss GUI 里无法直接建立完整二维桁架模型**，必须：
  1. 手工写 `.rad` 输入文件；
  2. 或给 FastCAE 开发 Truss 支持：
     - `FITKPropTruss`（或类似）属性类，字段一般包括 Area、Gapini；
     - `/PROP/TYPE2 (TRUSS)` 属性适配器；
     - `/TRUSS` 单元读取/写出适配器（可复用 `FITKElementLine`/Line2）；
     - Part 元素类型映射与导出关键字；
     - GUI 属性对话框（材料/属性树）和 Python 注册包装器；
     - 测试导入/导出并与 OpenRadioss 验证。

---

## 8. 可用求解器

当前环境中实际可执行/可用的：

1. **OpenRadioss**
   - `starter_win64.exe`（约 48 MB）
   - `engine_win64.exe`（约 126 MB）
   - 另有：
     - `starter_win64_sp.exe`
     - `engine_win64_sp.exe`
     - `engine_win64_impi.exe`
     - `engine_win64_impi_sp.exe`
   - 支持显式分析；官方文档显示隐式分析支持 truss 等元素。
   - 版本构建：2025-03-18，CommitID `8ab5ac0fc0f9cdaf7683808ff4821640f7943617`
2. **gmsh 4.5.4**
   - 网格生成器，不是结构求解器。
3. **结果转换/辅助程序**
   - `anim_to_vtk_win64.exe`
   - `th_to_csv_win64.exe`
   - `FastCAERadiossServer.exe`（旧预编译，仅原运行包；新构建没有重新编译）
   - `SimpleHttpClient.exe`（新构建有编译）
4. **没有其他求解器**
   - 当前环境没有 Abaqus、CalculiX、ANSYS、Code_Aster、OpenFOAM 已部署安装。
   - FastCAE 源码树里有 `APPFlow`（OpenFOAM 集成）、`APPCFDPost`、`APPGeomOCC` 等其他应用源码，但仅 APPRadioss 被构建部署，其他应用未构建/未部署。
   - FastCAE 本身是集成平台/前处理框架，不是求解器。

---

## 9. 二次开发接口

### 9.1 C++ / FITK 框架接口（可用）

- FITK 框架源码和二进制库：
  - 头文件在 `E:\FastCAE\FITK_Apps\APPRadioss\...` 及各子模块
  - 编译产物在 `APPRadioss\output\bin`（`.dll/.lib/.exp`）
  - 模块：`FITKCore`、`FITKAppFramework`、`FITKAdaptor`、`FITKPython`、`FITKInterface*`、`FITKComponent/*`、GUI 与 Operator 框架等
- 现在可用 CMake + VS2022 编译新的 APPRadioss/模块（见 `README_DEV.md`）。
- 常见扩展方式：
  - 新增 CMake 子项目/库并加入根 `CMakeLists.txt`
  - 新增 `FITKPropAbstract` 派生类及 RadIO 适配器（如 Truss）
  - 新增 `FITKModelEnum::FITKEleType` 单元类型/适配器
  - 新增 GUI 对话框、操作器、树控件
  - 新应用可基于 `FITKApplication`/`FITKAbstractMainwindowGenerator` 等框架入口
- 插件机制：`IGAAPP.ini` 的 `[General] Plugins=`；主程序 `AppRadioss/main.cpp` 设置了 plugin key `RadiossAppPlugin`；具体插件规范见 `Document\开发文档` 的 PDF。
- 开发文档目录：`E:\FastCAE\Document\开发文档`，其中 PDF 包括：
  - `1_...基础...开发与使用说明书.pdf`
  - `3_应用软件开发说明书.pdf`
  - `6_插件系统开发与使用说明.pdf`
  - 等（文件名含中文，可直接列目录）。

### 9.2 Python 接口（新构建可用）

- 新构建 `AppRadiossDev` 已包含 `PythonInterfaceGlobal/Properties/Solution.dll`，`PythonRegister.cpp` 在启动时注册了 FastCAE 类。
- 已实测 Python 控制台可以执行 Python/Qt 脚本（`from PythonQt import QtCore` 成功写文件）。
- 控制台启动历史显示 FastCAE 类导入行（`PythonQt.Connection`、`PythonQt.RWall`、`PythonQt.AI`、`PythonQt.Solve` 等），说明注册链路生效。
- 源码中可见注册包/类（`AppRadioss/PythonRegister.cpp`）：
  - `Global`: Files, Geometrys, Meshs, MeshGenerate, Solver
  - `Model`: ModelSet, ModelSurface
  - `AI`: AI_Properties, AI_Solution
  - `Curve`, `BCS`, `EOS`, `Failure`, `Material`, `Property`, `Solution`, `Gravity`, `Interaction`, `RigidBody`, `RWall`, `Solve` 等。
- 注意：旧预编译包（v1.6）**没有**这些模块；只有 `PythonQt.QtCore` 等通用 PythonQt 可用。

### 9.3 HTTP / AI 接口（部分可用）

- `FITKHttpPythonDriver`（新构建已编入）源码：
  - 程序目录下 `FITKHttpPythonDriver.ini` 为配置文件
  - 默认值：`[client] ip=127.0.0.1, port=8890`
  - 如果配置文件不存在，程序会创建模板并进入 standalone 模式
  - 实际执行/发送消息到服务端需要 `FastCAERadiossServer` 在 127.0.0.1:8890 运行
- 新构建有 AI Assistant 停靠窗口，但：
  - `FastCAEAssistant.py` 不在公开仓库中，停靠窗口报找不到该脚本；
  - `FastCAERadiossServer.exe` 未重新构建（缺 `FITKServerFramework` 源码）；旧预编译版本仍在原 `可执行程序\AppRadioss` 中，并被拷贝进了 `AppRadiossDev`。
  - 因此 AI/HTTP 端到端联调还缺服务端/助手脚本等上游组件。
- `SimpleHttpClient.exe` 已用新源码编译（`output/bin` 中有）。

### 9.4 文档与截图

- `E:\FastCAE\Document\开发文档`（PDF 开发说明）
- `E:\FastCAE\Document\FastCAE产品服务资料（对外）`（AppRadioss 等资料；AppRadioss 目录下只有一份百度网盘链接 txt）
- 截图与测试证据均在 `E:\FastCAE\AppRadiossWork`：
  - `AppRadioss_UI.png`
  - `AppRadioss_PythonConsole.png`
  - `AppRadiossDev_UI.png`
  - `AppRadiossDev_PythonConsole.png`
  - `AppRadiossDev_PythonAPI_History.png`
  - `gmsh_test\square.geo/.msh`
  - `truss_test\truss_0000.rad`, `truss_0001.rad`, `*.out`, `*.rst`, 动画文件

---

## 10. 已知问题、限制与未验证项

### 已知问题

1. **FITKServerFramework 缺源码**：FastCAERadiossServer 不能重新编译；公开代码搜索未找到源码。
2. **AI Assistant 缺 FastCAEAssistant.py**：停靠面板显示报错；复制 `python.exe` 到部署目录只能解决解释器缺失，脚本仍需上游提供。
3. **旧组件只有预编译库**：FITKAbaqusData/IOINP/RadiossDataMapper/FITKNastranBDFIO/FITKInterfaceStructural 没有 CMakeLists；使用仓库自带预编译库。
4. **CMake 目标依赖不完整**：首次构建可能链接失败，需要重复构建；`build_release.cmd` 已处理重试，但更彻底的做法是在 CMake 中建立正确的目标依赖。
5. **子模块 Tools 提交不可达**：`APPFlow`、`APPGeomOCC`、`AppFlowPHengLEI` 的 Tools 使用 `e6c3ad2`，不要误认为仓库完全干净。
6. **APPRadioss 源码本地改动**：仅两处 CMakeLists；如果之后执行 `git submodule update --force` 等操作会覆盖，需要重新应用（或自行维护 patch）。
7. **原 Prebuilt 程序 `可执行程序\AppRadioss` 已被补入** `msmpi.dll`、`msmpires.dll`、`licenses/MS-MPI`、`MS-MPI_RUNTIME.txt`，`IGAAPP.ini` 的 WorkingDir 已改。
8. **未提交**：没有 commit；不要假设这些改动已进版本库。

### 未完成的验证/工作

- 未在 FastCAE GUI 中完成端到端桁架建模（源实现不支持）。
- 只验证了 OpenRadioss truss 无载模型 starter/engine 通过；没有正式带载荷/约束的二维桁架工程算例，也没有跑 loaded implicit static。
- 没有验证 `FastCAERadiossServer`、AI 助手端到端通信（缺源码/脚本）。
- 没有构建其他 FastCAE 应用（APPFlow 等）。
- 新构建没有做 Debug 配置验证；只做了 Release。
- 未对其他平台（Linux）做构建验证。

---

## 11. 建议后续 AI 优先做的事

若用户要求继续：

1. **如果要做二维桁架功能**：
   - 参考 OpenRadioss `/TRUSS` + `/PROP/TYPE2` + `/MAT/LAW1`；
   - 在 `FITKRadiossData` 增加 Truss 属性类（Area、Gapini 等）；
   - 在 `FITKRadiossRadIO` 注册 `/PROP/TYPE2` 属性适配器和 `/TRUSS` 单元适配器；
   - 注意 Beam/BeamSPR 的 `/PROP/TYPE13` 重复注册问题，避免冲突；
   - 增加属性对话框和 PythonRegister 包装器；
   - 用 `truss_test/truss_0000.rad` 作为模板做导入/导出和求解回归测试。
2. **如果需要完整重编译服务端/AI**：
   - 找 `FITKServerFramework` 源码与 `FastCAEAssistant.py`（可能在内部仓库/FastCAE 私有仓库或新版本中）；
   - 找到后恢复 `APPRadioss/FITK_Kernel/CMakeLists.txt`、根 `CMakeLists.txt` 中已被我们改为可选的条件（或保留可选，仅当源码存在时构建）。
3. **如果需要把开发环境固化**：
   - 将 Qt、Tools 解压路径写入环境/文档；避免重复安装；
   - `build_release.cmd` 已包含遗留预编译库复制逻辑；如清理 `output/` 后需重新复制。
4. **用户可能关心的问题的简短答案**：
   - 二维桁架：求解器可算；FastCAE GUI 无直接 Truss 支持，需手工 .rad 或扩展源码。
   - 求解器：OpenRadioss（starter/engine 及 sp/impi 变体）；gmsh 只是网格工具。
   - 二次开发：C++ FITK/CMake 可用；Python 控制台 + PythonQt + FastCAE 类接口在新构建可用；HTTP/AI 服务端缺源码/脚本，部分不可用。

---

## 12. 关键路径清单

```
E:\FastCAE\
├─ AI_HANDOFF.md                         <- 本文件
├─ APPRadiossBuild\
│  ├─ README_DEV.md                      <- 开发环境说明
│  ├─ build_release.cmd                  <- 配置+多轮构建脚本
│  ├─ configure*.log, build_*.log
│  └─ ... (CMake VS2022 解决方案)
├─ AppRadiossDev\                        <- 新构建可用运行目录
│  ├─ AppRadioss.exe
│  ├─ PythonInterface*.dll
│  ├─ FastCAEAssistantPy\ (脚本缺失)
│  └─ ...
├─ AppRadiossWork\
│  ├─ AppRadioss_UI.png / AppRadioss_PythonConsole.png        <- 旧预编译测试
│  ├─ AppRadiossDev_UI.png / AppRadiossDev_PythonConsole.png  <- 新构建测试
│  ├─ AppRadiossDev_PythonAPI_History.png
│  ├─ gmsh_test\
│  ├─ truss_test\                        <- 二维桁架 starter/engine 测试
│  └─ devtools\                          <- aqtinstall/Qt 下载缓存（可删）
├─ 可执行程序\
│  ├─ AppRadioss-v1.6.7z                 <- 原始 LFS 归档（保留）
│  ├─ 使用说明.txt                        <- 从归档解压，内容“双击 AppRadioss.exe”
│  └─ AppRadioss\                        <- 旧预编译运行目录
│     ├─ AppRadioss.exe                  <- 旧 v1.6 预编译
│     ├─ msmpi.dll / msmpires.dll        <- 新增 x64 MS-MPI 运行时
│     ├─ licenses\MS-MPI\
│     ├─ MS-MPI_RUNTIME.txt
│     └─ IGAAPP.ini                      <- WorkingDir 已改
├─ FITK_Apps\APPRadioss\
│  ├─ CMakeLists.txt                     <- 本地补丁：FastCAERadiossServer 可选
│  ├─ FITK_Kernel\CMakeLists.txt         <- 本地补丁：FITKServerFramework 可选
│  └─ output\bin\                        <- 新构建产物
└─ FITK_Apps\APPFlow\Tools\
   ├─ Win64\                             <- 解压的较新第三方库（TOOLS_DIR）
   └─ cmake\                             <- 较新 Tools 的 CMake 配置文件
C:\Qt\Qt5.14.2\5.14.2\msvc2017_64   <- 安装好的 Qt 5.14.2 开发环境（工作区外）
```

（上面目录树中的 `AppRadioss` 运行目录内还有 `OpenRadioss`、`gmsh`、`Lib`、`platforms` 等原始运行文件，未逐一列出。）

---

## 13. 备注（给后续 AI 的操作注意事项）

- 在 DSH 沙箱内运行 git clone 时，`sh.exe` 创建命名管道受限，Git submodule 脚本或 git-lfs 可能失败；必要时应使用已批准的沙箱外执行（danger-full-access）。
- 之前工作区有 ACL 问题，已用 `diagnose-windows-sandbox-acl.ps1` 给当前用户加了 `E:\FastCAE` 的 FullControl；报告/回滚脚本在 `C:\Users\57574\AppData\Local\Temp\dsh-acl-reports-fastcae\`。一般不需要再处理。
- Qt 官方 `download.qt.io` 直接下载单个归档可校验通过；aqtinstall 并发下载失败，不要误以为 Qt 不可用。
- 如果重新配置，确保 `CMAKE_PREFIX_PATH` 和 `TOOLS_DIR` 设置正确；Qt 的 `FastCAERadiossServer/CMakeLists.txt` 里仍硬编码了 `C:/Qt/Qt5.14.2/5.14.2/msvc2017_64`，因此 Qt 安装路径最好保持一致。
- 不要覆盖或删除 `可执行程序\AppRadioss`（旧预编译程序仍可用）和 `AppRadiossDev`（新构建验证用）；除非用户明确要求。
