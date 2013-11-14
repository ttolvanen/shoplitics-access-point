/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       startrssimeasurementaction.h
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.0
/// @date       14 Jun 2013
/// @brief      Action(s) used to send a
///             MPipe_Agaidi_StartB2BRssiMeasurement message to the GW
/// @ingroup    Action
///
/// =======================================================================


#ifndef STARTRSSIMEASUREMENT_H
#define STARTRSSIMEASUREMENT_H

#include "actions/clientaction.h"
#include "agaidiapimessages.h"

class BeaconRssiMeasurementAction : public ClientAction
{
    Q_OBJECT
public:
    BeaconRssiMeasurementAction(const QString &id, quint16 b2bTime, quint16 b2aTime, quint8 transmissions, quint8 b2bChannel, quint8 b2aChannel, const QString &apID);
    BeaconRssiMeasurementAction(const QMap<QString, QVariant> &actionData);
    ~BeaconRssiMeasurementAction();

    int duration() const;
    QVariantMap toMap() const;

public slots:
    void run();

protected slots:
    void errorHandler(Client::ErrorCode errorCode);
    void actionTimeout();
    void messageHandler(const MPipeMessage &receivedMsg);
private:
    MPipe_Agaidi_StartB2BRssiMeasurement *m_message;
};

#endif // STARTRSSIMEASUREMENT_H
