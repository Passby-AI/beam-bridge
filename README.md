# BeamBridge

> 基于 FastCAE 的线弹性梁桥静力分析软件：比较不同荷载工况下的挠度、弯矩、剪力与弯曲正应力，并用解析解验证。

**项目状态**　需求与设计阶段（V0.9 评审稿）+ **求解内核已实现并自测通过**。当前仓库有两块可运行内容：① **Web 前端原型（mock 占位数据）**；② **`bridge-core/` 求解内核（纯 C++ + Eigen，94 项控制台自测通过）**。**FastCAE APPFlow 桌面模块 `BridgeCAE` 的界面/操作器/导出集成尚未完成，Web 原型也尚未接入真实求解内核。**

![BeamBridge Web 前端原型实际页面截图（mock 数据）](docs/assets/prototype-ui.png)

*图：`beam-bridge-analyzer` 的真实页面渲染。示意图、表格、曲线和 CSV 导出可以操作，但页面数字是 `mock_data.json` 的固定占位值，不随参数重新计算，不代表真实求解结果。*

## 为什么做这个项目

同一座梁桥在不同荷载下可能出现相同的最大弯矩，却有不同的挠度和支座反力。本项目在保持跨径、材料、截面和支承一致的前提下切换工况，给出可对照理论解的结果，用于课程设计中的算法验证、教学和方案性复核——**不作为实际桥梁整体安全判定依据**。

课程设计题目：**梁桥受力分析软件开发与质量保障**（工程软件过程与质量，7 天 / 6 人）。除功能开发外，同时保留需求、设计、评审、测试、缺陷清单及 V1.0 → V2.0 的质量改进记录。

## 现在能做什么

| 能力 | 当前状态                     | 说明 |
| --- | --- | --- |
| Web 原型界面 | ✅ 可打开 | 纯 HTML/CSS/JavaScript，无后端依赖；默认加载 `simply_supported` 工况 |
| 表单输入检查 | ✅ 原型可用 | `L > 0`、`EI > 0`、`P ≠ 0`、`a ∈ [0, L]`，不通过给出提示 |
| 示意图与图表 | ⚠️ 仅界面演示 | 梁/支座/集中荷载示意图会随输入更新；弯矩图、剪力图与结果表来自 mock 数据 |
| CSV 导出 | ⚠️ 导出的是 mock 表格 | 文件为 `beam_bridge_results.csv`，不代表计算结果 |
| **求解内核（bridge-core）** | ✅ 已完成并自测 | Euler–Bernoulli 梁单元（w、θ），集中力/均布/自重/组合、简支/悬臂/连续梁、反力/内力/挠度/应力、限值判定、E001～E005 错误码；`bridge-core/README.md` 有构建与实测证据，**94 passed, 0 failed** |
| 真实求解接入界面、FastCAE 桌面端、3D 云图 | ❌ 未完成 | 桌面端（成员 2/5/6）与内核对接待集成；Web 原型仍用 mock；见[需求与设计说明书](docs/software-requirements-design.md) |

**目标功能（规划中，编号对应需求文档）**：F-01 参数化模型（简支/悬臂/连续梁）· F-02 `.bridge.json` 导入导出 · F-03 材料与截面（A、I、W）· F-04 集中力/区间均布/自重/组合工况 · F-05 梁单元求解与安全判定 · F-06 2D 曲线、结果表与 3D 变形云图 · F-07 CSV/报告导出与结果过期保护 · F-08 非法输入、约束不足和求解失败处理。

## 快速开始 A：求解内核（`bridge-core`，真实计算）

前置：Windows x64、MSVC（VS 2026 工具链）、CMake、Eigen 3.4.0 头文件（随课设 FastCAE 的 `APPFlow/Tools/Win64/Eigen/include`，已在本机验证，无需联网）。

```bat
cd bridge-core
build_msvc.bat
```

实测输出末行：`94 passed, 0 failed`。也可手动 `cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DBRIDGE_EIGEN_INCLUDE="E:/FastCAE/FastCAECodeBase/FITK_Apps/APPFlow/Tools/Win64/Eigen/include"` → `cmake --build build --config Release` → `build\Release\solver_tests.exe`。详细接口、单位与实测结果见 [`bridge-core/README.md`](bridge-core/README.md) 和 [`bridge-core/tests/复核记录_求解器自测.md`](bridge-core/tests/复核记录_求解器自测.md)。

