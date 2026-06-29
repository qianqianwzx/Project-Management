#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Traffic Light Studio");
    QApplication::setOrganizationName("QtTrafficLight");

    MainWindow window;
    window.resize(1320, 860);
    window.show();

    return QApplication::exec();
}
