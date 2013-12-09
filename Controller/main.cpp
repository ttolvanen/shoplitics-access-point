/// These two defines are needed for ncurses
/// (Actually only the second line should be needed. The first one is here just in case...)
#define _XOPEN_SOURCE 1
#define _XOPEN_SOURCE_EXTENDED 1
#include <QtCore/QCoreApplication>
#include <QFile>
#include <parser.h>

#include <fcntl.h>
#include <stdio.h>

#include "controller_conf.h"
#include "backendrestconnection.h"
#include "controllercore.h"

#if defined(USE_UI)
#include "ui.h"
#include "backenduitab.h"
#include "rawoutputuitab.h"
#include "rtlsuitab.h"
#include "testuitab.h"
#endif

#include "displaydevice.h"
#include "basiccommunication.h"
#include "dash7client.h"
#include "dash7server.h"
#include "dash7endpoint.h"
#include "mpipe.h"

#include "lzg/datacompressor.h"
#include "mpipemessage.h"
#include "agaidiapimessages.h"

#if (CONTROLLER_LOGIC != CL_P2D && defined(Q_WS_QWS) && defined(USE_UI))
#include "modemstatusreader.h"
#endif

#if CONTROLLER_LOGIC == CL_SC1
#include "sc1/sc1_core.h"
#elif CONTROLLER_LOGIC == CL_SC2
#include "sc2_core.h"
#elif CONTROLLER_LOGIC == CL_ES
#include "es/es_core.h"
#elif CONTROLLER_LOGIC == CL_P2D
#include "p2d/p2d_core.h"
    #if defined(Q_WS_QWS)
    #include "nmeareader.h"
    #endif
#elif CONTROLLER_LOGIC == CL_RTLS
#include "rtls/rtlscore.h"
#endif

#ifndef Q_OS_WIN32
#include <signal.h>
static void sigTerm(int)
{
    /// Do nothing, this signal is handled in the ui input thread. (Handling should probably be moved to this thread?)
//    qDebug() << "WOO";
}
#endif

QByteArray readMac(const QString &fileName);

