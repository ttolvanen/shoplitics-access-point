#include <QtCore/QCoreApplication>
#include <QtDBus/QDBusConnection>
#include "dash7client.h"
#include "dash7server.h"
#include "basiccommunication.h"
#include "displaydevice.h"
#include "dash7endpoint.h"
#include "dash7serveradaptor.h"
#include "dash7clientadaptor.h"
#include "dash7endpointadaptor.h"
#include "basiccommunicationadaptor.h"
#include "displaydeviceadaptor.h"
#include "mpipemessage.h"
//#include "mpipemessage_metatype_declaration.h"
#include "mpipe.h"
#include "logger.h"

#include "agaidiapimessages.h"

#define CLIENT_SERVICE "com.agaidi.Client"
#define CLIENT_PATH    "/DASH7Client"
#define SERVER_PATH    "/DASH7Server"
#define ENDPOINT_PATH  "/DASH7Endpoint"
#define COMM_PATH      "/BasicCommunication"
#define DISPLAY_PATH   "/DisplayDevice"


//Q_DECLARE_METATYPE(MPipeMessage)

int main(int argc, char *argv[])
{
//    qRegisterMetaType<MPipeMessage>("MPipeMessage");
//    qDBusRegisterMetaType<MPipeMessage>();

    QFile conf("clientconf");
    QString serialport;
    bool useGPIO = false;

    if (!conf.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        serialport = "/dev/ttyUSB0";
    }
    else
    {
        if(!conf.atEnd())
        {
            serialport = conf.readLine();
            serialport = serialport.left(serialport.length() - 1);
        }
        else
        {
            serialport = "/dev/ttyUSB0";
        }

        if(!conf.atEnd())
        {
            int temp = conf.readLine().toInt();
            if(temp == 1)
            {
                useGPIO = true;
            }
        }
    }

    MPipeMessage::registerMetaType();

#if QT_VERSION >= 0x040700
    QElapsedTimer uptime;
#endif
    QCoreApplication a(argc, argv);

    Logger *logger              = new Logger("client_log");

    QDBusConnection connection  = QDBusConnection::sessionBus();

    MPipe *mpipe                = new MPipe(QextSerialPort::EventDriven, useGPIO, &a);
#if QT_VERSION >= 0x040700
    DASH7Client *client         = new DASH7Client(mpipe, &uptime, &a);
#else
    DASH7Client *client         = new DASH7Client(mpipe, &a);
#endif
    DASH7Server *server         = new DASH7Server(&a);
    BasicCommunication *comm    = new BasicCommunication(&a);
    DisplayDevice *display      = new DisplayDevice(&a);
    DASH7Endpoint *endpoint     = new DASH7Endpoint(&a);


    if(!connection.interface()->isServiceRegistered(CLIENT_SERVICE))
    {
        DASH7ServerAdaptor *sAdaptor            = new DASH7ServerAdaptor(server);
        DASH7ClientAdaptor *cAdaptor            = new DASH7ClientAdaptor(client);
        DASH7EndpointAdaptor *eAdaptor          = new DASH7EndpointAdaptor(endpoint);
        DisplayDeviceAdaptor *displayAdaptor    = new DisplayDeviceAdaptor(display);
        BasicCommunicationAdaptor *commAdaptor  = new BasicCommunicationAdaptor(comm);

        if(!connection.registerService(CLIENT_SERVICE))
        {
            qFatal("Could not register service!");
        }
        if(!connection.registerObject(SERVER_PATH, server))
        {
            qFatal("Could not register server object!");
        }
        if(!connection.registerObject(CLIENT_PATH, client))
        {
            qFatal("Could not register client object!");
        }
        if(!connection.registerObject(ENDPOINT_PATH, endpoint))
        {
            qFatal("Could not register endpoint object!");
        }
        if(!connection.registerObject(COMM_PATH, comm))
        {
            qFatal("Could not register communication object!");
        }
        if(!connection.registerObject(DISPLAY_PATH, display))
        {
            qFatal("Could not register display device object!");
        }
    }

    QObject::connect(server,   SIGNAL(reserveMPipe(const QObject*,int,bool&)),    client, SLOT(reserveMPipe(const QObject*,int,bool&)));
    QObject::connect(server,   SIGNAL(releaseMPipe(const QObject*)),              client, SLOT(releaseMPipe(const QObject*)));
    QObject::connect(server,   SIGNAL(sendMessage(const QObject*,MPipeMessage&)), client, SLOT(sendMessage(const QObject*,MPipeMessage&)));

    QObject::connect(comm,     SIGNAL(reserveMPipe(const QObject*,int,bool&)),    client, SLOT(reserveMPipe(const QObject*,int,bool&)));
    QObject::connect(comm,     SIGNAL(releaseMPipe(const QObject*)),              client, SLOT(releaseMPipe(const QObject*)));
    QObject::connect(comm,     SIGNAL(sendMessage(const QObject*,MPipeMessage&)), client, SLOT(sendMessage(const QObject*,MPipeMessage&)));

    QObject::connect(display,  SIGNAL(sendShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)),     comm, SLOT(shellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)));
    QObject::connect(display,  SIGNAL(sendFastShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)), comm, SLOT(unicastFastShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)));
