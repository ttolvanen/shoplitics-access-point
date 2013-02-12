#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    bool editKeys = false;
    if(argc > 1)
    {
        if(QString(argv[1]) == "-editKeys") editKeys = true;
    }
    MainWindow w;
    w.show();
    w.toggleKeyEdits(editKeys);
    
    return a.exec();
}
