#include "ui/ResultsWidget.h"
#include "core/Units.h"
#include "ui/SpectrumPlotWidget.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFontDatabase>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <utility>
#include <vector>

namespace rho::ui {

ResultsWidget::ResultsWidget(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(4, 4, 4, 4);

    auto* topRow = new QHBoxLayout();
    topRow->addWidget(new QLabel("<b>Calculation Results</b>", this));
    topRow->addStretch();
    auto* savePlotBtn = new QPushButton("Save Plot...", this);
    auto* exportBtn = new QPushButton("Export Report...", this);
    topRow->addWidget(savePlotBtn);
    topRow->addWidget(exportBtn);
    root->addLayout(topRow);

    m_tabs = new QTabWidget(this);

    // Tab 1: Summary & Thermochemistry
    m_summaryLabel = new QLabel("No calculation results yet.", this);
    m_summaryLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_summaryLabel->setWordWrap(true);
    m_summaryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_summaryLabel->setMargin(8);
    m_tabs->addTab(m_summaryLabel, "Summary");

    // Tab 2: Molecular Orbitals & 3D Surfaces
    auto* orbTab = new QWidget(this);
    auto* orbLay = new QVBoxLayout(orbTab);
    auto* surfRow = new QHBoxLayout();
    surfRow->addWidget(new QLabel("3D Surface:", orbTab));
    m_surfaceCombo = new QComboBox(orbTab);
    m_surfaceCombo->addItems({"None", "HOMO", "LUMO", "Electron Density", "NCI (RDG)"});
    surfRow->addWidget(m_surfaceCombo);
    surfRow->addWidget(new QLabel("Isovalue:", orbTab));
    m_isoSpin = new QDoubleSpinBox(orbTab);
    m_isoSpin->setRange(0.001, 2.0);
    m_isoSpin->setSingleStep(0.005);
    m_isoSpin->setDecimals(3);
    m_isoSpin->setValue(0.020);
    surfRow->addWidget(m_isoSpin);
    surfRow->addWidget(new QLabel("Plot:", orbTab));
    m_moPlotModeCombo = new QComboBox(orbTab);
    m_moPlotModeCombo->addItems({"MO Energy Levels", "Total DOS (TDOS)"});
    surfRow->addWidget(m_moPlotModeCombo);
    orbLay->addLayout(surfRow);

    m_orbitalTable = new QTableWidget(orbTab);
    m_orbitalTable->setColumnCount(4);
    m_orbitalTable->setHorizontalHeaderLabels({"MO #", "Label", "Energy (Eh)", "Energy (eV)"});
    m_orbitalTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_moPlot = new SpectrumPlotWidget(orbTab);
    orbLay->addWidget(m_orbitalTable, 1);
    orbLay->addWidget(m_moPlot, 1);
    m_tabs->addTab(orbTab, "Orbitals");

    // Tab 3: Charges
    m_chargeTable = new QTableWidget(this);
    m_chargeTable->setColumnCount(3);
    m_chargeTable->setHorizontalHeaderLabels({"Atom #", "Mulliken (e)", "Löwdin (e)"});
    m_chargeTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_tabs->addTab(m_chargeTable, "Charges");

    // Tab 4: Frequencies & IR Spectrum
    auto* freqTab = new QWidget(this);
    auto* freqLay = new QVBoxLayout(freqTab);
    auto* freqCtrl = new QHBoxLayout();
    freqCtrl->addWidget(new QLabel("Scale:", freqTab));
    m_freqScaleSpin = new QDoubleSpinBox(freqTab);
    m_freqScaleSpin->setRange(0.5, 1.5);
    m_freqScaleSpin->setSingleStep(0.005);
    m_freqScaleSpin->setDecimals(3);
    m_freqScaleSpin->setValue(1.000);
    freqCtrl->addWidget(m_freqScaleSpin);

    freqCtrl->addWidget(new QLabel("Amp:", freqTab));
    m_ampSpin = new QDoubleSpinBox(freqTab);
    m_ampSpin->setRange(0.05, 1.5);
    m_ampSpin->setSingleStep(0.05);
    m_ampSpin->setValue(0.35);
    freqCtrl->addWidget(m_ampSpin);

    m_animateBtn = new QPushButton("Animate Mode", freqTab);
    m_animateBtn->setCheckable(true);
    freqCtrl->addWidget(m_animateBtn);
    freqLay->addLayout(freqCtrl);

    m_freqTable = new QTableWidget(freqTab);
    m_freqTable->setColumnCount(3);
    m_freqTable->setHorizontalHeaderLabels({"Mode #", "Freq (cm⁻¹)", "IR Int (km/mol)"});
    m_freqTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_freqTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_freqTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_irPlot = new SpectrumPlotWidget(freqTab);
    freqLay->addWidget(m_freqTable, 1);
    freqLay->addWidget(m_irPlot, 1);
    m_tabs->addTab(freqTab, "Vibrations / IR");

    // Tab 5: Optimization History
    m_optPlot = new SpectrumPlotWidget(this);
    m_tabs->addTab(m_optPlot, "Opt History");

    // Tab 5: Excited States & UV-Vis
    auto* exTab = new QWidget(this);
    auto* exLay = new QVBoxLayout(exTab);
    m_excitedTable = new QTableWidget(exTab);
    m_excitedTable->setColumnCount(4);
    m_excitedTable->setHorizontalHeaderLabels({"State", "Spin", "Energy (eV)", "λ (nm) / f"});
    m_excitedTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_uvPlot = new SpectrumPlotWidget(exTab);
    exLay->addWidget(m_excitedTable, 1);
    exLay->addWidget(m_uvPlot, 1);
    m_tabs->addTab(exTab, "Excited States");

    m_nciPlot = new SpectrumPlotWidget(this);
    m_tabs->addTab(m_nciPlot, "NCI (RDG)");

    m_mdPlot = new SpectrumPlotWidget(this);
    m_tabs->addTab(m_mdPlot, "MD / RMSD");

    m_rawOutput = new QPlainTextEdit(this);
    m_rawOutput->setReadOnly(true);
    m_rawOutput->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_tabs->addTab(m_rawOutput, "Output Log");

    root->addWidget(m_tabs, 1);

    connect(exportBtn, &QPushButton::clicked, this, &ResultsWidget::onExportReport);
    connect(savePlotBtn, &QPushButton::clicked, this, &ResultsWidget::onSavePlot);
    connect(m_freqScaleSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            &ResultsWidget::onFrequencyScaleChanged);
    connect(m_animateBtn, &QPushButton::clicked, this, &ResultsWidget::onAnimateModeClicked);
    connect(m_surfaceCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &ResultsWidget::onSurfaceSelectionChanged);
    connect(m_isoSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            &ResultsWidget::onSurfaceSelectionChanged);
    connect(m_moPlotModeCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &ResultsWidget::onMoPlotModeChanged);
}

void ResultsWidget::clear() {
    m_hasResult = false;
    m_summaryLabel->setText("No calculation results yet.");
    m_orbitalTable->setRowCount(0);
    m_chargeTable->setRowCount(0);
    m_freqTable->setRowCount(0);
    m_irPlot->clear();
    m_excitedTable->setRowCount(0);
    m_uvPlot->clear();
    m_nciPlot->clear();
    m_mdPlot->clear();
    m_rawOutput->clear();
}

void ResultsWidget::setResult(const engines::CalculationResult& res,
                              const engines::CalculationSpec& spec) {
    m_lastResult = res;
    m_lastSpec = spec;
    m_hasResult = true;

    QString summary;
    summary += QString("<b>Status:</b> %1<br>").arg(res.statusText);
    summary += QString("<b>Engine:</b> %1 %2 | <b>Elapsed:</b> %3 s<br>")
                   .arg(res.engineName, res.engineVersion)
                   .arg(res.elapsedSeconds, 0, 'f', 2);
    if (!res.executionDevice.isEmpty()) {
        summary += QString("<b>Execution Device:</b> %1<br>").arg(res.executionDevice.toHtmlEscaped());
    }
    summary += QString("<b>Method:</b> %1 | <b>Basis:</b> %2<br><br>")
                   .arg(spec.method, spec.basisSet.isEmpty() ? "N/A" : spec.basisSet);

    if (!res.success && !res.errorMessage.isEmpty()) {
        summary += QString("<span style='color:#e53935;'><b>Error:</b> %1</span><br><br>")
                       .arg(res.errorMessage.toHtmlEscaped());
    }

    if (res.totalEnergyHartree.has_value()) {
        const double eh = *res.totalEnergyHartree;
        summary += QString("<b>Total Energy:</b> %1 Eh<br>  (%2 eV | %3 kcal/mol)<br><br>")
                       .arg(eh, 0, 'f', 10)
                       .arg(Units::hartreeToEv(eh), 0, 'f', 6)
                       .arg(Units::hartreeToKcalMol(eh), 0, 'f', 4);
    }

    if (res.homoLumoGapEv.has_value()) {
        summary += QString("<b>HOMO–LUMO Gap:</b> %1 eV<br>").arg(*res.homoLumoGapEv, 0, 'f', 4);
    }
    if (!res.pointGroup.isEmpty()) {
        summary += QString("<b>Point Group:</b> %1<br>").arg(res.pointGroup);
    }
    if (res.dipoleTotalDebye.has_value()) {
        summary += QString("<b>Dipole Moment:</b> %1 Debye<br>").arg(*res.dipoleTotalDebye, 0, 'f', 4);
    }
    if (res.zpeHartree.has_value() || res.gibbsFreeEnergyHartree.has_value()) {
        summary += "<br><b>Thermochemistry:</b><br>";
        if (res.zpeHartree) summary += QString("  ZPE: %1 Eh<br>").arg(*res.zpeHartree, 0, 'f', 6);
        if (res.enthalpyHartree) summary += QString("  Enthalpy (H): %1 Eh<br>").arg(*res.enthalpyHartree, 0, 'f', 6);
        if (res.entropyCalMolK) summary += QString("  Entropy (S): %1 cal/(mol·K)<br>").arg(*res.entropyCalMolK, 0, 'f', 3);
        if (res.gibbsFreeEnergyHartree) summary += QString("  Gibbs Free Energy (G): %1 Eh<br>").arg(*res.gibbsFreeEnergyHartree, 0, 'f', 6);
    }

    m_summaryLabel->setText(summary);

    // Orbitals & DOS
    m_orbitalTable->setRowCount(static_cast<int>(res.orbitalEnergiesHartree.size()));
    for (int i = 0; i < static_cast<int>(res.orbitalEnergiesHartree.size()); ++i) {
        const double eh = res.orbitalEnergiesHartree[static_cast<size_t>(i)];
        const double ev = Units::hartreeToEv(eh);
        QString lbl = "MO";
        if (i == res.homoIndex) lbl = "HOMO";
        else if (i == res.lumoIndex) lbl = "LUMO";
        else if (res.homoIndex >= 0 && i < res.homoIndex) lbl = "Occ";
        else if (res.lumoIndex >= 0 && i > res.lumoIndex) lbl = "Virt";

        m_orbitalTable->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
        m_orbitalTable->setItem(i, 1, new QTableWidgetItem(lbl));
        m_orbitalTable->setItem(i, 2, new QTableWidgetItem(QString::number(eh, 'f', 6)));
        m_orbitalTable->setItem(i, 3, new QTableWidgetItem(QString::number(ev, 'f', 4)));
    }
    refreshMoPlot();

    // Charges
    const size_t nChg = std::max(res.mullikenCharges.size(), res.lowdinCharges.size());
    m_chargeTable->setRowCount(static_cast<int>(nChg));
    for (int i = 0; i < static_cast<int>(nChg); ++i) {
        m_chargeTable->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
        const QString mStr = (i < static_cast<int>(res.mullikenCharges.size()))
                                 ? QString::number(res.mullikenCharges[static_cast<size_t>(i)], 'f', 4)
                                 : "-";
        const QString lStr = (i < static_cast<int>(res.lowdinCharges.size()))
                                 ? QString::number(res.lowdinCharges[static_cast<size_t>(i)], 'f', 4)
                                 : "-";
        m_chargeTable->setItem(i, 1, new QTableWidgetItem(mStr));
        m_chargeTable->setItem(i, 2, new QTableWidgetItem(lStr));
    }

    // Frequencies & IR
    refreshFrequenciesTable();

    // Optimization history
    std::vector<std::pair<double, double>> optSticks;
    if (!res.optEnergiesHartree.empty()) {
        const double minOpt = *std::min_element(res.optEnergiesHartree.begin(),
                                                res.optEnergiesHartree.end());
        for (size_t i = 0; i < res.optEnergiesHartree.size(); ++i) {
            optSticks.emplace_back(static_cast<double>(i + 1),
                                   Units::hartreeToKcalMol(res.optEnergiesHartree[i] - minOpt));
        }
    }
    m_optPlot->setData("Optimization Energy (Relative, kcal/mol)", "Step", "ΔE (kcal/mol)",
                       optSticks, 0.0, 0.0, 0.1, false);

    m_surfaceCombo->setCurrentIndex(0);
    emit clearIsosurfaceRequested();

    // Excited states & UV-Vis
    m_excitedTable->setRowCount(static_cast<int>(res.excitedStates.size()));
    std::vector<std::pair<double, double>> uvSticks;
    for (int i = 0; i < static_cast<int>(res.excitedStates.size()); ++i) {
        const auto& es = res.excitedStates[static_cast<size_t>(i)];
        m_excitedTable->setItem(i, 0, new QTableWidgetItem(QString::number(es.stateIndex)));
        m_excitedTable->setItem(i, 1, new QTableWidgetItem(es.multiplicity));
        m_excitedTable->setItem(i, 2, new QTableWidgetItem(QString::number(es.energyEv, 'f', 4)));
        m_excitedTable->setItem(
            i, 3, new QTableWidgetItem(QString("%1 nm / f=%2").arg(es.wavelengthNm, 0, 'f', 1).arg(es.oscillatorStrength, 0, 'f', 4)));
        if (es.wavelengthNm > 0.0) {
            uvSticks.emplace_back(es.wavelengthNm, std::max(0.0, es.oscillatorStrength));
        }
    }
    m_uvPlot->setData("UV-Vis Absorption Spectrum", "Wavelength (nm)", "Oscillator Strength",
                      uvSticks, 0.0, 0.0, 12.0, false);

    if (!res.nciScatter.empty()) {
        m_nciPlot->setScatterData("Non-Covalent Interaction (NCI / RDG)", "sign(λ₂)ρ (a.u.)", "RDG",
                                  res.nciScatter, -0.06, 0.06, 1.2);
    } else {
        m_nciPlot->clear();
    }

    if (!res.mdRmsdCurve.empty()) {
        m_mdPlot->setData("Molecular Dynamics RMSD", "Time (fs)", "RMSD (Å)",
                          res.mdRmsdCurve, 0.0, 0.0, 0.1, false);
    } else {
        m_mdPlot->clear();
    }

    m_rawOutput->setPlainText(res.rawOutput);
}

void ResultsWidget::onExportReport() {
    if (!m_hasResult) return;
    const QString path = QFileDialog::getSaveFileName(
        this, "Export Calculation Report", "rho_report.md", "Markdown Report (*.md);;Text (*.txt)");
    if (path.isEmpty()) return;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Failed", f.errorString());
        return;
    }

