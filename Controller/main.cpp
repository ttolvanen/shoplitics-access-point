#include <QtCore/QCoreApplication>
#include <QDBusConnection>
//#include "stdio.h"
#include "backendrestconnection.h"
#include "backendcommunicationhandler.h"
#include "clientcommunicationhandler.h"

#include "displaydeviceinterface.h"
#include "basiccommunicationinterface.h"
#include "dash7clientinterface.h"
#include "dash7serverinterface.h"
#include "dash7endpointinterface.h"

#include "lzg/datacompressor.h"
#include "mpipemessage.h"
#include "agaidiapimessages.h"

/// @todo Create an #if thingy here to include the right controllerlogic header!
#include "sc1_controllerlogic.h"

#define CLIENT_SERVICE "com.agaidi.Client"
#define DISPLAY_PATH   "/DisplayDevice"
#define COMM_PATH      "/BasicCommunication"
#define CLIENT_PATH    "/DASH7Client"
#define SERVER_PATH    "/DASH7Server"
#define ENDPOINT_PATH  "/DASH7Endpoint"


int main(int argc, char *argv[])
{
    MPipeMessage::registerMetaType();
    qRegisterMetaType<QList<Action*> >("QList<Action*>");
//    qRegisterMetaType<QHash<QString,QHash<int,QByteArray> > >("QHash<QString,QHash<int,QByteArray> >");
//    qRegisterMetaType<QList<Action*> & >("QList<Action*> & ");

    QCoreApplication a(argc, argv);

    /// Open D-Bus connection
    QDBusConnection connection = QDBusConnection::sessionBus();
    /// Connect D-Bus interface classes
    com::agaidi::DisplayDevice display(CLIENT_SERVICE, DISPLAY_PATH, connection);
//    if(!display.isValid()) qFatal("Failed to connect the DisplayDevice dbus interface");
//    display.moveToThread(&clientThread);
    com::agaidi::BasicCommunication comm(CLIENT_SERVICE, COMM_PATH, connection);
//    if(!comm.isValid()) qFatal("Failed to connect the BasicCommunication dbus interface");
//    comm.moveToThread(&clientThread);
    com::agaidi::DASH7Client client(CLIENT_SERVICE, CLIENT_PATH, connection);
//    if(!client.isValid()) qFatal("Failed to connect the DASH7Client dbus interface");
//    client.moveToThread(&clientThread);
    com::agaidi::DASH7Server server(CLIENT_SERVICE, SERVER_PATH, connection);
//    if(!server.isValid()) qFatal("Failed to connect the DASH7Server dbus interface");
//    server.moveToThread(&clientThread);
    com::agaidi::DASH7Endpoint endpoint(CLIENT_SERVICE, ENDPOINT_PATH, connection);
//    if(!endpoint.isValid()) qFatal("Failed to connect the DASH7Endpoint dbus interface");
//    endpoint.moveToThread(&clientThread);

    ControllerLogic cLogic;
    ClientCommunicationHandler clientHandler(&comm, &endpoint, &client, &server, &display, &cLogic, 1122334455667788, &a);
//    clientHandler.moveToThread(&clientThread);
//    clientThread.start();

//    /// @test TESTING
//    QObject::connect(&client, SIGNAL(announcementOfFile(quint64)), &clientHandler, SLOT(test(quint64)));
    QObject::connect(&client, SIGNAL(messageToController(MPipeMessage)), &clientHandler, SLOT(messageHandler(MPipeMessage)));
    QObject::connect(&comm,  SIGNAL(messageToController(MPipeMessage)), &clientHandler, SLOT(messageHandler(MPipeMessage)));

    /// @note This is probably unnecessary, QNetworkAccessManager runs the http queries in a separate thread(s) anyway (?)
//    QThread backendThread/*(&a)*/;

//    backendThread.setObjectName("Backend Thread");
    QThread::currentThread()->setObjectName("Main Thread");

    BackendRESTConnection backend("http://d862fcd9ee414be0b88bb4865e36b7ed.cloudapp.net/APRestService.svc/",1122334455667788 /*, &backendThread*/);
//    backend.moveToThread(&backendThread);
//    BackendCommunicationHandler backendHandler(1122334455667788, &backend);
//    backendHandler.moveToThread(&backendThread);

    /// "backend" to "backend handler"
    QObject::connect(&backend, SIGNAL(newActionList(QList<Action*>)), &clientHandler, SLOT(newActions(QList<Action*>)), Qt::QueuedConnection);//&backendHandler, SLOT(newActionList(QList<Action*>)));
//    QObject::connect(&backend, SIGNAL(newActionListJSON(QVariant)), &clientHandler, SLOT(newActions(QVariant)), Qt::QueuedConnection);//&backendHandler, SIGNAL(newActionsToClientHandler(QVariant)));
//    QObject::connect(&backend, SIGNAL(actionDeletedFromBackend(QString)), &backendHandler, SLOT(actionDeletedFromBackend(QString)));
//    QObject::connect(&backend, SIGNAL(deleteActionFailed(QString)), &backendHandler, SLOT(actionDone(QString)));
    QObject::connect(&backend, SIGNAL(actionDeletedFromBackend(QString)), &clientHandler, SLOT(actionDeletedFromBackend(QString)), Qt::QueuedConnection);

    /// "backend handler" to "backend"
//    QObject::connect(&backendHandler, SIGNAL(getActionList(quint64)), &backend, SLOT(getAPActionQueue(quint64)));

    /// "Backend handler" signals to "client handler" slots
//    QObject::connect(&backendHandler, SIGNAL(newActionsToClientHandler(QVariant)), &clientHandler,
//                     SLOT(newActions(QVariant)), Qt::QueuedConnection);
//    QObject::connect(&backendHandler, SIGNAL(deleteTagAction(QString)), &clientHandler, SLOT(actionDeletedFromBackend(QString)), Qt::QueuedConnection);

    /// "Client handler" to "backend handler"
//    QObject::connect(&clientHandler, SIGNAL(actionDone(QString)), &backendHandler, SLOT(actionDone(QString)), Qt::QueuedConnection);
    QObject::connect(&clientHandler, SIGNAL(actionDone(QString)), &backend, SLOT(deleteAPAction(QString)), Qt::QueuedConnection);

    /// "Client handler" to "backend" (Should these go through "backend handler" first?)
//    QObject::connect(&clientHandler, SIGNAL(sendTagRSSIToBackend(quint64,quint8)), &backend, SLOT(putTagRSSIValue(quint64,quint8)), Qt::QueuedConnection);
//    QObject::connect(&clientHandler, SIGNAL(sendTagVoltageToBackend(quint64,float)), &backend, SLOT(putTagVoltage(quint64,float)), Qt::QueuedConnection);
    QObject::connect(&clientHandler, SIGNAL(sendTagStatusToBackend(quint64,quint8,float)), &backend, SLOT(putTag(quint64,quint8,float)), Qt::QueuedConnection);
    QObject::connect(&clientHandler, SIGNAL(newTagFound(quint64)), &backend, SLOT(putNewTag(quint64)), Qt::QueuedConnection);

    /// "Backend" to "Client handler" signals
    QObject::connect(&backend, SIGNAL(defaultTagParameters(QHash<QString,QHash<int,QByteArray> >*)), &clientHandler, SLOT(updateDefaultTagParameters(QHash<QString,QHash<int,QByteArray> >*)),
                     Qt::QueuedConnection);

//    backendThread.start();
//    backend.requestToken();

//    backend.deleteAPAction(1122334455667788, "e1e257b7-d18e-4218-9476-4ea56e454e9f");

    /// Start backend timer
    backend.startBackendTimer();

    int retval = a.exec();


    return retval;
}

