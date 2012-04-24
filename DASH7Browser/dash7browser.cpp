#include "dash7browser.h"
#include "ui_dash7browser.h"


#define CLIENT_SERVICE "com.agaidi.Client"
#define CLIENT_PATH    "/Client"


DASH7Browser::DASH7Browser(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::DASH7Browser)
//    _mpipe(QextSerialPort::Polling)
{
    _mpipe = new MPipe(QextSerialPort::EventDriven, this);

//    QDBusConnection dbusConn = QDBusConnection::sessionBus();
//    _clientInterface = new com::agaidi::Client(CLIENT_SERVICE, CLIENT_PATH, dbusConn);

    ui->setupUi(this);

    _remoteWaitSemaphore = new QSemaphore(1);

    this->connect(this, SIGNAL(sendMessage(MPipeMessage*, quint8)), SLOT(prepareAndSendMessage(MPipeMessage*, quint8)),
                  Qt::QueuedConnection);


    QRegExp re("[0-9A-Fa-f]*");
    QRegExpValidator *hexValid = new QRegExpValidator();
    hexValid->setRegExp(re);
    ui->writeDataLineEdit->setValidator(hexValid);
    ui->idLineEdit->setValidator(hexValid);

    _lastSentMsg = new MPipeMessage(0xDD, (ALP::DirectiveID)0xff, (ALP::DirectiveCMD)0xff, false);
    _seqNum = 1;

    QFile settings("settings");
    if(settings.exists())
    {
        if(settings.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            QString temp;
            temp = settings.readLine();
            if(!temp.isEmpty())
            {
                ui->portLineEdit->setText(temp);
            }
        }
    }
    ui->output->setVisible(false);
}

