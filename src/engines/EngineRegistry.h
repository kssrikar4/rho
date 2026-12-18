#pragma once

#include "engines/CalculationSpec.h"

#include <QString>
#include <QStringList>
#include <vector>

namespace rho::engines {

struct MethodInfo {
    QString id;
    QString category; // "Semiempirical", "HF", "GGA", "Meta-GGA", "Hybrid", "Range-Separated Hybrid", "MP2", "Coupled Cluster"
};

struct BasisSetInfo {
    QString id;
    QString category; // "Minimal", "Split-Valence", "Polarized Split-Valence", "Triple-Zeta", "Quadruple-Zeta", "Correlation-Consistent"
};

struct EngineCapabilities {
    std::vector<CalcType> calcTypes;
    std::vector<MethodInfo> methods;
    std::vector<BasisSetInfo> basisSets;
    bool requiresBasisSet = true;
    std::vector<SpinTreatment> spinTreatments;
    std::vector<DispersionType> dispersions;
    std::vector<SolvationModel> solvations;
    bool supportsExcitedStates = false;
    bool supportsFrequencies = false;
};

struct EngineStatus {
    EngineId id;
    QString name;
    bool executableFound = false;
    bool adapterImplemented = false;
    QString executablePath;
    QString version;
    QString note;
    EngineCapabilities capabilities;
};

class EngineRegistry {
public:
    static std::vector<EngineStatus> probeAvailableEngines();
    static EngineCapabilities capabilitiesFor(EngineId id);
};

} // namespace rho::engines
