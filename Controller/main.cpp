#include <QtCore/QCoreApplication>
#include <QDBusConnection>
//#include "stdio.h"
#include <parser.h>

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
#include "sc1/sc1_core.h"
#elif CONTROLLER_LOGIC == CL_SC2
#include "sc2_core.h"
#elif CONTROLLER_LOGIC == CL_ES
#include "es/es_core.h"
#endif

#define CLIENT_SERVICE "com.agaidi.Client"
#define DISPLAY_PATH   "/DisplayDevice"
#define COMM_PATH      "/BasicCommunication"
#define CLIENT_PATH    "/DASH7Client"
#define SERVER_PATH    "/DASH7Server"
#define ENDPOINT_PATH  "/DASH7Endpoint"


int main(int argc, char *argv[])
{
    qDebug() << "Controller version:" << VERSION;

    MPipeMessage::registerMetaType();
    qRegisterMetaType<QList<Action*> >("QList<Action*>");
    qRegisterMetaType<QVariant>("QVariant");
    qRegisterMetaType<QMap<QString,QString> >("QMap<QString,QString>");
//    qRegisterMetaType<QHash<QString,QHash<int,QByteArray> > >("QHash<QString,QHash<int,QByteArray> >");
//    qRegisterMetaType<QList<Action*> & >("QList<Action*> & ");


    QCoreApplication a(argc, argv);

    /// Open D-Bus connection
    QDBusConnection connection = QDBusConnection::sessionBus();
    /// Connect D-Bus interface classes
    com::agaidi::DisplayDevice display(CLIENT_SERVICE, DISPLAY_PATH, connection);
//    if(!display.isValid()) qFatal("Failed to connect the DisplayDevice dbus interface");
    com::agaidi::BasicCommunication comm(CLIENT_SERVICE, COMM_PATH, connection);
//    if(!comm.isValid()) qFatal("Failed to connect the BasicCommunication dbus interface");
    com::agaidi::DASH7Client client(CLIENT_SERVICE, CLIENT_PATH, connection);
//    if(!client.isValid()) qFatal("Failed to connect the DASH7Client dbus interface");
    com::agaidi::DASH7Server server(CLIENT_SERVICE, SERVER_PATH, connection);
//    if(!server.isValid()) qFatal("Failed to connect the DASH7Server dbus interface");
    com::agaidi::DASH7Endpoint endpoint(CLIENT_SERVICE, ENDPOINT_PATH, connection);
//    if(!endpoint.isValid()) qFatal("Failed to connect the DASH7Endpoint dbus interface");

    QFile conf("controllerconf");
//    QString apid;
    QJson::Parser par;
    bool ok = true;

    ControllerCore *core;
    BackendRESTConnection *backend;

    if (conf.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QVariantMap data = par.parse(conf.readAll(), &ok).toMap();

        if(!ok)
        {
            /// LE GASP! A GOTO! :O
            goto noSavedData;
        }

        backend = new BackendRESTConnection(data.value("BackendRESTConnection").toMap());

#if CONTROLLER_LOGIC == CL_SC1
            core = new SC1_Core(&comm, &endpoint, &client, &server, &display, backend, data, &a);
#elif CONTROLLER_LOGIC == CL_SC2
            core = new SC2_Core(&comm, &endpoint, &client, &server, &display, backend, data, &a);
#elif CONTROLLER_LOGIC == CL_ES
            core = new ES_Core (&comm, &endpoint, &client, &server, &display, backend, data, &a);
#endif
    }
    else
    {
noSavedData:
        /// Default APID
        QString apid;
//        apid = "1122334455667788";
//        apid = "00000000000000A1";
//        apid = "1DAAAA1DBBBBBBA2";
        apid = "88888888888888A0";


        //    BackendRESTConnection backend("http://agaididevelopment.cloudapp.net", 81, "/APRestService.svc");
        backend = new BackendRESTConnection("http://dev.office.agaidi.com", 81, "/APRestService.svc");
        //    BackendRESTConnection backend("http://ecosign.agaidi.com", 81, "/APRestService.svc";

#if CONTROLLER_LOGIC == CL_SC1
            core = new SC1_Core(&comm, &endpoint, &client, &server, &display, backend, apid/*.toULongLong(NULL, 16)*/, &a);
#elif CONTROLLER_LOGIC == CL_SC2
            core = new SC2_Core(&comm, &endpoint, &client, &server, &display, backend, apid/*.toULongLong(NULL, 16)*/, &a);
#elif CONTROLLER_LOGIC == CL_ES
            core = new ES_Core (&comm, &endpoint, &client, &server, &display, backend, apid/*.toULongLong(NULL, 16)*/, &a);
#endif
    }

//    qDebug() << "apid" << apid;
//    qDebug() << "apid" << apid.toULongLong(NULL, 16);

    /// Default dbus callback signals
    QObject::connect(&client, SIGNAL(announcementOfFile(MPipeMessage)),  core, SLOT(messageHandler(MPipeMessage)));
    QObject::connect(&client, SIGNAL(messageToController(MPipeMessage)), core, SLOT(messageHandler(MPipeMessage)));
//    QObject::connect(&comm,   SIGNAL(messageToController(MPipeMessage)), &core, SLOT(messageHandler(MPipeMessage)));

    /// Backend response signal
    QObject::connect(backend, SIGNAL(response(bool,quint32,QVariant)), core, SLOT(backendResponseHandler(bool,quint32,QVariant)));
//    QObject::connect(&backend, SIGNAL(defaultTagParameters(QHash<QString,QHash<int,QByteArray> >*)), &core, SLOT(updateDefaultTagParameters(QHash<QString,QHash<int,QByteArray> >*)),
//                     Qt::QueuedConnection);

    /// Connect exitEventLoop signal
    QObject::connect(core, SIGNAL(exitEventLoop()), &a, SLOT(quit()));

    int retval = a.exec();

    delete backend;
    delete core;

    return retval;
}

