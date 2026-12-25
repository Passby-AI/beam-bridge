# BeamBridge

BeamBridge 是梁桥受力分析软件的代码仓库，目标是在 FastCAE APPFlow 中完成梁桥建模、工况管理、线弹性静力求解和结果展示。目前求解内核、简支梁 Qt 参数面板和控制台示例可以分别运行，FastCAE 主程序内的一体化流程仍在集成。

项目先处理一类容易手算核对的问题：同一根 10 m 简支梁分别承受全跨均布荷载 20 kN/m 和跨中集中力 100 kN 时，跨中弯矩都为 250 kN·m，但跨中挠度分别为 −16.075103 mm 和 −12.860082 mm。软件保留工况、单位和符号，方便把这种差别核对清楚。

## 功能与当前状态

- `bridge-core/`：C++ 梁单元求解内核，使用 Eigen 3.4.0。支持简支梁、悬臂梁和多跨连续梁，以及集中力、区间均布荷载、自重和基本工况组合。输出位移、转角、弯矩、剪力、上下缘应力、支座反力和极值位置。
- `bridge-preprocess/`：简支梁 Qt 参数面板。可以编辑跨径、材料、截面和两种荷载，应用前检查输入；目前提供独立预览窗口，尚未接入 FastCAE 工程状态。
- 工程文件格式约定为 `.bridge.json`，根字段 `schema` 固定为 `BeamBridge/1.0`；对应读写模块目前尚未实现。
- `examples/solver_demo/`：不依赖 Qt 的控制台示例，对同一模型分别求解 `P`、`Q` 两个工况并打印结果。
- `bridge-core` 最近一次 Release 自测为 **94 项通过、0 项失败**。这只是独立内核结果，不代表 FastCAE 桌面整机已经验收。
- Ribbon 命令、FastCAE 操作器、工程文件读写、结果曲线/云图和桌面导出仍待接入与联调，接口边界见 [Interfaces.md](docs/Interfaces.md)。

## 快速开始：构建内核并运行自测

需要 CMake 3.16 以上、支持 C++17 的编译器和 Eigen 3.4 头文件。只构建内核不需要 Qt 或 FastCAE。

在仓库根目录打开 PowerShell，把 `BRIDGE_EIGEN_INCLUDE` 换成实际包含 `Eigen/Core` 的目录：

