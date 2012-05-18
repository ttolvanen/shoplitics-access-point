#ifndef SC1_CONTROLLERLOGIC_H
#define SC1_CONTROLLERLOGIC_H

#include <QObject>
#include "clientcommunicationhandler.h"

class ClientCommunicationHandler;

class ControllerLogic : public QObject
{
    Q_OBJECT
public:
    explicit ControllerLogic(ClientCommunicationHandler *commHandler);
    
signals:
    
public slots:
    void messageHandler(const MPipeMessage &receivedMsg);

private slots:
    void attElapsed();

private:
    ClientCommunicationHandler *m_commHandler;

    QTimer *m_attTimer;
    int m_att;  /// @todo Do we need this separate int or can we just use the interval property of the m_attTimer?
    
};

#endif // SC1_CONTROLLERLOGIC_H
