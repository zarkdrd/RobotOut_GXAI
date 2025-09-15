#include <QApplication>
#include "asvrhandler.h"
#include "amylog.h"
#include "widget.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    AMylog::getInstance().SetPrefix("RobotCtrlGX");
    logInfo(QString::fromLocal8Bit("RobotCtrlGX Start"));
    Widget w;
    w.show();
    return a.exec();
}
