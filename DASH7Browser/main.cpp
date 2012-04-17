#include <QtGui/QApplication>
#include "dash7browser.h"


int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    DASH7Browser w;
    w.show();

    return a.exec();
}
