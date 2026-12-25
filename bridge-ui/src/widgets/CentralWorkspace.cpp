#include "widgets/CentralWorkspace.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPushButton>
#include <QStackedWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>

namespace BridgeUI {

BeamSchematicCanvas::BeamSchematicCanvas(QWidget* parent)
    : QWidget(parent)
{
    setMinimumHeight(240);
    setAutoFillBackground(false);
}

void BeamSchematicCanvas::setSummary(const ProjectSummary& summary)
{
    m_summary = summary;
    update();
}

void BeamSchematicCanvas::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF area = rect().adjusted(10, 10, -10, -10);
    p.fillRect(area, QColor(255, 255, 255));
    p.setPen(QPen(QColor(203, 213, 225), 1.0));
    p.drawRoundedRect(area, 6, 6);

    // 淡网格背景
    p.setPen(QPen(QColor(241, 245, 249), 1.0));
    for (int x = static_cast<int>(area.left()) + 24; x < static_cast<int>(area.right()); x += 24) {
        p.drawLine(x, static_cast<int>(area.top()) + 1, x, static_cast<int>(area.bottom()) - 1);
    }
    for (int y = static_cast<int>(area.top()) + 24; y < static_cast<int>(area.bottom()); y += 24) {
        p.drawLine(static_cast<int>(area.left()) + 1, y, static_cast<int>(area.right()) - 1, y);
    }

    // 标题水印
    p.setPen(QColor(100, 116, 139));
    p.drawText(area.adjusted(14, 10, -14, -10),
               Qt::AlignTop | Qt::AlignLeft,
               QStringLiteral("桥梁轴线示意预览（中央模型显示预留区，后续接入三维/详细可视化）"));

    const double totalL = m_summary.totalLengthM();
    if (!m_summary.isOpen || totalL <= 0.0) {
        p.setPen(QColor(148, 163, 184));
        p.drawText(area, Qt::AlignCenter, QStringLiteral("暂无可显示的桥梁几何模型"));
        return;
    }

    const double marginX = 64.0;
    const double beamLeft = area.left() + marginX;
    const double beamRight = area.right() - marginX;
    const double beamSpanPx = std::max(40.0, beamRight - beamLeft);
    const double beamY = area.center().y();

    auto mapX = [&](double xM) {
        return beamLeft + (xM / totalL) * beamSpanPx;
    };

    // 绘制梁轴线
    p.setPen(QPen(QColor(30, 58, 138), 6.0, Qt::SolidLine, Qt::FlatCap));
    p.drawLine(QPointF(beamLeft, beamY), QPointF(beamRight, beamY));

    // 绘制跨径分界标注
    double accX = 0.0;
    for (int i = 0; i < m_summary.spansM.size(); ++i) {
        const double sp = m_summary.spansM.at(i);
        const double x1 = mapX(accX);
        const double x2 = mapX(accX + sp);
        const double dimY = beamY + 52.0;

        p.setPen(QPen(QColor(100, 116, 139), 1.0));
        p.drawLine(QPointF(x1, dimY), QPointF(x2, dimY));
        p.drawLine(QPointF(x1, dimY - 5), QPointF(x1, dimY + 5));
        p.drawLine(QPointF(x2, dimY - 5), QPointF(x2, dimY + 5));

        p.setPen(QColor(51, 65, 85));
        p.drawText(QRectF(x1, dimY + 4, x2 - x1, 20),
                   Qt::AlignHCenter | Qt::AlignTop,
                   QStringLiteral("L%1 = %2 m").arg(i + 1).arg(sp, 0, 'f', 2));
        accX += sp;
    }

    // 绘制支座符号（Roller: 三角形；Fixed: 固定端墙线）
    for (const auto& sup : m_summary.supports) {
        const double sx = mapX(sup.xM);
        if (sup.type.compare(QStringLiteral("Fixed"), Qt::CaseInsensitive) == 0) {
            p.setPen(QPen(QColor(15, 23, 42), 3.0));
            p.drawLine(QPointF(sx, beamY - 22), QPointF(sx, beamY + 22));
            p.setPen(QPen(QColor(71, 85, 105), 1.2));
            for (int k = -18; k <= 18; k += 6) {
                p.drawLine(QPointF(sx, beamY + k), QPointF(sx - 8, beamY + k + 5));
            }
        } else {
            QPainterPath tri;
            tri.moveTo(sx, beamY + 3);
            tri.lineTo(sx - 10, beamY + 20);
            tri.lineTo(sx + 10, beamY + 20);
            tri.closeSubpath();
            p.setBrush(QColor(51, 65, 85));
            p.setPen(QPen(QColor(15, 23, 42), 1.2));
            p.drawPath(tri);
            p.setBrush(Qt::NoBrush);
            p.drawLine(QPointF(sx - 14, beamY + 24), QPointF(sx + 14, beamY + 24));
        }

        p.setPen(QColor(71, 85, 105));
        p.drawText(QRectF(sx - 36, beamY + 26, 72, 18),
                   Qt::AlignCenter,
                   QStringLiteral("x=%1m").arg(sup.xM, 0, 'f', 1));
    }

