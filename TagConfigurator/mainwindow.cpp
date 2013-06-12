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
    ui->channelLineEdit->setValidator(hexValid);

    /// Load settings from file
    QString serPort, factoryKey, newKey;

    QFile settings("tc_settings.ini");
    if(!settings.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        serPort    = "COM3";
        factoryKey = "0B1528FAE563057299D4A4A83572366C";
        newKey = "0B1528FAE563057299D4A4A83572366C";
    }
    else
    {
        settings.readLine();

        serPort = settings.readLine();
        serPort = serPort.remove("SerialPort=");
        if(serPort.isEmpty()) serPort = "COM3";

        factoryKey = settings.readLine();
        factoryKey = factoryKey.remove("FactoryKey=");
        if(factoryKey.isEmpty()) factoryKey = "0B1528FAE563057299D4A4A83572366C";

        newKey = settings.readLine();
        newKey = newKey.remove("NewKey=");
        if(newKey.isEmpty()) newKey = "0B1528FAE563057299D4A4A83572366C";
    }

    ui->factoryKeyLineEdit->setText(factoryKey.trimmed());
    ui->newKeyLineEdit->setText(newKey.trimmed());
    ui->serialPortLineEdit->setText(serPort.trimmed());

    settings.close();

    /// Construct the Client classes
    m_mpipe = new MPipe(QextSerialPort::EventDriven, false, this);
    m_client = new DASH7Client(m_mpipe, 0, this);
    m_comm = new BasicCommunication(this);
//    m_comm = new BasicCommunicationAdaptor(m_com);
    m_server = new DASH7Server(this);


    /** Construct the MPipe messages needed for the Query "Job" **/
    /// New session
//    m_sessionMsg = new MPipe_System_NewSession(true);
//    m_sessionMsg->setSessionData(0x12, 0xFF, 0xFF, 0x40, 0x40, 220, QByteArray(1,(char)0x01));
    quint8 channel = ui->channelLineEdit->text().toUShort(0, 16);
    m_comm->setChannelID(channel);
//    m_comm->setChannelID(0x12);
    m_comm->setSubnet(0xFF);
    m_comm->setSubnetMask(0xFF);
    m_comm->setFrameControlFlags(0x40);
    m_comm->setFrameControlFlagMask(0x40);
    m_comm->setSessionTimeout(220);
    m_comm->setDialogResponseTimeout(200);
    m_comm->setClientResponseTimeout(1000);
    m_comm->setDllsHeader(QByteArray(1,(char)0x01));
    m_comm->setSynctrainLength(ui->synctrainLengthSpinBox->value());



////    qDebug() << "Current DLLS HEADER" << (quint8)m_comm->dllsHeader().data()[0];
//    /// Open request
//    m_requestMsg = new MPipe_System_OpenRequest(SystemAPI::BROADCAST, true);

//    /// Command template
//    m_commandMsg = new MPipe_Query_PutCommand(true);
//    m_commandMsg->setCommandData(QueryAPI::CmdType_NA2PRequest, QueryAPI::Opcode_FileFileCollection, QueryAPI::CAType_RAIND, false, false);

//    /// Dialog template
//    QByteArray tempRespChanList;
//    m_dialogMsg = new MPipe_Query_PutDialog(true);
//    /// Dialog timeout should be the same or less than the session timeout!
//    m_dialogMsg->setDialogData(200, tempRespChanList);
//    m_comm->setDialogResponseTimeout(200);

//    /// ISF Query template
//    /// @note This needs to be updated for every query!
////    QByteArray tempComp;
//    m_queryMsg = new MPipe_Query_PutQuery(true);
////    queryMsg.setQueryData(QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, tempComp);

//    /// ISF comparison template
//    /// Compare UID
//    m_isfCompMsg = new MPipe_Query_PutISFComp(true);
//    m_isfCompMsg->setCompareData(false, 0x03, 0);   /// 0x03 == Real Time Scheduler

//    /// ISF call template
//    m_isfCallMsg = new MPipe_Query_PutISFCall(true);
//    m_isfCallMsg->setCallData(false, 0xD2, 2, 0);   /// 0xD2 == ag_voltage_file

//    /// Close request
//    m_closeRequestMsg = new MPipe_System_CloseRequest(true);

