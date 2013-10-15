#include "dash7server.h"

#define TIMEOUT 10

DASH7Server::DASH7Server(QObject *parent) :
    QObject(parent)
{
    m_responseMsg       = new MPipeMessage(0, ALP::DirID_Null, ALP::DirCMD_ACK, false);
//    m_responseSemaphore = new QSemaphore();
    m_responseMutex     = new QMutex();
    m_responseMutex->lock();    /// Default state for this mutex is locked
}

DASH7Server::~DASH7Server()
{
    delete m_responseMsg;
//    delete m_responseSemaphore;
    m_responseMutex->unlock();
    delete m_responseMutex;
}

bool DASH7Server::readData(quint8 fileID, quint16 offset, quint16 length, QByteArray &data) const
{
    bool reserved = false;
    emit reserveMPipe(this, 1000, reserved);
    if(reserved)
    {
        int timeout = 0;
        MPipe_FileSystem_ReadData msg(ALP::ISFB, true);
        msg.appendPayloadData(fileID, offset, length);
        emit sendMessage(this, msg);
//        while(!m_responseSemaphore->tryAcquire(1, 0))
        while(!m_responseMutex->tryLock(0))
        {
            if(timeout++ > 100)
            {
                return false;
            }
            Client::SleeperThread::msleep(1);
            /// Go to event loop so a response can be received
            QCoreApplication::processEvents(QEventLoop::AllEvents, TIMEOUT);
        }

        /// Parse response data
        if((m_responseMsg->directiveCmd() & 0x0F) == ALP::DirCMD_ReturnFileData)
        {
            quint8 tempFileID;
            quint16 tempOffset;
            if(static_cast<MPipe_FileSystem_ReturnData *>(m_responseMsg)->popPayloadData(tempFileID, tempOffset, data))
            {
                /// Check fileID, offset & data length (if length != 0)
                if(length > 0)
                {
                    return (tempFileID == fileID && tempOffset == offset && data.length() == length);
                }
                else
                {
                    /// If the given length is 0 then the whole file is (tried) to read
                    return (tempFileID == fileID && tempOffset == offset);
                }
            }
        }
        else if((m_responseMsg->directiveCmd() & 0x0F) == ALP::DirCMD_FileError) /// Error situation
        {
            quint8 tempFileID;
            ALP::FileError errorCode;
            if(static_cast<MPipe_FileSystem_Error *>(m_responseMsg)->popPayloadData(tempFileID, errorCode))
            {
                /// @todo Should return the error code somehow
            }
            return false;
        }
        else
        {
            /// Some other filesystem message received, send it to the Controller(?)
            emit messageToController(*m_responseMsg);
        }
    }
    return false;
}

bool DASH7Server::writeData(quint8 fileID, quint16 offset, QByteArray &data) const
{
    bool reserved = false;
    emit reserveMPipe(this, 1000, reserved);
    if(reserved)
    {
        MPipe_FileSystem_WriteData msg(ALP::ISFB, true);
        int timeout = 0;
        msg.appendPayloadData(fileID, offset, data);
        emit sendMessage(this, msg);
//        while(!m_responseSemaphore->tryAcquire(1, 0))
        while(!m_responseMutex->tryLock(0))
        {
            if(timeout++ > 100)
            {
                return false;
            }
            Client::SleeperThread::msleep(1);
            /// Go to event loop so a response can be received
            QCoreApplication::processEvents(QEventLoop::AllEvents, TIMEOUT);

        }
        /// Parse response data
        if((m_responseMsg->directiveCmd() & 0x0F) == ALP::DirCMD_FileError)
        {
            quint8 tempFileID;
            ALP::FileError errorCode;
            if(static_cast<MPipe_FileSystem_Error *>(m_responseMsg)->popPayloadData(tempFileID, errorCode))
            {
                if(fileID == tempFileID && errorCode == ALP::FileError_NoError)
                {
                    return true;
                }
                /// @todo else return error code
            }
        }
        else
        {
            /// Some other filesystem message received, send it to the Controller(?)
            emit messageToController(*m_responseMsg);
        }
    }
    return false;
}

bool DASH7Server::readHeader(quint8 fileID, quint8& permissions, quint16& length, quint16& alloc) const
{
    bool reserved = false;
    emit reserveMPipe(this, 1000, reserved);
    if(reserved)
    {
        /// Get the length of the ISF and divide it by 8 (channel data length)
        MPipe_FileSystem_ReadHeader msg(ALP::ISFB, true);
        int timeout = 0;
        msg.appendPayloadData(fileID);
//        while(!m_responseSemaphore->tryAcquire(1, 0))
        while(!m_responseMutex->tryLock(1))
        {
            /// Go to event loop so a response can be received
            QCoreApplication::processEvents(QEventLoop::AllEvents, TIMEOUT);
            if(timeout++ > 5)
            {
                return false;
            }
        }

        /// Parse response data
        if((m_responseMsg->directiveCmd() & 0x0F) == ALP::DirCMD_ReturnFileHeader)
        {
            quint8 tempFileID;
            if(static_cast<MPipe_FileSystem_ReturnHeader *>(m_responseMsg)->popPayloadData(tempFileID, permissions, length, alloc))
            {
                if(tempFileID == fileID)
                {
                    return true;
                }
            }
        }
        else if((m_responseMsg->directiveCmd() & 0x0F) == ALP::DirCMD_FileError) /// Error situation
        {
            quint8 tempFileID;
            ALP::FileError errorCode;
            if(static_cast<MPipe_FileSystem_Error *>(m_responseMsg)->popPayloadData(tempFileID, errorCode))
            {
                /// @todo Should return the error code somehow
            }
            return false;
        }
        else
        {
            /// Some other filesystem message received, send it to the Controller(?)
            emit messageToController(*m_responseMsg);
        }
    }
    return false;
}

