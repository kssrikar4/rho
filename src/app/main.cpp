#include "ui/MainWindow.h"

#include <QApplication>
#include <QIcon>
#include <QSurfaceFormat>

int main(int argc, char* argv[]) {
    QSurfaceFormat fmt;
    fmt.setDepthBufferSize(24);
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setSamples(4);
    QSurfaceFormat::setDefaultFormat(fmt);

    QApplication app(argc, argv);
    app.setApplicationName("rho");
    app.setApplicationVersion("2026.1.0");
    app.setOrganizationName("rho");
    app.setWindowIcon(QIcon(":/logo.png"));

    rho::ui::MainWindow win;
    win.show();

    return app.exec();
}
