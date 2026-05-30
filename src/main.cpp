#include "mainwindow.h"
#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 全局字体
    QFont font("Microsoft YaHei UI", 10);
    a.setFont(font);

    a.setApplicationName("IoT Monitor");
    a.setApplicationVersion("2.0.0");
    a.setOrganizationName("IoT Lab");

    MainWindow w;
    w.show();
    return a.exec();
}
