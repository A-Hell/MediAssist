#pragma once

#include <QWidget>

class QButtonGroup;
class QComboBox;
class QLabel;
class QPushButton;
class QResizeEvent;
class QScrollArea;
class HospitalSystem;

namespace MediAssistUi
{
class DsaCanvasWidget;
}

class DataVisualizationPage : public QWidget
{
    Q_OBJECT

public:
    explicit DataVisualizationPage(HospitalSystem& hospital, QWidget* parent = nullptr);
    ~DataVisualizationPage() override = default;

    void refresh();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onModelTabChanged(int index);
    void onDepartmentChanged();
    void onTraversalModeChanged(int mode);
    void onFitToggled(bool checked);
    void onZoomIn();
    void onZoomOut();
    void onZoomReset();

private:
    void setupUi();
    void populateDepartments();
    void updateControlsVisibility();
    void syncCanvasViewport();
    void centerBstRoot();

    HospitalSystem& m_hospital;
    QButtonGroup* m_modelGroup;
    QComboBox* m_departmentCombo;
    QPushButton* m_bfsButton;
    QPushButton* m_dfsButton;
    QPushButton* m_clearTraceButton;
    QPushButton* m_fitButton;
    QPushButton* m_zoomOutButton;
    QPushButton* m_zoomResetButton;
    QPushButton* m_zoomInButton;
    QLabel* m_summaryLabel;
    QScrollArea* m_scrollArea;
    MediAssistUi::DsaCanvasWidget* m_canvas;
};