int main(int argc, char *argv[])
{
    setlocale(LC_ALL, "en_US.UTF-8");
    qDebug() << "Controller version:" << VERSION;

    MPipeMessage::registerMetaType();
    qRegisterMetaType<QList<Action*> >("QList<Action*>");
    qRegisterMetaType<QVariant>("QVariant");
    qRegisterMetaType<QMap<QString,QString> >("QMap<QString,QString>");
//    qRegisterMetaType<QHash<QString,QHash<int,QByteArray> > >("QHash<QString,QHash<int,QByteArray> >");
//    qRegisterMetaType<QList<Action*> & >("QList<Action*> & ");

    QCoreApplication a(argc, argv);

    QFile conf("controllerconf");
//    QString apid;
    QJson::Parser par;
    bool ok = true;
    bool useGPIO;
    QString serialport;

#if defined(Q_WS_QWS)
    useGPIO = true;
#if (CONTROLLER_LOGIC == CL_P2D || CONTROLLER_LOGIC == CL_RTLS)
    serialport = "/dev/ttySP1";
#else
    serialport = "/dev/ttyO0";
#endif
#elif defined(Q_WS_X11)
    useGPIO = false;
    serialport = "/dev/ttyUSB1";
#elif defined(Q_WS_WIN32)
    useGPIO = false;
    serialport = "COM6";
#endif

    /** Client classes **/
    MPipe *mpipe = new MPipe(QextSerialPort::EventDriven, useGPIO, &a);


#if QT_VERSION >= 0x040700
    QElapsedTimer uptime;
    DASH7Client *client         = new DASH7Client(mpipe, &uptime, &a);
#else
    DASH7Client *client         = new DASH7Client(mpipe, &a);
#endif
    DASH7Server *server         = new DASH7Server(&a);
    BasicCommunication *comm    = new BasicCommunication(&a);
    DisplayDevice *display      = new DisplayDevice(&a);
    DASH7Endpoint *endpoint     = new DASH7Endpoint(&a);

    /** **** Client signals *******/
    /// @todo A lot of these signals are completely unnecessary and should be replaced by just letting higher level classes have pointer(s) to the lower class(es)
    QObject::connect(server,   SIGNAL(reserveMPipe(const QObject*,int,bool&)),    client, SLOT(reserveMPipe(const QObject*,int,bool&)));
    QObject::connect(server,   SIGNAL(releaseMPipe(const QObject*)),              client, SLOT(releaseMPipe(const QObject*)));
    QObject::connect(server,   SIGNAL(sendMessage(const QObject*,MPipeMessage&)), client, SLOT(sendMessage(const QObject*,MPipeMessage&)));
//    QObject::connect(server,   SIGNAL(reset()), client, SLOT(reset()));

    QObject::connect(comm,     SIGNAL(reserveMPipe(const QObject*,int,bool&)),    client, SLOT(reserveMPipe(const QObject*,int,bool&)));
    QObject::connect(comm,     SIGNAL(releaseMPipe(const QObject*)),              client, SLOT(releaseMPipe(const QObject*)));
    QObject::connect(comm,     SIGNAL(sendMessage(const QObject*,MPipeMessage&)), client, SLOT(sendMessage(const QObject*,MPipeMessage&)));

    QObject::connect(display,  SIGNAL(sendShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)),     comm, SLOT(shellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)));
    QObject::connect(display,  SIGNAL(sendFastShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)), comm, SLOT(unicastFastShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)));

    QObject::connect(endpoint, SIGNAL(sendFastShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)), comm, SLOT(/*shellCommand*/unicastFastShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)));
    QObject::connect(endpoint, SIGNAL(sendShellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)), comm, SLOT(shellCommand(QObject*,quint64,quint8,quint8,QByteArray,bool,bool)));
    QObject::connect(endpoint, SIGNAL(write(QObject*,quint64,quint8,ALP::FileBlock,quint16,QByteArray,bool)), comm, SLOT(write(QObject*,quint64,quint8,ALP::FileBlock,quint16,QByteArray,bool)));
    QObject::connect(endpoint, SIGNAL(read(QObject*,quint64,quint8,ALP::FileBlock,quint16,quint16,quint8,ALP::FileBlock,quint16,bool)),     comm, SLOT(read(QObject*,quint64,quint8,ALP::FileBlock,quint16,quint16,quint8,ALP::FileBlock,quint16,bool)));

    /// Connect messageToController signals
    QObject::connect(server,   SIGNAL(messageToController(MPipeMessage)), client, SIGNAL(messageToController(MPipeMessage)));
    QObject::connect(comm,     SIGNAL(messageToController(MPipeMessage)), client, SIGNAL(messageToController(MPipeMessage)));

#ifdef USE_UI
    /** UI **/
    UI *ui;
#ifndef Q_OS_WIN32
    signal(SIGTERM, &sigTerm);
#endif
#endif

    /** Controller classes **/
    ControllerCore *core;
    BackendRestConnection *backend;
#if CONTROLLER_LOGIC == CL_P2D
    BackendRestConnection *rtlsBackend;
    #if defined(Q_WS_QWS)
        NMEAReader *nmeaReader;
    #endif
