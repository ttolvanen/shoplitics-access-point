#ifndef ISFBACTION_H
#define ISFBACTION_H

#include "clientaction.h"

class IsfbAction : public ClientAction
{
    Q_OBJECT
public:
    IsfbAction(const QMap<QString, QVariant> &actionData);
    QVariantMap toMap() const;

public slots:
    void run();

private slots:
    void readResult(QString tagId, quint8 rssi, quint8 fileId, quint8 offset, QByteArray data);
    void writeResult(QString tagId, quint8 rssi, quint8 fileId, ALP::FileError errorValue);

private:
    QByteArray   m_data;
    quint8       m_fileId;
    quint8       m_isfbActionType;
    bool         m_remoteIsfbAction;
};

#endif //ISFBACTION_H
