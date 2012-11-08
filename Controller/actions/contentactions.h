#ifndef CONTENTACTIONS_H
#define CONTENTACTIONS_H

#include "action.h"



/// This class represents a single content chunk
class ContentPacket
{
public:
    ContentPacket(const QVariantMap &content);
//    ContentChunk(const ContentChunk &chunk);

    quint16 packetNumber() const { return m_pktNum; }
    quint16 packetRevisionNumber() const { return m_packetRevisionNum; }
    Client::ContentType contentType() const { return m_contentType; }
    quint8 contentNumber() const { return m_contentNumber; }
    quint16 totalPacketCount() const { return m_totalPktNum; }
    const QByteArray &contentData() const { return m_contentData; }

    QByteArray toByteArray() const;

    QVariantMap toMap() const;

protected:
    ContentPacket();

    quint16 m_pktNum;
    quint16 m_totalPktNum;
    Client::ContentType m_contentType;
    quint8 m_contentNumber;
    quint16 m_packetRevisionNum;
    QByteArray m_contentData;
};

class ContentAction : public Action
{
    Q_OBJECT
public:
    enum ContentActionType
    {
        ShowScreenActionType            = 0,
        DeleteContentActionType         = 1,
        UploadContentActionType         = 2,
        GetContentActionType            = 3,
        UploadAndShowContentActionType  = 4
    };

    ContentAction::ContentActionType contentActionType() const { return m_contentActionType; }

public slots:
    /// DBus callbacks
//    virtual void basicCommunicationError(int errorCode);
    virtual void displayDeviceResult(bool status);
    virtual void basicCommunicationMessageSent(bool status);

    virtual void run() {Action::run();}

//    void setInterfaceObjects(com::agaidi::BasicCommunication *comm, com::agaidi::DASH7Client *client, com::agaidi::DASH7Endpoint *endpoint, com::agaidi::DisplayDevice *display)
//    {
//        m_comm     = comm;
//        m_client   = client;
//        m_endpoint = endpoint;
//        m_display  = display;
//    }

//    virtual void actionTimeout()
//    {
//        /// Disconnect all(?) callbacks
//        m_comm->disconnectCallbacks(this);
////        m_client->disconnectCallbacks(this);
//        m_endpoint->disconnectCallbacks(this);
//        m_display->disconnectCallbacks(this);
//        /// Call base class timeout slot
//        Action::actionTimeout();
//    }

protected:
    ContentAction();
    ContentAction(const QMap<QString, QVariant> &action);
    ContentAction(ContentActionType contentActionType);

    ContentAction::ContentActionType m_contentActionType;

//    /// pointers to D-BUS interface objects
//    com::agaidi::BasicCommunication *m_comm;
//    com::agaidi::DASH7Client *m_client;
//    com::agaidi::DASH7Endpoint *m_endpoint;
//    com::agaidi::DisplayDevice *m_display;
};

class UploadContentAction : public ContentAction
{
    Q_OBJECT
public:
    UploadContentAction(QList<ContentPacket> contents);
    UploadContentAction(const QMap<QString, QVariant> &action);
//    ContentUploadAction(const ContentUploadAction &action);

//    quint16 packetSerialNumber() const { return m_packetSerialNum; }
//    Client::ContentType contentType() const { return m_contentType; }
//    quint8 contentNumber() const { return m_contentNumber; }
//    quint16 currentPacketNumber() const { return m_currentPktNum; }
//    quint16 totalPacketNumber() const { return m_totalPktNum; }

    QList<ContentPacket> contentPackets() const
    {
        return m_contentPackets;
    }

public slots:
    virtual void run();
    /// DBus callbacks
//    virtual void basicCommunicationError(int errorCode);  /// errorCode == Client::ErrorCode
    virtual void basicCommunicationMessageSent(bool);
    virtual void basicCommunicationShellCommandResult(qulonglong,uchar,uchar,uchar,const QByteArray&);
//    virtual void endPacketResult(bool ok);
    virtual void announcementOfFile(const MPipeMessage &message);


    virtual void actionTimeout()
    {
        /// Check Action state. If the timeout occurred after we sent the endpacket, restart the Action
        /// @todo Do something fancier here in the future instead of just restarting?
        if(m_state == 0)
        {
            qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR: UploadContentAction endpacket timeout! Restarting.";
            m_state = 2;
            m_currentPacketIndex = 0;
        }
        /// Call base class timeout
        Action::actionTimeout();
    }

protected:


    quint16 m_currentPacketIndex;    /// Used to determine the pending packet index number
//    quint16 m_totalPktNum;
//    Client::ContentType m_contentType;
//    quint8 m_contentNumber;
//    quint16 m_packetSerialNum;
//    QList<QByteArray> m_contentData;
    QList<ContentPacket> m_contentPackets;
};

class ContentDeleteAction : public ContentAction
{
    Q_OBJECT
public:
    ContentDeleteAction();
    ContentDeleteAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    Client::ContentType m_contentType;
    quint8 m_dataNumber;
};




