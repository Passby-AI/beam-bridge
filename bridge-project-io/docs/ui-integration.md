# 文件操作界面联调说明（给李焰 / ui，关联 Issue #3）

本说明对应任务：「基于 Qt 完成主界面布局与基础交互」中的 **新建 / 打开 / 保存 / 另存为 / 关闭提示 / 窗口标题 / 输出窗口**。丁健杰（integration）提供 `BridgeProjectController`（Qt 适配层，内部调用纯 C++ `BridgeModelIO`），李焰只需在主窗口中创建并连接它。

## 1. 分工边界

| 谁 | 负责 |
|---|---|
| 李焰（ui） | 菜单与快捷键、文件对话框、关闭前保存提示、标题栏与输出窗口显示、把属性面板的 `Bridge::Project` 提交给控制器 |
| 丁健杰（integration） | `.bridge.json` 格式与字段校验、工程状态与 `meta` 保留、原子保存、打开/保存失败的错误码与字段路径、模型版本键与 E007 失效通知 |

## 2. 构建依赖

`bridge-project-io/CMakeLists.txt` 中 `-DBRIDGE_WITH_QT=ON` 会构建 `BridgeProjectController`（Qt5::Core + `BridgeProjectIO`，AUTOMOC）。主窗口 target 通过 `target_link_libraries(... PRIVATE BridgeProjectController)` 使用，无需自己解析 JSON。

## 3. 接线示例（主窗口）

```cpp
#include "BridgeProjectController.h"
#include <QCloseEvent>
#include <QFileDialog>
#include <QMessageBox>

// 成员：BridgeProjectController* io_ = new BridgeProjectController(this);
connect(io_, &Bridge::BridgeProjectController::windowTitleChanged,
        this, &QMainWindow::setWindowTitle);
connect(io_, &Bridge::BridgeProjectController::statusMessage,
        ui->outputEdit, &QPlainTextEdit::appendPlainText);   // 底部输出窗口
connect(io_, &Bridge::BridgeProjectController::errorOccurred,
        this, [this](const QString& msg) {
            ui->outputEdit->appendPlainText(msg);
            QMessageBox::warning(this, tr("工程文件错误"), msg);
        });
connect(io_, &Bridge::BridgeProjectController::resultInvalidated,
        this, [this](const QString& reason) {
            ui->outputEdit->appendPlainText(reason);
            if (resultWindow_) resultWindow_->markStale();   // 杨瑞的结果窗口
        });
connect(io_, &Bridge::BridgeProjectController::projectChanged,
        this, [this](const Bridge::Project& p) {
            // 刷新模型树/属性区；与李焰的前处理面板同步
            propertyPanel_->setProject(p);
        });

void MainWindow::onActionNew()
{
    if (!confirmDiscard()) return;   // io_->isDirty() 时提示保存
    io_->newProject();               // Ctrl+N
}

void MainWindow::onActionOpen()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("打开工程"), QString(), tr("BridgeCAE 工程 (*.bridge.json);;所有文件 (*)"));
    if (path.isEmpty()) return;
    if (!confirmDiscard()) return;
    io_->open(path);                 // Ctrl+O；失败时当前工程保持不变
}

void MainWindow::onActionSave()
{
    if (io_->filePath().isEmpty()) onActionSaveAs();
    else io_->save();                // Ctrl+S
}

void MainWindow::onActionSaveAs()
{
    const QString path = QFileDialog::getSaveFileName(
        this, tr("工程另存为"), io_->filePath(), tr("BridgeCAE 工程 (*.bridge.json)"));
    if (!path.isEmpty()) io_->saveAs(path);   // Ctrl+Shift+S
}

void MainWindow::closeEvent(QCloseEvent* e)
{
    if (!confirmDiscard()) { e->ignore(); return; }
    QMainWindow::closeEvent(e);
}
```

`confirmDiscard()` 在 `io_->isDirty()` 为真时提供「保存 / 不保存 / 取消」，分别调用 `io_->save()`、继续、忽略关闭。

## 4. 与求解、结果窗口、CSV 导出的状态约定

1. 属性面板点「应用」时调用 `io_->applyProject(tempProject, caseName)`；成功即 `dirty=true`，并自动发 `resultInvalidated`（旧结果不得再展示或导出，E007）。
2. 点击求解后，仅当 `BeamSolver::solve` 返回 `ErrorCode::Ok` 才调用 `io_->markResultValid(caseName)`；结果窗口与 CSV 导出前检查 `io_->canExportResult()`。
3. 成功打开工程后 `dirty=false`、结果失效并提示重新计算；`meta`（算例编号、标题等）随保存原样写回。
4. 失败信息由 `errorOccurred` 给出，格式为 `E00x [字段路径] 原因`，可直接定位到属性面板输入框（N-05）或写入底部输出窗口。

## 5. 错误码与界面表现

| 码 | 典型场景 | 界面处理 |
|---|---|---|
| E001 | 缺 `section`、`E_GPa`、`basicCases`、工况名为空 | 拒绝导入/应用，保留原工程，提示缺失字段 |
| E002 | `E_GPa=0`、跨径/截面非正、支座类型非法、重复支座或工况名 | 定位字段，禁止求解 |
| E003 | 支座/荷载位置越界、`x1≥x2`、组合引用不存在或系数非有限 | 定位工况/条目 |
| E004 | 仅 1 个 Roller 且无固定端（机构） | 打开或应用阶段提前拦截，不进入求解 |
| E006 | schema 非 `BridgeCAE/1.0`、语法/UTF-8 错误、未知字段、路径不可写 | 拒绝导入/保存；保存失败保留磁盘原文件 |
| E007 | 模型或工况变化后仍尝试导出旧结果 | 禁用导出，提示重新计算（由 `canExportResult()` 控制） |

## 6. 联调验证清单（待实际执行）

- 打开 `models/V-001_simply_supported_udl.bridge.json`，标题显示文件名，状态栏提示工况 `Q`；
- 修改跨径或 E 后保存、重新打开，模型参数与荷载工况逐项一致（`BridgeModelIO::equals`）；
- 另存为新路径后旧文件不变，标题切换到新文件名；
- 依次打开 `models/invalid/BAD-E001/E002/E003/E004/E006*.bridge.json`，分别提示对应错误码且原工程不被替换；
- 求解成功后导出 CSV，随后修改参数确认旧结果被标记过期、导出禁用（E007）。

> 上述清单尚未在课设 Qt 环境中执行，结果需由李焰与丁健杰联调后如实回填，不得预填通过结论。
