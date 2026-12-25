#include "BeamParameterPanel.h"

#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>

#include <iostream>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QLocale::setDefault(QLocale::c());
    BeamParameterPanel panel;
    auto project = BeamParameterPanel::initialProject();
    QString caseName;
    int applies = 0;
    QObject::connect(&panel, &BeamParameterPanel::parametersApplied, &panel,
                     [&](const Bridge::Project& candidate, const QString& selected) {
                         project = candidate;
                         caseName = selected;
                         ++applies;
                     });

    auto* span = panel.findChild<QLineEdit*>(QStringLiteral("span"));
    auto* modulus = panel.findChild<QLineEdit*>(QStringLiteral("modulus"));
    auto* width = panel.findChild<QLineEdit*>(QStringLiteral("sectionWidth"));
    auto* height = panel.findChild<QLineEdit*>(QStringLiteral("sectionHeight"));
    auto* point = panel.findChild<QLineEdit*>(QStringLiteral("pointLoad"));
    auto* uniform = panel.findChild<QLineEdit*>(QStringLiteral("uniformLoad"));
    auto* type = panel.findChild<QComboBox*>(QStringLiteral("loadType"));
    auto* status = panel.findChild<QLabel*>(QStringLiteral("status"));
    auto* apply = panel.findChild<QPushButton*>(QStringLiteral("apply"));
    if (!span || !modulus || !width || !height || !point || !uniform || !type || !status || !apply)
    {
        std::cerr << "Missing parameter editor control\n";
        return 1;
    }

    span->setText(QStringLiteral("12"));
    modulus->setText(QStringLiteral("35"));
    width->setText(QStringLiteral("0.4"));
    height->setText(QStringLiteral("0.8"));
    point->setText(QStringLiteral("120"));
    type->setCurrentIndex(1);
    uniform->setText(QStringLiteral("25"));
    type->setCurrentIndex(0);
    apply->click();
    const auto& p = project.basicCases[0].point.front();
    const auto& q = project.basicCases[1].udl.front();
    if (applies != 1 || caseName != QStringLiteral("P") || project.spans_m.front() != 12.0
        || project.supports.back().x_m != 12.0 || p.x_m != 6.0 || p.P_kN != 120.0
        || q.x1_m != 0.0 || q.x2_m != 12.0 || q.q_kN_per_m != 25.0
        || project.material.E_GPa != 35.0 || project.section.b_m != 0.4 || project.section.h_m != 0.8)
    {
        std::cerr << "Applying the point load produced unexpected project data\n";
        return 1;
    }

    type->setCurrentIndex(1);
    apply->click();
    if (applies != 2 || caseName != QStringLiteral("Q") || uniform->text() != QStringLiteral("25"))
    {
        std::cerr << "Switching load cases lost the selection or load value\n";
        return 1;
    }

    span->setText(QStringLiteral("13"));
    height->setText(QStringLiteral("0"));
    apply->click();
    if (applies != 2 || project.spans_m.front() != 12.0 || project.section.h_m != 0.8
        || status->text().isEmpty() || height->selectedText() != QStringLiteral("0"))
    {
        std::cerr << "Zero height was not rejected with the field selected\n";
        return 1;
    }
    std::cout << "Span, load switching and invalid-height checks passed\n";
}
