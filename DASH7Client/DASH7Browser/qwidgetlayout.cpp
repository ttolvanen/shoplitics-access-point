#include "qwidgetlayout.h"

QWidgetLayout::QWidgetLayout(QWidget *parent) :
    QWidget(parent)
{
    m_layout = new QHBoxLayout(this);
    m_layout->addStretch();
}

void QWidgetLayout::addWidget(QWidget *widget)
{
    m_widgets.append(widget);
    m_layout->insertWidget(m_layout->count() - 1, widget);  /// We must insert the widget before the spacer
//    m_layout->addWidget(widget);
}

void QWidgetLayout::removeWidget(int index)
{
    /// @todo Should add check to make sure the spacer is not being removed
    m_layout->removeWidget(m_widgets.at(index));
    delete m_widgets.takeAt(index);
}

QWidget* QWidgetLayout::widgetAt(int index)
{
    return m_widgets.at(index);
}

void QWidgetLayout::clear()
{
    for(int i = m_widgets.count() - 1; i >= 0; i--)
    {
        m_layout->removeWidget(m_widgets.at(i));
        delete m_widgets.takeAt(i);
    }
}

int QWidgetLayout::widgetCount() const
{
    return m_widgets.count();
}
