# 求解器集成准备说明：从 BridgeProjectData 到 BeamSolver

> **作者：姚天慧（成员 4，求解器集成及工程计算正确性验证）**  
> 分支：`feat/solver-yaotianhui`  版本：V0.9  2026-12-24

## 1. 我在下一步要完成什么

我已经完成了独立的 `bridge-core` 梁单元求解内核，以及 V-001～V-004、组合、自重、边界、异常和收敛测试。下一步不是重复写求解公式，而是把已经验证过的内核接入 FastCAE APPFlow 的 BeamBridge 桌面模块：

```text
Bridge 属性面板
    ↓ 提交用户确认的模型/工况
BridgeProjectData（FastCAE 全局数据总线）
    ↓ 字段映射（BridgeProjectData → bridge-core::Project）
BeamSolver::solve(project, caseName)
    ↓ bridge-core::SolveResult
结果面板 / 2D 曲线 / 3D 变形云图 / CSV 与报告导出
```

当前仓库中已有独立 Qt 主窗口和简支梁参数面板分支，但尚未与求解器、工程状态和导出链路完成集成，因此我在本文只约定**接口映射和集成边界**，不把独立模块测试描述为 FastCAE 整机联调。

## 2. 当前已验证的边界

| 项目 | 当前状态 |
|---|---|
| `bridge-core` 求解内核 | 已完成；MSVC 19.51 + Eigen 3.4.0 Release 实测 |
| 求解器自测 | 94 passed, 0 failed |
| 解析对照 | V-001～V-004；结果、符号、反力、剪力跳跃已核对 |
| 组合/自重 | 已支持；`selfWeightFactor` 已修复并有回归测试 |
| FastCAE APPFlow 桌面接入 | 主窗口和参数面板分支已有实现；跨模块联调尚未完成 |
| `BridgeProjectData` 实际 C++ 定义 | 尚未出现，需与成员 2/3 评审确认 |
| Web 前端 mock | 已存在，但不接真实 C++ 求解器，不作为本集成链路 |

因此，本文中“集成成功”只定义为：完成字段转换、调用 `BeamSolver`、结果转换与错误传递，并能由后续界面模块消费；没有 FastCAE 编译/运行证据之前，不声称桌面端集成完成。

## 3. 字段映射契约

### 3.1 `BridgeProjectData` → `bridge-core::Project`

| FastCAE 工程字段（建议） | `Project` 字段 | 转换/校验 | 责任边界 |
|---|---|---|---|
| `spans_m` | `spans_m` | 保持 m；每跨 >0；总长 L | 成员 3 提供，成员 4 校验 |
| `supports[{x_m,type}]` | `supports` | `Roller` / `Fixed` 映射；x∈[0,L]；支座必须落在节点 | 成员 3 提供，`buildMesh` 再防御检查 |
| `mesh.n_elem_per_m` | `n_elem_per_m` | >0；支座/荷载位置由 `buildMesh` 自动插入节点 | 成员 3 提供 |
| `material.E_GPa` | `material.E_GPa` | >0、有限数 | 成员 3 提供，`BeamSolver::validate` 再检查 |
| `material.rho_kg_m3` | `material.rho_kg_m3` | ≥0；只有 `selfWeight=true` 时参与计算 | 成员 3 提供 |
| `material.allowStress_MPa` | `material.allowStress_MPa` | ≤0 表示未设限值，>0 参与安全判定 | 成员 3/5 显示 |
| 矩形截面 b/h | `section.type=Rect; b_m/h_m` | b、h >0；`computeSectionProperties` 生成 A/I/W | 成员 3 提供 |
| 自定义截面 A/I/c | `section.type=Custom; A_m2/I_m4/c_m` | A、I、c >0；W=I/c | 成员 3 提供 |
| `g` | `g_m_s2` | 默认 9.81；有限数 | 成员 3 提供 |
| 基本集中力 | `BasicLoadCase::point` | P 输入 kN、向下为正；求解器内部转 N 并令 Fy=-P | 成员 3 提供 |
| 基本均布荷载 | `BasicLoadCase::udl` | q 输入 kN/m、向下为正；x1<x2；内部转 N/m | 成员 3 提供 |
| `selfWeight` | `BasicLoadCase::selfWeight` | true 时按 ρAg；组合中随组合系数缩放 | 成员 3 提供，成员 4 维护计算逻辑 |
| 组合工况 factors | `CombineLoadCase::factors` | 只引用基本工况；嵌套组合返回 E003 | 成员 3 校验，求解器防御 |
| 挠度限值比 | `allowDeflectionRatio` | >0 时比较 `maxAbsW <= L/ratio`；L 取全梁总长，待评审确认 | 成员 1/3/5 评审 |

