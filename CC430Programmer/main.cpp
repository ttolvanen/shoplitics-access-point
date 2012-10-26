#include <QByteArray>
#include <QFile>
#include <QDebug>
#include "cc430programmer.h"

int main(int argc, char *argv[])
{
    QByteArray fileData;
    QFile file("blink_cc430.txt");
    if(!file.open(QIODevice::ReadOnly))
    {
        qDebug() << "ERROR. Failed to open the new CC430 firmware file!";
        return -1;
    }
    fileData = file.readAll();
    CC430Programmer prog("/dev/ttyUSB0");
    prog.parseTxtData(fileData);
    if(prog.CC430_fwUpdate(fileData, true) < 0)
    {
        qDebug() << "ERROR. Failed to write the new CC430 firmware to device!";
        return -1;
    }
}
