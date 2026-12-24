# BridgeCore — 梁桥线弹性静力求解内核

本目录是成员 4（姚天慧，solver）实现的 **BridgeCAE 求解内核**：纯 C++11 + Eigen 3.4.0 头文件库，不依赖 Qt、FastCAE 界面或渲染组件，可独立编译、控制台运行与单元测试，后续接入 APPFlow 的 `BridgeCAE` 模块（`GUIBridgeDialog` 与 `BridgeOperators`）。

> 设计依据：[`docs/solver-design.md`](../docs/solver-design.md)（选型、公式、输入输出、验证）；需求与接口：[`docs/software-requirements-design.md`](../docs/software-requirements-design.md) 第 4～6 节。
> 当前状态：**内核已完成并通过 94 项控制台自测（MSVC 19.51 x64 + Eigen 3.4.0，实测）**；FastCAE 桌面集成（按钮→操作器→属性面板→导出）尚未完成，由成员 2/5/6 接线。

## 1. 能力范围

- Euler–Bernoulli 2 节点梁单元，每节点 2 自由度（挠度 w、转角 θ）；等截面直梁、线弹性、小变形、平面弯曲、静力；
- 简支、悬臂（固定端）、多跨连续梁；支座（滚动/固定）任意布置在节点位置；
- 荷载：集中力、区间均布荷载（端点自动补节点，按整单元覆盖）、自重（ρAg，仅 `selfWeight=true` 计入一次）、组合工况（基本工况系数线性叠加，**不支持嵌套组合**——返回 E003）；
- 结果：节点位移/转角、弯矩/剪力、上下缘弯曲正应力、支座反力（竖向反力 + 固定端反力偶）、极值及位置、沿单元采样（21 点/单元，供曲线）、限值比较（容许应力、挠度 L/ratio，缺省为“未设限值”）、求解耗时、力/力矩平衡残差；
- 错误处理：E001 缺项、E002 参数非法、E003 荷载/组合引用非法、E004 约束不足/机构（矩阵奇异/秩亏）、E005 求解失败（非有限数/残差超限）；失败时不输出有效结果；
- 只读输入 `Project`，返回 `SolveResult`，不修改工程数据、不弹窗、不写文件。

**限制（V1.0）**：不处理扭转、剪力滞后、横向剪切变形（Timoshenko）、材料/几何非线性、动力、变截面、支座沉降；均布区间端点自动成为节点，不能落在单元内部；组合只能引用基本工况；挠度限值按全梁总长 `L/ratio`（Q-05 待评审确认）。

## 2. 目录

```text
bridge-core/
├── CMakeLists.txt                 # 库 + 测试目标；Eigen 路径可 -DBRIDGE_EIGEN_INCLUDE 覆盖
├── build_msvc.bat                 # Windows 课设机一键：vcvars64 → cmake(VS 2026 x64) → build → 运行测试
├── src/solver/
│   ├── BridgeTypes.h              # 输入 Project / 输出 SolveResult / 错误码 / 单位约定
│   ├── BridgeSection.h/.cpp       # 矩形/自定义截面 A、I、W
│   ├── BridgeModel.h/.cpp         # 跨径/支座校验，生成节点（支座/集中力/均布端点强制为节点）
│   ├── BeamSolver.h               # 对外接口：solve(project, caseName)、validate(...)
│   └── BeamSolver.cpp             # 组装 K/F、约束消去、Eigen 求解、反力/端力/弯矩/剪力/应力/挠度、限值、采样、平衡校核
└── tests/
    └── solver_tests.cpp           # 92 项控制台自测（解析解 V-001~V-004、组合、边界、收敛、限值、异常）
```

## 3. 构建与运行（实测命令，Windows）

前置：MSVC（本机 VS 2026 Community，cl 19.51）、CMake（本机 4.4.4）、Eigen 3.4.0 头文件（随课设 FastCAE 的 `APPFlow/Tools/Win64/Eigen/include`，无需另装、无需网络）。

```bat
cd bridge-core
build_msvc.bat
```

或手动（注意本机 PATH 里默认有 Ninja，必须显式指定 Visual Studio 生成器）：

```bat
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
cd bridge-core
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 ^
      -DBRIDGE_EIGEN_INCLUDE="E:/FastCAE/FastCAECodeBase/FITK_Apps/APPFlow/Tools/Win64/Eigen/include"
cmake --build build --config Release
build\Release\solver_tests.exe
```

Linux/macOS 可选：`cmake -S . -B build -DBRIDGE_EIGEN_INCLUDE=<eigen include> && cmake --build build && ./build/solver_tests`。