**关键原则**：映射层不能修改 `Project` 的物理意义；界面单位转换只发生一次。`bridge-core` 接口要求：输入字段使用工程界面单位（m/GPa/kg·m⁻³/kN/kN·m⁻¹/MPa），`SolveResult` 内部数值使用 SI（m、rad、N、N·m、Pa）。结果界面/导出再做 SI→mm/kN/kN·m/MPa 显示转换。

### 3.2 `SolveResult` → 结果层

| `SolveResult` | 结果面板/曲线/导出 | 显示转换 |
|---|---|---|
| `nodeX_m` | x 坐标 | m，保留 3～6 位 |
| `w_m` / `samples.w_m` | 挠度曲线/表格 | ×1000 → mm；带符号 w 保留，极值可同时显示幅值 |
| `M_Nm` / `samples.M_Nm` | 弯矩图/表格 | ÷1000 → kN·m；M>0 表示下缘受拉 |
| `V_N` / `samples.V_N` / `VRight_N` | 剪力图 | ÷1000 → kN；集中力处左右跳跃不能抹平 |
| `sigmaBottom_Pa` / `sigmaTop_Pa` | 上下缘应力/最大应力 | ÷1e6 → MPa；拉为正 |
| `reactions` | 支座反力/固定端反力偶 | 力 ÷1000 → kN；偶 ÷1000 → kN·m |
| `maxAbsW_m`、`xAtMaxW_m` | 极值卡片 | mm、m |
| `maxAbsM_Nm`、`xAtMaxM_m` | 极值卡片 | kN·m、m |
| `maxAbsSigma_Pa`、`xAtMaxSigma_m` | 极值卡片 | MPa、m |
| `elapsedMs` | 性能字段 | ms，保留 2～3 位 |
| `balanceResidual` | 质量/调试信息 | 科学计数法 |
| `safety` | 安全判定 | true/false/未设限值；不能把未设限值显示成“通过” |
| `status/message/warnings` | 状态条/日志 | E001～E005 明确显示原因；status 非 Ok 禁止显示旧结果 |

## 4. 操作器调用建议

成员 2 实现操作器时，求解按钮 `actionBridgeRun` 的业务流程建议如下：

```cpp
bool OperatorsBridgeRun::execProfession()
{
    auto* data = FITKAPP->getGlobalData()->getData<BridgeProjectData>(GDTBridgeProject);
    if (!data) {
        FITKMessageError("E001: BridgeProjectData 不存在");
        return false;
    }

    Bridge::Project project;
    std::string error;
    if (!BridgeAdapter::toSolverProject(*data, project, error)) {
        FITKMessageError(QString::fromStdString(error));
        return false;
    }

    Bridge::BeamSolver solver;
    Bridge::SolveResult result = solver.solve(project, selectedCaseName);
    if (result.status != Bridge::ErrorCode::Ok) {
        FITKMessageError(QString::fromStdString(result.message));
        // 不清空/覆盖上一次有效结果；当前结果标记为失败
        return false;
    }

    data->setSolveResult(BridgeAdapter::fromSolverResult(result));
    // 由结果模块刷新曲线、云图、表格；不要在 BeamSolver 内访问 QWidget。
    return true;
}
```

实际类名以成员 2/3 的实现为准；上述代码用于表达依赖方向，不应直接复制为最终实现。`BridgeAdapter` 可以放到 `BridgeCore` 与 `BridgeOperators` 之间的集成层，避免 BeamSolver 直接 include Qt/FastCAE 头文件。

## 5. 结果过期与错误传递

