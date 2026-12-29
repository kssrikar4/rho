#pragma once

#include "core/Molecule.h"

#include <QMetaType>
#include <QString>
#include <optional>
#include <utility>
#include <vector>

namespace rho::engines {

struct ExcitedState {
    int stateIndex = 1;
    QString multiplicity = "Singlet";
    double energyEv = 0.0;
    double wavelengthNm = 0.0;
    double oscillatorStrength = 0.0;
};

struct CalculationResult {
    bool success = false;
    bool cancelled = false;
    QString statusText = "Pending";
    QString errorMessage;

    QString engineName;
    QString engineVersion;
    QString executionDevice;
    double elapsedSeconds = 0.0;

    std::optional<double> totalEnergyHartree;
    std::vector<double> scfEnergiesHartree;
    std::vector<double> optEnergiesHartree;
    std::vector<double> optGradNorms;
    std::vector<std::pair<double, double>> mdRmsdCurve;
    std::optional<Molecule> optimizedMolecule;
    QString pointGroup;

    // Vibrational & thermochemical
    std::vector<double> frequenciesCm1;
    std::vector<double> irIntensitiesKmMol;
    std::vector<std::vector<Vec3>> normalModes;
    std::optional<double> zpeHartree;
    std::optional<double> enthalpyHartree;
    std::optional<double> entropyCalMolK;
    std::optional<double> gibbsFreeEnergyHartree;

    // Electronic properties
    std::vector<double> orbitalEnergiesHartree;
    int homoIndex = -1;
    int lumoIndex = -1;
    std::optional<double> homoLumoGapEv;
    std::vector<double> mullikenCharges;
    std::vector<double> lowdinCharges;
    std::optional<Vec3> dipoleVectorDebye;
    std::optional<double> dipoleTotalDebye;

    // Excited states
    std::vector<ExcitedState> excitedStates;

    // Volumetric cube file contents (Gaussian .cube text)
    QString homoCubeText;
    QString lumoCubeText;
    QString densityCubeText;
    QString nciRdgCubeText;
    QString nciSignCubeText;
    std::vector<std::pair<double, double>> nciScatter;

    QString rawInput;
    QString rawOutput;
};

} // namespace rho::engines

Q_DECLARE_METATYPE(rho::engines::CalculationResult)
