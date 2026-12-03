#pragma once

#include <algorithm>
#include <cmath>

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QEvent>
#include <QObject>
#include <QScrollBar>
#include <QTimer>
#include <QWheelEvent>

namespace MediAssistUi
{
class SmoothWheelFilter : public QObject
{
public:
    explicit SmoothWheelFilter(QAbstractScrollArea* area)
        : QObject(area)
        , m_area(area)
        , m_timer(new QTimer(this))
        , m_currentPos(0.0)
        , m_targetPos(0.0)
    {
        m_timer->setInterval(12);
        connect(m_timer, &QTimer::timeout, this, &SmoothWheelFilter::onTick);
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (!m_area || watched != m_area->viewport() || event->type() != QEvent::Wheel)
        {
            return QObject::eventFilter(watched, event);
        }

        QWheelEvent* wheelEvent = static_cast<QWheelEvent*>(event);
        if (wheelEvent->modifiers() & Qt::ControlModifier)
        {
            return QObject::eventFilter(watched, event);
        }

        QScrollBar* vBar = m_area->verticalScrollBar();
        if (!vBar || vBar->maximum() <= vBar->minimum())
        {
            return QObject::eventFilter(watched, event);
        }

        const QPoint pixelDelta = wheelEvent->pixelDelta();
        const int angleY = wheelEvent->angleDelta().y();

        double deltaPx = 0.0;
        if (!pixelDelta.isNull() && pixelDelta.y() != 0)
        {
            deltaPx = -pixelDelta.y() * 1.4;
        }
        else if (angleY != 0)
        {
            deltaPx = -(angleY / 120.0) * 135.0;
        }
        else
        {
            return QObject::eventFilter(watched, event);
        }

        if (!m_timer->isActive())
        {
            m_currentPos = static_cast<double>(vBar->value());
            m_targetPos = m_currentPos;
        }

        m_targetPos = std::clamp(
            m_targetPos + deltaPx,
            static_cast<double>(vBar->minimum()),
            static_cast<double>(vBar->maximum())
        );

        if (!m_timer->isActive())
        {
            m_timer->start();
        }

        wheelEvent->accept();
        return true;
    }

private:
    void onTick()
    {
        if (!m_area || !m_area->verticalScrollBar())
        {
            m_timer->stop();
            return;
        }

        QScrollBar* vBar = m_area->verticalScrollBar();
        const double diff = m_targetPos - m_currentPos;

        if (std::abs(diff) < 0.75)
        {
            m_currentPos = m_targetPos;
            vBar->setValue(static_cast<int>(std::lround(m_currentPos)));
            m_timer->stop();
            return;
        }

        m_currentPos += diff * 0.28;
        vBar->setValue(static_cast<int>(std::lround(m_currentPos)));
    }

    QAbstractScrollArea* m_area;
    QTimer* m_timer;
    double m_currentPos;
    double m_targetPos;
};

inline void enableSmoothTableScroll(QAbstractItemView* view)
{
    if (!view)
    {
        return;
    }

    view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    view->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    if (view->verticalScrollBar())
    {
        view->verticalScrollBar()->setSingleStep(28);
    }
    if (view->horizontalScrollBar())
    {
        view->horizontalScrollBar()->setSingleStep(28);
    }

    view->viewport()->installEventFilter(new SmoothWheelFilter(view));
}
} // namespace MediAssistUi

