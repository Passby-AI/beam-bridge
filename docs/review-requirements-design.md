# BeamBridge 需求与设计评审问题清单（初稿）

> **课程设计**：工程软件过程与质量课程设计（题目 2：梁桥受力分析软件开发与质量保障）｜第 2 组
> **评审主责**：李焰（`ui`：FastCAE 接入、设计主界面与交互；质量保障职责：需求与设计评审、验证界面操作）
> **编写日期**：2026-12-25 ｜ **状态**：静态交叉核查初稿（正式评审结论、整改期限与复核签字待评审会确认后实填）

---

## 1 评审依据与核查范围

本次需求与设计预审对照以下基线文档、公共源码与各模块远程分支实现展开静态核查：

- **交付版需求与设计说明书**：《BeamBridge 梁桥受力分析软件需求与设计说明书》（6 页 PDF，含封面与正文 `01/05～05/05`）
- **仓库 `main`（`d1bbc75`）文档与核心源码**：
  - [README.md](../README.md)
  - [总体架构](Architecture.md)
  - [接口约定](Interfaces.md)
  - [需求与设计说明书（仓库稿）](software-requirements-design.md)
  - [求解器设计](solver-design.md)
  - [BridgeTypes.h](../bridge-core/src/solver/BridgeTypes.h)、[BeamSolver.h](../bridge-core/src/solver/BeamSolver.h)、[BeamSolver.cpp](../bridge-core/src/solver/BeamSolver.cpp)、[BridgeModel.cpp](../bridge-core/src/solver/BridgeModel.cpp)
  - [根构建文件 CMakeLists.txt](../CMakeLists.txt)
- **各模块远程分支现状（核查时点 2026-12-25）**：
  - `origin/feat/ui-liyan`（`82612b8`）：`bridge-ui/` Qt Widgets 主界面框架
  - `origin/feat/solver-yaotianhui`（`c1db4ef`）：`bridge-preprocess/BeamParameterPanel` 简支梁 Qt 参数面板
  - `origin/feat/post-yangrui`（`bdab88e`）：`bridge-core/src/visualization/BridgeScene` 几何场景接口
  - `origin/feat/model-huminle`（`802561e`）：`models/` 标准与非法算例、校验脚本与参数设计文档
  - `origin/docs/integration-dingjianjie`：`bridge-project-io/` `BridgeModelIO` 与 `BridgeProjectController`

---

## 2 总体预审结论

### 2.1 已核对一致的基准项

1. **物理量、单位与符号约定一致**：输入使用工程单位（跨径/截面 `m`、弹性模量 `GPa`、密度 `kg/m³`、集中力 `kN`、均布荷载 `kN/m`、容许应力 `MPa`），求解内核内部统一换算至 SI；向上挠度为正、下缘受拉弯矩为正、正应力受拉为正、竖向支座反力向上为正。
2. **首轮验收基准理论值一致**：针对 `L = 10 m` 简支梁（`E = 30 GPa`，矩形截面 `0.3 m × 0.6 m`，`I = 0.0054 m⁴`，`W = 0.018 m³`，关闭自重）：
   - 工况 `Q`（全跨均布 `20 kN/m`）：理论跨中弯矩 `+250 kN·m`、理论跨中挠度 `−16.075103 mm`、跨中下缘应力 `+13.888889 MPa` / 上缘 `−13.888889 MPa`、两端支座反力各 `+100 kN`；
   - 工况 `P`（跨中集中力 `100 kN`）：理论跨中弯矩 `+250 kN·m`、理论跨中挠度 `−12.860082 mm`、跨中下缘应力 `+13.888889 MPa` / 上缘 `−13.888889 MPa`、两端支座反力各 `+50 kN`，且 `x = 5 m` 处剪力保留左右两行突变值 `+50 kN` 与 `−50 kN`。
   > 注：以上为理论对照值，不替代桌面端联调实测结论。

### 2.2 影响 V1.0 联调的核心风险

