#include "DataVisualizationPage.h"
#include "FlowLayout.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include <QApplication>
#include <QButtonGroup>
#include <QColor>
#include <QComboBox>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QPushButton>
#include <QRectF>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSize>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

#include "../../Managers/HospitalSystem.h"

namespace MediAssistUi
{
enum DsaModelKind
{
    ModelHashTable = 0,
    ModelBst = 1,
    ModelMaxHeap = 2,
    ModelQueue = 3,
    ModelGraph = 4
};

enum GraphTraceMode
{
    TraceNone = 0,
    TraceBfs = 1,
    TraceDfs = 2
};

class DsaCanvasWidget : public QWidget
{
public:
    explicit DsaCanvasWidget(HospitalSystem& hospital, QWidget* parent = nullptr)
        : QWidget(parent)
        , m_hospital(hospital)
        , m_model(ModelHashTable)
        , m_departmentId(-1)
        , m_traceMode(TraceNone)
        , m_contentSize(820, 480)
        , m_viewportSize(820, 480)
        , m_fitToView(false)
        , m_manualScale(1.0)
    {
        setMinimumSize(m_contentSize);
    }

    void setState(DsaModelKind model, int departmentId, GraphTraceMode traceMode)
    {
        m_model = model;
        m_departmentId = departmentId;
        m_traceMode = traceMode;
        recomputeContentSize();
        updateScaledGeometry();
        update();
    }

    void setViewportSize(const QSize& size)
    {
        if (size.width() > 50 && size.height() > 50)
        {
            m_viewportSize = size;
            updateScaledGeometry();
            update();
        }
    }

    void setFitToView(bool fit)
    {
        m_fitToView = fit;
        updateScaledGeometry();
        update();
    }

    bool isFitToView() const { return m_fitToView; }

    void setManualScale(double scale)
    {
        m_fitToView = false;
        m_manualScale = std::clamp(scale, 0.30, 2.25);
        updateScaledGeometry();
        update();
    }

    double effectiveScale() const
    {
        if (!m_fitToView || m_contentSize.width() <= 0 || m_contentSize.height() <= 0)
        {
            return m_manualScale;
        }

        const double sx = static_cast<double>(m_viewportSize.width() - 12) / static_cast<double>(m_contentSize.width());
        const double sy = static_cast<double>(m_viewportSize.height() - 12) / static_cast<double>(m_contentSize.height());
        return std::clamp(std::min(sx, sy), 0.25, 1.40);
    }

    QString summaryText() const { return m_summaryText; }

    double bstRootContentX() const
    {
        const vector<BST::NodeSnapshot> nodes = m_hospital.getAppointmentBstSnapshot();
        if (nodes.empty())
        {
            return m_contentSize.width() * 0.5;
        }
        vector<QPointF> pos(nodes.size());
        int orderCounter = 0;
        assignBstPositions(nodes, 0, 0, orderCounter, pos);
        return pos[0].x();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const bool isDark = qApp && qApp->property("mediassistDarkTheme").toBool();
        const QColor bgColor = isDark ? QColor(QStringLiteral("#131B26")) : QColor(QStringLiteral("#F8FAFC"));
        const QColor cardBg = isDark ? QColor(QStringLiteral("#1B2635")) : QColor(QStringLiteral("#FFFFFF"));
        const QColor borderCol = isDark ? QColor(QStringLiteral("#2D3E52")) : QColor(QStringLiteral("#CBD5E1"));
        const QColor textPrimary = isDark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#0F172A"));
        const QColor textMuted = isDark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#64748B"));
        const QColor accentTeal = isDark ? QColor(QStringLiteral("#2DD4BF")) : QColor(QStringLiteral("#0D9488"));
        const QColor accentBlue = isDark ? QColor(QStringLiteral("#60A5FA")) : QColor(QStringLiteral("#2563EB"));
        const QColor accentRed = isDark ? QColor(QStringLiteral("#F87171")) : QColor(QStringLiteral("#DC2626"));
        const QColor accentAmber = isDark ? QColor(QStringLiteral("#FBBF24")) : QColor(QStringLiteral("#D97706"));

        p.fillRect(rect(), bgColor);

        const double scale = effectiveScale();
        p.save();
        if (m_fitToView)
        {
            const double drawnW = m_contentSize.width() * scale;
            const double drawnH = m_contentSize.height() * scale;
            const double offsetX = std::max(0.0, (width() - drawnW) * 0.5);
            const double offsetY = std::max(0.0, (height() - drawnH) * 0.5);
            p.translate(offsetX, offsetY);
        }
        p.scale(scale, scale);

        switch (m_model)
        {
        case ModelHashTable:
            drawHashTable(p, cardBg, borderCol, textPrimary, textMuted, accentTeal, accentAmber);
            break;
        case ModelBst:
            drawBst(p, cardBg, borderCol, textPrimary, textMuted, accentTeal, accentBlue, accentRed, accentAmber);
            break;
        case ModelMaxHeap:
            drawMaxHeap(p, cardBg, borderCol, textPrimary, textMuted, accentRed, accentTeal);
            break;
        case ModelQueue:
            drawQueue(p, cardBg, borderCol, textPrimary, textMuted, accentBlue, accentTeal);
            break;
        case ModelGraph:
            drawGraph(p, cardBg, borderCol, textPrimary, textMuted, accentTeal, accentAmber);
            break;
        }

        p.restore();
    }

private:
    void updateScaledGeometry()
    {
        if (m_fitToView)
        {
            setMinimumSize(std::max(320, m_viewportSize.width() - 4), std::max(240, m_viewportSize.height() - 4));
            return;
        }

        const int w = static_cast<int>(std::ceil(m_contentSize.width() * m_manualScale));
        const int h = static_cast<int>(std::ceil(m_contentSize.height() * m_manualScale));
        setMinimumSize(std::max(320, w), std::max(240, h));
    }