1. 用户修改模型、材料、截面、支座、荷载或组合后，`BridgeProjectData.modelVersion` 增加；旧 `SolveResult` 的 `modelVersion/caseName` 不再匹配，标记 stale。
2. 导出模块发现结果 stale，返回 E007，禁止写出旧 CSV/报告；界面提示“模型或工况已修改，请重新求解”。
3. BeamSolver 返回 E004/E005 时不修改工程中的有效结果；结果页可保留历史结果但必须标注“历史结果”，不能显示为当前工况。
4. 失败日志记录：工况名、节点数、单元数、自由度、错误码、错误消息、模型版本；不记录密钥或本机绝对路径。

## 6. 集成验收步骤

| 步骤 | 操作 | 通过标准 | 证据 |
|---|---|---|---|
| I-01 | 用固定输入构造 `Project`，直接调用 BeamSolver | V-001/V-002 数值与 solver 自测一致 | `solver_tests.exe` 输出 |
| I-02 | `BridgeProjectData → Project` 字段映射 | E、截面、跨径、支座、工况逐字段一致；单位只转换一次 | 映射单元测试/调试日志 |
| I-03 | 操作器调用 BeamSolver | 点击 Bridge 求解后返回 SolveResult；失败不崩溃 | FastCAE 桌面截图/日志 |
| I-04 | ResultWidget 消费 SolveResult | 曲线/表格数值与 CSV 一致；剪力跳跃保留 | 截图 + CSV |
| I-05 | 修改输入后导出 | 旧结果 E007，必须重新计算 | 异常测试截图 |
| I-06 | FastCAE 端到端 | 模型→参数→工况→求解→结果→导出完整跑通 | V1.0 联调记录 |

## 7. 当前待办与责任边界

- **我（成员 4）**：维护 BeamSolver、Project/SolveResult 语义、数值测试、映射边界的技术答疑；不直接改成员 2/3/5/6 未提交的界面/数据/导出文件。
- **成员 2**：提供实际 `BridgeProjectData`、操作器和 `BridgeOperators` 的类名/字段；完成按钮到求解器的调用接线。
- **成员 3**：冻结模型/材料/截面/工况字段、JSON schema 与 `BridgeProjectData`；完成 `toSolverProject` 输入字段映射。
- **成员 5**：消费 SolveResult 生成曲线/结果表，保持单位和符号显示；补 UI 异常/回归用例。
- **成员 6**：消费 SolveResult 生成 CSV/报告/3D 云图；导出前执行版本键校验并实现 E007。
- **组长成员 1**：组织接口评审，确认“自研梁单元 + Eigen”是否满足任务书对已有求解器的要求，冻结 Q-01～Q-07 未决项。

## 8. 集成前检查清单

- [ ] 实际 `BridgeProjectData` 头文件已出现并与本映射表核对
- [ ] 实际操作器 key 与 Ribbon `objectName` 一致
- [ ] `Project` 的截面 W 计算与界面/数据模块一致
- [ ] 自重在基本工况和组合工况中均按系数正确缩放
- [ ] `SolveResult` SI 字段与界面显示单位转换只发生一次
- [ ] V-001/V-002/V-003/V-004 通过集成后重跑
- [ ] E004/E005 失败时不会覆盖历史有效结果
- [ ] E007 结果过期导出禁止
- [ ] CSV、表格、曲线同一工况数值一致
- [ ] FastCAE 桌面端构建/运行实测记录已补到测试报告

**当前结论**：独立求解器流程已完成“输入校验 → 节点/单元 → 荷载 → 刚度组装 → 约束 → Eigen 求解 → 反力/内力/应力/挠度 → 安全判定 → 异常与自测”。下一步等待实际 FastCAE `BridgeProjectData` 与操作器出现后，我按 I-01～I-06 做集成。暂不把 Web mock 数据接入内核，也不修改他人界面模块。

---

## 附录：关联文件

- `src/solver/BridgeTypes.h`
- `src/solver/BridgeModel.h/.cpp`
- `src/solver/BridgeSection.h/.cpp`
- `src/solver/BeamSolver.h/.cpp`
- `tests/solver_tests.cpp`
- `tests/复核记录_求解器自测.md`
- `docs/solver-design.md`
- `docs/software-requirements-design.md`
- `README.md`

本说明是集成前的“接口映射与实施清单”，不替代正式测试报告，也不虚构 FastCAE 桌面端已完成的集成结果。
