#ifndef BRIDGE_UI_PROJECTTREEWIDGET_H
#define BRIDGE_UI_PROJECTTREEWIDGET_H

#include "ProjectDocument.h"
#include <QWidget>

class QLabel;
class QTreeWidget;
class QTreeWidgetItem;

namespace BridgeUI {

// 左侧状态栏（工程对象树）：预留工程及各级对象（几何、材料、截面、支座、工况、结果）的层级展示。
class ProjectTreeWidget : public QWidget {
    Q_OBJECT

public:
    explicit ProjectTreeWidget(QWidget* parent = nullptr);

    void updateFromSummary(const ProjectSummary& summary);
    int topLevelItemCount() const;

signals:
    void objectSelected(const QString& categoryKey, const QString& displayText);

private slots:
    void handleItemClicked(QTreeWidgetItem* item, int column);

private:
    QLabel* m_stateLabel = nullptr;
    QTreeWidget* m_tree = nullptr;
};

} // namespace BridgeUI

#endif // BRIDGE_UI_PROJECTTREEWIDGET_H
