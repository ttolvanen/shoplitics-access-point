#include "isfbaction.h"

IsfbAction::IsfbAction(const QMap<QString, QVariant> &actionData)
{
    m_isfbActionType = actionData.value("ReadWrite").toInt();
    m_data           = QByteArray::fromBase64(actionData.value("Payload").toString().toAscii());
    m_fileId         = actionData.value("FileId").toUInt();
}

QVariantMap IsfbAction::toMap() const
{
    QVariantMap map = ClientAction::toMap();
    map.insert("ReadWrite", m_isfbActionType);
    map.insert("FileId", m_fileId);
    map.insert("Payload", m_data.toBase64());
    return map;
}

void IsfbAction::error(Client::ErrorCode errorCode)
{
    
}

void IsfbAction::readResult(QString tagId, quint8 rssi, quint8 fileId, quint8 offset, QByteArray data)
{
    Q_UNUSED(offset);   ///< We always read the whole file. (Should we then check if offset == 0?)

    /// Check tagId
    if(tagId == m_targetId && fileId == m_fileId)
    {
        m_actionTimer->stop();

        QObject::disconnect(m_comm, SIGNAL(readResult(QString,quint8,quint8,quint8,QByteArray)), this, SLOT(readResult(QString,quint8,quint8,quint8,QByteArray)));
        QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(error(Client::ErrorCode)));

        /// Forward data
        emit readResult(fileId, data);

        //m_waitingForResponse = false;
        //m_running = false;

        phaseDone();
    }
    else
    {
        /// Wrong tag or file
    }
}

void IsfbAction::writeResult(QString tagId, quint8 rssi, quint8 fileId, ALP::FileError errorValue)
{
    /// @todo Do something with the RSSI value
    Q_UNUSED(rssi);
    if(tagID == m_targetID && fileId == m_fileId)
    {
        m_actionTimer.stop();
        //m_waitingForResponse = false;
        //resetRadioFailCounter();
        QObject::disconnect(m_comm, SIGNAL(writeResult(qulonglong,uchar,uchar,int)), this, SLOT(basicCommunicationWriteResult(qulonglong,uchar,uchar,int)));
        QObject::disconnect(m_comm, SIGNAL(error(Client::ErrorCode)), this, SLOT(basicCommunicationError(Client::ErrorCode)));

        if((ALP::FileError)errorValue == ALP::FileError_NoError)
        {
            /// Write OK, change state
            this->stateDone();
        }
        else
        {
            if(incrementFailCounter("Failed to write data to tag" + QString::number(tagID, 16) + " file 0x" + QString::number(fileId, 16)))
            {
                /// Try again
                this->run();
            }
        }
    }
    else
    {
        /// Wrong tag or file!
    }
}

void IsfbAction::run();

