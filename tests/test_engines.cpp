#include "core/Molecule.h"
#include "core/RuntimeEnvironment.h"
#include "engines/CalculationManager.h"
#include "engines/EngineRegistry.h"
#include "io/ChemistryBridge.h"
#include "viz/CubeIsosurface.h"

#include <QtTest>
#include <cmath>

class TestEngines : public QObject {
    Q_OBJECT

private slots:
    void testBundledRuntimeDiscovery() {
        QVERIFY(rho::RuntimeEnvironment::hasBundledRuntime());
        const QString py = rho::RuntimeEnvironment::pythonExecutable();
        QVERIFY(!py.isEmpty());
        QVERIFY(py.contains("runtime"));

        const auto engines = rho::engines::EngineRegistry::probeAvailableEngines();
        bool xtbReady = false, psi4Ready = false, pyscfReady = false;
        for (const auto& e : engines) {
            if (e.id == rho::engines::EngineId::Xtb) xtbReady = e.executableFound;
            if (e.id == rho::engines::EngineId::Psi4) psi4Ready = e.executableFound;
            if (e.id == rho::engines::EngineId::PySCF) pyscfReady = e.executableFound;
        }
        QVERIFY(xtbReady);
        QVERIFY(psi4Ready);
        QVERIFY(pyscfReady);
    }

    void testXtbWaterSinglePointAndOpt() {
        rho::engines::CalculationManager mgr;
        rho::engines::CalculationSpec spec;
        spec.engine = rho::engines::EngineId::Xtb;
        spec.calcType = rho::engines::CalcType::SinglePoint;
        spec.method = "GFN2-xTB";
        spec.threads = 2;

        const auto water = rho::Molecule::createWater();
        const auto res = mgr.runSynchronously(water, spec, 60000);
        QVERIFY2(res.success, qPrintable(res.errorMessage));
        QVERIFY(res.totalEnergyHartree.has_value());
        // GFN2-xTB total energy for H2O is ~ -5.07 Eh
        QVERIFY(std::abs(*res.totalEnergyHartree - (-5.07)) < 0.2);
        QVERIFY(res.dipoleTotalDebye.has_value());
        QVERIFY(res.mullikenCharges.size() == 3);
    }

    void testPsi4HydrogenAndWaterReference() {
        rho::engines::CalculationManager mgr;
        rho::engines::CalculationSpec spec;
        spec.engine = rho::engines::EngineId::Psi4;
        spec.calcType = rho::engines::CalcType::SinglePoint;
        spec.method = "HF";
        spec.basisSet = "STO-3G";
        spec.threads = 2;

        rho::Molecule h2("H2");
        h2.addAtom(1, {0.0, 0.0, 0.0});
        h2.addAtom(1, {0.0, 0.0, 0.74});

        const auto resH2 = mgr.runSynchronously(h2, spec, 60000);
        QVERIFY2(resH2.success, qPrintable(resH2.errorMessage));
        QVERIFY(resH2.totalEnergyHartree.has_value());
        // RHF/STO-3G H2 at 0.74 A is ~ -1.1167 Eh
        QVERIFY(std::abs(*resH2.totalEnergyHartree - (-1.1167)) < 0.01);
        QVERIFY(resH2.homoLumoGapEv.has_value());

        const auto resWater = mgr.runSynchronously(rho::Molecule::createWater(), spec, 60000);
        QVERIFY2(resWater.success, qPrintable(resWater.errorMessage));
        // RHF/STO-3G H2O is ~ -74.96 Eh
        QVERIFY(std::abs(*resWater.totalEnergyHartree - (-74.96)) < 0.05);
    }

    void testPyscfSinglePointAndTddft() {
        rho::engines::CalculationManager mgr;
        rho::engines::CalculationSpec spec;
        spec.engine = rho::engines::EngineId::PySCF;
        spec.calcType = rho::engines::CalcType::ExcitedStates;
        spec.method = "HF";
        spec.basisSet = "STO-3G";
        spec.nExcitedStates = 3;
        spec.threads = 2;

        const auto res = mgr.runSynchronously(rho::Molecule::createWater(), spec, 60000);
        QVERIFY2(res.success, qPrintable(res.errorMessage));
        QVERIFY(res.totalEnergyHartree.has_value());
        QVERIFY(std::abs(*res.totalEnergyHartree - (-74.96)) < 0.05);
        QCOMPARE(res.excitedStates.size(), size_t{3});
        QVERIFY(res.excitedStates[0].energyEv > 5.0);
    }

