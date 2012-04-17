#include "filesystemmessages.h"

/********************************************
  * File System message base class
  *******************************************/

MPipe_FileSystem_Message::MPipe_FileSystem_Message(ALP::FileBlock fb, bool respond, ALP::DirectiveCMD dirCMD)
{
    MPipeMessage::setDirectiveID(ALP::DirID_FileSystem);
    MPipeMessage::setDirectiveCMD((ALP::DirectiveCMD)(dirCMD | fb));
    this->setRespondState(respond);
    this->m_flags = 0x18;     /// Short record & ID length field bit are always on
    this->setMessageBegin(true);
    this->setMessageEnd(true);
    this->setTNF(ALP::TNF_UNKNOWN);
}

ALP::FileBlock MPipe_FileSystem_Message::fileBlock() const
{
    return (ALP::FileBlock)(this->DirectiveCMD() & 0x50);
}

inline void MPipe_FileSystem_Message::setFileBlock(const ALP::FileBlock fb)
{
    this->setDirectiveCMD((ALP::DirectiveCMD)((this->DirectiveCMD() & 0x8F) | fb));
}

/********************************************
  * File System - Read Permissions message
  *******************************************/
MPipe_FileSystem_ReadPermissions::MPipe_FileSystem_ReadPermissions(ALP::FileBlock fb, bool respond)
    : MPipe_FileSystem_Message(fb, respond, ALP::DirCMD_ReadFilePerms) {}

//MPipe_FileSystemPermissions::MPipe_FileSystemPermissions(const QByteArray& data) : MPipeMessage(data) {}

///// Returns a byte array that contains all the file IDs in the message
//QByteArray MPipe_FileSystemReadPermissions::fileIDs() const
//{
//    return this->_payload;
//}

///// Sets the given byte array as the payload
//void MPipe_FileSystemReadPermissions::setFileIDs(QByteArray fileIDs)
//{
//    this->setPayload(fileIDs);
//}

///// Appends the given file id in the payload
//void MPipe_FileSystemReadPermissions::appendFileID(quint8 id)
//{
//    this->_payload.append((char)id);
//}

/**
 * Retrieve and remove the last file id in the payload.
 *
 * @param id Variable to store the popped value
 * @return False if payload was empty, true otherwise.
 */
//bool MPipe_FileSystemReadPermissions::popFileID(quint8& id)
//{
//    if(this->_payload.length() > 0)
//    {
//        id = (quint8)this->_payload.data()[this->_payload.length() - 1];
//        this->_payload.remove(this->_payload.length() - 1);
//        return true;
//    }
//    else
//    {
//        id = 0;
//        return false;
//    }
//}

//void MPipe_FileSystemReadPermissions::removeFileID(int index)
//{
//    this->_payload.remove(index, 1);
//}

//void MPipe_FileSystemReadPermissions::clearFileIDs()
//{
//    this->_payload.clear();
//}


/*************************************************************************
  * File System - Write Permissions message
  ************************************************************************/
MPipe_FileSystem_WritePermissions::MPipe_FileSystem_WritePermissions(ALP::FileBlock fb, bool respond)
    : MPipe_FileSystem_Message(fb, respond, ALP::DirCMD_WriteFilePerms) {}

//QByteArray MPipe_FileSystemWritePermissions::idModArray() const
//{
//    return this->_payload;
//}

//void MPipe_FileSystemWritePermissions::setIdModArray(QByteArray idModArray)
//{
//    this->setPayload(idModArray);
//}

void MPipe_FileSystem_WritePermissions::appendPayloadData(quint8 id, quint8 mod)
{
    this->m_payload.append((char)id);
    this->m_payload.append((char)mod);
}

bool MPipe_FileSystem_WritePermissions::popPayloadData(quint8& id, quint8& mod)
{
    /// Check if the payload has enough data
    if(this->m_payload.length() >= 2)
    {
        mod = (quint8)this->m_payload.data()[this->m_payload.length() - 1];
        id = (quint8)this->m_payload.data()[this->m_payload.length() - 2];
        this->m_payload.remove(this->m_payload.length() - 2, 2);
        return true;
    }
    else
    {
        mod = 0;
        id = 0;
        return false;
    }
}