- **命名与文件 `schema` 曾发生跨模块分裂**（现已明确统一为 `BeamBridge` 与 `BeamBridge/1.0`，见 R-01，待剩余文档与集成模块同步落地）；
- **桌面端架构边界与 FastCAE SDK 承诺存在断层**（见 R-02）：说明书承诺使用 FastCAE SDK 开发前处理与后处理，但当前各分支均为纯 Qt Widgets / 无界面 C++ 实现，且主界面、集成层与前处理面板尚未收敛到单一 `Bridge::Project` 状态源；
- **需求编号、校验细节与分支基线存在偏差**（见 R-03～R-09），需在评审会上明确整改责任与冻结口径。

---

## 3 问题清单（R-01 ～ R-10）

严重程度沿用[需求与设计说明书（仓库稿）](software-requirements-design.md)口径：`S1` 阻断/数据契约冲突、`S2` 主要功能或接口不一致、`S3` 次要遗漏或配置风险、`S4` 表达与排版建议。

| 编号 | 严重度 | 评审对象 | 问题描述与依据 | 改进建议 | 建议责任人 | 整改状态 |
| --- | --- | --- | --- | --- | --- | --- |
| **R-01** | **S1** | PDF 3.2 节、模型算例、集成层与主界面 | **工程文件 `schema` 与项目名称跨模块不一致。** 团队已于 2026-12-25 通知统一项目名为 `BeamBridge`、工程文件 `schema` 为 `BeamBridge/1.0`（保留 `BridgeCore`、`BridgeModelIO` 命名不变）。目前 `feat/model-huminle` 算例与 `feat/ui-liyan`（提交 `82612b8`）已完成同步，但 PDF 3.2 节与 `docs/integration-dingjianjie` 中的 `BridgeModelIO::SCHEMA_ID` 仍为 `BridgeCAE/1.0`，联调时将触发 `E006` 拒载。 | 将 PDF 3.2 节、`BridgeModelIO::SCHEMA_ID` 及相关测试/文档统一修改为 `BeamBridge` 与 `BeamBridge/1.0`，并将冻结后的 `schema` 写入 [Interfaces.md](Interfaces.md)。 | 陈晨、丁健杰（李焰、胡敏乐已完成各自模块同步） | 整改中 |
| **R-02** | **S1** | PDF 2.1 / 2.3 节、桌面端集成架构 | **“FastCAE SDK 接入”表述与各分支实际实现脱节，且存在多套工程状态容器。** PDF 2.3 节声明“使用 FastCAE SDK 开发前处理、后处理部分”，但当前仓库无 APPFlow SDK 接入模块：`bridge-ui` 为独立 `QMainWindow` 并自带 `BridgeUI::ProjectDocument` 读写 JSON，未接入丁健杰的 `BridgeProjectController`；`bridge-preprocess/BeamParameterPanel` 为纯 `QWidget`，与 `bridge-ui/PropertyPanel` 各自独立；`feat/post-yangrui` 也记录宿主中央视图接口尚未确认。 | 1）评审会明确 V1.0 交付形态（独立 Qt Widgets 桌面程序 vs FastCAE APPFlow 宿主接入），若无可用 SDK 则如实修正 PDF 2.3 节表述；2）主窗口移除重复的 JSON 读写容器，统一改接 `BridgeProjectController`；3）冻结右侧前处理面板与主窗口的嵌入接口。 | 李焰、陈晨、丁健杰、姚天慧、杨瑞 | 待评审拍板 |
| **R-03** | **S2** | PDF 1.3 / 5.3 节 vs [software-requirements-design.md](software-requirements-design.md) | **两版说明书的功能编号、算例范围与质量指标不统一。** PDF 功能需求编号为 `F-01～F-07`，仓库 V0.9 稿为 `F-01～F-10`（编号错位导致测试用例无法精确追溯）；PDF 未列出 V-003（悬臂梁）/V-004（两跨连续梁）理论基准，未区分 V1.0（≤1%）与 V2.0（≤0.1%）精度梯度及竖向力平衡残差 ≤1e-6；PDF 2.3 节写独立验证使用 `Clang 22.1.8`，而 [README.md](../README.md) 写 `g++ / Visual Studio 2022`。 | 明确正式基线文档（推荐以最新交付版 PDF 结构为主线），同步更新仓库文档中的 `F-01～F-07` 编号，并在评审结论中确认 V1.0/V2.0 验收算例与指标口径。 | 陈晨、李焰 | 待整改 |
| **R-04** | **S2** | PDF 1.3(F-02) / 3.1 / 4.1 节、`BeamParameterPanel`、`PropertyPanel` | **前处理面板实现与需求存在缺口。** PDF 要求编辑跨径、弹性模量、截面和**网格密度**，**实时显示截面特性（A、I、W）**，提供**取消**丢弃临时副本，并区分“简支梁模板”与“独立坐标导入模型（不自动移动支座与荷载）”。`feat/solver-yaotianhui` 的 `BeamParameterPanel` 缺少网格密度、A/I/W 显示、取消按钮与 `setProject()`，且每次 `apply()` 基于硬编码简支梁重建，会覆盖导入模型；`bridge-ui` 的 `PropertyPanel` 尚未接入荷载工况切换/编辑与 A/I/W 显示。 | 统一前处理面板规范：补充 `setProject(const Bridge::Project&, const QString& caseName)`、网格密度、`A/I/W` 派生只读显示、“取消”恢复原副本逻辑，以及模板模式与导入模型的编辑边界。 | 姚天慧、李焰 | 待整改 |
| **R-05** | **S2** | [BridgeTypes.h](../bridge-core/src/solver/BridgeTypes.h)、[BeamSolver.cpp](../bridge-core/src/solver/BeamSolver.cpp)、[solver-design.md](solver-design.md) | **求解内核校验逻辑与文档存在 5 处细节偏差：** 1）`Project::hasSection` 在 `BeamSolver::validate()` 与 `computeSectionProperties()` 中未被检查；2）`validate()` 未校验 `n_elem_per_m` 与工况名唯一性，导致预检通过而 `solve()` 报 `E002`；3）文档列出“矩形/工字形/自定义截面”，代码 `SectionType` 仅实现 `Rect/Custom`；4）[BeamSolver.cpp](../bridge-core/src/solver/BeamSolver.cpp) 支座坐标越界返回 `E003_InvalidLoad` 而非参数错 `E002`；5）`Sample::VRight_N` 头文件注释为“集中力右极限”，但实际赋值恒等于 `V_N`（注释易误导调用方）。 | 在 `validate()` 补齐 `n_elem_per_m`、工况名唯一性及 `hasSection` 检查（或清理冗余标志）；明确工字形截面移至后续扩展；确认支座越界错误码归类并修正 `VRight_N` 头文件注释。 | 姚天慧 | 待整改 |
| **R-06** | **S2** | PDF 2.2 / 4.3 节、`BridgeScene`、`CentralWorkspace` | **后处理几何场景与结果曲线窗口接口尚未冻结。** `feat/post-yangrui` 的 `BridgeVisualization::buildScene` 当前只接受基本工况（不支持组合工况与自重标注），且尚未与 `bridge-ui/CentralWorkspace` 对接渲染；结果曲线窗口（挠度/上下缘应力曲线、截面读数、集中力双值剪力展示、结果过期 `E007` 提示）尚无冻结 Qt 接口。 | 由 `ui` 与 `post` 冻结两套接口：1）模型视图直接消费 `BridgeVisualization::Scene`；2）结果窗口提供 `setResult(const Bridge::SolveResult&)`、`markStale(const QString& reason)`、`clear()`。 | 杨瑞、李焰 | 待整改 |
| **R-07** | **S3** | PDF 第 3 页（3.3 节末） | **文档末尾引用项缺少仓库文件路径。** 写为“接口依据为 公共数据类型、求解接口 和 模块接口约定”，仅保留纯文本样式，评审与交叉测试人员无法直接定位。 | 在括号中补全相对路径：`bridge-core/src/solver/BridgeTypes.h`、`BeamSolver.h`、`docs/Interfaces.md`。 | 陈晨 | 待整改 |
| **R-08** | **S3** | PDF 3.3 / 4.3 / 5.3 节 | **导出表头、并发求解策略与零参考量容差待补全。** 1）PDF 4.3 未给出精确 CSV 英文表头（[Interfaces.md](Interfaces.md) 已约定为 `case,x_m,w_mm,M_kNm,V_kN,sigma_bottom_MPa,sigma_top_MPa`）；2）PDF 3.3 描述计算期间切换工况防迟到结果覆盖（隐含异步求解），而当前 `BeamSolver::solve` 为同步调用；3）PDF 5.3 未给出零参考量的具体绝对容差值（如 `1e-6`）。 | 在说明书补充精确 CSV 列名，明确 V1.0 采用同步求解（求解期间禁用切换）或异步线程+版本令牌机制，并明确零参考量绝对容差标准。 | 陈晨、丁健杰、胡敏乐 | 待整改 |
| **R-09** | **S3** | 远程分支 `feat/solver-yaotianhui`、`docs/integration-dingjianjie` | **配置基线过期存在合入回退风险。** 核查两个分支相对当前 `main` 的差异，均包含删除根 [CMakeLists.txt](../CMakeLists.txt) 与 [Interfaces.md](Interfaces.md)、重新引入已移除的旧 Web 原型 `beam-bridge-analyzer/` 目录的变更。 | 提醒两分支在发起 PR 前先同步最新 `origin/main` 并清理旧目录，防止合并时破坏主线构建与接口文档。 | 姚天慧、丁健杰、陈晨 | 待整改 |
| **R-10** | **S4** | PDF 封面、第 2 页（2.3 节）、第 5 页（5.3 节） | **排版与版本标识细节：** 1）封面/页眉缺具体版本号与修订日期；2）第 2 页“使用FastCAE SDK开发”缺少中英文空格；3）第 5 页“责任人，整改措施和复核结论”逗号建议改为顿号。 | 修订说明书时同步补齐版本号/日期并修正标点与空格。 | 陈晨 | 待整改 |

