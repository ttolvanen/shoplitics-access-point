#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QFile>
#include <QDateTime>
#include <QDebug>

class Logger : public QObject
{
    Q_OBJECT
public:
    explicit Logger(QString filename, QObject *parent = 0);

signals:

public slots:
    void logEvent(const QString &event);

private:
    QFile logFile;

};

#endif // LOGGER_H
