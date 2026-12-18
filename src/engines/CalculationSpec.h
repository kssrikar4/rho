#pragma once

#include <QMetaType>
#include <QString>
#include <optional>

namespace rho::engines {

enum class EngineId {
    Psi4,
    PySCF,
    Xtb
};

enum class CalcType {
    SinglePoint,
    GeometryOptimization,
    Frequency,
    Gradient,
    ExcitedStates
};

enum class SpinTreatment {
    Restricted,
    Unrestricted,
    RestrictedOpenShell
};

enum class DispersionType {
    None,
    D3BJ,
    D4
};

enum class SolvationModel {
    None,
    CPCM,
    SMD,
    ALPB
};

enum class InitialGuess {
    Auto,
    SAD,
    Core
};

enum class GridQuality {
    Coarse,
    Standard,
    Fine,
    Ultrafine
};

enum class ExcitedMethod {
    TDDFT,
    TDA_CIS
};

struct CalculationSpec {
    EngineId engine = EngineId::Xtb;
    CalcType calcType = CalcType::SinglePoint;
    QString method = "GFN2-xTB";
    QString basisSet = "def2-SVP";
    SpinTreatment spin = SpinTreatment::Restricted;
    DispersionType dispersion = DispersionType::None;
    SolvationModel solvation = SolvationModel::None;
    QString solvent = "water";

    double scfConvergence = 1e-7;
    int maxScfIterations = 100;
    bool useDiis = true;
    double scfDamping = 0.0;
    InitialGuess initialGuess = InitialGuess::Auto;
    GridQuality gridQuality = GridQuality::Standard;
    bool useRi = true;

    ExcitedMethod excitedMethod = ExcitedMethod::TDDFT;
    int nExcitedStates = 5;
    bool excitedTriplets = false;

    bool generateCubeFiles = false;
    int threads = 4;
    int memoryMb = 2048;

    // Optional expert override: if non-empty, run this raw input instead of auto-generating
    QString rawInputOverride;
};

QString engineIdToString(EngineId id);
QString calcTypeToString(CalcType type);
QString spinTreatmentToString(SpinTreatment spin);
QString dispersionToString(DispersionType disp);
QString solvationToString(SolvationModel solv);
QString initialGuessToString(InitialGuess guess);
QString gridQualityToString(GridQuality grid);
QString excitedMethodToString(ExcitedMethod em);

} // namespace rho::engines

Q_DECLARE_METATYPE(rho::engines::CalculationSpec)