> 最近一次实测（2026-12-24，Release x64）：`94 passed, 0 failed`，编译无警告。示例耗时：V-001（n=10）约 0.06 ms、V-004（n=40）约 0.3 ms、V-001 n=100 约 2.3 ms（墙钟 `steady_clock`，含组装与后处理；不同机器/系统负载会有波动）。
> 注意：本内核为独立 `BridgeCore` 库的实测；**不是 FastCAE FlowApp 内的整机实测**，界面集成尚未完成。

## 4. 接口（`BeamSolver.h` / `BridgeTypes.h`）

```cpp
Bridge::BeamSolver solver;
Bridge::SolveResult r = solver.solve(project, "Q");   // 基本或组合工况名
if (r.status == Bridge::ErrorCode::Ok) { /* 使用 r 的数值 */ }
// 仅校验不求解：
Bridge::ErrorCode code; std::string msg;
bool ok = Bridge::BeamSolver::validate(project, "Q", code, msg);
```

- 输入 `Project`（接口单位：m、GPa、kg/m³、kN、kN/m、MPa；字段见 `BridgeTypes.h` 注释）：`spans_m[]`、`supports[{x_m,type}]`、`n_elem_per_m`（每米单元数，跨内按 `ceil(span*n)` 均匀布点，并强制加入支座/荷载端点）、`material{E_GPa, rho_kg_m3, allowStress_MPa}`、`section`、`g_m_s2`（默认 9.81）、`basicCases[]`、`combineCases[]`、`allowDeflectionRatio`。`allowStress_MPa<=0` / `allowDeflectionRatio<=0` 表示**未设限值**。
- 输出 `SolveResult` **数值字段统一 SI**：`w_m[m]` 向上为正、`theta[rad]`、`M_Nm[N·m]` 下缘受拉为正、`V_N[N]`、`sigmaBottom_Pa/sigmaTop_Pa[Pa]`（拉为正）、`reactions[{node,x_m,isMoment,value}]`（力 N 向上为正 / 力矩 N·m 逆时针为正）、`samples[{x_m,w_m,theta,M_Nm,V_N,...}]`、`maxAbsW_m/xAtMaxW_m`、`maxAbsM_Nm/xAtMaxM_m`、`maxAbsSigma_Pa/xAtMaxSigma_m`、`maxAbsV_N/xAtMaxV_m`、`elapsedMs`（ms）、`dofTotal/dofFree/nodeCount/elemCount`、`balanceResidual`、`safety{hasStressLimit,hasDeflectionLimit,stressOk,deflectionOk,allOk}`、`warnings`（如未设限值）。界面/导出层负责 SI→mm/kN/kN·m/MPa 显示换算。
- 节点剪力约定：`V_N[i]` 为节点左侧截面值；采样点按单元顺序给出左右单侧值，集中力处跳跃（V-002 跨中左 +50 kN、右 −50 kN）。
- **符号约定**（与 `docs/solver-design.md` 一致）：x 右、y 上；荷载输入向下为正（进入 F 取负）；w 向上为正（向下为负）；θ 逆时针为正；M 下缘受拉（sagging）为正；`σ_bottom=+M/W`、`σ_top=−M/W`；反力向上为正、反力偶逆时针为正。固定端内力弯矩与支座反力偶符号相反（V-003：内力 M_root=−250 kN·m，反力偶 +250 kN·m）。

**给集成成员的注意**：`BridgeTypes.h` 的 `Project/SolveResult` 是内核独立定义的结构（std::string/std::vector，无 Qt 类型）；若团队最终 `BridgeProjectData` 采用 Qt 类型或字段名不同，请在操作器/界面层做字段映射（或共同评审后统一），不要修改内核中已验证的数值逻辑。未知：成员 2/5/6 当前尚无 `BridgeCAE` C++ 源码，本内核可直接作为 `BridgeCore` 的求解部分接入。

## 5. 自测覆盖与实测结果（`solver_tests.exe`，全通过）