DASH7Browser::~DASH7Browser()
{
    _mpipe->close();

    if(ui->portLineEdit->text().length() > 0)
    {
        QFile settings("settings");
        if(settings.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        {
            settings.write(ui->portLineEdit->text().toAscii());
        }
    }

    _remoteWaitSemaphore->release(5);   /// Not really needed?
    delete _remoteWaitSemaphore;
    delete ui;
    delete _lastSentMsg;
}


void DASH7Browser::connectSerialPort()
{
    _mpipe->setPort(ui->portLineEdit->text());
    int index = ui->baudComboBox->currentIndex();
    _mpipe->setBaudrate(getBaud(index));

    if (!_mpipe->open())
    {
        ui->statusBar->showMessage("Failed to open serial port");
        return;
    }
    this->ui->sPortConnectPushButton->setEnabled(false);
    this->ui->sPortDisconnectPushButton->setEnabled(true);
    this->ui->sendButton->setEnabled(true);

    /// dbus testing
//    QObject::connect(_clientInterface, SIGNAL(messageReceived(QByteArray)), this, SLOT(msgReceived(QByteArray)));
//    QObject::connect(this, SIGNAL(sendData(QByteArray)), _clientInterface, SLOT(asyncSendMessage(QByteArray)));
    QObject::connect(_mpipe, SIGNAL(messageReceived(QByteArray)), this, SLOT(msgReceived(QByteArray)));
    QObject::connect(this, SIGNAL(sendData(QByteArray)), _mpipe, SLOT(sendMessage(QByteArray)));

    ui->statusBar->showMessage("Serial Port Opened", 5000);
    ui->sendButton->setEnabled(true);
    ui->applyButton->setEnabled(true);
    ui->refreshButton->setEnabled(true);
}

void DASH7Browser::disconnectSerialPort()
{
    _mpipe->close();

    /// dbus testing
//    QObject::disconnect(_clientInterface, SIGNAL(messageReceived(QByteArray)), 0, 0);
    QObject::disconnect(_mpipe, SIGNAL(messageReceived(QByteArray)), 0, 0);
    QObject::disconnect(this, SIGNAL(sendData(QByteArray)), 0, 0);

    ui->statusBar->showMessage("Serial port closed", 5000);
    this->ui->sPortConnectPushButton->setEnabled(true);
    this->ui->sPortDisconnectPushButton->setEnabled(false);
    this->ui->sendButton->setEnabled(false);
    ui->applyButton->setEnabled(false);
    ui->sendButton->setEnabled(false);
    ui->refreshButton->setEnabled(false);
}

BaudRateType DASH7Browser::getBaud(int index)
{
        switch (index)
        {
                case 0:
                        return BAUD9600;
                case 1:
                        return BAUD14400;
                case 2:
                        return BAUD19200;
                case 3:
                        return BAUD38400;
                case 4:
                        return BAUD56000;
                case 5:
                        return BAUD57600;
                case 6:
                        return BAUD76800;
                case 7:
                        return BAUD115200;
                case 8:
                        return BAUD128000;
                case 9:
                        return BAUD256000;
                case 10:
                        return BAUD460800;
                case 11:
                        return BAUD921600;
                default:
                        return BAUD9600;
        }
}

/// NDEF Message parsing function. Slot is called when the mpipe receives a message.
/// @todo ACK/NACK handling (both receiving and sending) should be a separate function
/// @todo Error output should be it's own function (or perhaps a slot?)
void DASH7Browser::msgReceived(QByteArray data)
{
    MPipeMessage msg(data);

    if(msg.checkCrc())
    {
        if(msg.DirectiveID() == ALP::DirID_null)
        {
            /// Check if ACKs are enabled
            if(ui->ackCheckBox->isChecked())
            {
                MPipe_ACK *rmsg = (MPipe_ACK*)&msg;
                /// If NACK then resend last msg
                if(!rmsg->ackState())
                {
                    //ui->output->append("NACK received");
                    /// If the last message was an ACK, then don't resend. Prevents client & server infinite ACK loop. (Not really the best way to do this but good enough for now)
                    if(_lastSentMsg->DirectiveID() != ALP::DirID_null)
                    {
    //                    _mpipe->sendMessage(_lastSentMsg->toByteArray());
                        emit this->sendData(_lastSentMsg->toByteArray());
                    }
                }
                else
                {
        //            _remoteWaitMutex->unlock();
                    //ui->output->append("ACK received");
        //            if(!rmsg->checkCrc())
        //            {


        //            }
                }
            }
        }
        else if(ui->localCheckBox->isChecked()) /// Local mode
        {
//            if(ui->rawCheckBox->isChecked())    /// Raw mode response
            if(ui->modeTabWidget->currentIndex() == 1)
            {
                if(!rawModeParse(&msg))
                {
                    ui->output->append("RECEIVED RAW DATA:");
                    for(int i = 0; i < data.length(); i++)
                    {
                        ui->output->append("0x" + QString::number(data[i], 16) + " ");
                    }
                    /// Send NACK
                    MPipe_ACK *ack = new MPipe_ACK(false);
                    this->prepareAndSendMessage(ack, msg.sequenceNumber());
                }
            }
            else                                /// Non-raw mode response
            {
                if (msg.DirectiveID() == ALP::DirID_FileSystem
                             && (msg.DirectiveCMD() & 0x0F) == ALP::DirCMD_ReturnFileHeaderAndData)
                {
                    /// Parse the message and populate the table
                    MPipe_FileSystem_ReturnHeaderAndData *rmsg = (MPipe_FileSystem_ReturnHeaderAndData*)&msg;
                    quint8 id           = 0;
                    quint8 permissions  = 0;
                    quint16 length      = 0;
                    quint16 alloc       = 0;
                    quint16 offset      = 0;
                    QByteArray readData;

                    if(rmsg->popPayloadData(id, permissions, length, alloc, offset, readData))
                    {
                        /// Send ACK
                        MPipe_ACK *ack = new MPipe_ACK(true);
                        this->prepareAndSendMessage(ack, msg.sequenceNumber());

                        ui->isfTableWidget->setRowCount(0);

                        populateISFTable(id, offset, readData);

                        /// Re-enable the combobox
                        ui->isfFileType->setEnabled(true);
                    }
                    else
                    {
                        ui->statusBar->showMessage("Error while getting ISF data.");
                        /// Send NACK
                        MPipe_ACK *ack = new MPipe_ACK(true);
                        this->prepareAndSendMessage(ack, msg.sequenceNumber());
                    }
                }
                else
                {
                    /// Ignore other messages in local non-raw mode

                    /// Send ACK
                    MPipe_ACK *ack = new MPipe_ACK(true);
                    this->prepareAndSendMessage(ack, msg.sequenceNumber());
                }
            }
        }
        else    /// Remote mode
        {
            if (msg.DirectiveID() == ALP::DirID_Response
                         && msg.DirectiveCMD() == ALP::DirCMD_ISFQueryResponse) /// Remote read response
            {
                /// Parse the message and populate the table
                MPipe_Response_ISFQuery *rmsg = (MPipe_Response_ISFQuery*)&msg;
                quint8 id           = 0;
                quint8 offset       = 0;
                QByteArray readData;

                if(rmsg->getPayloadData(id, offset, readData))
                {
                    /// Send ACK
                    MPipe_ACK *ack = new MPipe_ACK(true);
                    this->prepareAndSendMessage(ack, msg.sequenceNumber());

                    ui->isfTableWidget->setRowCount(0);

                    populateISFTable(id, offset, readData);

                    /// Re-enable the combobox
                    ui->isfFileType->setEnabled(true);
                }
                else
                {
                    ui->statusBar->showMessage("Error while getting ISF data.");
                    /// Send NACK
                    MPipe_ACK *ack = new MPipe_ACK(true);
                    this->prepareAndSendMessage(ack, msg.sequenceNumber());
                }
            }
            else if (msg.DirectiveID() == ALP::DirID_Response
                     && msg.DirectiveCMD() == ALP::DirCMD_DatastreamResponse)  /// Remote datastream ALP response
            {
                MPipeMessage *submsg = ((MPipe_Response_Datastream*)&msg)->getResponseALP();
//                if(ui->rawCheckBox->isChecked())    /// Remote raw message response
                if(ui->modeTabWidget->currentIndex() == 1)
                {
                    if(!rawModeParse(submsg))
                    {
//                        ui->output->append("RECEIVED RAW DATA:");
//                        for(int i = 0; i < data.length(); i++)
//                        {
//                            ui->output->append("0x" + QString::number(data[i], 16) + " ");
//                        }
                        /// Send NACK
                        MPipe_ACK *ack = new MPipe_ACK(false);
                        this->prepareAndSendMessage(ack, msg.sequenceNumber());
                    }
                }
                else                                /// Non raw mode response (most likely an write data response i.e. an File Error msg)
                {
                    if( submsg->DirectiveID() == ALP::DirID_FileSystem
                        && submsg->DirectiveCMD() == ALP::DirCMD_FileError)
                    {
                        quint8 id;
                        ALP::FileError errorCode;
                        if(((MPipe_FileSystem_Error*)submsg)->popPayloadData(id, errorCode))
                        {
                            if(errorCode == ALP::FileError_NoError)
                            {
                                ui->statusBar->showMessage("Write OK", 3000);
                            }
                            else
                            {
                                ui->statusBar->showMessage("Write error. Error code: " + QString::number((int)errorCode), 3000);
                            }
                        }
                    }
                }
                delete submsg;
            }
            else
            {
                /// Send ACK
                MPipe_ACK *ack = new MPipe_ACK(true);
                this->prepareAndSendMessage(ack, msg.sequenceNumber());

//                _remoteWaitMutex->unlock(); /// @todo in the future, check if the received message was a proper response message and the status was OK
                if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
            }
        }





//        if(ui->rawCheckBox->isChecked())    /// Raw mode on
//        {
//            if(!rawModeParse(&msg))
//            {
//                ui->output->append("RECEIVED RAW DATA:");
//                for(int i = 0; i < data.length(); i++)
//                {
//                    ui->output->append("0x" + QString::number(data[i], 16) + " ");
//                }
//                /// Send NACK
//                MPipe_ACK *ack = new MPipe_ACK(false);
//                this->prepareAndSendMessage(ack);
//            }
//        }
//        else   /// Raw mode off
//        {
//            nonRawModeParse(&msg);
//        }
    }
    else
    {
        ui->statusBar->showMessage("Error. CRC check failed.");
        /// Don't resend if we were doing a remote operation
        if(ui->localCheckBox->isChecked() || (ui->modeTabWidget->currentIndex() == 1))
        {
            /// If the last message was an ACK, then don't resend. Prevents client & server infinite ACK loop. (Not really the best way to do this but good enough for now)
            if(_lastSentMsg->DirectiveID() != ALP::DirID_null)
            {
//                _mpipe->sendMessage(_lastSentMsg->toByteArray());
                emit this->sendData(_lastSentMsg->toByteArray());
            }
        }
    }
}

bool DASH7Browser::rawModeParse(MPipeMessage* msg)
{
    switch(msg->DirectiveID())
    {
    /// ACK
//    case ALP::DirID_null:
//        {
//            MPipe_ACK *rmsg = (MPipe_ACK*)msg;
//            /// If NACK then resend last msg
//            if(!rmsg->ack())
//            {
//                ui->output->append("NACK received");
//                /// If the last message was an ACK, then don't resend. Prevents client & server infinite ACK loop. (Not really the best way to do this but good enough for now)
//                if(_lastSentMsg->DirectiveID() != ALP::DirID_null)
//                {
//                    _mpipe->sendMessage(_lastSentMsg->toByteArray());
//                }
//            }
//            else
//            {
//                ui->output->append("ACK received");
//                if(!rmsg->checkCrc())
//                {
//                    /// If the last message was an ACK, then don't resend. Prevents client & server infinite ACK loop. (Not really the best way to do this but good enough for now)
//                    if(_lastSentMsg->DirectiveID() != ALP::DirID_null)
//                    {
//                        _mpipe->sendMessage(_lastSentMsg->toByteArray());
//                    }
//                }
//            }
//        }
//        break;

    case ALP::DirID_FileSystem:
        switch(msg->DirectiveCMD() & 0x0F)
        {
            case ALP::DirCMD_ReturnFileData:
            {
                quint8 id       = 0;
                quint16 offset  = 0;
                QByteArray readData;

                MPipe_FileSystem_ReturnData *rmsg = (MPipe_FileSystem_ReturnData*)msg;
                if(rmsg->popPayloadData(id, offset, readData))
                {
                    ui->output->append(QString::number(readData.length()) + " bytes read from ISF: " + QString::number(id)
                                       + ", offset: " + QString::number(offset) + " :");
                    QString temp;
                    for(int i = 0; i < readData.length(); i++)
                    {
                        if(readData.data()[i] < 0x10)
                        {
                            temp.append("0x0" + QString::number(readData.data()[i], 16).toUpper() + " ");
                        }
                        else
                        {
                            temp.append("0x" + QString::number(readData.data()[i], 16).toUpper() + " ");
                        }
                    }
                    ui->output->append(temp);
                    /// Send ACK
                    MPipe_ACK *ack = new MPipe_ACK(true);
                    this->prepareAndSendMessage(ack, msg->sequenceNumber());
                }
                else
                {
                    ui->statusBar->showMessage("Error while parsing Return file data message payload!");
                    return false;
                }
            }
            break;

            case ALP::DirCMD_ReturnFileHeaderAndData:
            {
                quint8 id           = 0;
                quint8 permissions  = 0;
                quint16 length      = 0;
                quint16 alloc       = 0;
                quint16 offset      = 0;
                QByteArray readData;
                MPipe_FileSystem_ReturnHeaderAndData *rmsg = (MPipe_FileSystem_ReturnHeaderAndData*)msg;
                if(rmsg->popPayloadData(id, permissions, length, alloc, offset, readData))
                {
                    ui->output->append(QString::number(readData.length()) + " bytes read from ISF: " + QString::number(id)
                                       + ", offset: " + QString::number(offset) + " :");
                    QString temp;
                    for(int i = 0; i < readData.length(); i++)
                    {
                        temp.append("0x" + QString::number(readData[i], 16) + " ");
                    }
                    ui->output->append(temp);
                    ui->output->append("File permissions: " + QString::number(permissions, 2) + ", length: "
                                       + QString::number(length) + " & alloc: " + QString::number(alloc));

                    /// Send ACK
                    MPipe_ACK *ack = new MPipe_ACK(true);
                    this->prepareAndSendMessage(ack, msg->sequenceNumber());
                }
                else
                {
                    ui->statusBar->showMessage("Error while parsing Return file header & data message payload!");
                    return false;
                }
            }
            break;

            case ALP::DirCMD_ReturnFileHeader:
            {
                quint8 id           = 0;
                quint8 permissions  = 0;
                quint16 length      = 0;
                quint16 alloc       = 0;
                MPipe_FileSystem_ReturnHeader *rmsg = (MPipe_FileSystem_ReturnHeader*)msg;
                if(rmsg->popPayloadData(id, permissions, length, alloc))
                {
                    ui->output->append("ISF: " + QString::number(id) + ", permissions: " + QString::number(permissions, 2)
                                       + ", length: " + QString::number(length) + ", alloc: " + QString::number(alloc));

                    /// Send ACK
                    MPipe_ACK *ack = new MPipe_ACK(true);
                    this->prepareAndSendMessage(ack, msg->sequenceNumber());
                }
                else
                {
                    ui->statusBar->showMessage("Error while parsing Return file header message payload!");
                    return false;
                }
            }
            break;

            case ALP::DirCMD_ReturnFilePerms:
            {
                quint8 id           = 0;
                quint8 permissions  = 0;
                MPipe_FileSystem_ReturnPermissions *rmsg = (MPipe_FileSystem_ReturnPermissions*)msg;
                if(rmsg->popPayloadData(id, permissions))
                {
                    ui->output->append("ISF: " + QString::number(id) + ", permissions: " + QString::number(permissions, 2));

                    /// Send ACK
                    MPipe_ACK *ack = new MPipe_ACK(true);
                    this->prepareAndSendMessage(ack, msg->sequenceNumber());
                }
                else
                {
                    ui->statusBar->showMessage("Error while parsing Return file permissions message payload!");
                    return false;
                }
            }
            break;

            case ALP::DirCMD_FileError:
            {
                quint8 id                   = 0;
                ALP::FileError errorCode    = ALP::FileError_Unknown;
                MPipe_FileSystem_Error *rmsg = (MPipe_FileSystem_Error*)msg;
                if(rmsg->popPayloadData(id, errorCode))
                {
                    QString errorMsg("ISF: " + QString::number(id) + " ");
                    switch(errorCode)
                    {
                        case ALP::FileError_NoError:
                            errorMsg.append("File operation OK");
                            break;

                        case ALP::FileError_IdDoesntExist:
                            errorMsg.append("Cannot access file: File ID doesn't exist");
                            break;

                        case ALP::FileError_IdAlreadyExists:
                            errorMsg.append("Cannot create file: File ID already exists");
                            break;

                        case ALP::FileError_FileUnrestoreable:
                            errorMsg.append("Cannot restore file: File is not restoreable");
                            break;

                        case ALP::FileError_NoPermission:
                            errorMsg.append("Cannot access file: Insufficient permissions");
                            break;

                        case ALP::FileError_LengthBeyondLimit:
                            errorMsg.append("Cannot create file: Supplied length (in header) is beyond file limits");
                            break;

                        case ALP::FileError_AllocBeyondLimit:
                            errorMsg.append("Cannot create file: Supplied allocation (in header) is beyond file limits");
                            break;

                        case ALP::FileError_OffsetOutOfBounds:
                            errorMsg.append("Cannot Write: Supplied start offset is out of bounds of file allocation");
                            break;

                        case ALP::FileError_DataOutOfBounds:
                            errorMsg.append("Cannot complete write: Supplied data goes beyond file allocation");
                            break;

                        case ALP::FileError_Unknown:
                        default:
                            errorMsg.append("File operation failed: Unknown error");
                            break;

                    }
                    ui->output->append(errorMsg);

                    /// Send ACK
                    MPipe_ACK *ack = new MPipe_ACK(true);
                    this->prepareAndSendMessage(ack, msg->sequenceNumber());
                }
                else
                {
                    ui->statusBar->showMessage("Error while parsing Return file error message payload!");
                    return false;
                }
            }
            break;

            default:
                ui->output->append("Unsupported file system message received. DirCMD: " + QString::number((uint)msg->DirectiveCMD(), 16));
                return false;
                break;
        }
        break;

    default:
        ui->output->append("Unsupported message received. DirID: " + QString::number((uint)msg->DirectiveID(), 16));
        return false;
        break;
    }
    return true;
}

void DASH7Browser::populateISFTable(quint8 id, quint16 /*offset*/, QByteArray readData)
{
    /// Populate the table according to the file ID
    switch(id)
    {
        case 0:
        {
            ui->isfTableWidget->setColumnCount(1);
            ui->isfTableWidget->setHorizontalHeaderLabels(QStringList("Value"));
            ui->isfTableWidget->setRowCount(8);
            QStringList strList;
            strList.append("VID");
            strList.append("Device subnet");
            strList.append("Beacon subnet");
            strList.append("Active settings 1");
            strList.append("Active settings 2");
            strList.append("Default frame conf");
            strList.append("Beacon redundancy");
            strList.append("Hold scan series cycles");
            ui->isfTableWidget->setVerticalHeaderLabels(strList);

            QLineEdit *le;
            QSpinBox *sb;
            QRegExp re("[0-9A-Fa-f]*");
            QRegExpValidator *hexValid = new QRegExpValidator();
            hexValid->setRegExp(re);

            /// VID
            le = new QLineEdit(QString::number(qFromBigEndian<quint16>((uchar*)&readData.data()[0]), 16));
            le->setValidator(hexValid);
            le->setMaxLength(4);
            le->setFrame(false);
            ui->isfTableWidget->setCellWidget(0, 0, le);


            /// Device subnet
            le = new QLineEdit(QString::number((quint8)readData.data()[2], 16));
            le->setValidator(hexValid);
            le->setMaxLength(2);
            le->setFrame(false);
            ui->isfTableWidget->setCellWidget(1, 0, le);

                /// Beacon subnet
            le = new QLineEdit(QString::number((quint8)readData.data()[3], 16));
            le->setValidator(hexValid);
            le->setMaxLength(2);
            le->setFrame(false);
            ui->isfTableWidget->setCellWidget(2, 0, le);

            /// Active settings
            quint16 temp16 = qFromLittleEndian<quint16>((uchar*)&readData.data()[4]);//qFromBigEndian<quint16>((uchar*)&readData.data()[4]);
            QWidgetLayout *qwl = new QWidgetLayout();
            /// Sleep scheduler
            QCheckBox *cb = new QCheckBox("Sleep sched");
            if(temp16 & 0x8000) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Hold scheduler
            cb = new QCheckBox("Hold sched");
            if(temp16 & 0x4000) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Beacon scheduler
            cb = new QCheckBox("Beacon sched");
            if(temp16 & 0x2000) cb->setChecked(true);
            qwl->addWidget(cb);
            /// RFU bit (inserted for clarity's sake)
            cb = new QCheckBox("RFU");
            cb->setEnabled(false);
            qwl->addWidget(cb);
            /// Gateway class
            cb = new QCheckBox("Gateway");
            if(temp16 & 0x0800) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Subcontroller class
            cb = new QCheckBox("Subcontroller");
            if(temp16 & 0x0400) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Endpoint class
            cb = new QCheckBox("Endpoint");
            if(temp16 & 0x0200) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Blinker class
            cb = new QCheckBox("Blinker");
            if(temp16 & 0x0100) cb->setChecked(true);
            qwl->addWidget(cb);
            ui->isfTableWidget->setCellWidget(3, 0, qwl);


            qwl = new QWidgetLayout();
            /// 3/4/5-way transfer
            cb = new QCheckBox("3/4/5-way transfer");
            if(temp16 & 0x0080) cb->setChecked(true);
            qwl->addWidget(cb);
            /// 2-way transfer
            cb = new QCheckBox("2-way transfer");
            if(temp16 & 0x0040) cb->setChecked(true);
            qwl->addWidget(cb);
            /*
            QComboBox *combob = new QComboBox();
            combob->addItem("Gateway");
            combob->addItem("Subcont.");
            combob->addItem("Endpoint");
            combob->addItem("Blinker");
            if(temp16 & 0x0800) combob->setCurrentIndex(0);
            else if(temp16 & 0x0400) combob->setCurrentIndex(1);
            else if(temp16 & 0x0200) combob->setCurrentIndex(2);
            else if(temp16 & 0x0100) combob->setCurrentIndex(3);
            qwl->addWidget(combob);*/

            /// FEC TX
            cb = new QCheckBox("FEC TX");
            if(temp16 & 0x0020) cb->setChecked(true);
            qwl->addWidget(cb);
            /// FEC RX
            cb = new QCheckBox("FEC RX");
            if(temp16 & 0x0010) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Blink channels
            cb = new QCheckBox("Blink channels");
            if(temp16 & 0x0008) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Hi-rate channels
            cb = new QCheckBox("Hi-rate channels");
            if(temp16 & 0x0004) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Standard channels
            cb = new QCheckBox("Standard channels");
            if(temp16 & 0x0002) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Legacy channels
            cb = new QCheckBox("Legacy channels");
            if(temp16 & 0x0001) cb->setChecked(true);
            qwl->addWidget(cb);
            ui->isfTableWidget->setCellWidget(4, 0, qwl);

            /// Default frame config
            quint8 temp = (quint8)readData.data()[6];
            qwl = new QWidgetLayout();
            /// Listen
            cb = new QCheckBox("Listen");
            if(temp & 0x80) cb ->setChecked(true);
            qwl->addWidget(cb);
            /// DLLS
            cb = new QCheckBox("DLLS");
            if(temp & 0x40) cb ->setChecked(true);
            qwl->addWidget(cb);
            /// VID
            cb = new QCheckBox("VID");
            if(temp & 0x20) cb ->setChecked(true);
            qwl->addWidget(cb);
            /// NLS
            cb = new QCheckBox("NLS");
            if(temp & 0x10) cb ->setChecked(true);
            qwl->addWidget(cb);
            ui->isfTableWidget->setCellWidget(5, 0, qwl);

            /// Beacon redundancy
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFF);
            sb->setFrame(false);
            sb->setValue(readData.data()[7]);
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(6, 0, qwl);


            /// Hold scan series cycles
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setFrame(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[8]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(7, 0, qwl);
        }
        break;

        case 1:
        {
            ui->isfTableWidget->setColumnCount(1);
//                        ui->isfTableWidget->setColumnWidth(0, 820);
            ui->isfTableWidget->setHorizontalHeaderLabels(QStringList("Value"));
            ui->isfTableWidget->setRowCount(16);
            QStringList strList;
            strList.append("UID");
            strList.append("Supported settings 1");
            strList.append("Supported settings 2");
            strList.append("Max frame length");
            strList.append("Max frames per packet");
            strList.append("DLLS Available methods");
            strList.append("NLS Available methods");
            strList.append("Total ISFB memory");
            strList.append("Available ISFB memory");
            strList.append("Total ISFSB file memory");
            strList.append("Available ISFSB file memory");
            strList.append("Total GFB memory");
            strList.append("Available GFB memory");
            strList.append("GFB file size");
            strList.append("Session stack depth");
            strList.append("Firmware & version");

            ui->isfTableWidget->setVerticalHeaderLabels(strList);

            QLineEdit *le;
            QSpinBox *sb;
            QRegExp re("[0-9A-Fa-f]*");
            QRegExpValidator *hexValid = new QRegExpValidator();
            hexValid->setRegExp(re);

            /// UID
            le = new QLineEdit(QString::number(qFromBigEndian<quint64>((uchar*)&readData.data()[0]), 16));
            le->setValidator(hexValid);
            le->setMaxLength(16);
            le->setFrame(false);
            ui->isfTableWidget->setCellWidget(0, 0, le);

            /// Active settings
            quint16 temp16 = qFromBigEndian<quint16>((uchar*)&readData.data()[8]);
            QWidgetLayout *qwl = new QWidgetLayout();
            /// Sleep scheduler
            QCheckBox *cb = new QCheckBox("Sleep sched");
            cb->setEnabled(false);
            if(temp16 & 0x8000) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Hold scheduler
            cb = new QCheckBox("Hold sched");
            cb->setEnabled(false);
            if(temp16 & 0x4000) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Beacon scheduler
            cb = new QCheckBox("Beacon sched");
            cb->setEnabled(false);
            if(temp16 & 0x2000) cb->setChecked(true);
            qwl->addWidget(cb);
            /// RFU bit (inserted for clarity's sake)
            cb = new QCheckBox("RFU");
            cb->setEnabled(false);
            qwl->addWidget(cb);
            /// Gateway class
            cb = new QCheckBox("Gateway");
            cb->setEnabled(false);
            if(temp16 & 0x0800) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Subcontroller class
            cb = new QCheckBox("Subcontroller");
            cb->setEnabled(false);
            if(temp16 & 0x0400) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Endpoint class
            cb = new QCheckBox("Endpoint");
            cb->setEnabled(false);
            if(temp16 & 0x0200) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Blinker class
            cb = new QCheckBox("Blinker");
            cb->setEnabled(false);
            if(temp16 & 0x0100) cb->setChecked(true);
            qwl->addWidget(cb);
            ui->isfTableWidget->setCellWidget(1, 0, qwl);


            qwl = new QWidgetLayout();
            /// 3/4/5-way transfer
            cb = new QCheckBox("3/4/5-way transfer");
            cb->setEnabled(false);
            if(temp16 & 0x0080) cb->setChecked(true);
            qwl->addWidget(cb);
            /// 2-way transfer
            cb = new QCheckBox("2-way transfer");
            cb->setEnabled(false);
            if(temp16 & 0x0040) cb->setChecked(true);
            qwl->addWidget(cb);
            /// FEC TX
            cb = new QCheckBox("FEC TX");
            cb->setEnabled(false);
            if(temp16 & 0x0020) cb->setChecked(true);
            qwl->addWidget(cb);
            /// FEC RX
            cb = new QCheckBox("FEC RX");
            cb->setEnabled(false);
            if(temp16 & 0x0010) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Blink channels
            cb = new QCheckBox("Blink channels");
            cb->setEnabled(false);
            if(temp16 & 0x0008) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Hi-rate channels
            cb = new QCheckBox("Hi-rate channels");
            cb->setEnabled(false);
            if(temp16 & 0x0004) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Standard channels
            cb = new QCheckBox("Standard channels");
            cb->setEnabled(false);
            if(temp16 & 0x0002) cb->setChecked(true);
            qwl->addWidget(cb);
            /// Legacy channels
            cb = new QCheckBox("Legacy channels");
            cb->setEnabled(false);
            if(temp16 & 0x0001) cb->setChecked(true);
            qwl->addWidget(cb);
            ui->isfTableWidget->setCellWidget(2, 0, qwl);

            /// Max frame length
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(127);
            sb->setMaximum(255);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(readData.data()[10]);
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(3, 0, qwl);

            /// Max frames per packet
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(1);
            sb->setMaximum(255);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(readData.data()[11]);
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(4, 0, qwl);

            /// @note Note to self: EVER HEARD OF LOOPS YOU DUMBASS?!
            /// DLLS Available methods
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[12]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(5, 0, qwl);

            /// NLS Available methods
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[14]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(6, 0, qwl);

            /// Total ISFB memory
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[16]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(7, 0, qwl);

            /// Available ISFB memory
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[18]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(8, 0, qwl);

            /// Total ISFSB file memory
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[20]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(9, 0, qwl);

            /// Available ISFSB file memory
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[22]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(10, 0, qwl);

            /// Total GFB memory
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setSingleStep(256);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[24]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(11, 0, qwl);

            /// Available GFB memory
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setSingleStep(256);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[26]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(12, 0, qwl);

            /// GFB file size
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(0);
            sb->setMaximum(0xFFFF);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[28]));
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(13, 0, qwl);

            /// Session stack depth
            qwl = new QWidgetLayout();
            sb = new QSpinBox();
            sb->setMinimum(1);
            sb->setMaximum(255);
            sb->setFrame(false);
            sb->setEnabled(false);
            sb->setValue(readData.data()[31]);
            qwl->addWidget(sb);
            ui->isfTableWidget->setCellWidget(14, 0, qwl);

            /// Firmware & version
            le = new QLineEdit(QString(readData.right(16)));
            le->setMaxLength(15);
            le->setFrame(false);
            le->setEnabled(false);
            ui->isfTableWidget->setCellWidget(15, 0, le);
        }
        break;

        /// Channel configuration
        case 2:
        {
            ui->isfTableWidget->setColumnCount(8);

            QStringList strList;
            strList.append("Channel ID");
            strList.append("Parameters");
            strList.append("TX power limit");
            strList.append("Link Quality filter level");
            strList.append("CS RSSI level");
            strList.append("CCA RSSI level");
            strList.append("Regulatory code");
            strList.append("TX duty cycle");
            ui->isfTableWidget->setHorizontalHeaderLabels(strList);

            int rowCount = readData.length() / 8;
            QWidgetLayout *qwl;
            QCheckBox *cb;
            QLineEdit *le;
            QSpinBox *sb;
            QRegExp re("[0-9A-Fa-f]*");
            QRegExpValidator *hexValid = new QRegExpValidator();
            QComboBox *combob;
            hexValid->setRegExp(re);
            for (int i = 0; i < rowCount; i++)
            {
                /// @todo Automatically enable/disable (via signals&slots) the corresponding qlineedit when an autoscale checkbox is unchecked/checked(?)

                ui->isfTableWidget->insertRow(i);

                /// Channel ID
                le = new QLineEdit(QString::number((quint8)readData.data()[i*8], 16));
                le->setValidator(hexValid);     /// Set QLineEdit to accept only hex values
                le->setMaxLength(2);            /// Channel ID is one byte
                le->setFrame(false);            /// Remove the fancy frame
                ui->isfTableWidget->setCellWidget(i, 0, le);

                /// Channel parameters
                quint8 tempVar = readData.data()[i*8 + 1];
                qwl = new QWidgetLayout();
                le = new QLineEdit();
                le->setValidator(hexValid);
                le->setText(QString::number((quint8)(tempVar & 0x0F), 16));
                le->setMaxLength(1);
                le->setFrame(false);

                qwl->addWidget(le);
                qwl->addWidget(new QLabel("ID"));
                cb = new QCheckBox("Autoscale");
                if(tempVar & 0x80) cb->setChecked(true);
                qwl->addWidget(cb);
                ui->isfTableWidget->setCellWidget(i, 1, qwl);

                /// Channel TX power limit
                tempVar = readData.data()[i*8 + 2];
                qwl = new QWidgetLayout();
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0x7F);
                sb->setValue(tempVar & 0x7F);
                sb->setFrame(false);
                qwl->addWidget(sb);
                qwl->addWidget(new QLabel("EIRP"));
                cb = new QCheckBox("Autoscale");
                if(tempVar & 0x80) cb->setChecked(true);
                qwl->addWidget(cb);
                ui->isfTableWidget->setCellWidget(i, 2, qwl);

                /// Link quality filter level
                qwl = new QWidgetLayout();
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0xFF);
                sb->setValue((quint8)readData.data()[i*8 + 3]);
                sb->setFrame(false);
                qwl->addWidget(sb);
                ui->isfTableWidget->setCellWidget(i, 3, qwl);

                /// CS RSSI level
                tempVar = readData.data()[i*8 + 4];
                qwl = new QWidgetLayout();
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0x7F);
                sb->setValue(tempVar & 0x7F);
                sb->setFrame(false);
                qwl->addWidget(sb);
                cb = new QCheckBox("Autoscale");
                if(tempVar & 0x80) cb->setChecked(true);
                qwl->addWidget(cb);
                ui->isfTableWidget->setCellWidget(i, 4, qwl);

                /// CCA RSSI level
                tempVar = readData.data()[i*8 + 5];
                qwl = new QWidgetLayout();
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0x7F);
                sb->setValue(tempVar & 0x7F);
                sb->setFrame(false);
                qwl->addWidget(sb);
                cb = new QCheckBox("Autoscale");
                if(tempVar & 0x80) cb->setChecked(true);
                qwl->addWidget(cb);
                ui->isfTableWidget->setCellWidget(i, 5, qwl);

                /// Regulatory code
                combob = new QComboBox();
                combob->addItem("Use duty cycle param");
                combob->addItem("ETSI 70-03");
                combob->addItem("FCC 15.231a");
                combob->addItem("FCC 15.231b");
                combob->addItem("FCC 15.231c");
                combob->addItem("FCC 15.231d");
                combob->addItem("FCC 15.231e");
                combob->addItem("FCC 15.240");
                combob->setCurrentIndex(readData.data()[i*8 + 6]);
                ui->isfTableWidget->setCellWidget(i, 6, combob);

                /// TX duty cycle
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0xFF);
                sb->setValue((quint8)readData.data()[i*8 + 7]);
                sb->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 7, sb);
            }
        }
        break;

        /// Real time scheduler
        case 3:
        {
            ui->isfTableWidget->setColumnCount(1);
            ui->isfTableWidget->setHorizontalHeaderLabels(QStringList("Value"));
            ui->isfTableWidget->setRowCount(6);
            QStringList strList;
            strList.append("SSS Sync mask");
            strList.append("SSS Sync value");
            strList.append("HSS Sync mask");
            strList.append("HSS Sync value");
            strList.append("BTS Sync mask");
            strList.append("BTS Sync value");

            ui->isfTableWidget->setVerticalHeaderLabels(strList);
;
            QLineEdit *le;
            QRegExp re("[0-9A-Fa-f]*");
            QRegExpValidator *hexValid = new QRegExpValidator();
            hexValid->setRegExp(re);

            for(int i = 0; i < 6; i++)
            {
                le = new QLineEdit(QString::number(qFromBigEndian<quint16>((uchar*)&readData.data()[i*2]), 16));
                le->setValidator(hexValid);
                le->setMaxLength(4);
                le->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 0, le);
            }
        }
        break;

        case 4: /// Sleep scan periods
        case 5: /// Hold scan periods
        {
            ui->isfTableWidget->setColumnCount(5);
            QStringList strList;
            strList.append("Channel ID");
            strList.append("Background scan");
            strList.append("Multiplier");
            strList.append("Timeout");
            strList.append("Next scan");
            ui->isfTableWidget->setHorizontalHeaderLabels(strList);

            int rowCount = readData.length() / 4;
//                        QTableWidgetItem *newItem;
            QCheckBox *cb;
            QLineEdit *le;
            QSpinBox *sb;
            QRegExp re("[0-9A-Fa-f]*");
            QRegExpValidator *hexValid = new QRegExpValidator();
            hexValid->setRegExp(re);
            for (int i = 0; i < rowCount; i++)
            {
                ui->isfTableWidget->insertRow(i);
                /// Channel ID
                le = new QLineEdit(QString::number((quint8)readData.data()[i*4], 16));
                le->setValidator(hexValid);
                le->setMaxLength(2);
                le->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 0, le);

                /// Scan code byte
                quint8 temp = (quint8)readData.data()[i*4+1];
                /// Fore/background scan
                cb = new QCheckBox("");
                if(temp & 0x80) cb->setChecked(true);
                ui->isfTableWidget->setCellWidget(i, 1, cb);
                /// Scan multiplier
                cb = new QCheckBox("");
                if(temp & 0x40) cb->setChecked(true);
                ui->isfTableWidget->setCellWidget(i, 2, cb);
                /// Scan timeout
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0x3F);
                sb->setValue((quint8)temp & 0x3F);
                sb->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 3, sb);

                /// Next scan
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0xFFFF);
                sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[i*4 + 2]));
                sb->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 4, sb);
            }
        }
        break;

        /// Beacon transmit periods
        case 6:
        {
            ui->isfTableWidget->setColumnCount(10);
            QStringList strList;
            strList.append("Channel ID");
            strList.append("Use VID");
            strList.append("Use NLS");
            strList.append("No CSMA");
            strList.append("No Response");
            strList.append("File/Series");
            strList.append("Max return bytes");
            strList.append("F/S ID");
            strList.append("Offset");
            strList.append("Next beacon");
            ui->isfTableWidget->setHorizontalHeaderLabels(strList);

            int rowCount = readData.length() / 8;
            QCheckBox *cb;
            QLineEdit *le;
            QSpinBox *sb;
            QRegExp re("[0-9A-Fa-f]*");
            QRegExpValidator *hexValid = new QRegExpValidator();
            hexValid->setRegExp(re);

            for (int i = 0; i < rowCount; i++)
            {
                ui->isfTableWidget->insertRow(i);
                /// Channel ID
                le = new QLineEdit(QString::number((quint8)readData.data()[i*8], 16));
                le->setValidator(hexValid);
                le->setMaxLength(2);
                le->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 0, le);

                /// Command params byte
                quint8 temp = (quint8)readData.data()[i*8+1];
                /// VID
                cb = new QCheckBox("");
                if(temp & 0x20) cb->setChecked(true);
                ui->isfTableWidget->setCellWidget(i, 1, cb);
                /// NLS
                cb = new QCheckBox("");
                if(temp & 0x10) cb->setChecked(true);
                ui->isfTableWidget->setCellWidget(i, 2, cb);
                /// No CSMA
                cb = new QCheckBox("");
                if(temp & 0x04) cb->setChecked(true);
                ui->isfTableWidget->setCellWidget(i, 3, cb);
                /// No response
                cb = new QCheckBox("");
                if(temp & 0x02) cb->setChecked(true);
                ui->isfTableWidget->setCellWidget(i, 4, cb);
                /// File/Series
                cb = new QCheckBox("");
                if(temp & 0x01) cb->setChecked(true);
                ui->isfTableWidget->setCellWidget(i, 5, cb);

                /// Max return bytes
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0xFF);
                sb->setValue(readData.data()[i*8+2]);
                sb->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 6, sb);

                /// File/Series ID
                le = new QLineEdit(QString::number((quint8)readData.data()[i*8+3], 16));
                le->setValidator(hexValid);
                le->setMaxLength(2);
                le->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 7, le);

                /// Offset
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0xFFFF);
                //sb->setSingleStep(8);
                sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[i*8 + 4]));
                sb->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 8, sb);

                /// Next Beacon
                sb = new QSpinBox();
                sb->setMinimum(0);
                sb->setMaximum(0xFFFF);
                sb->setValue(qFromBigEndian<quint16>((uchar*)&readData.data()[i*8 + 6]));
                sb->setFrame(false);
                ui->isfTableWidget->setCellWidget(i, 9, sb);
            }
        }
        break;

        default:
            ui->statusBar->showMessage("Error. Cannot parse received message");
        break;
    }
    ui->isfTableWidget->resizeColumnsToContents();
    ui->isfTableWidget->resizeRowsToContents();
}

