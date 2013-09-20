#ifndef UITAB_H
#define UITAB_H

#include <QObject>
#include <QPoint>


class UiTab : public QObject
{
Q_OBJECT
public slots:
    /// This method draws the static parts of the tab ui
    virtual void drawBackground() = 0;
    virtual bool input(int) = 0;
    void select()
    {
        m_selected = true;
    }

    void unselect()
    {
        m_selected = false;
    }

    const QByteArray &name() const
    {
        return m_tabName;
    }

    void setName(const QByteArray &name)
    {
        m_tabName = name.left(10);
    }

signals:
    void drawFrame();

protected:
    UiTab()
    {
        m_selected = false;
    }

    UiTab(const QByteArray &name)
    {
        m_selected = false;
        m_tabName  = name.left(10);
    }

    bool m_selected;
    QByteArray m_tabName;
};

#endif // UITAB_H