#endif

    if(conf.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QVariantMap data = par.parse(conf.readAll(), &ok).toMap();
        conf.close();

        if(!ok)
        {
            /// LE GASP! A GOTO! :O (It jumps to the else-branch below)
            goto noSavedData;
        }

        /// Read serialport name from conf file
        if(data.contains("Serialport"))
        {
            serialport = data.value("Serialport").toString();
        }

        /// Connect serialport
        mpipe->setPortName(serialport);
        if(!mpipe->open())
        {
            serialport.prepend("Failed to open serial port: ");
            qFatal("%s", serialport.toAscii().data());
        }

        backend = new BackendRestConnection(data.value("BackendRESTConnection").toMap());

        /// If there is now UID data in the conf-file we read the eth0 mac address
        if(!data.value("Core").toMap().contains("APID"))
        {
            QString apid = readMac("/sys/class/net/eth0/address");
            if(!apid.isEmpty())
            {
                QVariantMap tempMap = data.value("Core").toMap();
                tempMap.insert("APID", apid);
                data.insert("Core", tempMap);
            }
            else
            {
                /// Do we call qFatal or not?
                qFatal("NO UID!");
            }
        }

#ifdef USE_UI
        ui = new UI(data.value("Core").toMap().value("APID").toByteArray());
#endif


#if CONTROLLER_LOGIC == CL_SC1
        core = new SC1_Core(comm, endpoint, client, server, display, backend, data, &a);
#elif CONTROLLER_LOGIC == CL_SC2
        core = new SC2_Core(comm, endpoint, client, server, display, backend, data, &a);
#elif CONTROLLER_LOGIC == CL_ES
        core = new ES_Core (comm, endpoint, client, server, display, backend, data, &a);
#elif CONTROLLER_LOGIC == CL_P2D
        /// Read IMEI file
        if(QFile::exists("/root/imei"))
        {
            QFile imeiFile("/root/imei");
            if(imeiFile.open(QIODevice::ReadOnly | QIODevice::Text))
            {
                QString apid = imeiFile.readAll().trimmed();
                if(!apid.isEmpty())
                {
//                    qDebug() << "IMEI" << apid;

                    while(apid.length() < 16)
                    {
                        apid.prepend("0");
                    }

//                    qDebug() << "IMEI" << apid;

//                    qDebug() << "Saved APID value" << data.value("Core").toMap().value("APID").toString();

                    /// Check if the APID in the save file is the same as the IMEI if not set the IMEI as the APID
                    if(data.value("P2D_Core").toMap().value("APID").toString() != apid)
                    {
                        QVariantMap tempMap = data.value("Core").toMap();
                        tempMap.insert("APID", apid);
                        data.insert("Core", tempMap);

//                        qDebug() << "Saved APID value" << data.value("Core").toMap().value("APID").toString();

//                        qDebug() << data.value("P2D_Core").toMap().value("APID").toString();
                    }
                }
                imeiFile.close();
            }
        }

        rtlsBackend = new BackendRestConnection(data.value("RTLSBackendRESTConnection").toMap());
        core = new P2D_Core (comm, endpoint, client, server, display, backend, rtlsBackend, data, &a);
        /// RTLS Backend response signal
        QObject::connect(rtlsBackend, SIGNAL(response(int, bool,quint32,QVariant)), core, SLOT(backendResponseHandler(int, bool,quint32,QVariant)));
    #if defined(Q_WS_QWS)
        nmeaReader = new NMEAReader("/dev/ttyUSB1", &a);
    #endif
#elif CONTROLLER_LOGIC == CL_RTLS
        core = new RtlsCore(comm, endpoint, client, server, display, backend, data, &a);
#ifdef USE_UI
        /// Create Core specific tabs
        RtlsUiTab *rtlsTab = new RtlsUiTab();
        ui->addTab(rtlsTab);
        QObject::connect(core, SIGNAL(status(QList<Beacon*>&,int)), rtlsTab, SLOT(rtlsStatus(QList<Beacon*>&,int)));
        QObject::connect(core, SIGNAL(vpnStatus(QString,bool,QString)), rtlsTab, SLOT(vpnStatus(QString,bool,QString)));
        QObject::connect(core, SIGNAL(gatewayParameters(QByteArray)), rtlsTab, SLOT(gatewayParams(QByteArray)));
#endif  // USE_UI
#endif  // CONTROLLER_LOGIC
    }
    else
    {
noSavedData:
        /// Connect serialport
        mpipe->setPortName(serialport);
        if(!mpipe->open())
        {
            serialport.prepend("Failed to open serial port: ");
            qFatal("%s", serialport.toAscii().data());
        }

        /// Default APID
        QString apid = readMac("/sys/class/net/eth0/address");
        if(apid.isEmpty())
        {
            /// Do we call qFatal or not?
            qFatal("NO UID!");
        }
//        apid = "88888888888888A0";
//        apid = "88888888888888A3";
#ifdef USE_UI
        ui = new UI(apid.toAscii());
#endif

#if CONTROLLER_LOGIC == CL_SC1
        backend = new BackendRestConnection("http://core.agaidi.com", 81, "/APRestService.svc", QUrl("https://agaidiac.accesscontrol.windows.net/v2/OAuth2-13"), "APClient", "APPassword");
        core = new SC1_Core(comm, endpoint, client, server, display, backend, apid, &a);
#elif CONTROLLER_LOGIC == CL_SC2
        core = new SC2_Core(comm, endpoint, client, server, display, backend, apid, &a);
#elif CONTROLLER_LOGIC == CL_ES
        backend = new BackendRESTConnection("http://ecosign.agaidi.com", 81, "/APRestService.svc", QUrl("https://agaidiac.accesscontrol.windows.net/v2/OAuth2-13"), "APClient", "APPassword");
        core = new ES_Core (comm, endpoint, client, server, display, backend, apid, &a);
#elif CONTROLLER_LOGIC == CL_P2D
        apid = "0359628040161262";
        backend = new BackendRestConnection("http://194.136.85.118", 444, "/APRestService.svc", QUrl("http://194.136.85.118:444/WrapAuthenticate.ashx"), "ap", "073e6da251e5c6c792c340acacef6eec3e87941865ffd7e2f86a8190aad30e51");
        /// Read IMEI file
        if(QFile::exists("/root/imei"))
        {
            QFile imeiFile("/root/imei");
            if(imeiFile.open(QIODevice::ReadOnly | QIODevice::Text))
            {
                apid = imeiFile.readAll().trimmed();
                if(!apid.isEmpty())
                {
                    while(apid.length() < 16)
                    {
                        apid.prepend("0");
                    }
                }
                imeiFile.close();
            }
        }

        rtlsBackend = new BackendRestConnection("http://194.136.85.118", 442, "");
        core = new P2D_Core (comm, endpoint, client, server, display, backend, rtlsBackend, apid, &a);
        /// RTLS Backend response signal
        QObject::connect(rtlsBackend, SIGNAL(response(int, bool,quint32,QVariant)), core, SLOT(backendResponseHandler(int, bool,quint32,QVariant)));
    #if defined(Q_WS_QWS)
        nmeaReader = new NMEAReader("/dev/ttyUSB1", &a);
    #endif
#elif CONTROLLER_LOGIC == CL_RTLS
        backend = new BackendRestConnection("http://core.agaidi.com", 81, "/APRestService.svc", QUrl("https://agaidiac.accesscontrol.windows.net/v2/OAuth2-13"), "APClient", "APPassword");
        core = new RtlsCore(comm, endpoint, client, server, display, backend, apid, &a);
#ifdef USE_UI
        /// Create Core Specific tabs and connect signals
        RtlsUiTab *rtlsTab = new RtlsUiTab();
        ui->addTab(rtlsTab);
        QObject::connect(core, SIGNAL(status(QList<Beacon*>&,int)), rtlsTab, SLOT(rtlsStatus(QList<Beacon*>&,int)));
        QObject::connect(core, SIGNAL(vpnStatus(QString,bool,QString)), rtlsTab, SLOT(vpnStatus(QString,bool,QString)));
        QObject::connect(core, SIGNAL(gatewayParameters(QByteArray)), rtlsTab, SLOT(gatewayParams(QByteArray)));
#endif  // USE_UI
#endif  // CONTROLLER_LOGIC
    }

    /// Client logging signals
    QObject::connect(mpipe,  SIGNAL(logEvent(Client::EventType,QString,QString)), backend, SLOT(postApEvent(Client::EventType,QString,QString)));
    QObject::connect(client, SIGNAL(logEvent(Client::EventType,QString,QString)), backend, SLOT(postApEvent(Client::EventType,QString,QString)));
    QObject::connect(comm,   SIGNAL(logEvent(Client::EventType,QString,QString)), backend, SLOT(postApEvent(Client::EventType,QString,QString)));
    QObject::connect(server, SIGNAL(logEvent(Client::EventType,QString,QString)), backend, SLOT(postApEvent(Client::EventType,QString,QString)));

