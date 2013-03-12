#ifndef BACKENDCOMMUNICATIONHANDLER_H
#define BACKENDCOMMUNICATIONHANDLER_H

#include <QObject>

class BackendCommunicationHandler : public QObject
{
    Q_OBJECT
public:
    explicit BackendCommunicationHandler(QObject *parent = 0);
    
signals:
    
public slots:
    
};

#endif // BACKENDCOMMUNICATIONHANDLER_H
