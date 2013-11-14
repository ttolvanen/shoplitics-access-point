/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       isfbaction.h
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       22 May 2013
/// @brief      Action(s) used to read & write local & remote ISFB files
/// @ingroup    Action
///
/// =======================================================================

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
    IsfbAction(const QString &actionId, const QString &apId, const quint8 fileId, const QByteArray &data);                           ///< For local write Actions
    IsfbAction(const QString &actionId, const QString &apId, const quint8 fileId);                                                   ///< For local read Actions
    IsfbAction(const QString &actionId, const QString &apId, const QString &targetId, const quint8 fileId, const QByteArray &data);  ///< For remote write Actions
    IsfbAction(const QString &actionId, const QString &apId, const QString &targetId, const quint8 fileId);                          ///< For remote read Actions
    QVariantMap toMap() const;

    bool operator==(IsfbAction const &other)
    {
#if defined(Q_WS_WIN32)
        return ClientAction::operator ==((const ClientAction&)other)
#else
        return ClientAction::operator==(dynamic_cast<const ClientAction&>(other))
#endif
            && this->m_fileId           == other.m_fileId
            && this->m_isfbActionType   == other.m_isfbActionType
            && this->m_remoteIsfbAction == other.m_remoteIsfbAction
            && this->m_data             == other.m_data;
    }

    QByteArray payload() const
    {
        return m_data;
    }

    quint8 fileId() const
    {
        return m_fileId;
    }

signals:
    void readResult(quint8 fileId, const QByteArray &data); /// @todo Add tag & Action ID(s)?

public slots:
    void run();

private slots:
    void readResult(QString tagId, quint8 rssi, quint8 fileId, quint8 offset, QByteArray data);
    void writeResult(QString tagId, quint8 rssi, quint8 fileId, ALP::FileError errorValue);
    void error(Client::ErrorCode errorCode);

private:
    QByteArray       m_data;
    quint8           m_fileId;
    IsfbActionType   m_isfbActionType;
    bool             m_remoteIsfbAction;
};

#endif //ISFBACTION_H
