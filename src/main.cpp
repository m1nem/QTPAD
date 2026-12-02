#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("QtPad"));
    app.setApplicationName(QStringLiteral("Xbox360VirtualController"));
    app.setApplicationVersion(QStringLiteral("0.2.0"));

    MainWindow window;
    window.show();

    return app.exec();
}
