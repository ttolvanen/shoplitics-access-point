#ifndef USERINPUT_H
#define USERINPUT_H

#include <QObject>
#include <QDebug>

class UserInput : public QObject
{
    Q_OBJECT
public:
    explicit UserInput(QObject *parent = 0);

    static void sigTerm(int)
    {
        m_done = true;
    }
signals:
    void quit();
    void input(int key);

public slots:
    void stopInputLoop();

private slots:
    void inputLoop();

private:
    static bool m_done;
};

#endif // USERINPUT_H