//    /// Begin dialog
//    m_startFloodMsg = new MPipe_System_StartFlood(112, false);
//    m_comm->setSynctrainLength(112);

    /// Connect client signals
    QObject::connect(m_server,   SIGNAL(reserveMPipe(const QObject*,int,bool&)),    m_client, SLOT(reserveMPipe(const QObject*,int,bool&)));
    QObject::connect(m_server,   SIGNAL(releaseMPipe(const QObject*)),              m_client, SLOT(releaseMPipe(const QObject*)));
    QObject::connect(m_server,   SIGNAL(sendMessage(const QObject*,MPipeMessage&)), m_client, SLOT(sendMessage(const QObject*,MPipeMessage&)));

    QObject::connect(m_comm,     SIGNAL(reserveMPipe(const QObject*,int,bool&)),    m_client, SLOT(reserveMPipe(const QObject*,int,bool&)));
    QObject::connect(m_comm,     SIGNAL(releaseMPipe(const QObject*)),              m_client, SLOT(releaseMPipe(const QObject*)));
    QObject::connect(m_comm,     SIGNAL(sendMessage(const QObject*,MPipeMessage&)), m_client, SLOT(sendMessage(const QObject*,MPipeMessage&)));

    /// Connect messageToController signals
    QObject::connect(m_server,   SIGNAL(messageToController(MPipeMessage)), m_client, SIGNAL(messageToController(MPipeMessage)));
    QObject::connect(m_comm,     SIGNAL(messageToController(MPipeMessage)), m_client, SIGNAL(messageToController(MPipeMessage)));

    m_updateState = 0;
    m_updateTimer.setInterval(3000);
    m_updateTimer.setSingleShot(true);
    QObject::connect(&m_updateTimer, SIGNAL(timeout()), this, SLOT(updateTimeout()));

    m_queryState = 0;
    m_queryTimer.setInterval(1000);
    m_queryTimer.setSingleShot(true);
    QObject::connect(&m_queryTimer, SIGNAL(timeout()), this, SLOT(queryTimeout()));
}

MainWindow::~MainWindow()
{
    this->disconnectMPipe();
    delete ui;
}

