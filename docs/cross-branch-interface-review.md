# BeamBridge 跨分支接口审查

2026-12-25 · 工程文件版本已确定，其余整改方案待模块负责人确认。本次仅更新文档并在临时副本复测。

以 origin/main 的 d1bbc75 为基线。下表为远端分支快照，后文路径相对各自分支根目录。提交数落后不代表接口必然冲突。

| 负责人 | 分支 | 提交 |
| --- | --- | --- |
| 陈晨 | fix/pm-chenchen | ec969df |
| 胡敏乐 | feat/model-huminle | 802561e |
| 丁健杰 | docs/integration-dingjianjie | 432225c |
| 李焰 | feat/ui-liyan | 96daa65 |
| 姚天慧 | feat/solver-yaotianhui | c1db4ef |
| 杨瑞 | feat/post-yangrui | bdab88e |

## 1. 工程文件版本已确定，读取端待更新

首版工程文件统一使用 `BeamBridge/1.0`，详见 [工程文件约定](Interfaces.md#工程文件)。胡敏乐的 models/ 与 tools/check_bridge_json.py 第 29 行已符合约定，无需修改。刷新远端后，丁健杰的 bridge-project-io/src/BridgeModelIO.cpp 第 333 行和李焰的 bridge-ui/src/ProjectDocument.h 第 53 行仍为旧标识 `BridgeCAE/1.0`。这会阻塞导入，优先级为 P0。

| 本次复测 | 结果 | 覆盖范围 |
| --- | --- | --- |
| 原版 project_io_tests 无参数 | 28 通过，0 失败 | 仅内置检查，未加载外部文件 |
| 原版 C++ 加原始 models | 29 通过，9 失败 | V-001～V-005 均报 E006，E001～E004 被 E006 覆盖，非法版本按预期拒绝 |
| 临时更新 C++ 读写端和内置样本，加同一批原始 models | 43 通过，0 失败 | 五个正常文件均读取并往返成功，五个非法文件均返回预期错误码 |
| 模型分支原版 Python 校验器 | 10 个文件全部符合预期 | 核对输入数据和预期错误码 |

读取失败时会跳过该文件的往返断言，故两次 C++ 测试断言数相差五项。往返检查比较模型字段，未单独验证元数据。**43 项通过仅代表临时修正方案已验证，远端尚未修复。**

### 复现方法

在 Windows 临时目录分别导出上表集成分支的 bridge-project-io、模型分支的 models 和 tools、后处理分支的 bridge-core/src/solver/BridgeTypes.h。使用 LLVM MinGW 的 g++ 静态链接，未经过根 CMake。以下命令仅修改临时副本中的读写标识和内置样本前缀，保留非法版本 0.9 及全部外部文件。

```powershell
python tools/check_bridge_json.py
foreach ($name in 'before', 'after') {
    if ($name -eq 'after') {
        foreach ($path in 'bridge-project-io/src/BridgeModelIO.cpp', 'bridge-project-io/tests/project_io_tests.cpp') {
            (Get-Content -Raw $path).Replace('BridgeCAE/', 'BeamBridge/') | Set-Content $path -Encoding utf8 -NoNewline
        }
    }
    g++ -static -std=c++17 -Ibridge-core/src/solver -Ibridge-project-io/src bridge-project-io/src/*.cpp bridge-project-io/tests/project_io_tests.cpp -o "$name.exe"
    if ($LASTEXITCODE -ne 0) { throw "编译失败 $name" }
    & "./$name.exe" models
}
```

丁健杰同步修改读写常量、内置样本、头文件注释与使用说明。李焰同步修改 UI 的新建、打开和保存路径使用的版本常量及测试。两人更新分支后，应直接用原始文件重测，并从界面保存后交叉重开。

## 2. 接入前需要消除的风险

以下为源码审查，尚未在 Qt 或 APPFlow 中运行。表中的影响描述的是按现有接口直接拼接时的风险。

| 优先级与负责人 | 源码依据与影响 | 建议统一方案 |
| --- | --- | --- |
| P0 李焰、丁健杰 | ProjectDocument.cpp 的 validateLoadedJson 只检查版本和跨径，独立持有 JSON、整数版本及结果标记。BridgeProjectController 另持有 Project、元数据及结果键。同一文件可能通过 UI 初检却被读写层拒绝 | 由现有 BridgeProjectController 承担 [架构](Architecture.md) 中的工程管理职责，BridgeModelIO 负责唯一读写和文件校验。UI 从控制器生成摘要，打开、保存、另存为和编辑均走同一入口。失败不替换工程、路径或有效快照 |
| P0 姚天慧、李焰 | bridge-preprocess/BeamParameterPanel.cpp 的 apply 每次调用 initialProject，按下标取 P、Q，先显示成功再发信号。若整份覆盖 V-005，会丢失 G、组合工况和限值。ProjectDocument.cpp 第 352～395 行另有几何更新逻辑 | 面板加载当前工程副本，按名称找工况，只改受支持字段，收到控制器成功反馈后才显示已应用。首版仅对已识别的简支梁模板联动几何。复杂模型可只读，禁止静默重建。取消和失败不提交 |
| P0 丁健杰 | bridge-project-io/qt/BridgeProjectController.cpp 第 176～200 行的 applyProject 校验文件但未核对传入工况是否存在。markResultValid 仅凭名称切换工况并用当前工程计算结果键，无法识别迟到的旧结果 | 提交前校验工况非空、在基本与组合工况间唯一且存在。增加独立切换入口。求解开始时撤销旧结果并记录工程代次、请求序号、caseKey 和名称。完成时核对全部标识、返回工况及 Ok，匹配才保存只读 SolveResult。回调不得切换选中工况。失配拒绝展示和导出，提示 E007 |
| P1 姚天慧、李焰、丁健杰 | UI 的 buildDefaultJson 只有 Q，密度 2500 kg/m³。控制器 defaultProject 和面板 initialProject 为 P、Q，密度 0。examples/solver_demo/main.cpp 使用英文描述作工况名。默认选中项和自重输入会不同 | 新建工程复用一个模板，建议 Q、P 两工况，默认 Q，密度 2500 kg/m³，自重关闭。Demo 用 Q、P 作键，描述仅供显示。导入文件保留原名称、密度和工况集合，不自动补工况 |
| P1 杨瑞、李焰 | bridge-core/src/visualization/BridgeScene.cpp 第 64～108 行只查 basicCases，绘制显式 point 和 udl，未处理 selfWeight。V-005 的 G 可能只显示梁和支座，C1～C3 无法构建场景 | 首轮保证 Q、P 图形和工况同步。G 标明自重未绘制，组合工况明确提示暂不支持荷载预览并清除旧图。区分预览能力与求解能力，禁止回退到上个工况 |
| P1 陈晨、各模块 | bridge-project-io 与 bridge-preprocess 的 CMakeLists.txt 仅独立构建时注册测试。project_io_tests.cpp 第 265 行起在缺目录参数或找不到 V-001 时跳过外部样本。后处理分支的 bridge-core/CMakeLists.txt 仍含个人 Eigen 路径 | 保留 PM 的 Eigen 配置和后处理的 BridgeVisualization 目标。经确认后根构建复用 BridgeCore，Qt 模块按需启用。测试由 BUILD_TESTING 控制，显式传 models 目录，缺样本直接失败。用 ctest -N 核对发现列表，再跑测试 |

建议保留现有 BridgeModelIO 的内容键用于判断输入是否一致，控制器的递增代次用于区分重开、重算和迟到回调。两个目的分开处理，无需给内核 SolveResult 新增字段。UI 当前的整数版本不能直接拿来与内容键比较。

## 3. 合并前联合验收顺序

1. **胡敏乐、丁健杰**用同一批十份文件跑 Python 和 C++。正常样本逐一保存重开，核对模型、meta 和工况名。非法样本依次命中 E001、E002、E003、E004、E006，核对错误字段。加载失败后原工程仍可用。
2. **李焰、姚天慧**在新建模板上将跨径 10 m 改为 12 m，右支座到 12 m，P 到 6 m，Q 覆盖 0～12 m。将 E 改为 0 时面板拒绝提交，单独调用内核应返回 E002。打开 V-005 再取消或应用受支持的编辑，核对 G、C1～C3、密度与限值未丢失。
3. **丁健杰、杨瑞**在原始 10 m 模板上完成 Q 求解，切 P 后禁止导出，模拟旧 Q 回调和同名旧版本回调，均不得恢复有效状态。P 成功后窗口与 CSV 共用同一快照，按 samples 原序保留 x = 5 m 的两条记录，剪力依次为 +50、−50 kN。
4. **陈晨**按 [理论对照表](Interfaces.md) 记录版本、输入、实测和误差。Q、P 理论跨中挠度分别为 −16.075103、−12.860082 mm，弯矩均为 +250 kN·m。Demo 的显示换算与约定相符，窗口和 CSV 尚待实测。最后从 APPFlow 启动检查菜单、属性区和同一中央视图。

以上联合验收均为待执行项。本次没有验证完整根构建、Qt 信号连接、求解数值、APPFlow 渲染或 CSV 文件。
