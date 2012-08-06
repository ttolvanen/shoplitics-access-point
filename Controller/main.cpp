#include <QtCore/QCoreApplication>
#include <QDBusConnection>
//#include "stdio.h"

#include "controller_conf.h"
#include "backendrestconnection.h"
#include "backendcommunicationhandler.h"
//#include "clientcommunicationhandler.h"
#include "controllercore.h"

#include "displaydeviceinterface.h"
#include "basiccommunicationinterface.h"
#include "dash7clientinterface.h"
#include "dash7serverinterface.h"
#include "dash7endpointinterface.h"

#include "lzg/datacompressor.h"
#include "mpipemessage.h"
#include "agaidiapimessages.h"

#if CONTROLLER_LOGIC == CL_SC1
#include "sc1_core.h"
#elif CONTROLLER_LOGIC == CL_SC2
#include "sc2_core.h"
#elif CONTROLLER_LOGIC == CL_ES
#include "es_core.h"
#endif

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
    qRegisterMetaType<QVariant>("QVariant");
    qRegisterMetaType<QMap<QString,QString> >("QMap<QString,QString>");
//    qRegisterMetaType<QHash<QString,QHash<int,QByteArray> > >("QHash<QString,QHash<int,QByteArray> >");
//    qRegisterMetaType<QList<Action*> & >("QList<Action*> & ");


    QFile conf("controllerconf");
    QString apid;

    if (!conf.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        /// Default APID
        apid = QString::number(0x1122334455667788ull, 16);
    }
    else
    {
        if(!conf.atEnd())
        {
            apid = conf.readLine();
            apid = apid.left(apid.length() - 1);
        }
    }

//    qDebug() << "apid" << apid;
//    qDebug() << "apid" << apid.toULongLong(NULL, 16);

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

    BackendRESTConnection backend("http://e2e93336ac7e4b35b033a87b947049ba.cloudapp.net" /*/APRestService.svc,*/, 81,  apid.toULongLong(NULL, 16) /*1122334455667788ull /*, &backendThread*/);
//    BackendRESTConnection backend("http://testing1agaidibe.cloudapp.net/", apid.toULongLong(NULL, 16) /*1122334455667788ull /*, &backendThread*/);

#if CONTROLLER_LOGIC == CL_SC1
    SC1_Core core(&comm, &endpoint, &client, &server, &display, &backend, apid.toULongLong(NULL, 16), &a);
#elif CONTROLLER_LOGIC == CL_SC2
    SC2_Core core(&comm, &endpoint, &client, &server, &display, &backend, apid.toULongLong(NULL, 16), &a);
#elif CONTROLLER_LOGIC == CL_ES
    ES_Core core(&comm, &endpoint, &client, &server, &display, &backend, apid.toULongLong(NULL, 16)/*1122334455667788ull*/, &a);
#endif


//    /// @test TESTING
//    QObject::connect(&client, SIGNAL(announcementOfFile(quint64)), &clientHandler, SLOT(test(quint64)));
    QObject::connect(&client, SIGNAL(messageToController(MPipeMessage)), &core, SLOT(messageHandler(MPipeMessage)));
    QObject::connect(&comm,  SIGNAL(messageToController(MPipeMessage)), &core, SLOT(messageHandler(MPipeMessage)));

//    /// @note This is probably unnecessary, QNetworkAccessManager runs the http queries in a separate thread(s) anyway (?)
//    QThread backendThread/*(&a)*/;

//    backendThread.setObjectName("Backend Thread");
//    QThread::currentThread()->setObjectName("Main Thread");

//    backend.moveToThread(&backendThread);
//    BackendCommunicationHandler backendHandler(1122334455667788, &backend);
//    backendHandler.moveToThread(&backendThread);

    /// "backend" to "backend handler"