void MainWindow::toggleKeyEdits(bool state)
{
    ui->newKeyLineEdit->setEnabled(state);
    ui->factoryKeyLineEdit->setEnabled(state);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    QFile settings("tc_settings.ini");
    if(!settings.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
    {
//        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to open controllerconf-file to save program data";
        return;
    }

    settings.write("[settings]");
    settings.write("\nSerialPort="+ui->serialPortLineEdit->text().toAscii());
    settings.write("\nFactoryKey="+ui->factoryKeyLineEdit->text().toAscii());
    settings.write("\nNewKey="+ui->newKeyLineEdit->text().toAscii());
    settings.close();
    event->accept();
}

void MainWindow::tagListSelectionChanged(int rowNo)
{
    if(rowNo == -1) /// Taglist cleared
    {
//        ui->updateButton->setEnabled(false);
        ui->updateKeyButton->setEnabled(false);
        ui->updateTimeButton->setEnabled(false);
        ui->motionSensorButton->setEnabled(false);
    }
    else
    {
//        ui->updateButton->setEnabled(true);
        ui->updateKeyButton->setEnabled(true);
        ui->updateTimeButton->setEnabled(true);
        ui->motionSensorButton->setEnabled(true);
    }
}

void MainWindow::queryButtonClicked()
{
    /// Check if there is already a pending query "job" in the BasicCommunication
    if(m_comm->pendingJobCount() > 0)
    {
        ui->queryButton->setEnabled(true);
//        ui->statusBar->showMessage("Failed to query tags", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Failed to query tags");
        return;
    }

    /// Write the factory encryption key to the gateaway
    /// @todo Check if the selected line edit is empty and if it is inform the user
    QByteArray key;
//    if(ui->newKeyRadioButton->isChecked())
//    {
//        key = QByteArray::fromHex(ui->newKeyLineEdit->text().toAscii());
//    }
//    else
//    {
        key = QByteArray::fromHex(ui->factoryKeyLineEdit->text().toAscii());
//    }

    if(!m_server->writeToISF(0x0F,0,key))
    {
        ui->queryButton->setEnabled(true);
//        ui->statusBar->showMessage("Failed to query tags", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Failed to query tags");

        return;
    }

    if(queryForTags())
    {
//        ui->statusBar->showMessage("Factory key tag query started", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Factory key tag query started");
        m_queryState = 1;
        ui->factoryKeyTagList->clear();
        ui->newKeyTagList->clear();
    }
}




bool MainWindow::queryForTags()
{

//    /// Create a new ISFQuery Job for BasicCommunication using the "custom Job interface"
//    uint jobNo = m_comm->addJob(0x02, false);  /// 0x02 = readJob @todo move Job::Jobtype enum either to common.h or to basiccommunicationadaptor.h?

//    /// New session
//    if(!m_comm->addMessageToJob(jobNo, *m_sessionMsg))
//    {
////        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to add New Session message to the BasicCommunication Job";
//        ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//        m_comm->removeJob(jobNo);
//        return false;
//    }
    quint8 channel = ui->channelLineEdit->text().toUShort(0, 16);
    m_comm->setChannelID(channel);
    m_comm->setSynctrainLength(ui->synctrainLengthSpinBox->value());
    m_comm->setSessionTimeout(220);
    m_comm->setDialogResponseTimeout(200);
    /// Open request
//    delete m_requestMsg;
    if(ui->queryCheckBox->isChecked())
    {
        qint32 currentTime = QDateTime::currentDateTimeUtc().addSecs(600).toMSecsSinceEpoch() / 1000;
        QByteArray time; /*= QByteArray::fromRawData((char*)&currentTime, 4);*/ /*QByteArray::number((qint32)(QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000), 16);*/
        time.append(*((quint8*)(&currentTime)+3));
        time.append(*((quint8*)(&currentTime)+2));
        time.append(*((quint8*)(&currentTime)+1));
        time.append(*(quint8*)&currentTime);

        m_comm->anycastRead(this, 0xD2, ALP::ISFB, 0, 2, 0x03, ALP::ISFB, 0, QueryAPI::CAType_RAIND, false, false, QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, time, true, false);
    }
    else
    {
        m_comm->broadcastRead(this, 0xD2, ALP::ISFB, 0, 2, 0x03, ALP::ISFB, 0, QueryAPI::CAType_RAIND, false, false, true, false);
    }



//    if(!m_comm->addMessageToJob(jobNo, *m_requestMsg))
//    {
////        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to add Open Request message to the BasicCommunication Job";
//        ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//        m_comm->removeJob(jobNo);
//        return false;
//    }

//    /// Command template
//    /// @todo Check if we need command extension & if MPipe_Query_PutCommand class supports it!
//    if(!m_comm->addMessageToJob(jobNo, *m_commandMsg))
//    {
////        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to add Put Command template message to the BasicCommunication Job";
//        ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//        m_comm->removeJob(jobNo);
//        return false;
//    }

//    /// Dialog template
//    if(!m_comm->addMessageToJob(jobNo, *m_dialogMsg))
//    {
////        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to add Put Dialog template message to the BasicCommunication Job";
//        ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//        m_comm->removeJob(jobNo);
//        return false;
//    }

//    if(ui->queryCheckBox->isChecked())
//    {
//        /// ISF Query template
//        qint32 currentTime = QDateTime::currentDateTimeUtc().addSecs(600).toMSecsSinceEpoch() / 1000;
//        QByteArray time; /*= QByteArray::fromRawData((char*)&currentTime, 4);*/ /*QByteArray::number((qint32)(QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000), 16);*/
//        time.append(*((quint8*)(&currentTime)+3));
//        time.append(*((quint8*)(&currentTime)+2));
//        time.append(*((quint8*)(&currentTime)+1));
//        time.append(*(quint8*)&currentTime);
//    //    MPipe_Query_PutQuery queryMsg(true);
//        m_queryMsg->setQueryData(QueryAPI::CompType_Arithmetic, QueryAPI::CompParam_GreaterThan, time);
//        if(!m_comm->addMessageToJob(jobNo, *m_queryMsg))
//        {
////            qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to add Put ISF Query template message to the BasicCommunication Job";
//            ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//            m_comm->removeJob(jobNo);
//            return false;
//        }
//    }

//    /// ISF comparison template
//    if(!m_comm->addMessageToJob(jobNo, *m_isfCompMsg))
//    {
////        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to add Put ISF Comparison template message to the BasicCommunication Job";
//        ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//        m_comm->removeJob(jobNo);
//        return false;
//    }

//    /// ISF call template
//    if(!m_comm->addMessageToJob(jobNo, *m_isfCallMsg))
//    {
////        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to add Put ISF Call template message to the BasicCommunication Job";
//        ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//        m_comm->removeJob(jobNo);
//        return false;
//    }

//    /// Close request
//    if(!m_comm->addMessageToJob(jobNo, *m_closeRequestMsg))
//    {
////        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to add Close Request message to the BasicCommunication Job";
//        ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//        m_comm->removeJob(jobNo);
//        return false;
//    }

//    /// Begin dialog
//    if(!m_comm->addMessageToJob(jobNo, *m_startFloodMsg))
//    {
////        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to add Close Request message to the BasicCommunication Job";
//        ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//        m_comm->removeJob(jobNo);
//        return false;
//    }

//    /// Run job
//    if(!m_comm->runJob(jobNo))
//    {
////        qDebug() << QTime::currentTime().toString("HH:mm:ss") << ":" << "ERROR. Failed to start the BasicCommunication Job";
//        ui->statusBar->showMessage("ERROR. Failed to start tag query. Please try again.", 5000);
//        m_comm->removeJob(jobNo);
//        return false;
//    }
    /// Disable tagList and start queryTimer that enables it again when it times out
    ui->factoryKeyTagList->setEnabled(false);
    ui->queryButton->setEnabled(false);
    m_queryTimer.start(1000 + ui->synctrainLengthSpinBox->value());
    /// Connect callback signals
    QObject::connect(m_client, SIGNAL(announcementOfFile(MPipeMessage)),  this, SLOT(messageHandler(MPipeMessage)));
    QObject::connect(m_client, SIGNAL(messageToController(MPipeMessage)), this, SLOT(messageHandler(MPipeMessage)));
    return true;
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
            ui->factoryKeyTagList->setEnabled(true);
            ui->factoryKeyTagList->clear();
            ui->newKeyTagList->clear();
            m_updateState = 0;
//            ui->statusBar->showMessage("Serial port connection opened", 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Serial port connection opened");
        }
        else
        {
//            ui->statusBar->showMessage("ERROR. Failed to open serial port connection. Please check settings", 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Failed to open serial port connection. Please check settings");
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
//    ui->updateButton->setEnabled(false);
    ui->updateKeyButton->setEnabled(false);
    ui->updateTimeButton->setEnabled(false);
    ui->factoryKeyTagList->setEnabled(false);
    ui->motionSensorButton->setEnabled(false);
//    ui->statusBar->showMessage("Serial port connection closed", 5000);
    ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Serial port connection closed");
}


void MainWindow::messageHandler(const MPipeMessage &receivedMsg)
{
    /// Check if this was an ISF Query Response
    if(receivedMsg.directiveId() == ALP::DirID_Response && receivedMsg.directiveCmd() == ALP::DirCMD_ISFQueryResponse)
    {
        const MPipe_Response_ISFQuery *responseMsg = static_cast<const MPipe_Response_ISFQuery *>(&receivedMsg);

        QString tagID = responseMsg->getSenderId();
        quint8 fileID, offset;
        QByteArray data;

        if(responseMsg->getPayloadData(fileID, offset, data))
        {
            if(fileID == 0xD2 && offset == 0 && data.length() == 2)  /// 0xD2 == ag_voltage_file
            {
                /// Check which key we are querying with
                if(m_queryState == 1)
                {
                    /// Check if the tag is already in the list
                    for(int i = 0; i < ui->factoryKeyTagList->count(); i++)
                    {
                        if(ui->factoryKeyTagList->item(i)->text() == tagID) return;
                    }
                    /// New tag, insert to list
                    ui->factoryKeyTagList->addItem(tagID);
                }
                else if(m_queryState == 2)
                {
                    /// Check if the tag is already in the list
                    for(int i = 0; i < ui->newKeyTagList->count(); i++)
                    {
                        if(ui->newKeyTagList->item(i)->text() == tagID) return;
                    }
                    /// New tag, insert to list
                    ui->newKeyTagList->addItem(tagID);
                }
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
{   /// Write the factory encryption key to the gateaway
    /// Check if the selected line edit is empty and if it is inform the user
    if(ui->factoryKeyLineEdit->text().isEmpty())
    {
//        ui->statusBar->showMessage("Error, factory key textbox is empty. Aborting update.", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Error, factory key textbox is empty. Aborting update");
        return;
    }
    quint8 channel = ui->channelLineEdit->text().toUShort(0, 16);
    m_comm->setChannelID(channel);
    m_comm->setSynctrainLength(ui->synctrainLengthSpinBox->value());
    QByteArray key = QByteArray::fromHex(ui->factoryKeyLineEdit->text().toAscii());

    if(!m_server->writeToISF(0x0F,0,key))
    {
//        ui->statusBar->showMessage("Failed to update selected tag, gateway key writing failed", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Failed to update selected tag, gateway key writing failed");
        return;
    }

    /// Connect callbacks
    QObject::connect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
    QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));

//    ui->updateButton->setEnabled(false);
    ui->updateKeyButton->setEnabled(false);
    ui->updateTimeButton->setEnabled(false);
    ui->factoryKeyTagList->setEnabled(false);
    ui->motionSensorButton->setEnabled(false);
    qint32 currentTime = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000;
    QByteArray time; /*= QByteArray::fromRawData((char*)&currentTime, 4);*/ /*QByteArray::number((qint32)(QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000), 16);*/
    time.append(*((quint8*)(&currentTime)+3));
    time.append(*((quint8*)(&currentTime)+2));
    time.append(*((quint8*)(&currentTime)+1));
    time.append(*(char*)&currentTime);

    QString tagID = ((QListWidgetItem*)ui->factoryKeyTagList->selectedItems().at(0))->text();
    if(tagID.isEmpty()) return;

    m_comm->setSessionTimeout(440);
    m_comm->setDialogResponseTimeout(400);
    m_comm->setClientResponseTimeout(3000 + ui->synctrainLengthSpinBox->value());
    /// Write the UTC time to the tag
    m_comm->write(this, tagID.toULongLong(0,16), 0x03, ALP::ISFB, 0, time, true);
//    m_comm->write(tagID.toULongLong(0,16), 0x03, ALP::ISFB, 0, time, QueryAPI::CAType_RAIND, false, false, true);
    m_updateTimer.start(3000 + ui->synctrainLengthSpinBox->value());
    m_updateState = 1;
//    /// Write new key
    //    m_comm->write(tagID.toULongLong(0,16), 0x0F, ALP::ISFB, 0, key, true);
}

void MainWindow::updateTime()
{
    /// Write the factory encryption key to the gateaway
    /// Check if the selected line edit is empty and if it is inform the user
    if(ui->factoryKeyLineEdit->text().isEmpty())
    {
//        ui->statusBar->showMessage("Error, factory key textbox is empty. Aborting update", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Error, factory key textbox is empty. Aborting update");
        return;
    }
    quint8 channel = ui->channelLineEdit->text().toUShort(0, 16);
    m_comm->setChannelID(channel);
    m_comm->setSynctrainLength(ui->synctrainLengthSpinBox->value());
    QByteArray key = QByteArray::fromHex(ui->factoryKeyLineEdit->text().toAscii());

    if(!m_server->writeToISF(0x0F,0,key))
    {
//        ui->statusBar->showMessage("Failed to update selected tag, gateway key writing failed", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Failed to update selected tag, gateway key writing failed");
        return;
    }

    qint32 currentTime = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000;
    QByteArray time; /*= QByteArray::fromRawData((char*)&currentTime, 4);*/ /*QByteArray::number((qint32)(QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() / 1000), 16);*/
    time.append(*((quint8*)(&currentTime)+3));
    time.append(*((quint8*)(&currentTime)+2));
    time.append(*((quint8*)(&currentTime)+1));
    time.append(*(char*)&currentTime);

    QString tagID = ((QListWidgetItem*)ui->factoryKeyTagList->selectedItems().at(0))->text();
    if(tagID.isEmpty()) return;

    /// Connect callbacks
    QObject::connect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
    QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));

//    ui->updateButton->setEnabled(false);
    ui->factoryKeyTagList->setEnabled(false);
    ui->updateTimeButton->setEnabled(false);
    ui->updateKeyButton->setEnabled(false);
    ui->motionSensorButton->setEnabled(false);

    m_comm->setSessionTimeout(440);
    m_comm->setDialogResponseTimeout(400);
    m_comm->setClientResponseTimeout(1500 + ui->synctrainLengthSpinBox->value());
    /// Write the UTC time to the tag
    m_comm->write(this, tagID.toULongLong(0,16), 0x03, ALP::ISFB, 0, time, true);
//    m_comm->write(tagID.toULongLong(0,16), 0x03, ALP::ISFB, 0, time, QueryAPI::CAType_RAIND, false, false, true);
    m_updateTimer.start(1500 + ui->synctrainLengthSpinBox->value());
    m_updateState = 3;
}

void MainWindow::updateKey()
{
    /// Write the factory encryption key to the gateaway
    /// Check if the selected line edit is empty and if it is inform the user
    if(ui->factoryKeyLineEdit->text().isEmpty())
    {
//        ui->statusBar->showMessage("Error, factory key textbox is empty. Aborting update.", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Error, factory key textbox is empty. Aborting update");
        return;
    }
    quint8 channel = ui->channelLineEdit->text().toUShort(0, 16);
    m_comm->setChannelID(channel);
    m_comm->setSynctrainLength(ui->synctrainLengthSpinBox->value());
    QByteArray key = QByteArray::fromHex(ui->factoryKeyLineEdit->text().toAscii());

    if(!m_server->writeToISF(0x0F,0,key))
    {
//        ui->statusBar->showMessage("Failed to update selected tag, gateway key writing failed", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Failed to update selected tag, gateway key writing failed");
        return;
    }

    if(ui->newKeyLineEdit->text().isEmpty())
    {
//        ui->statusBar->showMessage("Error, new key textbox is empty. Aborting update.", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Error, new key textbox is empty. Aborting update");
        return;
    }
    key = QByteArray::fromHex(ui->newKeyLineEdit->text().toAscii());

    QString tagID = ((QListWidgetItem*)ui->factoryKeyTagList->selectedItems().at(0))->text();
    if(tagID.isEmpty()) return;

    /// Connect callbacks
    QObject::connect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
    QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));


    m_comm->setSessionTimeout(440);
    m_comm->setDialogResponseTimeout(400);
    /// Write new key
    m_comm->write(this, tagID.toULongLong(0,16), 0x0F, ALP::ISFB, 0, key, true);
