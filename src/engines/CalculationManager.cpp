#include "engines/CalculationManager.h"
#include "core/RuntimeEnvironment.h"
#include "engines/Psi4Adapter.h"
#include "engines/PyscfAdapter.h"
#include "engines/Cp2kAdapter.h"
#include "engines/XtbAdapter.h"

#include <QElapsedTimer>
#include <QProcess>
#include <QRunnable>
#include <QTemporaryDir>
#include <QThread>
#include <cmath>

namespace rho::engines {

CalculationManager::CalculationManager(QObject* parent) : QObject(parent) {
    qRegisterMetaType<rho::engines::CalculationSpec>("rho::engines::CalculationSpec");
    qRegisterMetaType<rho::engines::CalculationResult>("rho::engines::CalculationResult");
    m_pool.setMaxThreadCount(std::max(2, QThread::idealThreadCount()));
}

CalculationManager::~CalculationManager() {
    cancelAll();
    m_pool.waitForDone();
}

std::unique_ptr<EngineAdapter> CalculationManager::createAdapter(EngineId id) {
    switch (id) {
    case EngineId::Xtb: return std::make_unique<XtbAdapter>();
    case EngineId::Psi4: return std::make_unique<Psi4Adapter>();
    case EngineId::PySCF: return std::make_unique<PyscfAdapter>();
    case EngineId::Cp2k: return std::make_unique<Cp2kAdapter>();
    }
    return nullptr;
}

CalculationResult CalculationManager::runSynchronously(const Molecule& mol,
                                                       const CalculationSpec& spec,
                                                       int timeoutMs) {
    CalculationResult res;
    if (!mol.isSpinMultiplicityValid()) {
        res.success = false;
        res.statusText = "Invalid Spin";
        res.errorMessage = QString("Invalid spin multiplicity (%1) for %2 electrons. Adjust molecular charge or multiplicity.")
                               .arg(mol.multiplicity())
                               .arg(mol.totalElectrons());
        return res;
    }

    const auto& atoms = mol.atoms();
    for (size_t i = 0; i < atoms.size(); ++i) {
        for (size_t j = i + 1; j < atoms.size(); ++j) {
            const Vec3 d = atoms[i].position - atoms[j].position;
            const double dist = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
            if (dist < 0.45) {
                res.success = false;
                res.statusText = "Invalid Geometry";
                res.errorMessage = QString("Overlapping atoms detected (atoms %1 and %2 are %3 Å apart). Run 'Clean 3D (MMFF94)' or separate them first.")
                                       .arg(i + 1)
                                       .arg(j + 1)
                                       .arg(dist, 0, 'f', 3);
                return res;
            }
        }
    }

    auto adapter = createAdapter(spec.engine);
    if (!adapter) {
        res.success = false;
        res.statusText = "Unavailable";
        res.errorMessage = QString("No adapter implemented for %1").arg(engineIdToString(spec.engine));
        return res;
    }

    QTemporaryDir workDir;
    if (!workDir.isValid()) {
        res.success = false;
        res.statusText = "Error";
        res.errorMessage = "Failed to create temporary working directory";
        return res;
    }

    QString program;
    QStringList args;
    QString prepErr;
    const QString preview = spec.rawInputOverride.trimmed().isEmpty()
                                ? adapter->generateInputPreview(mol, spec)
                                : spec.rawInputOverride;

    if (!adapter->prepareJob(workDir.path(), mol, spec, program, args, prepErr)) {
        res.success = false;
        res.statusText = "Setup Error";
        res.errorMessage = prepErr;
        res.rawInput = preview;
        return res;
    }

    QElapsedTimer timer;
    timer.start();

    QProcess proc;
    proc.setWorkingDirectory(workDir.path());
    proc.setProcessEnvironment(RuntimeEnvironment::isolatedEnvironment(spec.threads, workDir.path()));
    proc.start(program, args);

    if (!proc.waitForStarted(10000)) {
        res.success = false;
        res.statusText = "Launch Error";
        res.errorMessage = QString("Failed to start %1: %2").arg(program, proc.errorString());
        res.rawInput = preview;
        return res;
    }

    while (proc.state() != QProcess::NotRunning) {
        if (m_cancelRequested.load()) {
            proc.kill();
            proc.waitForFinished(3000);
            res.success = false;
            res.cancelled = true;
            res.statusText = "Cancelled";
            res.errorMessage = "Calculation cancelled by user.";
            res.rawInput = preview;
            return res;
        }
        if (timer.elapsed() > timeoutMs) {
            proc.kill();
            proc.waitForFinished(3000);
            res.success = false;
            res.statusText = "Timed Out";
            res.errorMessage = QString("Calculation exceeded %1 ms timeout.").arg(timeoutMs);
            res.rawInput = preview;
            return res;
        }
        proc.waitForFinished(100);
    }

    const QString stdOut = QString::fromUtf8(proc.readAllStandardOutput());
    const QString stdErr = QString::fromUtf8(proc.readAllStandardError());
    res = adapter->parseOutput(workDir.path(), stdOut, stdErr, proc.exitCode());
    res.elapsedSeconds = static_cast<double>(timer.elapsed()) / 1000.0;
    res.rawInput = preview;
    return res;
}

uint64_t CalculationManager::submitCalculation(const Molecule& mol, const CalculationSpec& spec) {
    m_cancelRequested.store(false);
    const uint64_t jobId = m_nextJobId.fetch_add(1);
    m_activeJobs.fetch_add(1);

    const QString summary = QString("%1 | %2 | %3")
                                .arg(engineIdToString(spec.engine),
                                     calcTypeToString(spec.calcType),
                                     spec.method);
    emit jobStarted(jobId, summary);

    auto* runnable = QRunnable::create([this, jobId, mol, spec]() {
        const CalculationResult result = runSynchronously(mol, spec, 600000);
        m_activeJobs.fetch_sub(1);
        emit jobFinished(jobId, result, spec);
    });
    runnable->setAutoDelete(true);
    m_pool.start(runnable);
    return jobId;
}

void CalculationManager::cancelAll() {
    m_cancelRequested.store(true);
}

} // namespace rho::engines