---

## 4 需在评审会上冻结的 4 项关键决策

1. **桌面端架构路线（关联 R-02）**：V1.0 采用独立 Qt 5.14.2 Widgets 主窗口（`bridge-ui` + `BridgeProjectController` + `BeamParameterPanel` + `BridgeVisualization`）联调交付，还是必须接入 FastCAE APPFlow 宿主并由谁提供本地 SDK 验证环境？
2. **统一 `schema` 落地时间点（关联 R-01）**：确认说明书 PDF 与 `BridgeModelIO` 完成 `BeamBridge/1.0` 同步的截止时间，避免阻塞 `models/` 联调验证。
3. **跨模块 Qt 接口冻结（关联 R-02、R-04、R-06）**：
   - `MainWindow` 接入 `BridgeProjectController` 替代独立 `ProjectDocument`；
   - 前处理面板统一输出 `Bridge::Project` + `caseName` 并支持 `setProject(...)`；
   - 后处理结果窗口统一接收只读 `Bridge::SolveResult` 与过期通知（`E007`）。
4. **文档基线与需求追溯（关联 R-03）**：确认正式验收以 `F-01～F-07` 为准，并统一各模块测试报告与交叉测试手册的需求编号映射。

---

## 5 正式评审会签与复核记录（待评审会实填）

| 项目 | 记录内容 |
| --- | --- |
| 评审会议时间与方式 | _待填_ |
| 参会人员 | _待填（建议覆盖 pm / ui / model / solver / post / integration）_ |
| 评审结论（通过 / 附条件通过 / 不通过） | _待填_ |
| S1/S2 问题整改截止时间 | _待填_ |
| 复核人与复核结论 | _待填_ |