    void recomputeContentSize()
    {
        if (m_model == ModelHashTable)
        {
            const vector<vector<Patient>> buckets = m_hospital.getPatientHashBuckets();
            int maxChain = 1;
            int total = 0;
            for (const auto& b : buckets)
            {
                maxChain = std::max(maxChain, static_cast<int>(b.size()));
                total += static_cast<int>(b.size());
            }
            const int w = std::max(780, 170 + maxChain * 195 + 90);
            const int h = std::max(460, 40 + static_cast<int>(buckets.size()) * 46);
            m_contentSize = QSize(w, h);
            m_summaryText = QStringLiteral("HashTable<Patient>  |  Capacity: %1 buckets  |  Stored: %2  |  Load Factor: %3  |  Hash: id % %1")
                .arg(buckets.size())
                .arg(total)
                .arg(buckets.empty() ? QStringLiteral("0.00") : QString::number(static_cast<double>(total) / buckets.size(), 'f', 2));
        }
        else if (m_model == ModelBst)
        {
            const vector<BST::NodeSnapshot> nodes = m_hospital.getAppointmentBstSnapshot();
            const int n = static_cast<int>(nodes.size());
            const int depth = computeBstDepth(nodes, 0);
            const int w = std::max(840, std::max(1, n) * 114 + 80);
            const int h = std::max(460, std::max(1, depth) * 94 + 80);
            m_contentSize = QSize(w, h);
            m_summaryText = QStringLiteral("BST<Appointment>  |  Nodes: %1  |  Height: %2  |  Ordered by: (Date, Time)  |  Saved in Level-Order")
                .arg(n)
                .arg(depth);
        }
        else if (m_model == ModelMaxHeap)
        {
            vector<TriageEntry> heap;
            if (m_departmentId > 0)
            {
                m_hospital.getUrgentHeapArray(m_departmentId, heap);
            }
            const int n = static_cast<int>(heap.size());
            const int levels = (n == 0) ? 1 : static_cast<int>(std::floor(std::log2(static_cast<double>(n)))) + 1;
            const int maxLeaves = 1 << std::max(0, levels - 1);
            const int w = std::max({ 820, maxLeaves * 135 + 80, 56 + n * 100 });
            const int h = std::max(460, levels * 92 + 160);
            m_contentSize = QSize(w, h);

            QString deptName = (m_departmentId > 0) ? QStringLiteral("Dept #%1").arg(m_departmentId) : QStringLiteral("None");
            if (Department* d = m_hospital.findDepartment(m_departmentId))
            {
                deptName = QString::fromStdString(d->getName());
            }
            m_summaryText = QStringLiteral("MaxHeap (Urgent Triage)  |  Department: %1  |  Size: %2  |  Tie-Breaker: ArrivalNumber")
                .arg(deptName)
                .arg(n);
        }
        else if (m_model == ModelQueue)
        {
            vector<WaitingAppointmentInfo> routine;
            if (m_departmentId > 0)
            {
                m_hospital.getRoutineWaitingList(m_departmentId, routine);
            }
            const int n = static_cast<int>(routine.size());
            const int w = std::max(820, 140 + n * 195 + 110);
            m_contentSize = QSize(w, 440);

            QString deptName = (m_departmentId > 0) ? QStringLiteral("Dept #%1").arg(m_departmentId) : QStringLiteral("None");
            if (Department* d = m_hospital.findDepartment(m_departmentId))
            {
                deptName = QString::fromStdString(d->getName());
            }
            m_summaryText = QStringLiteral("FIFO Queue (Routine Triage)  |  Department: %1  |  Waiting: %2  |  Order: First-In, First-Out")
                .arg(deptName)
                .arg(n);
        }
        else
        {
            m_contentSize = QSize(820, 480);
            const vector<Department*> depts = m_hospital.getAllDepartments();
            int edgeCount = 0;
            for (const Department* d : depts)
            {
                edgeCount += static_cast<int>(m_hospital.getConnectedDepartments(d->getDepartmentId()).size());
            }

            if (m_traceMode == TraceNone || m_departmentId <= 0)
            {
                m_summaryText = QStringLiteral("Directed Graph (Department Referrals)  |  Vertices: %1  |  Directed Edges: %2")
                    .arg(depts.size())
                    .arg(edgeCount);
            }
            else
            {
                const vector<int> order = (m_traceMode == TraceBfs)
                    ? m_hospital.getDepartmentBFS(m_departmentId)
                    : m_hospital.getDepartmentDFS(m_departmentId);
                QStringList names;
                for (int id : order)
                {
                    QString nm = QStringLiteral("#%1").arg(id);
                    if (Department* d = m_hospital.findDepartment(id))
                    {
                        nm = QStringLiteral("%1 (%2)").arg(QString::fromStdString(d->getName())).arg(id);
                    }
                    names << nm;
                }
                m_summaryText = QStringLiteral("%1 from #%2:  %3")
                    .arg(m_traceMode == TraceBfs ? QStringLiteral("BFS Order") : QStringLiteral("DFS Order"))
                    .arg(m_departmentId)
                    .arg(names.join(QStringLiteral("  →  ")));
            }
        }
    }

    static int computeBstDepth(const vector<BST::NodeSnapshot>& nodes, int idx)
    {
        if (idx < 0 || idx >= static_cast<int>(nodes.size()))
        {
            return 0;
        }
        return 1 + std::max(
            computeBstDepth(nodes, nodes[idx].leftIndex),
            computeBstDepth(nodes, nodes[idx].rightIndex)
        );
    }

    static void drawArrowHead(QPainter& p, const QPointF& tip, double angleRad, const QColor& color)
    {
        const double size = 8.0;
        QPointF p1 = tip - QPointF(std::cos(angleRad - 0.45) * size, std::sin(angleRad - 0.45) * size);
        QPointF p2 = tip - QPointF(std::cos(angleRad + 0.45) * size, std::sin(angleRad + 0.45) * size);
        QPolygonF poly;
        poly << tip << p1 << p2;
        p.save();
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawPolygon(poly);
        p.restore();
    }

    void drawEmptyState(QPainter& p, const QString& message, const QColor& textMuted)
    {
        p.setPen(textMuted);
        QFont f = p.font();
        f.setPointSize(11);
        p.setFont(f);
        p.drawText(QRectF(0, 0, m_contentSize.width(), m_contentSize.height()), Qt::AlignCenter, message);
    }