/// This is used to send "raw mode" messages
void DASH7Browser::sendMessageClicked()
{
    ui->statusBar->clearMessage();
    if(_mpipe->isOpen())
    {
        ALP::FileBlock fb;
        if(ui->fileBlockComboBox->currentIndex() == 0) fb = ALP::GFB;
        else if(ui->fileBlockComboBox->currentIndex() == 1) fb = ALP::ISFSB;
        else if(ui->fileBlockComboBox->currentIndex() == 1) fb = ALP::ISFB;
        else fb = ALP::ISFB;

        MPipeMessage *msg;
        switch(ui->cmdTabWidget->currentIndex())
        {
            case 0:     /// Read file data
            {
                msg = new MPipe_FileSystem_ReadData(fb, true);
                ((MPipe_FileSystem_ReadData*)msg)->appendPayloadData(ui->idSpinBox->value(),
                                                                    ui->offsetSpinBox->value(), ui->lengthSpinBox->value());
            }
            break;

            case 1:     /// Write file data
            {
                msg = new MPipe_FileSystem_WriteData(fb, true);
                QByteArray temp = QByteArray::fromHex(ui->writeDataLineEdit->text().toAscii());
                ((MPipe_FileSystem_WriteData*)msg)->appendPayloadData(ui->idSpinBox_2->value(),
                                                                     ui->offsetSpinBox_2->value(), temp);

            }
            break;

            case 2:     /// Read file header + data
            {
                msg = new MPipe_FileSystem_ReadHeaderAndData(fb, true);
                ((MPipe_FileSystem_ReadHeaderAndData*)msg)->appendPayloadData(ui->idSpinBox_3->value(), 0, 0); /// @todo: Make this editable in the gui
            }
            break;

            case 3:     /// Read file permissions
            {
                msg = new MPipe_FileSystem_ReadPermissions(fb, true);
                ((MPipe_FileSystem_ReadPermissions*)msg)->appendPayloadData(ui->idSpinBox_4->value());
            }
            break;

            case 4:     /// Write file permissions
            {
                msg = new MPipe_FileSystem_WritePermissions(fb, true);
                quint8 mod = 0;
                if(ui->encCheckBox->isChecked()) mod |= 0x80;
                if(ui->runCheckBox->isChecked()) mod |= 0x40;
                if(ui->userReadCheckBox->isChecked()) mod |= 0x20;
                if(ui->userWriteCheckBox->isChecked()) mod |= 0x10;
                if(ui->userRunCheckBox->isChecked()) mod |= 0x08;
                if(ui->guestReadCheckBox->isChecked()) mod |= 0x04;
                if(ui->guestWriteCheckBox->isChecked()) mod |= 0x02;
                if(ui->guestRunCheckBox->isChecked()) mod |= 0x01;
                ((MPipe_FileSystem_WritePermissions*)msg)->appendPayloadData(ui->idSpinBox_5->value(), mod);
            }
            break;

            case 5:     /// Read file headers
            {
                msg = new MPipe_FileSystem_ReadHeader(fb, true);
                ((MPipe_FileSystem_ReadHeader*)msg)->appendPayloadData(ui->idSpinBox_6->value());
            }
            break;

            case 6:     /// Create file
            {
                msg = new MPipe_FileSystem_CreateFile(fb, true);
                quint8 mod = 0;
                if(ui->encCheckBox_2->isChecked())          mod |= 0x80;
                if(ui->runCheckBox_2->isChecked())          mod |= 0x40;
                if(ui->userReadCheckBox_2->isChecked())     mod |= 0x20;
                if(ui->userWriteCheckBox_2->isChecked())    mod |= 0x10;
                if(ui->userRunCheckBox_2->isChecked())      mod |= 0x08;
                if(ui->guestReadCheckBox_2->isChecked())    mod |= 0x04;
                if(ui->guestWriteCheckBox_2->isChecked())   mod |= 0x02;
                if(ui->guestRunCheckBox_2->isChecked())     mod |= 0x01;
                ((MPipe_FileSystem_CreateFile*)msg)->appendPayloadData(ui->idSpinBox_7->value(), mod, ui->lengthSpinBox->value(), ui->allocSpinBox->value());
            }
            break;

            case 7:     /// Delete file
            {
                msg = new MPipe_FileSystem_DeleteFile(fb, true);
                ((MPipe_FileSystem_DeleteFile*)msg)->appendPayloadData(ui->idSpinBox_8->value());
            }
            break;

            default:
                ui->statusBar->showMessage("Error: Current ALP command is not yet implemented");
                return;
        }

        if(ui->localCheckBox->isChecked())
        {
            this->prepareAndSendMessage(msg, _seqNum++);
        }
        else
        {
            quint64 tagID = ui->idLineEdit->text().toULongLong(NULL, 16);
            QtConcurrent::run(this, &DASH7Browser::sendALPMessageToTag, tagID, msg);
        }
    }
    else
    {
        ui->statusBar->showMessage("Error: Serial port not connected");
        return;
    }
}

