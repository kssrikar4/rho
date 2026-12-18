#pragma once

#include "core/Molecule.h"
#include "engines/CalculationResult.h"
#include "engines/CalculationSpec.h"
#include "engines/EngineAdapter.h"

#include <QObject>
#include <QThreadPool>
#include <atomic>
#include <cstdint>
#include <memory>

namespace rho::engines {

class CalculationManager : public QObject {
    Q_OBJECT

public:
    explicit CalculationManager(QObject* parent = nullptr);
    ~CalculationManager() override;

    static std::unique_ptr<EngineAdapter> createAdapter(EngineId id);

    uint64_t submitCalculation(const Molecule& mol, const CalculationSpec& spec);
    void cancelAll();
    bool isRunning() const { return m_activeJobs.load() > 0; }

    // Synchronous helper for tests and batch validation
    CalculationResult runSynchronously(const Molecule& mol, const CalculationSpec& spec,
                                       int timeoutMs = 120000);

signals:
    void jobStarted(uint64_t jobId, const QString& summary);
    void jobOutputLine(uint64_t jobId, const QString& line);
    void jobFinished(uint64_t jobId, const rho::engines::CalculationResult& result,
                     const rho::engines::CalculationSpec& spec);

private:
    QThreadPool m_pool;
    std::atomic<uint64_t> m_nextJobId{1};
    std::atomic<int> m_activeJobs{0};
    std::atomic<bool> m_cancelRequested{false};
};

} // namespace rho::engines
