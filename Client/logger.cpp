#include "logger.h"

Logger::Logger(QString /*filename*/, QObject *parent) :
    QObject(parent)
{
    /// Set file name and open file
//    logFile.setFileName(filename);
//    if(!logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
//    {
//        qFatal("Error. Could not open log file");
//    }
}

void Logger::logEvent(const QString &/*event*/)
{
    /// Check if file is open
//    if(logFile.isOpen())
//    {
//        logFile.write((QDateTime::currentDateTime().toString("hh:mm:ss dd.MM.yyyy -") + " " + event + "\n").toAscii());
//        logFile.flush();
//    }
//    else
//    {
//        qDebug() << "Error. Could not log event, file not open.";
//    }
}
