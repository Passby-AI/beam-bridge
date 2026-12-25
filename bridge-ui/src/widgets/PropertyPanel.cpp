#include "widgets/PropertyPanel.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace BridgeUI {

PropertyPanel::PropertyPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(6, 6, 6, 6);
    rootLayout->setSpacing(6);

    m_bannerLabel = new QLabel(QStringLiteral("属性编辑区（请先新建或打开工程）"), this);
    m_bannerLabel->setWordWrap(true);
    m_bannerLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "  padding: 5px 8px;"
        "  background-color: #f1f5f9;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 3px;"
        "  color: #334155;"
        "  font-weight: 600;"
        "}"
    ));
    rootLayout->addWidget(m_bannerLabel);

    m_validationLabel = new QLabel(this);
    m_validationLabel->setWordWrap(true);
    m_validationLabel->setVisible(false);
    rootLayout->addWidget(m_validationLabel);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);

    m_formContainer = new QWidget(m_scrollArea);
    auto* formRoot = new QVBoxLayout(m_formContainer);
    formRoot->setContentsMargins(2, 2, 2, 2);
    formRoot->setSpacing(8);

    // 1. 工程基本信息
    m_projectGroup = new QGroupBox(QStringLiteral("工程信息"), m_formContainer);
    auto* projForm = new QFormLayout(m_projectGroup);
    m_titleEdit = new QLineEdit(m_projectGroup);
    m_titleEdit->setObjectName(QStringLiteral("editProjectTitle"));
    m_noteEdit = new QLineEdit(m_projectGroup);
    m_noteEdit->setObjectName(QStringLiteral("editProjectNote"));
    projForm->addRow(QStringLiteral("工程名称："), m_titleEdit);
    projForm->addRow(QStringLiteral("说明备注："), m_noteEdit);
    formRoot->addWidget(m_projectGroup);

    // 2. 几何与网格（预留基础参数）
    m_geomGroup = new QGroupBox(QStringLiteral("桥梁几何与网格"), m_formContainer);
    auto* geomForm = new QFormLayout(m_geomGroup);

    m_spanSpin = new QDoubleSpinBox(m_geomGroup);
    m_spanSpin->setObjectName(QStringLiteral("spinPrimarySpan"));
    m_spanSpin->setRange(0.0, 1000.0);
    m_spanSpin->setDecimals(3);
    m_spanSpin->setSingleStep(1.0);
    m_spanSpin->setSuffix(QStringLiteral(" m"));

    m_meshSpin = new QDoubleSpinBox(m_geomGroup);
    m_meshSpin->setObjectName(QStringLiteral("spinMeshDensity"));
    m_meshSpin->setRange(0.0, 100.0);
    m_meshSpin->setDecimals(2);
    m_meshSpin->setSingleStep(0.5);
    m_meshSpin->setSuffix(QStringLiteral(" 单元/m"));

    m_spanCountInfo = new QLabel(QStringLiteral("-"), m_geomGroup);
    m_spanCountInfo->setWordWrap(true);
    m_spanCountInfo->setStyleSheet(QStringLiteral("color: #475569;"));

    geomForm->addRow(QStringLiteral("首跨长度 L₁："), m_spanSpin);
    geomForm->addRow(QStringLiteral("目标网格密度："), m_meshSpin);
    geomForm->addRow(QStringLiteral("当前跨径布置："), m_spanCountInfo);
    formRoot->addWidget(m_geomGroup);

    // 3. 材料与截面参数（界面工程单位）
    m_matSecGroup = new QGroupBox(QStringLiteral("材料与矩形截面"), m_formContainer);
    auto* matForm = new QFormLayout(m_matSecGroup);

    m_modulusSpin = new QDoubleSpinBox(m_matSecGroup);
    m_modulusSpin->setObjectName(QStringLiteral("spinModulusGPa"));
    m_modulusSpin->setRange(0.0, 10000.0);
    m_modulusSpin->setDecimals(3);
    m_modulusSpin->setSingleStep(1.0);
    m_modulusSpin->setSuffix(QStringLiteral(" GPa"));

    m_densitySpin = new QDoubleSpinBox(m_matSecGroup);
    m_densitySpin->setObjectName(QStringLiteral("spinDensity"));
    m_densitySpin->setRange(0.0, 50000.0);
    m_densitySpin->setDecimals(1);
    m_densitySpin->setSingleStep(100.0);
    m_densitySpin->setSuffix(QStringLiteral(" kg/m³"));

    m_allowStressSpin = new QDoubleSpinBox(m_matSecGroup);
    m_allowStressSpin->setObjectName(QStringLiteral("spinAllowStress"));
    m_allowStressSpin->setRange(0.0, 5000.0);
    m_allowStressSpin->setDecimals(2);
    m_allowStressSpin->setSpecialValueText(QStringLiteral("未设限值 (0)"));
    m_allowStressSpin->setSuffix(QStringLiteral(" MPa"));

    m_widthSpin = new QDoubleSpinBox(m_matSecGroup);
    m_widthSpin->setObjectName(QStringLiteral("spinSectionWidth"));
    m_widthSpin->setRange(0.0, 50.0);
    m_widthSpin->setDecimals(3);
    m_widthSpin->setSingleStep(0.05);
    m_widthSpin->setSuffix(QStringLiteral(" m"));

    m_heightSpin = new QDoubleSpinBox(m_matSecGroup);
    m_heightSpin->setObjectName(QStringLiteral("spinSectionHeight"));
    m_heightSpin->setRange(0.0, 50.0);
    m_heightSpin->setDecimals(3);
    m_heightSpin->setSingleStep(0.05);
    m_heightSpin->setSuffix(QStringLiteral(" m"));

    m_derivedLabel = new QLabel(QStringLiteral("A / I / W 待计算"), m_matSecGroup);
    m_derivedLabel->setWordWrap(true);
    m_derivedLabel->setStyleSheet(QStringLiteral("color: #0f766e; font-size: 12px;"));

    matForm->addRow(QStringLiteral("弹性模量 E："), m_modulusSpin);
    matForm->addRow(QStringLiteral("材料密度 ρ："), m_densitySpin);
    matForm->addRow(QStringLiteral("容许应力 [σ]："), m_allowStressSpin);
    matForm->addRow(QStringLiteral("截面宽度 b："), m_widthSpin);
    matForm->addRow(QStringLiteral("截面高度 h："), m_heightSpin);
    matForm->addRow(QStringLiteral("派生截面特性："), m_derivedLabel);
    formRoot->addWidget(m_matSecGroup);

    // 4. 预留扩展区（支座 / 工况 / 前处理详细编辑）
    m_reservedGroup = new QGroupBox(QStringLiteral("前处理扩展预留区"), m_formContainer);
    auto* resLayout = new QVBoxLayout(m_reservedGroup);
    m_reservedInfoLabel = new QLabel(
        QStringLiteral("多跨布置、支座类型编辑、集中力/均布荷载与工况组合面板已预留接口，待前处理与集成层联调接入。"),
        m_reservedGroup);
    m_reservedInfoLabel->setWordWrap(true);
    m_reservedInfoLabel->setStyleSheet(QStringLiteral("color: #64748b;"));
    resLayout->addWidget(m_reservedInfoLabel);
    formRoot->addWidget(m_reservedGroup);

    formRoot->addStretch();
    m_scrollArea->setWidget(m_formContainer);
    rootLayout->addWidget(m_scrollArea, 1);

    // 底部确认按钮栏
    auto* btnLayout = new QHBoxLayout();
    btnLayout->setContentsMargins(0, 0, 0, 0);
    btnLayout->setSpacing(6);

    m_applyButton = new QPushButton(QStringLiteral("应用修改"), this);
    m_applyButton->setObjectName(QStringLiteral("btnApplyProperties"));
    m_cancelButton = new QPushButton(QStringLiteral("取消编辑"), this);
    m_cancelButton->setObjectName(QStringLiteral("btnCancelProperties"));

    btnLayout->addStretch();
    btnLayout->addWidget(m_cancelButton);
    btnLayout->addWidget(m_applyButton);
    rootLayout->addLayout(btnLayout);

    // 绑定编辑信号
    connect(m_titleEdit, &QLineEdit::textEdited, this, &PropertyPanel::onFieldEdited);
    connect(m_noteEdit, &QLineEdit::textEdited, this, &PropertyPanel::onFieldEdited);
    connect(m_spanSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::onFieldEdited);
    connect(m_meshSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::onFieldEdited);
    connect(m_modulusSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::onFieldEdited);
    connect(m_densitySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::onFieldEdited);
    connect(m_allowStressSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::onFieldEdited);
    connect(m_widthSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::onFieldEdited);
    connect(m_heightSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::onFieldEdited);

    connect(m_applyButton, &QPushButton::clicked, this, &PropertyPanel::onApplyClicked);
    connect(m_cancelButton, &QPushButton::clicked, this, &PropertyPanel::onCancelClicked);

    loadFromSummary(ProjectSummary{});
}

