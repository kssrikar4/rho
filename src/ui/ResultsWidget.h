#pragma once

#include "engines/CalculationResult.h"
#include "engines/CalculationSpec.h"
#include "viz/CubeIsosurface.h"

#include <QWidget>
#include <vector>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class QTableWidget;

namespace rho::ui {

class SpectrumPlotWidget;

class ResultsWidget : public QWidget {
    Q_OBJECT

public:
    explicit ResultsWidget(QWidget* parent = nullptr);

    void setResult(const engines::CalculationResult& result,
                   const engines::CalculationSpec& spec);
    void clear();

signals:
    void animateModeRequested(const std::vector<rho::Vec3>& displacements, double amplitude);
    void stopAnimationRequested();
    void isosurfaceRequested(const rho::viz::SurfaceMesh& posMesh,
                             const rho::viz::SurfaceMesh& negMesh,
                             const rho::viz::SurfaceMesh& midMesh);
    void clearIsosurfaceRequested();

private slots:
    void onExportReport();
    void onSavePlot();
    void onFrequencyScaleChanged();
    void onAnimateModeClicked();
    void onSurfaceSelectionChanged();
    void onMoPlotModeChanged();

private:
    void refreshFrequenciesTable();
    void refreshMoPlot();

    engines::CalculationResult m_lastResult;
    engines::CalculationSpec m_lastSpec;
    bool m_hasResult = false;

    QTabWidget* m_tabs = nullptr;
    QLabel* m_summaryLabel = nullptr;
    QTableWidget* m_orbitalTable = nullptr;
    QComboBox* m_moPlotModeCombo = nullptr;
    SpectrumPlotWidget* m_moPlot = nullptr;
    QComboBox* m_surfaceCombo = nullptr;
    QDoubleSpinBox* m_isoSpin = nullptr;
    QTableWidget* m_chargeTable = nullptr;
    QTableWidget* m_freqTable = nullptr;
    QDoubleSpinBox* m_freqScaleSpin = nullptr;
    QDoubleSpinBox* m_ampSpin = nullptr;
    QPushButton* m_animateBtn = nullptr;
    SpectrumPlotWidget* m_irPlot = nullptr;
    SpectrumPlotWidget* m_optPlot = nullptr;
    QTableWidget* m_excitedTable = nullptr;
    SpectrumPlotWidget* m_uvPlot = nullptr;
    SpectrumPlotWidget* m_nciPlot = nullptr;
    SpectrumPlotWidget* m_mdPlot = nullptr;
    QPlainTextEdit* m_rawOutput = nullptr;
};

} // namespace rho::ui
