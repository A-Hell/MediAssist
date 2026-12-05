#ifndef FLOW_LAYOUT_H
#define FLOW_LAYOUT_H

#include <algorithm>
#include <QLayout>
#include <QRect>
#include <QStyle>
#include <QVector>
#include <QWidget>

// Wrapping flow layout that keeps controls on one row when space permits and wraps cleanly otherwise.
class FlowLayout : public QLayout
{
public:
    explicit FlowLayout(QWidget* parent = nullptr, int margin = -1, int hSpacing = -1, int vSpacing = -1)
        : QLayout(parent)
        , m_hSpace(hSpacing)
        , m_vSpace(vSpacing)
    {
        if (margin >= 0)
        {
            setContentsMargins(margin, margin, margin, margin);
        }
    }

    ~FlowLayout() override
    {
        while (QLayoutItem* item = takeAt(0))
        {
            delete item;
        }
    }

    void addItem(QLayoutItem* item) override { m_items.append(item); }
    int count() const override { return m_items.size(); }
    QLayoutItem* itemAt(int index) const override { return m_items.value(index); }

    QLayoutItem* takeAt(int index) override
    {
        if (index >= 0 && index < m_items.size())
        {
            return m_items.takeAt(index);
        }
        return nullptr;
    }

    Qt::Orientations expandingDirections() const override { return {}; }
    bool hasHeightForWidth() const override { return true; }

    int heightForWidth(int width) const override
    {
        return doLayout(QRect(0, 0, width, 0), true);
    }

    QSize minimumSize() const override
    {
        QSize size;
        for (const QLayoutItem* item : m_items)
        {
            if (item && item->widget() && item->widget()->isHidden())
            {
                continue;
            }
            size = size.expandedTo(item->minimumSize());
        }
        const QMargins margins = contentsMargins();
        size += QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
        return size;
    }

    QSize sizeHint() const override
    {
        int totalWidth = 0;
        int maxHeight = 0;
        const int spaceX = horizontalSpacing();
        int visibleCount = 0;
        for (const QLayoutItem* item : m_items)
        {
            if (!item || (item->widget() && item->widget()->isHidden()))
            {
                continue;
            }
            const QSize sh = item->sizeHint();
            totalWidth += sh.width();
            maxHeight = std::max(maxHeight, sh.height());
            ++visibleCount;
        }
        if (visibleCount > 1)
        {
            totalWidth += spaceX * (visibleCount - 1);
        }
        const QMargins margins = contentsMargins();
        return QSize(totalWidth + margins.left() + margins.right(),
                     maxHeight + margins.top() + margins.bottom());
    }

    void setGeometry(const QRect& rect) override
    {
        QLayout::setGeometry(rect);
        doLayout(rect, false);
    }

private:
    int horizontalSpacing() const
    {
        return (m_hSpace >= 0) ? m_hSpace : smartSpacing(QStyle::PM_LayoutHorizontalSpacing);
    }

    int verticalSpacing() const
    {
        return (m_vSpace >= 0) ? m_vSpace : smartSpacing(QStyle::PM_LayoutVerticalSpacing);
    }

    int smartSpacing(QStyle::PixelMetric pm) const
    {
        QObject* p = parent();
        if (!p)
        {
            return 8;
        }
        if (p->isWidgetType())
        {
            auto* pw = static_cast<QWidget*>(p);
            return pw->style()->pixelMetric(pm, nullptr, pw);
        }
        return static_cast<QLayout*>(p)->spacing();
    }

    int doLayout(const QRect& rect, bool testOnly) const
    {
        const QMargins margins = contentsMargins();
        const QRect effectiveRect = rect.adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
        int x = effectiveRect.x();
        int y = effectiveRect.y();
        int lineHeight = 0;

        for (QLayoutItem* item : m_items)
        {
            if (!item)
            {
                continue;
            }
            QWidget* wid = item->widget();
            if (wid && wid->isHidden())
            {
                continue;
            }

            const int spaceX = horizontalSpacing();
            const int spaceY = verticalSpacing();
            const QSize itemSize = item->sizeHint();

            int nextX = x + itemSize.width() + spaceX;
            if (nextX - spaceX > effectiveRect.right() && lineHeight > 0)
            {
                x = effectiveRect.x();
                y = y + lineHeight + spaceY;
                nextX = x + itemSize.width() + spaceX;
                lineHeight = 0;
            }

            if (!testOnly)
            {
                item->setGeometry(QRect(QPoint(x, y), itemSize));
            }

            x = nextX;
            lineHeight = std::max(lineHeight, itemSize.height());
        }

        return y + lineHeight - rect.y() + margins.bottom();
    }

    QVector<QLayoutItem*> m_items;
    int m_hSpace;
    int m_vSpace;
};

// Transparent widget wrapper that exposes FlowLayout's height-for-width to parent layouts.
class FlowWidget : public QWidget
{
public:
    explicit FlowWidget(QWidget* parent = nullptr, int hSpacing = 8, int vSpacing = 8)
        : QWidget(parent)
        , m_flowLayout(new FlowLayout(this, 0, hSpacing, vSpacing))
    {
        QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        setSizePolicy(policy);
        setAutoFillBackground(false);
    }

    FlowLayout* flowLayout() const { return m_flowLayout; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override { return m_flowLayout->heightForWidth(width); }
    QSize sizeHint() const override { return m_flowLayout->sizeHint(); }
    QSize minimumSizeHint() const override { return m_flowLayout->minimumSize(); }

private:
    FlowLayout* m_flowLayout;
};

#endif // FLOW_LAYOUT_H
