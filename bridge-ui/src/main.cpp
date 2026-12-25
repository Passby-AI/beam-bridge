#include "MainWindow.h"

#include <QApplication>
#include <QStyleFactory>

int main(int argc, char* argv[])
{
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling, true);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps, true);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("BeamBridge"));
    app.setOrganizationName(QStringLiteral("BeamBridge"));
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    BridgeUI::MainWindow window;
    window.show();

    return app.exec();
}