void MPipe_FileSystem_WritePermissions::removePayloadData(int index)
{
    this->m_payload.remove(index*2, 1); /// Remove id
    this->m_payload.remove(index*2, 1); /// Remove mod
}

//void MPipe_FileSystemWritePermissions::clearIdModData()
//{
//    this->_payload.clear();
//}

/*************************************************************************
  * File System - Return Permissions message
  ************************************************************************/
//MPipe_FileSystemReturnPermissions::MPipe_FileSystemReturnPermissions(ALP::FileBlock fb, bool respond)
//    : MPipe_FileSystemMessage(fb, respond, ALP::DirCMD_ReturnFilePerms) {}


/*************************************************************************
  * File System - Read Data message
  ************************************************************************/

MPipe_FileSystem_ReadData::MPipe_FileSystem_ReadData(ALP::FileBlock fb, bool respond)
    : MPipe_FileSystem_Message(fb, respond, ALP::DirCMD_ReadFileData){}

MPipe_FileSystem_ReadData::MPipe_FileSystem_ReadData(ALP::FileBlock fb, bool respond, ALP::DirectiveCMD dirCMD)
    : MPipe_FileSystem_Message(fb, respond, dirCMD){}

/** Append read data template to the payload
  * @param id File ID
  * @param offset Read offset
  * @param length Read length
  */
void MPipe_FileSystem_ReadData::appendPayloadData(quint8 id, quint16 offset, quint16 length)
{
    this->m_payload.append(id);
    this->m_payload.append(*((quint8*)(&offset)+1));
    this->m_payload.append(*(quint8*)&offset);
    this->m_payload.append(*((quint8*)(&length)+1));
    this->m_payload.append(*(quint8*)&length);
}

bool MPipe_FileSystem_ReadData::popPayloadData(quint8& id, quint16& offset, quint16& length)
{
    /// Check if the payload has enough data
    if(this->m_payload.length() >= 5)
    {
        length = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[this->m_payload.length() - 2]);
        offset = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[this->m_payload.length() - 4]);
        id = (quint8)this->m_payload.data()[this->m_payload.length() - 5];
        this->m_payload.remove(this->m_payload.length() - 5, 5);
        return true;
    }
    else
    {
        id = 0;
        offset = 0;
        length = 0;
        return false;
    }
}

/*************************************************************************
  * File System - Write Data message
  ************************************************************************/

MPipe_FileSystem_WriteData::MPipe_FileSystem_WriteData(ALP::FileBlock fb, bool respond) : MPipe_FileSystem_Message(fb, respond, ALP::DirCMD_WriteFileData){}

void MPipe_FileSystem_WriteData::appendPayloadData(quint8 id, quint16 offset, QByteArray data)
{
    this->m_payload.append(id);
    this->m_payload.append(*((quint8*)(&offset)+1));
    this->m_payload.append(*(quint8*)&offset);
    //if((data.length() % 2) != 0) data.append((char)0);    /// Write data must be divisible by 16 bits
    quint16 length = data.length();
    this->m_payload.append(*((quint8*)(&length)+1));
    this->m_payload.append(*(quint8*)&length);
    this->m_payload.append(data);
}

bool MPipe_FileSystem_WriteData::popPayloadData(quint8& id, quint16& offset, QByteArray& data)
{
    /// Check if the payload has enough data
    if(this->m_payload.length() > 5)
    {
        int i = 0;
        int j = 0;
        /// Get the index of the last Data Access template so we can retrieve it
        //for(int j = 0; j < _payloadItemCount; j++)
        do
        {
            i = j;
            j += 5 + qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[j + 3]);    /// Add 5 plus the data length to j
        } while(j < this->m_payload.length());   /// Check if j points beyond the final template

        quint16 length = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[i + 3]);
        data = this->m_payload.right(length);
        offset = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[i + 1]);
        id = (quint8)this->m_payload.data()[i];
        this->m_payload.remove(i, 5 + length);
        return true;
    }
    else
    {
        id = 0;
        offset = 0;
        data.clear();
        return false;
    }
}

/*************************************************************************
  * File System - Read headers message
  ************************************************************************/

MPipe_FileSystem_ReadHeader::MPipe_FileSystem_ReadHeader(ALP::FileBlock fb, bool respond)
    : MPipe_FileSystem_Message(fb, respond, ALP::DirCMD_ReadFileHeader){}


