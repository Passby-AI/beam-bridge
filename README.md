# BeamBridge

BeamBridge 是一款基于FASTCAE开发的梁桥线弹性静力分析软件，用于比较同一座梁桥在不同荷载工况下的挠度、弯矩、剪力、弯曲正应力和支座反力。

求解内核 `BridgeCore` 采用 Euler–Bernoulli 梁单元，使用 Eigen 求解线性方程组。支持简支梁、悬臂梁和连续梁。集中力、区间均布荷载和自重可单独施加，也可按系数组合。

目前可独立构建和测试求解内核，FastCAE 桌面端尚未集成。计算结果不用于判定实际桥梁的整体安全性。

## 构建与自测

需要 CMake 3.16+、支持 C++17 的编译器和 Eigen 3.4 头文件，无需安装 Qt 或 FastCAE。

```powershell
git clone https://github.com/Passby-AI/beam-bridge.git
cd beam-bridge
```

在仓库根目录打开 PowerShell，将 `$Eigen` 设为包含 `Eigen/Core` 的目录。以下示例使用 Ninja 和 `g++`。

```powershell
$Eigen = "D:/path/to/eigen-3.4.0"
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++ "-DBRIDGE_EIGEN_INCLUDE=$Eigen" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

Push-Location build
ctest -C Release --output-on-failure
Pop-Location
```

<details>
<summary>使用 Visual Studio 2022 构建</summary>

安装 C++ 工具和 CMake 3.21+，将上面的 `cmake -S` 命令替换为以下命令。切换生成器时请使用新的构建目录。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DBRIDGE_EIGEN_INCLUDE=$Eigen"
```

</details>

构建产物包括静态库 `BridgeCore` 和自测程序 `solver_tests`。CTest 应显示 `1/1` 通过。在 `build/` 中运行 `ctest -C Release -V` 可查看详细结果，当前汇总为 `94 passed, 0 failed`。

## 算例对比

[两个自测算例](bridge-core/tests/solver_tests.cpp)采用同一根 10 m 简支梁，弹性模量为 30 GPa，矩形截面宽 0.3 m、高 0.6 m，不计自重。

| 算例 | 荷载 | 理论跨中弯矩 | 理论跨中挠度 |
| --- | --- | ---: | ---: |
| V-001 / `Q` | 全跨均布 20 kN/m | +250 kN·m | −16.075103 mm |
| V-002 / `P` | 跨中集中力 100 kN | +250 kN·m | −12.860082 mm |

两种工况的跨中弯矩相同，均布荷载下的跨中挠度幅值比集中力下大 25%。挠度以向上为正，负值表示向下挠曲。

## 代码与文档

- **开发**　[求解器源码](bridge-core/src/solver/) · [调用接口](bridge-core/src/solver/BeamSolver.h) · [测试与复核记录](bridge-core/tests/)
- **协作**　[总体架构](docs/Architecture.md) · [接口约定](docs/Interfaces.md) · [开发规范](AGENTS.md)
- **设计草案**　[需求与设计说明书](docs/software-requirements-design.md) · [求解器设计](docs/solver-design.md) · [模块详细设计](docs/模块详细设计文档.md)