//    m_comm->write(tagID.toULongLong(0,16), 0x0F, ALP::ISFB, 0, key, QueryAPI::CAType_RAIND, false, true, true);

//    ui->updateButton->setEnabled(false);
    ui->factoryKeyTagList->setEnabled(false);
    ui->updateTimeButton->setEnabled(false);
    ui->updateKeyButton->setEnabled(false);
    ui->motionSensorButton->setEnabled(false);


    m_updateTimer.start(1000 + ui->synctrainLengthSpinBox->value());
    m_updateState = 4;
}

void MainWindow::motionSensorButtonClicked()
{
//    /// @note this functionality is disabled until the motion sensor state ISF file is specified
//    /// @todo Modify the ISF ID in the callback also!!
//    ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": This functionality is disabled until the motion sensor state ISF file is specified!");
//    return;

    /// Write the factory encryption key to the gateaway
    /// Check if the selected line edit is empty and if it is inform the user
    if(ui->factoryKeyLineEdit->text().isEmpty())
    {
//        ui->statusBar->showMessage("Error, factory key textbox is empty. Aborting update.", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Error, factory key textbox is empty. Aborting update");
        return;
    }
    quint8 channel = ui->channelLineEdit->text().toUShort(0, 16);
    m_comm->setChannelID(channel);
    m_comm->setSynctrainLength(ui->synctrainLengthSpinBox->value());
    QByteArray key = QByteArray::fromHex(ui->factoryKeyLineEdit->text().toAscii());

    QString tagID = ((QListWidgetItem*)ui->factoryKeyTagList->selectedItems().at(0))->text();
    if(tagID.isEmpty()) return;

    if(!m_server->writeToISF(0x0F,0,key))
    {
//        ui->statusBar->showMessage("Failed to update selected tag, gateway key writing failed", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Failed to update selected tag, gateway key writing failed");
        return;
    }

    bool state = ui->motionSensorCheckBox->isChecked();
    QByteArray byte;
    if(state) byte.append((char)1);
    else      byte.append((char)0);

    /// Connect callbacks
    QObject::connect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
    QObject::connect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));


    m_comm->setSessionTimeout(440);
    m_comm->setDialogResponseTimeout(400);
    /// Write new sensor state
    m_comm->write(this, tagID.toULongLong(0,16), 0xD1, ALP::ISFB, 0, byte, true);