    void testRdkitSmilesAndParallelBatchXtb() {
        const auto ethanol = rho::io::ChemistryBridge::moleculeFromSmiles("CCO", true);
        QVERIFY2(ethanol.ok, qPrintable(ethanol.error));
        QCOMPARE(ethanol.molecule.atoms().size(), size_t{9});

        const auto confs = rho::io::ChemistryBridge::generateConformers("CCCC", 4);
        QVERIFY2(confs.ok, qPrintable(confs.error));
        QVERIFY(confs.conformers.size() >= 2);

        std::vector<rho::Molecule> mols;
        for (const auto& c : confs.conformers) mols.push_back(c.molecule);

        const auto batch = rho::io::ChemistryBridge::runParallelBatchXtb(mols, {"--gfn", "2", "--sp"}, 2);
        QVERIFY2(batch.ok, qPrintable(batch.error));
        QCOMPARE(batch.items.size(), mols.size());
        for (const auto& item : batch.items) {
            QVERIFY2(item.ok, qPrintable(item.error));
            QVERIFY(item.energyHartree.has_value());
        }
    }

    void testFrozenAtomsAndInchi() {
        // 1. InChI build + identifier roundtrip
        const auto molRes = rho::io::ChemistryBridge::moleculeFromSmiles("InChI=1S/CH4/h1H4", true);
        QVERIFY2(molRes.ok, qPrintable(molRes.error));
        QCOMPARE(molRes.molecule.atoms().size(), size_t{5});

        QString smi, inchi, err;
        QVERIFY2(rho::io::ChemistryBridge::toIdentifiers(molRes.molecule, smi, inchi, &err),
                 qPrintable(err));
        QVERIFY(inchi.contains("CH4"));

        // 2. xtb frozen-atom constraint verification
        rho::Molecule h2("H2_frozen");
        const auto h1 = h2.addAtom(1, {0.0, 0.0, 0.0}, 0, 0, {}, true);
        const auto h2id = h2.addAtom(1, {0.0, 0.0, 1.20}, 0, 0, {}, false);
        h2.addBond(h1, h2id, 1);

        rho::engines::CalculationManager mgr;
        rho::engines::CalculationSpec spec;
        spec.engine = rho::engines::EngineId::Xtb;
        spec.calcType = rho::engines::CalcType::GeometryOptimization;
        spec.method = "GFN2-xTB";
        spec.threads = 1;

        const auto optRes = mgr.runSynchronously(h2, spec, 60000);
        QVERIFY2(optRes.success, qPrintable(optRes.errorMessage));
        QVERIFY(optRes.optimizedMolecule.has_value());
        const auto& optAtoms = optRes.optimizedMolecule->atoms();
        QCOMPARE(optAtoms.size(), size_t{2});
        // Frozen atom 0 must remain at origin
        QVERIFY(std::abs(optAtoms[0].position.x) < 1e-4);
        QVERIFY(std::abs(optAtoms[0].position.y) < 1e-4);
        QVERIFY(std::abs(optAtoms[0].position.z) < 1e-4);
        // Unfrozen atom 1 must relax toward ~0.77 A
        QVERIFY(std::abs(optAtoms[1].position.z - 1.20) > 0.1);
    }