/// Network settings
bool DASH7Server::networkSettings(quint16& vid, quint8& deviceSubnet, quint8& beaconSubnet, quint8& activeScheduler,
                     quint8& deviceClass, bool& transfer345WayState, bool& transfer2WayState, bool& FECTX,
                     bool& FECRX, quint8& activeChannelClass, bool& listen, bool& dataLinkLayerSecurity, bool& useVID,
                     bool& networkLayerSecurity, quint8& beaconRedundancy, quint16& holdScanSeriesCycles)
{
    QByteArray data;
    if(readData(0x00, 0, 0, data))
    {
        emit releaseMPipe(this);
        vid                   = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        deviceSubnet          = data.data()[2];
        beaconSubnet          = data.data()[3];
        transfer345WayState   = (bool)(data.data()[4] & 0x80);
        transfer2WayState     = (bool)(data.data()[4] & 0x40);
        FECTX                 = (bool)(data.data()[4] & 0x20);
        FECRX                 = (bool)(data.data()[4] & 0x10);
        activeChannelClass    = (data.data()[4] & 0x0F);
        activeScheduler       = (data.data()[5] & 0xE0);
        deviceClass           = (data.data()[5] & 0x0F);
        listen                = (bool)(data.data()[6] & 0x80);
        dataLinkLayerSecurity = (bool)(data.data()[6] & 0x40);
        useVID                = (bool)(data.data()[6] & 0x20);
        networkLayerSecurity  = (bool)(data.data()[6] & 0x10);
        beaconRedundancy      = data.data()[7];
        holdScanSeriesCycles  = qFromBigEndian<quint16>((uchar*)&data.data()[8]);
        return true;
    }
    emit releaseMPipe(this);
    return false;
}