/// Mode tab was changed
void DASH7Browser::modeChanged(int state)
{
    if(state == 1)    /// Raw mode on
    {
        ui->isfTableWidget->setVisible(false);
//        ui->isfFileType->setEnabled(false);
//        ui->applyButton->setVisible(false);
//        ui->cmdTabWidget->setEnabled(true);
        ui->output->setVisible(true);
//        ui->sendButton->setVisible(true);
        ui->clearButton->setEnabled(true);
//        ui->localCheckBox->setEnabled(false);
//        ui->idLabel->setEnabled(false);
//        ui->idLineEdit->setEnabled(false);
    }
    else              /// Raw mode off
    {
//        ui->cmdTabWidget->setEnabled(false);
        ui->output->setVisible(false);
//        ui->sendButton->setVisible(false);
        ui->isfTableWidget->setVisible(true);
//        ui->isfTableWidget->setRowCount(0);
//        ui->isfFileType->setEnabled(true);
//        ui->applyButton->setVisible(true);
        ui->clearButton->setEnabled(false);
//        ui->localCheckBox->setEnabled(true);
//        if(!ui->localCheckBox->isChecked())
//        {
//            ui->idLabel->setEnabled(true);
//            ui->idLineEdit->setEnabled(true);
//        }
        /// Populate the table
//        getFileContents(ui->isfFileType->currentIndex());
    }
}

