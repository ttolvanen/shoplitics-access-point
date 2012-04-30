#include "action.h"

Action::Action()
{
    m_done     = false;
    m_running  = false;
    m_local    = false;
    m_type     = InvalidType;
}

Action::Action(bool local, quint64 apID, const QString &actionID, const QString &targetID, ActionType actionType)
{
    m_local    = local;
    m_apID     = apID;
    m_actionID = actionID;
    m_targetID = targetID;
    m_type     = actionType;
    m_done     = false;
    m_running  = false;
}

Action::Action(const QMap<QString, QVariant> &action)
{
    m_apID     = action["AccessPoint"].toULongLong();
    m_actionID = action["ActionID"].toString();
    m_targetID = action["TargetDeviceID"].toString();
    m_type     = (ActionType)action["ActionType"].toInt();
    m_done     = false;
    m_running  = false;
    m_local    = false;
}

void Action::displayDeviceResult(bool status)
{
    m_display->disconnectCallbacks(this);
    m_running = false;
    if(status)
    {
        m_state--;
        this->run();
    }
}

ImageUploadAction::ImageUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_height          = action["Height"].toUInt();
    m_width           = action["Width"].toUInt();
    m_depth           = action["PixelDepth"].toUInt();
    m_imageIndex      = action["ImageNumber"].toUInt();

    if(action["Compression"].toInt())
    {
        /// Already compressed
        m_imageData = QByteArray::fromBase64(action["Image"].toByteArray());
    }
    else
    {
        m_imageData = QByteArray::fromBase64(action["Image"].toByteArray());
//        QImage image((uchar*)m_imageData.data(), m_width, m_height, 128, QImage::Format_Mono);
//        image.save("downloaded.bmp");
//        QFile image("data");
//        image.open(QFile::WriteOnly | QFile::Truncate);
//        image.write(m_imageData);
//        image.flush();
//        image.close();
        QImage image = QImage::fromData(m_imageData).mirrored(true, false);
        m_imageData.clear();
//        qDebug() << "Width:" << image.width() << "Height:" << image.height() << "bytesPerLine:" << image.bytesPerLine();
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
    m_state           = 1;
}


void ImageUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(1000);
        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageIndex, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << "ERROR! Action in wrong state";
        break;
    }
}

ImageChangeAction::ImageChangeAction(const QMap<QString, QVariant> &action) : ImageUploadAction(action)
{
//    if(action["Compression"].toBool())
//    {
//        /// Already compressed
//        m_imageData = QByteArray::fromBase64(action["ISFBData"].toByteArray());
//    }
//    else
//    {
//        m_imageData = QByteArray::fromBase64(action["ISFBData"].toByteArray());
//        /// @note Is it ok to do this compression here in the constructor or should it be done later elsewhere?
//        /// @todo Check return value!
//        DataCompressor::compressData(0x02, m_imageData);
//    }
//    m_height = action["Height"].toUInt();
//    m_widht = action["Width"].toUInt();
//    m_depth = action["PixelDepth"].toUInt();
    m_imageIndex = 0;
    m_state = 2;
//    m_compressionType = Client::LZ77;
}



void ImageChangeAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 2:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(1000);
        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageIndex, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
        m_running = true;
        break;

        /// @todo Use "show screen" instead of "show image"
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(150);
        m_display->showImage(m_targetID.toULongLong(NULL, 16), false, m_imageIndex);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << "ERROR! Action in wrong state";
        break;
    }
}


FontUploadAction::FontUploadAction(const QMap<QString, QVariant> &action) : Action(action)
{
    m_fontIndex        = action["FontNumber"].toUInt();
    m_fontCount        = action["FontCount"].toUInt();
    m_fontWidth        = action["FontWidth"].toUInt();
    m_fontHeight       = action["FontHeight"].toUInt();
    m_asciiIndexOffset = action["ASCIIIndexOffset"].toUInt();
    m_fontData         = action["FontData"].toUInt();
    m_state = 1;
}

void FontUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(1000);
        m_display->uploadFont(m_targetID.toULongLong(NULL, 16), false, m_fontIndex, m_fontCount, m_fontWidth, m_fontHeight, m_asciiIndexOffset, m_fontData);
//        m_display->uploadImage(m_targetID.toULongLong(NULL, 16), false, m_imageIndex, m_width, m_height, m_depth, (uchar)m_compressionType, m_imageData);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << "ERROR! Action in wrong state";
        break;
    }
}

TextPlaceholderUploadAction::TextPlaceholderUploadAction(const QMap<QString, QVariant> &action)
{
    m_textPHIndex   = action["PlaceholderNumber"].toUInt();
    m_x             = action["XCoordinate"].toUInt();
    m_y             = action["YCoordinate"].toUInt();
    m_orientation   = action["Orientation"].toUInt();
    m_fontIndex     = action["FontNumber"].toUInt();
    m_maxTextLength = action["MaxTextLength"].toUInt();

    m_state = 1;
}

void TextPlaceholderUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(1000);
        m_display->uploadTextPlaceholder(m_targetID.toULongLong(NULL, 16), false, m_textPHIndex, m_x, m_y, m_orientation, m_fontIndex, m_maxTextLength);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << "ERROR! Action in wrong state";
        break;
    }
}

ImagePlaceholderUploadAction::ImagePlaceholderUploadAction(const QMap<QString, QVariant> &action)
{

    m_state = 1;
}

void ImagePlaceholderUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(1000);
        m_display->uploadImagePlaceholder(m_targetID.toULongLong(NULL, 16), false, m_imagePHIndex, m_x, m_y, m_width, m_height, m_orientation);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << "ERROR! Action in wrong state";
        break;
    }
}

TextUploadAction::TextUploadAction(const QMap<QString, QVariant> &action)
{

    m_state = 1;
}

void TextUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(1000);
        m_display->uploadText(m_targetID.toULongLong(NULL, 16), false, m_textIndex, m_textData);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << "ERROR! Action in wrong state";
        break;
    }
}

LayoutUploadAction::LayoutUploadAction(const QMap<QString, QVariant> &action)
{

    m_state = 1;
}

void LayoutUploadAction::run()
{
    if(m_running) return;
    switch(m_state)
    {
        case 1:
        m_display->connectCallbacks(this);
        m_comm->setClientResponseTimeout(1000);
        m_display->uploadLayout(m_targetID.toULongLong(NULL, 16), false, m_layoutIndex, m_placeholders);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << "ERROR! Action in wrong state";
        break;
    }
}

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
        m_comm->setClientResponseTimeout(150);
        m_comm->write(m_targetID.toULongLong(NULL, 16), m_fileID, ALP::ISFB, 0, m_fileData, false);
        m_running = true;
        break;

        case 0:
        /// Action done, inform Tag object
        Action::run();
        break;

        default:
        qDebug() << "ERROR! Action in wrong state";
        break;
    }
}
