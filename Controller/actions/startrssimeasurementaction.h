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

class StartRssiMeasurementAction : public ClientAction
{
    Q_OBJECT
public:
    StartRssiMeasurementAction(const QString &id, quint16 b2bTime, quint16 b2aTime, quint8 transmissions, quint8 b2bChannel, quint8 b2aChannel, const QString &apID);
    StartRssiMeasurementAction(const QMap<QString, QVariant> &actionData);
    ~StartRssiMeasurementAction();

public slots:
    void run();

protected slots:
    void errorHandler(Client::ErrorCode errorCode);
    void actionTimeout();
    void messageHandler(const MPipeMessage &receivedMsg);

//    void measurementEnded();
private:
    MPipe_Agaidi_StartB2BRssiMeasurement *m_message;
//    QTimer *m_measureTimer;     ///< Used to indicate how long we will listen for the measurement responses
};

#endif // STARTRSSIMEASUREMENT_H
