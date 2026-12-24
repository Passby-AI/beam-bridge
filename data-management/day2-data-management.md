# Day2 数据管理与集成接口说明（成员 6 · 丁健杰）

- **对应阶段**：《软件需求与设计说明书》第 7 节「第 2 天：搭建环境，打通命令、面板、建模与校验 → 可运行的基础模块」；仓库版说明书 6.4 第 2 天交付项「JSON 往返与非法文件示例」。
- **职责范围**：软件功能集成、数据管理（F-02、F-07、F-08 的数据侧）；缺陷管理、质量评价及改进的记录口径。
- **事实边界**：本次交付的是**离线可运行的数据管理参考实现**（Python 3 标准库），用于冻结 `.bridge.json` 字段、错误码、版本键和导出单位口径；**不是** FastCAE APPFlow 内的 C++ `BridgeModelIO`，也**未做**桌面端命令→面板→求解→导出端到端联调。本机无 FastCAE / Eigen / CMake 环境，C++ 集成与编译未执行。

## 1. 与团队模块的交接

| 对象 | 负责人 | 交接内容 | 当前状态 |
|---|---|---|---|
| `bridge-core/src/solver/BridgeTypes.h` | 成员 4 | `Project` / `SolveResult` / `ErrorCode` 是字段与单位唯一基准，本工具逐字段对齐 | 已入库，`94 passed, 0 failed` 自测 |
| C++ `BridgeModelIO`、模型/工况校验 | 成员 3 | 按第 2 节 schema 与第 3 节错误码实现；本工具的 `examples/` 可作为解析回归输入 | C++ 实现待开发 |
| Ribbon / 操作器 / 属性面板 | 成员 2 | 模型变更后刷新版本键；操作器提交前调用校验，失败原子保留原工程 | 待开发 |
| 曲线 / 3D 云图 / 结果面板 | 成员 5、成员 6 | 仅消费 `SolveResult`；导出前核对 `modelVersion` / `caseKey` | 待开发 |
| 数据管理参考实现（本文） | 成员 6 | `tools/bridge_data_manager.py`、`examples/`、`tests/integration/` | 已实现并通过离线自检 |

> 仓库版说明书 4.2 将 `.bridge.json` 记为成员 3、CSV/报告记为成员 6；本工具按评审稿「数据管理」职责提供 Day2 可运行的字段与校验基线，供成员 3 的 C++ IO 对照，不替代其实现。

## 2. `.bridge.json` schema `BridgeCAE/1.0`

UTF-8 JSON；输入单位与界面一致：m、GPa、kg/m³、kN、kN/m、MPa。核心与 `SolveResult` 数值为 SI（m、rad、N、N·m、Pa），换算只在显示/导出层执行（见 `docs/solver-design.md` 2.7）。

| 字段 | 类型 / 取值 | 对应 `Bridge::Project` | 约束与说明 |
|---|---|---|---|
| `schema` | 固定 `"BridgeCAE/1.0"` | — | 不匹配报 E006 |
| `meta` | 对象（可选） | — | 标题/来源说明；**不参与版本键**，改注释不判过期 |
| `spans_m` | 正数数组 | `spans_m` | 各跨长 >0，总长 L |
| `supports` | `[{x_m, type}]` | `supports` | `0 ≤ x_m ≤ L`；`type ∈ {Roller, Fixed}`；同位置不重复；约束充分性由求解器判 E004 |
| `n_elem_per_m` | 正数 | `n_elem_per_m` | 目标单元尺寸；节点插入由前处理负责 |
| `material` | `{E_GPa, rho_kg_m3?, allowStress_MPa?}` | `material` | `E_GPa>0`；`rho≥0`（自重用）；`allowStress_MPa≤0` 或缺省表示「未设限值」 |
| `section` | `{type:"Rect", b_m, h_m}` 或 `{type:"Custom", A_m2, I_m4, c_m}` | `section` | 矩形 `W=bh²/6`；自定义 `W=I/c`，各值 >0 |
| `g_m_s2` | 正数（默认 9.81） | `g_m_s2` | 自重计算 |
| `allowDeflectionRatio` | 非负数（默认 0） | `allowDeflectionRatio` | `>0` 时限值 `|w| ≤ L / ratio`；`0` 为未设限值 |
| `basicCases` | `[{name, point, udl, selfWeight}]` | `basicCases` | `point[{x_m, P_kN}]`、`udl[{x1_m, x2_m, q_kN_per_m}]`；`0≤x1<x2≤L`；向下载荷为正；工况名唯一 |
| `combineCases` | `[{name, factors:[{case, factor}]}]` | `combineCases` | 仅引用已存在的基本工况，系数有限（可负/零），factors 非空 |

对应关系：`docs/solver-design.md` 3.1/3.2 用 `loadCases` 统称基本与组合工况，C++ 结构体与 JSON 1.0 将其拆为 `basicCases` / `combineCases`，避免嵌套约定分歧。

### 版本键与过期判定（E007）

