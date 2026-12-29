#include "engines/PyscfAdapter.h"
#include "core/ElementData.h"
#include "core/RuntimeEnvironment.h"
#include "core/Units.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>
#include <cmath>

namespace rho::engines {

namespace {

QString buildPyscfScript(const Molecule& mol, const CalculationSpec& spec) {
    QString atomStr;
    for (const auto& a : mol.atoms()) {
        const ElementInfo* el = ElementData::byAtomicNumber(a.atomicNumber);
        const QString sym = el ? el->symbol : "X";
        atomStr += QString("    %1 %2 %3 %4;\n")
                       .arg(sym)
                       .arg(a.position.x, 0, 'f', 10)
                       .arg(a.position.y, 0, 'f', 10)
                       .arg(a.position.z, 0, 'f', 10);
    }

    QString xc = spec.method;
    if (xc == "M06-2X") xc = "m062x";
    else xc = xc.toLower();

    const bool isHF = (spec.method == "HF" || spec.method == "MP2" || spec.method == "CCSD");
    const QString scfClass = (spec.spin == SpinTreatment::Unrestricted)
        ? (isHF ? "scf.UHF" : "dft.UKS")
        : (spec.spin == SpinTreatment::RestrictedOpenShell
               ? (isHF ? "scf.ROHF" : "dft.ROKS")
               : (isHF ? "scf.RHF" : "dft.RKS"));

    const QString xcLine = isHF ? "" : QString("mf.xc = '%1'\n").arg(xc);
    int gridLvl = 3;
    if (spec.gridQuality == GridQuality::Coarse) gridLvl = 1;
    else if (spec.gridQuality == GridQuality::Fine) gridLvl = 4;
    else if (spec.gridQuality == GridQuality::Ultrafine) gridLvl = 5;
    const QString gridLine = isHF ? "" : QString("mf.grids.level = %1\n").arg(gridLvl);
    const QString dfLine = spec.useRi ? "mf = mf.density_fit()\n" : "";
    const QString guessStr = (spec.initialGuess == InitialGuess::Core) ? "1e" : "minao";
    const QString diisLine = spec.useDiis ? "" : "mf.diis = None\n";
    const QString dampLine = (spec.scfDamping > 0.0)
                                 ? QString("mf.damp = %1\n").arg(spec.scfDamping, 0, 'f', 2)
                                 : QString{};
    QString solvLine;
    if (spec.solvation == SolvationModel::SMD) {
        QString solvName = spec.solvent.trimmed();
        if (solvName.isEmpty()) solvName = "water";
        solvName.replace('\'', "");
        solvLine = QString("mf = mf.SMD()\nmf.with_solvent.solvent = '%1'\n").arg(solvName);
    }
    QString gpuLine = "exec_device = 'CPU'\n";
    if (spec.gpuBackend == GpuBackend::Cuda) {
        gpuLine =
            "import sys\n"
            "try:\n"
            "    import gpu4pyscf\n"
            "    mf = mf.to_gpu()\n"
            "    exec_device = 'CUDA (gpu4pyscf)'\n"
            "except Exception as exc:\n"
            "    sys.stderr.write('CUDA requested for PySCF but gpu4pyscf failed: ' + str(exc) + '\\n')\n"
            "    sys.exit(2)\n";
    } else if (spec.gpuBackend == GpuBackend::Auto) {
        gpuLine =
            "exec_device = 'CPU'\n"
            "try:\n"
            "    import gpu4pyscf\n"
            "    mf = mf.to_gpu()\n"
            "    exec_device = 'CUDA (gpu4pyscf)'\n"
            "except Exception:\n"
            "    pass\n";
    }

    QString postScf;
    if (spec.method == "MP2") {
        postScf = "from pyscf import mp\nmp2 = mp.MP2(mf).run()\ntotal_energy = float(mp2.e_tot)\n";
    } else if (spec.method == "CCSD") {
        postScf = "from pyscf import cc\nmycc = cc.CCSD(mf).run()\ntotal_energy = float(mycc.e_tot)\n";
    } else {
        postScf = "total_energy = float(mf.e_tot)\n";
    }

    QString extraCalc;
    if (spec.calcType == CalcType::ExcitedStates) {
        const QString tdCall = (spec.excitedMethod == ExcitedMethod::TDA_CIS)
                                   ? "td = tddft.TDA(mf)"
                                   : "td = tddft.TDDFT(mf)";
        extraCalc = QString(
            "from pyscf import tddft\n"
            "%4\n"
            "td.nstates = %1\n"
            "td.singlet = %2\n"
            "td.kernel()\n"
            "if hasattr(td, 'converged') and td.converged is not None:\n"
            "    import numpy as np\n"
            "    if not bool(np.all(td.converged)):\n"
            "        result['td_unconverged'] = True\n"
            "osc = td.oscillator_strength(gauge='length')\n"
            "for i, e_au in enumerate(td.e):\n"
            "    e_ev = float(e_au * 27.211386245988)\n"
            "    if e_ev <= 0.05:\n"
            "        result['td_instability'] = True\n"
            "        continue\n"
            "    if e_ev < 0.50:\n"
            "        result['td_instability'] = True\n"
            "    wl = 1239.841984 / e_ev\n"
            "    result['excited_states'].append({\n"
            "        'index': i + 1,\n"
            "        'multiplicity': '%3',\n"
            "        'energy_ev': e_ev,\n"
            "        'wavelength_nm': wl,\n"
            "        'oscillator_strength': float(osc[i]) if i < len(osc) else 0.0,\n"
            "    })\n")
            .arg(spec.nExcitedStates)
            .arg(spec.excitedTriplets ? "False" : "True")
            .arg(spec.excitedTriplets ? "Triplet" : "Singlet")
            .arg(tdCall);
    } else if (spec.calcType == CalcType::GeometryOptimization) {
        extraCalc =
            "from pyscf.geomopt.geometric_solver import optimize\n"
            "mol_eq = optimize(mf, maxsteps=100)\n"
            "coords = mol_eq.atom_coords(unit='Angstrom')\n"
            "for i in range(mol_eq.natm):\n"
            "    result['atoms'].append({\n"
            "        'symbol': mol_eq.atom_symbol(i),\n"
            "        'z': int(mol_eq.atom_charge(i)),\n"
            "        'x': float(coords[i, 0]),\n"
            "        'y': float(coords[i, 1]),\n"
            "        'z_coord': float(coords[i, 2]),\n"
            "    })\n";
    }

    const QString cubeBlock = spec.generateCubeFiles
        ? QString(
            "try:\n"
            "    import numpy as np\n"
            "    from pyscf.dft import numint\n"
            "    from pyscf.tools import cubegen\n"
            "    dm = mf.make_rdm1()\n"
            "    if isinstance(dm, (tuple, list)) or getattr(dm, 'ndim', 2) == 3:\n"
            "        dm = dm[0] + dm[1]\n"
            "    cubegen.density(mol, 'density.cube', dm, nx=40, ny=40, nz=40)\n"
            "    mo_c = mf.mo_coeff[0] if isinstance(mf.mo_coeff, (tuple, list)) or getattr(mf.mo_coeff, 'ndim', 2) == 3 else mf.mo_coeff\n"
            "    nocc = int(mol.nelec[0])\n"
            "    if nocc > 0:\n"
            "        cubegen.orbital(mol, 'homo.cube', mo_c[:, nocc - 1], nx=40, ny=40, nz=40)\n"
            "    if nocc < mo_c.shape[1]:\n"
            "        cubegen.orbital(mol, 'lumo.cube', mo_c[:, nocc], nx=40, ny=40, nz=40)\n"
            "    nci_cube = cubegen.Cube(mol, nx=32, ny=32, nz=32)\n"
            "    coords = nci_cube.get_coords()\n"
            "    ao = numint.eval_ao(mol, coords, deriv=2)\n"
            "    rho_all = numint.eval_rho(mol, ao, dm, xctype='MGGA')\n"
            "    rho_v = np.maximum(rho_all[0], 1e-12)\n"
            "    gnorm = np.sqrt(rho_all[1]**2 + rho_all[2]**2 + rho_all[3]**2)\n"
            "    rdg = np.minimum(gnorm / (2.0 * (3.0 * np.pi**2)**(1.0 / 3.0) * rho_v**(4.0 / 3.0)), 10.0)\n"
            "    c0 = ao[0] @ dm\n"
            "    c1 = ao[1] @ dm\n"
            "    c2 = ao[2] @ dm\n"
            "    c3 = ao[3] @ dm\n"
            "    dxx = 2.0 * (np.einsum('pi,pi->p', ao[4], c0) + np.einsum('pi,pi->p', ao[1], c1))\n"
            "    dxy = 2.0 * (np.einsum('pi,pi->p', ao[5], c0) + np.einsum('pi,pi->p', ao[1], c2))\n"
            "    dxz = 2.0 * (np.einsum('pi,pi->p', ao[6], c0) + np.einsum('pi,pi->p', ao[1], c3))\n"
            "    dyy = 2.0 * (np.einsum('pi,pi->p', ao[7], c0) + np.einsum('pi,pi->p', ao[2], c2))\n"
            "    dyz = 2.0 * (np.einsum('pi,pi->p', ao[8], c0) + np.einsum('pi,pi->p', ao[2], c3))\n"
            "    dzz = 2.0 * (np.einsum('pi,pi->p', ao[9], c0) + np.einsum('pi,pi->p', ao[3], c3))\n"
            "    H = np.empty((len(coords), 3, 3))\n"
            "    H[:, 0, 0], H[:, 1, 1], H[:, 2, 2] = dxx, dyy, dzz\n"
            "    H[:, 0, 1] = H[:, 1, 0] = dxy\n"
            "    H[:, 0, 2] = H[:, 2, 0] = dxz\n"
            "    H[:, 1, 2] = H[:, 2, 1] = dyz\n"
            "    lam2 = np.linalg.eigvalsh(H)[:, 1]\n"
            "    sign_l2_rho = np.sign(lam2) * rho_v\n"
            "    nci_cube.write(rdg.reshape(nci_cube.nx, nci_cube.ny, nci_cube.nz), 'nci_rdg.cube')\n"
            "    nci_cube.write(sign_l2_rho.reshape(nci_cube.nx, nci_cube.ny, nci_cube.nz), 'nci_sign.cube')\n"
            "    mask = (rdg <= 1.2) & (np.abs(sign_l2_rho) <= 0.1)\n"
            "    s_vals = sign_l2_rho[mask]\n"
            "    r_vals = rdg[mask]\n"
            "    step = max(1, len(s_vals) // 1500)\n"
            "    result['nci_scatter'] = [[float(s_vals[i]), float(r_vals[i])] for i in range(0, len(s_vals), step)]\n"
            "except Exception:\n"
            "    pass\n")
        : QString{};

    return QString(R"PY(import json
import pyscf
from pyscf import gto, scf, dft

pyscf.lib.num_threads(%1)

try:
    mol = gto.M(
        atom="""
%2""",
        basis='%3',
        charge=%4,
        spin=%5,
        unit='Angstrom',
        symmetry=True,
        verbose=4
    )
except Exception:
    mol = gto.M(
        atom="""
%2""",
        basis='%3',
        charge=%4,
        spin=%5,
        unit='Angstrom',
        symmetry=False,
        verbose=4
    )

mf = %6(mol)
%7%13%8%18%19mf.init_guess = '%14'
%15%16mf.conv_tol = %9
mf.max_cycle = %10
mf.kernel()

result = {
    'pyscf_version': pyscf.__version__,
    'execution_device': exec_device,
    'point_group': getattr(mol, 'groupname', ''),
    'converged': bool(mf.converged),
    'total_energy': 0.0,
    'atoms': [],
    'orbital_energies': [],
    'mulliken_charges': [],
    'excited_states': [],
}

%11result['total_energy'] = total_energy

if hasattr(mf, 'mo_energy') and mf.mo_energy is not None:
    mo_e = mf.mo_energy[0] if isinstance(mf.mo_energy, (tuple, list)) or getattr(mf.mo_energy, 'ndim', 1) == 2 else mf.mo_energy
    result['orbital_energies'] = [float(x) for x in mo_e]
    result['nalpha'] = int(mol.nelec[0])

try:
    pop, chg = mf.mulliken_pop(verbose=0)
    result['mulliken_charges'] = [float(x) for x in chg]
except Exception:
    pass

try:
    dip = mf.dip_moment(unit='Debye', verbose=0)
    result['dipole'] = [float(dip[0]), float(dip[1]), float(dip[2])]
except Exception:
    pass

%12%17
with open('rho_pyscf_result.json', 'w') as f:
    json.dump(result, f, indent=2)
)PY")
        .arg(std::max(1, spec.threads))
        .arg(atomStr)
        .arg(spec.basisSet)
        .arg(mol.charge())
        .arg(std::max(0, mol.multiplicity() - 1))
        .arg(scfClass)
        .arg(xcLine)
        .arg(dfLine)
        .arg(spec.scfConvergence, 0, 'e', 1)
        .arg(spec.maxScfIterations)
        .arg(postScf)
        .arg(extraCalc)
        .arg(gridLine)
        .arg(guessStr)
        .arg(diisLine)
        .arg(dampLine)
        .arg(cubeBlock)
        .arg(solvLine)
        .arg(gpuLine);
}

} // namespace

QString PyscfAdapter::generateInputPreview(const Molecule& mol, const CalculationSpec& spec) const {
    return buildPyscfScript(mol, spec);
}

bool PyscfAdapter::prepareJob(const QString& workDir, const Molecule& mol, const CalculationSpec& spec,
                              QString& programOut, QStringList& argsOut, QString& errorOut) const {
    if (spec.calcType == CalcType::GeometryOptimization) {
        for (const auto& a : mol.atoms()) {
            if (a.frozen) {
                errorOut = "Frozen-atom constraints are not supported in the PySCF geometry optimization adapter. Use xtb or Psi4 for constrained optimizations.";
                return false;
            }
        }
    }

    const QString pyExe = RuntimeEnvironment::pythonExecutable();
    if (pyExe.isEmpty()) {
        errorOut = "Python executable not found in bundled runtime or PATH.";
        return false;
    }

    const QString script = spec.rawInputOverride.trimmed().isEmpty()
                               ? buildPyscfScript(mol, spec)
                               : spec.rawInputOverride;

    const QString scriptPath = QDir(workDir).filePath("pyscf_job.py");
    QFile f(scriptPath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        errorOut = "Cannot write PySCF script: " + f.errorString();
        return false;
    }
    QTextStream ts(&f);
    ts << script;
    f.close();

    programOut = pyExe;
    argsOut = {scriptPath};
    return true;
}

CalculationResult PyscfAdapter::parseOutput(const QString& workDir, const QString& stdOut,
                                            const QString& stdErr, int exitCode) const {
    CalculationResult res;
    res.engineName = "PySCF";
    res.rawOutput = stdOut + (stdErr.isEmpty() ? QString{} : ("\n[STDERR]\n" + stdErr));

    if (exitCode != 0) {
        res.success = false;
        res.statusText = QString("Failed (exit code %1)").arg(exitCode);
        res.errorMessage = stdErr.isEmpty() ? QString("PySCF job failed (exit code %1)").arg(exitCode) : stdErr.trimmed();
        return res;
    }

    const QString jsonPath = QDir(workDir).filePath("rho_pyscf_result.json");
    QFile jf(jsonPath);
    if (!jf.open(QIODevice::ReadOnly)) {
        res.success = false;
        res.statusText = "Parse Error";
        res.errorMessage = "PySCF finished but rho_pyscf_result.json was not produced.";
        return res;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(jf.readAll());
    if (!doc.isObject()) {
        res.success = false;
        res.statusText = "Parse Error";
        res.errorMessage = "Invalid JSON in rho_pyscf_result.json";
        return res;
    }

    const QJsonObject obj = doc.object();
    res.engineVersion = obj["pyscf_version"].toString();
    res.executionDevice = obj["execution_device"].toString();
    res.pointGroup = obj["point_group"].toString();
    if (!obj["converged"].toBool(true)) {
        res.success = false;
        res.statusText = "SCF Did Not Converge";
        res.errorMessage = "SCF failed to converge within max iterations.";
        return res;
    }

    res.totalEnergyHartree = obj["total_energy"].toDouble();

    if (obj.contains("atoms") && obj["atoms"].isArray() && !obj["atoms"].toArray().isEmpty()) {
        Molecule opt("Optimized (PySCF)");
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

    for (const auto& v : obj["mulliken_charges"].toArray()) {
        res.mullikenCharges.push_back(v.toDouble());
    }

    if (obj.contains("dipole") && obj["dipole"].isArray()) {
        const auto arr = obj["dipole"].toArray();
        if (arr.size() >= 3) {
            const Vec3 d{arr[0].toDouble(), arr[1].toDouble(), arr[2].toDouble()};
            res.dipoleVectorDebye = d;
            res.dipoleTotalDebye = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        }
    }

    for (const auto& v : obj["excited_states"].toArray()) {
        const QJsonObject es = v.toObject();
        ExcitedState s;
        s.stateIndex = es["index"].toInt();
        s.multiplicity = es["multiplicity"].toString();
        s.energyEv = es["energy_ev"].toDouble();
        s.wavelengthNm = es["wavelength_nm"].toDouble();
        s.oscillatorStrength = es["oscillator_strength"].toDouble();
        res.excitedStates.push_back(s);
    }

    auto readCube = [&](const QString& fname) -> QString {
        QFile cf(QDir(workDir).filePath(fname));
        if (cf.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return QString::fromUtf8(cf.readAll());
        }
        return {};
    };
    res.homoCubeText = readCube("homo.cube");
    res.lumoCubeText = readCube("lumo.cube");
    res.densityCubeText = readCube("density.cube");
    res.nciRdgCubeText = readCube("nci_rdg.cube");
    res.nciSignCubeText = readCube("nci_sign.cube");
    for (const auto& pt : obj["nci_scatter"].toArray()) {
        const auto arr = pt.toArray();
        if (arr.size() >= 2) {
            res.nciScatter.emplace_back(arr[0].toDouble(), arr[1].toDouble());
        }
    }

    res.success = true;
    if (obj["td_instability"].toBool(false)) {
        res.statusText = "Completed (Unstable State Warning)";
        res.errorMessage = "Near-zero or negative TD-DFT excitation detected; verify geometry, spin state, or PySCF version.";
    } else if (obj["td_unconverged"].toBool(false)) {
        res.statusText = "Completed (Partial TD-DFT Convergence)";
        res.errorMessage = "One or more higher excited-state roots did not fully converge.";
    } else {
        res.statusText = "Completed";
    }
    return res;
}

} // namespace rho::engines
