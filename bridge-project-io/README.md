# bridge-project-io —— 工程数据管理与 `.bridge.json` 读写

职责：integration（成员 6 丁健杰）；界面文件操作由 ui（成员 2 李焰，Issue #3）调用本模块完成。

本模块直接读写 `bridge-core/src/solver/BridgeTypes.h` 的 `Bridge::Project`，不另建数据结构；文件格式为 `BridgeCAE/1.0`（字段与校验规则与 `models/`、`tools/check_bridge_json.py`、`docs/model-parameter-loadcase-design.md` 对齐）。单位沿用工程输入单位（m、GPa、kg/m³、kN、kN/m、MPa），SI 换算仍只在 `BeamSolver` 内发生。

## 结构

```text
bridge-project-io/
├── CMakeLists.txt                 # BridgeProjectIO（纯 C++17）+ 可选 BridgeProjectController（Qt5）
├── src/
│   ├── Json.h/.cpp                # 最小 RFC 8259 JSON 解析/序列化，无第三方依赖
│   ├── Sha256.h/.cpp              # SHA-256，用于 modelVersion / caseKey（E007）
│   └── BridgeModelIO.h/.cpp       # 读写、格式校验、异常处理、版本键、原子保存
├── qt/
│   └── BridgeProjectController.h/.cpp  # Qt 适配层：新建/打开/保存/另存为 + 结果过期信号
├── tests/
│   └── project_io_tests.cpp       # 控制台自测（无 GoogleTest，CTest 注册）
└── docs/
    └── ui-integration.md          # 给主界面（李焰）的接线说明
```

## 构建与自测

**纯 C++ 核心**（需要 CMake 3.16+、C++17 编译器和 Eigen 3.4 头文件，因为 `bridge-core` 目标需要 Eigen；本模块本身不依赖 Qt 或第三方 JSON 库）：

```powershell
cmake -S bridge-project-io -B build-io -DBRIDGE_EIGEN_INCLUDE="D:/path/to/eigen-3.4.0" -DCMAKE_BUILD_TYPE=Release
cmake --build build-io --config Release
ctest --test-dir build-io -C Release --output-on-failure
```

若团队已合入 `models/`，可用真实算例追加交叉校验：

```powershell
build-io/Release/project_io_tests.exe models    # Linux/macOS: ./build-io/project_io_tests models
```

**启用 Qt 适配层**（课程环境 Qt 5.14.2 / MSVC；打开 `-DBRIDGE_WITH_QT=ON`）：

```powershell
cmake -S bridge-project-io -B build-io-qt -DBRIDGE_WITH_QT=ON `
      -DCMAKE_PREFIX_PATH="D:/path/to/Qt/5.14.2/msvc2017_64" `
      -DBRIDGE_EIGEN_INCLUDE="D:/path/to/eigen-3.4.0"
cmake --build build-io-qt --config Release
```

在根 `CMakeLists.txt` 接入本模块前需按 `AGENTS.md` 确认；目前本模块自带构建入口，与 `bridge-preprocess/` 的组织方式一致。

## 公共 API（`BridgeModelIO`）

| 方法 | 行为 |
|---|---|
| `readFile(path, out, &metaJson, &warnings)` | 解析并校验到临时 `Project`，成功后才替换 `out`；失败保留原工程并返回 E001～E006；保留 `meta` |
| `writeFile(path, project, metaJson)` | 保存前先校验，写入临时文件后原子替换目标；失败不破坏原文件 |
| `validateText(text)` / `validate(root)` | 与读写共用同一套字段、版本、范围、引用和约束校验 |
| `toJson(project, metaJson)` | 序列化为 UTF-8 `.bridge.json` 文本，`double` 用最短往返 `%g` 写出（如 `0.3`、`9.81`） |
| `canonicalModel` / `modelVersion` / `caseKey` | 规范化模型字段 SHA-256 与「模型+工况」键，供集成层执行 E007 过期保护 |
| `equals(a, b)` | 序列化字段逐项比较，用于保存→重开一致性检查 |

错误码与字段路径见 `validate()` 实现和 `docs/ui-integration.md`；`E006` 用于 schema 不符、JSON 语法/UTF-8 错误、未知字段与文件读写失败，`E004` 用于仅一个 Roller 且无固定端的机构模型。

## 验证状态（如实记录）

- 本机（2026-12-25）**无 CMake / C++ 编译器 / Qt / Eigen**，因此 C++ 目标与 Qt 适配层**尚未在本机编译运行**；需在有课设工具链的机器上执行上述构建命令并回填实测输出。
- 纯 Python 对照实现 `tools/bridge_data_manager.py` 与 13 项自动化测试沿用于离线字段核对；其规范化数与 `BridgeModelIO` 统一使用 `%.17g`，版本键口径一致。
- 与李焰主界面（Issue #3）的端到端打开/保存/另存为联调、与 `models/` 全部算例的 C++ 往返核对均**待执行**。
