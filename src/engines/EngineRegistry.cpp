#include "engines/EngineRegistry.h"
#include "core/RuntimeEnvironment.h"

#include <QProcess>

namespace rho::engines {

QString engineIdToString(EngineId id) {
    switch (id) {
    case EngineId::Psi4: return "Psi4";
    case EngineId::PySCF: return "PySCF";
    case EngineId::Xtb: return "xtb";
    case EngineId::Cp2k: return "CP2K";
    }
    return "Unknown";
}

QString calcTypeToString(CalcType type) {
    switch (type) {
    case CalcType::SinglePoint: return "Single-Point Energy";
    case CalcType::GeometryOptimization: return "Geometry Optimization";
    case CalcType::Frequency: return "Frequency & Thermochemistry";
    case CalcType::Gradient: return "Analytical Gradient";
    case CalcType::ExcitedStates: return "Excited States (TD-DFT/CIS)";
    case CalcType::MolecularDynamics: return "Molecular Dynamics (AIMD)";
    }
    return "Unknown";
}

QString spinTreatmentToString(SpinTreatment spin) {
    switch (spin) {
    case SpinTreatment::Restricted: return "Restricted";
    case SpinTreatment::Unrestricted: return "Unrestricted";
    case SpinTreatment::RestrictedOpenShell: return "Restricted Open-Shell";
    }
    return "Restricted";
}

QString dispersionToString(DispersionType disp) {
    switch (disp) {
    case DispersionType::None: return "None";
    case DispersionType::D3BJ: return "D3(BJ)";
    case DispersionType::D4: return "D4";
    }
    return "None";
}

QString solvationToString(SolvationModel solv) {
    switch (solv) {
    case SolvationModel::None: return "Gas Phase";
    case SolvationModel::CPCM: return "CPCM";
    case SolvationModel::SMD: return "SMD";
    case SolvationModel::ALPB: return "ALPB";
    }
    return "Gas Phase";
}

QString initialGuessToString(InitialGuess guess) {
    switch (guess) {
    case InitialGuess::Auto: return "Auto";
    case InitialGuess::SAD: return "SAD";
    case InitialGuess::Core: return "Core Hamiltonian";
    }
    return "Auto";
}

QString gridQualityToString(GridQuality grid) {
    switch (grid) {
    case GridQuality::Coarse: return "Coarse";
    case GridQuality::Standard: return "Standard";
    case GridQuality::Fine: return "Fine";
    case GridQuality::Ultrafine: return "Ultrafine";
    }
    return "Standard";
}

QString excitedMethodToString(ExcitedMethod em) {
    switch (em) {
    case ExcitedMethod::TDDFT: return "TD-DFT (Full RPA)";
    case ExcitedMethod::TDA_CIS: return "TDA / CIS";
    }
    return "TD-DFT (Full RPA)";
}

QString gpuBackendToString(GpuBackend gpu) {
    switch (gpu) {
    case GpuBackend::Auto: return "Auto (Detected)";
    case GpuBackend::CpuOnly: return "CPU Only";
    case GpuBackend::Cuda: return "CUDA (NVIDIA)";
    case GpuBackend::OpenCL: return "OpenCL";
    case GpuBackend::Hip: return "HIP / ROCm (AMD)";
    case GpuBackend::Sycl: return "SYCL (Intel oneAPI)";
    }
    return "Auto (Detected)";
}

namespace {

bool checkPythonModule(const QString& pythonExe, const QString& moduleName, QString* versionOut = nullptr) {
    if (pythonExe.isEmpty()) return false;
    QProcess proc;
    proc.setProcessEnvironment(RuntimeEnvironment::isolatedEnvironment(1));
    const QString code = QString("import %1 as m; print(getattr(m, '__version__', 'installed'))").arg(moduleName);
    proc.start(pythonExe, {"-c", code});
    if (!proc.waitForFinished(15000)) {
        proc.kill();
        return false;
    }
    if (proc.exitCode() != 0) return false;
    if (versionOut) {
        *versionOut = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
    }
    return true;
}

QString probeXtbVersion(const QString& xtbExe) {
    if (xtbExe.isEmpty()) return {};
    QProcess proc;
    proc.setProcessEnvironment(RuntimeEnvironment::isolatedEnvironment(1));
    proc.start(xtbExe, {"--version"});
    if (!proc.waitForFinished(5000)) {
        proc.kill();
        return {};
    }
    const QString out = QString::fromUtf8(proc.readAllStandardOutput());
    for (const auto& line : out.split('\n')) {
        if (line.contains("xtb version", Qt::CaseInsensitive)) {
            return line.trimmed();
        }
    }
    return "installed";
}

std::vector<BasisSetInfo> standardBasisSets() {
    return {
        {"STO-3G", "Minimal"},
        {"3-21G", "Split-Valence"},
        {"6-31G", "Split-Valence"},
        {"6-31G(d)", "Polarized Split-Valence"},
        {"6-31G(d,p)", "Polarized Split-Valence"},
        {"def2-SVP", "Polarized Split-Valence"},
        {"def2-TZVP", "Triple-Zeta"},
        {"6-311G(d,p)", "Triple-Zeta"},
        {"def2-QZVP", "Quadruple-Zeta"},
        {"cc-pVDZ", "Correlation-Consistent"},
        {"cc-pVTZ", "Correlation-Consistent"},
        {"aug-cc-pVDZ", "Correlation-Consistent"},
        {"ma-def2-SVP", "Specialized"},
        {"LANL2DZ", "Effective Core Potential"}
    };
}

} // namespace

EngineCapabilities EngineRegistry::capabilitiesFor(EngineId id) {
    EngineCapabilities cap;
    switch (id) {
    case EngineId::Xtb:
        cap.calcTypes = {CalcType::SinglePoint, CalcType::GeometryOptimization,
                         CalcType::Frequency, CalcType::Gradient,
                         CalcType::MolecularDynamics};
        cap.methods = {
            {"GFN2-xTB", "Semiempirical"},
            {"GFN1-xTB", "Semiempirical"},
            {"GFN0-xTB", "Semiempirical"}
        };
        cap.requiresBasisSet = false;
        cap.spinTreatments = {SpinTreatment::Restricted, SpinTreatment::Unrestricted};
        cap.dispersions = {DispersionType::None};
        cap.solvations = {SolvationModel::None, SolvationModel::ALPB};
        cap.supportsFrequencies = true;
        cap.supportsExcitedStates = false;
        break;

    case EngineId::Psi4:
        cap.calcTypes = {CalcType::SinglePoint, CalcType::GeometryOptimization,
                         CalcType::Frequency, CalcType::Gradient,
                         CalcType::MolecularDynamics};
        cap.methods = {
            {"HF", "HF"},
            {"PBE", "GGA"},
            {"B3LYP", "Hybrid"},
            {"PBE0", "Hybrid"},
            {"M06-2X", "Meta-GGA"},
            {"wB97X-D", "Range-Separated Hybrid"},
            {"MP2", "MP2"},
            {"CCSD", "Coupled Cluster"},
            {"CCSD(T)", "Coupled Cluster"}
        };
        cap.basisSets = standardBasisSets();
        cap.requiresBasisSet = true;
        cap.spinTreatments = {SpinTreatment::Restricted, SpinTreatment::Unrestricted,
                              SpinTreatment::RestrictedOpenShell};
        cap.dispersions = {DispersionType::None, DispersionType::D3BJ};
        cap.solvations = {SolvationModel::None, SolvationModel::CPCM};
        cap.supportsFrequencies = true;
        cap.supportsExcitedStates = false;
        break;

    case EngineId::PySCF:
        cap.calcTypes = {CalcType::SinglePoint, CalcType::GeometryOptimization,
                         CalcType::Gradient, CalcType::ExcitedStates};
        cap.methods = {
            {"HF", "HF"},
            {"PBE", "GGA"},
            {"B3LYP", "Hybrid"},
            {"PBE0", "Hybrid"},
            {"M06-2X", "Meta-GGA"},
            {"wB97X", "Range-Separated Hybrid"},
            {"MP2", "MP2"},
            {"CCSD", "Coupled Cluster"}
        };
        cap.basisSets = standardBasisSets();
        cap.requiresBasisSet = true;
        cap.spinTreatments = {SpinTreatment::Restricted, SpinTreatment::Unrestricted,
                              SpinTreatment::RestrictedOpenShell};
        cap.dispersions = {DispersionType::None};
        cap.solvations = {SolvationModel::None, SolvationModel::SMD};
        cap.supportsFrequencies = false;
        cap.supportsExcitedStates = true;
        break;

    case EngineId::Cp2k:
        cap.calcTypes = {CalcType::SinglePoint, CalcType::GeometryOptimization,
                         CalcType::Gradient, CalcType::MolecularDynamics};
        cap.methods = {
            {"PBE", "GGA"},
            {"BLYP", "GGA"},
            {"LDA", "LDA"}
        };
        cap.basisSets = {
            {"DZVP-MOLOPT-SR-GTH", "Polarized Split-Valence"},
            {"SZV-MOLOPT-SR-GTH", "Minimal"},
            {"TZVP-MOLOPT-GTH", "Triple-Zeta"}
        };
        cap.requiresBasisSet = true;
        cap.spinTreatments = {SpinTreatment::Restricted, SpinTreatment::Unrestricted};
        cap.dispersions = {DispersionType::None};
        cap.solvations = {SolvationModel::None};
        cap.supportsFrequencies = false;
        cap.supportsExcitedStates = false;
        break;
    }
    return cap;
}

std::vector<EngineStatus> EngineRegistry::probeAvailableEngines() {
    std::vector<EngineStatus> list;
    const QString pyExe = RuntimeEnvironment::pythonExecutable();

    {
        EngineStatus st;
        st.id = EngineId::Xtb;
        st.name = "xtb";
        st.executablePath = RuntimeEnvironment::findEngineExecutable("xtb");
        st.executableFound = !st.executablePath.isEmpty();
        st.adapterImplemented = true;
        st.version = st.executableFound ? probeXtbVersion(st.executablePath) : QString{};
        st.note = st.executableFound
                      ? QString("Ready (%1)").arg(st.version)
                      : QString("xtb binary not found");
        st.capabilities = capabilitiesFor(EngineId::Xtb);
        list.push_back(std::move(st));
    }

    {
        EngineStatus st;
        st.id = EngineId::Psi4;
        st.name = "Psi4";
        QString ver;
        const bool hasPyPsi4 = checkPythonModule(pyExe, "psi4", &ver);
        st.executablePath = hasPyPsi4 ? pyExe : RuntimeEnvironment::findEngineExecutable("psi4");
        st.executableFound = !st.executablePath.isEmpty();
        st.adapterImplemented = true;
        st.version = ver;
        st.note = st.executableFound
                      ? QString("Ready (Psi4 %1)").arg(ver.isEmpty() ? "CLI" : ver)
                      : QString("Psi4 not found in bundled Python");
        st.capabilities = capabilitiesFor(EngineId::Psi4);
        list.push_back(std::move(st));
    }

    {
        EngineStatus st;
        st.id = EngineId::PySCF;
        st.name = "PySCF";
        QString ver;
        const bool hasPyscf = checkPythonModule(pyExe, "pyscf", &ver);
        st.executableFound = hasPyscf;
        st.executablePath = hasPyscf ? pyExe : QString{};
        st.adapterImplemented = true;
        st.version = ver;
        st.note = hasPyscf
                      ? QString("Ready (PySCF %1)").arg(ver)
                      : QString("PySCF not found in bundled Python");
        st.capabilities = capabilitiesFor(EngineId::PySCF);
        list.push_back(std::move(st));
    }

    {
        EngineStatus st;
        st.id = EngineId::Cp2k;
        st.name = "CP2K";
        st.executablePath = RuntimeEnvironment::findEngineExecutable("cp2k.ssmp");
        st.executableFound = !st.executablePath.isEmpty();
        st.adapterImplemented = true;
        st.version = st.executableFound ? QString("2026.2 (CUDA)") : QString{};
        st.note = st.executableFound
                      ? QString("Ready (Quickstep DFT / AIMD / CUDA)")
                      : QString("cp2k.ssmp not found");
        st.capabilities = capabilitiesFor(EngineId::Cp2k);
        list.push_back(std::move(st));
    }

    return list;
}

} // namespace rho::engines
