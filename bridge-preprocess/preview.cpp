#include "BeamParameterPanel.h"

#include <QApplication>
#include <QDockWidget>
#include <QLabel>
#include <QMainWindow>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QMainWindow window;
    window.setWindowTitle(QObject::tr("简支梁参数预览"));
    window.resize(850, 450);

    auto project = BeamParameterPanel::initialProject();
    auto* summary = new QLabel(&window);
    summary->setAlignment(Qt::AlignCenter);
    summary->setWordWrap(true);
    window.setCentralWidget(summary);
    const auto showProject = [&](const QString& caseName) {
        const auto& point = project.basicCases[0].point.front();
        const auto& uniform = project.basicCases[1].udl.front();
        summary->setText(QObject::tr("已应用工况 %1\n跨径 %2 m，右支座 x = %3 m\n集中力 x = %4 m，均布荷载区间 [%5, %6] m")
                             .arg(caseName).arg(project.spans_m.front()).arg(project.supports.back().x_m)
                             .arg(point.x_m).arg(uniform.x1_m).arg(uniform.x2_m));
    };

    auto* dock = new QDockWidget(QObject::tr("模型参数"), &window);
    auto* panel = new BeamParameterPanel(dock);
    dock->setWidget(panel);
    window.addDockWidget(Qt::RightDockWidgetArea, dock);
    QObject::connect(panel, &BeamParameterPanel::parametersApplied, &window,
                     [&](const Bridge::Project& candidate, const QString& caseName) {
                         project = candidate;
                         showProject(caseName);
                     });
    showProject(QStringLiteral("P"));
    window.show();
    return app.exec();
}
