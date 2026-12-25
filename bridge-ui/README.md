# BridgeUI（Qt 桌面主界面模块）

本目录实现 Issue #3 要求的 BeamBridge Qt Widgets 主界面布局与基础工程交互功能，作为桌面端主窗口框架，预留前处理参数编辑、集成层 `BridgeService`、求解内核 `BridgeCore` 与后处理可视化的接入点。

## 界面布局与功能

- **顶部菜单栏**：文件、编辑、视图、建模、分析、结果、帮助
- **文件菜单与快捷键**：新建工程（`Ctrl+N`）、打开工程（`Ctrl+O`）、保存工程（`Ctrl+S`）、另存为（`Ctrl+Shift+S`）、关闭当前工程（`Ctrl+W`）、退出（`Ctrl+Q`）
- **中央工作区**：预留“桥梁模型视图”（含跨径与支座示意预览）及“计算结果视图（预留）”
- **左侧状态栏**：展示当前工程及几何、材料/截面、支座、荷载工况、结果层级对象
- **右侧属性栏**：预留模型参数与属性编辑区域（临时副本编辑、应用校验、取消恢复原值，字段旁标注单位）
- **底部终端窗口**：记录带时间戳的基本操作日志与状态提示，支持一键清空
- **基础交互**：窗口标题动态显示当前工程名与未保存标记（`*`）；关闭工程/切换工程/退出窗口存在未保存修改时弹出“保存 / 不保存 / 取消”提示；各侧边面板支持调整大小、浮动、显示及隐藏（可在“视图”菜单切换或恢复默认布局）

## 构建与测试

需要 CMake 3.16+、支持 C++17 的编译器与 Qt 5 Widgets（Windows 下推荐使用 MSVC 与 Qt 5.14.2 / 5.15.x）。请通过 `CMAKE_PREFIX_PATH` 传入本机 Qt5 安装目录，勿在构建文件中硬编码个人路径。

```powershell
$QtPrefix = "C:/path/to/Qt5"
cmake -S bridge-ui -B build/bridge-ui -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$QtPrefix"
cmake --build build/bridge-ui --config Release

# 运行自动化界面测试（无头模式）
Push-Location build/bridge-ui
$env:PATH = "$QtPrefix/bin;$env:PATH"
ctest -C Release --output-on-failure -V
Pop-Location
```

启动桌面程序：

```powershell
$env:PATH = "$QtPrefix/bin;$env:PATH"
.\build\bridge-ui\Release\BeamBridge.exe
```

## 与其他模块的衔接约定

- 工程文件采用 UTF-8 编码的 `.bridge.json`（`schema: "BeamBridge/1.0"`），与 `models/` 中的标准算例格式保持兼容。
- 界面层不包含有限元求解实现，后续联调阶段将由集成层 `BridgeService` 接管工程状态与 `BridgeCore::BeamSolver` 调用，后处理模块替换“计算结果视图（预留）”页签内容。
