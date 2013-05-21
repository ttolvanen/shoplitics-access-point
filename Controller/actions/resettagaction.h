#ifndef RESETTAGACTION_H
#define RESETTAGACTION_H

#include "actions/clientaction.h"

class ResetTagAction : public ClientAction
{
    Q_OBJECT
public:
    ResetTagAction(const QMap<QString, QVariant> &actionData);

    int resetCount() const
    {
        return m_resetCount;
    }

    int incrementResetCount()
    {
        m_state = Running;
        return ++m_resetCount;
    }

    void setDone();

public slots:
    QString vid();
    
private:
    int m_resetCount;

    void run() {}
};

#endif // RESETTAGACTION_H
