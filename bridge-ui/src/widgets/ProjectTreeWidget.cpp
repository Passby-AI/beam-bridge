#include "widgets/ProjectTreeWidget.h"

#include <QHeaderView>
#include <QLabel>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

namespace BridgeUI {

namespace {
constexpr int kCategoryRole = Qt::UserRole + 1;
}

ProjectTreeWidget::ProjectTreeWidget(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(6);

    m_stateLabel = new QLabel(QStringLiteral("未打开工程"), this);
    m_stateLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "  padding: 4px 6px;"
        "  background-color: #f1f5f9;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 3px;"
        "  color: #334155;"
        "  font-weight: 600;"
        "}"
    ));

    m_tree = new QTreeWidget(this);
    m_tree->setObjectName(QStringLiteral("projectObjectTree"));
    m_tree->setHeaderLabels({QStringLiteral("工程对象"), QStringLiteral("摘要")});
    m_tree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_tree->setAlternatingRowColors(true);
    m_tree->setRootIsDecorated(true);

    connect(m_tree, &QTreeWidget::itemClicked, this, &ProjectTreeWidget::handleItemClicked);

    layout->addWidget(m_stateLabel);
    layout->addWidget(m_tree, 1);
}

void ProjectTreeWidget::updateFromSummary(const ProjectSummary& summary)
{
    m_tree->clear();

    if (!summary.isOpen) {
        m_stateLabel->setText(QStringLiteral("工程状态：未打开（请新建或打开 .bridge.json）"));
        auto* hintItem = new QTreeWidgetItem(m_tree);
        hintItem->setText(0, QStringLiteral("暂无工程"));
        hintItem->setText(1, QStringLiteral("使用 Ctrl+N 新建 / Ctrl+O 打开"));
        hintItem->setData(0, kCategoryRole, QStringLiteral("empty"));
        return;
    }

    const QString modText = summary.isModified ? QStringLiteral("未保存修改") : QStringLiteral("已同步");
    m_stateLabel->setText(QStringLiteral("工程状态：%1（版本 v%2）").arg(modText).arg(summary.modelVersion));

    auto* rootItem = new QTreeWidgetItem(m_tree);
    rootItem->setText(0, summary.displayName);
    rootItem->setText(1, summary.schema);
    rootItem->setData(0, kCategoryRole, QStringLiteral("project"));

    // 1. 几何与网格
    auto* geomItem = new QTreeWidgetItem(rootItem);
    geomItem->setText(0, QStringLiteral("桥梁模型"));
    geomItem->setText(1, QStringLiteral("%1 跨 / 总长 %2 m")
                             .arg(summary.spansM.size())
                             .arg(summary.totalLengthM(), 0, 'f', 2));
    geomItem->setData(0, kCategoryRole, QStringLiteral("geometry"));

    for (int i = 0; i < summary.spansM.size(); ++i) {
        auto* spanNode = new QTreeWidgetItem(geomItem);
        spanNode->setText(0, QStringLiteral("第 %1 跨").arg(i + 1));
        spanNode->setText(1, QStringLiteral("%1 m").arg(summary.spansM.at(i), 0, 'f', 2));
        spanNode->setData(0, kCategoryRole, QStringLiteral("geometry"));
    }
    auto* meshNode = new QTreeWidgetItem(geomItem);
    meshNode->setText(0, QStringLiteral("网格密度"));
    meshNode->setText(1, QStringLiteral("%1 单元/m").arg(summary.props.nElemPerM, 0, 'f', 2));
    meshNode->setData(0, kCategoryRole, QStringLiteral("geometry"));

    // 2. 材料与截面
    auto* matSecItem = new QTreeWidgetItem(rootItem);
    matSecItem->setText(0, QStringLiteral("材料与截面"));
    matSecItem->setText(1, QStringLiteral("E=%1 GPa").arg(summary.props.modulusGPa, 0, 'f', 2));
    matSecItem->setData(0, kCategoryRole, QStringLiteral("material"));

    auto* matNode = new QTreeWidgetItem(matSecItem);
    matNode->setText(0, QStringLiteral("材料属性"));
    matNode->setText(1, QStringLiteral("ρ=%1 kg/m³").arg(summary.props.densityKgM3, 0, 'f', 1));
    matNode->setData(0, kCategoryRole, QStringLiteral("material"));

    auto* secNode = new QTreeWidgetItem(matSecItem);
    secNode->setText(0, QStringLiteral("截面属性"));
    if (summary.props.sectionType == QStringLiteral("Rect")) {
        secNode->setText(1, QStringLiteral("矩形 %1×%2 m")
                                .arg(summary.props.widthM, 0, 'f', 3)
                                .arg(summary.props.heightM, 0, 'f', 3));
    } else {
        secNode->setText(1, summary.props.sectionType);
    }
    secNode->setData(0, kCategoryRole, QStringLiteral("section"));

    // 3. 支座与约束
    auto* supItem = new QTreeWidgetItem(rootItem);
    supItem->setText(0, QStringLiteral("支座约束"));
    supItem->setText(1, QStringLiteral("%1 个支座").arg(summary.supports.size()));
    supItem->setData(0, kCategoryRole, QStringLiteral("supports"));

    for (int i = 0; i < summary.supports.size(); ++i) {
        const auto& sup = summary.supports.at(i);
        auto* supNode = new QTreeWidgetItem(supItem);
        supNode->setText(0, QStringLiteral("支座 %1").arg(i + 1));
        supNode->setText(1, QStringLiteral("%1 @ x=%2 m").arg(sup.type).arg(sup.xM, 0, 'f', 2));
        supNode->setData(0, kCategoryRole, QStringLiteral("supports"));
    }

    // 4. 荷载工况
    auto* caseItem = new QTreeWidgetItem(rootItem);
    caseItem->setText(0, QStringLiteral("荷载工况"));
    caseItem->setText(1, QStringLiteral("基本 %1 / 组合 %2")
                             .arg(summary.basicCaseNames.size())
                             .arg(summary.combineCaseNames.size()));
    caseItem->setData(0, kCategoryRole, QStringLiteral("loadcases"));

    for (const QString& name : summary.basicCaseNames) {
        auto* node = new QTreeWidgetItem(caseItem);
        node->setText(0, QStringLiteral("基本工况: %1").arg(name));
        node->setText(1, QStringLiteral("预留编辑"));
        node->setData(0, kCategoryRole, QStringLiteral("loadcases"));
    }
    for (const QString& name : summary.combineCaseNames) {
        auto* node = new QTreeWidgetItem(caseItem);
        node->setText(0, QStringLiteral("组合工况: %1").arg(name));
        node->setText(1, QStringLiteral("预留编辑"));
        node->setData(0, kCategoryRole, QStringLiteral("loadcases"));
    }

    // 5. 计算结果（预留）
    auto* resItem = new QTreeWidgetItem(rootItem);
    resItem->setText(0, QStringLiteral("计算结果"));
    resItem->setText(1, summary.resultValid ? QStringLiteral("有效") : QStringLiteral("待求解 / 预留"));
    resItem->setData(0, kCategoryRole, QStringLiteral("results"));

    m_tree->expandAll();
}

int ProjectTreeWidget::topLevelItemCount() const
{
    return m_tree ? m_tree->topLevelItemCount() : 0;
}

void ProjectTreeWidget::handleItemClicked(QTreeWidgetItem* item, int /*column*/)
{
    if (!item) {
        return;
    }
    const QString key = item->data(0, kCategoryRole).toString();
    emit objectSelected(key, item->text(0));
}

} // namespace BridgeUI
