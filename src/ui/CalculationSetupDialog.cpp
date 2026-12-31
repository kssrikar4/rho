#include "ui/CalculationSetupDialog.h"
#include "core/RuntimeEnvironment.h"
#include "engines/CalculationManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QThread>
#include <QVBoxLayout>

namespace rho::ui {

CalculationSetupDialog::CalculationSetupDialog(const Molecule& mol,
                                               const std::vector<engines::EngineStatus>& engines,
                                               QWidget* parent)
    : QDialog(parent), m_molecule(mol), m_engines(engines) {
    setWindowTitle("Calculation Setup");
    resize(980, 640);

    auto* root = new QVBoxLayout(this);
    auto* splitter = new QSplitter(Qt::Horizontal, this);

    // Left: Configuration Controls
    auto* leftWidget = new QWidget(this);
    auto* leftLayout = new QVBoxLayout(leftWidget);

    auto* basicBox = new QGroupBox("Core Configuration", leftWidget);
    m_basicForm = new QFormLayout(basicBox);
    auto* form = m_basicForm;

    m_engineCombo = new QComboBox(basicBox);
    for (const auto& st : m_engines) {
        if (!st.adapterImplemented) continue;
        const QString label = st.executableFound
                                  ? QString("%1 — %2").arg(st.name, st.note)
                                  : QString("%1 (Not installed)").arg(st.name);
        m_engineCombo->addItem(label, static_cast<int>(st.id));
    }

    m_calcTypeCombo = new QComboBox(basicBox);
    m_mdAccuracyCombo = new QComboBox(basicBox);
    m_mdAccuracyCombo->addItem("Auto (Recommended)", 0);
    m_mdAccuracyCombo->addItem("Fast QM (GFN2-xTB)", 1);
    m_mdAccuracyCombo->addItem("Full DFT AIMD (CP2K)", 2);
    m_mdAutoLabel = new QLabel(basicBox);
    m_mdAutoLabel->setStyleSheet("color: #6b7280; font-size: 11px;");
    m_methodCombo = new QComboBox(basicBox);
    m_basisCombo = new QComboBox(basicBox);
    m_spinCombo = new QComboBox(basicBox);
    m_dispCombo = new QComboBox(basicBox);
    m_solvCombo = new QComboBox(basicBox);
    m_solventEdit = new QLineEdit("water", basicBox);

    form->addRow("Calculation:", m_calcTypeCombo);
    form->addRow("Dynamics Tier:", m_mdAccuracyCombo);
    form->addRow("", m_mdAutoLabel);
    form->addRow("Engine:", m_engineCombo);
    form->addRow("Method:", m_methodCombo);
    form->addRow("Basis Set:", m_basisCombo);
    form->addRow("Spin Treatment:", m_spinCombo);
    form->addRow("Dispersion:", m_dispCombo);
    form->addRow("Solvation:", m_solvCombo);
    form->addRow("Solvent:", m_solventEdit);
    leftLayout->addWidget(basicBox);

    m_expertCheck = new QCheckBox("Expert Configuration Mode", leftWidget);
    leftLayout->addWidget(m_expertCheck);

    m_expertBox = new QGroupBox("SCF, Excited-State & Resource Controls", leftWidget);
    m_expForm = new QFormLayout(m_expertBox);
    auto* expForm = m_expForm;
    m_scfConvSpin = new QDoubleSpinBox(m_expertBox);
    m_scfConvSpin->setDecimals(10);
    m_scfConvSpin->setRange(1e-12, 1e-3);
    m_scfConvSpin->setSingleStep(1e-7);
    m_scfConvSpin->setValue(1e-7);

    m_maxIterSpin = new QSpinBox(m_expertBox);
    m_maxIterSpin->setRange(10, 2000);
    m_maxIterSpin->setValue(100);

    m_diisCheck = new QCheckBox("Enable DIIS Convergence", m_expertBox);
    m_diisCheck->setChecked(true);

    m_dampingSpin = new QDoubleSpinBox(m_expertBox);
    m_dampingSpin->setRange(0.0, 0.9);
    m_dampingSpin->setSingleStep(0.05);
    m_dampingSpin->setDecimals(2);
    m_dampingSpin->setValue(0.0);

    m_guessCombo = new QComboBox(m_expertBox);
    for (auto g : {engines::InitialGuess::Auto, engines::InitialGuess::SAD, engines::InitialGuess::Core}) {
        m_guessCombo->addItem(engines::initialGuessToString(g), static_cast<int>(g));
    }

    m_gridCombo = new QComboBox(m_expertBox);
    for (auto gr : {engines::GridQuality::Coarse, engines::GridQuality::Standard,
                    engines::GridQuality::Fine, engines::GridQuality::Ultrafine}) {
        m_gridCombo->addItem(engines::gridQualityToString(gr), static_cast<int>(gr));
    }
    m_gridCombo->setCurrentIndex(1);

    m_riCheck = new QCheckBox("Enable Density Fitting / RI", m_expertBox);
    m_riCheck->setChecked(true);

    m_excitedMethodCombo = new QComboBox(m_expertBox);
    for (auto em : {engines::ExcitedMethod::TDDFT, engines::ExcitedMethod::TDA_CIS}) {
        m_excitedMethodCombo->addItem(engines::excitedMethodToString(em), static_cast<int>(em));
    }

    m_nStatesSpin = new QSpinBox(m_expertBox);
    m_nStatesSpin->setRange(1, 50);
    m_nStatesSpin->setValue(5);

    m_tripletCheck = new QCheckBox("Triplet Excited States", m_expertBox);

    m_cubeCheck = new QCheckBox("Generate HOMO/LUMO & Density Cubes", m_expertBox);
    m_cubeCheck->setChecked(true);

    m_mdTimePsSpin = new QDoubleSpinBox(m_expertBox);
    m_mdTimePsSpin->setRange(0.05, 100.0);
    m_mdTimePsSpin->setSingleStep(0.1);
    m_mdTimePsSpin->setDecimals(2);
    m_mdTimePsSpin->setValue(0.20);
    m_mdTimePsSpin->setSuffix(" ps");

    m_mdStepFsSpin = new QDoubleSpinBox(m_expertBox);
    m_mdStepFsSpin->setRange(0.1, 5.0);
    m_mdStepFsSpin->setSingleStep(0.1);
    m_mdStepFsSpin->setDecimals(1);
    m_mdStepFsSpin->setValue(1.0);
    m_mdStepFsSpin->setSuffix(" fs");

    m_mdTempSpin = new QDoubleSpinBox(m_expertBox);
    m_mdTempSpin->setRange(10.0, 2000.0);
    m_mdTempSpin->setSingleStep(50.0);
    m_mdTempSpin->setDecimals(1);
    m_mdTempSpin->setValue(300.0);
    m_mdTempSpin->setSuffix(" K");

    m_gpuCombo = new QComboBox(m_expertBox);
    const auto gpuCaps = RuntimeEnvironment::detectGpuCapabilities();
    m_gpuCombo->addItem("Auto (Detected)", static_cast<int>(engines::GpuBackend::Auto));
    m_gpuCombo->addItem("CPU Only", static_cast<int>(engines::GpuBackend::CpuOnly));
    if (gpuCaps.hasCuda) {
        const QString lbl = gpuCaps.cudaSm.isEmpty()
                                ? QString("CUDA (%1)").arg(gpuCaps.cudaName)
                                : QString("CUDA (%1, %2)").arg(gpuCaps.cudaName, gpuCaps.cudaSm);
        m_gpuCombo->addItem(lbl, static_cast<int>(engines::GpuBackend::Cuda));
    }
    if (gpuCaps.hasOpenCL) {
        m_gpuCombo->addItem(QString("OpenCL (%1)").arg(gpuCaps.openclSummary),
                            static_cast<int>(engines::GpuBackend::OpenCL));
    }
    if (gpuCaps.hasHip) {
        m_gpuCombo->addItem("HIP / ROCm (AMD)", static_cast<int>(engines::GpuBackend::Hip));
    }
    if (gpuCaps.hasSycl) {
        m_gpuCombo->addItem("SYCL (Intel oneAPI)", static_cast<int>(engines::GpuBackend::Sycl));
    }

    m_threadsSpin = new QSpinBox(m_expertBox);
    m_threadsSpin->setRange(1, 256);
    m_threadsSpin->setValue(std::max(1, QThread::idealThreadCount()));

    m_memorySpin = new QSpinBox(m_expertBox);
    m_memorySpin->setRange(256, 262144);
    m_memorySpin->setSingleStep(512);
    m_memorySpin->setValue(2048);
    m_memorySpin->setSuffix(" MB");

    expForm->addRow("SCF Convergence:", m_scfConvSpin);
    expForm->addRow("Max SCF Iter:", m_maxIterSpin);
    expForm->addRow("DIIS:", m_diisCheck);
    expForm->addRow("SCF Damping:", m_dampingSpin);
    expForm->addRow("Initial Guess:", m_guessCombo);
    expForm->addRow("DFT Grid:", m_gridCombo);
    expForm->addRow("Approximation:", m_riCheck);
    expForm->addRow("Excited Method:", m_excitedMethodCombo);
    expForm->addRow("Excited States:", m_nStatesSpin);
    expForm->addRow("State Spin:", m_tripletCheck);
    expForm->addRow("3D Volumetric:", m_cubeCheck);
    expForm->addRow("MD Duration:", m_mdTimePsSpin);
    expForm->addRow("MD Time Step:", m_mdStepFsSpin);
    expForm->addRow("MD Temperature:", m_mdTempSpin);
    expForm->addRow("GPU Acceleration:", m_gpuCombo);
    expForm->addRow("CPU Threads:", m_threadsSpin);
    expForm->addRow("Memory:", m_memorySpin);
    m_expertBox->setVisible(false);
    leftLayout->addWidget(m_expertBox);
    leftLayout->addStretch();

    splitter->addWidget(leftWidget);

    // Right: Generated Input File Preview & Editor
    auto* rightWidget = new QWidget(this);
    auto* rightLayout = new QVBoxLayout(rightWidget);
    auto* prevHeader = new QHBoxLayout();
    prevHeader->addWidget(new QLabel("<b>Generated Engine Input (Editable in Expert Mode)</b>", rightWidget));
    auto* resetPreviewBtn = new QPushButton("Regenerate", rightWidget);
    auto* slurmBtn = new QPushButton("Export Slurm Script...", rightWidget);
    prevHeader->addWidget(resetPreviewBtn);
    prevHeader->addWidget(slurmBtn);
    rightLayout->addLayout(prevHeader);

    m_inputPreview = new QPlainTextEdit(rightWidget);
    m_inputPreview->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_inputPreview->setReadOnly(true);
    rightLayout->addWidget(m_inputPreview);
    splitter->addWidget(rightWidget);
    splitter->setSizes({420, 560});

    root->addWidget(splitter, 1);

    auto* buttons = new QDialogButtonBox(this);
    m_runButton = buttons->addButton("Run Calculation", QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Cancel);
    root->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(slurmBtn, &QPushButton::clicked, this, &CalculationSetupDialog::onExportSlurm);

    connect(m_expertCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_expertBox->setVisible(on);
        m_inputPreview->setReadOnly(!on);
        updateRowVisibility();
    });
    connect(resetPreviewBtn, &QPushButton::clicked, this, [this]() {
        m_userEditedInput = false;
        updateInputPreview();
    });
    connect(m_inputPreview, &QPlainTextEdit::textChanged, this, [this]() {
        if (!m_updating && !m_inputPreview->isReadOnly()) {
            m_userEditedInput = true;
        }
    });