    void drawHashTable(QPainter& p, const QColor& cardBg, const QColor& borderCol,
                       const QColor& textPrimary, const QColor& textMuted,
                       const QColor& accentTeal, const QColor& accentAmber)
    {
        const vector<vector<Patient>> buckets = m_hospital.getPatientHashBuckets();
        if (buckets.empty())
        {
            drawEmptyState(p, QStringLiteral("Hash Table has 0 buckets."), textMuted);
            return;
        }

        const int startX = 28;
        const int startY = 24;
        const int rowStep = 44;
        const int bucketW = 84;
        const int bucketH = 34;
        const int nodeW = 165;
        const int nodeH = 34;
        const int gapX = 28;

        for (int i = 0; i < static_cast<int>(buckets.size()); ++i)
        {
            const int y = startY + i * rowStep;
            const bool hasCollision = buckets[i].size() > 1;
            const QColor bucketBorder = hasCollision ? accentAmber : (buckets[i].empty() ? borderCol : accentTeal);

            QRectF bucketRect(startX, y, bucketW, bucketH);
            p.setBrush(cardBg);
            p.setPen(QPen(bucketBorder, hasCollision ? 2.0 : 1.3));
            p.drawRoundedRect(bucketRect, 7, 7);

            p.setPen(textPrimary);
            QFont bf = p.font();
            bf.setBold(true);
            bf.setPointSize(9);
            p.setFont(bf);
            p.drawText(bucketRect, Qt::AlignCenter, QStringLiteral("Bucket [%1]").arg(i));

            double curX = startX + bucketW;
            const double midY = y + bucketH / 2.0;

            if (buckets[i].empty())
            {
                p.setPen(QPen(borderCol, 1.3));
                p.drawLine(QPointF(curX, midY), QPointF(curX + 26, midY));
                p.setPen(textMuted);
                QFont nf = p.font();
                nf.setBold(false);
                nf.setPointSize(9);
                p.setFont(nf);
                p.drawText(QRectF(curX + 32, y, 50, bucketH), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("NULL"));
                continue;
            }

            for (size_t j = 0; j < buckets[i].size(); ++j)
            {
                const Patient& pat = buckets[i][j];
                p.setPen(QPen(accentTeal, 1.5));
                p.drawLine(QPointF(curX, midY), QPointF(curX + gapX - 2, midY));
                drawArrowHead(p, QPointF(curX + gapX, midY), 0.0, accentTeal);

                curX += gapX;
                QRectF nodeRect(curX, y, nodeW, nodeH);
                p.setBrush(cardBg);
                p.setPen(QPen(hasCollision ? accentAmber : accentTeal, 1.5));
                p.drawRoundedRect(nodeRect, 7, 7);

                p.setPen(textPrimary);
                QFont nf = p.font();
                nf.setBold(false);
                nf.setPointSize(9);
                p.setFont(nf);
                const QString label = p.fontMetrics().elidedText(
                    QStringLiteral("#%1  %2").arg(pat.getPatientID()).arg(QString::fromStdString(pat.getName())),
                    Qt::ElideRight,
                    nodeW - 14
                );
                p.drawText(nodeRect.adjusted(7, 0, -7, 0), Qt::AlignVCenter | Qt::AlignLeft, label);

                curX += nodeW;
            }

            p.setPen(QPen(borderCol, 1.3));
            p.drawLine(QPointF(curX, midY), QPointF(curX + 20, midY));
            p.setPen(textMuted);
            p.drawText(QRectF(curX + 25, y, 46, bucketH), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("NULL"));
        }
    }

    void assignBstPositions(const vector<BST::NodeSnapshot>& nodes, int idx, int depth, int& orderCounter,
                            vector<QPointF>& outPos) const
    {
        if (idx < 0 || idx >= static_cast<int>(nodes.size()))
        {
            return;
        }
        assignBstPositions(nodes, nodes[idx].leftIndex, depth + 1, orderCounter, outPos);
        const double x = 75.0 + orderCounter * 112.0;
        const double y = 55.0 + depth * 92.0;
        outPos[idx] = QPointF(x, y);
        orderCounter++;
        assignBstPositions(nodes, nodes[idx].rightIndex, depth + 1, orderCounter, outPos);
    }

    void drawBst(QPainter& p, const QColor& cardBg, const QColor& borderCol,
                 const QColor& textPrimary, const QColor& textMuted,
                 const QColor& accentTeal, const QColor& accentBlue,
                 const QColor& accentRed, const QColor& accentAmber)
    {
        const vector<BST::NodeSnapshot> nodes = m_hospital.getAppointmentBstSnapshot();
        if (nodes.empty())
        {
            drawEmptyState(p, QStringLiteral("Appointment BST is empty."), textMuted);
            return;
        }

        vector<QPointF> pos(nodes.size());
        int orderCounter = 0;
        assignBstPositions(nodes, 0, 0, orderCounter, pos);

        p.setPen(QPen(borderCol, 1.8));
        for (int i = 0; i < static_cast<int>(nodes.size()); ++i)
        {
            if (nodes[i].leftIndex >= 0)
            {
                p.drawLine(pos[i], pos[nodes[i].leftIndex]);
            }
            if (nodes[i].rightIndex >= 0)
            {
                p.drawLine(pos[i], pos[nodes[i].rightIndex]);
            }
        }

        const double nodeW = 104.0;
        const double nodeH = 48.0;
        for (int i = 0; i < static_cast<int>(nodes.size()); ++i)
        {
            const BST::NodeSnapshot& n = nodes[i];
            QColor ring = borderCol;
            if (n.status == "Completed") ring = accentTeal;
            else if (n.status == "Assigned") ring = accentBlue;
            else if (n.status == "Waiting") ring = accentAmber;
            else if (n.status == "Cancelled") ring = accentRed;

            QRectF r(pos[i].x() - nodeW / 2.0, pos[i].y() - nodeH / 2.0, nodeW, nodeH);
            p.setBrush(cardBg);
            p.setPen(QPen(ring, 2.0));
            p.drawRoundedRect(r, 9, 9);

            QFont tf = p.font();
            tf.setBold(true);
            tf.setPointSize(9);
            p.setFont(tf);
            p.setPen(textPrimary);
            p.drawText(QRectF(r.left(), r.top() + 5, r.width(), 18),
                       Qt::AlignCenter,
                       QStringLiteral("Appt #%1").arg(n.appointmentID));

            QFont sf = p.font();
            sf.setBold(false);
            sf.setPointSize(8);
            p.setFont(sf);
            p.setPen(textMuted);
            p.drawText(QRectF(r.left() + 4, r.top() + 24, r.width() - 8, 18),
                       Qt::AlignCenter,
                       QStringLiteral("%1 %2").arg(QString::fromStdString(n.date).mid(5)).arg(QString::fromStdString(n.time)));
        }
    }

