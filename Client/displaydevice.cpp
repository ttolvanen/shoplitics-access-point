#include "displaydevice.h"

#define MAX_PAYLOAD_SIZE 150

DisplayDevice::DisplayDevice(QObject *parent) :
    QObject(parent)
{
}

void DisplayDevice::showScreen(qulonglong tagID, bool flood, uchar index)
{
    DisplayJob job(tagID, Client::ShowScreenPort, Client::ShowScreenPort, DisplayJob::ScreenType, flood);
    job.m_shellDataList.append(QByteArray(1, index));
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::showLayout(qulonglong tagID, bool flood, uchar index)
{
    DisplayJob job(tagID, Client::ShowLayoutPort, Client::ShowLayoutPort, DisplayJob::LayoutType, flood);
    job.m_shellDataList.append(QByteArray(1, index));
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}


void DisplayDevice::showImage(qulonglong tagID, bool flood, uchar index)
{
    DisplayJob job(tagID, Client::ShowImagePort, Client::ShowImagePort, DisplayJob::ImageType, flood);
    job.m_shellDataList.append(QByteArray(1, index));
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::showText(qulonglong tagID, bool flood, uchar index)
{
    DisplayJob job(tagID, Client::ShowTextPort, Client::ShowTextPort, DisplayJob::TextType, flood);
    job.m_shellDataList.append(QByteArray(1, index));
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::uploadScreen(qulonglong tagID, bool flood, uchar index, uchar layoutIndex, bool textUsed,
                                 uchar textIndex, QByteArray imageIndexes)
{
    /// Store image index count
    quint8 iIndexCount = imageIndexes.length();
    /// Use the imageIndexes byte array as a temporary container for shell command data and add other data to it
    /// Text index
    imageIndexes.prepend(textIndex);
    /// Image index count
    imageIndexes.prepend(iIndexCount);
//    /// Text index count
//    imageIndexes.prepend(textIndexes.length());
    /// Text used boolean
    if(textUsed) imageIndexes.prepend((char)1);
    else         imageIndexes.prepend((char)0);
    /// Layout index
    imageIndexes.prepend(layoutIndex);

    uploadData(tagID, flood, index, imageIndexes, DisplayJob::ScreenType);
}

/// Old version
void DisplayDevice::uploadImage(qulonglong tagID, bool flood, uchar index, ushort width, ushort height,
                                uchar depth, uchar compression, QByteArray imageData)
{
    /// Add header bytes to the payload data
    /// Compression
    imageData.prepend((char)compression);
    /// Depth
    imageData.prepend((char)depth);
    /// Height
    imageData.prepend(*(quint8*)&height);
    imageData.prepend(*((quint8*)(&height)+1));
    /// Width
    imageData.prepend(*(quint8*)&width);
    imageData.prepend(*((quint8*)(&width)+1));
    /// Size
    quint32 size = imageData.size();
    imageData.prepend(*(quint8*)&size);
    imageData.prepend(*((quint8*)(&size)+1));
    imageData.prepend(*((quint8*)(&size)+2));
    imageData.prepend(*((quint8*)(&size)+3));

    uploadData(tagID, flood, index, imageData, DisplayJob::ImageType);
}
/// New version
//void DisplayDevice::uploadImage(qulonglong tagID, bool flood, uchar index, ushort width, ushort height, uchar depth,
//                 uchar compression, uchar phIndex, QByteArray imageData)
//{
//    /// Add header bytes to the payload data
//    /// Placeholder index
//    imageData.prepend((char)phIndex);
//    /// Compression
//    imageData.prepend((char)compression);
//    /// Depth
//    imageData.prepend((char)depth);
//    /// Height
//    imageData.prepend(*(quint8*)&height);
//    imageData.prepend(*((quint8*)(&height)+1));
//    /// Width
//    imageData.prepend(*(quint8*)&width);
//    imageData.prepend(*((quint8*)(&width)+1));
//    /// Size
//    quint32 size = imageData.size();
//    imageData.prepend(*(quint8*)&size);
//    imageData.prepend(*((quint8*)(&size)+1));
//    imageData.prepend(*((quint8*)(&size)+2));
//    imageData.prepend(*((quint8*)(&size)+3));

//    uploadData(tagID, flood, index, imageData, DisplayJob::ImageType);
//}

/// Old version
void DisplayDevice::uploadText(qulonglong tagID, bool flood, uchar index, QByteArray textData)
{
    quint32 size = textData.size() + 4;
    textData.prepend(*(quint8*)&size);
    textData.prepend(*((quint8*)(&size)+1));
    textData.prepend(*((quint8*)(&size)+2));
    textData.prepend(*((quint8*)(&size)+3));
    uploadData(tagID, flood, index, textData, DisplayJob::TextType);
}

/** New version(s) **/
//void DisplayDevice::uploadText(qulonglong tagID, bool flood, uchar index, uchar phIndex, QByteArray textData)
//{
//    quint32 size = textData.size() + 4 + 1 + 1;
//    textData.prepend(phIndex);
//    textData.prepend(*(quint8*)&size);
//    textData.prepend(*((quint8*)(&size)+1));
//    textData.prepend(*((quint8*)(&size)+2));
//    textData.prepend(*((quint8*)(&size)+3));
//    textData.append((char)0);   /// String terminator
//    uploadData(tagID, flood, index, textData, DisplayJob::TextType);
//}

//void DisplayDevice::uploadTexts(qulonglong tagID, bool flood, uchar index, QByteArray textData)
//{
//    /// textData byte array (should) already contains the placeholder indexes and string terminators
//    quint32 size = textData.size() + 4;
//    textData.prepend(*(quint8*)&size);
//    textData.prepend(*((quint8*)(&size)+1));
//    textData.prepend(*((quint8*)(&size)+2));
//    textData.prepend(*((quint8*)(&size)+3));
//    uploadData(tagID, flood, index, textData, DisplayJob::TextType);
//}
/** New version(s) **/

void DisplayDevice::uploadFont(qulonglong tagID, bool flood, uchar index, uchar fontCount, uchar fontWidth, uchar fontHeight,
                uchar asciiIndexOffset, QByteArray fontData)
{
    fontData.prepend((char)asciiIndexOffset);
    fontData.prepend((char)fontHeight);
    fontData.prepend((char)fontWidth);
    fontData.prepend((char)fontCount);

    /// Calculate file size
    quint32 fileSize = fontData.size() + 4;
    fontData.prepend(*(quint8*)&fileSize);
    fontData.prepend(*((quint8*)(&fileSize)+1));
    fontData.prepend(*((quint8*)(&fileSize)+2));
    fontData.prepend(*((quint8*)(&fileSize)+3));

    uploadData(tagID, flood, index, fontData, DisplayJob::FontType);
}

void DisplayDevice::uploadCompression(qulonglong tagID, bool flood, uchar index, QByteArray compressionData)
{
    uploadData(tagID, flood, index, compressionData, DisplayJob::CompressionType);
}

void DisplayDevice::uploadLayout(qulonglong tagID, bool flood, uchar index, QByteArray placeholders)
{
    /// Max placeholder count per layout is 25, remove possible extra placeholders
    if(placeholders.size() > 25) placeholders.chop(placeholders.size() - 25);
    placeholders.prepend((char)placeholders.size());
    uploadData(tagID, flood, index, placeholders, DisplayJob::LayoutType);
}

void DisplayDevice::uploadImagePlaceholder(qulonglong tagID, bool flood, uchar index, ushort x, ushort y, ushort width,
                                           ushort height, uchar orientation/*, uchar imageNo*/)
{
    QByteArray temp;
    /// File size
    temp.append((char)10);

    temp.append(*((quint8*)(&x)+1));
    temp.append(*(quint8*)&x);

    temp.append(*((quint8*)(&y)+1));
    temp.append(*(quint8*)&y);

    temp.append(*((quint8*)(&width)+1));
    temp.append(*(quint8*)&width);

    temp.append(*((quint8*)(&height)+1));
    temp.append(*(quint8*)&height);

    temp.append((char)orientation);
//    temp.append((char)imageNo);

    uploadData(tagID, flood, index, temp, DisplayJob::ImagePHType);
}

void DisplayDevice::uploadTextPlaceholder(qulonglong tagID, bool flood, uchar index, ushort x, ushort y, uchar orientation,
                                          uchar fontNo, ushort maxLength/*, uchar textNo*/)
{
    QByteArray temp;
    /// File size
    temp.append((char)9);

    temp.append(*((quint8*)(&x)+1));
    temp.append(*(quint8*)&x);

    temp.append(*((quint8*)(&y)+1));
    temp.append(*(quint8*)&y);

    temp.append((char)orientation);
    temp.append((char)fontNo);

    temp.append(*((quint8*)(&maxLength)+1));
    temp.append(*(quint8*)&maxLength);

//    temp.append((char)textNo);

    uploadData(tagID, flood, index, temp, DisplayJob::TextPHType);
}

void DisplayDevice::uploadData(quint64 tagID, bool flood, quint8 index, QByteArray payloadData, DisplayJob::DataType dataType)
{
    /// Create new display job
    DisplayJob job(tagID, Client::UploadDataPort, Client::UploadDataPort, dataType, flood);

    QByteArray shellData;

    /// Calculate the total packet amount
    quint16 totalPkts = (payloadData.size() / MAX_PAYLOAD_SIZE) + ((payloadData.size() % MAX_PAYLOAD_SIZE) > 0);

    for(quint16 i = 0; i < totalPkts; i++)
    {
        /// Payload length
        if(i < (totalPkts - 1)) shellData.append(MAX_PAYLOAD_SIZE);
        else              shellData.append(payloadData.size() % MAX_PAYLOAD_SIZE);
        /// Packet number
        shellData.append(*((quint8*)(&i)+1));
        shellData.append(*(quint8*)&i);
        /// Total packet amount
        shellData.append(*((quint8*)(&totalPkts)+1));
        shellData.append(*(quint8*)&totalPkts);
        /// Data Type
        shellData.append((char)dataType);
        /// Index/Header
        shellData.append(index);
        /// Payload
        shellData.append(&payloadData.data()[MAX_PAYLOAD_SIZE*(i)],
                         (i < (totalPkts - 1) ? MAX_PAYLOAD_SIZE : (payloadData.count() % MAX_PAYLOAD_SIZE)) );

        job.m_shellDataList.append(shellData);
        shellData.clear();
    }

    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::deleteImage(qulonglong tagID, bool flood, quint8 index)
{
    DisplayJob job(tagID, Client::DeleteDataPort, Client::DeleteDataPort, DisplayJob::ImageType, flood);
    QByteArray temp;
    temp.append((char)DisplayJob::ImageType);
    temp.append(index);
    job.m_shellDataList.append(temp);
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::deleteText(qulonglong tagID, bool flood, uchar index)
{
    DisplayJob job(tagID, Client::DeleteDataPort, Client::DeleteDataPort, DisplayJob::TextType, flood);
    QByteArray temp;
    temp.append((char)DisplayJob::TextType);
    temp.append(index);
    job.m_shellDataList.append(temp);
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::deleteCompression(qulonglong tagID, bool flood, uchar index)
{
    DisplayJob job(tagID, Client::DeleteDataPort, Client::DeleteDataPort, DisplayJob::CompressionType, flood);
    QByteArray temp;
    temp.append((char)DisplayJob::CompressionType);
    temp.append(index);
    job.m_shellDataList.append(temp);
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::deleteLayout(qulonglong tagID, bool flood, uchar index)
{
    DisplayJob job(tagID, Client::DeleteDataPort, Client::DeleteDataPort, DisplayJob::LayoutType, flood);
    QByteArray temp;
    temp.append((char)DisplayJob::LayoutType);
    temp.append(index);
    job.m_shellDataList.append(temp);
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::deleteImagePlaceholder(qulonglong tagID, bool flood, uchar index)
{
    DisplayJob job(tagID, Client::DeleteDataPort, Client::DeleteDataPort, DisplayJob::ImagePHType, flood);
    QByteArray temp;
    temp.append((char)DisplayJob::ImagePHType);
    temp.append(index);
    job.m_shellDataList.append(temp);
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::deleteTextPlaceholder(qulonglong tagID, bool flood, uchar index)
{
    DisplayJob job(tagID, Client::DeleteDataPort, Client::DeleteDataPort, DisplayJob::TextPHType, flood);
    QByteArray temp;
    temp.append((char)DisplayJob::TextPHType);
    temp.append(index);
    job.m_shellDataList.append(temp);
    /// Append job to Queue
    m_jobs.append(job);
    /// If there is no other jobs before this, send the first message. Otherwise just return
    if(m_jobs.size() == 1)
    {
        /// send the first message
        sendMessage(job);
    }
}

void DisplayDevice::shellCommandResult(qulonglong tagID, uchar rssi, uchar sourcePort, uchar destinationPort, const QByteArray& data)
{
    /// Check if there are any jobs in queue
    if(!m_jobs.isEmpty())
    {
        /// Check response
        switch((Client::ShellCommandPort)destinationPort)
        {
            case Client::ErrorPort:
            {
                /// Call the error callback with RadioError -error code
                /// @todo get "real" radio error code(?) from the shell command payload
                this->error(Client::RadioError);
            }
            break;

            case Client::ErrorPacketMissingPort:
            {
                /// Get the number of the missing packet
                quint16 packetNum = qFromBigEndian<quint16>((uchar*)&data.data()[2]);
                m_jobs.first().m_currentMessageIndex = packetNum;
                /// Resend packet
                sendMessage(m_jobs.first());
            }
            break;

            default:
            /// Check if this is a response to the message we sent last
            if(tagID != m_jobs.first().m_tagID)
            {
                qDebug() << "Error. Received shell command response is not a response to the sent message! Wrong tag ID. Expected ID:"
                         << m_jobs.first().m_tagID << " Received ID:" << tagID;
                /// @todo Should we send this message data to the Controller anyway?
                break;
            }
            if(/*destinationPort == m_jobs.first().m_sourcePort && */sourcePort == m_jobs.first().m_destinationPort)
            {
                /// Clear the timeout variable
                m_jobs.first().m_tries = 0;
                m_jobs.first().m_currentMessageIndex++;

            }
            else
            {
                qDebug() << "Error. Received shell command response is not a response to the sent message! Received message source port: "
                            + QString::number(sourcePort, 16) + " & destination port: " + QString::number(destinationPort, 16);
                emit logEvent("DisplayDevice: Error. Received shell command response is not a response to the sent message! Received message source port: "
                              + QString::number(sourcePort, 16) + " & destination port: " + QString::number(destinationPort, 16));
            }

            /// Check if all messages have been sent
            if(m_jobs.first().m_currentMessageIndex < m_jobs.first().m_shellDataList.size())
            {
                /// More messages in the queue, send the next one
                sendMessage(m_jobs.first());
            }
            else
            {
                /// Job done, remove it from the queue
                m_jobs.dequeue();
                /// emit response signal
                /// @todo send the RSSI value as well!
                emit result(true);
                emit logEvent("DisplayDevice: Job successfully done");
                /// If there are more jobs in the queue start the next one
                if(!m_jobs.isEmpty())
                {
                    sendMessage(m_jobs.first());
                }
            }
            break;
        }
    }
}

bool DisplayDevice::sendMessage(const DisplayJob& job)
{
    /// use the job's flood variable only with the first radio message
    bool flood;
    if(job.m_currentMessageIndex == 0)
    {
        flood = job.m_flood;
    }
    else
    {
        flood = false;
    }
    /// Use method B for sending image data (should be used for all other data uploads as well?) (or even all shell commands?)
    if(job.m_destinationPort == Client::UploadDataPort/* && job.m_dataType == DisplayJob::ImageType*/)
    {
        emit uploadData(this, job.m_tagID, (quint8)job.m_sourcePort, (quint8)job.m_destinationPort,
                        job.m_shellDataList[job.m_currentMessageIndex], flood);
    }
    else
    {
        emit sendShellCommand(this, job.m_tagID, (quint8)job.m_sourcePort, (quint8)job.m_destinationPort,
                              job.m_shellDataList[job.m_currentMessageIndex], flood);
    }
    return true;
}

void DisplayDevice::error(Client::ErrorCode errorCode)
{
    /// Check the error type
    if(errorCode == Client::Timeout || errorCode == Client::MessageParseError)
    {
        /// Check if there is a pending job (there always should be?)
        if(!m_jobs.isEmpty())
        {
            emit logEvent("DisplayDevice: Error. Communication timed out, retrying.");
            /// Check if we have tried enough times
            if(m_jobs.first().m_tries++ >= 0/*40*/)
            {
                /// If we have, then remove the job
                m_jobs.dequeue();
                /// Log event
                emit logEvent("DisplayDevice: Error. Communication timed out 5 times, aborting job.");
                /// emit response signal
                emit result(false);
            }
        }
        /// If there are still jobs in the queue start the next one
        if(!m_jobs.isEmpty())  sendMessage(m_jobs.first());
    }
    /// @todo What do we do in other error situations? O_o
}