    connect(m_engineCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &CalculationSetupDialog::onEngineChanged);
    connect(m_calcTypeCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &CalculationSetupDialog::onCalcTypeChanged);
    connect(m_mdAccuracyCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &CalculationSetupDialog::onCalcTypeChanged);

    for (auto* cb : {m_methodCombo, m_basisCombo, m_spinCombo, m_dispCombo,
                     m_solvCombo, m_guessCombo, m_gridCombo, m_excitedMethodCombo}) {
        connect(cb, qOverload<int>(&QComboBox::currentIndexChanged), this,
                &CalculationSetupDialog::onSpecFieldChanged);
    }
    connect(m_solventEdit, &QLineEdit::textChanged, this, &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_scfConvSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_maxIterSpin, qOverload<int>(&QSpinBox::valueChanged), this,
            &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_diisCheck, &QCheckBox::toggled, this, &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_dampingSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_riCheck, &QCheckBox::toggled, this, &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_nStatesSpin, qOverload<int>(&QSpinBox::valueChanged), this,
            &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_tripletCheck, &QCheckBox::toggled, this, &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_cubeCheck, &QCheckBox::toggled, this, &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_mdTimePsSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this]() {
        if (m_updating) return;
        const bool isMd = static_cast<engines::CalcType>(m_calcTypeCombo->currentData().toInt()) ==
                          engines::CalcType::MolecularDynamics;
        if (isMd && !m_expertCheck->isChecked()) {
            onCalcTypeChanged();
        } else {
            onSpecFieldChanged();
        }
    });
    connect(m_mdStepFsSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_mdTempSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_gpuCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_threadsSpin, qOverload<int>(&QSpinBox::valueChanged), this,
            &CalculationSetupDialog::onSpecFieldChanged);
    connect(m_memorySpin, qOverload<int>(&QSpinBox::valueChanged), this,
            &CalculationSetupDialog::onSpecFieldChanged);

    m_updating = true;
    for (auto ct : {engines::CalcType::SinglePoint, engines::CalcType::GeometryOptimization,
                    engines::CalcType::Frequency, engines::CalcType::Gradient,
                    engines::CalcType::ExcitedStates, engines::CalcType::MolecularDynamics}) {
        m_calcTypeCombo->addItem(engines::calcTypeToString(ct), static_cast<int>(ct));
    }
    m_updating = false;
    onCalcTypeChanged();
}