## 快速开始 B：Web 原型（mock 数据，仅界面演示）

前置条件：现代浏览器（Edge / Chrome / Firefox）。无需安装依赖，无需联网，也无需先安装 FastCAE。

```bash
git clone https://github.com/Passby-AI/beam-bridge.git
cd beam-bridge
```

**方式一：直接打开**（Windows）

```bat
start beam-bridge-analyzer/src/frontend/index.html
```

也可在文件管理器中双击 `index.html`。macOS 用 `open beam-bridge-analyzer/src/frontend/index.html`。

**方式二：本地静态服务器**（任选其一，Python 仅用于提供文件服务）

```bash
python -m http.server 8000 --directory beam-bridge-analyzer/src/frontend
```

浏览器打开 <http://localhost:8000/index.html>，然后点“执行受力分析”或“重置默认算例”。

页面底部状态显示 **`分析完成：ok (内置 mock 数据)`** 或 **`ok (mock data)`**，这是当前原型成功的标志，也是 `USE_MOCK` 的提示。它不是求解完成的通知。

![BeamBridge 目标总体架构：当前 Web mock 原型与待实现 FastCAE 桌面端](docs/assets/architecture.png)

*目标架构与现状的区别：蓝色部分是目前仓库中的 Web mock 原型；FastCAE APPFlow、`BridgeCore`、`BeamSolver` 等为规划中的桌面实现（详见需求与设计说明书第 4 节及 `docs/solver-design.md`）。*

## 使用示例与当前原型的参数

默认示例为简支梁，L = 10 m，EI = 200000 kN·m²，跨中集中力 P = 100 kN，a = 5 m。当前页面固定展示的 mock 摘要为：最大弯矩 250 kN·m（x = 5 m）、最大剪力 50 kN、最大挠度 10.42 mm，两端反力 50 / 50 kN。

> 这些数值是 `beam-bridge-analyzer/src/frontend/data/mock_data.json` 的占位示例。修改 EI、P 或 a 后，示意图会变化，但结果表/曲线仍返回同一组 mock 数据。**不能用它验证软件数值正确性，也不能将其抄作测试通过记录。**

| 参数（页面字段 id） | 含义 | 原型默认值 | 单位 | 当前原型校验规则 |
| --- | --- | --- | --- | --- |
| `beamType` | 梁型：`simply_supported` 简支 / `cantilever` 悬臂 | `simply_supported` | — | 下拉选择 |
| `spanLength` | 计算跨径 L | 10 | m | 有限数且 > 0 |
| `eiValue` | 抗弯刚度 EI | 200000 | kN·m² | 有限数且 > 0 |
| `loadValue` | 集中荷载 P | 100 | kN | 有限数且 ≠ 0 |
| `loadPos` | 荷载位置 a | 5 | m | 有限数且 ∈ [0, L] |

配置位置：`beam-bridge-analyzer/src/frontend/js/bridgeApi.js` 的 `BridgeApi.USE_MOCK = true`（当前没有可用后端）；`ENDPOINT = "/api/analyze"` 仅是预留接口路径，**没有对应服务**。前端目录中的 `docs/*.md` 和空测试文件是骨架占位，不是已完成的设计或测试报告。

### FastCAE 目标版本的构建与运行

当前仓库**没有** `BridgeCAE` 的 C++ 源代码、qmake 工程或可执行程序，因此不提供“复制即可构建”的命令，以免误导。目标环境为 Windows x64、FastCAE 开源版 APPFlow、Qt 5.14.2（msvc2017_64）、MSVC 与 qmake/jom，使用 VTK 9.0、Eigen 3.4.0、qwt 6.2.0。首次联调后将在本文件补上经实测的依赖、安装、构建和启动步骤；技术依据见[求解器设计](docs/solver-design.md)与[需求与设计说明书](docs/software-requirements-design.md)第 6 节。

## 工程计算如何验证（设计目标，尚未执行软件实测）