/*************************************************************************
  * File System - Create File message
  ************************************************************************/
MPipe_FileSystem_CreateFile::MPipe_FileSystem_CreateFile(ALP::FileBlock fb, bool respond)
    : MPipe_FileSystem_Message(fb, respond, ALP::DirCMD_CreateFile){}

void MPipe_FileSystem_CreateFile::appendPayloadData(quint8 id, quint8 permissions, quint16 length, quint16 alloc)
{
    this->m_payload.append(id);
    this->m_payload.append(permissions);
    this->m_payload.append(*((quint8*)(&length)+1));
    this->m_payload.append(*(quint8*)&length);
    this->m_payload.append(*((quint8*)(&alloc)+1));
    this->m_payload.append(*(quint8*)&alloc);
}

bool MPipe_FileSystem_CreateFile::popPayloadData(quint8& id, quint8& permissions, quint16& length, quint16& alloc)
{
    /// Check if the payload has enough data
    if(this->m_payload.length() >= 6)
    {
        alloc       = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[this->m_payload.length() - 2]);
        length      = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[this->m_payload.length() - 4]);
        permissions = (quint8)this->m_payload.data()[this->m_payload.length() - 5];
        id          = (quint8)this->m_payload.data()[this->m_payload.length() - 6];
        this->m_payload.remove(this->m_payload.length() - 6, 6);
        return true;
    }
    else
    {
        id          = 0;
        permissions = 0;
        length      = 0;
        alloc       = 0;
        return false;
    }
}


/*************************************************************************
  * File System - Delete file message
  ************************************************************************/

MPipe_FileSystem_DeleteFile::MPipe_FileSystem_DeleteFile(ALP::FileBlock fb, bool respond)
    : MPipe_FileSystem_Message(fb, respond, ALP::DirCMD_DeleteFile){}


/*************************************************************************
  * File System - Read header & file message
  ************************************************************************/

MPipe_FileSystem_ReadHeaderAndData::MPipe_FileSystem_ReadHeaderAndData(ALP::FileBlock fb, bool respond)
    : MPipe_FileSystem_ReadData(fb, respond, ALP::DirCMD_ReadFileHeaderAndData){}


/*************************************************************************
  * File System - Return header & file message
  ************************************************************************/
bool MPipe_FileSystem_ReturnHeaderAndData::popPayloadData(quint8& id, quint8& permissions, quint16& fileLength,
                                                         quint16& alloc, quint16& offset, QByteArray& data)
{
    /// Check if the payload has enough data
    if(this->m_payload.length() > 10)
    {
        int i = 0;
        int j = 0;
        /// Get the index of the last Data Access template so we can retrieve it
        //for(int j = 0; j < _payloadItemCount; j++)
        do
        {
            i = j;
            j += 10 + qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[j + 8]);    /// Add 10 plus the data length to j
        } while(j < this->m_payload.length());   /// Check if j points beyond the final template

        quint16 dataLength  = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[i + 8]);
        data                = this->m_payload.right(dataLength);
        offset              = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[i + 6]);
        alloc               = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[i + 4]);
        fileLength          = qFromBigEndian<quint16>((uchar*)&this->m_payload.data()[i + 2]);
        permissions         = (quint8)this->m_payload.data()[i + 1];
        id                  = (quint8)this->m_payload.data()[i];
        this->m_payload.remove(i, 10 + dataLength);
        return true;
    }
    else
    {
        id          = 0;
        permissions = 0;
        fileLength  = 0;
        alloc       = 0;
        offset      = 0;
//        dataLength  = 0,
        data.clear();
        return false;
    }
}

/*************************************************************************
  * File System - Return error code
  ************************************************************************/
bool MPipe_FileSystem_Error::popPayloadData(quint8 &id, ALP::FileError &errorCode)
{
    if(this->m_payload.length() >= 2)
    {
        errorCode   = (ALP::FileError)this->m_payload.data()[this->m_payload.length() - 1];
        id          = (quint8)this->m_payload.data()[this->m_payload.length() - 2];
        this->m_payload.remove(this->m_payload.length() - 2, 2);
        return true;
    }
    else
    {
        id          = 0;
        errorCode   = ALP::FileError_Unknown;
        return false;
    }
}