#ifdef USE_UI
    /// Create common UI tabs
    BackendUiTab *backendTab = new BackendUiTab();
    ui->addTab(backendTab);
    RawOutputUiTab *rawoutputTab = new RawOutputUiTab();
    ui->addTab(rawoutputTab);
    TestUiTab *testTab = new TestUiTab();
    ui->addTab(testTab);

    /// Connect UI signals
    QObject::connect(backend, SIGNAL(status(QList<RestRequest*>,QList<RestRequest*>)), backendTab, SLOT(backendStatus(QList<RestRequest*>,QList<RestRequest*>)));
    QObject::connect(ui, SIGNAL(quit()), core, SLOT(shutDown()));

    /// Raw output UI signals
    QObject::connect(backend, SIGNAL(rawOutput(QString)), rawoutputTab, SLOT(rawInput(QString)));
    QObject::connect(core,    SIGNAL(rawOutput(QString)), rawoutputTab, SLOT(rawInput(QString)));

    QObject::connect(comm,   SIGNAL(rawOutput(QString)),  rawoutputTab, SLOT(rawInput(QString)));
    QObject::connect(client, SIGNAL(rawOutput(QString)),  rawoutputTab, SLOT(rawInput(QString)));
    QObject::connect(server, SIGNAL(rawOutput(QString)),  rawoutputTab, SLOT(rawInput(QString)));
    QObject::connect(mpipe,  SIGNAL(rawOutput(QString)),  rawoutputTab, SLOT(rawInput(QString)));

    /// Construct ModemStatusReader & connect signals to UI if Core type is not P2D & compiling to embedded
