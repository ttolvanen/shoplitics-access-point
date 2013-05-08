#ifndef FIRMWAREACTION_H
#define FIRMWAREACTION_H

#include "clientaction.h"

/// @todo Should we have a single FirmwareAction for the AP FWs & Tag & Beacon FWs? (Probably not...)
class APFirmwareAction : public ClientAction
{
    Q_OBJECT
public:
    APFirmwareAction(const QMap<QString, QVariant> &action);

    QVariantMap toMap() const;

    const QString &firmwareType() const
    {
        return m_firmwareType;
    }

    bool operator==(const APFirmwareAction &other)
    {
        return ClientAction::operator==(qobject_cast<const ClientAction&>(other)) 
            && this->m_firmwareType    == other.m_firmwareType
            && this->m_firmwareVersion == other.m_firmwareVersion;
         // && this->m_firmwareData == other.m_firmwareData; ///< This is commented out for performance's sake
    }
signals:
    void apFirmwareUpdated();

public slots:
    virtual void run();

protected slots:
    void updateGW();
    bool runCC430Programmer(QString &args);
    void updateAP();

private:
    QByteArray  m_firmwareData;
    QString     m_firmwareType;     /// @todo change this into a bool or an enum
    QString     m_firmwareVersion;
};

#endif //FIRMWAREACTION_H