/// Sends a read headers & data message according to the currently selected ISF file.
/// Return message is parsed and the isfTableWidget is populated in the msgReceived slot.
void DASH7Browser::getFileContents(int index)
{
    if(_mpipe->isOpen())
    {
        if(ui->modeTabWidget->currentIndex() == 0)
        {
            /// Disable the combobox until the data has been retrieved or until timeout
            ui->isfFileType->setEnabled(false);
            QTimer::singleShot(3000, this, SLOT(enableIsfFileType()));

            /// Get the File block
            ALP::FileBlock fb;
            if(ui->fileBlockComboBox->currentIndex() == 0) fb = ALP::GFB;
            else if(ui->fileBlockComboBox->currentIndex() == 1) fb = ALP::ISFSB;
            else if(ui->fileBlockComboBox->currentIndex() == 1) fb = ALP::ISFB;
            else fb = ALP::ISFB;

            /// Clear isf table
            ui->isfTableWidget->clear();

            if(ui->localCheckBox->isChecked())
            {
                /// Build and send message
                MPipe_FileSystem_ReadHeaderAndData *msg = new MPipe_FileSystem_ReadHeaderAndData(fb, true);
                msg->appendPayloadData(index, 0, 0);
                this->prepareAndSendMessage(msg, _seqNum++);
            }
            else
            {
                quint64 tagID = ui->idLineEdit->text().toULongLong(NULL, 16);
                QtConcurrent::run(this, &DASH7Browser::sendReadRequestToTag, tagID, index, fb);
            }
        }
    }
}