bool CalculationSetupDialog::hasMetalOrOpenShell() const {
    if (m_molecule.multiplicity() > 1) return true;
    for (const auto& a : m_molecule.atoms()) {
        const int z = a.atomicNumber;
        if ((z >= 21 && z <= 30) || (z >= 39 && z <= 48) ||
            (z >= 57 && z <= 80) || (z >= 89 && z <= 112)) {
            return true;
        }
    }
    return false;
}

bool CalculationSetupDialog::isEngineInstalled(engines::EngineId id) const {
    for (const auto& st : m_engines) {
        if (st.id == id && st.executableFound) return true;
    }
    return false;
}

engines::EngineId CalculationSetupDialog::preferredEngineFor(engines::CalcType ct) const {
    engines::EngineId best = engines::EngineId::PySCF;
    switch (ct) {
    case engines::CalcType::SinglePoint:
    case engines::CalcType::ExcitedStates:
        best = engines::EngineId::PySCF;
        break;
    case engines::CalcType::GeometryOptimization:
    case engines::CalcType::Gradient:
        best = engines::EngineId::Psi4;
        break;
    case engines::CalcType::Frequency:
        best = engines::EngineId::Xtb;
        break;
    case engines::CalcType::MolecularDynamics: {
        const int mode = m_mdAccuracyCombo ? m_mdAccuracyCombo->currentData().toInt() : 0;
        const size_t nAtoms = m_molecule.atoms().size();
        const double timePs = m_mdTimePsSpin ? m_mdTimePsSpin->value() : 0.2;
        if (mode == 2) {
            best = isEngineInstalled(engines::EngineId::Cp2k)
                       ? engines::EngineId::Cp2k
                       : engines::EngineId::Xtb;
        } else if (mode == 1) {
            best = engines::EngineId::Xtb;
        } else {
            best = (hasMetalOrOpenShell() && nAtoms <= 100 && timePs < 2.0 &&
                    isEngineInstalled(engines::EngineId::Cp2k))
                       ? engines::EngineId::Cp2k
                       : engines::EngineId::Xtb;
        }
        break;
    }
    }
    for (const auto& st : m_engines) {
        if (st.id == best && st.executableFound) return best;
    }
    for (const auto& st : m_engines) {
        if (!st.adapterImplemented || !st.executableFound) continue;
        const auto cap = engines::EngineRegistry::capabilitiesFor(st.id);
        for (auto supported : cap.calcTypes) {
            if (supported == ct) return st.id;
        }
    }
    return best;
}

