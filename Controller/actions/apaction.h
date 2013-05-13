#ifndef APACTION_H
#define APACTION_H

#include "action.h"
#include "backendrestconnection.h"

class ApAction : public Action
{
    Q_OBJECT
public:
    void ApAction();

    bool operator==(const ApAction &other)
    {
        return Action::operator==(qobject_cast<const Action&>(other));
    }

    void setBackendObjectPointer(BackendRestConnection *backend)
    {
        m_backend = backend;
    }
private:
    BackendRestConnection *m_backend;
};


#endif //APACTION_H