    void drawMaxHeap(QPainter& p, const QColor& cardBg, const QColor& borderCol,
                     const QColor& textPrimary, const QColor& textMuted,
                     const QColor& accentRed, const QColor& accentTeal)
    {
        vector<TriageEntry> heap;
        if (m_departmentId > 0)
        {
            m_hospital.getUrgentHeapArray(m_departmentId, heap);
        }

        if (heap.empty())
        {
            drawEmptyState(p, QStringLiteral("No urgent appointments in this department's MaxHeap."), textMuted);
            return;
        }

        const int n = static_cast<int>(heap.size());
        const int levels = static_cast<int>(std::floor(std::log2(static_cast<double>(n)))) + 1;
        const double usableW = std::max(780.0, static_cast<double>(m_contentSize.width()) - 40.0);

        vector<QPointF> pos(n);
        for (int i = 0; i < n; ++i)
        {
            const int lvl = static_cast<int>(std::floor(std::log2(static_cast<double>(i + 1))));
            const int firstInLvl = (1 << lvl) - 1;
            const int posInLvl = i - firstInLvl;
            const int countInLvl = 1 << lvl;
            const double slotW = usableW / static_cast<double>(countInLvl);
            pos[i] = QPointF(20.0 + slotW * (posInLvl + 0.5), 54.0 + lvl * 88.0);
        }

        p.setPen(QPen(borderCol, 1.8));
        for (int i = 0; i < n; ++i)
        {
            const int left = 2 * i + 1;
            const int right = 2 * i + 2;
            if (left < n) p.drawLine(pos[i], pos[left]);
            if (right < n) p.drawLine(pos[i], pos[right]);
        }

        const double nodeW = 116.0;
        const double nodeH = 48.0;
        for (int i = 0; i < n; ++i)
        {
            const TriageEntry& e = heap[i];
            const bool isRoot = (i == 0);
            QRectF r(pos[i].x() - nodeW / 2.0, pos[i].y() - nodeH / 2.0, nodeW, nodeH);
            p.setBrush(cardBg);
            p.setPen(QPen(isRoot ? accentRed : accentTeal, isRoot ? 2.2 : 1.6));
            p.drawRoundedRect(r, 9, 9);

            QFont tf = p.font();
            tf.setBold(true);
            tf.setPointSize(9);
            p.setFont(tf);
            p.setPen(textPrimary);
            p.drawText(QRectF(r.left(), r.top() + 5, r.width(), 18),
                       Qt::AlignCenter,
                       QStringLiteral("Score %1 · #%2").arg(e.triageScore).arg(e.appointmentID));

            QFont sf = p.font();
            sf.setBold(false);
            sf.setPointSize(8);
            p.setFont(sf);
            p.setPen(textMuted);
            p.drawText(QRectF(r.left(), r.top() + 24, r.width(), 18),
                       Qt::AlignCenter,
                       QStringLiteral("idx[%1] · arr#%2").arg(i).arg(e.arrivalOrder));
        }

        const double arrayY = 54.0 + levels * 88.0 + 18.0;
        p.setPen(textMuted);
        QFont lf = p.font();
        lf.setBold(true);
        lf.setPointSize(9);
        p.setFont(lf);
        p.drawText(QPointF(28, arrayY - 8), QStringLiteral("Underlying Array (heap[0..n-1]):"));

        const double cellW = 92.0;
        const double cellH = 42.0;
        for (int i = 0; i < n; ++i)
        {
            QRectF cell(28.0 + i * (cellW + 8.0), arrayY, cellW, cellH);
            p.setBrush(cardBg);
            p.setPen(QPen(i == 0 ? accentRed : borderCol, i == 0 ? 2.0 : 1.3));
            p.drawRoundedRect(cell, 6, 6);

            p.setPen(textPrimary);
            p.drawText(QRectF(cell.left(), cell.top() + 4, cell.width(), 16),
                       Qt::AlignCenter,
                       QStringLiteral("[%1] S:%2").arg(i).arg(heap[i].triageScore));

            QFont sf = p.font();
            sf.setBold(false);
            sf.setPointSize(8);
            p.setFont(sf);
            p.setPen(textMuted);
            p.drawText(QRectF(cell.left(), cell.top() + 22, cell.width(), 16),
                       Qt::AlignCenter,
                       QStringLiteral("Appt #%1").arg(heap[i].appointmentID));
            p.setFont(lf);
        }
    }

