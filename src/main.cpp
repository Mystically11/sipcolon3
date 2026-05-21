#include <QApplication>
#include "ui/MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    app.setApplicationName("sipcolon3");
    app.setOrganizationName("mystically");
    app.setOrganizationDomain("mystically.dev");
    app.setApplicationVersion("0.1.0");
    app.setWindowIcon(QIcon(":/icons/sipcolon3.png"));

    MainWindow w;
    w.show();

    return app.exec();
}
