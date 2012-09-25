#ifndef APPLICATIONSTATEMACHINE_H
#define APPLICATIONSTATEMACHINE_H

#include <QObject>
#include "dash7communicationstatemachine.h"
#include "sc1_core.h"

class ApplicationStateMachine : public QObject
{
    Q_OBJECT
public:
    explicit ApplicationStateMachine(QObject *parent = 0);
    
signals:
    
public slots:
    
};

#endif // APPLICATIONSTATEMACHINE_H