    void drawQueue(QPainter& p, const QColor& cardBg, const QColor& borderCol,
                   const QColor& textPrimary, const QColor& textMuted,
                   const QColor& accentBlue, const QColor& accentTeal)
    {
        vector<WaitingAppointmentInfo> routine;
        if (m_departmentId > 0)
        {
            m_hospital.getRoutineWaitingList(m_departmentId, routine);
        }

        if (routine.empty())
        {
            drawEmptyState(p, QStringLiteral("No routine appointments in this department's FIFO Queue."), textMuted);
            return;
        }

        const double startX = 34.0;
        const double midY = m_contentSize.height() / 2.0;
        const double nodeW = 160.0;
        const double nodeH = 74.0;
        const double gapX = 32.0;

        QFont bf = p.font();
        bf.setBold(true);
        bf.setPointSize(9);
        p.setFont(bf);
        p.setPen(accentTeal);
        p.drawText(QRectF(startX, midY - 64, 70, 20), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("FRONT ↓"));

        double curX = startX;
        for (size_t i = 0; i < routine.size(); ++i)
        {
            const WaitingAppointmentInfo& info = routine[i];
            QRectF r(curX, midY - nodeH / 2.0, nodeW, nodeH);

            p.setBrush(cardBg);
            p.setPen(QPen(i == 0 ? accentTeal : accentBlue, i == 0 ? 2.2 : 1.6));
            p.drawRoundedRect(r, 9, 9);

            p.setFont(bf);
            p.setPen(textPrimary);
            p.drawText(QRectF(r.left() + 8, r.top() + 8, r.width() - 16, 18),
                       Qt::AlignLeft | Qt::AlignVCenter,
                       QStringLiteral("Appt #%1").arg(info.appointmentID));

            QFont nf = p.font();
            nf.setBold(false);
            nf.setPointSize(9);
            p.setFont(nf);
            const QString name = p.fontMetrics().elidedText(QString::fromStdString(info.patientName), Qt::ElideRight, static_cast<int>(nodeW - 16));
            p.drawText(QRectF(r.left() + 8, r.top() + 28, r.width() - 16, 18), Qt::AlignLeft | Qt::AlignVCenter, name);

            p.setPen(textMuted);
            p.drawText(QRectF(r.left() + 8, r.top() + 48, r.width() - 16, 18),
                       Qt::AlignLeft | Qt::AlignVCenter,
                       QStringLiteral("Score: %1  ·  Pos #%2").arg(info.triageScore).arg(i + 1));

            if (i + 1 == routine.size())
            {
                p.setFont(bf);
                p.setPen(accentBlue);
                p.drawText(QRectF(curX, midY + nodeH / 2.0 + 8, nodeW, 20), Qt::AlignCenter, QStringLiteral("↑ REAR"));
            }

            p.setPen(QPen(accentBlue, 1.6));
            p.drawLine(QPointF(curX + nodeW, midY), QPointF(curX + nodeW + gapX - 2, midY));
            drawArrowHead(p, QPointF(curX + nodeW + gapX, midY), 0.0, accentBlue);
            curX += nodeW + gapX;
        }

        p.setPen(textMuted);
        p.setFont(bf);
        p.drawText(QRectF(curX + 4, midY - 12, 60, 24), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("NULL"));
    }

    void drawGraph(QPainter& p, const QColor& cardBg, const QColor& borderCol,
                   const QColor& textPrimary, const QColor& textMuted,
                   const QColor& accentTeal, const QColor& accentAmber)
    {
        vector<Department*> depts = m_hospital.getAllDepartments();
        std::sort(depts.begin(), depts.end(), [](const Department* a, const Department* b) {
            return a->getDepartmentId() < b->getDepartmentId();
        });

        if (depts.empty())
        {
            drawEmptyState(p, QStringLiteral("No departments registered in the referral graph."), textMuted);
            return;
        }

        const int n = static_cast<int>(depts.size());
        const QPointF center(m_contentSize.width() / 2.0, m_contentSize.height() / 2.0);
        const double radius = std::min(m_contentSize.width(), m_contentSize.height()) * 0.34;
        const double nodeRadius = 36.0;

        vector<QPointF> pos(n);
        auto indexOfDept = [&](int deptId) -> int {
            for (int i = 0; i < n; ++i)
            {
                if (depts[i]->getDepartmentId() == deptId)
                {
                    return i;
                }
            }
            return -1;
        };

        for (int i = 0; i < n; ++i)
        {
            const double angle = -3.14159265358979323846 / 2.0 + (2.0 * 3.14159265358979323846 * i) / n;
            pos[i] = QPointF(center.x() + radius * std::cos(angle), center.y() + radius * std::sin(angle));
        }

        vector<int> visitRank(n, -1);
        vector<int> parentIdx(n, -1);
        if (m_traceMode != TraceNone && m_departmentId > 0)
        {
            const int startIdx = indexOfDept(m_departmentId);
            if (startIdx >= 0)
            {
                vector<bool> visited(n, false);
                int step = 1;

                if (m_traceMode == TraceBfs)
                {
                    vector<int> queue;
                    visited[startIdx] = true;
                    visitRank[startIdx] = step++;
                    queue.push_back(startIdx);

                    for (size_t q = 0; q < queue.size(); ++q)
                    {
                        const int u = queue[q];
                        const vector<int> neighbors = m_hospital.getConnectedDepartments(depts[u]->getDepartmentId());
                        for (int dstId : neighbors)
                        {
                            const int v = indexOfDept(dstId);
                            if (v >= 0 && !visited[v])
                            {
                                visited[v] = true;
                                parentIdx[v] = u;
                                visitRank[v] = step++;
                                queue.push_back(v);
                            }
                        }
                    }
                }
                else
                {
                    auto dfs = [&](auto& self, int u) -> void {
                        visited[u] = true;
                        visitRank[u] = step++;
                        const vector<int> neighbors = m_hospital.getConnectedDepartments(depts[u]->getDepartmentId());
                        for (int dstId : neighbors)
                        {
                            const int v = indexOfDept(dstId);
                            if (v >= 0 && !visited[v])
                            {
                                parentIdx[v] = u;
                                self(self, v);
                            }
                        }
                    };
                    dfs(dfs, startIdx);
                }
            }
        }

        for (int i = 0; i < n; ++i)
        {
            const int srcId = depts[i]->getDepartmentId();
            const vector<int> neighbors = m_hospital.getConnectedDepartments(srcId);
            for (int dstId : neighbors)
            {
                const int j = indexOfDept(dstId);
                if (j < 0 || i == j)
                {
                    continue;
                }

                const QPointF p1 = pos[i];
                const QPointF p2 = pos[j];
                const QPointF dir = p2 - p1;
                const double len = std::hypot(dir.x(), dir.y());
                if (len < 1.0)
                {
                    continue;
                }

                const QPointF unit(dir.x() / len, dir.y() / len);
                const QPointF perp(-unit.y(), unit.x());
                const QPointF mid = (p1 + p2) * 0.5 + perp * 22.0;

                const QPointF startPt = p1 + unit * nodeRadius;
                const QPointF endPt = p2 - unit * (nodeRadius + 2.0);

                QPainterPath path(startPt);
                path.quadTo(mid, endPt);

                const bool highlighted = (m_traceMode != TraceNone && parentIdx[j] == i);
                const QColor edgeCol = highlighted ? accentAmber : borderCol;
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(edgeCol, highlighted ? 2.4 : 1.3));
                p.drawPath(path);

                const QPointF tangent = endPt - mid;
                const double tipAngle = std::atan2(tangent.y(), tangent.x());
                drawArrowHead(p, endPt, tipAngle, edgeCol);
            }
        }

