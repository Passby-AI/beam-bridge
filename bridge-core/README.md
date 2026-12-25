# BridgeCore 梁桥静力求解内核

`bridge-core` 是 BeamBridge 的独立 C++ 求解库，用 Euler–Bernoulli 两节点梁单元和 Eigen 3.4.0 求解线弹性平面弯曲问题。它不依赖 Qt 或 FastCAE 界面库，可以在控制台单独编译测试，后续通过字段映射接入 APPFlow 的 BeamBridge 模块。

当前状态：独立内核和 94 项控制台自测已完成（2026-12-24 在 MSVC 19.51 x64 Release + Eigen 3.4.0 下实测通过）；FastCAE 桌面端接线尚未完成。

## 目录结构

```text
bridge-core/
├── CMakeLists.txt              # 生成 BridgeCore 静态库和 solver_tests 测试程序
├── build_msvc.bat              # vcvars64 → cmake（VS 2026 x64）→ Release 构建 → 运行自测
├── src/solver/
│   ├── BridgeTypes.h           # Project、SolveResult、工况结构和 ErrorCode 定义
│   ├── BridgeSection.h/.cpp    # 矩形/自定义截面的 A、I、W 计算
│   ├── BridgeModel.h/.cpp      # 跨径与支座检查，生成节点和单元
│   ├── BeamSolver.h            # BeamSolver::solve 与 BeamSolver::validate 声明
│   └── BeamSolver.cpp          # 荷载等效、刚度组装、Eigen 求解、内力/应力恢复、平衡校核
└── tests/
    ├── solver_tests.cpp        # 94 项断言：V-001～V-004、组合、自重、收敛、边界、异常
    ├── run_and_record.bat      # 运行自测并把控制台输出保存到 last_run.log
    ├── last_run.log            # 最近一次实测日志
    └── 复核记录_求解器自测.md   # 理论值与实测值对照表
```

## 构建与运行

依赖：Windows x64、Visual Studio 2026 Community（MSVC 19.51）、CMake 和 Eigen 3.4.0 头文件。设置 `BRIDGE_EIGEN_INCLUDE` 为直接包含 `Eigen/Core` 的目录；CMake 不预置任何机器路径。

在仓库根目录的 PowerShell 或 cmd 中执行：

```bat
bridge-core\build_msvc.bat
```

或在 `bridge-core` 目录内执行 `build_msvc.bat`。编译成功后脚本会直接运行 `solver_tests.exe`，最后一行输出：

```text
==== 94 passed, 0 failed ====
```

脚本不预置本机 Eigen 路径。先设置包含 `Eigen/Core` 的目录，再运行脚本：

```bat
set BRIDGE_EIGEN_INCLUDE=D:\path\to\eigen-3.4.0
bridge-core\build_msvc.bat
```

手动 CMake 构建（本机 PATH 中若有 Ninja，需显式写 Visual Studio 生成器）：

```bat
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
cd bridge-core
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DBRIDGE_EIGEN_INCLUDE="D:\path\to\eigen-3.4.0"
cmake --build build --config Release
build\Release\solver_tests.exe
```

Linux/macOS 可用 Unix Makefiles 默认生成器构建：`cmake -S . -B build -DBRIDGE_EIGEN_INCLUDE=<eigen目录> && cmake --build build && ./build/solver_tests`。

## 接口说明

头文件 `BeamSolver.h` 提供两个接口：

```cpp
Bridge::BeamSolver solver;
Bridge::SolveResult r = solver.solve(project, "Q");   // 基本工况或组合工况名称
bool ok = Bridge::BeamSolver::validate(project, "Q", code, msg); // 只校验不求解
```

`Project` 输入字段（单位在字段名后缀中标明，集中力/均布荷载向下为正）：

| 字段 | 单位 | 说明 |
| --- | --- | --- |
| `spans_m` | m | 各跨长度，须 > 0；总长 L 为各跨之和 |
| `supports` | — | 数组元素 `{x_m, type}`，`type` 为 `Roller`（约束 w）或 `Fixed`（约束 w、θ） |
| `n_elem_per_m` | 1/m | 每米目标单元数；支座、集中力、均布区间端点会自动补为节点 |
| `material` | — | `E_GPa`（GPa）、`rho_kg_m3`（kg/m³）、`allowStress_MPa`（MPa，>0 才启用限值） |
| `section` | — | `type` 为 `Rect`（填 `b_m`、`h_m`）或 `Custom`（填 `A_m2`、`I_m4`、`c_m`），需 `hasSection = true` |
| `g_m_s2` | m/s² | 重力加速度，默认 9.81 |
| `basicCases` | — | 基本工况：`name`、`point[{x_m, P_kN}]`、`udl[{x1_m, x2_m, q_kN_per_m}]`、`selfWeight` |
| `combineCases` | — | 组合工况：`name` 和 `factors[{caseName, factor}]`，只能引用基本工况，系数可正可负 |
| `allowDeflectionRatio` | — | 挠度限值分母，如 400 表示 L/400；>0 生效，L 当前取全梁总长 |

`SolveResult` 数值字段全部使用 SI 单位（m、rad、N、N·m、Pa），显示 mm、kN·m 或 MPa 时需调用方换算：