//    m_comm->write(tagID.toULongLong(0,16), 0xD1, ALP::ISFB, 0, byte, QueryAPI::CAType_RAIND, false, false, true);

//    ui->updateButton->setEnabled(false);
    ui->factoryKeyTagList->setEnabled(false);
    ui->updateTimeButton->setEnabled(false);
    ui->updateKeyButton->setEnabled(false);
    ui->motionSensorButton->setEnabled(false);

    m_updateTimer.start(1000 + ui->synctrainLengthSpinBox->value());
    m_updateState = 5;
}

void MainWindow::writeResult(const QString &tagID, uchar rssi, uchar fileID, int errorValue)
{
    Q_UNUSED(rssi);
    /// @todo check tagID

    if(errorValue == 0) /// No error
    {
        if(fileID == 0x03 && m_updateState == 1)  /// Time
        {
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Time successfully written to tag " + tagID + " OK!");
            if(ui->newKeyLineEdit->text().isEmpty())
            {
//                ui->statusBar->showMessage("Error, new key textbox is empty. Aborting update.", 5000);
                ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Error, new key textbox is empty. Aborting update");
                return;
            }
            quint8 channel = ui->channelLineEdit->text().toUShort(0, 16);
            m_comm->setChannelID(channel);
            m_comm->setSynctrainLength(ui->synctrainLengthSpinBox->value());
            QByteArray key = QByteArray::fromHex(ui->newKeyLineEdit->text().toAscii());

            m_comm->setSessionTimeout(440);
            m_comm->setDialogResponseTimeout(400);
//            /// Set the timeout
//            m_comm->setClientResponseTimeout(100);
            /// Write new key
            m_comm->write(this, tagID.toULongLong(0,16), 0x0F, ALP::ISFB, 0, key, true);
//            m_comm->write(tagID.toULongLong(0,16), 0x0F, ALP::ISFB, 0, key, QueryAPI::CAType_RAIND, false, true, true);
            m_updateState = 2;
        }
        else if(fileID == 0x0F && m_updateState == 2)  /// Key
        {
            m_updateTimer.stop();
//            ui->statusBar->showMessage("Time & key successfully written to tag " + tagID, 5000);
//            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Time & key successfully written to tag " + tagID);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": New key successfully written to tag " + tagID + " OK!");
            m_updateState = 0;
            ui->factoryKeyTagList->setEnabled(true);
//            ui->updateButton->setEnabled(true);
            ui->updateKeyButton->setEnabled(true);
            ui->updateTimeButton->setEnabled(true);
            ui->motionSensorButton->setEnabled(true);
            /// Disconnect callbacks
            QObject::disconnect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
            QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));
        }
        else if(fileID == 0x03 && m_updateState == 3)  /// Just time
        {
            m_updateTimer.stop();
//            ui->statusBar->showMessage("Time successfully written to tag " + tagID, 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Time successfully written to tag " + tagID + " OK!");
            m_updateState = 0;
            ui->factoryKeyTagList->setEnabled(true);
//            ui->updateButton->setEnabled(true);
            ui->updateTimeButton->setEnabled(true);
            ui->updateKeyButton->setEnabled(true);
            ui->motionSensorButton->setEnabled(true);
            /// Disconnect callbacks
            QObject::disconnect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
            QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));
        }
        else if(fileID == 0x0F && m_updateState == 4)  /// Just key
        {
            m_updateTimer.stop();
//            ui->statusBar->showMessage("Key successfully written to tag " + tagID, 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": New key successfully written to tag " + tagID + " OK!");
            m_updateState = 0;
            ui->factoryKeyTagList->setEnabled(true);
//            ui->updateButton->setEnabled(true);
            ui->updateTimeButton->setEnabled(true);
            ui->updateKeyButton->setEnabled(true);
            ui->motionSensorButton->setEnabled(true);
            /// Disconnect callbacks
            QObject::disconnect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
            QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));
        }
        else if(fileID == 0xD1 && m_updateState == 5)  /// Motion sensor state
        {
            m_updateTimer.stop();
//            ui->statusBar->showMessage("Key successfully written to tag " + tagID, 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Motion sensor state successfully written to tag " + tagID + " OK!");
            m_updateState = 0;
            ui->factoryKeyTagList->setEnabled(true);
//            ui->updateButton->setEnabled(true);
            ui->updateTimeButton->setEnabled(true);
            ui->updateKeyButton->setEnabled(true);
            ui->motionSensorButton->setEnabled(true);
            /// Disconnect callbacks
            QObject::disconnect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
            QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));
        }
    }
    else
    {
        m_updateTimer.stop();
        ui->factoryKeyTagList->setEnabled(true);
//        ui->updateButton->setEnabled(true);
        ui->updateKeyButton->setEnabled(true);
        ui->updateTimeButton->setEnabled(true);
        ui->motionSensorButton->setEnabled(true);
        if(m_updateState == 1)
        {
//            ui->statusBar->showMessage("ERROR. Tag time & key configuration failed", 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Tag time & key configuration failed");
        }
        else if(m_updateState == 2)
        {
//            ui->statusBar->showMessage("ERROR. Tag key configuration failed. Time was written successfully. Error code:" + QString::number(errorValue), 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Tag key configuration failed. Time was written successfully. Error code:" + QString::number(errorValue));
        }
        else if(m_updateState == 3)
        {
//            ui->statusBar->showMessage("ERROR. Tag time configuration failed. Error code:" + QString::number(errorValue), 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Tag time configuration failed. Error code:" + QString::number(errorValue));
        }
        else if(m_updateState == 4)
        {
//            ui->statusBar->showMessage("ERROR. Tag key configuration failed. Error code:" + QString::number(errorValue), 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Tag key configuration failed. Error code:" + QString::number(errorValue));
        }
        else if(m_updateState == 5)
        {
//            ui->statusBar->showMessage("ERROR. Tag key configuration failed. Error code:" + QString::number(errorValue), 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Motion sensor configuration failed. Error code:" + QString::number(errorValue));
        }
        m_updateState = 0;
        /// Disconnect callbacks
        QObject::disconnect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
        QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));
    }
}