void PropertyPanel::loadFromSummary(const ProjectSummary& summary)
{
    m_currentSummary = summary;
    m_loading = true;
    m_validationLabel->setVisible(false);

    const bool open = summary.isOpen;
    m_formContainer->setEnabled(open);

    if (!open) {
        m_bannerLabel->setText(QStringLiteral("属性编辑区：当前无打开工程"));
        m_titleEdit->clear();
        m_noteEdit->clear();
        m_spanSpin->setValue(0.0);
        m_meshSpin->setValue(0.0);
        m_spanCountInfo->setText(QStringLiteral("-"));
        m_modulusSpin->setValue(0.0);
        m_densitySpin->setValue(0.0);
        m_allowStressSpin->setValue(0.0);
        m_widthSpin->setValue(0.0);
        m_heightSpin->setValue(0.0);
        m_derivedLabel->setText(QStringLiteral("-"));
        m_reservedInfoLabel->setText(
            QStringLiteral("请先新建或打开 .bridge.json 工程，右侧属性栏将展示并允许编辑模型参数。"));
        m_loading = false;
        setEditingDirty(false);
        return;
    }

    m_bannerLabel->setText(QStringLiteral("属性编辑：%1（编辑临时副本，点击“应用修改”生效）")
                               .arg(summary.displayName));

    m_titleEdit->setText(summary.props.title);
    m_noteEdit->setText(summary.props.note);
    m_spanSpin->setValue(summary.props.primarySpanM);
    m_meshSpin->setValue(summary.props.nElemPerM);

    QStringList spanParts;
    for (double sp : summary.spansM) {
        spanParts.append(QString::number(sp, 'f', 2) + QStringLiteral(" m"));
    }
    m_spanCountInfo->setText(QStringLiteral("%1 跨 [%2]，总长 %3 m")
                                 .arg(summary.spansM.size())
                                 .arg(spanParts.join(QStringLiteral(" + ")))
                                 .arg(summary.totalLengthM(), 0, 'f', 2));

    m_modulusSpin->setValue(summary.props.modulusGPa);
    m_densitySpin->setValue(summary.props.densityKgM3);
    m_allowStressSpin->setValue(summary.props.allowStressMPa);

    const bool isRect = (summary.props.sectionType == QStringLiteral("Rect"));
    m_widthSpin->setEnabled(isRect);
    m_heightSpin->setEnabled(isRect);
    m_widthSpin->setValue(summary.props.widthM);
    m_heightSpin->setValue(summary.props.heightM);

    m_reservedInfoLabel->setText(
        QStringLiteral("当前支座 %1 个，基本工况 %2 个（%3），组合工况 %4 个。\n"
                       "完整支座/荷载工况编辑面板已预留接入点。")
            .arg(summary.supports.size())
            .arg(summary.basicCaseNames.size())
            .arg(summary.basicCaseNames.isEmpty() ? QStringLiteral("无") : summary.basicCaseNames.join(QStringLiteral(", ")))
            .arg(summary.combineCaseNames.size()));

    refreshDerivedSectionInfo();
    m_loading = false;
    setEditingDirty(false);
}