        for (int i = 0; i < n; ++i)
        {
            const Department* d = depts[i];
            const bool isStart = (m_traceMode != TraceNone && d->getDepartmentId() == m_departmentId);
            const bool isVisited = (visitRank[i] > 0);

            QColor ring = accentTeal;
            if (isStart) ring = accentAmber;
            else if (isVisited) ring = accentTeal;

            p.setBrush(cardBg);
            p.setPen(QPen(ring, isStart ? 2.8 : 2.0));
            p.drawEllipse(pos[i], nodeRadius, nodeRadius);

            QFont bf = p.font();
            bf.setBold(true);
            bf.setPointSize(9);
            p.setFont(bf);
            p.setPen(textPrimary);
            p.drawText(QRectF(pos[i].x() - nodeRadius, pos[i].y() - 18, nodeRadius * 2, 18),
                       Qt::AlignCenter,
                       QStringLiteral("#%1").arg(d->getDepartmentId()));

            QFont sf = p.font();
            sf.setBold(false);
            sf.setPointSize(8);
            p.setFont(sf);
            const QString shortName = p.fontMetrics().elidedText(QString::fromStdString(d->getName()), Qt::ElideRight, static_cast<int>(nodeRadius * 1.8));
            p.drawText(QRectF(pos[i].x() - nodeRadius + 4, pos[i].y(), nodeRadius * 2 - 8, 18),
                       Qt::AlignCenter,
                       shortName);

            if (isVisited)
            {
                QRectF badge(pos[i].x() + nodeRadius - 14, pos[i].y() - nodeRadius - 2, 20, 20);
                p.setBrush(isStart ? accentAmber : accentTeal);
                p.setPen(Qt::NoPen);
                p.drawEllipse(badge);
                p.setPen(QColor(QStringLiteral("#0F172A")));
                p.setFont(bf);
                p.drawText(badge, Qt::AlignCenter, QString::number(visitRank[i]));
            }
        }
    }

    HospitalSystem& m_hospital;
    DsaModelKind m_model;
    int m_departmentId;
    GraphTraceMode m_traceMode;
    QSize m_contentSize;
    QSize m_viewportSize;
    bool m_fitToView;
    double m_manualScale;
    QString m_summaryText;
};
} // namespace MediAssistUi

DataVisualizationPage::DataVisualizationPage(HospitalSystem& hospital, QWidget* parent)
    : QWidget(parent)
    , m_hospital(hospital)
    , m_modelGroup(nullptr)
    , m_departmentCombo(nullptr)
    , m_bfsButton(nullptr)
    , m_dfsButton(nullptr)
    , m_clearTraceButton(nullptr)
    , m_fitButton(nullptr)
    , m_zoomOutButton(nullptr)
    , m_zoomResetButton(nullptr)
    , m_zoomInButton(nullptr)
    , m_summaryLabel(nullptr)
    , m_scrollArea(nullptr)
    , m_canvas(nullptr)
{
    setupUi();
    refresh();
}