void DASH7Browser::applyClicked()
{
    /// Get the File block
    ALP::FileBlock fb;
    if(ui->fileBlockComboBox->currentIndex() == 0) fb = ALP::GFB;
    else if(ui->fileBlockComboBox->currentIndex() == 1) fb = ALP::ISFSB;
    else if(ui->fileBlockComboBox->currentIndex() == 1) fb = ALP::ISFB;
    else fb = ALP::ISFB;

    /// Get the currently selected ISF file ID
    quint8 fileID = ui->isfFileType->currentIndex();
    QByteArray temp = parseIsfTable(fileID);

    MPipe_FileSystem_WriteData *msg = new MPipe_FileSystem_WriteData(fb, true);
    /// Check if there was enough data in the table
    if(temp.length() == 0)
    {
        ui->statusBar->showMessage("Unable to send message. Not enough data in the table!");
        delete msg;
        return;
    }

    msg->appendPayloadData(fileID, 0, temp);

    if(ui->localCheckBox->isChecked())
    {
        prepareAndSendMessage(msg, _seqNum++);
    }
    else
    {
        quint64 tagID = ui->idLineEdit->text().toULongLong(NULL, 16);
        QtConcurrent::run(this, &DASH7Browser::sendALPMessageToTag, tagID, msg);
    }
}

