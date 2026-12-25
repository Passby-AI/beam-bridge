# 梁桥模块接口与联调约定

第一轮联调从控制台开始。丁健杰用下方两个工况调用姚天慧的内核，杨瑞用同一份结果画图，胡敏乐用解析值复核。构建命令见[总体架构](Architecture.md)。

## 技术栈与范围

| 环节 | 第一版约定 | 当前进度 |
| --- | --- | --- |
| 构建与计算 | 根目录 CMake 3.16+、C++17、Eigen 3.4、静态库 `BridgeCore` | 可编译并运行内核自测 |
| 桌面交互 | Windows x64、FastCAE APPFlow、Qt Widgets，目标为课程版 Qt 5.14.2 / MSVC | 简支梁 Qt 面板已独立实现，FastCAE 宿主工具链和扩展入口待联调 |
| 结果显示 | Qt 结果窗口，优先用 QPainter 绘制二维曲线 | 控制台示例已核对结果输出，桌面二维/三维显示待实现 |
| 数据交换 | 进程内传递 C++ 对象，工程文件用 Qt JSON，结果导出 CSV | 面板可交付 `Project` 副本，工程文件读写和桌面导出待实现 |
| 测试 | CTest 运行现有自测，新增单元测试拟用 GoogleTest | 内核 94 项断言通过；GoogleTest 尚未引入，先确认工具链与依赖版本 |

## 谁交付什么

| 成员 | 职责 | 第一次联调交付 |
| --- | --- | --- |
| 陈晨（pm） | 总体架构、构建、需求与质量管理 | 提供根构建入口，组织接口评审，记录版本与测试结果 |
| 李焰（ui） | FastCAE 接入、主界面与基础交互 | 提供命令入口和属性区，接入文件操作并显示状态 |
| 胡敏乐（model） | 工程算例、功能测试与边界值测试 | 准备下方两组输入和非法输入，核对解析解，检查导入后模型是否一致 |
| 姚天慧（solver） | 梁网格、求解与结果恢复 | 维护公共头文件和内核测试，说明返回值、符号及错误码 |
| 杨瑞（post） | 模型可视化、结果窗口和曲线 | 读取有效结果，画带符号的挠度和应力曲线，标明工况、坐标与单位 |
| 丁健杰（integration） | 工程状态、求解调度、读写与导出 | 用控制台跑通两个工况，给界面和结果窗口提供同一份有效结果，导出 CSV |

## 姚天慧与丁健杰如何对接

已实现的接口见 [BeamSolver.h](../bridge-core/src/solver/BeamSolver.h) 和 [BridgeTypes.h](../bridge-core/src/solver/BridgeTypes.h)。调用方链接 `BridgeCore`，直接包含 `BeamSolver.h`。可参考[内核自测](../bridge-core/tests/solver_tests.cpp)中的 V-001、V-002。

```cpp
#include "BeamSolver.h"

Bridge::SolveResult runCase(const Bridge::Project& project,
                            const std::string& caseName)
{
    Bridge::BeamSolver solver;
    return solver.solve(project, caseName);
}
```

- `Project` 由集成层持有。输入用工程单位，`material.E_GPa` 填 30，`P_kN` 填 100，界面和集成层都不提前转成 Pa 或 N。
- 面板可调用 `BeamSolver::validate(project, caseName, code, message)` 预检。集成层在导入和应用修改时保证工况名非空且唯一，按名称精确匹配。
- 仅在 `status == Bridge::ErrorCode::Ok` 且工况与模型版本仍匹配时读取结果。失败时传递 `status` 和 `message`。E001 至 E005 分别表示模型不完整、参数非法、荷载非法、约束不足、求解失败。
- 网格参数 `n_elem_per_m` 表示每米目标单元数。支座、集中力和均布荷载端点可增加节点，绘图用实际坐标，不能假设节点等距。

## 前处理、集成层与后处理如何对接