| 类别 | 用例 | 实测关键结果（参考值见 solver-design 4.2） |
|---|---|---|
| V-001 简支 10 m + UDL 20 kN/m（n=10） | w_mid、M_mid、σ 上下缘、反力、极值、DOF、平衡、耗时 | w_mid=−16.0751029 mm（相对误差 ~2.5e-12）；M_mid=+250 kN·m；σ=±13.8888889 MPa；ΣR=200 kN；平衡残差 8.4e-14；20 自由 DOF；0.07 ms |
| V-002 简支 10 m + 跨中 P 100 kN | w_mid、M_mid、σ、反力、跨中剪力左右 | w_mid=−12.8600823 mm；M_mid=250 kN·m；反力合计 100 kN；跨中剪力左 +50、右 −50 kN |
| V-003 悬臂 5 m + 端部 P 50 kN（n=10） | w_tip、M_root、上/下缘应力、反力/反力偶、端部转角 | w_tip=−12.8600823 mm；M_root=−250 kN·m；σ_top=+13.8888889 MPa、σ_bottom=−13.8888889 MPa；R=50 kN、反力偶 +250 kN·m；θ_tip=−0.0038580247 rad |
| V-004 两跨连续 2×10 m + UDL 20 kN/m（总 40 单元） | M_B、三支座反力、最大挠度及位置、max M | M_B=−250 kN·m；反力 75/250/75 kN；max\|w\|=6.6865104 mm（x=4.225 m，相对闭式解 6.6865699 mm 约 8.9e-6，采样离散）；含负弯矩与正弯矩极性 |
| 组合叠加/自重 | 1.2Q + 1.4P 逐点比较；selfWeight=true 的 SW + 组合 1.2SW+1.4Q 逐点比较 | w_mid=−37.2942387 mm 等，响应线性叠加；自重组合 w_mid=−0.0267629565 m 与单工况加权和相对差 2.593e-16；重复引用正负抵消=全 0 响应 |
| 边界 | 悬臂 n=1；n_elem_per_m=0 | n=1 端部挠度 −12.8600823 mm，DOF 正确；0 被拒绝 E002 |
| 网格收敛 | V-001 n=2/4/10/20/40/100；V-004 每跨 n=10/20/40/80 | V-001 w_mid 恒为 −16.0751029 mm、M=250（一致荷载/Hermite 精确）；V-001 n=100 DOF=200、耗时约 2.3 ms、平衡残差 1.2e-10；V-004 max\|w\|：6.686337→6.686510→6.686566→6.686566 mm（趋近 6.686570），M_B 恒 −250 |
| 限值/安全判定 | V-001 设 [σ]=10/15 MPa、L/400；V-002 设 L/1000；缺省不设限值 | 13.889>10 → 应力不满足；<15 → 通过；w=16.075<25 mm → 挠度通过；V-002 w=12.86>10 mm → 不满足；未设限值→has*=false |
| 自重 | 仅 selfWeight=true，ρ=2500、A=0.18、g=9.81 → q=4414.5 N/m | 简支 w_mid=ρAg·5L⁴/(384EI)=−3.54817708 mm，与理论差 ~1e-13 |
| 异常 | 缺跨径、单竖向约束机构、工况名不存在、UDL 越界/反向、组合引用不存在、E=0、截面 b≤0 | 分别返回 E001（缺项）、E004（秩亏 rank=20/free=21）、E001、E003、E003、E002、E001；失败时无数值结果、不崩溃 |

理论基准：`docs/solver-design.md` 4.2 节（Euler–Bernoulli 闭式解：`5qL⁴/(384EI)`、`qL²/8`、`PL³/(48EI)`、`PL/4`、`PL³/(3EI)`、`PL`、连续梁 `M_B=−qL²/8`、`R=3qL/8,5qL/4,3qL/8`、每跨最大挠度 `6.686570 mm` @ `x=4.21535 m`，t=(1+√33)/16）。实测值均来自本目录 Release 构建的实际运行日志（见 `tests/last_run.log` 或重跑 `build_msvc.bat` 获取）。

## 6. 关键实现说明（评审/复核要点）

