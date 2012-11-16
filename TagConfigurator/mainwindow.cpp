#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->statusBar()->setSizeGripEnabled(false);
    this->setFixedSize(this->size());

    QRegExp re("[0-9A-Fa-f]*");
    QRegExpValidator *hexValid = new QRegExpValidator();
    hexValid->setRegExp(re);
    ui->factoryKeyLineEdit->setValidator(hexValid);
    ui->newKeyLineEdit->setValidator(hexValid);


    /// Construct the Client classes
    m_mpipe = new MPipe(QextSerialPort::EventDriven, false, this);
    m_client = new DASH7Client(m_mpipe, 0, this);
    m_com = new BasicCommunication(this);
    m_comm = new BasicCommunicationAdaptor(m_com);
    m_server = new DASH7Server(this);


    /** Construct the MPipe messages needed for the Query "Job" **/
    /// New session
    m_sessionMsg = new MPipe_System_NewSession(true);
    m_sessionMsg->setSessionData(0x12, 0xFF, 0xFF, 0x40, 0x40, 220, 0x01);
    m_comm->setChannelID(0x12);
    m_comm->setSubnet(0xFF);
    m_comm->setSubnetMask(0xFF);
    m_comm->setFrameControlFlags(0x40);
    m_comm->setFrameControlFlagMask(0x40);
    m_comm->setSessionTimeout(220);
    m_comm->setDLLS(0x01);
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
    m_comm->setDialogResponseTimeout(200);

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

    QObject::connect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,quint8,quint8,int)));
    QObject::connect(m_comm, SIGNAL(error(int)), this, SLOT(commError(int)));

    m_updateState = 0;
    m_updateTimer.setInterval(2000);
    QObject::connect(&m_updateTimer, SIGNAL(timeout()), this, SLOT(updateTimeout()));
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

    /// Check if there is already a pending query "job" in the BasicCommunication
    if(m_comm->pendingJobCount() > 0) return;

    /// Write the selected encryption key to the gateaway
    /// @todo Check if the selected line edit is empty and if it is inform the user
    QByteArray key;
    if(ui->newKeyRadioButton->isChecked())
    {
        key = QByteArray::fromHex(ui->newKeyLineEdit->text().toAscii());
    }
    else
    {
        key = QByteArray::fromHex(ui->factoryKeyLineEdit->text().toAscii());
    }

    if(!m_server->writeToISF(0x0F,0,key))
    {
        return;
    }

//    key.clear();
//    if(m_server->readFromISF(0x0F, 0, 16, key))
//    {
//        ui->tagList->addItem("key from isfb" + key.toHex());
//    }
//    else
//    {
//        return;
//    }


    /// Create a new ISFQuery Job for BasicCommunication using the "custom Job interface"
    uint jobNo = m_comm->addJob(0x02, false);  /// 0x02 = readJob @todo move Job::Jobtype enum either to common.h or to basiccommunicationadaptor.h?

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
            m_updateState = 0;
        }
    }
}

void MainWindow::disconnectMPipe()
{
    if(m_mpipe->isOpen())
    {
        m_mpipe->close();
    }
    m_updateState = 0;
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

void MainWindow::checkFactoryKeyValidity()
{
    if(ui->factoryKeyLineEdit->text().length() < 32)    /// Unnecessary?
    {
        if(ui->factoryKeyLineEdit->text().length() % 2)
        {
            ui->factoryKeyLineEdit->setText(ui->factoryKeyLineEdit->text().prepend("0"));
        }
    }
}

void MainWindow::checkNewKeyValidity()
{
    if(ui->newKeyLineEdit->text().length() < 32)    /// Unnecessary?
    {
        if(ui->newKeyLineEdit->text().length() % 2)
        {
           ui->newKeyLineEdit->setText(ui->newKeyLineEdit->text().prepend("0"));
        }
    }
}

void MainWindow::updateSelectedTag()
{
    ui->updateButton->setEnabled(false);
    qint32 currentTime = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000;
    QByteArray time; /*= QByteArray::fromRawData((char*)&currentTime, 4);*/ /*QByteArray::number((qint32)(QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000), 16);*/
    time.append(*((quint8*)(&currentTime)+3));
    time.append(*((quint8*)(&currentTime)+2));
    time.append(*((quint8*)(&currentTime)+1));
    time.append(*(char*)&currentTime);

    QString tagID = ((QListWidgetItem*)ui->tagList->selectedItems().at(0))->text();
    if(tagID.isEmpty()) return;

    /// Write the UTC time to the tag
    m_comm->write(tagID.toULongLong(0,16), 0x03, ALP::ISFB, 0, time, true);
    m_updateTimer.start();
    m_updateState = 1;
//    /// Write new key
//    m_comm->write(tagID.toULongLong(0,16), 0x0F, ALP::ISFB, 0, key, true);
}

void MainWindow::writeResult(const QString &tagID, quint8 rssi, quint8 fileID, int errorValue)
{
    /// @todo check tagID

    if(errorValue == 0) /// No error
    {
        if(fileID == 0x03 && m_updateState == 1)  /// Time
        {
            if(ui->newKeyLineEdit->text().isEmpty()) return;
            QByteArray key = QByteArray::fromHex(ui->newKeyLineEdit->text().toAscii());

            /// Write new key
            m_comm->write(tagID.toULongLong(0,16), 0x0F, ALP::ISFB, 0, key, true);
            m_updateState = 2;
        }
        else if(fileID == 0x0F && m_updateState == 2)  /// Key
        {
            m_updateTimer.stop();
            ui->statusBar->showMessage("Key successfully written to tag" + tagID, 5000);
            m_updateState = 0;
            ui->updateButton->setEnabled(true);
        }
    }
    else
    {
        ui->updateButton->setEnabled(true);
        ui->statusBar->showMessage("Tag update failed");
        m_updateState = 0;
    }
}

void MainWindow::commError(int)
{
    /// @todo Check error value
    if(m_updateState > 0)
    {
        ui->updateButton->setEnabled(true);
        ui->statusBar->showMessage("Tag update failed");
        m_updateState = 0;
    }
}

void MainWindow::updateTimeout()
{
    ui->updateButton->setEnabled(true);
    ui->statusBar->showMessage("Tag update timed out");
    m_updateState = 0;
}
