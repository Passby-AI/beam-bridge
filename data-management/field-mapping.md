# BridgeCAE 字段与单位映射速查表（评审/交叉复核用）

- **编写人**：丁健杰（成员 6，功能集成与数据管理）
- **日期**：2026-12-24（Day2）
- **依据**：`bridge-core/src/solver/BridgeTypes.h`、`docs/solver-design.md` 2.7 / 3.1～3.3、`docs/integration/day2-data-management.md`
- **用途**：统一 `.bridge.json` 输入、C++ 内存结构、SI 结果对象与导出文件之间的字段和单位口径，供设计评审、代码评审与组间交叉复核逐项核对。

## 1. 单位与符号约定

| 量 | JSON / 界面输入 | 内核 `SolveResult`（SI） | CSV / 报告输出 | 换算 |
|---|---|---|---|---|
| 长度、坐标 x、跨径 L | m | m | m（`x_m`） | 1 |
| 弹性模量 E | GPa | Pa | — | ×1e9 |
| 密度 ρ | kg/m³ | kg/m³ | — | 1 |
| 截面尺寸 b、h | m | m | — | 1 |
| 截面 A / I / W | m² / m⁴ / m³ | m² / m⁴ / m³ | — | 1 |
| 集中力 P | kN | N | kN（`V_kN` 等） | ×1e3 / ÷1e3 |
| 均布荷载 q | kN/m | N/m | — | ×1e3 |
| 位移 / 挠度 w | — | m | mm（`w_mm`） | ×1000 |
| 转角 θ | — | rad | rad（`theta_rad`） | 1 |
| 弯矩 M | — | N·m | kN·m（`M_kNm`） | ÷1000 |
| 剪力 V / 反力 R | — | N | kN（`V_kN`、`VRight_kN`） | ÷1000 |
| 固定端反力偶 | — | N·m | kN·m（报告） | ÷1000 |
| 弯曲正应力 σ | MPa（容许应力） | Pa | MPa（`sigmaBottom_MPa`、`sigmaTop_MPa`） | ×1e6 / ÷1e6 |

符号：x 向右、y 向上；向下载荷输入为正；`w` 向上为正（向下位移为负显示，导出保留符号）；`θ` 逆时针为正；正弯矩下缘受拉；反力向上为正、固定端反力偶逆时针为正；`σ_bottom=+M/W`、`σ_top=−M/W`（拉为正）。核心计算全程 `double`，仅显示/导出舍入（CSV 用 `%.10g`）。

## 2. 输入字段映射（`.bridge.json` ↔ `Bridge::Project`）

| JSON 字段（schema `BridgeCAE/1.0`） | `BridgeTypes.h` 字段 | 类型/约束 | 备注 |
|---|---|---|---|
| `schema` | — | 固定 `"BridgeCAE/1.0"` | 不匹配 → E006 |
| `meta` | — | 可选对象 | 不参与版本键 |
| `spans_m` | `spans_m` | 正数数组，Σ=L | 空 → E001；非正 → E002 |
| `supports[{x_m,type}]` | `supports`（`Support::x_m`, `SupportType`） | `0≤x_m≤L`，`Roller`/`Fixed`，位置不重复 | 约束充分性由求解器判 E004 |
| `n_elem_per_m` | `n_elem_per_m` | >0 | 节点插入由前处理负责 |
| `material.E_GPa` | `material.E_GPa` | >0 | E001/E002 |
| `material.rho_kg_m3` | `material.rho_kg_m3` | ≥0，默认 0 | 自重用；`selfWeight=true` 时需 >0 |
| `material.allowStress_MPa` | `material.allowStress_MPa` | >0 为限值；≤0 或缺省为「未设限值」 | 对应 `hasStressLimit` |
| `section.type="Rect"`, `b_m`, `h_m` | `section`（`SectionType::Rect`） | b、h >0 | `W=bh²/6`，`I=bh³/12` |
| `section.type="Custom"`, `A_m2`, `I_m4`, `c_m` | `section`（`SectionType::Custom`） | 各值 >0 | `W=I/c` |
| `g_m_s2` | `g_m_s2` | >0，默认 9.81 | 自重 `q=ρAg` |
| `allowDeflectionRatio` | `allowDeflectionRatio` | ≥0，0 为未设限值 | 限值 `|w| ≤ L/ratio` |
| `basicCases[{name,point,udl,selfWeight}]` | `basicCases`（`BasicLoadCase`） | 名称唯一；`point[{x_m,P_kN}]`：`0≤x≤L`；`udl[{x1_m,x2_m,q_kN_per_m}]`：`0≤x1<x2≤L` | 向下载荷为正；自重仅计一次 |
| `combineCases[{name,factors}]` | `combineCases`（`CombineLoadCase`） | `factors[{case,factor}]` 仅引用基本工况，系数有限 | 悬空引用/空 factors → E003 |

