/// ======================================================================
///
/// Copyright (C) 2013, Agaidi Oy
/// All Rights Reserved
///
/// =======================================================================
///
/// @file       apactions.h
/// @author     Matti Nordström / AGAIDI Oy
/// @version    V1.1
/// @date       30 April 2013
/// @brief      AP Action base class & (most) subclasses
/// @ingroup    Action
///
/// =======================================================================

#ifndef APACTION_H
#define APACTION_H

#include "action.h"
#include "backendrestconnection.h"

class ApAction : public Action
{
    Q_OBJECT
public:
    ApAction(const QMap<QString, QVariant> &actionData);

    bool operator==(const ApAction &other)
    {
#if defined(Q_WS_WIN32)
        return Action::operator ==((const Action&)other);
#else
        return Action::operator==(dynamic_cast<const Action&>(other));
#endif
    }

    void setBackendObjectPointer(BackendRestConnection *backend)
    {
        m_backend = backend;
    }
protected:
    BackendRestConnection *m_backend;
};


class ResetApAction : public ApAction
{
    Q_OBJECT
public:
    ResetApAction(const QMap<QString, QVariant> &actionData);

public slots:
    void run();
};


class GetContentAction : public ApAction
{
    Q_OBJECT
public:
    GetContentAction(const QMap<QString, QVariant> &actionData, quint16 latestContentNum);

public slots:
    void run();
    void contentReceived();

private:
    quint16 m_latestContentNum;
};

class GetParametersAction : public ApAction
{
    Q_OBJECT
public:
    GetParametersAction(const QMap<QString, QVariant> &actionData);

public slots:
    void run();
    void parametersReceived();
};
#endif //APACTION_H