统一参数：E = 30 GPa，矩形截面 0.3 m × 0.6 m（I = 0.0054 m⁴，W = 0.018 m³，EI = 1.62×10⁸ N·m²），不计自重，向下载荷输入为正。

| 编号 | 结构与荷载 | 理论对照值（挠度取向上为正的带符号值） |
| --- | --- | --- |
| V-001 | 简支 10 m，全跨均布 20 kN/m | 跨中 −16.075103 mm；两端反力各 100 kN；跨中弯矩 +250 kN·m；下缘应力 +13.889 MPa |
| V-002 | 简支 10 m，跨中集中 100 kN | 跨中 −12.860082 mm；两端反力各 50 kN；跨中弯矩 +250 kN·m |
| V-003 | 悬臂 5 m，自由端集中 50 kN | 端部 −12.860082 mm；根部弯矩 −250 kN·m；固定端反力 50 kN、反力偶 +250 kN·m |
| V-004 | 两跨连续 2 × 10 m，全跨均布 20 kN/m | 中支点弯矩 −250 kN·m；反力 75 / 250 / 75 kN；每跨最大挠度约 −6.686570 mm |

验收目标：V1.0 数值相对误差 ≤1%，V2.0 目标 ≤0.1%；竖向力平衡相对残差 ≤1e-6；V-001 划分 100 单元单次求解目标 ≤50 ms（不含绘图）。完整的公式、符号约定、边界与异常、验证步骤见 [`docs/solver-design.md`](docs/solver-design.md)，**当前所有数值为理论/参考值，不是 BridgeCAE 软件实测结果**。

## 文档地图

| 文档 | 内容 | 状态 |
| --- | --- | --- |
| [软件需求与设计说明书 · Markdown](docs/software-requirements-design.md) | 背景/目标、用户场景、F/N/Q/D 需求、质量指标、总体架构与模块、业务/接口/单位约定、路线、进度与质保 | V0.9 评审稿，已整合前期调研与方案 |
| [软件需求与设计说明书 · DOCX](docs/software-requirements-design.docx) / [PDF](docs/software-requirements-design.pdf) | 同一内容的课程提交版（排版稿） | 评审稿 |
| [docs/solver-design.md](docs/solver-design.md) | 求解器选型、Euler–Bernoulli 梁单元原理、输入/输出字段、理论算例与验证方案 | 求解器职责 V0.9 |
| [docs/Architecture.md](docs/Architecture.md) | 前期总体业务流与模块交接约定 | 既有，保留原样 |
| [模块详细设计文档.md](模块详细设计文档.md) | 前期通用模块划分（部分命名/接口为草案） | 既有；与正式实现的映射见本文档附录 B |
| [AGENTS.md](AGENTS.md) | Git 分支、提交、协作与验证规范 | 团队约定，必须遵守 |

> 文档一致性与未决问题（例如 `Architecture.md` 首轮简支范围与需求多梁型的差异、旧模块命名映射）在需求说明书附录 B 集中说明；本文档不修改他人的设计文件。

## 项目结构

```text
beam-bridge/
├── README.md                               # 项目入口（本文件）
├── AGENTS.md                               # 团队 Git / 协作 / 验证规范
├── 模块详细设计文档.md                       # 前期模块划分草案（保留）
├── docs/
│   ├── software-requirements-design.md      # 需求与设计说明书（源稿）
│   ├── software-requirements-design.docx    # 需求与设计说明书（排版稿）
│   ├── software-requirements-design.pdf     # 需求与设计说明书（预览/提交）
│   ├── solver-design.md                     # 求解器设计（成员 4）
│   ├── Architecture.md                      # 前期总体架构（保留）
│   └── assets/
│       ├── prototype-ui.png                 # 当前 Web 原型的实际渲染截图
│       ├── architecture.png                 # 目标分层架构
│       ├── solve-flow.png                   # 求解数据流与异常分支
│       └── schedule.png                     # 7 天进度计划
└── beam-bridge-analyzer/                    # 现状：Web mock 原型骨架
    ├── src/frontend/index.html              # 入口页面（直接打开即可）
    ├── src/frontend/js/                     # validator / bridgeApi / canvas / chart / export / app
    ├── src/frontend/data/mock_data.json     # 固定占位数据
    ├── docs/                                # 空模板（团队协作占位）
    └── tests/frontend/                      # 测试骨架（当前未实现真实测试）
```