void PropertyPanel::focusCategory(const QString& categoryKey)
{
    if (!m_currentSummary.isOpen) {
        return;
    }
    if (categoryKey == QStringLiteral("geometry")) {
        m_scrollArea->ensureWidgetVisible(m_geomGroup);
        m_spanSpin->setFocus();
    } else if (categoryKey == QStringLiteral("material") || categoryKey == QStringLiteral("section")) {
        m_scrollArea->ensureWidgetVisible(m_matSecGroup);
        m_modulusSpin->setFocus();
    } else if (categoryKey == QStringLiteral("supports") || categoryKey == QStringLiteral("loadcases")) {
        m_scrollArea->ensureWidgetVisible(m_reservedGroup);
    } else {
        m_scrollArea->ensureWidgetVisible(m_projectGroup);
        m_titleEdit->setFocus();
    }
}

void PropertyPanel::showValidationMessage(const QString& message, bool isError)
{
    if (message.isEmpty()) {
        m_validationLabel->setVisible(false);
        return;
    }
    m_validationLabel->setText(message);
    m_validationLabel->setVisible(true);
    if (isError) {
        m_validationLabel->setStyleSheet(QStringLiteral(
            "QLabel {"
            "  padding: 5px 8px;"
            "  background-color: #fef2f2;"
            "  border: 1px solid #fca5a5;"
            "  border-radius: 3px;"
            "  color: #b91c1c;"
            "}"
        ));
    } else {
        m_validationLabel->setStyleSheet(QStringLiteral(
            "QLabel {"
            "  padding: 5px 8px;"
            "  background-color: #ecfdf5;"
            "  border: 1px solid #6ee7b7;"
            "  border-radius: 3px;"
            "  color: #047857;"
            "}"
        ));
    }
}