/// Calculates the sequence number and CRC, sends the message to mpipe and sets it to _lastSentMsg
void DASH7Browser::prepareAndSendMessage(MPipeMessage* msg, quint8 seqNum)
{
    /// if ackCheckBox is not unchecked don't send ACKs!
    if(!ui->ackCheckBox->isChecked() && msg->DirectiveID() != ALP::DirID_null)
    {
        msg->setSequenceNumber(seqNum);
        msg->calculateCrc();
        emit sendData(msg->toByteArray());
        delete _lastSentMsg;
        _lastSentMsg = msg;
        ui->statusBar->showMessage("Message sent", 5000);
    }
}

/// Parses the contents of the isf table to a qbytearray
QByteArray DASH7Browser::parseIsfTable(int id)
{
    QByteArray temp;

    switch(id)
    {
        /// Network settings
        case 0:
        {
            /// VID
            quint16 tempVar = ((QLineEdit*)ui->isfTableWidget->cellWidget(0, 0))->text().toUShort(NULL, 16);
            temp.append(*((quint8*)(&tempVar)+1));
            temp.append(*(quint8*)&tempVar);

            /// Device subnet
            temp.append(((QLineEdit*)ui->isfTableWidget->cellWidget(1, 0))->text().toUShort(NULL, 16));

            /// Beacon subnet
            temp.append(((QLineEdit*)ui->isfTableWidget->cellWidget(2, 0))->text().toUShort(NULL, 16));

            /// Active settings
            quint8 settings = 0;
//            quint8 settings2 = 0;
            QWidgetLayout* qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(3, 0);
            if(((QCheckBox*)qwl->widgetAt(0))->isChecked()) settings |= 0x80;
            if(((QCheckBox*)qwl->widgetAt(1))->isChecked()) settings |= 0x40;
            if(((QCheckBox*)qwl->widgetAt(2))->isChecked()) settings |= 0x20;
            /// RFU bit skipped here
            if(((QCheckBox*)qwl->widgetAt(4))->isChecked()) settings |= 0x08;
            if(((QCheckBox*)qwl->widgetAt(5))->isChecked()) settings |= 0x04;
            if(((QCheckBox*)qwl->widgetAt(6))->isChecked()) settings |= 0x02;
            if(((QCheckBox*)qwl->widgetAt(7))->isChecked()) settings |= 0x01;
            temp.append(settings);
            qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(4, 0);
            settings = 0;
            if(((QCheckBox*)qwl->widgetAt(0))->isChecked()) settings |= 0x80;
            if(((QCheckBox*)qwl->widgetAt(1))->isChecked()) settings |= 0x40;
            if(((QCheckBox*)qwl->widgetAt(2))->isChecked()) settings |= 0x20;
            if(((QCheckBox*)qwl->widgetAt(3))->isChecked()) settings |= 0x10;
            if(((QCheckBox*)qwl->widgetAt(4))->isChecked()) settings |= 0x08;
            if(((QCheckBox*)qwl->widgetAt(5))->isChecked()) settings |= 0x04;
            if(((QCheckBox*)qwl->widgetAt(6))->isChecked()) settings |= 0x02;
            if(((QCheckBox*)qwl->widgetAt(7))->isChecked()) settings |= 0x01;
            temp.append(settings);

            /// Default frame config
            settings = 0;
            qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(5, 0);
            if(((QCheckBox*)qwl->widgetAt(0))->isChecked()) settings |= 0x80;
            if(((QCheckBox*)qwl->widgetAt(1))->isChecked()) settings |= 0x40;
            if(((QCheckBox*)qwl->widgetAt(2))->isChecked()) settings |= 0x20;
            if(((QCheckBox*)qwl->widgetAt(3))->isChecked()) settings |= 0x10;
            temp.append(settings);

            /// Beacon redundancy
            qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(6, 0);
            temp.append(((QSpinBox*)qwl->widgetAt(0))->value());            /// Hold scan series cycles
            qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(7, 0);
            tempVar = ((QSpinBox*)qwl->widgetAt(0))->value();
            temp.append(*((quint8*)(&tempVar)+1));
            temp.append(*(quint8*)&tempVar);
        }
        break;

        /// Device features
        case 1:
        {
            /// Only UID writing is supported atm.
            quint64 uid = ((QLineEdit*)ui->isfTableWidget->cellWidget(0, 0))->text().toULongLong(NULL, 16);
            temp.append(*((quint8*)(&uid)+7));
            temp.append(*((quint8*)(&uid)+6));
            temp.append(*((quint8*)(&uid)+5));
            temp.append(*((quint8*)(&uid)+4));
            temp.append(*((quint8*)(&uid)+3));
            temp.append(*((quint8*)(&uid)+2));
            temp.append(*((quint8*)(&uid)+1));
            temp.append(*(quint8*)&uid);
        }
        break;

        /// Channel configuration
        case 2:
        {
            QWidgetLayout* qwl;
            for (int i = 0; i < ui->isfTableWidget->rowCount(); i++)
            {
                /// Channel ID
                temp.append(((QLineEdit*)ui->isfTableWidget->cellWidget(i, 0))->text().toUShort(NULL, 16));

                /// Channel params
                qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(i, 1);
                quint8 params = ((QLineEdit*)qwl->widgetAt(0))->text().toUShort(NULL, 16);
                if(((QCheckBox*)qwl->widgetAt(2))->isChecked()) params |= 0x80;
                temp.append(params);

                /// TX power limit
                qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(i, 2);
                params = ((QSpinBox*)qwl->widgetAt(0))->value();
                if(((QCheckBox*)qwl->widgetAt(2))->isChecked()) params |= 0x80;
                temp.append(params);

                /// Link Quality filter level
                qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(i, 3);
                params = ((QSpinBox*)qwl->widgetAt(0))->value();
                temp.append(params);

                /// CS RSSI level
                qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(i, 4);
                params = ((QSpinBox*)qwl->widgetAt(0))->value();
                if(((QCheckBox*)qwl->widgetAt(1))->isChecked()) params |= 0x80;
                temp.append(params);

                /// CCA RSSI level
                qwl = (QWidgetLayout*)ui->isfTableWidget->cellWidget(i, 5);
                params = ((QSpinBox*)qwl->widgetAt(0))->value();
                if(((QCheckBox*)qwl->widgetAt(1))->isChecked()) params |= 0x80;
                temp.append(params);

                /// Regulatory code
                temp.append(((QComboBox*)ui->isfTableWidget->cellWidget(i, 6))->currentIndex());

                /// TX Duty cycle
                temp.append(((QSpinBox*)ui->isfTableWidget->cellWidget(i, 7))->value());
            }
        }
        break;

        /// Real time scheduler
        case 3:
        {
            for(int i = 0; i < 6; i++)
            {
                quint16 tempVar = ((QLineEdit*)ui->isfTableWidget->cellWidget(i, 0))->text().toUShort(NULL, 16);
                temp.append(*((quint8*)(&tempVar)+1));
                temp.append(*(quint8*)&tempVar);
            }
        }
        break;

        /// Sleep scan periods
        case 4:
        /// Hold scan periods
        case 5:
        for (int i = 0; i < ui->isfTableWidget->rowCount(); i++)
        {
            /// Get channel id
            temp.append(((QLineEdit*)ui->isfTableWidget->cellWidget(i, 0))->text().toUShort(NULL, 16));

            quint8 scanCode = 0;
            /// Get scan timeout
            scanCode = ((QSpinBox*)ui->isfTableWidget->cellWidget(i, 3))->value();

            /// Get fore/background scan checkbox state
            if(((QCheckBox*)ui->isfTableWidget->cellWidget(i, 1))->isChecked()) scanCode |= 0x80;

            /// Get multiplier checkbox state
            if(((QCheckBox*)ui->isfTableWidget->cellWidget(i, 2))->isChecked()) scanCode |= 0x40;

            temp.append(scanCode);

            /// Get Next scan value
            quint16 nextScan = ((QSpinBox*)ui->isfTableWidget->cellWidget(i, 4))->value();

            temp.append(*((quint8*)(&nextScan)+1));
            temp.append(*(quint8*)&nextScan);
        }
        break;

        /// Beacon transmit periods
        case 6:
        for (int i = 0; i < ui->isfTableWidget->rowCount(); i++)
        {
            /// Get channel id
            temp.append(((QLineEdit*)ui->isfTableWidget->cellWidget(i, 0))->text().toUShort(NULL, 16));

            quint8 beaconCommand = 0;
            /// Get VID state
            if(((QCheckBox*)ui->isfTableWidget->cellWidget(i, 1))->isChecked()) beaconCommand |= 0x20;
            /// Get NLS state
            if(((QCheckBox*)ui->isfTableWidget->cellWidget(i, 2))->isChecked()) beaconCommand |= 0x10;
            /// Get No CSMA state
            if(((QCheckBox*)ui->isfTableWidget->cellWidget(i, 3))->isChecked()) beaconCommand |= 0x04;
            /// Get No Resp state
            if(((QCheckBox*)ui->isfTableWidget->cellWidget(i, 4))->isChecked()) beaconCommand |= 0x02;
            /// Get F/S state
            if(((QCheckBox*)ui->isfTableWidget->cellWidget(i, 5))->isChecked()) beaconCommand |= 0x01;
            temp.append(beaconCommand);

            /// Get max returned bytes
            temp.append(((QSpinBox*)ui->isfTableWidget->cellWidget(i, 6))->value());
            /// Get file/series ID
            temp.append(((QLineEdit*)ui->isfTableWidget->cellWidget(i, 7))->text().toUShort(NULL, 16));
            /// Get File entry/series data offset
            quint16 offset = ((QSpinBox*)ui->isfTableWidget->cellWidget(i, 8))->value();
            temp.append(*((quint8*)(&offset)+1));
            temp.append(*(quint8*)&offset);

            /// Get next beacon value
            quint16 nextBcn =((QSpinBox*)ui->isfTableWidget->cellWidget(i, 9))->value();
            temp.append(*((quint8*)(&nextBcn)+1));
            temp.append(*(quint8*)&nextBcn);
        }
        break;

        default:
        break;
    }
    return temp;
}