class ShowScreenAction : public ContentAction
{
    Q_OBJECT
public:
    ShowScreenAction();
    ShowScreenAction(const QMap<QString, QVariant> &action);

    quint8 screenNumber() const
    {
        return m_screenNumber;
    }

    int contentSerialNumber() const
    {
        return m_contentSerialNumber;
    }

public slots:
    virtual void run();

protected:
    quint8  m_screenNumber;
    int m_contentSerialNumber;
};





/** All of these Actions below are obsolete and will not be used in the future. **/
/** They are left here for backwards compatibility's sake.                      **/

/*

/// Upload new default image (screen & index 0) and display it
//class ImageChangeAction : public ContentAction
//{
//    Q_OBJECT
//public:
//    ImageChangeAction();
//    ImageChangeAction(const QMap<QString, QVariant> &action);

//public slots:
//    /// DisplayDevice callback
////    virtual void displayDeviceResult(bool status);
//    /// Action handler
//    virtual void run();

//protected:
//    QByteArray m_imageData;
//    Client::Compression m_compressionType;
//    quint16 m_height;
//    quint16 m_width;
//    quint8 m_depth;
//    quint8 m_imageNumber;
//};

/// @obsolete This is now unused. Content is queried by the Core when it receives the GetContentAction JSON data from the backend
/// Not really a content action like the others
/// @todo Somehow implement timeout for this Action!!
class GetContentAction : public ContentAction
{
    Q_OBJECT
public:
    GetContentAction(const QMap<QString, QVariant> &action);

//signals:
//    void newContent(QVariant data);
//    void newRules(QVariant data);

public slots:
    virtual void run() {qDebug() << QTime::currentTime().toString("HH:mm:ss.zzz") << ":" << "ERROR! GetContentAction doesn't have it's own handler!";}

private:
    GetContentAction();
//    void setInterfaceObjects(BackendRESTConnection *backend)
//    {
//        m_backend = backend;
//    }

//    void setCurrentSerialNum(const quint16 serialNumber)
//    {
//        m_currentSerNum = serialNumber;
//    }

//    void backendNewContentCallback(QVariant data);
//    void backendNewRulesCallback(QVariant data);

//protected:
//    BackendRESTConnection *m_backend;
//    quint16 m_currentSerNum;

};


class ImageUploadAction : public ContentAction
{
    Q_OBJECT
    /// Upload an image to a device
public:
    ImageUploadAction();
    ImageUploadAction(const QMap<QString, QVariant> &action);

    quint16 imageHeight() const
    {
        return m_height;
    }
    quint16 imageWidth()  const
    {
        return m_width;
    }

public slots:
    /// DisplayDevice callback
//    virtual void displayDeviceResult(bool status);
    /// Action handler
    virtual void run();

protected:
    QByteArray m_imageData;
    Client::Compression m_compressionType;
    quint16 m_height;
    quint16 m_width;
    quint8 m_depth;
    quint8 m_imageNumber;
};



class FontUploadAction : public ContentAction
{
    Q_OBJECT
    /// Upload Font data to a device
public:
    FontUploadAction();
    FontUploadAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    quint8 m_fontNumber;
    quint8 m_fontCount;
    quint8 m_fontWidth;
    quint8 m_fontHeight;
    quint8 m_asciiIndexOffset;
    QByteArray m_fontData;
};

class TextPlaceholderUploadAction : public ContentAction
{
    Q_OBJECT
    /// Upload Text Placeholder data to a device
public:
    TextPlaceholderUploadAction();
    TextPlaceholderUploadAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    quint8  m_textPHNumber;
    quint16 m_x;
    quint16 m_y;
    quint8  m_orientation;
    quint8  m_fontNumber;
    quint16 m_maxTextLength;
};

class ImagePlaceholderUploadAction : public ContentAction
{
    Q_OBJECT
    /// Upload Image Placeholder data to a device
public:
    ImagePlaceholderUploadAction();
    ImagePlaceholderUploadAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    quint8  m_imagePHNumber;
    quint16 m_x;
    quint16 m_y;
    quint16 m_width;
    quint16 m_height;
    quint8  m_orientation;
};

class TextUploadAction : public ContentAction
{
    Q_OBJECT
    /// Upload Text data to a device
public:
    TextUploadAction();
    TextUploadAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    quint8     m_textNumber;
    QByteArray m_textData;
};

class LayoutUploadAction : public ContentAction
{
    Q_OBJECT
public:
    LayoutUploadAction();
    LayoutUploadAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    quint8     m_layoutNumber;
    QByteArray m_placeholders;
};

class ScreenUploadAction : public ContentAction
{
    Q_OBJECT
public:
    ScreenUploadAction();
    ScreenUploadAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    quint8     m_screenNumber;
    quint8     m_layoutNumber;
    bool       m_textsUsed;
    quint8     m_textNumber;
    QByteArray m_imageNumbers;
};
*/

#endif // CONTENTACTIONS_H