void CalculationSetupDialog::onCalcTypeChanged() {
    if (m_updating) return;
    const auto ct = static_cast<engines::CalcType>(m_calcTypeCombo->currentData().toInt());
    if (!m_expertCheck->isChecked()) {
        const auto best = preferredEngineFor(ct);
        const int engIdx = m_engineCombo->findData(static_cast<int>(best));
        if (engIdx >= 0 && m_engineCombo->currentIndex() != engIdx) {
            m_updating = true;
            m_engineCombo->setCurrentIndex(engIdx);
            m_updating = false;
        }
        populateForEngine(best);
    } else {
        updateRowVisibility();
    }
    m_userEditedInput = false;
    updateInputPreview();
}

void CalculationSetupDialog::onEngineChanged() {
    if (m_updating) return;
    const auto id = static_cast<engines::EngineId>(m_engineCombo->currentData().toInt());
    populateForEngine(id);
    m_userEditedInput = false;
    updateInputPreview();
}

void CalculationSetupDialog::onSpecFieldChanged() {
    if (m_updating) return;
    updateRowVisibility();
    if (!m_userEditedInput) {
        updateInputPreview();
    }
}

void CalculationSetupDialog::updateRowVisibility() {
    const auto id = static_cast<engines::EngineId>(m_engineCombo->currentData().toInt());
    const auto cap = engines::EngineRegistry::capabilitiesFor(id);

    m_basicForm->setRowVisible(m_engineCombo, m_expertCheck->isChecked());
    m_basicForm->setRowVisible(m_basisCombo, cap.requiresBasisSet);
    m_basicForm->setRowVisible(m_dispCombo, cap.dispersions.size() > 1);
    m_basicForm->setRowVisible(m_solvCombo, cap.solvations.size() > 1);

    const bool hasSolvent =
        static_cast<engines::SolvationModel>(m_solvCombo->currentData().toInt()) !=
        engines::SolvationModel::None;
    m_basicForm->setRowVisible(m_solventEdit, cap.solvations.size() > 1 && hasSolvent);

    const bool isExcited =
        cap.supportsExcitedStates &&
        static_cast<engines::CalcType>(m_calcTypeCombo->currentData().toInt()) ==
            engines::CalcType::ExcitedStates;
    const bool isQuantum = (id != engines::EngineId::Xtb);
    m_expForm->setRowVisible(m_diisCheck, isQuantum);
    m_expForm->setRowVisible(m_dampingSpin, isQuantum);
    m_expForm->setRowVisible(m_guessCombo, isQuantum);
    m_expForm->setRowVisible(m_gridCombo, isQuantum);
    m_expForm->setRowVisible(m_riCheck, isQuantum);
    m_expForm->setRowVisible(m_excitedMethodCombo, isExcited);
    m_expForm->setRowVisible(m_nStatesSpin, isExcited);
    m_expForm->setRowVisible(m_tripletCheck, isExcited);
    const bool isMd = static_cast<engines::CalcType>(m_calcTypeCombo->currentData().toInt()) ==
                      engines::CalcType::MolecularDynamics;
    const bool showMdTier = isMd && !m_expertCheck->isChecked();
    m_basicForm->setRowVisible(m_mdAccuracyCombo, showMdTier);
    m_basicForm->setRowVisible(m_mdAutoLabel, showMdTier);
    if (showMdTier) {
        const int mode = m_mdAccuracyCombo->currentData().toInt();
        const size_t nAtoms = m_molecule.atoms().size();
        const double timePs = m_mdTimePsSpin->value();
        if (id == engines::EngineId::Cp2k) {
            m_mdAutoLabel->setText(mode == 2
                                       ? "Using CP2K DFT AIMD (selected)"
                                       : "Auto → CP2K DFT AIMD (metal / open-shell complex)");
        } else if (mode == 2 && !isEngineInstalled(engines::EngineId::Cp2k)) {
            m_mdAutoLabel->setText("CP2K not installed; falling back to GFN2-xTB");
        } else if (mode == 0 && nAtoms > 100) {
            m_mdAutoLabel->setText(QString("Auto → GFN2-xTB (large system, %1 atoms)").arg(nAtoms));
        } else if (mode == 0 && timePs >= 2.0) {
            m_mdAutoLabel->setText(QString("Auto → GFN2-xTB (long trajectory, %1 ps)").arg(timePs, 0, 'f', 2));
        } else {
            m_mdAutoLabel->setText(QString("Auto → GFN2-xTB (fast QM, %1 atoms)").arg(nAtoms));
        }
    }
    m_expForm->setRowVisible(m_cubeCheck, id == engines::EngineId::PySCF);
    m_expForm->setRowVisible(m_gpuCombo, m_expertCheck->isChecked() && (id == engines::EngineId::Cp2k || id == engines::EngineId::PySCF));
    m_expForm->setRowVisible(m_mdTimePsSpin, isMd);
    m_expForm->setRowVisible(m_mdStepFsSpin, isMd);
    m_expForm->setRowVisible(m_mdTempSpin, isMd);
}