    // 右下角单位约定
    p.setPen(QColor(100, 116, 139));
    p.drawText(area.adjusted(14, 10, -14, -10),
               Qt::AlignBottom | Qt::AlignRight,
               QStringLiteral("坐标系：x 向右、y 向上 | 总长 L = %1 m").arg(totalL, 0, 'f', 2));
}

CentralWorkspace::CentralWorkspace(QWidget* parent)
    : QWidget(parent)
{
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(4, 4, 4, 4);
    rootLayout->setSpacing(0);

    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName(QStringLiteral("centralWorkspaceTabs"));

    // --- 标签 1：桥梁模型视图 ---
    m_modelStack = new QStackedWidget(m_tabs);

    // 页面 0：欢迎与引导
    auto* welcomePage = new QWidget(m_modelStack);
    auto* welcomeLayout = new QVBoxLayout(welcomePage);
    welcomeLayout->addStretch();

    auto* card = new QFrame(welcomePage);
    card->setMaximumWidth(520);
    card->setStyleSheet(QStringLiteral(
        "QFrame {"
        "  background-color: #ffffff;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 8px;"
        "}"
    ));
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(28, 24, 28, 24);
    cardLayout->setSpacing(12);

    auto* welcomeTitle = new QLabel(QStringLiteral("BeamBridge 梁桥受力分析软件"), card);
    welcomeTitle->setAlignment(Qt::AlignCenter);
    welcomeTitle->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 700; color: #0f172a; border: none;"));

    auto* welcomeSub = new QLabel(
        QStringLiteral("中央工作区已预留桥梁模型显示与计算结果展示区域。\n"
                       "请新建工程或打开已有 .bridge.json 工程开始分析。"),
        card);
    welcomeSub->setAlignment(Qt::AlignCenter);
    welcomeSub->setWordWrap(true);
    welcomeSub->setStyleSheet(QStringLiteral("color: #475569; border: none;"));

    auto* actionRow = new QHBoxLayout();
    actionRow->setSpacing(12);
    auto* btnNew = new QPushButton(QStringLiteral("新建工程 (Ctrl+N)"), card);
    btnNew->setObjectName(QStringLiteral("btnWelcomeNew"));
    btnNew->setMinimumHeight(34);
    auto* btnOpen = new QPushButton(QStringLiteral("打开工程 (Ctrl+O)"), card);
    btnOpen->setObjectName(QStringLiteral("btnWelcomeOpen"));
    btnOpen->setMinimumHeight(34);

    connect(btnNew, &QPushButton::clicked, this, &CentralWorkspace::newProjectRequested);
    connect(btnOpen, &QPushButton::clicked, this, &CentralWorkspace::openProjectRequested);

    actionRow->addStretch();
    actionRow->addWidget(btnNew);
    actionRow->addWidget(btnOpen);
    actionRow->addStretch();

    cardLayout->addWidget(welcomeTitle);
    cardLayout->addWidget(welcomeSub);
    cardLayout->addLayout(actionRow);

    auto* centerRow = new QHBoxLayout();
    centerRow->addStretch();
    centerRow->addWidget(card);
    centerRow->addStretch();
    welcomeLayout->addLayout(centerRow);
    welcomeLayout->addStretch();

    // 页面 1：打开工程后的模型预留视图
    auto* modelPage = new QWidget(m_modelStack);
    auto* modelLayout = new QVBoxLayout(modelPage);
    modelLayout->setContentsMargins(8, 8, 8, 8);
    modelLayout->setSpacing(8);

    m_modelMetaLabel = new QLabel(modelPage);
    m_modelMetaLabel->setWordWrap(true);
    m_modelMetaLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "  padding: 6px 10px;"
        "  background-color: #f8fafc;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 4px;"
        "  color: #1e293b;"
        "}"
    ));

    m_schematicCanvas = new BeamSchematicCanvas(modelPage);
    modelLayout->addWidget(m_modelMetaLabel);
    modelLayout->addWidget(m_schematicCanvas, 1);

    m_modelStack->addWidget(welcomePage);
    m_modelStack->addWidget(modelPage);

    // --- 标签 2：计算结果视图（预留） ---
    auto* resultPage = new QWidget(m_tabs);
    auto* resultLayout = new QVBoxLayout(resultPage);
    resultLayout->setContentsMargins(16, 16, 16, 16);
    resultLayout->setSpacing(12);

    m_resultStatusLabel = new QLabel(QStringLiteral("计算结果状态：暂无打开工程"), resultPage);
    m_resultStatusLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "  padding: 8px 12px;"
        "  background-color: #fffbeb;"
        "  border: 1px solid #fcd34d;"
        "  border-radius: 4px;"
        "  color: #92400e;"
        "  font-weight: 600;"
        "}"
    ));

    auto* chartPlaceholder = new QFrame(resultPage);
    chartPlaceholder->setStyleSheet(QStringLiteral(
        "QFrame {"
        "  background-color: #ffffff;"
        "  border: 1px dashed #94a3b8;"
        "  border-radius: 6px;"
        "}"
    ));
    auto* placeholderLayout = new QVBoxLayout(chartPlaceholder);
    placeholderLayout->setContentsMargins(20, 20, 20, 20);

    m_resultDetailLabel = new QLabel(
        QStringLiteral("【计算结果显示预留区】\n\n"
                       "• 二维分布曲线（QPainter / Qwt）：挠度 w(x) [mm]、弯矩 M(x) [kN·m]、剪力 V(x) [kN]、上下缘应力 σ(x) [MPa]\n"
                       "• 支座反力表与关键控制截面极值摘要\n"
                       "• 后续联调将接入后处理模块（BridgeChartWidget）并绑定 BridgeService 提供的 SolveResult 快照"),
        chartPlaceholder);
    m_resultDetailLabel->setAlignment(Qt::AlignCenter);
    m_resultDetailLabel->setWordWrap(true);
    m_resultDetailLabel->setStyleSheet(QStringLiteral("color: #475569; border: none;"));
    placeholderLayout->addWidget(m_resultDetailLabel);

    resultLayout->addWidget(m_resultStatusLabel);
    resultLayout->addWidget(chartPlaceholder, 1);

    m_tabs->addTab(m_modelStack, QStringLiteral("桥梁模型视图"));
    m_tabs->addTab(resultPage, QStringLiteral("计算结果视图（预留）"));

    rootLayout->addWidget(m_tabs);
    updateFromSummary(ProjectSummary{});
}

