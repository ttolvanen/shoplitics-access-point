#ifndef ACTION_H
#define ACTION_H

#include "controller_conf.h"
#include <qglobal.h>
#include "common.h"
#include "lzg/datacompressor.h"
#include "interfaces.h"
/// @test Used to check if the image was downloaded properly
#include <QImage>

class Action : public QObject
{
    Q_OBJECT
public:
    enum ActionType
    {
        ImageChangeActionType   = 0,
        ISFBWriteActionType     = 1,
        APParameterActionType,

        InvalidType
    };

    Action();
    Action(bool local, quint64 apID, const QString &actionID, const QString &targetID, ActionType actionType);
    Action(const QMap<QString, QVariant> &action);

    virtual ~Action(){}




    const QString &actionID() const {return m_actionID;}
    const quint64 &apID() const {return m_apID;}
    const QString &targetID() const {return m_targetID;}
    const ActionType &type() const {return m_type;}
    bool isDone() const { return m_done; }
    void setDone(bool state) { m_done = state; }
    bool local() const { return m_local; }
    bool broadcast() const { return m_broadcast; }
    void setBroadcast(const bool state) { m_broadcast = state; }
//    void setLocal(bool state) { m_local = state; }


    bool operator==(Action const &other)
    {
        /// Action ID's should always be unique so we shouldn't have to check other parameters(?!) (like apID or targetID)
        if(this->m_actionID == other.m_actionID)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

public slots:

    virtual void run()
    {
        /// Action is done, set m_done variable and emit actionDone signal to inform the Tag object
        m_done = true;
        emit actionDone(m_actionID, m_local);
    }

    void setInterfaceObjects(com::agaidi::BasicCommunication *comm,
                             com::agaidi::DASH7Client *client,
                             com::agaidi::DASH7Endpoint *endpoint,
                             com::agaidi::DASH7Server *server,
                             com::agaidi::DisplayDevice *display)
    {
        m_comm      = comm;
        m_client    = client;
        m_endpoint  = endpoint;
        m_server    = server;
        m_display   = display;
    }

    /// Callback functions (can/should we have all callbacks in this Action base class?)
    void displayDeviceResult(bool status);
    void basicCommunicationMessageSent(bool status);

signals:
    void actionDone(const QString &actionID, bool local);

protected:
    QString m_actionID;
    quint64 m_apID;
    QString m_targetID;
    ActionType m_type;
    bool m_done;
    /// Used to check if the action is running
    /// @todo This should be reset if a timeout/error is received through dbus
    bool m_running;
    int  m_state;
    bool m_local;
    bool m_broadcast;
//    QByteArray m_data;

    /// D-BUS interface object
    com::agaidi::BasicCommunication *m_comm;
    com::agaidi::DASH7Client *m_client;
    com::agaidi::DASH7Endpoint *m_endpoint;
    com::agaidi::DASH7Server *m_server;
    com::agaidi::DisplayDevice *m_display;
};


class ImageUploadAction : public Action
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

/// Upload new default image (screen & index 0) and display it
class ImageChangeAction : public Action
{
    Q_OBJECT
public:
    ImageChangeAction();
    ImageChangeAction(const QMap<QString, QVariant> &action);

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

class FontUploadAction : public Action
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

class TextPlaceholderUploadAction : public Action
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

class ImagePlaceholderUploadAction : public Action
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

class TextUploadAction : public Action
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

class LayoutUploadAction : public Action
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

class ScreenUploadAction : public Action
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

class ScreenShowAction : public Action
{
    Q_OBJECT
public:
    ScreenShowAction();
    ScreenShowAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    quint8 m_screenNumber;
};

class ContentUploadAction : public Action
{
    Q_OBJECT
public:
    ContentUploadAction();
    ContentUploadAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    quint16 m_pktNum;
    quint16 m_totalPktNum;
    Client::ContentDataType m_contentType;
    quint8 m_contentNumber;
    quint16 m_contentSerialNum;
    QByteArray m_contentData;
};

class ContentDeleteAction : public Action
{
    Q_OBJECT
public:
    ContentDeleteAction();
    ContentDeleteAction(const QMap<QString, QVariant> &action);

public slots:
    virtual void run();

protected:
    Client::ContentDataType m_contentType;
    quint8 m_dataNumber;
};

class ISFBWriteAction : public Action
{
    Q_OBJECT
    /// Write (whole?) ISF file
public:
    ISFBWriteAction();
    ISFBWriteAction(bool local, const QString &targetID, ActionType actionType, quint8 fileID, const QByteArray &data, quint64 apID, const QString &actionID);
    ISFBWriteAction(const QMap<QString, QVariant> &action);

public slots:
    /// BasicCommunication write callback
    void writeResult(qulonglong tagID, uchar rssi, uchar fileID, int errorValue);
    /// Action handler
    virtual void run();

private:
    QByteArray m_fileData;
    quint8 m_fileID;
};

class APParameterAction : public Action
{
    Q_OBJECT
public:
    APParameterAction();
    APParameterAction(const QMap<QString, QVariant> &action);

private:

};


#endif // ACTION_H