```powershell
cmake -S . -B build -DBRIDGE_EIGEN_INCLUDE="D:/path/to/eigen-3.4.0" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Windows 课设机也可以使用已有脚本：

```powershell
.\bridge-core\build_msvc.bat
```

自测程序最后应输出：

```text
==== 94 passed, 0 failed ====
```

根目录 CMake 目前只加入 `bridge-core`，Qt 面板和控制台示例使用各自独立的构建目录，避免互相覆盖。

## 运行 Qt 参数面板

面板使用 Qt 5.14.2 和 Visual Studio 2026 x64 的示例配置。依赖路径按本机安装位置修改，完整说明见 [bridge-preprocess/README.md](bridge-preprocess/README.md)。

```powershell
$eigen = 'D:/path/to/eigen-3.4.0'
$qt = 'E:/Qt/5.14.2/msvc2017_64'
$env:Path = "$qt/bin;$env:Path"
cmake -S bridge-preprocess -B build/preprocess -G 'Visual Studio 18 2026' -A x64 "-DCMAKE_PREFIX_PATH=$qt" "-DBRIDGE_EIGEN_INCLUDE=$eigen"
cmake --build build/preprocess --config Release
ctest --test-dir build/preprocess -C Release --output-on-failure
.\build\preprocess\Release\parameter_panel_preview.exe
```

把跨径从 10 m 改为 12 m 并应用后，预览中的右支座、集中力位置和均布荷载区间会同步更新。输入截面高度为 0 时，面板会指出错误字段，不会用这次输入覆盖上一次有效工程。

## 运行控制台示例

示例只需要 C++、CMake 和 Eigen，不需要 Qt：

```powershell
cmake -S examples/solver_demo -B build/solver_demo -G "Visual Studio 18 2026" -A x64 "-DBRIDGE_EIGEN_INCLUDE=$eigen"
cmake --build build/solver_demo --config Release
.\build\solver_demo\Release\solver_demo.exe
```

示例模型和工况写在 `examples/solver_demo/main.cpp` 中。程序先检查 `SolveResult.status`，再把内核输出的 SI 数值换算为 mm、kN、kN·m 和 MPa 打印。

## 安装与依赖

```bash
git clone https://github.com/Passby-AI/beam-bridge.git
cd beam-bridge
```

| 依赖 | 用途 | 当前说明 |
| --- | --- | --- |
| CMake 3.16+ | 根工程、内核和示例构建 | 根工程使用 C++17 |
| Visual Studio 2026 x64 / MSVC 19.51 | Windows 构建 | 本机内核自测使用的工具链 |
| Eigen 3.4.0 | 线性方程组求解 | 只需头文件；路径必须包含 `Eigen/Core` |
| Qt 5.14.2（msvc2017_64） | `bridge-preprocess` 参数面板 | 仅构建 Qt 面板时需要 |
| FastCAE APPFlow | 目标桌面宿主 | 主程序集成尚未完成，运行独立内核和示例不需要安装 |

Eigen 不在默认位置时，可在构建前设置环境变量：

```powershell
$env:BRIDGE_EIGEN_INCLUDE = "D:\libs\eigen-3.4.0"
.\bridge-core\build_msvc.bat
```

## 调用求解内核

在 C++ 中包含 `bridge-core/src/solver/BeamSolver.h`，组装 `Bridge::Project` 后按工况名调用：

```cpp
#include "BeamSolver.h"

Bridge::Project p;
p.spans_m = {10.0};
p.supports = {{0.0, Bridge::SupportType::Roller},
              {10.0, Bridge::SupportType::Roller}};
p.n_elem_per_m = 1.0;
p.material.E_GPa = 30.0;
p.section.type = Bridge::SectionType::Rect;
p.section.b_m = 0.3;
p.section.h_m = 0.6;
p.hasSection = true;
p.basicCases.push_back({"Q", {}, {{0.0, 10.0, 20.0}}, false});

