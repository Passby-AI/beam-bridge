# BeamBridge 总体架构

第一版用同一根 10 m 简支梁比较全跨均布荷载与跨中集中力。两种工况的最大弯矩都是 250 kN·m，跨中挠度却不同。验收时切换工况，检查窗口和 CSV 是否一起更新。具体输入、预期值和负责人见[接口约定](Interfaces.md)。

## 当前能运行什么

- [BridgeCore](../bridge-core/) 已有梁单元计算、网格生成和控制台自测。根目录 CMake 只构建这个库和测试程序。
- [Web 原型](../beam-bridge-analyzer/) 使用固定示例数据，保留作界面参考。桌面端直接调用 C++ 接口。
- 下图是桌面端接入方案。FastCAE 命令入口、工程读写、结果窗口和导出仍待实现与联调。

## 一次分析的数据流

```mermaid
flowchart TD
    UI["FastCAE 主窗口与 Qt 参数面板"] -->|应用模型或切换工况| S["BridgeService 管理当前工程"]
    IO["模型文件读取与校验"] -->|成功后替换工程| S
    S -->|Project 和工况名| B["BridgeCore / BeamSolver"]
    B -->|SolveResult| S
    S -->|失败原因或过期提示| UI
    S -->|有效结果| V["Qt 结果窗口"]
    S -->|同一份有效结果| CSV["CSV 导出"]
```

1. 用户导入模型或编辑参数。面板使用临时副本，取消编辑或导入失败时保留原工程。
2. 应用修改后，集成层保存 `Project` 和选中的工况名，立即撤销旧结果的导出资格。内核负责生成梁网格，界面无需另写划分算法。
3. 点击求解时，集成层记录模型版本和工况，调用 `BeamSolver::solve`。只有成功且仍匹配当前输入的结果才可以打开结果窗口或导出。
4. 结果窗口展示带符号的挠度、上下缘应力和支座反力。导出与显示使用相同的采样顺序和单位。参数修改后，已打开的窗口应明确提示结果过期。

## 从仓库根目录构建

使用 CMake 3.16 以上版本、支持 C++17 的编译器和 Eigen 3.4 头文件。将 PowerShell 示例中的路径换成本机包含 `Eigen/Core` 的目录。根构建和单独构建内核请使用不同的构建目录。

```powershell
cmake -S . -B build -DBRIDGE_EIGEN_INCLUDE="D:/path/to/eigen-3.4.0" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
Push-Location build
ctest -C Release --output-on-failure
Pop-Location
```

CTest 应发现 `solver_tests`。这个程序内部有多项断言，不能据此认定桌面端验收通过。根工程通过 `BridgeCore` 目标传递 C++17 要求，单独使用 [内核构建文件](../bridge-core/CMakeLists.txt) 时仍沿用其原设置。

## 桌面接入前要确认的两件事

- 李焰在课程提供的 APPFlow 上验证自定义命令、模型显示和静态库链接，记录 Qt 版本、编译器、架构和运行库。先保留宿主自带构建方式。
- 陈晨向教师确认自研梁单元配合 Eigen 是否满足已有求解器调用要求，以及梁轴线文件能否作为模型导入成果。若要求外部求解器，优先保留现有输入输出接口和对照算例。

