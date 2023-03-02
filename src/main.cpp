#include "MainWindow.h"
#include "MainApp.h"
#include "Global.h"
#include <QDebug>

int main(int argc, char *argv[])
{
    MainApp a(argc, argv);
    if (a.isRunning())
    {
        return !a.sendMessage("Wake up!");
    }

    Global g;

    MainWindow w;
    w.show();

    a.setActivationWindow(&w);

    return a.exec();
}