    QString md;
    md += "# rho Calculation Report\n\n";
    md += QString("- **Engine:** %1 %2\n").arg(m_lastResult.engineName, m_lastResult.engineVersion);
    md += QString("- **Method / Basis:** %1 / %2\n").arg(m_lastSpec.method, m_lastSpec.basisSet);
    md += QString("- **Status:** %1\n").arg(m_lastResult.statusText);
    if (m_lastResult.totalEnergyHartree) {
        md += QString("- **Total Energy:** %1 Eh (%2 kcal/mol)\n")
                  .arg(*m_lastResult.totalEnergyHartree, 0, 'f', 10)
                  .arg(Units::hartreeToKcalMol(*m_lastResult.totalEnergyHartree), 0, 'f', 4);
    }
    if (m_lastResult.homoLumoGapEv) {
        md += QString("- **HOMO-LUMO Gap:** %1 eV\n").arg(*m_lastResult.homoLumoGapEv, 0, 'f', 4);
    }
    f.write(md.toUtf8());
}

void ResultsWidget::onSavePlot() {
    SpectrumPlotWidget* activePlot = nullptr;
    const QString tabName = m_tabs->tabText(m_tabs->currentIndex());
    if (tabName.contains("Orbital")) activePlot = m_moPlot;
    else if (tabName.contains("Vibrations")) activePlot = m_irPlot;
    else if (tabName.contains("Opt")) activePlot = m_optPlot;
    else if (tabName.contains("Excited")) activePlot = m_uvPlot;
    else if (tabName.contains("NCI")) activePlot = m_nciPlot;
    else if (tabName.contains("MD")) activePlot = m_mdPlot;

    if (!activePlot) {
        QMessageBox::information(this, "Save Plot",
                                 "Switch to the Orbitals, Vibrations / IR, Opt History, or Excited States tab first.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, "Save Plot", "rho_plot.png", "PNG Image (*.png);;CSV Data (*.csv)");
    if (path.isEmpty()) return;

    const bool ok = path.endsWith(".csv", Qt::CaseInsensitive)
                        ? activePlot->saveAsCsv(path)
                        : activePlot->saveAsPng(path);
    if (!ok) {
        QMessageBox::warning(this, "Save Plot Failed", "Could not write " + path);
    }
}

void ResultsWidget::refreshFrequenciesTable() {
    const double scale = m_freqScaleSpin ? m_freqScaleSpin->value() : 1.0;
    m_freqTable->setRowCount(static_cast<int>(m_lastResult.frequenciesCm1.size()));
    std::vector<std::pair<double, double>> irSticks;

    for (int i = 0; i < static_cast<int>(m_lastResult.frequenciesCm1.size()); ++i) {
        const double rawFreq = m_lastResult.frequenciesCm1[static_cast<size_t>(i)];
        const double freq = rawFreq * scale;
        const bool isImag = (freq < 0.0);

        m_freqTable->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
        auto* fItem = new QTableWidgetItem(
            isImag ? QString("%1 (Imaginary)").arg(freq, 0, 'f', 2) : QString::number(freq, 'f', 2));
        if (isImag) fItem->setForeground(QColor(235, 80, 80));
        m_freqTable->setItem(i, 1, fItem);

        const double inten = (i < static_cast<int>(m_lastResult.irIntensitiesKmMol.size()))
                                 ? m_lastResult.irIntensitiesKmMol[static_cast<size_t>(i)]
                                 : 1.0;
        m_freqTable->setItem(i, 2, new QTableWidgetItem(
            (i < static_cast<int>(m_lastResult.irIntensitiesKmMol.size()))
                ? QString::number(inten, 'f', 2)
                : "-"));

        if (freq > 0.0) {
            irSticks.emplace_back(freq, std::max(0.1, inten));
        }
    }
    m_irPlot->setData("Vibrational Spectrum", "Wavenumber (cm⁻¹)", "Intensity",
                      irSticks, 400.0, 4000.0, 35.0, true);
}

void ResultsWidget::onFrequencyScaleChanged() {
    refreshFrequenciesTable();
}

void ResultsWidget::onAnimateModeClicked() {
    if (!m_animateBtn->isChecked()) {
        m_animateBtn->setText("Animate Mode");
        emit stopAnimationRequested();
        return;
    }
    int row = m_freqTable->currentRow();
    if (row < 0 && !m_lastResult.normalModes.empty()) {
        row = 0;
        m_freqTable->selectRow(0);
    }
    if (row < 0 || row >= static_cast<int>(m_lastResult.normalModes.size())) {
        m_animateBtn->setChecked(false);
        QMessageBox::information(
            this, "Normal Mode Animation",
            "No vibrational normal mode vectors available for this calculation.\n"
            "Run a 'Frequency & Thermochemistry' calculation (xtb or Psi4) first.");
        return;
    }
    m_animateBtn->setText("Stop Animation");
    emit animateModeRequested(m_lastResult.normalModes[static_cast<size_t>(row)], m_ampSpin->value());
}

void ResultsWidget::onMoPlotModeChanged() {
    refreshMoPlot();
}

void ResultsWidget::refreshMoPlot() {
    std::vector<double> moEv;
    moEv.reserve(m_lastResult.orbitalEnergiesHartree.size());
    for (double eh : m_lastResult.orbitalEnergiesHartree) {
        moEv.push_back(Units::hartreeToEv(eh));
    }
    if (!m_moPlotModeCombo || m_moPlotModeCombo->currentIndex() == 0) {
        m_moPlot->setOrbitalLevels(moEv, m_lastResult.homoIndex, m_lastResult.lumoIndex);
        return;
    }
    if (moEv.empty()) {
        m_moPlot->clear();
        return;
    }
    std::vector<std::pair<double, double>> dosSticks;
    dosSticks.reserve(moEv.size());
    double minEv = moEv.front();
    double maxEv = moEv.front();
    for (double e : moEv) {
        dosSticks.emplace_back(e, 1.0);
        minEv = std::min(minEv, e);
        maxEv = std::max(maxEv, e);
    }
    m_moPlot->setData("Total Density of States (TDOS)", "Energy (eV)", "DOS (states/eV)",
                      dosSticks, minEv - 2.0, maxEv + 2.0, 0.5, false);
}

void ResultsWidget::onSurfaceSelectionChanged() {
    const int idx = m_surfaceCombo->currentIndex();
    if (idx <= 0) {
        emit clearIsosurfaceRequested();
        return;
    }
    if (idx == 4) {
        if (m_isoSpin->value() < 0.1) {
            m_isoSpin->blockSignals(true);
            m_isoSpin->setValue(0.500);
            m_isoSpin->blockSignals(false);
        }
        if (m_lastResult.nciRdgCubeText.trimmed().isEmpty() ||
            m_lastResult.nciSignCubeText.trimmed().isEmpty()) {
            emit clearIsosurfaceRequested();
            return;
        }
        const auto rdgGrid = viz::parseGaussianCube(m_lastResult.nciRdgCubeText);
        const auto signGrid = viz::parseGaussianCube(m_lastResult.nciSignCubeText);
        viz::SurfaceMesh attrMesh, vdwMesh, repMesh;
        viz::extractNciIsosurfaces(rdgGrid, signGrid, static_cast<float>(m_isoSpin->value()),
                                   attrMesh, vdwMesh, repMesh);
        emit isosurfaceRequested(attrMesh, repMesh, vdwMesh);
        return;
    }
    if (m_isoSpin->value() > 0.25) {
        m_isoSpin->blockSignals(true);
        m_isoSpin->setValue(0.020);
        m_isoSpin->blockSignals(false);
    }
    QString cubeText;
    bool twoPhase = true;
    if (idx == 1) cubeText = m_lastResult.homoCubeText;
    else if (idx == 2) cubeText = m_lastResult.lumoCubeText;
    else if (idx == 3) { cubeText = m_lastResult.densityCubeText; twoPhase = false; }

    if (cubeText.trimmed().isEmpty()) {
        emit clearIsosurfaceRequested();
        return;
    }
    const auto grid = viz::parseGaussianCube(cubeText);
    const float iso = static_cast<float>(m_isoSpin->value());
    const auto posMesh = viz::extractIsosurface(grid, iso);
    const auto negMesh = twoPhase ? viz::extractIsosurface(grid, -iso) : viz::SurfaceMesh{};
    emit isosurfaceRequested(posMesh, negMesh, {});
}

} // namespace rho::ui