- **单元刚度**（局部与整体一致）：`k_e = EI/L_e³ · [[12,6L_e,−12,6L_e],[6L_e,4L_e²,−6L_e,2L_e²],[−12,−6L_e,12,−6L_e],[6L_e,2L_e²,−6L_e,4L_e²]]`；一致节点荷载（向下 q）：`f_eq=[−qL_e/2, −qL_e²/12, −qL_e/2, +qL_e²/12]`（y 向上）；点荷载 `F_y−=P`。
- **约束**：滚动/铰支 `w=0`（DOF 2i）、固定端 `w=0, θ=0`；自由 DOF 提取 `K_ff` 用 `Eigen::FullPivLU`，`rank()<nf || !isInvertible()` → E004（机构/约束不足），非有限/位移过大/残差超限 → E005；线性方程组残差 `||K_ff u_f−F_f||/||F_f|| ≤1e-8` 才接受。
- **反力**：`R = K·u − F` 在约束 DOF 上；固定端转角 DOF 的 R 为反力偶（N·m，逆时针正）。
- **端力/内力**：`f_int = k_e d_e − f_eq`；左端 `M=−f_int[1]`、右端 `M=+f_int[3]`、左端 `V=+f_int[0]`、右端 `V=−f_int[2]`；节点弯矩取相邻单元一致值（连续处两单元端弯矩相同，已通过测试）；跨内采样弯矩/剪力用**单元端力+平衡**：`M(x)=M_L+V_L·dx−q·dx²/2`、`V(x)=V_L−q·dx`（不用 `EI·w''` 的三次插值，因为均布荷载下单元内真实弯矩是二次，三次 Hermite 在跨内曲率不精确）；挠度用 Hermite 插值采样。
- **平衡校核**：竖向 `sumR − sumDown` 相对残差 ≤1e-6（实测 ~1e-10 或更小），力矩平衡同样校验；失败返回 E005、不给有效数值。
- **组合**：先按基本工况逐个解析并乘以系数线性叠加（只引用 basicCases；引用组合/不存在 → E003）；系数有限、可负；全部抵消 → 全 0 结果（status Ok）；全部系数为 0 同样全 0，`warnings` 目前不专门提示“全零系数”（测试显示全 0 响应，是否给 warning 属 Q-04 语义，后续评审确认）。
- **限值**：`allowStress_MPa`/`allowDeflectionRatio` >0 才启用；σ_max=max\|M\|/W 在节点与采样点取极大；V-001 n=10 中最值出现在节点/采样处；挠度限值按全梁总长（Q-05 待确认；若评审要求按最大跨 Lmax 改 `allowW = maxSpan / ratio`，仅改一行）。
- **采样**：每单元 21 点（含两端）→ 节点重复点有左右两个单侧值（M、w 连续、V 在集中力处跳跃）；极值扫描包括所有节点与采样点；V-004 n=40 的 max\|w\| 因采样离理论极值点 x=4.21535 最近 4.225/4.225 而略低（8.9e-6），网格加密误差减小（见收敛表）。
- **单位**：输入 kN/GPa 等转换为 SI：E×1e9、P×1e3、q×1e3；输出 `SolveResult` 用 SI（与设计文档 Q-02 建议一致）。界面/导出仍需做显示换算（mm、kN·m、MPa）。
- **耗时**：`std::chrono::steady_clock` 包住 `solve()` 的校验、组装、求解、后处理、平衡校核；`elapsedMs` 为墙钟毫秒；不含界面刷新/绘图/导出。

## 7. 与设计文档的差异/更新（待评审）

1. **实现结构**：`docs/solver-design.md` 的 `BridgeProjectData` 草案用 QList/QString（Qt）；内核为脱离 Qt 的可独立构建版本用 std::vector/std::string 的 `Project/SolveResult`（`BridgeTypes.h`）；接入 APPFlow 时在操作器/界面层做字段映射或统一结构（不影响本内核 94 项测试）。
2. **均布区间**：按设计 2.3 的“端点强制为节点、整单元覆盖”实现；不支持区间端点在单元内部的部分覆盖一致荷载（若测试要求部分跨覆盖，需要改采样/荷载实现，列 V2.0 可选）。
3. **组合**：嵌套组合（组合引用组合）不支持 → E003；只允许引用基本工况。
4. **挠度限值 L 的取法**：当前用全梁总长 L；待评审确认按跨/最大跨（Q-05）。
5. **状态**：C++ 内核与自测已完成；**FastCAE 桌面端（Ribbon/操作器/属性面板/导出）尚未集成**，Web 前端仍为 mock；整机流程的实测与组间交叉测试待第 3/5 天。质量证据中的数字（耗时、误差）为除以上为实测；评审/缺陷记录尚未发生，未编造。

## 8. 下一步（集成路线）

1. 将 `bridge-core/src/solver` 加入 APPFlow 侧 `BridgeCAE/BridgeCore` 子工程（或直接 include 本目录源码）；`BridgeOperators` 的 `actionBridgeRun` 在 `execProfession()` 中从 `BridgeProjectData` 取模型快照 → 调用 `BeamSolver::solve(project, caseName)` → 将 `SolveResult` 交给 `BridgeResultWidget`/曲线/导出；
2. `Project` 字段映射：spans/supports/E/ρ/截面/工况/组合/限值；至少实现 `BridgeProjectData→Project` 与 `SolveResult→结果面板/CSV`；
3. 求解器不依赖界面：可先在控制台（本目录自测）复算同一输入；
4. 后续 V1.0 → V2.0：修复评审/测试发现的缺陷并更新本文件与 `tests/last_run.log`。