bool DASH7Server::setNetworkSettings(const quint16 vid, const quint8 deviceSubnet, const quint8 beaconSubnet, const quint8 activeScheduler,
                        const quint8 deviceClass, const bool transfer345WayState, const bool transfer2WayState,
                        const bool FECTX, const bool FECRX, const quint8 activeChannelClass, const bool listen,
                        const bool dataLinkLayerSecurity, const bool useVID, const bool networkLayerSecurity,
                        const quint8 beaconRedundancy, const quint16 holdScanSeriesCycles)
{
    QByteArray temp;
    temp.append(*((quint8*)(&vid)+1));
    temp.append(*(quint8*)&vid);
    temp.append((char)deviceSubnet);
    temp.append((char)beaconSubnet);
    temp.append((char)activeChannelClass);
    if(transfer345WayState)   temp.data()[4] |= 0x80;
    if(transfer2WayState)     temp.data()[4] |= 0x40;
    if(FECTX)                 temp.data()[4] |= 0x20;
    if(FECRX)                 temp.data()[4] |= 0x10;
    temp.append((char((activeScheduler << 8) || deviceClass)));
    temp.append((char)0);
    if(listen)                temp.data()[6] |= 0x80;
    if(dataLinkLayerSecurity) temp.data()[6] |= 0x40;
    if(useVID)                temp.data()[6] |= 0x20;
    if(networkLayerSecurity)  temp.data()[6] |= 0x10;
    temp.append((char)beaconRedundancy);
    temp.append(*((quint8*)(&holdScanSeriesCycles)+1));
    temp.append(*(quint8*)&holdScanSeriesCycles);

    if(writeData(0, 0, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return false;
    }
}

quint16 DASH7Server::VID(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x00, 0, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setVID(const quint16 vid)
{
    QByteArray temp;
    temp.append(*((quint8*)(&vid)+1));
    temp.append(*(quint8*)&vid);

    if(writeData(0, 0, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return true;
    }
}

quint8 DASH7Server::deviceSubnet(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x00, 2, 1, data))
    {
        temp = data.data()[0];
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

void DASH7Server::setDeviceSubnet(const quint8 subnet)
{
    QByteArray temp;
    temp.append((char)subnet);

    if(writeData(0, 2, temp))
    {
        /// Ok
    }
    else
    {
        /// Error
    }
    emit releaseMPipe(this);
}

quint8 DASH7Server::beaconSubnet(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x00, 3, 1, data))
    {
        temp = data.data()[0];
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

void DASH7Server::setBeaconSubnet(const quint8 subnet)
{
    QByteArray temp;
    temp.append((char)subnet);

    if(writeData(0, 3, temp))
    {
        /// Ok
    }
    else
    {
        /// Error
    }
    emit releaseMPipe(this);
}

quint16 DASH7Server::activeSettings(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x00, 4, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)data.data());
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setActiveSettings(const quint16 activeSettings)
{
    QByteArray temp;
    temp.append(*((quint8*)(&activeSettings)+1));
    temp.append(*(quint8*)&activeSettings);

    bool retval = writeData(0, 4, temp);
    emit releaseMPipe(this);
    return retval;
}

quint8 DASH7Server::activeScheduler(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x00, 5, 1, data))
    {
        temp = data.data()[0] & 0xE0;
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setActiveScheduler(const quint8 scheduler)
{
    /// Get the current active settings data and OR the new data with it and then write it back
    bool ok;
    quint16 current = activeSettings(ok);
    if(!ok) return false;

    /// Only write data if data actually changes
    if(scheduler != ((current & 0xE000) >> 8))
    {
        current = (current & 0x1FFF) | scheduler;
        return setActiveSettings(current);
    }
    return true;
}

quint8 DASH7Server::deviceClass(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x00, 5, 1, data))
    {
        temp = data.data()[0] & 0x0F;
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setDeviceClass(const quint8 deviceClass)
{
    /// Get the current active settings data and OR the new data with it and then write it back
    bool ok;
    quint16 current = activeSettings(ok);
    if(!ok) return false;

    /// Only write data if data actually changes
    if(deviceClass != ((current & 0x0F00) >> 8))
    {
        current = (current & 0xF0FF) | deviceClass;
        return setActiveSettings(current);
    }
    return true;
}

bool DASH7Server::transfer345WayState(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x00, 4, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x80);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setTransfer345WayState(const bool state)
{
    /// Get the current active settings data and OR the new data with it and then write it back
    bool ok;
    quint16 current = activeSettings(ok);
    if(!ok) return false;

    bool currentState = current & 0x0080;
    /// Only write data if data actually changes
    if(state != currentState)
    {
        current ^= 0x0080;
        return setActiveSettings(current);
    }
    return true;
}

bool DASH7Server::transfer2WayState(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x00, 4, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x40);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setTransfer2WayState(const bool state)
{
    /// Get the current active settings data and OR the new data with it and then write it back
    bool ok;
    quint16 current = activeSettings(ok);
    if(!ok) return false;

    bool currentState = current & 0x0040;
    /// Only write data if data actually changes
    if(state != currentState)
    {
        current ^= 0x0040;
        return setActiveSettings(current);
    }
    return true;
}

bool DASH7Server::FECTX(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x00, 4, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x20);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setFECTX(const bool state)
{
    /// Get the current active settings data and OR the new data with it and then write it back
    bool ok;
    quint16 current = activeSettings(ok);
    if(!ok) return false;

    bool currentState = current & 0x0020;
    /// Only write data if data actually changes
    if(state != currentState)
    {
        current ^= 0x0020;
        return setActiveSettings(current);
    }
    return true;
}

bool DASH7Server::FECRX(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x00, 4, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x10);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setFECRX(const bool state)
{
    /// Get the current active settings data and OR the new data with it and then write it back
    bool ok;
    quint16 current = activeSettings(ok);
    if(!ok) return false;

    bool currentState = current & 0x0010;
    /// Only write data if data actually changes
    if(state != currentState)
    {
        current ^= 0x0010;
        return setActiveSettings(current);
    }
    return true;
}

quint8 DASH7Server::activeChannelClass(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x00, 4, 1, data))
    {
        temp = (data.data()[0] & 0x0F);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setActiveChannelClass(const quint8 channelClass)
{
    /// Get the current active settings data and OR the new data with it and then write it back
    bool ok;
    quint16 current = activeSettings(ok);
    if(!ok) return false;
    /// Only write data if data actually changes
    if(channelClass != (0x000F & current))
    {
        current = (current & 0xFFF0) | channelClass;
        return setActiveSettings(current);
    }
    return true;
}

quint8 DASH7Server::defaultFrameConfig(bool &ok) const
{
    quint8 temp = 0xFF;
    QByteArray data;
    if(readData(0x00, 6, 1, data))
    {
        temp = data.data()[0];
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setDefaultFrameConfig(const quint8 frameConfig)
{
    QByteArray temp;
    temp.append(frameConfig);

    if(writeData(0, 6, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return false;
    }

}

bool DASH7Server::listen(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x00, 6, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x80);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setListen(const bool state)
{
    /// Get the current default frame config byte and OR the new data with it and then write it back
    bool ok;
    quint16 current = defaultFrameConfig(ok);
    if(!ok) return false;
    bool currentState = current & 0x80;
    /// Only write data if data actually changes
    /// @todo Add this check to other bit field modification functions
    if(state != currentState)
    {
        current ^= 0x80;
        return setDefaultFrameConfig(current);
    }
    return true;
}

bool DASH7Server::dataLinkLayerSecurity(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x00, 6, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x40);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setDataLinkLayerSecurity(const bool state)
{
    /// Get the current default frame config byte and OR the new data with it and then write it back
    bool ok;
    quint8 current = defaultFrameConfig(ok);
    if(!ok) return false;
    bool currentState = current & 0x40;
    /// Only write data if data actually changes
    if(state != currentState)
    {
        current ^= 0x40;
        return setDefaultFrameConfig(current);
    }
    return true;
}

bool DASH7Server::useVID(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x00, 6, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x20);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setUseVID(const bool state)
{
    /// Get the current default frame config byte and OR the new data with it and then write it back
    bool ok;
    quint16 current = defaultFrameConfig(ok);
    if(!ok) return false;
    bool currentState = current & 0x20;
    /// Only write data if data actually changes
    if(state != currentState)
    {
        current ^= 0x20;
        return setDefaultFrameConfig(current);
    }
    return true;
}

bool DASH7Server::networkLayerSecurity(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x00, 6, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x10);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setNetworkLayerSecurity(const bool state)
{
    /// Get the current default frame config byte and OR the new data with it and then write it back
    bool ok;
    quint16 current = defaultFrameConfig(ok);
    if(!ok) return false;
    bool currentState = current & 0x10;
    /// Only write data if data actually changes
    if(state != currentState)
    {
        current ^= 0x10;
        return setDefaultFrameConfig(current);
    }
    return true;
}

quint8 DASH7Server::beaconRedundancy(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x00, 7, 1, data))
    {
        temp = data.data()[0];
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setBeaconRedundancy(const quint8 redundancyValue)
{
    QByteArray temp;
    temp.append(redundancyValue);

    if(writeData(0, 7, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return false;
    }
}

quint16 DASH7Server::holdScanSeriesCycles(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x00, 8, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setHoldScanSeriesCycles(const quint16 cycles)
{
    QByteArray temp;
    temp.append(*((quint8*)(&cycles)+1));
    temp.append(*(quint8*)&cycles);

    if(writeData(0, 8, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return false;
    }
}

/// Device parameters
quint64 DASH7Server::UID(bool &ok) const
{
    quint64 temp = 0;
    QByteArray data;
    if(readData(0x01, 0, 8, data))
    {
        temp = qFromBigEndian<quint64>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setUID(const quint64 uid)
{
    QByteArray temp;
    temp.append(*((quint8*)(&uid)+7));
    temp.append(*((quint8*)(&uid)+6));
    temp.append(*((quint8*)(&uid)+5));
    temp.append(*((quint8*)(&uid)+4));
    temp.append(*((quint8*)(&uid)+3));
    temp.append(*((quint8*)(&uid)+2));
    temp.append(*((quint8*)(&uid)+1));
    temp.append(*(quint8*)&uid);

    bool retval = writeData(1, 0, temp);
//    if()
//    {
//        /// Ok
//    }
//    else
//    {
//        /// Error
//    }
    emit releaseMPipe(this);
    return retval;
}

bool DASH7Server::deviceParameters(quint64& uid, quint8& supportedScheduler,  quint8& supportedDeviceClasses,
                      bool& transfer345WayStateSupported,  bool& transfer2WayStateSupported,
                      bool& FECTXSupported, bool& FECRXSupported,  quint8& supportedChannelClasses,
                      quint8& maxFrameLength, quint8& maxFramesPerPacket,  quint16& DLLSAvailableMethods,
                      quint16& NLSAvailableMethods,  quint16& totalISFBMemory,  quint16& availableISFBMemory,
                      quint16& totalISFSBMemory, quint16& availableISFSBMemory,  quint16& totalGFBMemory,
                      quint16& availableGFBMemory,  quint16& GFBFileSize,  quint8& sessionStackDepth,
                      QString& firmwareAndVersion)
{
    QByteArray data;
    if(readData(0x01, 0, 0, data))
    {
        emit releaseMPipe(this);
        uid                          = qFromBigEndian<quint64>((uchar*)&data.data()[0]);
        supportedScheduler           = (data.data()[9] & 0xE0);
        supportedDeviceClasses       = (data.data()[9] & 0x0F);
        transfer345WayStateSupported = (data.data()[8] & 0x80);
        transfer2WayStateSupported   = (data.data()[8] & 0x40);
        FECTXSupported               = (data.data()[8] & 0x20);
        FECRXSupported               = (data.data()[8] & 0x10);
        supportedChannelClasses      = (data.data()[8] & 0x0F);
        maxFrameLength               = data.data()[10];
        maxFramesPerPacket           = data.data()[11];
        DLLSAvailableMethods         = qFromBigEndian<quint16>((uchar*)&data.data()[12]);
        NLSAvailableMethods          = qFromBigEndian<quint16>((uchar*)&data.data()[14]);
        totalISFBMemory              = qFromBigEndian<quint16>((uchar*)&data.data()[16]);
        availableISFBMemory          = qFromBigEndian<quint16>((uchar*)&data.data()[18]);
        totalISFSBMemory             = qFromBigEndian<quint16>((uchar*)&data.data()[20]);
        availableISFSBMemory         = qFromBigEndian<quint16>((uchar*)&data.data()[22]);
        totalGFBMemory               = qFromBigEndian<quint16>((uchar*)&data.data()[24]);
        availableGFBMemory           = qFromBigEndian<quint16>((uchar*)&data.data()[26]);
        GFBFileSize                  = qFromBigEndian<quint16>((uchar*)&data.data()[28]);
        sessionStackDepth            = data.data()[31];
        firmwareAndVersion           = QString(data.right(data.length() - 32));
        return true;
    }
    emit releaseMPipe(this);
    return false;
}

quint16 DASH7Server::supportedSettings(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(1, 8, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)data.data());
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint8 DASH7Server::supportedScheduler(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x01, 9, 1, data))
    {
        temp = data.data()[0] & 0xE0;
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint8 DASH7Server::supportedDeviceClasses(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x01, 9, 1, data))
    {
        temp = data.data()[0] & 0x0F;
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::transfer345WaySupported(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x01, 8, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x80);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::transfer2WaySupported(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x01, 8, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x40);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::FECTXSupported(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x01, 8, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x20);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::FECRXSupported(bool &ok) const
{
    bool temp = false;
    QByteArray data;
    if(readData(0x01, 8, 1, data))
    {
        temp = (bool)(data.data()[0] & 0x10);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint8 DASH7Server::supportedChannelClasses(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x01, 8, 1, data))
    {
        temp = data.data()[0] & 0x0F;
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}


quint8 DASH7Server::maxFrameLength(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x01, 10, 1, data))
    {
        temp = data.data()[0];
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint8 DASH7Server::maxFramesPerPacket(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x01, 11, 1, data))
    {
        temp = data.data()[0];
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint16 DASH7Server::DLLSAvailableMethods(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x01, 12, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint16 DASH7Server::NLSAvailableMethods(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x01, 14, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint16 DASH7Server::totalISFBMemory(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x01, 16, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint16 DASH7Server::availableISFBMemory(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x01, 18, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint16 DASH7Server::totalISFSBMemory(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x01, 20, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint16 DASH7Server::availableISFSBMemory(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x01, 22, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint16 DASH7Server::totalGFBMemory(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x01, 24, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint16 DASH7Server::availableGFBMemory(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x01, 26, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint16 DASH7Server::GFBFileSize(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(0x01, 28, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

quint8 DASH7Server::SessionStackDepth(bool &ok) const
{
    quint8 temp = 0;
    QByteArray data;
    if(readData(0x01, 31, 1, data))
    {
        temp = data.data()[0];
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

QString DASH7Server::firmwareAndVersion(bool &ok) const
{
    QString temp;
    QByteArray data;
    if(readData(0x01, 32, 16, data))
    {
        temp = QString(data);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

/// Channel configuration
quint8 DASH7Server::channelCount(bool &ok) const
{
    quint8 permissions;
    quint16 length;
    quint16 alloc;
    ok = true;
    if(!readHeader(2, permissions, length, alloc))
    {
        ok = false;
    }
    emit releaseMPipe(this);
    return length / 8;
}

bool DASH7Server::addChannel(const quint8 channelSpectrumID,
                             const bool autoscaleEnabled, const quint8 autoscaleID,
                             const bool txPowerLimitAutoscale, const quint8 txPowerLimit,
                             const quint8 linkQualityFilterLevel,
                             const bool CSRSSIAutoscale, const quint8 CSRSSILevel,
                             const bool CCARSSIAutoscale, const quint8 CCARSSILevel,
                             const quint8 regulatoryCode,
                             const quint8 txDutyCycle)
{
    bool ok = false;
    quint8 count = this->channelCount(ok);
    if(!ok) return false;

    QByteArray temp;
    temp.append((char)channelSpectrumID);
    temp.append((char)autoscaleID);
    if(autoscaleEnabled)      temp.data()[1] |= 0x80;
    temp.append((char)txPowerLimit);
    if(txPowerLimitAutoscale) temp.data()[2] |= 0x80;
    temp.append((char)linkQualityFilterLevel);
    temp.append((char)CSRSSILevel);
    if(CSRSSIAutoscale)       temp.data()[4] |= 0x80;
    temp.append((char)CCARSSILevel);
    if(CCARSSIAutoscale)      temp.data()[5] |= 0x80;
    temp.append((char)regulatoryCode);
    temp.append((char)txDutyCycle);

    if(writeData(2, (count + 1) * 8, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::editChannel(int index,
                              const quint8 channelSpectrumID,
                              const bool autoscaleEnabled, const quint8 autoscaleID,
                              const bool txPowerLimitAutoscale, const quint8 txPowerLimit,
                              const quint8 linkQualityFilterLevel,
                              const bool CSRSSIAutoscale, const quint8 CSRSSILevel,
                              const bool CCARSSIAutoscale, const quint8 CCARSSILevel,
                              const quint8 regulatoryCode,
                              const quint8 txDutyCycle)
{
    QByteArray temp;
    temp.append((char)channelSpectrumID);
    temp.append((char)autoscaleID);
    if(autoscaleEnabled)      temp.data()[1] |= 0x80;
    temp.append((char)txPowerLimit);
    if(txPowerLimitAutoscale) temp.data()[2] |= 0x80;
    temp.append((char)linkQualityFilterLevel);
    temp.append((char)CSRSSILevel);
    if(CSRSSIAutoscale)       temp.data()[4] |= 0x80;
    temp.append((char)CCARSSILevel);
    if(CCARSSIAutoscale)      temp.data()[5] |= 0x80;
    temp.append((char)regulatoryCode);
    temp.append((char)txDutyCycle);

    if(writeData(2, index*8, temp))
    {
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::getChannel(int index,
                             quint8& channelSpectrumID,
                             bool& autoscaleEnabled, quint8& autoscaleID,
                             bool& txPowerLimitAutoscale, quint8& txPowerLimit,
                             quint8& linkQualityFilterLevel,
                             bool& CSRSSIAutoscale, quint8& CSRSSILevel,
                             bool& CCARSSIAutoscale, quint8& CCARSSILevel,
                             quint8& regulatoryCode,
                             quint8& txDutyCycle)
{
    QByteArray temp;
    if(readData(2, index*8, 8, temp))
    {
        emit releaseMPipe(this);
        channelSpectrumID      = temp.data()[0];
        autoscaleID            = (temp.data()[1] & 0x0F);
        autoscaleEnabled       = (temp.data()[1] & 0x80);
        txPowerLimit           = (temp.data()[2] & 0x7F);
        txPowerLimitAutoscale  = (temp.data()[2] & 0x80);
        linkQualityFilterLevel = temp.data()[3];
        CSRSSILevel            = (temp.data()[4] & 0x7F);
        CSRSSIAutoscale        = (temp.data()[4] & 0x80);
        CCARSSILevel           = (temp.data()[5] & 0x7F);
        CCARSSIAutoscale       = (temp.data()[5] & 0x80);
        regulatoryCode         = temp.data()[6];
        txDutyCycle            = temp.data()[7];
        return true;
    }
    else
    {
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::removeChannel(int /*index*/)
{
    /// @todo Everything!
#ifdef USE_UI
    emit rawOutput("DASH7Server: ERROR. removeChannel not implemented!");
#else
    qDebug() << "DASH7Server: ERROR. removeChannel not implemented!";
#endif
    return false;
}

/// Real time scheduler
quint16 DASH7Server::sssSyncMask(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(3, 0, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setSSSSyncMask(const quint16 mask)
{
    QByteArray temp;
    temp.append(*((quint8*)(&mask)+1));
    temp.append(*(quint8*)&mask);

    bool retval = writeData(3, 0, temp);
    emit releaseMPipe(this);
    return retval;
}

quint16 DASH7Server::sssSyncValue(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(3, 2, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setSSSSyncValue(const quint16 value)
{
    QByteArray temp;
    temp.append(*((quint8*)(&value)+1));
    temp.append(*(quint8*)&value);

    bool retval = writeData(3, 2, temp);
    emit releaseMPipe(this);
    return retval;
}

quint16 DASH7Server::hssSyncMask(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(3, 4, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setHSSSyncMask(const quint16 mask)
{
    QByteArray temp;
    temp.append(*((quint8*)(&mask)+1));
    temp.append(*(quint8*)&mask);

    bool retval = writeData(3, 4, temp);
    emit releaseMPipe(this);
    return retval;
}

quint16 DASH7Server::hssSyncValue(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(3, 6, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setHSSSyncValue(const quint16 value)
{
    QByteArray temp;
    temp.append(*((quint8*)(&value)+1));
    temp.append(*(quint8*)&value);

    bool retval = writeData(3, 6, temp);
    emit releaseMPipe(this);
    return retval;
}

quint16 DASH7Server::btsSyncMask(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(3, 8, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setBTSSyncMask(const quint16 mask)
{
    QByteArray temp;
    temp.append(*((quint8*)(&mask)+1));
    temp.append(*(quint8*)&mask);

    bool retval = writeData(3, 8, temp);
    emit releaseMPipe(this);
    return retval;
}

quint16 DASH7Server::btsSyncValue(bool &ok) const
{
    quint16 temp = 0;
    QByteArray data;
    if(readData(3, 10, 2, data))
    {
        temp = qFromBigEndian<quint16>((uchar*)&data.data()[0]);
        ok = true;
    }
    else ok = false;
    emit releaseMPipe(this);
    return temp;
}

bool DASH7Server::setBTSSyncValue(const quint16 value)
{
    QByteArray temp;
    temp.append(*((quint8*)(&value)+1));
    temp.append(*(quint8*)&value);

    bool retval = writeData(3, 0, temp);
    emit releaseMPipe(this);
    return retval;
}


/// Sleep scan periods
quint8 DASH7Server::sleepScanChannelCount(bool &ok) const
{
    quint8 permissions;
    quint16 length;
    quint16 alloc;
    ok = true;
    if(!readHeader(4, permissions, length, alloc))
    {
        ok = false;
    }
    emit releaseMPipe(this);
    return length / 4;
}

bool DASH7Server::addSleepScanChannel(const quint8 channelID,
                                      const bool foregroundScan,
                                      const bool multiplier,
                                      const quint8 timeout,
                                      const quint16 nextScan)
{
    bool ok;
    quint8 count = sleepScanChannelCount(ok);
    if(!ok) return false;

    QByteArray temp;
    temp.append((char)channelID);
    temp.append((char)timeout);
    if(foregroundScan) temp.data()[1] |= 0x80;
    if(multiplier)     temp.data()[1] |= 0x40;
    temp.append(*((quint8*)(&nextScan)+1));
    temp.append(*(quint8*)&nextScan);

    if(writeData(4, (count+1)*4, temp))
    {
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::editSleepScanChannel(int index,
                                       const quint8 channelID,
                                       const bool foregroundScan,
                                       const bool multiplier,
                                       const quint8 timeout,
                                       const quint16 nextScan)
{
    QByteArray temp;
    temp.append((char)channelID);
    temp.append((char)timeout);
    if(foregroundScan) temp.data()[1] |= 0x80;
    if(multiplier)     temp.data()[1] |= 0x40;
    temp.append(*((quint8*)(&nextScan)+1));
    temp.append(*(quint8*)&nextScan);

    if(writeData(4, index*4, temp))
    {
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::getSleepScanChannel(int index,
                                      quint8& channelID,
                                      bool& backgroundScan,
                                      bool& multiplier,
                                      quint8& timeout,
                                      quint16& nextScan)
{
    QByteArray temp;
    if(readData(4, index*4, 4, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        channelID       = temp.data()[0];
        backgroundScan  = (temp.data()[1] & 0x80);
        multiplier      = (temp.data()[1] & 0x40);
        timeout         = (temp.data()[1] & 0x3F);
        nextScan        = qFromBigEndian<quint16>((uchar*)&temp.data()[2]);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::removeSleepScanChannel(int /*index*/)
{
    /// @todo: Is it possible to remove a channel from the middle or the beginning?
#ifdef USE_UI
    emit rawOutput("DASH7Server ERROR: removeSleepScanChannel not implemented!");
#else
    qDebug() << "DASH7Server: ERROR. removeSleepScanChannel not implemented!";
#endif
    return false;
}

/// Hold scan periods
quint8 DASH7Server::holdScanChannelCount(bool &ok) const
{
    quint8 permissions;
    quint16 length;
    quint16 alloc;
    ok = true;
    if(!readHeader(5, permissions, length, alloc))
    {
        ok = false;
    }
    emit releaseMPipe(this);
    return length / 4;
}

bool DASH7Server::addHoldScanChannel(const quint8 channelID,
                                     const bool backgroundScan,
                                     const bool multiplier,
                                     const quint8 timeout,
                                     const quint16 nextScan)
{
    bool ok;
    quint8 count = holdScanChannelCount(ok);
    if(!ok) return false;

    QByteArray temp;
    temp.append((char)channelID);
    temp.append((char)timeout);
    if(backgroundScan) temp.data()[1] |= 0x80;
    if(multiplier)     temp.data()[1] |= 0x40;
    temp.append(*((quint8*)(&nextScan)+1));
    temp.append(*(quint8*)&nextScan);

    if(writeData(5, (count+1)*4, temp))
    {
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::editHoldScanChannel(int index,
                                      const quint8 channelID,
                                      const bool backgroundScan,
                                      const bool multiplier,
                                      const quint8 timeout,
                                      const quint16 nextScan)
{
    QByteArray temp;
    temp.append((char)channelID);
    temp.append((char)timeout);
    if(backgroundScan) temp.data()[1] |= 0x80;
    if(multiplier)     temp.data()[1] |= 0x40;
    temp.append(*((quint8*)(&nextScan)+1));
    temp.append(*(quint8*)&nextScan);

    if(writeData(5, index*4, temp))
    {
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::getHoldScanChannel(int index,
                                     quint8& channelID,
                                     bool& backgroundScan,
                                     bool& multiplier,
                                     quint8& timeout,
                                     quint16& nextScan)
{
    QByteArray temp;
    if(readData(5, index*4, 4, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        channelID       = temp.data()[0];
        backgroundScan  = (temp.data()[1] & 0x80);
        multiplier      = (temp.data()[1] & 0x40);
        timeout         = (temp.data()[1] & 0x3F);
        nextScan        = qFromBigEndian<quint16>((uchar*)&temp.data()[2]);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::removeHoldScanChannel(int /*index*/)
{
    /// @todo: Is it possible to remove a channel from the middle or the beginning?
#ifdef USE_UI
    emit rawOutput("DASH7Server ERROR: removeHoldScanChannel not implemented!");
#else
    qDebug() << "DASH7Server: ERROR. removeHoldScanChannel not implemented!";
#endif
    return false;
}


/// Beacon transmit periods
quint8 DASH7Server::beaconTransmitCount(bool &ok) const
{
    quint8 permissions;
    quint16 length;
    quint16 alloc;
    ok = true;
    if(!readHeader(6, permissions, length, alloc))
    {
        ok = false;
    }
    emit releaseMPipe(this);
    return length / 8;
}

bool DASH7Server::addBeaconTransmitChannel(const quint8 channelID,
                                           const bool useVID,
                                           const bool useNLS,
                                           const bool disableCSMA,
                                           const bool disableResponse,
                                           const bool useISFB,
                                           const quint8 maxReturnedBytes,
                                           const quint8 fileID,
                                           const quint16 offset,
                                           const quint16 nextBeacon)
{
    bool ok;
    quint8 count = beaconTransmitCount(ok);
    if(!ok) return false;

    QByteArray temp;
    temp.append((char)channelID);
    temp.append((char)0);
    if(useVID)          temp.data()[1] |= 0x20;
    if(useNLS)          temp.data()[1] |= 0x10;
    if(disableCSMA)     temp.data()[1] |= 0x04;
    if(disableResponse) temp.data()[1] |= 0x02;
    if(useISFB)         temp.data()[1] |= 0x01;
    temp.append((char)maxReturnedBytes);
    temp.append((char)fileID);
    temp.append(*((quint8*)(&offset)+1));
    temp.append(*(quint8*)&offset);
    temp.append(*((quint8*)(&nextBeacon)+1));
    temp.append(*(quint8*)&nextBeacon);

    if(writeData(6, (count+1)*8, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::editBeaconTransmitChannel(int index,
                                            const quint8 channelID,
                                            const bool useVID,
                                            const bool useNLS,
                                            const bool disableCSMA,
                                            const bool disableResponse,
                                            const bool useISFB,
                                            const quint8 maxReturnedBytes,
                                            const quint8 fileID,
                                            const quint16 offset,
                                            const quint16 nextBeacon)
{
    QByteArray temp;
    temp.append((char)channelID);
    temp.append((char)0);
    if(useVID)          temp.data()[1] |= 0x20;
    if(useNLS)          temp.data()[1] |= 0x10;
    if(disableCSMA)     temp.data()[1] |= 0x04;
    if(disableResponse) temp.data()[1] |= 0x02;
    if(useISFB)         temp.data()[1] |= 0x01;
    temp.append((char)maxReturnedBytes);
    temp.append((char)fileID);
    temp.append(*((quint8*)(&offset)+1));
    temp.append(*(quint8*)&offset);
    temp.append(*((quint8*)(&nextBeacon)+1));
    temp.append(*(quint8*)&nextBeacon);

    if(writeData(6, index*8, temp))
    {
        /// Ok
        emit releaseMPipe(this);
        return true;
    }
    else
    {
        /// Error
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::getBeaconTransmitChannel(int index,
                                           quint8& channelID,
                                           bool& useVID,
                                           bool& useNLS,
                                           bool& disableCSMA,
                                           bool& disableResponse,
                                           bool& useISFB,
                                           quint8& maxReturnedBytes,
                                           quint8& fileID,
                                           quint16& offset,
                                           quint16& nextBeacon)
{
    QByteArray temp;
    if(readData(6, index*8, 8, temp))
    {
        emit releaseMPipe(this);
        channelID        = temp.data()[0];
        useVID           = (temp.data()[1] & 0x20);
        useNLS           = (temp.data()[1] & 0x10);
        disableCSMA      = (temp.data()[1] & 0x04);
        disableResponse  = (temp.data()[1] & 0x02);
        useISFB          = (temp.data()[1] & 0x01);
        maxReturnedBytes = temp.data()[2];
        fileID           = temp.data()[3];
        offset           = qFromBigEndian<quint16>((uchar*)&temp.data()[4]);
        nextBeacon       = qFromBigEndian<quint16>((uchar*)&temp.data()[6]);
        return true;
    }
    else
    {
        emit releaseMPipe(this);
        return false;
    }
}

bool DASH7Server::removeBeaconTransmitChannel(int /*index*/)
{
    return false;
}

//bool DASH7Server::resetServer()
//{
//    emit reset();
//    return true;
//}

//bool DASH7Server::reflash(/*Some parameters here?*/)
//{
//    return false;
//}

void DASH7Server::messageHandler(const MPipeMessage& receivedMsg)
{
    /// Check if this is an accepted message type (all file system messages & Agaidi API Shell data to SRAM slot responses
    if( (receivedMsg.directiveId() == ALP::DirID_FileSystem) ||
            (receivedMsg.directiveId() == ALP::DirID_Agaidi && receivedMsg.directiveCmd() == (ALP::DirCMD_ShellDataToSRAM | 0x40) )
      )
    {
        /// @todo Check if null/set!
        delete m_responseMsg;
        /// Make a copy of the received message for parsing (cause the original might get destroyed before it is parsed)
        m_responseMsg = new MPipeMessage(receivedMsg.toByteArray());
        /// @todo This check should be protected with a mutex...
//            if(m_responseSemaphore->available() == 0) m_responseSemaphore->release(1);    /// Wake up the sending function
        m_responseMutex->unlock();
    }
    else if(receivedMsg.directiveId() == ALP::DirID_Agaidi && receivedMsg.directiveCmd() == (ALP::DirCMD_ShellDataToSRAM | 0x40) )
    {
        /// @todo Check if null/set!
        delete m_responseMsg;
        /// Make a copy of the received message for parsing (cause the original might get destroyed before it is parsed)
        m_responseMsg = new MPipeMessage(receivedMsg.toByteArray());
        /// @todo This check should be protected with a mutex...
//            if(m_responseSemaphore->available() == 0) m_responseSemaphore->release(1);    /// Wake up the sending function
        m_responseMutex->unlock();
    }
    else
    {
        /// Error. We only send File system messages from this class (and Agaidi API Shell data to SRAM slot responses!)
        /// Send message to Controller
        emit messageToController(receivedMsg);
    }
}

void DASH7Server::errorHandler(Client::ErrorCode)
{
    /// @todo Notify Controller
    /// Do we have to do anything special here? Doesn't the timeout in the read/write-functions already handle timeouts and other errors?

    /// Can we do this here? Experience has taught that bad things MIGHT happen IF MPipe is released twice.
    /// Though DASH7Server works synchronously so this SHOULDN'T be a problem...
    emit releaseMPipe(this);
}

bool DASH7Server::readFromISF(quint8 fileID, quint16 offset, quint16 length, QByteArray& data) const
{
    bool retval = readData(fileID, offset, length, data);
    emit releaseMPipe(this);
    return retval;
}

bool DASH7Server::writeToISF(quint8 fileID, quint16 offset, QByteArray &data) const
{
    bool retval = writeData(fileID, offset, data);
    emit releaseMPipe(this);
    return retval;
}

bool DASH7Server::createISF(quint8 fileID, quint8 permissions, quint16 length, quint16 alloc)
{
    bool reserved = false;
    emit reserveMPipe(this, 1000, reserved);
    if(reserved)
    {
//        MPipe_FileSystem_WriteData msg(ALP::ISFB, true);
        MPipe_FileSystem_CreateFile msg(ALP::ISFB, true);
        int timeout = 0;
//        msg.appendPayloadData(fileID, offset, data);
        msg.appendPayloadData(fileID, permissions, length, alloc);
        emit sendMessage(this, msg);
//        while(!m_responseSemaphore->tryAcquire(1, 0))
        while(!m_responseMutex->tryLock(0))
        {
            if(timeout++ > 100)
            {
                return false;
            }
            Client::SleeperThread::msleep(1);
            /// Go to event loop so a response can be received
            QCoreApplication::processEvents(QEventLoop::AllEvents, TIMEOUT);
        }
        emit releaseMPipe(this);

        /// Parse response data
        if((m_responseMsg->directiveCmd() & 0x0F) == ALP::DirCMD_FileError)
        {
            quint8 tempFileID;
            ALP::FileError errorCode;
            if(static_cast<MPipe_FileSystem_Error *>(m_responseMsg)->popPayloadData(tempFileID, errorCode))
            {
                if(fileID == tempFileID && errorCode == ALP::FileError_NoError)
                {
                    return true;
                }
                /// @todo else return error code
            }
        }
        else
        {
            /// Some other filesystem message received, send it to the Controller(?)
            emit messageToController(*m_responseMsg);
        }
    }
    return false;
}

bool DASH7Server::shellDataToSRAM(quint8 slot, quint8 sourcePort, quint8 destinationPort, const QByteArray &data)
{
    bool reserved = false;
    emit reserveMPipe(this, 1000, reserved);
    if(reserved)
    {
        MPipe_Agaidi_ShellDataToSRAMSlot msg(true/*false*/);
        int timeout = 0;
        msg.setShellData(slot, sourcePort, destinationPort, data);

        emit sendMessage(this, msg);

        while(!m_responseMutex->tryLock(0))
        {
            if(timeout++ > 100)
            {
                return false;
            }
            Client::SleeperThread::msleep(1);
            /// Go to event loop so a response can be received
            QCoreApplication::processEvents(QEventLoop::AllEvents, TIMEOUT);
        }
        emit releaseMPipe(this);

        /// Parse response data
        if(m_responseMsg->directiveId() == ALP::DirID_Agaidi && m_responseMsg->directiveCmd() == (ALP::DirCMD_ShellDataToSRAM | 0x40))
        {
            /// check if successful
            if(m_responseMsg->payload().data()[0] == 1) return true;    /// 1 == OK, 0 == fail
        }
        else
        {
            /// Some other filesystem message received, send it to the Controller(?)
            emit messageToController(*m_responseMsg);
            /// @todo go back to wait for response
        }
    }
    return false;
}
