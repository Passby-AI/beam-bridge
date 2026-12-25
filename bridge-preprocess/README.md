# 简支梁参数面板

跨径、材料、截面和荷载编辑放在 `BeamParameterPanel` 里。初始值沿用简支梁 Demo。点击「应用」后，面板发出 `parametersApplied(project, caseName)`，工况名为 `P` 或 `Q`，接收方可把参数副本写入当前工程。

## 本机运行

在仓库根目录使用 PowerShell。下面两处依赖路径可按安装位置调整。

```powershell
$qt = 'E:/Qt/5.14.2/msvc2017_64'
$env:Path = "$qt/bin;$env:Path"
cmake -S bridge-preprocess -B build/preprocess -G 'Visual Studio 18 2026' -A x64 "-DCMAKE_PREFIX_PATH=$qt" '-DBRIDGE_EIGEN_INCLUDE=E:/FastCAE/FastCAECodeBase/FITK_Apps/APPFlow/Tools/Win64/Eigen/include'
cmake --build build/preprocess --config Release
ctest --test-dir build/preprocess -C Release --output-on-failure
.\build\preprocess\Release\parameter_panel_preview.exe
```

把跨径改为 12 m 后点击「应用」，中间会显示右支座在 12 m、集中力在 6 m、均布荷载覆盖 0 至 12 m。切换两种荷载会保留各自的输入值。将截面高度改成 0 后点击「应用」，面板会选中该字段，预览继续显示上一次应用的工程。

接入主窗口时，将本目录加入 CMake，链接 `BridgeParameterPanel`，在右侧属性区放入 `BeamParameterPanel`，再把 `parametersApplied` 接到工程状态更新入口。当前的预览窗口提供了这一接法。
