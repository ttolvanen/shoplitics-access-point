#include "clientengine.h"

ClientEngine::ClientEngine(QObject *parent) :
    QObject(parent)
{
    m_mutex = new QMutex();
}

ClientEngine::~ClientEngine()
{
    m_mutex->unlock();
    delete m_mutex;
}

void sendMessage(const QByteArray& message);
void dataReceived(const QByteArray& data);