> `docs/solver-design.md` 3.1/3.2 用 `loadCases` 统称基本与组合；JSON 1.0 与 C++ 结构体采用 `basicCases` / `combineCases` 拆分，避免嵌套约定分歧。

## 3. 结果字段映射（`Bridge::SolveResult` ↔ 导出列）

| `SolveResult` 字段 | 单位 | CSV 列 | TXT/HTML 报告项 |
|---|---|---|---|
| `status` / `message` | — | 不导出（非 Ok 直接拒导出） | `status` |
| `caseName` | — | 不单独成列 | `caseName` |
| `modelVersion` / `caseKey`（**待成员 4 补齐**） | — | 不单独成列 | 可追溯键，导出前核对 E007 |
| `samples[].x_m` | m | `x_m` | 极值位置 `xAtMax*` |
| `samples[].w_m` | m | `w_mm`（×1000） | `max|w| (mm) @ x (m)` |
| `samples[].theta` | rad | `theta_rad` | — |
| `samples[].M_Nm` | N·m | `M_kNm`（÷1000） | `max|M| (kN*m) @ x (m)` |
| `samples[].V_N` / `VRight_N` | N | `V_kN` / `VRight_kN`（÷1000） | 集中力处剪力跳跃说明 |
| `samples[].sigmaBottom_Pa` / `sigmaTop_Pa` | Pa | `sigmaBottom_MPa` / `sigmaTop_MPa`（÷1e6） | `max|sigma| (MPa) @ x (m)` |
| `reactions[].value`（`isMoment=false/true`） | N / N·m | 不在此表（见报告） | 反力 kN / 反力偶 kN·m |
| `nodeCount` / `elemCount` / `dofFree` | — | — | 计算规模 |
| `elapsedMs` | ms | — | `elapsedMs` |
| `balanceResidual` | — | — | `balanceResidual` |
| `safety{hasStressLimit,hasDeflectionLimit,stressOk,deflectionOk,allOk}` | — | — | 应力/挠度/总判定（无限值显示「未设限值」） |
| `warnings` | — | — | warnings 列表 |

## 4. 错误码对照

| 码 | 数据管理侧触发 | 求解器侧触发（`BridgeTypes.h`） |
|---|---|---|
| E001 | 必填字段/工况名缺失、工况列表为空 | 模型/材料/截面/工况缺失 |
| E002 | 非有限数、非正数、支座类型非法、重复支座位置 | E、ρ、b/h、跨径、网格非法 |
| E003 | 支座/荷载坐标越界、`x1≥x2`、工况名重复、组合悬空引用、`selfWeight` 但 `ρ=0` | 荷载或组合非法 |
| E004 | 导出层拦截失败结果 | 约束不足/机构、矩阵秩亏 |
| E005 | 导出层拦截失败结果 | 分解/求解失败、非有限结果 |
| E006 | schema 不符、JSON 语法错误、NaN/Infinity、文件读写失败 | —（文件 IO 归上层） |
| E007 | 结果无 `modelVersion` 或版本键不匹配当前模型/工况 | —（版本键归上层） |
