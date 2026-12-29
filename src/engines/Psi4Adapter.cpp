#include "engines/Psi4Adapter.h"
#include "core/ElementData.h"
#include "core/RuntimeEnvironment.h"
#include "core/Units.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTextStream>
#include <cmath>

namespace rho::engines {

namespace {

QString psi4MethodString(const CalculationSpec& spec) {
    QString m = spec.method;
    if (m == "wB97X-D") m = "wb97x-d";
    else m = m.toLower();

    if (spec.dispersion == DispersionType::D3BJ && !m.contains("-d")) {
        m += "-d3bj";
    }
    return m;
}

QString psi4ReferenceString(SpinTreatment spin) {
    switch (spin) {
    case SpinTreatment::Restricted: return "rhf";
    case SpinTreatment::Unrestricted: return "uhf";
    case SpinTreatment::RestrictedOpenShell: return "rohf";
    }
    return "rhf";
}

QString buildPsi4Script(const Molecule& mol, const CalculationSpec& spec) {
    QString geomLines;
    geomLines += QString("  %1 %2\n").arg(mol.charge()).arg(mol.multiplicity());
    for (const auto& a : mol.atoms()) {
        const ElementInfo* el = ElementData::byAtomicNumber(a.atomicNumber);
        const QString sym = el ? el->symbol : "X";
        geomLines += QString("  %1 %2 %3 %4\n")
                         .arg(sym, -3)
                         .arg(a.position.x, 0, 'f', 10)
                         .arg(a.position.y, 0, 'f', 10)
                         .arg(a.position.z, 0, 'f', 10);
    }
    geomLines += "  units angstrom\n";
    if (spec.calcType == CalcType::GeometryOptimization) {
        geomLines += "  symmetry c1\n";
    }

    QString calcCall;
    const QString mStr = psi4MethodString(spec);
    switch (spec.calcType) {
    case CalcType::SinglePoint:
        calcCall = QString("energy, wfn = psi4.energy('%1', return_wfn=True)").arg(mStr);
        break;
    case CalcType::GeometryOptimization:
        calcCall = QString("energy, wfn = psi4.optimize('%1', return_wfn=True)").arg(mStr);
        break;
    case CalcType::Frequency:
        calcCall = QString("energy, wfn = psi4.frequency('%1', return_wfn=True)").arg(mStr);
        break;
    case CalcType::Gradient:
        calcCall = QString("grad, wfn = psi4.gradient('%1', return_wfn=True)\nenergy = wfn.energy()").arg(mStr);
        break;
    case CalcType::ExcitedStates:
    case CalcType::MolecularDynamics:
        calcCall = QString("energy, wfn = psi4.energy('%1', return_wfn=True)").arg(mStr);
        break;
    }

    const QString pcmBlock = (spec.solvation == SolvationModel::CPCM && !spec.solvent.isEmpty())
        ? QString("psi4.set_options({'pcm': True, 'pcm_scf_type': 'total'})\n"
                  "psi4.pcm_helper('''\n"
                  "Units = Angstrom\n"
                  "Medium {\n"
                  "  SolverType = CPCM\n"
                  "  Solvent = %1\n"
                  "}\n"
                  "Cavity {\n"
                  "  Type = GePol\n"
                  "}\n"
                  "''')\n").arg(spec.solvent)
        : QString{};

    QString isotopeLines;
    QStringList frozenLines;
    for (size_t i = 0; i < mol.atoms().size(); ++i) {
        const auto& a = mol.atoms()[i];
        if (a.isotopeMassNumber > 0) {
            isotopeLines += QString("mol.set_mass(%1, %2.0)\n").arg(i).arg(a.isotopeMassNumber);
        }
        if (a.frozen) {
            frozenLines << QString("%1 xyz").arg(i + 1);
        }
    }
    const QString frozenOption = (spec.calcType == CalcType::GeometryOptimization && !frozenLines.isEmpty())
        ? QString("psi4.set_options({'frozen_cartesian': '''\n%1\n'''})\n").arg(frozenLines.join('\n'))
        : QString{};

    const QString guessStr = (spec.initialGuess == InitialGuess::Core) ? "core" : "sad";
    int sphPts = 302, radPts = 75;
    if (spec.gridQuality == GridQuality::Coarse) { sphPts = 110; radPts = 50; }
    else if (spec.gridQuality == GridQuality::Fine) { sphPts = 434; radPts = 99; }
    else if (spec.gridQuality == GridQuality::Ultrafine) { sphPts = 590; radPts = 99; }

    return QString(R"PY(import json
import psi4

psi4.set_memory('%1 MB')
psi4.set_num_threads(%2)
psi4.core.set_output_file('psi4_output.dat', False)

mol = psi4.geometry("""
%3""")
%11
psi4.set_options({
    'basis': '%4',
    'reference': '%5',
    'e_convergence': %6,
    'maxiter': %7,
    'scf_type': '%8',
    'diis': %13,
    'damping_percentage': %14,
    'guess': '%15',
    'dft_spherical_points': %16,
    'dft_radial_points': %17,
})
%12%9
%10

result = {
    'psi4_version': psi4.__version__,
    'point_group': mol.schoenflies_symbol(),
    'total_energy': float(energy),
    'atoms': [],
    'orbital_energies': [],
    'frequencies': [],
    'ir_intensities': [],
    'normal_modes': [],
    'mulliken_charges': [],
    'lowdin_charges': [],
}

# Optimized / final coordinates in Angstrom
geom_bohr = mol.geometry().np
bohr_to_ang = 0.529177210903
for i in range(mol.natom()):
    result['atoms'].append({
        'symbol': mol.symbol(i),
        'z': int(mol.Z(i)),
        'x': float(geom_bohr[i, 0] * bohr_to_ang),
        'y': float(geom_bohr[i, 1] * bohr_to_ang),
        'z_coord': float(geom_bohr[i, 2] * bohr_to_ang),
    })

try:
    import numpy as np
    eps = wfn.epsilon_a_subset("AO", "ALL").to_array()
    result['orbital_energies'] = [float(x) for x in np.sort(np.asarray(eps).ravel())]
    result['nalpha'] = int(wfn.nalpha())
except Exception:
    pass

try:
    psi4.oeprop(wfn, 'MULLIKEN_CHARGES', 'LOWDIN_CHARGES', 'DIPOLE')
    q_mull = wfn.atomic_point_charges().np
    result['mulliken_charges'] = [float(x) for x in q_mull]
    if psi4.has_variable('LOWDIN CHARGES'):
        pass
    low = wfn.variable('LOWDIN CHARGES') if hasattr(wfn, 'variable') else None
    if low is not None:
        result['lowdin_charges'] = [float(x) for x in low.np.ravel()]
except Exception:
    pass

try:
    dip = psi4.variable('SCF DIPOLE')
    if dip is not None:
        result['dipole'] = [float(dip[0]), float(dip[1]), float(dip[2])]
except Exception:
    pass

try:
    freqs = wfn.frequencies()
    if freqs is not None:
        result['frequencies'] = [float(x) for x in np.asarray(freqs.to_array()).ravel()]
    fa = getattr(wfn, 'frequency_analysis', None)
    if isinstance(fa, dict):
        trv = list(fa['TRV'].data) if 'TRV' in fa and hasattr(fa['TRV'], 'data') else None
        if 'IR_intensity' in fa and hasattr(fa['IR_intensity'], 'data'):
            ir_all = [float(x) for x in np.asarray(fa['IR_intensity'].data).ravel()]
            if trv and len(trv) == len(ir_all):
                result['ir_intensities'] = [ir_all[i] for i, t in enumerate(trv) if t == 'V']
            else:
                result['ir_intensities'] = ir_all[-len(result['frequencies']):] if result['frequencies'] else ir_all
        if 'x' in fa and hasattr(fa['x'], 'data'):
            modes = np.asarray(fa['x'].data)  # shape (3N, n_modes)
            n_at = mol.natom()
            n_m = modes.shape[1] if modes.ndim == 2 else 0
            indices = [i for i, t in enumerate(trv) if t == 'V'] if (trv and len(trv) == n_m) else list(range(max(0, n_m - len(result['frequencies'])), n_m))
            for m in indices:
                vec = modes[:, m].reshape(n_at, 3)
                result['normal_modes'].append([[float(vec[i, 0]), float(vec[i, 1]), float(vec[i, 2])] for i in range(n_at)])
except Exception:
    pass

for key, var in [('zpe', 'ZPVE'), ('zpe', 'ZPE'), ('enthalpy', 'ENTHALPY'), ('gibbs', 'GIBBS FREE ENERGY')]:
    try:
        if key not in result and psi4.core.has_variable(var):
            result[key] = float(psi4.variable(var))
    except Exception:
        pass
if 'enthalpy' in result and 'gibbs' in result:
    # S = (H - G) / T at 298.15 K, converted Eh/K -> cal/(mol*K)
    result['entropy_cal_mol_k'] = float((result['enthalpy'] - result['gibbs']) / 298.15 * 627509.4740631)

with open('rho_psi4_result.json', 'w') as f:
    json.dump(result, f, indent=2)
)PY")
        .arg(spec.memoryMb)
        .arg(std::max(1, spec.threads))
        .arg(geomLines)
        .arg(spec.basisSet)
        .arg(psi4ReferenceString(spec.spin))
        .arg(spec.scfConvergence, 0, 'e', 1)
        .arg(spec.maxScfIterations)
        .arg(spec.useRi ? "df" : "pk")
        .arg(pcmBlock)
        .arg(calcCall)
        .arg(isotopeLines)
        .arg(frozenOption)
        .arg(spec.useDiis ? "True" : "False")
        .arg(static_cast<int>(std::round(spec.scfDamping * 100.0)))
        .arg(guessStr)
        .arg(sphPts)
        .arg(radPts);
}

} // namespace

QString Psi4Adapter::generateInputPreview(const Molecule& mol, const CalculationSpec& spec) const {
    return buildPsi4Script(mol, spec);
}

bool Psi4Adapter::prepareJob(const QString& workDir, const Molecule& mol, const CalculationSpec& spec,
                             QString& programOut, QStringList& argsOut, QString& errorOut) const {
    const QString pyExe = RuntimeEnvironment::pythonExecutable();
    if (pyExe.isEmpty()) {
        errorOut = "Python executable not found in bundled runtime or PATH.";
        return false;
    }

    const QString script = spec.rawInputOverride.trimmed().isEmpty()
                               ? buildPsi4Script(mol, spec)
                               : spec.rawInputOverride;

    const QString scriptPath = QDir(workDir).filePath("psi4_job.py");
    QFile f(scriptPath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        errorOut = "Cannot write Psi4 script: " + f.errorString();
        return false;
    }
    QTextStream ts(&f);
    ts << script;
    f.close();

    programOut = pyExe;
    argsOut = {scriptPath};
    return true;
}

CalculationResult Psi4Adapter::parseOutput(const QString& workDir, const QString& stdOut,
                                           const QString& stdErr, int exitCode) const {
    CalculationResult res;
    res.engineName = "Psi4";

    QString psi4Log;
    const QString logPath = QDir(workDir).filePath("psi4_output.dat");
    if (QFile lf(logPath); lf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        psi4Log = QString::fromUtf8(lf.readAll());
    }
    res.rawOutput = psi4Log.isEmpty()
                        ? (stdOut + (stdErr.isEmpty() ? QString{} : ("\n[STDERR]\n" + stdErr)))
                        : psi4Log;

    if (exitCode != 0) {
        res.success = false;
        res.statusText = QString("Failed (exit code %1)").arg(exitCode);
        res.errorMessage = stdErr.isEmpty() ? "Psi4 job failed" : stdErr.trimmed();
        return res;
    }

    const QString jsonPath = QDir(workDir).filePath("rho_psi4_result.json");
    QFile jf(jsonPath);
    if (!jf.open(QIODevice::ReadOnly)) {
        res.success = false;
        res.statusText = "Parse Error";
        res.errorMessage = "Psi4 finished but rho_psi4_result.json was not produced.";
        return res;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(jf.readAll());
    if (!doc.isObject()) {
        res.success = false;
        res.statusText = "Parse Error";
        res.errorMessage = "Invalid JSON in rho_psi4_result.json";
        return res;
    }

    const QJsonObject obj = doc.object();
    res.engineVersion = obj["psi4_version"].toString();
    res.pointGroup = obj["point_group"].toString();
    if (obj.contains("total_energy")) {
        res.totalEnergyHartree = obj["total_energy"].toDouble();
    }

    if (obj.contains("atoms") && obj["atoms"].isArray()) {
        Molecule opt("Optimized (Psi4)");
        for (const auto& v : obj["atoms"].toArray()) {
            const QJsonObject ao = v.toObject();
            opt.addAtom(ao["z"].toInt(),
                        {ao["x"].toDouble(), ao["y"].toDouble(), ao["z_coord"].toDouble()});
        }
        opt.perceiveBonds();
        res.optimizedMolecule = std::move(opt);
    }

    for (const auto& v : obj["orbital_energies"].toArray()) {
        res.orbitalEnergiesHartree.push_back(v.toDouble());
    }
    if (obj.contains("nalpha") && !res.orbitalEnergiesHartree.empty()) {
        const int nocc = obj["nalpha"].toInt();
        if (nocc > 0 && nocc <= static_cast<int>(res.orbitalEnergiesHartree.size())) {
            res.homoIndex = nocc - 1;
            if (nocc < static_cast<int>(res.orbitalEnergiesHartree.size())) {
                res.lumoIndex = nocc;
                res.homoLumoGapEv = (res.orbitalEnergiesHartree[res.lumoIndex] -
                                     res.orbitalEnergiesHartree[res.homoIndex]) *
                                    Units::HARTREE_TO_EV;
            }
        }
    }

    for (const auto& v : obj["frequencies"].toArray()) {
        res.frequenciesCm1.push_back(v.toDouble());
    }
    for (const auto& v : obj["ir_intensities"].toArray()) {
        res.irIntensitiesKmMol.push_back(v.toDouble());
    }
    for (const auto& mv : obj["normal_modes"].toArray()) {
        std::vector<Vec3> modeVecs;
        for (const auto& av : mv.toArray()) {
            const auto xyz = av.toArray();
            if (xyz.size() >= 3) {
                modeVecs.push_back({xyz[0].toDouble(), xyz[1].toDouble(), xyz[2].toDouble()});
            }
        }
        res.normalModes.push_back(std::move(modeVecs));
    }
    for (const auto& v : obj["mulliken_charges"].toArray()) {
        res.mullikenCharges.push_back(v.toDouble());
    }
    for (const auto& v : obj["lowdin_charges"].toArray()) {
        res.lowdinCharges.push_back(v.toDouble());
    }
    if (obj.contains("dipole") && obj["dipole"].isArray()) {
        const auto arr = obj["dipole"].toArray();
        if (arr.size() >= 3) {
            const Vec3 d{arr[0].toDouble(), arr[1].toDouble(), arr[2].toDouble()};
            res.dipoleVectorDebye = d;
            res.dipoleTotalDebye = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        }
    }

    if (obj.contains("zpe")) res.zpeHartree = obj["zpe"].toDouble();
    if (obj.contains("enthalpy")) res.enthalpyHartree = obj["enthalpy"].toDouble();
    if (obj.contains("gibbs")) res.gibbsFreeEnergyHartree = obj["gibbs"].toDouble();
    if (obj.contains("entropy_cal_mol_k")) res.entropyCalMolK = obj["entropy_cal_mol_k"].toDouble();

    // Extract optimization step energies from Psi4 output log if present
    static const QRegularExpression reOptStep(R"(~\s+\d+\s+([-+]?\d+\.\d+))");
    for (const auto& line : psi4Log.split('\n')) {
        if (auto m = reOptStep.match(line); m.hasMatch()) {
            res.optEnergiesHartree.push_back(m.captured(1).toDouble());
        }
    }

    res.success = res.totalEnergyHartree.has_value();
    res.statusText = res.success ? "Completed" : "Parse Error";
    return res;
}

} // namespace rho::engines