//    QObject::connect(&backend, SIGNAL(newActionList(QList<Action*>)), &core, SLOT(newActions(QList<Action*>)), Qt::QueuedConnection);//&backendHandler, SLOT(newActionList(QList<Action*>)));
//    QObject::connect(&backend, SIGNAL(newActionListJSON(QVariant)), &core, SLOT(newActions(QVariant)), Qt::QueuedConnection);//&backendHandler, SIGNAL(newActionsToClientHandler(QVariant)));
//    QObject::connect(&backend, SIGNAL(newActionIDList(QMap<QString,QString>)), &core, SLOT(newActionIDs(QMap<QString,QString>)), Qt::QueuedConnection);
//    QObject::connect(&backend, SIGNAL(newActionJSON(QVariant)), &core, SLOT(newAction(QVariant)), Qt::QueuedConnection);
//    QObject::connect(&backend, SIGNAL(actionDeletedFromBackend(QString)), &backendHandler, SLOT(actionDeletedFromBackend(QString)));
//    QObject::connect(&backend, SIGNAL(deleteActionFailed(QString)), &backendHandler, SLOT(actionDone(QString)));
//    QObject::connect(&backend, SIGNAL(actionDeletedFromBackend(QString)), &core, SLOT(actionDeletedFromBackend(QString)), Qt::QueuedConnection);

    /// "backend handler" to "backend"
//    QObject::connect(&backendHandler, SIGNAL(getActionList(quint64)), &backend, SLOT(getAPActionQueue(quint64)));

    /// "Backend handler" signals to "client handler" slots
//    QObject::connect(&backendHandler, SIGNAL(newActionsToClientHandler(QVariant)), &clientHandler,
//                     SLOT(newActions(QVariant)), Qt::QueuedConnection);
//    QObject::connect(&backendHandler, SIGNAL(deleteTagAction(QString)), &clientHandler, SLOT(actionDeletedFromBackend(QString)), Qt::QueuedConnection);

    /// "Client handler" to "backend handler"
//    QObject::connect(&clientHandler, SIGNAL(actionDone(QString)), &backendHandler, SLOT(actionDone(QString)), Qt::QueuedConnection);
//    QObject::connect(&core, SIGNAL(actionDone(QString)), &backend, SLOT(deleteAPAction(QString)), Qt::QueuedConnection);

    /// "Client handler" to "backend" (Should these go through "backend handler" first?)
//    QObject::connect(&clientHandler, SIGNAL(sendTagRSSIToBackend(quint64,quint8)), &backend, SLOT(putTagRSSIValue(quint64,quint8)), Qt::QueuedConnection);
//    QObject::connect(&clientHandler, SIGNAL(sendTagVoltageToBackend(quint64,float)), &backend, SLOT(putTagVoltage(quint64,float)), Qt::QueuedConnection);
//    QObject::connect(&core, SIGNAL(sendTagStatusToBackend(quint64,qint8,float)), &backend, SLOT(putTag(quint64,qint8,float)), Qt::QueuedConnection);
//    QObject::connect(&core, SIGNAL(newTagFound(quint64)), &backend, SLOT(putNewTag(quint64)), Qt::QueuedConnection);
//    QObject::connect(&core, SIGNAL(getAction(QString)), &backend, SLOT(getAction(QString)), Qt::QueuedConnection);

    /// "Backend" to "Client handler" signals
    QObject::connect(&backend, SIGNAL(response(bool,quint32,QVariant)), &core, SLOT(backendResponseHandler(bool,quint32,QVariant)));
//    QObject::connect(&backend, SIGNAL(defaultTagParameters(QHash<QString,QHash<int,QByteArray> >*)), &core, SLOT(updateDefaultTagParameters(QHash<QString,QHash<int,QByteArray> >*)),
//                     Qt::QueuedConnection);

    /// @test Test GetContent
//    QObject::connect(&backend, SIGNAL(newContent(QVariant)), &core, SLOT(newContent(QVariant)), Qt::QueuedConnection);

//    backendThread.start();
//    backend.requestToken();

//    backend.deleteAPAction(1122334455667788, "e1e257b7-d18e-4218-9476-4ea56e454e9f");

    /// Start backend timer
//    backend.queryBackend();
//    backend.startBackendTimer();

//    core.queryBackend();

    int retval = a.exec();


    return retval;
}

