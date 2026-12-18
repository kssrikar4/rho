#pragma once

#include "core/Molecule.h"

#include <QString>
#include <cstdint>
#include <optional>
#include <vector>

struct sqlite3;

namespace rho::project {

struct MoleculeSummary {
    int64_t id = 0;
    QString name;
    QString formula;
    int atomCount = 0;
    int charge = 0;
    int multiplicity = 1;
    QString updatedUtc;
};

struct CalculationRecord {
    int64_t id = 0;
    int64_t moleculeId = 0;
    QString engine;
    QString engineVersion;
    QString calcType;
    QString method;
    QString basisSet;
    int charge = 0;
    int multiplicity = 1;
    QString status;
    std::optional<double> energyHartree;
    QString createdUtc;
};

struct CalculationDetail {
    CalculationRecord summary;
    QString inputText;
    QString outputText;
    QString errorMessage;
};

class ProjectDatabase {
public:
    ProjectDatabase() = default;
    ~ProjectDatabase();

    ProjectDatabase(const ProjectDatabase&) = delete;
    ProjectDatabase& operator=(const ProjectDatabase&) = delete;

    bool createOrOpen(const QString& filePath, const QString& projectName = "Untitled Project",
                      QString* errorOut = nullptr);
    void close();
    bool isOpen() const { return m_db != nullptr; }

    QString filePath() const { return m_filePath; }
    QString projectName() const;

    int64_t saveMolecule(const Molecule& mol, int64_t existingId = 0, QString* errorOut = nullptr);
    std::optional<Molecule> loadMolecule(int64_t id, QString* errorOut = nullptr) const;
    std::vector<MoleculeSummary> listMolecules(QString* errorOut = nullptr) const;
    bool deleteMolecule(int64_t id, QString* errorOut = nullptr);

    std::vector<CalculationRecord> listCalculations(int64_t moleculeId = 0,
                                                    QString* errorOut = nullptr) const;
    std::optional<CalculationDetail> loadCalculation(int64_t calcId,
                                                     QString* errorOut = nullptr) const;
    int64_t saveCalculation(int64_t moleculeId, const QString& engine, const QString& engineVersion,
                            const QString& calcType, const QString& method, const QString& basisSet,
                            int charge, int multiplicity, const QString& status,
                            const QString& inputText, const QString& outputText,
                            std::optional<double> energyHartree, const QString& errorMessage,
                            QString* errorOut = nullptr);

private:
    bool initSchema(const QString& projectName, QString* errorOut);
    bool execSql(const char* sql, QString* errorOut) const;

    sqlite3* m_db = nullptr;
    QString m_filePath;
};

} // namespace rho::project
