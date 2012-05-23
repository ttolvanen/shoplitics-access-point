#include "action.h"

Action::Action()
{
    m_done      = false;
    m_running   = false;
    m_local     = false;
    m_type      = InvalidType;
    m_broadcast = false;
}

Action::Action(bool local, quint64 apID, const QString &actionID, const QString &targetID, ActionType actionType)
{
    m_local     = local;
    m_apID      = apID;
    m_actionID  = actionID;
    m_targetID  = targetID;
    m_type      = actionType;
    m_done      = false;
    m_running   = false;
    m_broadcast = false;
}

Action::Action(const QMap<QString, QVariant> &action)
{
    m_apID      = action.value("AccessPoint").toULongLong();
    m_actionID  = action.value("ActionID").toString();
    m_targetID  = action.value("TargetDeviceID").toString();
    m_type      = (ActionType)action.value("ActionType").toInt();
    m_done      = false;
    m_running   = false;
    m_local     = false;
    m_broadcast = false;
}


//void Action::displayDeviceResult(bool status)
//{
//    m_display->disconnectCallbacks(this);
//    m_running = false;
//    if(status)
//    {
//        m_state--;
//        this->run();
//    }
//}

//void Action::basicCommunicationMessageSent(bool status)
//{
//    m_comm->disconnectCallbacks(this);
//    m_running = false;
//    if(status)
//    {
//        m_state--;
//        this->run();
//    }
//}

ImageChangeAction::ImageChangeAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_height      = action.value("Height").toUInt();
    m_width       = action.value("Width").toUInt();
    m_depth       = action.value("PixelDepth").toUInt();
    m_imageNumber = 0;

    if(action.value("Compression").toInt())
    {
        /// Already compressed
        m_imageData = QByteArray::fromBase64(action.value("Image").toByteArray());
    }
    else
    {
        m_imageData = QByteArray::fromBase64(action.value("Image").toByteArray());
//        QImage image((uchar*)m_imageData.data(), m_width, m_height, 128, QImage::Format_Mono);
//        image.save("downloaded.bmp");
//        QFile image("data");
//        image.open(QFile::WriteOnly | QFile::Truncate);
//        image.write(m_imageData);
//        image.flush();
//        image.close();
        QImage image = QImage::fromData(m_imageData).mirrored(true, false);
        m_imageData.clear();
        /// Remove possible extra 0-bytes from end of each line
        if((image.bytesPerLine() - (image.width() / 8)) > 0)
        {
            /// Allocate memory for the QByteArray beforehand
            m_imageData.reserve((image.width() / 8) * image.height() + 1);
            for(int i = 0; i < image.height(); i++)
            {
                m_imageData.append((char*)image.scanLine(i), (image.width() / 8));
            }
        }
        else
        {
//    #if QT_VERSION >= 0x040700
//            m_imageData.setRawData((char*)m_image.bits(), m_image.byteCount());
//    #else
            m_imageData.append((char*)image.bits(), image.byteCount());
//    #endif
        }

        /// @note Is it ok to do this compression here in the constructor or should it be done later elsewhere?
        /// @todo Check return value!
        DataCompressor::compressData(0x02, m_imageData);

//        QFile file("data");
//        file.open(QFile::WriteOnly | QFile::Truncate);
//        file.write(m_imageData);
//        file.flush();
//        file.close();
    }
    m_compressionType = Client::LZ77;
    m_state           = 2;
}



void ImageChangeAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 2:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
        m_running = true;
        break;

        /// @todo Use "show screen" instead of "show image"
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(100);
        m_display->showImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

ImageUploadAction::ImageUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    QMap <QString, QVariant> content = action.value("ImageContent").toMap();
    m_height      = content.value("Height").toUInt();
    m_width       = content.value("Width").toUInt();
    m_depth       = content.value("PixelDepth").toUInt();
    m_imageNumber = content.value("ImageNumber").toUInt();

    if(content.value("Compression").toInt())
    {
        /// Already compressed
        m_imageData = QByteArray::fromBase64(content.value("Image").toByteArray());
    }
    else
    {
        m_imageData = QByteArray::fromBase64(content.value("Image").toByteArray());
        QImage image = QImage::fromData(m_imageData).mirrored(true, false);
        m_imageData.clear();
        /// Remove possible extra 0-bytes from end of each line
        if((image.bytesPerLine() - (image.width() / 8)) > 0)
        {
            /// Allocate memory for the QByteArray beforehand
            m_imageData.reserve((image.width() / 8) * image.height() + 1);
            for(int i = 0; i < image.height(); i++)
            {
                m_imageData.append((char*)image.scanLine(i), (image.width() / 8));
            }
        }
        else
        {
            m_imageData.append((char*)image.bits(), image.byteCount());
        }

        /// @todo Check return value!
        DataCompressor::compressData(0x02, m_imageData);
    }
    m_compressionType = Client::LZ77;
    m_state           = 1;
}


void ImageUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(1000);
        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageNumber, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}



FontUploadAction::FontUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    QMap <QString, QVariant> content = action.value("FontContent").toMap();
    m_fontNumber       = content.value("FontNumber").toUInt();
    m_fontCount        = content.value("FontCount").toUInt();
    m_fontWidth        = content.value("FontWidth").toUInt();
    m_fontHeight       = content.value("FontHeight").toUInt();
    m_asciiIndexOffset = content.value("ASCIIIndexOffset").toUInt();
    m_fontData         = QByteArray::fromBase64(content.value("FontData").toByteArray());
    m_state = 1;
}

void FontUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadFont(m_targetID.toULongLong(NULL, 16), false, m_fontNumber, m_fontCount, m_fontWidth, m_fontHeight, m_asciiIndexOffset, m_fontData);
//        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageIndex, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

TextPlaceholderUploadAction::TextPlaceholderUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    QMap <QString, QVariant> content = action.value("TextPlaceholderContent").toMap();
    m_textPHNumber  = content.value("PlaceholderNumber").toUInt();
    m_x             = content.value("XCoordinate").toUInt();
    m_y             = content.value("YCoordinate").toUInt();
    m_orientation   = content.value("Orientation").toUInt();
    m_fontNumber    = content.value("FontNumber").toUInt();
    m_maxTextLength = content.value("MaxTextLength").toUInt();

    m_state = 1;
}

void TextPlaceholderUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadTextPlaceholder(m_targetID.toULongLong(NULL, 16), false, m_textPHNumber, m_x, m_y, m_orientation, m_fontNumber, m_maxTextLength);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

ImagePlaceholderUploadAction::ImagePlaceholderUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    QMap <QString, QVariant> content = action.value("ImagePlaceholderContent").toMap();
    m_imagePHNumber = content.value("PlaceholderNumber").toUInt();
    m_x             = content.value("XCoordinate").toUInt();
    m_y             = content.value("YCoordinate").toUInt();
    m_width         = content.value("Width").toUInt();
    m_height        = content.value("Height").toUInt();
    m_orientation   = content.value("Orientation").toUInt();

    m_state = 1;
}

void ImagePlaceholderUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadImagePlaceholder(m_targetID.toULongLong(NULL, 16), false, m_imagePHNumber, m_x, m_y, m_width, m_height, m_orientation);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

TextUploadAction::TextUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    QMap <QString, QVariant> content = action.value("TextContent").toMap();
    m_textNumber = content.value("TextNumber").toUInt();
    m_textData   = content.value("TextData").toByteArray();
    /// Replace "\n" & "\0" with '\n' & '\0'
    char newline = '\n';
    char term    = '\0';
    int i = m_textData.indexOf('\\');
    while(i != -1)
    {
        switch(m_textData.data()[i+1])
        {
            case 'n':
            /// Remove backslash
            m_textData.remove(i, 1);
            /// Replace character
            m_textData.replace(i, 1, &newline, 1);
            break;

            case '0':
            /// Remove backslash
            m_textData.remove(i, 1);
            /// Replace character
            m_textData.replace(i, 1, &term, 1);
            break;

            default:
            break;
        }

        i = m_textData.indexOf('\\');
    }
    /// Add end 0 to the data
    /// @todo Somehow use the 0 that is already in the QByteArray
    m_textData.append((char)0);


    m_state = 1;
}

void TextUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadText(m_targetID.toULongLong(NULL, 16), false, m_textNumber, m_textData);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

LayoutUploadAction::LayoutUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    QMap <QString, QVariant> content = action.value("LayoutContent").toMap();
    m_layoutNumber = content.value("LayoutNumber").toUInt();
//    m_placeholders = content.value("Placeholders").toByteArray();

    foreach(QVariant placeholder, content.value("Placeholders").toList())
    {
        m_placeholders.append(placeholder.toUInt());
    }

    m_state = 1;
}

void LayoutUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->uploadLayout(m_targetID.toULongLong(NULL, 16), false, m_layoutNumber, m_placeholders);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}


ScreenUploadAction::ScreenUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    QMap <QString, QVariant> content = action.value("ScreenContent").toMap();
    m_screenNumber = content.value("ScreenNumber").toUInt();
    m_layoutNumber = content.value("LayoutNumber").toUInt();
    m_textsUsed    = content.value("TextsUsed").toBool();
    m_textNumber   = content.value("TextNumber").toUInt();

    foreach(QVariant imageNumber, content.value("ImageNumbers").toList())
    {
        m_imageNumbers.append(imageNumber.toUInt());
    }

    m_state = 1;
}

void ScreenUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        if(m_textsUsed)
        {
            m_display->uploadScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber, m_layoutNumber, m_textNumber, m_imageNumbers);
        }
        else
        {
            m_display->uploadScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber, m_layoutNumber, m_imageNumbers);
        }
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

ScreenShowAction::ScreenShowAction(const QMap<QString, QVariant> &action) : Action(action)
{
//    QMap <QString, QVariant> content = action.value("ScreenContent").toMap();
    m_screenNumber = action.value("ShowScreenContent").toMap().value("ScreenNumber").toUInt();

    m_state = 1;
}

void ScreenShowAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(100);
        m_display->showScreen(m_targetID.toULongLong(NULL, 16), false, m_screenNumber);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

ContentUploadAction::ContentUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    /// @note These qjson values are still preliminary!
    QMap <QString, QVariant> content = action.value("ContentUpload").toMap();
    m_pktNum            = content.value("PacketNumber").toUInt();
    m_totalPktNum       = content.value("TotalPacketNumber").toUInt();
    m_contentType       = (Client::ContentDataType)content.value("Type").toInt();
    m_contentNumber     = content.value("ContentNumber").toUInt();
    m_contentSerialNum  = content.value("SerialNumber").toUInt();
    m_contentData       = QByteArray::fromBase64(content.value("Payload").toByteArray());

    m_state = 1;
}

void ContentUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        {
            m_comm->connectCallbacks(this);
            m_comm->setClientResponseTimeout(100);
            /// Construct a proper Upload Data Shell command QByteArray from the Action parameters
            QByteArray tempData;
            tempData.reserve(m_contentData.length() + 9);   /// Does this help at all?
            tempData.append((char)m_contentData.length());
            tempData.append(*((quint8*)(&m_pktNum)+1));
            tempData.append(*(quint8*)&m_pktNum);
            tempData.append(*((quint8*)(&m_totalPktNum)+1));
            tempData.append(*(quint8*)&m_totalPktNum);
            tempData.append((char)m_contentType);
            tempData.append((char)m_contentNumber);
            tempData.append(*((quint8*)(&m_contentSerialNum)+1));
            tempData.append(*(quint8*)&m_contentSerialNum);
            tempData.append(m_contentData);
            /// Bypass the DisplayDevice interface and use the BasicCommunication interface straigth
            if(m_broadcast)
            {
                m_comm->setFlags(0x00);
                m_comm->setFlagMask(0x00);
                m_comm->broadcastFastShellCommand((uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, false, true);
            }
            else
            {
                m_comm->setFlags(0x80);
                m_comm->setFlagMask(0x80);
                m_comm->unicastFastShellCommand(m_targetID.toULongLong(NULL, 16), (uchar)Client::UploadDataPort, (uchar)Client::UploadDataPort, tempData, false, true);
            }
            m_running = true;
        }
        break;

        case 0:
        /// Action done, inform parent object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

ContentDeleteAction::ContentDeleteAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_contentType = (Client::ContentDataType)action.value("DeleteContent").toMap().value("TargetType").toUInt();
    m_dataNumber  = action.value("DeleteContent").toMap().value("TargetNumber").toUInt();

    m_state = 1;
}

void ContentDeleteAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_display->deleteContent(m_targetID.toULongLong(NULL, 16), false, m_contentType, m_dataNumber);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}

GetContentAction::GetContentAction(const QMap<QString, QVariant> &action);

signals:
void newContent(QVariant data);

public slots:
virtual void run(){}

void backendNewContentCallback(QVariant data);


ISFBWriteAction::ISFBWriteAction(bool local, const QString &targetID, ActionType actionType, quint8 fileID, const QByteArray &data, quint64 apID, const QString &actionID)
    : Action(local, apID, actionID, targetID, actionType)
{
    m_fileID   = fileID;
    m_fileData = data;
    m_state    = 1;
}

ISFBWriteAction::ISFBWriteAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_fileID   = action["ISFBNumber"].toUInt();
    m_fileData = QByteArray::fromBase64(action["ISFBData"].toByteArray());
    m_state    = 1;
}

void ISFBWriteAction::writeResult(qulonglong tagID, uchar rssi, uchar fileID, int errorValue)
{
    /// @todo Do something with the RSSI value
    m_comm->disconnectCallbacks(this);
    m_running = false;
    if(tagID == m_targetID.toULongLong(NULL, 16) && fileID == m_fileID)
    {
        if((ALP::FileError)errorValue == ALP::FileError_NoError)
        {
            m_state--;
            this->run();
        }
    }
}

void ISFBWriteAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_comm->connectCallbacks(this);
        m_comm->setFlags(0x80);
        m_comm->setFlagMask(0x80);
        m_comm->setClientResponseTimeout(100);
        m_comm->write(m_targetID.toULongLong(NULL, 16), m_fileID, ALP::ISFB, 0, m_fileData, false);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! Action in wrong state";
        break;
    }
}