Bridge::BeamSolver solver;
Bridge::SolveResult r = solver.solve(p, "Q");
if (r.status == Bridge::ErrorCode::Ok) {
    // r.w_m 为 m，r.M_Nm 为 N·m；显示时再换算单位
}
```

`Project` 输入使用 m、GPa、kg/m³、kN、kN/m、MPa；`SolveResult` 数值统一为 SI（m、rad、N、N·m、Pa）。荷载向下输入为正，挠度向上为正，弯矩以下缘受拉为正，正应力以拉为正。完整字段和错误码见 [bridge-core/README.md](bridge-core/README.md)。

## 配置项

| 配置项 | 位置 | 说明 |
| --- | --- | --- |
| `BRIDGE_EIGEN_INCLUDE` | 环境变量或 CMake `-D` 参数 | Eigen 头文件目录 |
| `CMAKE_PREFIX_PATH` | Qt 面板 CMake 参数 | Qt 安装前缀，例如 `E:/Qt/5.14.2/msvc2017_64` |
| `material.allowStress_MPa` | `Project` 字段 | 大于 0 时启用容许应力比较，否则显示未设限值 |
| `allowDeflectionRatio` | `Project` 字段 | 大于 0 时按全梁总长计算 `L/ratio` 挠度限值 |
| `g_m_s2` | `Project` 字段 | 重力加速度，默认 9.81，仅自重参与计算时使用 |

## 已核对的算例

统一取 E = 30 GPa，矩形截面 0.3 m × 0.6 m，不计自重，荷载向下输入为正。数值来自内核 Release 自测，完整记录见 [求解器自测复核记录](bridge-core/tests/复核记录_求解器自测.md)。

| 算例 | 结构与荷载 | 跨中或控制点弯矩 | 跨中或端部挠度 | 反力 |
| --- | --- | ---: | ---: | --- |
| V-001 | 简支 L = 10 m，全跨均布 20 kN/m | 250 kN·m | −16.0751029 mm | 100 / 100 kN |
| V-002 | 简支 L = 10 m，跨中集中 100 kN | 250 kN·m | −12.8600823 mm | 50 / 50 kN |
| V-003 | 悬臂 L = 5 m，自由端集中 50 kN | 根部 −250 kN·m | 端部 −12.8600823 mm | 竖向 50 kN，反力偶 +250 kN·m |

课程测试报告目前保留 17 个用例，已执行的 12 项全部通过，另外 5 项依赖桌面集成，尚未执行。这个统计不能写成桌面整机通过率。

## 文档

| 文档 | 内容 |
| --- | --- |
| [软件需求与设计说明书（Markdown）](docs/software-requirements-design.md) | 当前评审源稿；随附 Word/PDF 排版件还未同步 BeamBridge/1.0 命名，暂不作为当前格式规范 |
| [软件评审报告](docs/review-report.md) | 评前核查、检查表、问题及整改状态 |
| [软件测试报告](docs/test-report.md) | 17 个课程用例、理论值对照、执行统计和缺陷清单 |
| [软件质量改进报告](docs/quality-improvement-report.md) | D-001 修复、回归结果和版本对比口径 |
| [总体架构](docs/Architecture.md) · [接口约定](docs/Interfaces.md) | 前处理、集成层、求解与后处理的边界 |
| [模块详细设计](docs/模块详细设计文档.md) · [求解器设计](docs/solver-design.md) | 模块职责、数据结构、公式和验证方法 |
| [开发记录与贡献](docs/development-record.md) | 分支、提交、成员分工和未完成事项 |
| [团队协作约定](AGENTS.md) | 分支、提交信息和合并规则 |

## 仓库结构

```text
beam-bridge/
├── CMakeLists.txt             # 根构建入口，当前接入 bridge-core
├── bridge-core/               # C++ 求解内核、测试和复核记录
├── bridge-preprocess/         # 简支梁 Qt 参数面板及独立预览
├── examples/
│   └── solver_demo/           # P、Q 两工况控制台示例
└── docs/                      # 需求、设计、评审、测试和质量记录
```

## 贡献指南

1. 开始前执行 `git status --short --branch`，阅读 [AGENTS.md](AGENTS.md)，保留他人的未提交修改。
2. 从最新 `main` 建个人分支，命名为 `<type>/<role>-<姓名拼音首字母>`，`role` 取 `pm`、`ui`、`model`、`solver`、`post` 或 `integration`。
3. 只暂存本人负责的文件，不提交 `build/` 等构建产物；提交信息使用 `<type>(<role>): <中文描述>`。
4. 推送后向 `main` 发起合并请求，由另一名成员检查单位、符号、测试证据和文档链接，不自行合并或强推。

## 许可证与使用限制

本仓库尚未声明独立许可证。引用或二次开发时遵守第三方组件各自许可：FastCAE 为 BSD 3-Clause，Eigen 为 MPL-2.0，Qt、VTK、qwt 等按各自许可证执行。[FastCAE 开源仓库](https://atomgit.com/fastcaecodebase/FastCAECodeBase)

当前程序用于教学和算法验证，不替代桥梁设计规范中的荷载组合、极限状态验算或实际桥梁安全评估。

## 接下来

先完成 FastCAE 宿主内的工程状态、操作器和结果窗口接线，再执行桌面接口、文件和过期保护用例；正式评审、组间交叉测试以及 `v1.0`、`v2.0` 标签冻结后，才能形成完整的课程验收结论。