| 输出字段 | 单位与符号约定 |
| --- | --- |
| `status`、`message`、`caseName` | `status == ErrorCode::Ok` 时数值才有效；失败原因在 `message` |
| `nodeX_m`、`w_m`、`theta` | 节点坐标（m）、挠度（m，向上为正）、转角（rad，逆时针为正） |
| `M_Nm`、`V_N` | 节点弯矩（N·m，下缘受拉为正）、节点剪力（N，取集中力左侧值） |
| `sigmaBottom_Pa`、`sigmaTop_Pa` | 上下缘弯曲正应力（Pa，拉为正），σ_bottom = +M/W、σ_top = −M/W |
| `samples` | 每单元 21 个采样点，含 `w_m`、`M_Nm`、`V_N`（左侧）、`VRight_N`（右侧）等 |
| `reactions` | `value` 为竖向反力（N，向上为正）或固定端反力偶（N·m，逆时针为正，由 `isMoment` 区分） |
| `maxAbsW_m`、`maxAbsM_Nm`、`maxAbsSigma_Pa`、`maxAbsV_N` 及对应 `xAtMax*` | 极值幅值与所在位置坐标（采样搜索） |
| `elapsedMs` | 求解耗时（ms，墙钟时间，含校验、组装、求解和后处理，不含绘图） |
| `balanceResidual` | 竖向力平衡相对残差，要求 ≤ 1e-6 |
| `safety` | `hasStressLimit`、`hasDeflectionLimit` 表示是否设限值；未设限值时对应 `*Ok` 字段不作为通过结论 |
| `warnings` | 提示信息，例如未设限值 |

注意：固定端内力弯矩与支座反力偶符号相反。以 V-003 为例，根部内力弯矩为 −250 kN·m（上缘受拉），支座反力偶为 +250 kN·m（逆时针）。

## 错误码与异常行为

| 错误码 | 触发条件 | 行为 |
| --- | --- | --- |
| `Ok` | 求解成功且平衡校核通过 | 返回完整结果 |
| `E001` | 缺跨径、缺截面、工况名不存在等缺项 | 返回错误码和说明，`status != Ok`，不输出有效数值 |
| `E002` | E ≤ 0、`n_elem_per_m` ≤ 0、跨径非正等参数非法 | 同上 |
| `E003` | 均布区间越界或反向、组合引用不存在的工况、嵌套组合 | 同上 |
| `E004` | 约束不足或机构导致刚度矩阵奇异（`FullPivLU` 判秩失败） | 同上，不崩溃 |
| `E005` | 线性方程组分解失败、结果出现非有限数或力平衡残差超限 | 同上 |

上层桌面模块收到 `E004` 或 `E005` 时，不能把历史结果当作本次结果显示或导出；可以保留历史结果但须标注为历史记录。

## 自测结果摘要

2026-12-24 实测 `94 passed, 0 failed`。部分代表值（理论公式和全部对照见[复核记录](tests/复核记录_求解器自测.md)）：

| 项目 | 理论值 | 实测值 | 说明 |
| --- | --- | --- | --- |
| V-001 简支 10 m，UDL 20 kN/m | w_mid = −16.0751029 mm，M = 250 kN·m | 一致，相对误差 2.486e-12 | 反力合计 200 kN，σ = ±13.889 MPa |
| V-002 简支 10 m，跨中 P 100 kN | w_mid = −12.8600823 mm，M = 250 kN·m | 一致，相对误差 2.178e-12 | 跨中剪力左 +50、右 −50 kN |
| V-003 悬臂 5 m，端部 P 50 kN | w_tip = −12.8600823 mm，M_root = −250 kN·m | 一致 | 反力 50 kN、反力偶 +250 kN·m |
| V-004 两跨连续 2×10 m，UDL 20 kN/m | M_B = −250 kN·m，max\|w\| = 6.6865699 mm | M_B = −250；max\|w\| = 6.6865104 mm | 挠度相对误差 8.894e-6，来自 21 点/单元采样 |
| V-001 n=100 性能 | 目标 ≤ 50 ms | 2.3140 ms（2026-12-24）；4.7741 ms（2026-12-25），均为 `dofFree=200` | 墙钟计时，随机器负载波动 |

自重组合缺陷 `D-001`（组合中自重未乘组合系数）已在提交 `8c954e5` 修复，并补了 `1.2SW + 1.4Q` 叠加回归测试，自测总数由 92 项增至 94 项。

## 已知限制与待评审事项

1. 只处理平面弯曲和线弹性小变形，不含扭转、Timoshenko 剪切变形、变截面、材料/几何非线性、动力、温度或支座沉降。
2. 区间均布荷载端点会插入节点，按整单元覆盖施加；暂不支持单个单元内部的部分覆盖均布荷载（Q-03）。
3. 组合只能引用基本工况，嵌套组合返回 E003；组合系数全部抵消为 0 时返回全 0 结果，暂不单独发 warning（Q-04）。
4. 挠度限值目前按全梁总长 `L/ratio` 计算，多跨连续梁是否改按最大单跨计算待评审确认（Q-05）。
5. `Project`/`SolveResult` 使用 `std::string`/`std::vector`；接入 Qt 的 `BridgeProjectData` 时需在集成层做字段映射，见[接口与联调约定](../docs/Interfaces.md)。

设计公式与验证方案见 [docs/solver-design.md](../docs/solver-design.md)，字段映射和联调步骤见 [docs/Interfaces.md](../docs/Interfaces.md)。