void MainWindow::commError(Client::ErrorCode)
{
    /// @todo Check error value
    if(m_updateState > 0)
    {
        m_updateTimer.stop();
//        ui->updateButton->setEnabled(true);
        ui->updateKeyButton->setEnabled(true);
        ui->updateTimeButton->setEnabled(true);
        ui->factoryKeyTagList->setEnabled(true);
        ui->motionSensorButton->setEnabled(true);
        if(m_updateState == 1)
        {
//            ui->statusBar->showMessage("ERROR. Tag time & key configuration failed", 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Tag time & key configuration failed");
        }
        else if(m_updateState == 2)
        {
//            ui->statusBar->showMessage("Tag configuration done, querying tags", 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Tag configuration done, querying tags");
            queryButtonClicked();
        }
        else if(m_updateState == 3)
        {
//            ui->statusBar->showMessage("ERROR. Tag time configuration failed.", 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Tag time configuration failed");
        }
        else if(m_updateState == 4)
        {
//            ui->statusBar->showMessage("ERROR. Tag key configuration failed." , 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Tag key configuration failed");
        }
        else if(m_updateState == 5)
        {
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Motion sensor configuration failed");
        }
        m_updateState = 0;
        /// Disconnect callbacks
        QObject::disconnect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
        QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));
    }
}