void CalculationSetupDialog::populateForEngine(engines::EngineId id) {
    m_updating = true;
    const auto cap = engines::EngineRegistry::capabilitiesFor(id);

    const auto curCt = m_calcTypeCombo->currentData();
    if (m_expertCheck->isChecked()) {
        m_calcTypeCombo->clear();
        for (auto ct : cap.calcTypes) {
            m_calcTypeCombo->addItem(engines::calcTypeToString(ct), static_cast<int>(ct));
        }
        const int ctIdx = m_calcTypeCombo->findData(curCt);
        if (ctIdx >= 0) m_calcTypeCombo->setCurrentIndex(ctIdx);
    }

    m_methodCombo->clear();
    for (const auto& m : cap.methods) {
        m_methodCombo->addItem(QString("%1 (%2)").arg(m.id, m.category), m.id);
    }
    const int dftIdx = m_methodCombo->findData("B3LYP");
    if (dftIdx >= 0) m_methodCombo->setCurrentIndex(dftIdx);

    m_basisCombo->clear();
    m_basisCombo->setEnabled(cap.requiresBasisSet);
    if (cap.requiresBasisSet) {
        for (const auto& b : cap.basisSets) {
            m_basisCombo->addItem(QString("%1 (%2)").arg(b.id, b.category), b.id);
        }
        const int idx = m_basisCombo->findData("def2-SVP");
        if (idx >= 0) m_basisCombo->setCurrentIndex(idx);
    } else {
        m_basisCombo->addItem("Not applicable (Built-in)", "");
    }

    m_spinCombo->clear();
    for (auto sp : cap.spinTreatments) {
        m_spinCombo->addItem(engines::spinTreatmentToString(sp), static_cast<int>(sp));
    }

    m_dispCombo->clear();
    for (auto d : cap.dispersions) {
        m_dispCombo->addItem(engines::dispersionToString(d), static_cast<int>(d));
    }

    m_solvCombo->clear();
    for (auto s : cap.solvations) {
        m_solvCombo->addItem(engines::solvationToString(s), static_cast<int>(s));
    }

    m_nStatesSpin->setEnabled(cap.supportsExcitedStates);
    m_tripletCheck->setEnabled(cap.supportsExcitedStates);

    // Enable Run only if engine executable was actually found
    bool found = false;
    for (const auto& st : m_engines) {
        if (st.id == id) {
            found = st.executableFound;
            break;
        }
    }
    m_runButton->setEnabled(found);
    m_runButton->setToolTip(found ? "" : "Engine is not installed in bundled runtime or PATH.");

    m_updating = false;
    updateRowVisibility();
}

