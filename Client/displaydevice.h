#ifndef GUI_H
#define GUI_H

#include <QObject>
#include <QImage>
#include <QQueue>
#include <QList>
#include <QDebug>
#include <QtEndian>
#include "mpipemessage.h"
#include "agaidiapimessages.h"
#include "systemapimessages.h"
#include "common.h"

class DisplayJob
{
public:
    enum DataType
    {
        ImagePHType     = 0x01,
        TextPHType      = 0x02,
        CompressionType = 0x03,
        FontType        = 0x10,
        LayoutType      = 0x20,
        TextType        = 0x30,
        ImageType       = 0x40,
        ScreenType      = 0x50
    };

    DisplayJob(quint64 tagID, Client::ShellCommandPort sourcePort, Client::ShellCommandPort destinationPort,
               DisplayJob::DataType dataType, bool flood)
    {
        m_tagID               = tagID;
        m_sourcePort          = sourcePort;
        m_destinationPort     = destinationPort;
        m_dataType            = dataType;
        m_flood               = flood;
        m_currentMessageIndex = 0;
        m_tries               = 0;
    }

//private:
    quint64                     m_tagID;
    Client::ShellCommandPort    m_sourcePort;
    Client::ShellCommandPort    m_destinationPort;
    DisplayJob::DataType        m_dataType;
    bool                        m_flood;
    QList<QByteArray>           m_shellDataList;
    int                         m_currentMessageIndex;
    quint8                      m_tries;
};

class DisplayDevice : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.agaidi.DisplayDevice")
public:
    explicit DisplayDevice(QObject *parent = 0);

signals:
    void logEvent(const QString &event);

public slots:
    void clearScreen(qulonglong /*tagID*/, bool /*flood*/, bool /*white*/){}
    void showScreen(qulonglong tagID, bool flood, uchar index);
    void showLayout(qulonglong tagID, bool flood, uchar index);
    void showImage(qulonglong tagID, bool flood, uchar index);
    void showText(qulonglong tagID, bool flood, uchar index);

    void uploadScreen(qulonglong tagID, bool flood, uchar index, uchar layoutIndex, QByteArray textIndexes,
                      QByteArray imageIndexes);
    /// Old version
    void uploadImage(qulonglong tagID, bool flood, uchar index, ushort width, ushort height, uchar depth,
                     uchar compression, QByteArray imageData);
    /// New version
//    void uploadImage(qulonglong tagID, bool flood, uchar index, ushort width, ushort height, uchar depth,
//                     uchar compression, uchar phIndex, QByteArray imageData);
    /// Old version
    void uploadText(qulonglong tagID, bool flood, uchar index, QByteArray textData);
    /// New version(s)
//    void uploadText(qulonglong tagID, bool flood, uchar index, uchar phIndex, QByteArray textData);
    void uploadTexts(qulonglong tagID, bool flood, uchar index, QByteArray textData);

    void uploadFont(qulonglong tagID, bool flood, uchar index, uchar fontCount, uchar fontWidth, uchar fontHeight,
                    uchar asciiIndexOffset, QByteArray fontData);

    void uploadCompression(qulonglong tagID, bool flood, uchar index, QByteArray compressionData);  /// ?
    void uploadLayout(qulonglong tagID, bool flood, uchar index, QByteArray placeholders);
    void uploadImagePlaceholder(qulonglong tagID, bool flood, uchar index, ushort x, ushort y, ushort width,
                                ushort height, uchar orientation, uchar imageNo);
    void uploadTextPlaceholder(qulonglong tagID, bool flood, uchar index, ushort x, ushort y, uchar orientation, uchar fontNo,
                               ushort maxLength, uchar textNo);

    void deleteImage(qulonglong tagID, bool flood, uchar index);
    void deleteText(qulonglong tagID, bool flood, uchar index);
    void deleteCompression(qulonglong tagID, bool flood, uchar index);
    void deleteLayout(qulonglong tagID, bool flood, uchar index);
    void deleteImagePlaceholder(qulonglong tagID, bool flood, uchar index);
    void deleteTextPlaceholder(qulonglong tagID, bool flood, uchar index);

private slots:
    /// Callbacks, only the shell command & error callbacks are used but the others are implemented as well to remove warning messages when connecting the callbacks
    void inventoryResult(QMap<quint64, quint8> /*tags*/){}
    void readResult(qulonglong /*tagID*/, uchar /*rssi*/, uchar /*fileID*/, uchar /*offset*/, const QByteArray& /*data*/){}
    void writeResult(qulonglong /*tagID*/, uchar /*rssi*/, uchar /*id*/, int /*errorValue*/){}
    void shellCommandResult(qulonglong tagID, uchar rssi, uchar sourcePort, uchar destinationPort, const QByteArray& data);
    void error(Client::ErrorCode);

    void uploadData(quint64 tagID, bool flood, quint8 index, QByteArray data, DisplayJob::DataType dataType);

signals:
    void sendShellCommand(QObject *caller, const quint64 tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood);
    void uploadData(QObject *caller, const quint64 tagID, const quint8 sourcePort, const quint8 destinationPort, const QByteArray &shellData, const bool flood);
    /// Custom job interface
//    void addJob(QObject *caller, Job::JobType, uint& jobNumber);
//    void removeJob(quint32 jobNumber, bool& result);
//    void addMessageToJob(quint32 jobNumber, const MPipeMessage& message, bool& result);
//    void runJob(quint32 jobNumber, bool& result);

    /// @todo Different result signals for different jobs(?)
    void result(bool status);

private:
    bool sendMessage(const DisplayJob& job);

    QQueue<DisplayJob> m_jobs;
};



#endif // GUI_H