void MainWindow::queryTimeout()
{
    if(m_queryState == 1)
    {
        /// Write the new encryption key to the gateaway
        /// @todo Check if the selected line edit is empty and if it is inform the user
        QByteArray key;
    //    if(ui->newKeyRadioButton->isChecked())
    //    {
            key = QByteArray::fromHex(ui->newKeyLineEdit->text().toAscii());
    //    }
    //    else
    //    {
//            key = QByteArray::fromHex(ui->factoryKeyLineEdit->text().toAscii());
    //    }

        if(!m_server->writeToISF(0x0F,0,key))
        {
            ui->queryButton->setEnabled(true);
//            ui->statusBar->showMessage("Failed to query tags", 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Failed to query tags");
            return;
        }

        if(queryForTags())
        {
//            ui->statusBar->showMessage("New key tag query started", 5000);
            ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": New key tag query started");
            m_queryState = 2;
        }
        else
        {
            m_queryState = 0;
        }
    }
    else
    {
        m_queryState = 0;
        ui->factoryKeyTagList->setEnabled(true);
        ui->queryButton->setEnabled(true);
        /// Disconnect callback signals
        QObject::disconnect(m_client, SIGNAL(announcementOfFile(MPipeMessage)),  this, SLOT(messageHandler(MPipeMessage)));
        QObject::disconnect(m_client, SIGNAL(messageToController(MPipeMessage)), this, SLOT(messageHandler(MPipeMessage)));
//        ui->statusBar->showMessage("Tag query finished", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Tag query finished");
//        /// Check if any tags were found
//        if(ui->factoryKeyTagList->count() <= 0)
//        {
//            ui->statusBar->showMessage("No tags were found. Please check antenna connection and the used encryption key", 5000);
//        }
//        else
//        {
//            ui->statusBar->showMessage(QString::number(ui->factoryKeyTagList->count()) + " tag(s) found", 5000);
//        }
    }
}