    void testSymmetryCubeIsosurfaceAndFrequencies() {
        rho::engines::CalculationManager mgr;

        // 1. PySCF symmetry + cube generation + marching tetrahedra isosurface
        rho::engines::CalculationSpec pySpec;
        pySpec.engine = rho::engines::EngineId::PySCF;
        pySpec.calcType = rho::engines::CalcType::SinglePoint;
        pySpec.method = "HF";
        pySpec.basisSet = "STO-3G";
        pySpec.generateCubeFiles = true;
        pySpec.threads = 2;

        const auto pyRes = mgr.runSynchronously(rho::Molecule::createWater(), pySpec, 60000);
        QVERIFY2(pyRes.success, qPrintable(pyRes.errorMessage));
        QCOMPARE(pyRes.pointGroup, QString("C2v"));
        QVERIFY(!pyRes.homoCubeText.isEmpty());
        QVERIFY(!pyRes.densityCubeText.isEmpty());

        const auto grid = rho::viz::parseGaussianCube(pyRes.homoCubeText);
        QVERIFY(grid.valid);
        const auto posMesh = rho::viz::extractIsosurface(grid, 0.02f);
        const auto negMesh = rho::viz::extractIsosurface(grid, -0.02f);
        QVERIFY(!posMesh.empty());
        QVERIFY(!negMesh.empty());
        QVERIFY(!pyRes.nciRdgCubeText.isEmpty());
        QVERIFY(!pyRes.nciSignCubeText.isEmpty());
        QVERIFY(!pyRes.nciScatter.empty());
        const auto rdgGrid = rho::viz::parseGaussianCube(pyRes.nciRdgCubeText);
        const auto signGrid = rho::viz::parseGaussianCube(pyRes.nciSignCubeText);
        QVERIFY(rdgGrid.valid);
        QVERIFY(signGrid.valid);
        rho::viz::SurfaceMesh nciAttr, nciVdw, nciRep;
        rho::viz::extractNciIsosurfaces(rdgGrid, signGrid, 0.5f, nciAttr, nciVdw, nciRep);

        rho::engines::CalculationSpec smdSpec;
        smdSpec.engine = rho::engines::EngineId::PySCF;
        smdSpec.calcType = rho::engines::CalcType::SinglePoint;
        smdSpec.method = "B3LYP";
        smdSpec.basisSet = "STO-3G";
        smdSpec.solvation = rho::engines::SolvationModel::SMD;
        smdSpec.solvent = "water";
        smdSpec.threads = 2;
        const auto smdRes = mgr.runSynchronously(rho::Molecule::createWater(), smdSpec, 60000);
        if (smdRes.success || !smdRes.errorMessage.contains("SMD module is not available")) {
            QVERIFY2(smdRes.success, qPrintable(smdRes.errorMessage));
            QVERIFY(smdRes.totalEnergyHartree.has_value());
        }

        // 2. Psi4 frequency + entropy on H2
        rho::Molecule h2("H2");
        h2.addAtom(1, {0.0, 0.0, 0.0});
        h2.addAtom(1, {0.0, 0.0, 0.712});

        rho::engines::CalculationSpec psiSpec;
        psiSpec.engine = rho::engines::EngineId::Psi4;
        psiSpec.calcType = rho::engines::CalcType::Frequency;
        psiSpec.method = "HF";
        psiSpec.basisSet = "STO-3G";
        psiSpec.threads = 2;

        const auto freqRes = mgr.runSynchronously(h2, psiSpec, 60000);
        QVERIFY2(freqRes.success, qPrintable(freqRes.errorMessage));
        QVERIFY(!freqRes.frequenciesCm1.empty());
        QVERIFY(!freqRes.normalModes.empty());
        QVERIFY(freqRes.zpeHartree.has_value());
        QVERIFY(freqRes.entropyCalMolK.has_value());

        // 3. xtb Frequency (g98.out normal modes & IR intensities) + async signal delivery
        rho::engines::CalculationSpec xtbFreq;
        xtbFreq.engine = rho::engines::EngineId::Xtb;
        xtbFreq.calcType = rho::engines::CalcType::Frequency;
        xtbFreq.method = "GFN2-xTB";
        xtbFreq.threads = 1;

        QSignalSpy spy(&mgr, &rho::engines::CalculationManager::jobFinished);
        mgr.submitCalculation(rho::Molecule::createWater(), xtbFreq);
        QVERIFY(spy.wait(60000));
        QCOMPARE(spy.count(), 1);
        const auto asyncRes = spy.takeFirst().at(1).value<rho::engines::CalculationResult>();
        QVERIFY2(asyncRes.success, qPrintable(asyncRes.errorMessage));
        QVERIFY(asyncRes.frequenciesCm1.size() >= 3);
        QVERIFY(asyncRes.irIntensitiesKmMol.size() >= 3);
        QVERIFY(asyncRes.normalModes.size() >= 3);

        rho::engines::CalculationSpec mdSpec;
        mdSpec.engine = rho::engines::EngineId::Xtb;
        mdSpec.calcType = rho::engines::CalcType::MolecularDynamics;
        mdSpec.method = "GFN2-xTB";
        mdSpec.mdTimePs = 0.05;
        mdSpec.mdTimeStepFs = 1.0;
        mdSpec.mdTempK = 300.0;
        mdSpec.threads = 2;
        const auto mdRes = mgr.runSynchronously(rho::Molecule::createWater(), mdSpec, 60000);
        QVERIFY2(mdRes.success, qPrintable(mdRes.errorMessage));
        QVERIFY(mdRes.mdRmsdCurve.size() >= 3);
        QVERIFY(mdRes.mdRmsdCurve.front().second < 1e-6);
        QVERIFY(mdRes.mdRmsdCurve.back().second < 0.5);

        if (!rho::RuntimeEnvironment::findEngineExecutable("cp2k.ssmp").isEmpty()) {
            rho::engines::CalculationSpec cp2kSpec;
            cp2kSpec.engine = rho::engines::EngineId::Cp2k;
            cp2kSpec.calcType = rho::engines::CalcType::SinglePoint;
            cp2kSpec.method = "PBE";
            cp2kSpec.basisSet = "DZVP-MOLOPT-SR-GTH";
            cp2kSpec.gpuBackend = rho::engines::GpuBackend::Cuda;
            cp2kSpec.threads = 12;
            const auto cp2kRes = mgr.runSynchronously(rho::Molecule::createWater(), cp2kSpec, 60000);
            QVERIFY2(cp2kRes.success, qPrintable(cp2kRes.errorMessage));
            QVERIFY(cp2kRes.executionDevice.contains("CUDA"));
            QVERIFY(cp2kRes.totalEnergyHartree.has_value());
            QVERIFY(std::abs(*cp2kRes.totalEnergyHartree - (-17.22)) < 0.1);

            cp2kSpec.calcType = rho::engines::CalcType::MolecularDynamics;
            cp2kSpec.mdTimePs = 0.005;
            cp2kSpec.mdTimeStepFs = 1.0;
            cp2kSpec.mdTempK = 300.0;
            const auto cp2kMdRes = mgr.runSynchronously(rho::Molecule::createWater(), cp2kSpec, 60000);
            QVERIFY2(cp2kMdRes.success, qPrintable(cp2kMdRes.errorMessage));
            QVERIFY(cp2kMdRes.mdRmsdCurve.size() >= 3);
        }

        rho::engines::CalculationSpec strictCuda;
        strictCuda.engine = rho::engines::EngineId::PySCF;
        strictCuda.calcType = rho::engines::CalcType::SinglePoint;
        strictCuda.method = "HF";
        strictCuda.basisSet = "STO-3G";
        strictCuda.gpuBackend = rho::engines::GpuBackend::Cuda;
        const auto strictRes = mgr.runSynchronously(h2, strictCuda, 30000);
        QVERIFY(!strictRes.success);
        QVERIFY(strictRes.errorMessage.contains("gpu4pyscf"));

        rho::engines::CalculationSpec gasSpec;
        gasSpec.engine = rho::engines::EngineId::PySCF;
        gasSpec.calcType = rho::engines::CalcType::SinglePoint;
        gasSpec.method = "B3LYP";
        gasSpec.basisSet = "def2-SVP";
        gasSpec.gpuBackend = rho::engines::GpuBackend::CpuOnly;
        const auto gasRes = mgr.runSynchronously(rho::Molecule::createWater(), gasSpec, 60000);
        QVERIFY2(gasRes.success, qPrintable(gasRes.errorMessage));
        gasSpec.solvation = rho::engines::SolvationModel::SMD;
        gasSpec.solvent = "water";
        const auto solvRes = mgr.runSynchronously(rho::Molecule::createWater(), gasSpec, 60000);
        if (!solvRes.success && solvRes.errorMessage.contains("SMD module is not available")) {
            QSKIP("PySCF build lacks SMD module");
        }
        QVERIFY2(solvRes.success, qPrintable(solvRes.errorMessage));
        const double dGsolvKcal = (*solvRes.totalEnergyHartree - *gasRes.totalEnergyHartree) * 627.509474;
        QVERIFY(dGsolvKcal < -4.0 && dGsolvKcal > -12.0);
    }
};

QTEST_MAIN(TestEngines)
#include "test_engines.moc"
