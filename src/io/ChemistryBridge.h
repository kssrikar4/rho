#pragma once

#include "core/Molecule.h"

#include <QString>
#include <QStringList>
#include <optional>
#include <vector>

namespace rho::io {

struct BridgeResult {
    bool ok = false;
    Molecule molecule;
    QString error;
};

struct ConformerEntry {
    Molecule molecule;
    std::optional<double> energyKcalMol;
};

struct ConformerResult {
    bool ok = false;
    std::vector<ConformerEntry> conformers;
    QString error;
};

struct BatchEnergyItem {
    QString id;
    bool ok = false;
    std::optional<double> energyHartree;
    double elapsedSeconds = 0.0;
    QString error;
};

struct BatchRunResult {
    bool ok = false;
    int workers = 1;
    double totalElapsedSeconds = 0.0;
    std::vector<BatchEnergyItem> items;
    QString error;
};

class ChemistryBridge {
public:
    static BridgeResult moleculeFromSmiles(const QString& identifier, bool optimize = true);
    static bool toIdentifiers(const Molecule& mol, QString& smilesOut, QString& inchiOut,
                              QString* errorOut = nullptr);
    static BridgeResult cleanGeometry(const Molecule& mol);
    static ConformerResult generateConformers(const QString& smiles, int count = 10);
    static BridgeResult importViaOpenBabel(const QString& filePath, const QString& format);
    static bool exportViaOpenBabel(const Molecule& mol, const QString& filePath,
                                   const QString& outFormat, QString* errorOut = nullptr);

    // Parallel batch xtb execution using Python ProcessPoolExecutor
    static BatchRunResult runParallelBatchXtb(const std::vector<Molecule>& molecules,
                                              const QStringList& xtbArgs = QStringList{"--gfn", "2", "--sp"},
                                              int maxWorkers = 0);

    static bool exportProjectArchive(const QString& dbPath, const QString& zipPath,
                                     const QString& projectName, QString* errorOut = nullptr);
    static bool importProjectArchive(const QString& zipPath, const QString& destDbPath,
                                     QString* errorOut = nullptr);
};

} // namespace rho::io
