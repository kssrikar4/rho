#pragma once

#include "engines/EngineAdapter.h"

namespace rho::engines {

class Cp2kAdapter final : public EngineAdapter {
public:
    EngineId engineId() const override { return EngineId::Cp2k; }
    QString generateInputPreview(const Molecule& mol, const CalculationSpec& spec) const override;
    bool prepareJob(const QString& workDir, const Molecule& mol, const CalculationSpec& spec,
                    QString& programOut, QStringList& argsOut, QString& errorOut) const override;
    CalculationResult parseOutput(const QString& workDir, const QString& stdOut,
                                  const QString& stdErr, int exitCode) const override;
};

} // namespace rho::engines
