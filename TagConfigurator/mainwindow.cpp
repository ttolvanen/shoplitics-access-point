#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    /** Construct the MPipe messages needed for the Query "Job" **/
    /// New session
    m_sessionMsg = new MPipe_System_NewSession(true);
    m_sessionMsg->setSessionData(0x12, 0xFF, 0xFF, 0x40, 0x40, 220, 0x01);

    /// Open request
    /// @todo Change BROADCAST to ANYCAST when the tag clock can be set
    /// @todo Check if MPipe_System_OpenRequest class supports ANYCAST & MULTICAST!
    m_requestMsg = new MPipe_System_OpenRequest(SystemAPI::BROADCAST, true);

    /// Command template
    /// @todo Check if we need command extension & if MPipe_Query_PutCommand class supports it!
    m_commandMsg = new MPipe_Query_PutCommand(true);
    m_commandMsg->setCommandData(QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_FileFileCollection, QueryAPI::CAType_RAIND, false, false);

    /// Dialog template
    QByteArray tempRespChanList;
    m_dialogMsg = new MPipe_Query_PutDialog(true);
    /// Dialog timeout should be the same or less than the session timeout!
    m_dialogMsg->setDialogData(200, tempRespChanList);

    /// ISF Query template
    /// @note This needs to be updated for every query!
//    QByteArray tempComp;
//    queryMsg = new MPipe_Query_PutQuery(true);
//    queryMsg.setQueryData(QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, tempComp);

    /// ISF comparison template
    /// Compare UID
    m_isfCompMsg = new MPipe_Query_PutISFComp(true);
    m_isfCompMsg->setCompareData(false, 0x03, 0);   /// 0x03 == Real Time Scheduler

    /// ISF call template
    m_isfCallMsg = new MPipe_Query_PutISFCall(true);
    m_isfCallMsg->setCallData(false, 0xD2, 2, 0);   /// 0xD2 == ag_voltage_file

    /// Close request
    m_closeRequestMsg = new MPipe_System_CloseRequest(true);

    /// Begin dialog
    m_startFloodMsg = new MPipe_System_StartFlood(112, false);


    m_mpipe = new MPipe(QextSerialPort::EventDriven, false, this);
    m_client = new DASH7Client(m_mpipe, 0, this);
    m_com = new BasicCommunication(this);
    m_comm = new BasicCommunicationAdaptor(m_com);
    m_server = new DASH7Server(this);

    /// Connect client signals
    QObject::connect(m_server,   SIGNAL(reserveMPipe(const QObject*,int,bool&)),    m_client, SLOT(reserveMPipe(const QObject*,int,bool&)));
    QObject::connect(m_server,   SIGNAL(releaseMPipe(const QObject*)),              m_client, SLOT(releaseMPipe(const QObject*)));
    QObject::connect(m_server,   SIGNAL(sendMessage(const QObject*,MPipeMessage&)), m_client, SLOT(sendMessage(const QObject*,MPipeMessage&)));

    QObject::connect(m_com,     SIGNAL(reserveMPipe(const QObject*,int,bool&)),    m_client, SLOT(reserveMPipe(const QObject*,int,bool&)));
    QObject::connect(m_com,     SIGNAL(releaseMPipe(const QObject*)),              m_client, SLOT(releaseMPipe(const QObject*)));
    QObject::connect(m_com,     SIGNAL(sendMessage(const QObject*,MPipeMessage&)), m_client, SLOT(sendMessage(const QObject*,MPipeMessage&)));

    /// Connect messageToController signals
    QObject::connect(m_server,   SIGNAL(messageToController(MPipeMessage)), m_client, SIGNAL(messageToController(MPipeMessage)));
    QObject::connect(m_com,     SIGNAL(messageToController(MPipeMessage)), m_client, SIGNAL(messageToController(MPipeMessage)));

    QObject::connect(m_client, SIGNAL(announcementOfFile(MPipeMessage)),  this, SLOT(messageHandler(MPipeMessage)));
    QObject::connect(m_client, SIGNAL(messageToController(MPipeMessage)), this, SLOT(messageHandler(MPipeMessage)));
}

MainWindow::~MainWindow()
{
    this->disconnectMPipe();
    delete ui;
}