engines::CalculationSpec CalculationSetupDialog::calculationSpec() const {
    engines::CalculationSpec spec;
    spec.engine = static_cast<engines::EngineId>(m_engineCombo->currentData().toInt());
    spec.calcType = static_cast<engines::CalcType>(m_calcTypeCombo->currentData().toInt());
    spec.method = m_methodCombo->currentData().toString();
    spec.basisSet = m_basisCombo->currentData().toString();
    spec.spin = static_cast<engines::SpinTreatment>(m_spinCombo->currentData().toInt());
    spec.dispersion = static_cast<engines::DispersionType>(m_dispCombo->currentData().toInt());
    spec.solvation = static_cast<engines::SolvationModel>(m_solvCombo->currentData().toInt());
    spec.solvent = m_solventEdit->text().trimmed();
    spec.scfConvergence = m_scfConvSpin->value();
    spec.maxScfIterations = m_maxIterSpin->value();
    spec.useDiis = m_diisCheck->isChecked();
    spec.scfDamping = m_dampingSpin->value();
    spec.initialGuess = static_cast<engines::InitialGuess>(m_guessCombo->currentData().toInt());
    spec.gridQuality = static_cast<engines::GridQuality>(m_gridCombo->currentData().toInt());
    spec.useRi = m_riCheck->isChecked();
    spec.excitedMethod = static_cast<engines::ExcitedMethod>(m_excitedMethodCombo->currentData().toInt());
    spec.nExcitedStates = m_nStatesSpin->value();
    spec.excitedTriplets = m_tripletCheck->isChecked();
    spec.generateCubeFiles = m_cubeCheck->isChecked();
    spec.mdTimePs = m_mdTimePsSpin->value();
    spec.mdTimeStepFs = m_mdStepFsSpin->value();
    spec.mdTempK = m_mdTempSpin->value();
    spec.gpuBackend = static_cast<engines::GpuBackend>(m_gpuCombo->currentData().toInt());
    spec.threads = m_threadsSpin->value();
    if (spec.calcType == engines::CalcType::MolecularDynamics && !m_expertCheck->isChecked() &&
        m_molecule.atoms().size() <= 10) {
        spec.threads = std::min(spec.threads, 4);
    }
    spec.memoryMb = m_memorySpin->value();
    if (m_userEditedInput) {
        spec.rawInputOverride = m_inputPreview->toPlainText();
    }
    return spec;
}