- `modelVersion = SHA256(canonical_json(模型字段))`，模型字段为第 2 节除 `schema`、`meta` 外的全部键；规范化使用排序键、无空格分隔、`ensure_ascii=False`。
- `caseKey = SHA256(f"{modelVersion}|{caseName}")`。
- `SolveResult` 需携带 `modelVersion`、`caseName`（建议同时携带 `caseKey`）。导出前核对：结果无 `modelVersion`、或 `modelVersion != 当前 modelVersion`、或 `caseKey` 不匹配 → 返回 **E007**，禁止写出旧结果；`status != Ok` 的结果同样禁止导出（F-07/F-08）。
- 模型/材料/截面/支座/工况任一变更即改变 `modelVersion`，界面应提示重新计算；此字段需成员 4 在 `SolveResult` 中补齐后即可闭环。

## 3. 错误码与原子策略

| 码 | 本模块触发条件 | 行为 |
|---|---|---|
| E001 | 必填字段/列表缺失、工况名为空 | 返回字段路径，拒绝导入/保存 |
| E002 | 非有限数、非正数、支座类型非法、支座位置重复 | 同上 |
| E003 | 支座/荷载坐标越界、`x1≥x2`、工况名重复、组合引用不存在、`selfWeight=true` 但 `ρ=0` | 同上 |
| E006 | schema 不符、JSON 语法错误、NaN/Infinity 常量、文件读写失败 | 先读临时对象/写临时文件再 `os.replace`，**失败保留原工程** |
| E007 | 结果版本键缺失或与当前模型/工况不一致 | 禁止 CSV/报告导出，提示重新求解 |
| E004 / E005 | 求解器返回约束不足 / 求解失败 | 导出层直接拦截，不产生文件 |

每条问题都带字段路径（如 `basicCases[0].udl[0]`），供面板定位输入框（F-08 / N-05）。

## 4. 导出文件与单位

**CSV**（`beam_bridge_results.csv`）：按梁轴坐标逐行输出 `samples`，表头固定为

```
x_m,w_mm,theta_rad,M_kNm,V_kN,VRight_kN,sigmaBottom_MPa,sigmaTop_MPa
```

换算：`w_m × 1000`、`M_Nm / 1000`、`V_N / 1000`、`sigma_Pa / 1e6`；`VRight_N` 保留集中力处右截面剪力以体现间断。`SolveResult` 全程 SI，导出才舍入（`%.10g`）。

**TXT / HTML 报告**：记录 `status`、`caseName`、`modelVersion`、`caseKey`、规模（nodeCount/elemCount/dofFree）、`elapsedMs`、`balanceResidual`、极值及位置、限值判定、warnings 与支座反力；注明「教学与算法验证用途，不作为实际桥梁整体安全判定依据」。

## 5. 运行与验证（本机实测）

环境：Windows x64、Python 3.13.14，仅标准库；未依赖 FastCAE/Qt/Eigen。

```bash
cd beam-bridge
python tools/bridge_data_manager.py validate examples/bridge_v001.bridge.json
python tools/bridge_data_manager.py validate examples/bridge_invalid.bridge.json   # 预期返回 1，输出 E006/E002/E003
python tools/bridge_data_manager.py roundtrip examples/bridge_v001.bridge.json <临时路径>/copy.bridge.json
python tools/bridge_data_manager.py selftest
python -m unittest discover -s tests/integration -v
```

实测结果：
- `validate examples/bridge_v001.bridge.json` → `OK schema=BridgeCAE/1.0`，`modelVersion=a3e10c7f…e02`，`case(Q)Key=e64751ab…fa4`；
- `validate examples/bridge_invalid.bridge.json` → 9 条问题，覆盖 E006（schema）、E002（跨径/材料/截面/支座类型）、E003（荷载越界/UDL 反向/组合悬空引用），退出码 1；
- `selftest` → **10 checks passed**；`unittest` → **Ran 13 tests, OK**（含保存重开一致性、原子保护、单位换算、E007 过期拦截、失败结果拒导出、TXT/HTML 报告可追溯字段）。

> 导出自检中的 `result` 对象由测试构造，数值取 V-001 理论参考值，**仅用于验证单位换算与过期保护逻辑，不是 BridgeCAE 软件实测结果**。

## 6. Day2 完成项与未验证项

**已完成（本次提交）**
- `.bridge.json` schema 1.0 字段契约、版本键/工况键与错误码口径（与 `BridgeTypes.h` 对齐）；
- 可运行校验/原子读写/保存重开/CSV 与 TXT/HTML 导出工具及 13 项自动化用例；
- 合法示例 `examples/bridge_v001.bridge.json` 与非法示例 `examples/bridge_invalid.bridge.json`；
- 缺陷清单与质量评价指标基线（`docs/quality/defect-register.md`）。

**未验证 / 后续待办（如实记录）**
1. FastCAE APPFlow 内的命令→操作器→面板→`BeamSolver`→导出端到端链路未搭建、未运行；本机无 `E:\FastCAE`、Eigen 与 CMake，C++ 编译未执行。
2. `SolveResult` 尚未含 `modelVersion` / `caseKey` 字段，E007 目前只在数据管理参考实现中闭环，需成员 4 与界面侧补齐。
3. 3D 变形云图、2D 曲线与结果面板未接入真实求解结果；Web 原型仍 `USE_MOCK=true`。
4. 18 个正式测试用例、V-001～V-004 软件实测导出核对、组间交叉测试与两次正式评审尚未执行（Day3～Day5 计划）。
