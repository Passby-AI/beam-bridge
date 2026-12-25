# 简支梁求解示例

我在同一根 10 m 简支梁上分别施加 100 kN 跨中集中力和 20 kN/m 全跨均布荷载。两端约束竖向位移，转角自由。材料弹性模量为 30 GPa，矩形截面宽 0.3 m、高 0.6 m，两个工况都不计自重。模型和工况直接写在 `main.cpp` 里，运行只需要 C++、CMake 和 Eigen 头文件。

## 编译运行

在仓库根目录用 PowerShell 执行以下命令。示例使用 VS 2026 x64。`BRIDGE_EIGEN_INCLUDE` 指向含 `Eigen/Core` 的目录，换电脑时按本机安装位置调整。

```powershell
cmake -S examples/solver_demo -B build/solver_demo -G "Visual Studio 18 2026" -A x64 -DBRIDGE_EIGEN_INCLUDE="E:/FastCAE/FastCAECodeBase/FITK_Apps/APPFlow/Tools/Win64/Eigen/include"
cmake --build build/solver_demo --config Release
.\build\solver_demo\Release\solver_demo.exe
```

## 结果对照

| 工况 | 跨中挠度（mm） | 跨中弯矩（kN·m） | 上缘 / 下缘应力（MPa） | 左 / 右支反力（kN） |
| --- | ---: | ---: | ---: | ---: |
| 跨中集中力 | −12.860 | 250.000 | −13.889 / +13.889 | 50.000 / 50.000 |
| 全跨均布荷载 | −16.075 | 250.000 | −13.889 / +13.889 | 100.000 / 100.000 |

挠度向上为正，应力受拉为正。弯矩分别用 `PL/4` 和 `qL²/8` 核对，挠度幅值分别用 `PL³/(48EI)` 和 `5qL⁴/(384EI)` 核对。

我在示例里复用 `BeamSolver::solve(project, caseName)` 分别求解两个工况。读取 `SolveResult` 前先检查 `status`。结果采用 SI 单位，打印时再换成 mm、kN·m、MPa 和 kN。调用方式见 [main.cpp](main.cpp)。
