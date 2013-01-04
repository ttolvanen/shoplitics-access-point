#ifndef BEACONACTIONS_H
#define BEACONACTIONS_H

#include "action.h"

class ResetBeaconAction : public Action
{
    Q_OBJECT
public:
    ResetBeaconAction();
    ResetBeaconAction(const QMap<QString, QVariant> &action);

public slots:
    void run();

};

#endif // BEACONACTIONS_H