void DataVisualizationPage::setupUi()
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(16);

    // Top model switcher & controls card
    QFrame* toolbarCard = new QFrame(this);
    toolbarCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* toolbarOuter = new QVBoxLayout(toolbarCard);
    toolbarOuter->setContentsMargins(20, 14, 20, 14);
    toolbarOuter->setSpacing(10);

    QHBoxLayout* topRow = new QHBoxLayout();
    topRow->setSpacing(10);

    FlowWidget* tabsFlow = new FlowWidget(toolbarCard, 8, 8);
    m_modelGroup = new QButtonGroup(this);
    m_modelGroup->setExclusive(true);

    const QStringList labels = {
        QStringLiteral("Hash Table (Patients)"),
        QStringLiteral("BST (Appointments)"),
        QStringLiteral("Max-Heap (Urgent)"),
        QStringLiteral("FIFO Queue (Routine)"),
        QStringLiteral("Directed Graph (Referrals)")
    };

    for (int i = 0; i < labels.size(); ++i)
    {
        QPushButton* tab = new QPushButton(labels[i], tabsFlow);
        tab->setObjectName(QStringLiteral("dsaTabButton"));
        tab->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        tab->setCheckable(true);
        tab->setChecked(i == 0);
        tab->setCursor(Qt::PointingHandCursor);
        m_modelGroup->addButton(tab, i);
        tabsFlow->flowLayout()->addWidget(tab);
    }
    connect(m_modelGroup, &QButtonGroup::idClicked, this, &DataVisualizationPage::onModelTabChanged);
    topRow->addWidget(tabsFlow, 1);

    QPushButton* refreshBtn = new QPushButton(QStringLiteral("Refresh"), toolbarCard);
    refreshBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    refreshBtn->setCursor(Qt::PointingHandCursor);
    connect(refreshBtn, &QPushButton::clicked, this, &DataVisualizationPage::refresh);
    topRow->addWidget(refreshBtn, 0, Qt::AlignTop);

    toolbarOuter->addLayout(topRow);

    // Second row: summary + contextual model controls (Zoom/Fit for BST, Dept/Trace for Heap/Queue/Graph)
    QHBoxLayout* secondRow = new QHBoxLayout();
    secondRow->setSpacing(10);

    m_summaryLabel = new QLabel(toolbarCard);
    m_summaryLabel->setObjectName(QStringLiteral("cardDescription"));
    m_summaryLabel->setWordWrap(true);
    m_summaryLabel->setMinimumWidth(200);
    secondRow->addWidget(m_summaryLabel, 1, Qt::AlignVCenter);

    FlowWidget* controlsFlow = new FlowWidget(toolbarCard, 8, 8);
    QSizePolicy controlsPolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    controlsPolicy.setHeightForWidth(true);
    controlsFlow->setSizePolicy(controlsPolicy);

    m_departmentCombo = new QComboBox(controlsFlow);
    m_departmentCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_departmentCombo->setMinimumWidth(195);
    m_departmentCombo->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    connect(m_departmentCombo, &QComboBox::currentIndexChanged, this, &DataVisualizationPage::onDepartmentChanged);
    controlsFlow->flowLayout()->addWidget(m_departmentCombo);

    m_bfsButton = new QPushButton(QStringLiteral("Trace BFS"), controlsFlow);
    m_bfsButton->setObjectName(QStringLiteral("deptTabButton"));
    m_bfsButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_bfsButton->setCheckable(true);
    m_bfsButton->setCursor(Qt::PointingHandCursor);
    connect(m_bfsButton, &QPushButton::clicked, this, [this]() { onTraversalModeChanged(MediAssistUi::TraceBfs); });
    controlsFlow->flowLayout()->addWidget(m_bfsButton);

    m_dfsButton = new QPushButton(QStringLiteral("Trace DFS"), controlsFlow);
    m_dfsButton->setObjectName(QStringLiteral("deptTabButton"));
    m_dfsButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_dfsButton->setCheckable(true);
    m_dfsButton->setCursor(Qt::PointingHandCursor);
    connect(m_dfsButton, &QPushButton::clicked, this, [this]() { onTraversalModeChanged(MediAssistUi::TraceDfs); });
    controlsFlow->flowLayout()->addWidget(m_dfsButton);

    m_clearTraceButton = new QPushButton(QStringLiteral("Clear"), controlsFlow);
    m_clearTraceButton->setProperty("variant", QStringLiteral("secondary"));
    m_clearTraceButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_clearTraceButton->setCursor(Qt::PointingHandCursor);
    connect(m_clearTraceButton, &QPushButton::clicked, this, [this]() { onTraversalModeChanged(MediAssistUi::TraceNone); });
    controlsFlow->flowLayout()->addWidget(m_clearTraceButton);

    m_fitButton = new QPushButton(QStringLiteral("Fit"), controlsFlow);
    m_fitButton->setObjectName(QStringLiteral("deptTabButton"));
    m_fitButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_fitButton->setCheckable(true);
    m_fitButton->setCursor(Qt::PointingHandCursor);
    connect(m_fitButton, &QPushButton::toggled, this, &DataVisualizationPage::onFitToggled);
    controlsFlow->flowLayout()->addWidget(m_fitButton);

    m_zoomOutButton = new QPushButton(QStringLiteral("Zoom -"), controlsFlow);
    m_zoomOutButton->setProperty("variant", QStringLiteral("secondary"));
    m_zoomOutButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_zoomOutButton->setCursor(Qt::PointingHandCursor);
    connect(m_zoomOutButton, &QPushButton::clicked, this, &DataVisualizationPage::onZoomOut);
    controlsFlow->flowLayout()->addWidget(m_zoomOutButton);

    m_zoomResetButton = new QPushButton(QStringLiteral("100%"), controlsFlow);
    m_zoomResetButton->setProperty("variant", QStringLiteral("secondary"));
    m_zoomResetButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_zoomResetButton->setCursor(Qt::PointingHandCursor);
    connect(m_zoomResetButton, &QPushButton::clicked, this, &DataVisualizationPage::onZoomReset);
    controlsFlow->flowLayout()->addWidget(m_zoomResetButton);

    m_zoomInButton = new QPushButton(QStringLiteral("Zoom +"), controlsFlow);
    m_zoomInButton->setProperty("variant", QStringLiteral("secondary"));
    m_zoomInButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_zoomInButton->setCursor(Qt::PointingHandCursor);
    connect(m_zoomInButton, &QPushButton::clicked, this, &DataVisualizationPage::onZoomIn);
    controlsFlow->flowLayout()->addWidget(m_zoomInButton);

    secondRow->addWidget(controlsFlow, 0, Qt::AlignVCenter);
    toolbarOuter->addLayout(secondRow);
    rootLayout->addWidget(toolbarCard);

    // Canvas Card
    QFrame* canvasCard = new QFrame(this);
    canvasCard->setObjectName(QStringLiteral("sectionCard"));
    QVBoxLayout* canvasLayout = new QVBoxLayout(canvasCard);
    canvasLayout->setContentsMargins(14, 14, 14, 14);

    m_scrollArea = new QScrollArea(canvasCard);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);

    m_canvas = new MediAssistUi::DsaCanvasWidget(m_hospital, m_scrollArea);
    m_canvas->installEventFilter(this);
    m_scrollArea->setWidget(m_canvas);

    canvasLayout->addWidget(m_scrollArea, 1);
    rootLayout->addWidget(canvasCard, 1);
}

bool DataVisualizationPage::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_canvas && event->type() == QEvent::Wheel)
    {
        QWheelEvent* wheelEvent = static_cast<QWheelEvent*>(event);
        if ((wheelEvent->modifiers() & Qt::ControlModifier) &&
            m_modelGroup->checkedId() == MediAssistUi::ModelBst)
        {
            const int delta = wheelEvent->angleDelta().y();
            if (delta != 0)
            {
                const double next = m_canvas->effectiveScale() + (delta > 0 ? 0.12 : -0.12);
                m_fitButton->blockSignals(true);
                m_fitButton->setChecked(false);
                m_fitButton->blockSignals(false);
                m_canvas->setManualScale(next);
                wheelEvent->accept();
                return true;
            }
        }
    }

    return QWidget::eventFilter(watched, event);
}

void DataVisualizationPage::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    syncCanvasViewport();
}

void DataVisualizationPage::syncCanvasViewport()
{
    if (m_scrollArea && m_canvas)
    {
        m_canvas->setViewportSize(m_scrollArea->viewport()->size());
    }
}

