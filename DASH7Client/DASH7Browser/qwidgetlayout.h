#ifndef QCHECKBOXFRAME_H
#define QCHECKBOXFRAME_H

#include <QWidget>
#include <QList>
#include <QCheckBox>
#include <QHBoxLayout>

class QWidgetLayout : public QWidget
{
    Q_OBJECT
public:
    explicit QWidgetLayout(QWidget *parent = 0);

    /// @todo: add insertStretch-method
    void addWidget(QWidget* widget);
    void removeWidget(int index);
    QWidget* widgetAt(int index);
    void clear();
    int widgetCount() const;

signals:

public slots:

private:
    QList<QWidget*> m_widgets;
    QHBoxLayout *m_layout;
};

#endif // QCHECKBOXFRAME_H
