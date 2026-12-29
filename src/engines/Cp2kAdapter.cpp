#include "engines/Cp2kAdapter.h"
#include "core/ElementData.h"
#include "core/RuntimeEnvironment.h"
#include "io/XyzCodec.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>
#include <algorithm>
#include <cmath>

namespace rho::engines {

namespace {

QString findCp2kDataDir(const QString& exePath) {
    const QString envData = qEnvironmentVariable("CP2K_DATA_DIR");
    if (!envData.isEmpty() && QDir(envData).exists()) return envData;
    const QFileInfo fi(exePath);
    const QString base = fi.dir().absolutePath();
    for (const QString& cand : {
             base + "/../share/cp2k/data",
             base + "/../../cp2k-2026.2/data",
             QString("/home/igris/ρ/engines_build/cp2k-2026.2/data")
         }) {
        if (QDir(cand).exists()) return QDir(cand).canonicalPath();
    }
    return {};
}

QString cp2kGthValence(int z) {
    switch (z) {
    case 1: return "q1";
    case 2: return "q2";
    case 3: return "q3";
    case 4: return "q4";
    case 5: return "q3";
    case 6: return "q4";
    case 7: return "q5";
    case 8: return "q6";
    case 9: return "q7";
    case 10: return "q8";
    case 11: return "q9";
    case 12: return "q10";
    case 13: return "q3";
    case 14: return "q4";
    case 15: return "q5";
    case 16: return "q6";
    case 17: return "q7";
    case 18: return "q8";
    case 24: return "q14";
    case 26: return "q16";
    case 28: return "q18";
    case 29: return "q11";
    case 30: return "q12";
    case 33: return "q5";
    case 35: return "q7";
    case 53: return "q7";
    case 80: return "q12";
    case 82: return "q4";
    default: return "q4";
    }
}

QString buildCp2kInput(const Molecule& mol, const CalculationSpec& spec, const QString& dataDir) {
    QString runType = "ENERGY";
    if (spec.calcType == CalcType::GeometryOptimization) runType = "GEO_OPT";
    else if (spec.calcType == CalcType::MolecularDynamics) runType = "MD";
    else if (spec.calcType == CalcType::Gradient) runType = "ENERGY_FORCE";

    QString xcFunc = "PBE";
    if (spec.method == "BLYP") xcFunc = "BLYP";
    else if (spec.method == "LDA") xcFunc = "PADE";

    QString basis = spec.basisSet.trimmed();
    if (basis.isEmpty()) basis = "DZVP-MOLOPT-SR-GTH";

    double minX = 0, maxX = 0, minY = 0, maxY = 0, minZ = 0, maxZ = 0;
    bool first = true;
    for (const auto& a : mol.atoms()) {
        if (first) {
            minX = maxX = a.position.x;
            minY = maxY = a.position.y;
            minZ = maxZ = a.position.z;
            first = false;
        } else {
            minX = std::min(minX, a.position.x); maxX = std::max(maxX, a.position.x);
            minY = std::min(minY, a.position.y); maxY = std::max(maxY, a.position.y);
            minZ = std::min(minZ, a.position.z); maxZ = std::max(maxZ, a.position.z);
        }
    }
    const double pad = 7.0;
    const double cellA = std::max(8.0, (maxX - minX) + pad);
    const double cellB = std::max(8.0, (maxY - minY) + pad);
    const double cellC = std::max(8.0, (maxZ - minZ) + pad);
    const double cx = 0.5 * (minX + maxX);
    const double cy = 0.5 * (minY + maxY);
    const double cz = 0.5 * (minZ + maxZ);

    const QString basisPath = dataDir.isEmpty() ? "BASIS_MOLOPT" : (dataDir + "/BASIS_MOLOPT");
    const QString potPath = dataDir.isEmpty() ? "GTH_POTENTIALS" : (dataDir + "/GTH_POTENTIALS");

    QString inp;
    inp += QString("&GLOBAL\n  PROJECT RHO_CP2K\n  RUN_TYPE %1\n  PRINT_LEVEL MEDIUM\n&END GLOBAL\n")
               .arg(runType);
    inp += "&FORCE_EVAL\n  METHOD Quickstep\n  &DFT\n";
    inp += QString("    BASIS_SET_FILE_NAME %1\n    POTENTIAL_FILE_NAME %2\n").arg(basisPath, potPath);
    if (mol.charge() != 0) {
        inp += QString("    CHARGE %1\n").arg(mol.charge());
    }
    if (spec.spin == SpinTreatment::Unrestricted || mol.multiplicity() > 1) {
        inp += QString("    LSD\n    MULTIPLICITY %1\n").arg(mol.multiplicity());
    }
    inp += "    &MGRID\n      CUTOFF 300\n    &END MGRID\n";
    inp += QString("    &SCF\n      SCF_GUESS ATOMIC\n      EPS_SCF %1\n      MAX_SCF %2\n    &END SCF\n")
               .arg(spec.scfConvergence, 0, 'e', 1)
               .arg(spec.maxScfIterations);
    inp += QString("    &XC\n      &XC_FUNCTIONAL %1\n      &END XC_FUNCTIONAL\n    &END XC\n").arg(xcFunc);
    inp += "  &END DFT\n  &SUBSYS\n";
    inp += QString("    &CELL\n      ABC %1 %2 %3\n      PERIODIC NONE\n    &END CELL\n")
               .arg(cellA, 0, 'f', 3)
               .arg(cellB, 0, 'f', 3)
               .arg(cellC, 0, 'f', 3);
    inp += "    &COORD\n";
    QSet<int> uniqueZ;
    for (const auto& a : mol.atoms()) {
        uniqueZ.insert(a.atomicNumber);
        const ElementInfo* el = ElementData::byAtomicNumber(a.atomicNumber);
        const QString sym = el ? el->symbol : "H";
        inp += QString("      %1  %2  %3  %4\n")
                   .arg(sym)
                   .arg(a.position.x - cx + 0.5 * cellA, 0, 'f', 6)
                   .arg(a.position.y - cy + 0.5 * cellB, 0, 'f', 6)
                   .arg(a.position.z - cz + 0.5 * cellC, 0, 'f', 6);
    }
    inp += "    &END COORD\n";
    for (int z : uniqueZ) {
        const ElementInfo* el = ElementData::byAtomicNumber(z);
        const QString sym = el ? el->symbol : "H";
        inp += QString("    &KIND %1\n      BASIS_SET %2\n      POTENTIAL GTH-%3-%4\n    &END KIND\n")
                   .arg(sym, basis, xcFunc, cp2kGthValence(z));
    }
    inp += "  &END SUBSYS\n&END FORCE_EVAL\n";

    if (spec.calcType == CalcType::MolecularDynamics) {
        const int steps = std::max(5, static_cast<int>(std::round((spec.mdTimePs * 1000.0) / std::max(0.1, spec.mdTimeStepFs))));
        inp += QString(
            "&MOTION\n"
            "  &MD\n"
            "    ENSEMBLE NVT\n"
            "    STEPS %1\n"
            "    TIMESTEP %2\n"
            "    TEMPERATURE %3\n"
            "    &THERMOSTAT\n"
            "      TYPE CSVR\n"
            "      &CSVR\n"
            "        TIMECON 50.0\n"
            "      &END CSVR\n"
            "    &END THERMOSTAT\n"
            "  &END MD\n"
            "&END MOTION\n")
            .arg(steps)
            .arg(spec.mdTimeStepFs, 0, 'f', 2)
            .arg(spec.mdTempK, 0, 'f', 1);
    } else if (spec.calcType == CalcType::GeometryOptimization) {
        inp += "&MOTION\n  &GEO_OPT\n    OPTIMIZER BFGS\n    MAX_ITER 100\n  &END GEO_OPT\n&END MOTION\n";
    }
    return inp;
}

} // namespace

QString Cp2kAdapter::generateInputPreview(const Molecule& mol, const CalculationSpec& spec) const {
    const QString exe = RuntimeEnvironment::findEngineExecutable("cp2k.ssmp");
    return buildCp2kInput(mol, spec, findCp2kDataDir(exe));
}

bool Cp2kAdapter::prepareJob(const QString& workDir, const Molecule& mol, const CalculationSpec& spec,
                             QString& programOut, QStringList& argsOut, QString& errorOut) const {
    const QString exe = RuntimeEnvironment::findEngineExecutable("cp2k.ssmp");
    if (exe.isEmpty()) {
        errorOut = "cp2k.ssmp executable not found.";
        return false;
    }
    if (spec.gpuBackend == GpuBackend::OpenCL || spec.gpuBackend == GpuBackend::Hip ||
        spec.gpuBackend == GpuBackend::Sycl) {
        errorOut = QString("This CP2K build uses CUDA offload, not %1.").arg(gpuBackendToString(spec.gpuBackend));
        return false;
    }

    const QString inp = spec.rawInputOverride.trimmed().isEmpty()
                            ? buildCp2kInput(mol, spec, findCp2kDataDir(exe))
                            : spec.rawInputOverride;
    const QString inpPath = QDir(workDir).filePath("cp2k.inp");
    QFile f(inpPath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        errorOut = "Cannot write CP2K input file: " + f.errorString();
        return false;
    }
    QTextStream ts(&f);
    ts << inp;
    f.close();

    programOut = exe;
    argsOut = {"-i", inpPath};
    return true;
}

CalculationResult Cp2kAdapter::parseOutput(const QString& workDir, const QString& stdOut,
                                           const QString& stdErr, int exitCode) const {
    CalculationResult res;
    res.engineName = "CP2K";
    res.rawOutput = stdOut + (stdErr.isEmpty() ? QString{} : ("\n[STDERR]\n" + stdErr));

    if (exitCode != 0) {
        res.success = false;
        res.statusText = QString("Failed (exit code %1)").arg(exitCode);
        res.errorMessage = stdErr.isEmpty() ? QString("CP2K job failed (exit code %1)").arg(exitCode) : stdErr.trimmed();
        return res;
    }

    static const QRegularExpression reVer(R"(CP2K version\s+(\S+))");
    if (auto m = reVer.match(stdOut); m.hasMatch()) {
        res.engineVersion = m.captured(1);
    }
    if (stdOut.contains("offload_cuda") || stdOut.contains("collocate ortho    GPU") ||
        stdOut.contains("integrate ortho    GPU")) {
        res.executionDevice = "CUDA (CP2K GPU)";
    } else {
        res.executionDevice = "CPU";
    }

    static const QRegularExpression reEnergy(
        R"(ENERGY\|\s+Total FORCE_EVAL\s+\(\s*QS\s*\)\s+energy\s+\[hartree\]\s+([-+]?\d+\.\d+))");
    auto it = reEnergy.globalMatch(stdOut);
    while (it.hasNext()) {
        const double e = it.next().captured(1).toDouble();
        res.totalEnergyHartree = e;
        res.optEnergiesHartree.push_back(e);
    }

    const QString posPath = QDir(workDir).filePath("RHO_CP2K-pos-1.xyz");
    if (QFile::exists(posPath)) {
        const auto trjRes = io::XyzCodec::readFile(posPath, false);
        if (trjRes.ok && !trjRes.frames.empty()) {
            auto centroid = [](const Molecule& m) -> Vec3 {
                Vec3 c{0.0, 0.0, 0.0};
                if (m.atoms().empty()) return c;
                for (const auto& a : m.atoms()) {
                    c.x += a.position.x; c.y += a.position.y; c.z += a.position.z;
                }
                const double inv = 1.0 / static_cast<double>(m.atoms().size());
                return {c.x * inv, c.y * inv, c.z * inv};
            };
            const auto& ref = trjRes.frames.front();
            const Vec3 refC = centroid(ref);
            const size_t nAt = ref.atoms().size();
            for (size_t fi = 0; fi < trjRes.frames.size(); ++fi) {
                const auto& fr = trjRes.frames[fi];
                if (fr.atoms().size() != nAt || nAt == 0) continue;
                const Vec3 frC = centroid(fr);
                double sumSq = 0.0;
                for (size_t ai = 0; ai < nAt; ++ai) {
                    const double dx = (fr.atoms()[ai].position.x - frC.x) - (ref.atoms()[ai].position.x - refC.x);
                    const double dy = (fr.atoms()[ai].position.y - frC.y) - (ref.atoms()[ai].position.y - refC.y);
                    const double dz = (fr.atoms()[ai].position.z - frC.z) - (ref.atoms()[ai].position.z - refC.z);
                    sumSq += dx * dx + dy * dy + dz * dz;
                }
                res.mdRmsdCurve.emplace_back(static_cast<double>(fi), std::sqrt(sumSq / static_cast<double>(nAt)));
            }
            res.optimizedMolecule = trjRes.frames.back();
        }
    }

    if (!res.totalEnergyHartree.has_value()) {
        res.success = false;
        res.statusText = "Parse Error";
        res.errorMessage = "Could not locate Total FORCE_EVAL energy in CP2K output.";
        return res;
    }

    res.success = true;
    res.statusText = "Completed";
    return res;
}

} // namespace rho::engines