void DataVisualizationPage::populateDepartments()
{
    const int prevId = m_departmentCombo->currentData().toInt();
    m_departmentCombo->blockSignals(true);
    m_departmentCombo->clear();

    vector<Department*> depts = m_hospital.getAllDepartments();
    std::sort(depts.begin(), depts.end(), [](const Department* a, const Department* b) {
        return a->getDepartmentId() < b->getDepartmentId();
    });

    for (const Department* d : depts)
    {
        m_departmentCombo->addItem(
            QStringLiteral("%1 — %2").arg(d->getDepartmentId()).arg(QString::fromStdString(d->getName())),
            d->getDepartmentId()
        );
    }

    const int restoreIdx = m_departmentCombo->findData(prevId);
    m_departmentCombo->setCurrentIndex(restoreIdx >= 0 ? restoreIdx : 0);
    m_departmentCombo->blockSignals(false);
}

void DataVisualizationPage::updateControlsVisibility()
{
    const int modelId = m_modelGroup->checkedId();
    const bool isBst = (modelId == MediAssistUi::ModelBst);
    const bool needsDept = (modelId == MediAssistUi::ModelMaxHeap || modelId == MediAssistUi::ModelQueue || modelId == MediAssistUi::ModelGraph);
    const bool isGraph = (modelId == MediAssistUi::ModelGraph);

    m_departmentCombo->setVisible(needsDept);
    m_bfsButton->setVisible(isGraph);
    m_dfsButton->setVisible(isGraph);
    m_clearTraceButton->setVisible(isGraph);

    m_fitButton->setVisible(isBst);
    m_zoomOutButton->setVisible(isBst);
    m_zoomResetButton->setVisible(isBst);
    m_zoomInButton->setVisible(isBst);

    if (QWidget* controlsFlow = m_departmentCombo->parentWidget())
    {
        controlsFlow->setVisible(isBst || needsDept);
        controlsFlow->updateGeometry();
    }
}

void DataVisualizationPage::centerBstRoot()
{
    QTimer::singleShot(0, this, [this]() {
        if (!m_scrollArea || !m_canvas || m_modelGroup->checkedId() != MediAssistUi::ModelBst || m_canvas->isFitToView())
        {
            return;
        }
        const double rootX = m_canvas->bstRootContentX() * m_canvas->effectiveScale();
        const int viewW = m_scrollArea->viewport()->width();
        if (QScrollBar* hBar = m_scrollArea->horizontalScrollBar())
        {
            hBar->setValue(static_cast<int>(std::lround(rootX - viewW * 0.5)));
        }
        if (QScrollBar* vBar = m_scrollArea->verticalScrollBar())
        {
            vBar->setValue(0);
        }
    });
}

void DataVisualizationPage::refresh()
{
    populateDepartments();
    updateControlsVisibility();
    syncCanvasViewport();

    const int modelId = std::max(0, m_modelGroup->checkedId());
    const int deptId = m_departmentCombo->currentData().toInt();
    const MediAssistUi::GraphTraceMode traceMode = (modelId == MediAssistUi::ModelGraph)
        ? (m_bfsButton->isChecked() ? MediAssistUi::TraceBfs
           : (m_dfsButton->isChecked() ? MediAssistUi::TraceDfs : MediAssistUi::TraceNone))
        : MediAssistUi::TraceNone;

    m_canvas->setState(static_cast<MediAssistUi::DsaModelKind>(modelId), deptId, traceMode);
    m_summaryLabel->setText(m_canvas->summaryText());

    if (modelId == MediAssistUi::ModelBst && !m_canvas->isFitToView())
    {
        centerBstRoot();
    }
}

void DataVisualizationPage::onModelTabChanged(int modelId)
{
    updateControlsVisibility();
    syncCanvasViewport();

    m_bfsButton->setChecked(false);
    m_dfsButton->setChecked(false);

    // Open at 100% scale by default
    m_fitButton->blockSignals(true);
    m_fitButton->setChecked(false);
    m_fitButton->blockSignals(false);
    m_canvas->setManualScale(1.0);

    const int deptId = m_departmentCombo->currentData().toInt();
    m_canvas->setState(static_cast<MediAssistUi::DsaModelKind>(modelId), deptId, MediAssistUi::TraceNone);
    m_summaryLabel->setText(m_canvas->summaryText());

    if (modelId == MediAssistUi::ModelBst)
    {
        centerBstRoot();
    }
}

void DataVisualizationPage::onDepartmentChanged()
{
    const int modelId = std::max(0, m_modelGroup->checkedId());
    const int deptId = m_departmentCombo->currentData().toInt();
    const MediAssistUi::GraphTraceMode traceMode = m_bfsButton->isChecked()
        ? MediAssistUi::TraceBfs
        : (m_dfsButton->isChecked() ? MediAssistUi::TraceDfs : MediAssistUi::TraceNone);
    m_canvas->setState(static_cast<MediAssistUi::DsaModelKind>(modelId), deptId, traceMode);
    m_summaryLabel->setText(m_canvas->summaryText());
}

void DataVisualizationPage::onTraversalModeChanged(int mode)
{
    m_bfsButton->setChecked(mode == MediAssistUi::TraceBfs);
    m_dfsButton->setChecked(mode == MediAssistUi::TraceDfs);
    const int deptId = m_departmentCombo->currentData().toInt();
    m_canvas->setState(MediAssistUi::ModelGraph, deptId, static_cast<MediAssistUi::GraphTraceMode>(mode));
    m_summaryLabel->setText(m_canvas->summaryText());
}

void DataVisualizationPage::onFitToggled(bool checked)
{
    syncCanvasViewport();
    m_canvas->setFitToView(checked);
}

void DataVisualizationPage::onZoomIn()
{
    const double next = m_canvas->effectiveScale() + 0.15;
    m_fitButton->blockSignals(true);
    m_fitButton->setChecked(false);
    m_fitButton->blockSignals(false);
    m_canvas->setManualScale(next);
}

void DataVisualizationPage::onZoomOut()
{
    const double next = m_canvas->effectiveScale() - 0.15;
    m_fitButton->blockSignals(true);
    m_fitButton->setChecked(false);
    m_fitButton->blockSignals(false);
    m_canvas->setManualScale(next);
}

void DataVisualizationPage::onZoomReset()
{
    m_fitButton->blockSignals(true);
    m_fitButton->setChecked(false);
    m_fitButton->blockSignals(false);
    m_canvas->setManualScale(1.0);
}
