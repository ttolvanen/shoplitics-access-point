#ifndef DASH7ENDPOINT_H
#define DASH7ENDPOINT_H

#include <QObject>
#include <QMap>
#include "mpipemessage.h"
#include "common.h"

/// @todo All of these "Job" classes here and in DisplayDevice (etc.) should probably be inherited from one single base class?
class EndpointJob
{
public:
    enum EndpointJobType
    {
        readJobType,
        writeJobType,
        shellCommandJobType
    };

    EndpointJob()
    {
        m_tries = 0;
    }

    EndpointJob(EndpointJobType jobType, quint64 uid, bool flood)
    {
        m_jobType = jobType;
        m_uid = uid;
        m_flood = flood;
        m_tries = 0;
    }

    EndpointJobType m_jobType;
    quint64 m_uid;
    bool    m_flood;
    int     m_tries;
};

class ReadJob : public EndpointJob
{
public:
    ReadJob(quint64 uid, bool flood, ALP::FileBlock fb, quint16 offset, quint16 length) : EndpointJob(EndpointJob::readJobType, uid, flood)
    {
        m_fileBlock = fb;
        m_offset = offset;
        m_length = length;
    }

    ALP::FileBlock m_fileBlock;
    quint16        m_offset;
    quint16        m_length;
};

class WriteJob : public EndpointJob
{
public:
    WriteJob(quint64 uid, bool flood, ALP::FileBlock fb, quint16 offset, QByteArray data) : EndpointJob(EndpointJob::readJobType, uid, flood)
    {
        m_fileBlock = fb;
        m_offset = offset;
        m_data = data;
    }

    ALP::FileBlock m_fileBlock;
    quint16        m_offset;
    QByteArray     m_data;
};

class ShellCommandJob : public EndpointJob
{
public:
    ShellCommandJob(quint64 uid, bool flood, quint8 sourcePort, quint8 destinationPort, QByteArray data) : EndpointJob(EndpointJob::readJobType, uid, flood)
    {
        m_sourcePort = sourcePort;
        m_destinationPort = destinationPort;
        m_data = data;
    }

    quint8      m_sourcePort;
    quint8      m_destinationPort;
    QByteArray  m_data;
};

class DASH7Endpoint : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.agaidi.DASH7Endpoint")
public:
    explicit DASH7Endpoint(QObject *parent = 0);

signals:
    void logEvent(const QString &event);

    /// Send message signals
    void sendFastShellCommand(QObject *caller, const quint64 tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse);
    void sendShellCommand(QObject *caller, const quint64 tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood, const bool waitForRadioResponse);
    void read(QObject *caller, const quint64 tagID, const quint8 fileID, const ALP::FileBlock fb, const quint16 offset, const quint16 readLength, const quint8 compFileID, const ALP::FileBlock compFileBlock, const quint16 compOffset, const bool flood);
    void write(QObject *caller, const quint64 tagID, const quint8 fileID, const ALP::FileBlock fb, const quint16 offset, const QByteArray &data, const bool flood);

    /// Response signals
    void shellCommandResult(qulonglong tagID, uchar rssi, uchar sourcePort, bool success, const QByteArray &resultData);
    void readResult(quint64 tagID, /*JobType,*/ bool success, const QByteArray &readData);
    void writeResult(quint64 tagID, /*JobType,*/ bool success);
    void error(/*ErrorCode*/);

public slots:
    /// Read jobs
    void VID(const quint64 uid, const bool flood) /*const*/;
    void UID(const quint64 uid, const bool flood) /*const*/;

    /// Write jobs
    void setVID(const quint64 uid, const bool flood, const quint16 newVID);
    void setUID(const quint64 uid, const bool flood, const quint64 newUID);

    /// Shell command jobs
    void writeMirrorToFlash(const quint64 uid, const bool flood);
    void endPacket(const quint64 uid, const bool flood);

private slots:
    /// Callbacks, only the read, write, shellCommand & error callbacks are used but the inventory callback is implemented as well to remove warning messages when connecting the callbacks
    void inventoryResult(QMap<quint64, quint8> /*tags*/){ emit logEvent("DASH7Endpoint: Error, inventory callback called"); }
    void readResult(qulonglong tagID, uchar rssi, uchar fileID, uchar offset, const QByteArray& data);
    void writeResult(qulonglong tagID, uchar rssi, uchar fileID, int errorValue);
    void shellCommandResult(qulonglong tagID, uchar rssi, uchar sourcePort, uchar destinationPort, const QByteArray& data);
    void messageSent(bool){}
    void error(Client::ErrorCode);
};

#endif // DASH7ENDPOINT_H
