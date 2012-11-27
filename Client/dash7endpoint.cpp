#include "dash7endpoint.h"

DASH7Endpoint::DASH7Endpoint(QObject *parent) :
    QObject(parent)
{
}

void DASH7Endpoint::VID(const quint64 uid, const bool flood) /*const*/
{
    emit read(this, uid, 0, ALP::ISFB, 0, 2, 0, ALP::ISFB, 0, flood);
}

void DASH7Endpoint::setVID(const quint64 uid, const bool flood, const quint16 newVID)
{
    QByteArray temp;
    temp.append(*((quint8*)(&newVID)+1));
    temp.append(*(quint8*)&newVID);
    emit write(this, uid, 0, ALP::ISFB, 0, temp, flood);
}

void DASH7Endpoint::UID(const quint64 uid, const bool flood)/*const*/
{
    emit read(this, uid, 1, ALP::ISFB, 0, 8, 0, ALP::ISFB, 0, flood);
}

void DASH7Endpoint::setUID(const quint64 uid, const bool flood, const quint64 newUID)
{
    QByteArray temp;
    temp.append(*((quint8*)(&newUID)+7));
    temp.append(*((quint8*)(&newUID)+6));
    temp.append(*((quint8*)(&newUID)+5));
    temp.append(*((quint8*)(&newUID)+4));
    temp.append(*((quint8*)(&newUID)+3));
    temp.append(*((quint8*)(&newUID)+2));
    temp.append(*((quint8*)(&newUID)+1));
    temp.append(*(quint8*)&newUID);
    emit write(this, uid, 0, ALP::ISFB, 0, temp, flood);
}

void DASH7Endpoint::writeMirrorToFlash(const quint64 uid, const bool flood)
{
    emit sendFastShellCommand(this, uid, Client::StoreMirrorPort, Client::StoreMirrorPort, QByteArray(), flood, true);
}

void DASH7Endpoint::endPacket(const quint64 uid, const bool flood)
{
    emit sendShellCommand(this, uid, Client::EndPacketPort, Client::EndPacketPort, QByteArray(), flood, false);
}

void DASH7Endpoint::readResult(qulonglong /*tagID*/, uchar /*rssi*/, uchar /*fileID*/, uchar /*offset*/, const QByteArray& /*data*/)
{

}

void DASH7Endpoint::writeResult(qulonglong /*uid*/, uchar /*rssi*/, uchar /*id*/, int /*errorValue*/)
{

}

void DASH7Endpoint::shellCommandResult(qulonglong uid, uchar rssi, uchar sourcePort, uchar destinationPort, const QByteArray &data)
{
    Q_UNUSED(destinationPort);
    /// @todo Check if this is a response to the message we sent last
//    if(sourcePort == m_jobs.first().m_destinationPort)
    emit shellCommandResult(uid, rssi, sourcePort, true, data);
}

void DASH7Endpoint::error(Client::ErrorCode)
{
    emit error();
}
