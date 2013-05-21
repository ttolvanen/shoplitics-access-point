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
        return Action::operator==(dynamic_cast<const Action&>(other));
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
