#ifndef CLIENTENGINE_H
#define CLIENTENGINE_H

#include <QObject>
#include <QMutex>

class ClientEngine : public QObject
{
    Q_OBJECT
public:
    explicit ClientEngine(QObject *parent = 0);

signals:

public slots:
    void sendMessage(const QByteArray& message);
    void dataReceived(const QByteArray& data);

private:
    QMutex *m_mutex;

};

#endif // CLIENTENGINE_H