void CalculationSetupDialog::updateInputPreview() {
    const auto spec = calculationSpec();
    auto adapter = engines::CalculationManager::createAdapter(spec.engine);
    m_updating = true;
    m_inputPreview->setPlainText(adapter ? adapter->generateInputPreview(m_molecule, spec)
                                         : QString("No adapter available."));
    m_updating = false;
    updateRowVisibility();
}

void CalculationSetupDialog::onExportSlurm() {
    const QString path = QFileDialog::getSaveFileName(
        this, "Export Slurm Job Script", "rho_job.slurm", "Slurm Scripts (*.slurm *.sh)");
    if (path.isEmpty()) return;

    const auto spec = calculationSpec();
    const QString slurm = QString(
        "#!/bin/bash\n"
        "#SBATCH --job-name=rho_%1\n"
        "#SBATCH --cpus-per-task=%2\n"
        "#SBATCH --mem=%3M\n"
        "#SBATCH --time=04:00:00\n\n"
        "export OMP_NUM_THREADS=%2\n"
        "# Generated by rho for %4 (%5)\n\n"
        "%6\n")
        .arg(m_molecule.name().simplified().replace(' ', '_'))
        .arg(spec.threads)
        .arg(spec.memoryMb)
        .arg(engines::engineIdToString(spec.engine))
        .arg(spec.method)
        .arg(m_inputPreview->toPlainText());

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Failed", f.errorString());
        return;
    }
    f.write(slurm.toUtf8());
}

} // namespace rho::ui