## 配置与数据状态说明

| 配置/状态 | 位置 | 当前值/行为 |
| --- | --- | --- |
| 使用 mock 数据 | `src/frontend/js/bridgeApi.js` | `USE_MOCK = true`；`analyze()` 先尝试 `fetch('./data/mock_data.json')`，失败时回退内置 `DEFAULT_MOCK_DATA`（直接以 `file://` 打开时走回退） |
| 分析接口占位 | 同上 | `ENDPOINT = "/api/analyze"`，仅当 `USE_MOCK=false` 时调用；**仓库没有该后端** |
| 默认输入 | `src/frontend/index.html` / `js/app.js` | 简支梁；10 m；EI = 200000 kN·m²；P = 100 kN；a = 5 m |
| 目标数据文件 | 尚未实现 | `.bridge.json`（schema `BridgeCAE/1.0`），字段/校验见 `docs/solver-design.md` 第 3 节 |
| 关键符号/单位 | 设计约定 | 核 SI（m、N、Pa、rad）；界面 m、GPa、kg/m³、kN、kN/m、mm、MPa；w 向上为正，M 下缘受拉为正，反力向上为正 |

读取 `USE_MOCK=false` 的结果需要真实后端；目前请保持 `true`，不要将占位输出用于设计或报告结论。

## 参与开发与提交

1. 从最新 `main` 新建个人分支：`<type>/<role>-<initials>`，例如 `docs/solver-yaotianhui`、`feat/ui-ly`；只允许约定 role：`pm/ui/model/solver/post/integration`。
2. 只提交本人当前任务涉及的文件；不要提交构建产物、本机配置、密钥或他人的修改。遇到无关改动先隔离，不覆盖。
3. 提交信息：`<type>(<role>): <中文描述>`，type 用 `docs/feat/fix/test/chore`。示例：`docs(solver): 编写求解器选型与初步验证方案`。
4. 推送个人分支并创建 Pull Request；由组长审核后合并到 `main`。不要擅自合并、强制推送或改写他人历史。
5. 改动前先 `git status --short --branch`，阅读 [`AGENTS.md`](AGENTS.md)；文档检查链接/单位/符号，功能改动给出对应验证，未验证项如实记录。

当前可直接运行的有两块：① 浏览器前端原型（mock），修改 `src/frontend/` 后刷新页面即可自检；② `bridge-core/` 求解内核与 94 项控制台自测（`bridge-core/build_msvc.bat`）。`BridgeCAE` 桌面界面/操作器/导出代码尚未建立，Web 原型尚未接真实求解内核；整机端到端与正式评审/测试用例执行仍待完成，不能声称已完成。

## 计划与里程碑

7 天计划：第 1～3 天需求/调研/架构、模块骨架与最小验证；第 3 天冻结 V1.0；第 4 天两次正式评审；第 5 天 18 个用例 + V-001～V-004 + 组间交叉测试；第 6 天缺陷修复/回归并冻结 V2.0；第 7 天交付。详见需求说明书第 6 节、求解器设计第 4 节以及[进度图](docs/assets/schedule.png)。**图与表均为计划，实际进展以 Git 提交/评审/测试记录为准。**

## 许可证与第三方

本课程设计仓库尚未声明独立开源许可证；引用或复用第三方代码/模型时请注明来源并遵守各自许可（FastCAE BSD 3-Clause、Qt/VTK/Eigen/qwt/OCC 等按各自许可）。当前仓库不含从第三方拷贝的代码片段；`docs/solver-design.md` 中的 CalculiX/OpenSees 仅为调研比较，未集成。

## 接下来

- 先读：[软件需求与设计说明书](docs/software-requirements-design.md) → [求解器设计](docs/solver-design.md) → [团队规范](AGENTS.md)
- 想了解整体路线：看[目标架构图](docs/assets/architecture.png)与[7 天进度图](docs/assets/schedule.png)
- 发现问题：在 <https://github.com/Passby-AI/beam-bridge/issues> 提单；参与开发请按 `AGENTS.md` 从 `main` 建个人分支并提交 PR（由组长审核合并）。