void DASH7Browser::sendReadRequestToTag(quint64 tagID, quint8 fileID, ALP::FileBlock fb)
{
//    _remoteWaitMutex->unlock();
    MPipeMessage *msg;

    /// New session
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_System_NewSession(true);
        ((MPipe_System_NewSession*)msg)->setSessionData(0x10, 0xFF, 0xFF, 0, 0, 64);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
//        _remoteWaitMutex->unlock();
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Open request
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_System_OpenRequest(SystemAPI::UNICAST, true);
        ((MPipe_System_OpenRequest*)msg)->setUID(tagID);
//        msg = new MPipe_System_OpenRequest(SystemAPI::BROADCAST, true);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Command template
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_Query_PutCommand(true);
        ((MPipe_Query_PutCommand*)msg)->setCommandData(QueryAPI::CmdType_A2PInitialRequest,
                                                       QueryAPI::Opcode_FileFileCollection);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Dialog template
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_Query_PutDialog(true);
        QByteArray temp;
        ((MPipe_Query_PutDialog*)msg)->setDialogData(60, temp);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// ISF comparison template
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_Query_PutISFComp(true);
        ((MPipe_Query_PutISFComp*)msg)->setCompareData(false, 1, 0);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// ISF call template
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_Query_PutISFCall(true);
        bool series;
        if(fb == ALP::ISFSB) series = true;
        else                 series = false;
        /// @todo Check the proper max return bytes value!
        ((MPipe_Query_PutISFCall*)msg)->setCallData(series, fileID, 80, 0);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Close request
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_System_CloseRequest(true);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Begin dialog
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        if(ui->floodCheckBox->isChecked())
        {
            msg = new MPipe_System_StartFlood((quint16)ui->floodDurSpinBox->value(), true);
        }
        else
        {
            msg = new MPipe_System_StartDialog(true);
        }
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }
}

void DASH7Browser::sendALPMessageToTag(quint64 tagID, MPipeMessage *alpMsg)
{
    MPipeMessage *msg;

    /// New session
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_System_NewSession(true);
        ((MPipe_System_NewSession*)msg)->setSessionData(0x10, 0xFF, 0xFF, 0, 0, 64);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Open request
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
//        msg = new MPipe_System_OpenRequest(SystemAPI::BROADCAST, true);
        msg = new MPipe_System_OpenRequest(SystemAPI::UNICAST, true);
        ((MPipe_System_OpenRequest*)msg)->setUID(tagID);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Command template
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_Query_PutCommand(true);
        ((MPipe_Query_PutCommand*)msg)->setCommandData(QueryAPI::CmdType_A2PInitialRequest,
                                                       QueryAPI::Opcode_ProposeDatastream);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Dialog template
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_Query_PutDialog(true);
        QByteArray temp;
        ((MPipe_Query_PutDialog*)msg)->setDialogData(60, temp);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Propose datastream template with ALP message
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_Query_PutPropDs(true);
        /// Footer bytes are unnecessary in the embedded ALP message so they are removed
        ((MPipe_Query_PutPropDs*)msg)->setPropDsData(QByteArray(), alpMsg->toByteArray().left(alpMsg->length() - 4));
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Close request
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        msg = new MPipe_System_CloseRequest(true);
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }

    /// Begin dialog
    if(_remoteWaitSemaphore->tryAcquire(1, 3000))
    {
        if(ui->floodCheckBox->isChecked())
        {
            msg = new MPipe_System_StartFlood((quint16)ui->floodDurSpinBox->value(), true);
        }
        else
        {
            msg = new MPipe_System_StartDialog(true);
        }
        emit sendMessage(msg, _seqNum++);
    }
    else
    {
        /// Timeout, unlock mutex and return
        if(_remoteWaitSemaphore->available() == 0) _remoteWaitSemaphore->release(1);
        return;
    }
}


void DASH7Browser::dataReceived(QByteArray data)
{
    QMutexLocker locker(_dataBufferMutex);
    QByteArray temp;
    dataBuffer.append(data);
    while(dataBuffer.length() > 4)
    {
        /// Remove crap from buffer until a proper start bytes are found
        while(!dataHeaderOK(dataBuffer.left(4).data()))
        {
            if(dataBuffer.length() < 4)
            {
                return;
            }
            dataBuffer = dataBuffer.right(dataBuffer.length() - 1);  /// Remove a byte from the buffer (there's gotta be a better way to do this...)
        }
        /// Get message length
        quint16 msgLength = 6 + dataBuffer.data()[2] + 4/*FOOTERLENGTH*/;

        /// Check if the whole message is in the buffer
        if(dataBuffer.length() < msgLength)
        {
            return;
        }
        else
        {
            temp = dataBuffer.left(msgLength);
            dataBuffer = dataBuffer.right(dataBuffer.length() - msgLength); /// Remove the just read message from the buffer
            emit messageParsed(temp);
        }
    }
}

bool DASH7Browser::dataHeaderOK(char* data)
{
    /// Check start byte
    if((data[0] & 0x1F) != 0x1D)
    {
        if((data[0] & 0x9F) != 0x16)
        {
            return false;
        }
    }
    /// Check type length (always zero)
    if(data[1] != 0) return false;
    /// Check ID length (always 2)
    if(data[3] != 2) return false;
    return true;
}

void DASH7Browser::localChanged(int /*state*/)
{
//    if((Qt::CheckState)state == Qt::Checked)
//    {
//        ui->idLabel->setEnabled(false);
//        ui->idLineEdit->setEnabled(false);
//    }
//    else
//    {
//        ui->idLabel->setEnabled(true);
//        ui->idLineEdit->setEnabled(true);
//    }

}

void DASH7Browser::enableIsfFileType()
{
//    ui->statusBar->showMessage("Timeout while waiting for response");
    ui->isfFileType->setEnabled(true);
}

void DASH7Browser::refreshIsfTableWidget()
{
    getFileContents(ui->isfFileType->currentIndex());
}