void MainWindow::tagListSelectionChanged(int rowNo)
{
    if(rowNo == -1) /// Taglist cleared
    {
        ui->updateButton->setEnabled(false);
    }
    else
    {
        ui->updateButton->setEnabled(true);
    }
}



void MainWindow::queryForTags()
{
    ui->tagList->clear();
    /// @todo Disable tagList and start queryTimer that enables it again when it times out

    /// Write factory encryption key to the gateaway
//    m_server->writeToISF(0,0,QByteArray());

    /// Create query and send it
    /// @todo Check if there is already a pending query "job" in the BasicCommunication
    if(m_comm->pendingJobCount() > 0) return;

    /// Create a new ISFQuery Job for BasicCommunication using the "custom Job interface"
    uint jobNo = m_comm->addJob(0x02, false);  /// 0x02 = readJob @todo move Job::Jobtype enum to common.h?

    /// New session
    if(!m_comm->addMessageToJob(jobNo, *m_sessionMsg))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add New Session message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Open request
    /// @todo Change BROADCAST to MULTICAST when the tag clock can be set
    /// @todo Check if MPipe_System_OpenRequest class supports MULTICAST!
    if(!m_comm->addMessageToJob(jobNo, *m_requestMsg))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Open Request message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Command template
    /// @todo Check if we need command extension & if MPipe_Query_PutCommand class supports it!
    if(!m_comm->addMessageToJob(jobNo, *m_commandMsg))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put Command template message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Dialog template
    if(!m_comm->addMessageToJob(jobNo, *m_dialogMsg))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put Dialog template message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    //    /// ISF Query template
    //    QByteArray tempComp;
    //    MPipe_Query_PutQuery queryMsg(true);
    //    queryMsg.setQueryData(QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThanOrEqual, tempComp);
    //    if(!m_comm->addMessageToJob(jobNo, m_queryMsg));
    //    {
    //        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put ISF Query template message to the BasicCommunication Job";
    //        m_comm->removeJob(jobNo);
    //        return;
    //    }

    /// ISF comparison template
    if(!m_comm->addMessageToJob(jobNo, *m_isfCompMsg))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put ISF Comparison template message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// ISF call template
    if(!m_comm->addMessageToJob(jobNo, *m_isfCallMsg))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Put ISF Call template message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Close request
    if(!m_comm->addMessageToJob(jobNo, *m_closeRequestMsg))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Close Request message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Begin dialog
    if(!m_comm->addMessageToJob(jobNo, *m_startFloodMsg))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to add Close Request message to the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }

    /// Run job
    if(!m_comm->runJob(jobNo))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR. Failed to start the BasicCommunication Job";
        m_comm->removeJob(jobNo);
        return;
    }
}

void MainWindow::updateTag()
{

}

void MainWindow::connectMPipe()
{
    if(!m_mpipe->isOpen())
    {
        m_mpipe->setPortName(ui->serialPortLineEdit->text());
        if(m_mpipe->open())
        {
            ui->disconnectButton->setEnabled(true);
            ui->connectButton->setEnabled(false);
            ui->queryButton->setEnabled(true);
            ui->tagList->setEnabled(true);
            ui->tagList->clear();
        }
    }
}

void MainWindow::disconnectMPipe()
{
    if(m_mpipe->isOpen())
    {
        m_mpipe->close();
    }
    ui->disconnectButton->setEnabled(false);
    ui->connectButton->setEnabled(true);
    ui->queryButton->setEnabled(false);
    ui->updateButton->setEnabled(false);
    ui->tagList->setEnabled(false);
}


void MainWindow::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Check if this was an ISF Query Response
    if(receivedMsg.DirectiveID() == ALP::DirID_Response && receivedMsg.DirectiveCMD() == ALP::DirCMD_ISFQueryResponse)
    {
        MPipe_Response_ISFQuery *responseMsg = (MPipe_Response_ISFQuery*)&receivedMsg;

        QString tagID = responseMsg->getSenderID();
        quint8 fileID, offset;
        QByteArray data;

        if(responseMsg->getPayloadData(fileID, offset, data))
        {
            if(fileID == 0xD2 && offset == 0 && data.length() == 2)  /// 0xD2 == ag_voltage_file
            {
                ui->tagList->addItem(tagID);
            }
        }
    }
}
