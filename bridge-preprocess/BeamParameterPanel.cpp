#include "BeamParameterPanel.h"

#include "BeamSolver.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QStackedLayout>

#include <cmath>

Bridge::Project BeamParameterPanel::initialProject()
{
    Bridge::Project project;
    project.spans_m = {10.0};
    project.supports = {{0.0, Bridge::SupportType::Roller}, {10.0, Bridge::SupportType::Roller}};
    project.material.E_GPa = 30.0;
    project.section.b_m = 0.3;
    project.section.h_m = 0.6;
    project.hasSection = true;

    Bridge::BasicLoadCase point;
    point.name = "P";
    point.point = {{5.0, 100.0}};
    Bridge::BasicLoadCase uniform;
    uniform.name = "Q";
    uniform.udl = {{0.0, 10.0, 20.0}};
    project.basicCases = {point, uniform};
    return project;
}

BeamParameterPanel::BeamParameterPanel(QWidget* parent) : QWidget(parent)
{
    auto* form = new QFormLayout(this);
    const auto project = initialProject();
    const auto makeField = [this](const char* name, double value) {
        auto* field = new QLineEdit(QLocale().toString(value, 'g', 12), this);
        field->setObjectName(QLatin1String(name));
        return field;
    };
    span_ = makeField("span", project.spans_m.front());
    modulus_ = makeField("modulus", project.material.E_GPa);
    width_ = makeField("sectionWidth", project.section.b_m);
    height_ = makeField("sectionHeight", project.section.h_m);
    form->addRow(tr("跨径 (m)"), span_);
    form->addRow(tr("弹性模量 (GPa)"), modulus_);
    form->addRow(tr("截面宽度 (m)"), width_);
    form->addRow(tr("截面高度 (m)"), height_);

    loadType_ = new QComboBox(this);
    loadType_->setObjectName(QStringLiteral("loadType"));
    loadType_->addItem(tr("跨中集中力 (kN)"), QStringLiteral("P"));
    loadType_->addItem(tr("全跨均布荷载 (kN/m)"), QStringLiteral("Q"));
    form->addRow(tr("荷载工况"), loadType_);

    auto* loadEditor = new QWidget(this);
    auto* loadStack = new QStackedLayout(loadEditor);
    pointLoad_ = makeField("pointLoad", project.basicCases[0].point.front().P_kN);
    uniformLoad_ = makeField("uniformLoad", project.basicCases[1].udl.front().q_kN_per_m);
    loadStack->addWidget(pointLoad_);
    loadStack->addWidget(uniformLoad_);
    form->addRow(tr("荷载大小"), loadEditor);
    connect(loadType_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            loadStack, &QStackedLayout::setCurrentIndex);

    auto* applyButton = new QPushButton(tr("应用"), this);
    applyButton->setObjectName(QStringLiteral("apply"));
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("status"));
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    form->addRow(applyButton);
    form->addRow(status_);
    connect(applyButton, &QPushButton::clicked, this, &BeamParameterPanel::apply);
    connect(loadType_, QOverload<int>::of(&QComboBox::currentIndexChanged), status_, &QLabel::clear);
}

bool BeamParameterPanel::readPositive(QLineEdit* field, const QString& label, double& value)
{
    bool parsed = false;
    value = QLocale().toDouble(field->text().trimmed(), &parsed);
    if (parsed && std::isfinite(value) && value > 0.0)
        return true;

    status_->setText(tr("%1必须为大于零的有限数字。").arg(label));
    field->setFocus();
    field->selectAll();
    return false;
}

void BeamParameterPanel::apply()
{
    auto project = initialProject();
    double& span = project.spans_m.front();
    if (!readPositive(span_, tr("跨径"), span)
        || !readPositive(modulus_, tr("弹性模量"), project.material.E_GPa)
        || !readPositive(width_, tr("截面宽度"), project.section.b_m)
        || !readPositive(height_, tr("截面高度"), project.section.h_m))
        return;

    auto& point = project.basicCases[0].point.front();
    auto& uniform = project.basicCases[1].udl.front();
    if (!readPositive(pointLoad_, tr("跨中集中力"), point.P_kN))
    {
        loadType_->setCurrentIndex(0);
        readPositive(pointLoad_, tr("跨中集中力"), point.P_kN);
        return;
    }
    if (!readPositive(uniformLoad_, tr("全跨均布荷载"), uniform.q_kN_per_m))
    {
        loadType_->setCurrentIndex(1);
        readPositive(uniformLoad_, tr("全跨均布荷载"), uniform.q_kN_per_m);
        return;
    }

    project.supports.back().x_m = span;
    point.x_m = span / 2.0;
    uniform.x2_m = span;

    const QString caseName = loadType_->currentData().toString();
    Bridge::ErrorCode error;
    std::string message;
    if (!Bridge::BeamSolver::validate(project, caseName.toStdString(), error, message))
    {
        status_->setText(QString::fromStdString(message));
        return;
    }
    status_->setText(tr("参数已应用"));
    emit parametersApplied(project, caseName);
}
