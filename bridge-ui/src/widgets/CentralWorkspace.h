#ifndef BRIDGE_UI_CENTRALWORKSPACE_H
#define BRIDGE_UI_CENTRALWORKSPACE_H

#include "ProjectDocument.h"
#include <QWidget>

class QLabel;
class QPushButton;
class QStackedWidget;
class QTabWidget;

namespace BridgeUI {

// 轻量桥梁示意图画布：在中央模型视图预留区中根据当前工程跨径与支座绘制示意简图。
class BeamSchematicCanvas : public QWidget {
    Q_OBJECT

public:
    explicit BeamSchematicCanvas(QWidget* parent = nullptr);
    void setSummary(const ProjectSummary& summary);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    ProjectSummary m_summary;
};

// 中央工作区：预留桥梁模型显示区域与计算结果显示区域。
class CentralWorkspace : public QWidget {
    Q_OBJECT

public:
    enum TabIndex {
        ModelViewTab = 0,
        ResultViewTab = 1
    };

    explicit CentralWorkspace(QWidget* parent = nullptr);

    void updateFromSummary(const ProjectSummary& summary);
    void showTab(TabIndex index);
    int currentTabIndex() const;

signals:
    void newProjectRequested();
    void openProjectRequested();

private:
    QTabWidget* m_tabs = nullptr;

    // 模型视图页（空态引导 vs 模型预览）
    QStackedWidget* m_modelStack = nullptr;
    BeamSchematicCanvas* m_schematicCanvas = nullptr;
    QLabel* m_modelMetaLabel = nullptr;

    // 计算结果视图预留页
    QLabel* m_resultStatusLabel = nullptr;
    QLabel* m_resultDetailLabel = nullptr;
};

} // namespace BridgeUI

#endif // BRIDGE_UI_CENTRALWORKSPACE_H