BasicProperties PropertyPanel::draftProperties() const
{
    BasicProperties props = m_currentSummary.props;
    props.title = m_titleEdit->text().trimmed();
    props.note = m_noteEdit->text().trimmed();
    props.primarySpanM = m_spanSpin->value();
    props.nElemPerM = m_meshSpin->value();
    props.modulusGPa = m_modulusSpin->value();
    props.densityKgM3 = m_densitySpin->value();
    props.allowStressMPa = m_allowStressSpin->value();
    props.widthM = m_widthSpin->value();
    props.heightM = m_heightSpin->value();
    return props;
}

void PropertyPanel::setDraftProperties(const BasicProperties& props)
{
    if (!m_currentSummary.isOpen) {
        return;
    }
    m_titleEdit->setText(props.title);
    m_noteEdit->setText(props.note);
    m_spanSpin->setValue(props.primarySpanM);
    m_meshSpin->setValue(props.nElemPerM);
    m_modulusSpin->setValue(props.modulusGPa);
    m_densitySpin->setValue(props.densityKgM3);
    m_allowStressSpin->setValue(props.allowStressMPa);
    m_widthSpin->setValue(props.widthM);
    m_heightSpin->setValue(props.heightM);
    onFieldEdited();
}

void PropertyPanel::triggerApply()
{
    onApplyClicked();
}

void PropertyPanel::triggerCancel()
{
    onCancelClicked();
}

void PropertyPanel::onFieldEdited()
{
    if (m_loading) {
        return;
    }
    refreshDerivedSectionInfo();
    setEditingDirty(true);
}

void PropertyPanel::onApplyClicked()
{
    if (!m_currentSummary.isOpen) {
        return;
    }
    emit applyRequested(draftProperties());
}

void PropertyPanel::onCancelClicked()
{
    if (!m_currentSummary.isOpen) {
        return;
    }
    loadFromSummary(m_currentSummary);
    emit editCancelled();
}

void PropertyPanel::refreshDerivedSectionInfo()
{
    if (m_currentSummary.props.sectionType != QStringLiteral("Rect")) {
        m_derivedLabel->setText(QStringLiteral("自定义截面（特性由导入文件提供）"));
        return;
    }
    const double b = m_widthSpin->value();
    const double h = m_heightSpin->value();
    if (b <= 0.0 || h <= 0.0) {
        m_derivedLabel->setText(QStringLiteral("矩形截面宽 b 与高 h 须大于 0 m"));
        return;
    }
    const double area = b * h;
    const double inertia = b * h * h * h / 12.0;
    const double modulusW = b * h * h / 6.0;
    m_derivedLabel->setText(
        QStringLiteral("A = %1 m² | I = %2 m⁴ | W = %3 m³")
            .arg(area, 0, 'f', 4)
            .arg(inertia, 0, 'f', 6)
            .arg(modulusW, 0, 'f', 5));
}

void PropertyPanel::setEditingDirty(bool dirty)
{
    m_formDirty = dirty;
    const bool enableButtons = m_currentSummary.isOpen && m_formDirty;
    m_applyButton->setEnabled(enableButtons);
    m_cancelButton->setEnabled(enableButtons);
}

} // namespace BridgeUI