`bridge-preprocess/BeamParameterPanel` 已实现简支梁跨径、材料、截面和 P/Q 荷载编辑。点击“应用”后校验输入并发出 `parametersApplied(project, caseName)`；失败时标明错误字段，取消或校验失败均保留上一次有效参数。当前预览窗口独立运行，下面的 `BridgeService` 工程状态和结果交接仍需在 FastCAE 中实现。

| 操作 | 交接约定 |
| --- | --- |
| 前处理提交编辑 | 已实现的面板发送完整 `Project` 副本和工况名；FastCAE `BridgeService` 接入后确认修改并递增模型版本。取消编辑不改变工程 |
| 丁健杰读取文件 | 将 `.bridge.json` 解析到临时模型，先检查根字段 `schema == "BeamBridge/1.0"`，再检查模型与工况引用后替换当前工程。文件失败用 E006，保留原工程 |
| 点击求解 | 集成层先使旧结果失效，记录输入版本与工况名，调用内核。版本号由集成层维护，现有 `SolveResult` 只带工况名 |
| 杨瑞打开结果窗口 | 接收只读结果快照。切换工况或应用参数后，集成层通知窗口标记过期，重新计算前禁止按当前工况导出（E007） |
| 导出结果 | 使用与窗口相同的有效快照，按 `samples` 顺序写 CSV。首版列名约定为 `case,x_m,w_mm,M_kNm,V_kN,sigma_bottom_MPa,sigma_top_MPa` |

E006、E007 已在枚举中预留。丁健杰维护工程文件字段与版本规则，在首个样例可读写后补入本文。胡敏乐提供算例，核对保存、重开前后的模型与工况。

## 窗口与 CSV 的单位

梁轴从左向右，向下荷载输入为正，挠度和竖向反力向上为正。正弯矩使下缘受拉，正应力以拉为正。

| 来源 | 显示与导出 |
| --- | --- |
| `Sample::x_m`、`w_m` | x 保留 m，挠度乘 1000 得 mm。曲线保留符号，`maxAbsW_m` 仅用于最大幅值 |
| `M_Nm`、`V_N` | 各除以 1000，分别得到 kN·m、kN |
| `sigmaBottom_Pa`、`sigmaTop_Pa` | 各除以 10⁶ 得 MPa，区分上下缘 |
| `Reaction::value` | 根据 `isMoment` 区分反力偶与竖向反力，除以 1000 得 kN·m 或 kN |

**集中力处保留重复坐标。** [当前实现](../bridge-core/src/solver/BeamSolver.cpp)按单元依次写入两端采样点。共享节点前一条的 `V_N` 为左极限，后一条为右极限。当前 `VRight_N` 与本条 `V_N` 相同。绘图和 CSV 不按 x 去重。

## 首轮联调验收

设置 `spans_m = {10.0}`、`n_elem_per_m = 1.0`、E = 30 GPa，矩形截面宽 0.3 m、高 0.6 m，`hasSection = true`。在 x = 0 和 10 m 各设一个 `Roller`。当前梁单元只有竖向位移和转角自由度，两端均只约束竖向位移。两个基本工况均关闭自重。

| 算例与工况名 | 荷载 | 理论跨中挠度 | 理论跨中弯矩 | 理论左右反力 |
| --- | --- | ---: | ---: | ---: |
| V-001 / `Q` | 0 至 10 m 均布 20 kN/m | −16.075103 mm | +250 kN·m | 各 +100 kN |
| V-002 / `P` | x = 5 m 集中力 100 kN | −12.860082 mm | +250 kN·m | 各 +50 kN |

1. 两次求解均核对 x = 5 m 的下缘 +13.888889 MPa 和上缘 −13.888889 MPa。V1.0 非零参考值相对误差目标 ≤1%。集中力处另核对剪力从 +50 kN 跳至 −50 kN。
2. 从 Q 切到 P，重新求解前应禁止导出。成功后比较窗口和 CSV 的工况名、位置、单位和数值。
3. 在有效模型上将 E 改为 0，内核应返回 E002。确认没有把上次成功结果当作本次结果。

上述数值为理论对照值。实际联调记录应附构建版本、输入、实测值和结论。