#if (CONTROLLER_LOGIC != CL_P2D && defined(Q_WS_QWS))
    ModemStatusReader *modemReader = new ModemStatusReader("/dev/ttyUSB2", 5000, &a);
    QObject::connect(modemReader, SIGNAL(current3GStatus(int,int,int)),    ui, SLOT(input3gStatus(int,int,int)));
    QObject::connect(modemReader, SIGNAL(rawOutput(QString)),    rawoutputTab, SLOT(rawInput(QString)));
    modemReader->open();
#endif
#endif //USE_UI

    /// Default client callback signals
    QObject::connect(client, SIGNAL(announcementOfFile(MPipeMessage)),  core, SLOT(messageHandler(MPipeMessage)));
    QObject::connect(client, SIGNAL(messageToController(MPipeMessage)), core, SLOT(messageHandler(MPipeMessage)));


    /// Backend response signal
    QObject::connect(backend, SIGNAL(response(BackendRestConnection::RestRequestType,QVariant)), core, SLOT(backendResponseHandler(BackendRestConnection::RestRequestType,QVariant)));

    /// Connect exitEventLoop signal
    QObject::connect(core, SIGNAL(exitEventLoop()), &a, SLOT(quit()));

#if CONTROLLER_LOGIC == CL_P2D
    #if defined(Q_WS_QWS)
    QObject::connect(nmeaReader, SIGNAL(receivedNMEA(QVariantMap)), core, SLOT(parseNMEA(QVariantMap)));
    nmeaReader->open();
    #endif
#endif

    int retval = a.exec();

    delete backend;
#if CONTROLLER_LOGIC == CL_P2D
    delete rtlsBackend;
#endif
#ifdef USE_UI
#if (CONTROLLER_LOGIC != CL_P2D && defined(Q_WS_QWS))
    modemReader->close();
#endif
    delete ui;
#endif
    delete core;
    qDebug() << "Software exiting";

    return retval;
}


/// (Tries to) Read the MAC address from the /sys/class/net/eth0/address file and removes the ':' chars from it
QByteArray readMac(const QString &fileName)
{
    int macAddr = open(fileName.toAscii().data(), O_RDONLY);
    QByteArray addr;
    if(macAddr > 0)
    {
        addr.resize(17);

        int bytesRead = 0;
        int i = 0;
        do
        {
            bytesRead += read(macAddr, addr.data() + bytesRead, 17 - bytesRead);
        }
        while(bytesRead < 17 && ++i < 10);
        close(macAddr);

        //qDebug() << "Read MAC address:" << addr << " Length:" << addr.length();

        if(bytesRead == 17)
        {
            /// Remove the colons
            addr = addr.replace(':', "");
            /// Prepend zeroes to make the id long enough (16 chars)
            while(addr.length() < 16)
            {
                addr.prepend("0");
            }
            addr = addr.toUpper();
        }
        else
        {
            addr.clear();
        }
    }
    return addr;
}
