#pragma once

#include "core/Molecule.h"
#include "engines/CalculationSpec.h"
#include "engines/EngineRegistry.h"

#include <QDialog>
#include <vector>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace rho::ui {

class CalculationSetupDialog : public QDialog {
    Q_OBJECT

public:
    explicit CalculationSetupDialog(const Molecule& mol,
                                    const std::vector<engines::EngineStatus>& engines,
                                    QWidget* parent = nullptr);

    engines::CalculationSpec calculationSpec() const;

private slots:
    void onCalcTypeChanged();
    void onEngineChanged();
    void onSpecFieldChanged();
    void onExportSlurm();

private:
    void populateForEngine(engines::EngineId id);
    engines::EngineId preferredEngineFor(engines::CalcType ct) const;
    bool hasMetalOrOpenShell() const;
    bool isEngineInstalled(engines::EngineId id) const;
    void updateRowVisibility();
    void updateInputPreview();

    const Molecule& m_molecule;
    std::vector<engines::EngineStatus> m_engines;
    bool m_updating = false;
    bool m_userEditedInput = false;

    QFormLayout* m_basicForm = nullptr;
    QFormLayout* m_expForm = nullptr;

    QComboBox* m_engineCombo = nullptr;
    QComboBox* m_calcTypeCombo = nullptr;
    QComboBox* m_mdAccuracyCombo = nullptr;
    QLabel* m_mdAutoLabel = nullptr;
    QComboBox* m_methodCombo = nullptr;
    QComboBox* m_basisCombo = nullptr;
    QComboBox* m_spinCombo = nullptr;
    QComboBox* m_dispCombo = nullptr;
    QComboBox* m_solvCombo = nullptr;
    QLineEdit* m_solventEdit = nullptr;

    QCheckBox* m_expertCheck = nullptr;
    QGroupBox* m_expertBox = nullptr;
    QDoubleSpinBox* m_scfConvSpin = nullptr;
    QSpinBox* m_maxIterSpin = nullptr;
    QCheckBox* m_diisCheck = nullptr;
    QDoubleSpinBox* m_dampingSpin = nullptr;
    QComboBox* m_guessCombo = nullptr;
    QComboBox* m_gridCombo = nullptr;
    QCheckBox* m_riCheck = nullptr;
    QComboBox* m_excitedMethodCombo = nullptr;
    QSpinBox* m_nStatesSpin = nullptr;
    QCheckBox* m_tripletCheck = nullptr;
    QCheckBox* m_cubeCheck = nullptr;
    QDoubleSpinBox* m_mdTimePsSpin = nullptr;
    QDoubleSpinBox* m_mdStepFsSpin = nullptr;
    QDoubleSpinBox* m_mdTempSpin = nullptr;
    QComboBox* m_gpuCombo = nullptr;
    QSpinBox* m_threadsSpin = nullptr;
    QSpinBox* m_memorySpin = nullptr;

    QPlainTextEdit* m_inputPreview = nullptr;
    QPushButton* m_runButton = nullptr;
};

} // namespace rho::ui
