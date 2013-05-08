#ifndef ISFBACTION_H
#define ISFBACTION_H

#include "clientaction.h"

class IsfbAction : public ClientAction
{
    Q_OBJECT
public:
    enum IsfbActionType
    {
        ReadAction  = 0,
        WriteAction = 1
    };

    IsfbAction(const QMap<QString, QVariant> &actionData);
    QVariantMap toMap() const;

    bool operator==(IsfbAction const &other)
    {
        return ClientAction::operator==(qobject_cast<const ClientAction&>(other)) 
            && this->m_fileId           == other.m_fileId
            && this->m_isfbActionType   == other.m_isfbActionType
            && this->m_remoteIsfbAction == other.m_remoteIsfbAction
            && this->m_data             == other.m_data;
    }

signals:
    void readResult(quint8 fileId, const QByteArray &data); /// @todo Add tag & Action ID(s)?

public slots:
    void run();

private slots:
    void readResult(QString tagId, quint8 rssi, quint8 fileId, quint8 offset, QByteArray data);
    void writeResult(QString tagId, quint8 rssi, quint8 fileId, ALP::FileError errorValue);

private:
    QByteArray       m_data;
    quint8           m_fileId;
    IsfbActionType   m_isfbActionType;
    bool             m_remoteIsfbAction;
};

#endif //ISFBACTION_H
