/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       vpnaction.h
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       30 April 2013
/// @brief      VpnAction class
/// @ingroup    Action
///
/// =======================================================================


#ifndef VPNACTION_H
#define VPNACTION_H

#include <QNetworkInterface>
#include <QCoreApplication>
#include "apactions.h"

class VpnAction : public ApAction
{
    Q_OBJECT
public:
    VpnAction(const QMap<QString, QVariant> &actionData);
    
signals:
    void vpnConnected(const QString &ip) const;
    void vpnDisconnected();
        
public slots:
    void run();

private:
    bool checkForConnection(const QString &interfaceName) const;

    bool m_connect;
    int m_maxWait;
    
};

#endif // VPNACTION_H