void CentralWorkspace::updateFromSummary(const ProjectSummary& summary)
{
    if (!summary.isOpen) {
        m_modelStack->setCurrentIndex(0);
        m_schematicCanvas->setSummary(summary);
        m_resultStatusLabel->setText(QStringLiteral("计算结果状态：未打开工程"));
        return;
    }

    m_modelStack->setCurrentIndex(1);
    m_modelMetaLabel->setText(
        QStringLiteral("当前工程：%1 ｜ 跨径总长：%2 m（%3 跨）｜ E = %4 GPa ｜ 支座：%5 个 ｜ 基本工况：%6 个")
            .arg(summary.displayName)
            .arg(summary.totalLengthM(), 0, 'f', 2)
            .arg(summary.spansM.size())
            .arg(summary.props.modulusGPa, 0, 'f', 2)
            .arg(summary.supports.size())
            .arg(summary.basicCaseNames.size()));
    m_schematicCanvas->setSummary(summary);

    if (summary.resultValid) {
        m_resultStatusLabel->setText(
            QStringLiteral("计算结果状态：有效（模型版本 v%1）").arg(summary.modelVersion));
    } else {
        m_resultStatusLabel->setText(
            QStringLiteral("计算结果状态：待求解 / 模型已变更（版本 v%1，重新求解前禁止导出旧结果 [E007]）")
                .arg(summary.modelVersion));
    }
}

void CentralWorkspace::showTab(TabIndex index)
{
    m_tabs->setCurrentIndex(static_cast<int>(index));
}

int CentralWorkspace::currentTabIndex() const
{
    return m_tabs->currentIndex();
}

} // namespace BridgeUI
