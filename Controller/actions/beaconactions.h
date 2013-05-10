#ifndef BEACONACTIONS_H
#define BEACONACTIONS_H

#include "clientaction.h"

class ResetBeaconAction : public ClientAction
{
    Q_OBJECT
public:
    ResetBeaconAction();
    ResetBeaconAction(const QMap<QString, QVariant> &action);

public slots:
    void run();

    void basicCommunicationShellCommandResult(const QString &tagID, uchar rssi, uchar sourcePort, uchar destinationPort, const QByteArray &data);
    void basicCommunicationError(Client::ErrorCode errorCode);
};

#endif // BEACONACTIONS_H
