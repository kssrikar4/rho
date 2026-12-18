#pragma once

#include "core/Molecule.h"
#include "engines/CalculationResult.h"
#include "engines/CalculationSpec.h"

#include <QString>
#include <QStringList>

namespace rho::engines {

class EngineAdapter {
public:
    virtual ~EngineAdapter() = default;

    virtual EngineId engineId() const = 0;
    virtual QString generateInputPreview(const Molecule& mol, const CalculationSpec& spec) const = 0;
    virtual bool prepareJob(const QString& workDir, const Molecule& mol, const CalculationSpec& spec,
                            QString& programOut, QStringList& argsOut, QString& errorOut) const = 0;
    virtual CalculationResult parseOutput(const QString& workDir, const QString& stdOut,
                                          const QString& stdErr, int exitCode) const = 0;
};

} // namespace rho::engines
