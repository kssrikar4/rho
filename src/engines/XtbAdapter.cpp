#include "engines/XtbAdapter.h"
#include "core/RuntimeEnvironment.h"
#include "core/Units.h"
#include "io/XyzCodec.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTextStream>
#include <cmath>

namespace rho::engines {

namespace {

QStringList buildXtbArgs(const Molecule& mol, const CalculationSpec& spec) {
    QStringList args;
    args << "input.xyz";

    if (spec.method == "GFN1-xTB") {
        args << "--gfn" << "1";
    } else if (spec.method == "GFN0-xTB") {
        args << "--gfn" << "0";
    } else {
        args << "--gfn" << "2";
    }

    switch (spec.calcType) {
    case CalcType::SinglePoint:
        args << "--sp";
        break;
    case CalcType::GeometryOptimization:
        args << "--opt";
        break;
    case CalcType::Frequency:
        args << "--ohess";
        break;
    case CalcType::Gradient:
        args << "--grad";
        break;
    case CalcType::ExcitedStates:
        args << "--sp";
        break;
    case CalcType::MolecularDynamics:
        args << "--md";
        break;
    }

    args << "--chrg" << QString::number(mol.charge());
    const int uhf = std::max(0, mol.multiplicity() - 1);
    args << "--uhf" << QString::number(uhf);

    if (spec.solvation == SolvationModel::ALPB && !spec.solvent.trimmed().isEmpty()) {
        args << "--alpb" << spec.solvent.trimmed().toLower();
    }

    if (spec.threads > 0) {
        args << "-P" << QString::number(spec.threads);
    }

    bool hasFrozen = false;
    for (const auto& a : mol.atoms()) {
        if (a.frozen) { hasFrozen = true; break; }
    }
    if (hasFrozen || spec.calcType == CalcType::MolecularDynamics) {
        args << "--input" << "xcontrol.inp";
    }

    return args;
}

QString buildXcontrolConstraints(const Molecule& mol, const CalculationSpec& spec) {
    QString out;
    QStringList frozenIndices;
    for (size_t i = 0; i < mol.atoms().size(); ++i) {
        if (mol.atoms()[i].frozen) {
            frozenIndices << QString::number(i + 1);
        }
    }
    if (!frozenIndices.isEmpty()) {
        out += QString("$fix\n  atoms: %1\n$end\n").arg(frozenIndices.join(','));
    }
    if (spec.calcType == CalcType::MolecularDynamics) {
        const double dumpFs = std::max(spec.mdTimeStepFs, 10.0);
        out += QString("$md\n  temp=%1\n  time=%2\n  step=%3\n  dump=%4\n$end\n")
                   .arg(spec.mdTempK, 0, 'f', 1)
                   .arg(spec.mdTimePs, 0, 'f', 3)
                   .arg(spec.mdTimeStepFs, 0, 'f', 2)
                   .arg(dumpFs, 0, 'f', 2);
    }
    return out;
}

} // namespace

QString XtbAdapter::generateInputPreview(const Molecule& mol, const CalculationSpec& spec) const {
    const QStringList args = buildXtbArgs(mol, spec);
    const QString xctrl = buildXcontrolConstraints(mol, spec);
    QString preview = QString("# Command:\nxtb %1\n\n# input.xyz:\n%2")
                          .arg(args.join(' '), io::XyzCodec::toString(mol));
    if (!xctrl.isEmpty()) {
        preview += QString("\n# xcontrol.inp:\n%1").arg(xctrl);
    }
    return preview;
}

bool XtbAdapter::prepareJob(const QString& workDir, const Molecule& mol, const CalculationSpec& spec,
                            QString& programOut, QStringList& argsOut, QString& errorOut) const {
    const QString xtbExe = RuntimeEnvironment::findEngineExecutable("xtb");
    if (xtbExe.isEmpty()) {
        errorOut = "xtb executable not found in bundled runtime or PATH.";
        return false;
    }

    const QString xyzPath = QDir(workDir).filePath("input.xyz");
    if (!io::XyzCodec::writeFile(xyzPath, mol, &errorOut)) {
        return false;
    }

    const QString xctrl = buildXcontrolConstraints(mol, spec);
    if (!xctrl.isEmpty()) {
        QFile cf(QDir(workDir).filePath("xcontrol.inp"));
        if (!cf.open(QIODevice::WriteOnly | QIODevice::Text)) {
            errorOut = "Cannot write xcontrol.inp: " + cf.errorString();
            return false;
        }
        cf.write(xctrl.toUtf8());
    }

    programOut = xtbExe;
    argsOut = buildXtbArgs(mol, spec);
    return true;
}

CalculationResult XtbAdapter::parseOutput(const QString& workDir, const QString& stdOut,
                                          const QString& stdErr, int exitCode) const {
    CalculationResult res;
    res.engineName = "xtb";
    res.rawOutput = stdOut + (stdErr.isEmpty() ? QString{} : ("\n[STDERR]\n" + stdErr));

    if (exitCode != 0) {
        res.success = false;
        res.statusText = QString("Failed (exit code %1)").arg(exitCode);
        res.errorMessage = stdErr.isEmpty() ? "xtb exited with non-zero status" : stdErr.trimmed();
        return res;
    }

    static const QRegularExpression reTotalEnergy(
        R"(TOTAL ENERGY\s+([-+]?\d+\.\d+)\s+Eh)");
    static const QRegularExpression reGap(
        R"(HOMO-LUMO GAP\s+([-+]?\d+\.\d+)\s+eV)");
    static const QRegularExpression reZpe(
        R"(ZERO POINT ENERGY\s+([-+]?\d+\.\d+)\s+Eh)");
    static const QRegularExpression reGibbs(
        R"(TOTAL FREE ENERGY\s+([-+]?\d+\.\d+)\s+Eh)");
    static const QRegularExpression reEnthalpy(
        R"(TOTAL ENTHALPY\s+([-+]?\d+\.\d+)\s+Eh)");
    static const QRegularExpression reDipole(
        R"(full:\s+([-+]?\d+\.\d+)\s+([-+]?\d+\.\d+)\s+([-+]?\d+\.\d+)\s+([-+]?\d+\.\d+))");
    static const QRegularExpression reEigval(
        R"(eigval\s*:\s*(.+))");

    const QStringList lines = stdOut.split('\n');
    for (const auto& line : lines) {
        if (auto m = reTotalEnergy.match(line); m.hasMatch()) {
            res.totalEnergyHartree = m.captured(1).toDouble();
        } else if (auto m = reGap.match(line); m.hasMatch()) {
            res.homoLumoGapEv = m.captured(1).toDouble();
        } else if (auto m = reZpe.match(line); m.hasMatch()) {
            res.zpeHartree = m.captured(1).toDouble();
        } else if (auto m = reGibbs.match(line); m.hasMatch()) {
            res.gibbsFreeEnergyHartree = m.captured(1).toDouble();
        } else if (auto m = reEnthalpy.match(line); m.hasMatch()) {
            res.enthalpyHartree = m.captured(1).toDouble();
        } else if (auto m = reDipole.match(line); m.hasMatch()) {
            res.dipoleVectorDebye = Vec3{
                m.captured(1).toDouble(),
                m.captured(2).toDouble(),
                m.captured(3).toDouble()
            };
            res.dipoleTotalDebye = m.captured(4).toDouble();
        } else if (auto m = reEigval.match(line); m.hasMatch()) {
            const QStringList parts = m.captured(1).trimmed().split(QRegularExpression("\\s+"),
                                                                     Qt::SkipEmptyParts);
            for (const auto& p : parts) {
                bool ok = false;
                const double val = p.toDouble(&ok);
                if (ok && std::abs(val) > 1e-6) {
                    res.frequenciesCm1.push_back(val);
                }
            }
        }
    }

    // Parse g98.out for frequencies, IR intensities, and 3N normal mode displacements
    const QString g98Path = QDir(workDir).filePath("g98.out");
    if (QFile gf(g98Path); gf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        res.frequenciesCm1.clear();
        res.irIntensitiesKmMol.clear();
        res.normalModes.clear();

        static const QRegularExpression wsRe("\\s+");
        std::vector<double> blockFreqs;
        std::vector<double> blockIr;
        std::vector<std::vector<Vec3>> blockModes;
        bool inAtomTable = false;

        auto flushBlock = [&]() {
            for (size_t k = 0; k < blockFreqs.size(); ++k) {
                res.frequenciesCm1.push_back(blockFreqs[k]);
                res.irIntensitiesKmMol.push_back(k < blockIr.size() ? blockIr[k] : 0.0);
                if (k < blockModes.size()) {
                    res.normalModes.push_back(std::move(blockModes[k]));
                }
            }
            blockFreqs.clear();
            blockIr.clear();
            blockModes.clear();
            inAtomTable = false;
        };

        while (!gf.atEnd()) {
            const QString line = QString::fromUtf8(gf.readLine());
            const QString trimmed = line.trimmed();
            if (trimmed.startsWith("Frequencies --")) {
                flushBlock();
                const QStringList parts = trimmed.mid(14).trimmed().split(wsRe, Qt::SkipEmptyParts);
                for (const auto& p : parts) blockFreqs.push_back(p.toDouble());
                blockModes.resize(blockFreqs.size());
            } else if (trimmed.startsWith("IR Inten    --")) {
                const QStringList parts = trimmed.mid(14).trimmed().split(wsRe, Qt::SkipEmptyParts);
                for (const auto& p : parts) blockIr.push_back(p.toDouble());
            } else if (trimmed.startsWith("Atom AN")) {
                inAtomTable = true;
            } else if (inAtomTable) {
                const QStringList parts = trimmed.split(wsRe, Qt::SkipEmptyParts);
                if (parts.size() >= 2 + static_cast<int>(blockFreqs.size()) * 3) {
                    bool idxOk = false;
                    parts[0].toInt(&idxOk);
                    if (idxOk) {
                        for (size_t k = 0; k < blockFreqs.size(); ++k) {
                            const int base = 2 + static_cast<int>(k) * 3;
                            blockModes[k].push_back({
                                parts[base].toDouble(),
                                parts[base + 1].toDouble(),
                                parts[base + 2].toDouble()
                            });
                        }
                    } else {
                        inAtomTable = false;
                    }
                } else if (trimmed.isEmpty()) {
                    inAtomTable = false;
                }
            }
        }
        flushBlock();
    }

    // Parse optimization history from xtbopt.log if present
    const QString optLogPath = QDir(workDir).filePath("xtbopt.log");
    if (QFile olf(optLogPath); olf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        static const QRegularExpression reOptLine(
            R"(energy:\s*([-+]?\d+\.\d+)\s+gnorm:\s*([-+]?\d+\.\d+))");
        while (!olf.atEnd()) {
            const QString line = QString::fromUtf8(olf.readLine());
            if (auto m = reOptLine.match(line); m.hasMatch()) {
                res.optEnergiesHartree.push_back(m.captured(1).toDouble());
                res.optGradNorms.push_back(m.captured(2).toDouble());
            }
        }
    }

    if (res.enthalpyHartree.has_value() && res.gibbsFreeEnergyHartree.has_value()) {
        res.entropyCalMolK = (*res.enthalpyHartree - *res.gibbsFreeEnergyHartree) /
                             298.15 * 627509.4740631;
    }

    // Parse optimized geometry if xtbopt.xyz exists
    const QString optXyzPath = QDir(workDir).filePath("xtbopt.xyz");
    if (QFile::exists(optXyzPath)) {
        const auto xyzRes = io::XyzCodec::readFile(optXyzPath, true);
        if (xyzRes.ok && !xyzRes.frames.empty()) {
            res.optimizedMolecule = xyzRes.frames.front();
        }
    }

    // Parse Mulliken/CM5 charges if charges file exists
    const QString chargesPath = QDir(workDir).filePath("charges");
    if (QFile::exists(chargesPath)) {
        QFile cf(chargesPath);
        if (cf.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream ts(&cf);
            while (!ts.atEnd()) {
                bool ok = false;
                const double q = ts.readLine().trimmed().toDouble(&ok);
                if (ok) res.mullikenCharges.push_back(q);
            }
        }
    }

    const QString trjPath = QDir(workDir).filePath("xtb.trj");
    if (QFile::exists(trjPath)) {
        const auto trjRes = io::XyzCodec::readFile(trjPath, false);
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
                const double rmsd = std::sqrt(sumSq / static_cast<double>(nAt));
                res.mdRmsdCurve.emplace_back(static_cast<double>(fi) * 10.0, rmsd);
            }
            if (!res.optimizedMolecule.has_value()) {
                res.optimizedMolecule = trjRes.frames.back();
            }
        }
    }

    if (!res.totalEnergyHartree.has_value()) {
        res.success = false;
        res.statusText = "Parse Error";
        res.errorMessage = "Could not locate TOTAL ENERGY in xtb output.";
        return res;
    }

    res.success = true;
    res.statusText = "Completed";
    return res;
}

} // namespace rho::engines