//    QObject::connect(display, SIGNAL(addJob(QObject*,Job::JobType,uint&)), comm, SLOT(addJob(QObject*,Job::JobType,uint&)));
//    QObject::connect(display, SIGNAL(addMessageToJob(quint32,MPipeMessage,bool&)), comm, SLOT(addMessageToJob(quint32,MPipeMessage,bool&)));
//    QObject::connect(display, SIGNAL(removeJob(quint32,bool&)), comm, SLOT(removeJob(quint32,bool&)));
//    QObject::connect(display, SIGNAL(runJob(quint32,bool&)), comm, SLOT(runJob(quint32,bool&)));

    QObject::connect(endpoint, SIGNAL(sendFastShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)), comm, SLOT(/*shellCommand*/unicastFastShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)));
    QObject::connect(endpoint, SIGNAL(sendShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)), comm, SLOT(shellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)));
    QObject::connect(endpoint, SIGNAL(write(QObject*,quint64,quint8,ALP::FileBlock,quint16,QByteArray,bool)), comm, SLOT(write(QObject*,quint64,quint8,ALP::FileBlock,quint16,QByteArray,bool)));
    QObject::connect(endpoint, SIGNAL(read(QObject*,quint64,quint8,ALP::FileBlock,quint16,quint16,bool)),     comm, SLOT(read(QObject*,quint64,quint8,ALP::FileBlock,quint16,quint16,bool)));

    QObject::connect(client,   SIGNAL(shutdownCalled()), &a, SLOT(quit()));

    /// Connect messageToController signals
    QObject::connect(server,   SIGNAL(messageToController(MPipeMessage)), client, SIGNAL(messageToController(MPipeMessage)));
    QObject::connect(comm,     SIGNAL(messageToController(MPipeMessage)), client, SIGNAL(messageToController(MPipeMessage)));

    /// Connect logger signals
    QObject::connect(mpipe,    SIGNAL(logEvent(const QString&)), logger, SLOT(logEvent(const QString&)), Qt::QueuedConnection);
    QObject::connect(server,   SIGNAL(logEvent(const QString&)), logger, SLOT(logEvent(const QString&)), Qt::QueuedConnection);
    QObject::connect(comm,     SIGNAL(logEvent(const QString&)), logger, SLOT(logEvent(const QString&)), Qt::QueuedConnection);
    QObject::connect(display,  SIGNAL(logEvent(const QString&)), logger, SLOT(logEvent(const QString&)), Qt::QueuedConnection);
    QObject::connect(client,   SIGNAL(logEvent(const QString&)), logger, SLOT(logEvent(const QString&)), Qt::QueuedConnection);
    QObject::connect(endpoint, SIGNAL(logEvent(const QString&)), logger, SLOT(logEvent(const QString&)), Qt::QueuedConnection);


    mpipe->setPortName(serialport);
    if(!mpipe->open())
    {
        serialport.prepend("Failed to open serial port: ");
        qFatal(serialport.toAscii().data());
    }

    return a.exec();
}