void MainWindow::updateTimeout()
{
    ui->factoryKeyTagList->setEnabled(true);
//    ui->updateButton->setEnabled(true);
    ui->updateKeyButton->setEnabled(true);
    ui->updateTimeButton->setEnabled(true);
    ui->motionSensorButton->setEnabled(true);
    if(m_updateState == 1)
    {
//        ui->statusBar->showMessage("ERROR. Tag time & key configuration timed out", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Tag time & key configuration timed out");
    }
    else if(m_updateState == 2)
    {
//        ui->statusBar->showMessage("Tag configuration done, querying tags", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Tag configuration done, querying tags");
        queryButtonClicked();
    }
    else if(m_updateState == 3)
    {
//        ui->statusBar->showMessage("ERROR. Tag time configuration timed out", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Tag time configuration timed out");
    }
    else if(m_updateState == 4)
    {
//        ui->statusBar->showMessage("ERROR. Tag key configuration timed out", 5000);
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": Write command sent, please query tags confirm write success");
    }
    else if(m_updateState == 5)
    {
        ui->outputTextbox->append(QTime::currentTime().toString("HH:mm:ss") + ": ERROR. Motion sensor configuration timed out");
    }
    m_updateState = 0;
    /// Disconnect callbacks
    QObject::disconnect(m_comm, SIGNAL(writeResult(QString,uchar,uchar,int)), this, SLOT(writeResult(QString,uchar,uchar,int)));
    QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(commError(Client::ErrorCode)));
}

void MainWindow::swapKeys()
{
    QString factoryKey = ui->factoryKeyLineEdit->text();
    ui->factoryKeyLineEdit->setText(ui->newKeyLineEdit->text());
    ui->newKeyLineEdit->setText(factoryKey);
}
