#ifndef FILESYSTEMMESSAGES_H
#define FILESYSTEMMESSAGES_H

#include "mpipemessage.h"

/** Non instaceable convenience class that contains all the functions common to all file system messages
  * Directive ID: 0x01
  */
class MPipe_FileSystem_Message : public ALPMessage
{
public:
    /// These functions are used to get and set the file system block part of the DirCMD
    ALP::FileBlock fileBlock() const;
    void setFileBlock(const ALP::FileBlock fb);

    /// @todo add setter&getter for opcode operand part also

protected:
    MPipe_FileSystem_Message(ALP::FileBlock fb, bool respond, ALP::DirectiveCMD dirCMD);
    MPipe_FileSystem_Message(){};
};

/// Read file permissions message
class MPipe_FileSystem_ReadPermissions : public MPipe_FileSystem_Message
{
public:
    MPipe_FileSystem_ReadPermissions(ALP::FileBlock fb, bool respond);

protected:
    MPipe_FileSystem_ReadPermissions();
};

/// Write file permissions message
class MPipe_FileSystem_WritePermissions : public MPipe_FileSystem_Message
{
public:
    MPipe_FileSystem_WritePermissions(ALP::FileBlock fb, bool respond);

    void appendPayloadData(quint8 id, quint8 mod);
    bool popPayloadData(quint8& id, quint8& mod);
    void removePayloadData(int index);

protected:
    MPipe_FileSystem_WritePermissions();
};

/** Return file permissions message. Response message to read file permissions message.
 * (Identical to write permissions message)
 */
class MPipe_FileSystem_ReturnPermissions : public MPipe_FileSystem_WritePermissions
{
protected:
    MPipe_FileSystem_ReturnPermissions();
};

/// Read file data message
class MPipe_FileSystem_ReadData : public MPipe_FileSystem_Message
{
public:
    MPipe_FileSystem_ReadData(ALP::FileBlock fb, bool respond);

    void appendPayloadData(quint8 id, quint16 offset, quint16 length);
    bool popPayloadData(quint8& id, quint16& offset, quint16& length);
protected:
    MPipe_FileSystem_ReadData();
    /// This is used by MPipe_FileSystemReadHeaderAndData, which is inherited from this class
    MPipe_FileSystem_ReadData(ALP::FileBlock fb, bool respond, ALP::DirectiveCMD dirCMD);
};


/** Write file data message
  */
class MPipe_FileSystem_WriteData : public MPipe_FileSystem_Message
{
public:
    MPipe_FileSystem_WriteData(ALP::FileBlock fb, bool respond);

    void appendPayloadData(quint8 id, quint16 offset, QByteArray data);
    bool popPayloadData(quint8& id, quint16& offset, QByteArray& data);

protected:
    MPipe_FileSystem_WriteData();
};

/** Return file data message
  */
class MPipe_FileSystem_ReturnData : public MPipe_FileSystem_WriteData
{
protected:
    MPipe_FileSystem_ReturnData(){};
};


/** Read file headers message
  */
class MPipe_FileSystem_ReadHeader : public MPipe_FileSystem_Message
{
public:
    MPipe_FileSystem_ReadHeader(ALP::FileBlock fb, bool respond);

//    void appendPayloadData(quint8 id);
//    bool popPayloadData(quint8& id);
protected:
    MPipe_FileSystem_ReadHeader(){};
};

/** Create file message
  */
class MPipe_FileSystem_CreateFile : public MPipe_FileSystem_Message
{
public:
    MPipe_FileSystem_CreateFile(ALP::FileBlock fb, bool respond);

    void appendPayloadData(quint8 id, quint8 permissions, quint16 length, quint16 alloc);
    bool popPayloadData(quint8& id, quint8& permissions, quint16& length, quint16& alloc);
protected:
    MPipe_FileSystem_CreateFile(){};
};

/** Return file headers message
  */
class MPipe_FileSystem_ReturnHeader : public MPipe_FileSystem_CreateFile
{
protected:
    MPipe_FileSystem_ReturnHeader(){};
};

/** Delete file message
  */
class MPipe_FileSystem_DeleteFile : public MPipe_FileSystem_Message
{
public:
    MPipe_FileSystem_DeleteFile(ALP::FileBlock fb, bool respond);

protected:
    MPipe_FileSystem_DeleteFile(){};
};

/** Read file header & data message
  */
class MPipe_FileSystem_ReadHeaderAndData : public MPipe_FileSystem_ReadData
{
public:
    MPipe_FileSystem_ReadHeaderAndData(ALP::FileBlock fb, bool respond);

protected:
    MPipe_FileSystem_ReadHeaderAndData(){};
};

/** Return file header & data message
  */
class MPipe_FileSystem_ReturnHeaderAndData : public MPipe_FileSystem_Message
{
public:
    bool popPayloadData(quint8& id, quint8& permissions, quint16& length, quint16& alloc, quint16& offset, QByteArray& data);

protected:
    MPipe_FileSystem_ReturnHeaderAndData(){};

};

/** Return file error message
  */
class MPipe_FileSystem_Error : public MPipe_FileSystem_Message
{
public:
    bool popPayloadData(quint8 &id, ALP::FileError &errorCode);

protected:
    MPipe_FileSystem_Error(){};
};

#endif // FILESYSTEMMESSAGES_H
