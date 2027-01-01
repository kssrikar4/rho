#include "core/MolecularProperties.h"
#include "core/Molecule.h"
#include "core/Units.h"
#include "engines/CalculationManager.h"
#include "engines/EngineRegistry.h"
#include "ui/SpectrumPlotWidget.h"

#include <QColor>
#include <QImage>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <cmath>

namespace {

bool isEngineAvailable(rho::engines::EngineId id) {
    for (const auto& e : rho::engines::EngineRegistry::probeAvailableEngines()) {
        if (e.id == id && e.executableFound) return true;
    }
    return false;
}

rho::Vec3 rotatePoint(const rho::Vec3& p, double rx, double ry, double rz) {
    const double cx = std::cos(rx), sx = std::sin(rx);
    const double cy = std::cos(ry), sy = std::sin(ry);
    const double cz = std::cos(rz), sz = std::sin(rz);
    double x = p.x, y = p.y, z = p.z;
    double y1 = cx * y - sx * z;
    double z1 = sx * y + cx * z;
    y = y1; z = z1;
    double x2 = cy * x + sy * z;
    double z2 = -sy * x + cy * z;
    x = x2; z = z2;
    double x3 = cz * x - sz * y;
    double y3 = sz * x + cz * y;
    return {x3, y3, z};
}

rho::Molecule makeNitrobenzene() {
    rho::Molecule mol("Nitrobenzene");
    mol.addAtom(6, {0.0000, 1.3960, 0.0000});
    mol.addAtom(6, {1.2090, 0.6980, 0.0000});
    mol.addAtom(6, {1.2090, -0.6980, 0.0000});
    mol.addAtom(6, {0.0000, -1.3960, 0.0000});
    mol.addAtom(6, {-1.2090, -0.6980, 0.0000});
    mol.addAtom(6, {-1.2090, 0.6980, 0.0000});
    mol.addAtom(1, {2.1470, 1.2400, 0.0000});
    mol.addAtom(1, {2.1470, -1.2400, 0.0000});
    mol.addAtom(1, {0.0000, -2.4790, 0.0000});
    mol.addAtom(1, {-2.1470, -1.2400, 0.0000});
    mol.addAtom(1, {-2.1470, 1.2400, 0.0000});
    mol.addAtom(7, {0.0000, 2.8600, 0.0000});
    mol.addAtom(8, {1.0900, 3.4300, 0.0000});
    mol.addAtom(8, {-1.0900, 3.4300, 0.0000});
    mol.perceiveBonds();
    return mol;
}

} // namespace

class TestScience : public QObject {
    Q_OBJECT

private slots:
    void testUnitRoundTrips() {
        QVERIFY(std::abs(rho::Units::bohrToAngstrom(rho::Units::angstromToBohr(1.54)) - 1.54) < 1e-12);
        QVERIFY(std::abs(rho::Units::hartreeToEv(1.0) - 27.211386245988) < 1e-9);
        QVERIFY(std::abs(rho::Units::hartreeToKcalMol(1.0) - 627.5094740631) < 1e-6);
        const double evAt250nm = 1239.841984 / 250.0;
        QVERIFY(evAt250nm > 4.9 && evAt250nm < 5.0);
    }

    void testKabschRmsdInvariance() {
        const auto water = rho::Molecule::createWater();
        QVERIFY(rho::MolecularProperties::kabschRmsd(water, water) < 1e-7);

        rho::Molecule transformed("Transformed");
        for (const auto& a : water.atoms()) {
            const auto r = rotatePoint(a.position, 0.73, -1.12, 2.05);
            transformed.addAtom(a.atomicNumber, {r.x + 12.5, r.y - 4.2, r.z + 7.8});
        }
        const double rotRmsd = rho::MolecularProperties::kabschRmsd(water, transformed);
        QVERIFY2(rotRmsd < 1e-6, qPrintable(QString("Expected ~0 RMSD under rigid transform, got %1").arg(rotRmsd)));

        rho::Molecule stretched = water;
        auto atoms = stretched.atoms();
        atoms[1].position.y += 0.20;
        rho::Molecule perturbed("Perturbed");
        for (const auto& a : atoms) {
            perturbed.addAtom(a.atomicNumber, a.position);
        }
        const double distRmsd = rho::MolecularProperties::kabschRmsd(water, perturbed);
        QVERIFY2(distRmsd > 0.05 && distRmsd < 0.2,
                 qPrintable(QString("Unexpected distRmsd=%1").arg(distRmsd)));
    }

    void testPlotLineModeAndYAxis() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        rho::ui::SpectrumPlotWidget plot;
        plot.resize(480, 280);

        std::vector<std::pair<double, double>> rmsd;
        for (int i = 0; i < 20; ++i) {
            rmsd.emplace_back(static_cast<double>(i) * 2.0, 0.02 + 0.015 * std::sin(i * 0.7));
        }
        plot.setLineData("Molecular Dynamics RMSD", "Time (fs)", "RMSD (Å)", rmsd, 0.0, 0.0);

        const QString linePng = dir.filePath("md_line.png");
        QVERIFY(plot.saveAsPng(linePng));
        QImage lineImg(linePng);
        QVERIFY(!lineImg.isNull());

        int orangeStickPixels = 0;
        int leftMarginInk = 0;
        int midBluePixels = 0;
        const QColor bg(24, 27, 32);
        const int w = lineImg.width();
        const int h = lineImg.height();
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const QColor c = lineImg.pixelColor(x, y);
                if (x < 68 * 2 && y > 30 * 2 && y < h - 40 * 2) {
                    if (std::abs(c.red() - bg.red()) + std::abs(c.green() - bg.green()) +
                            std::abs(c.blue() - bg.blue()) > 60) {
                        ++leftMarginInk;
                    }
                }
                if (x > 80 * 2 && x < w - 25 * 2 && y > 35 * 2 && y < h - 45 * 2) {
                    if (c.red() > 220 && c.green() > 160 && c.blue() < 110) {
                        ++orangeStickPixels;
                    }
                    if (c.blue() > c.red() + 60 && c.blue() > 150) {
                        ++midBluePixels;
                    }
                }
            }
        }
        QVERIFY2(orangeStickPixels == 0, "MD line plot must not render orange spectrum sticks");
        QVERIFY2(midBluePixels > 40, "MD line plot must render a continuous blue curve");
        QVERIFY2(leftMarginInk > 20, "Plot must render y-axis tick labels and axis label");

        plot.setData("IR Spectrum", "Wavenumber (cm⁻¹)", "Intensity",
                     {{1600.0, 50.0}, {3650.0, 80.0}}, 400.0, 4000.0, 30.0, true);
        const QString irPng = dir.filePath("ir_plot.png");
        QVERIFY(plot.saveAsPng(irPng));
        QImage irImg(irPng);
        QVERIFY(!irImg.isNull());
        int irLeftInk = 0;
        for (int y = 30 * 2; y < irImg.height() - 40 * 2; ++y) {
            for (int x = 0; x < 68 * 2; ++x) {
                const QColor c = irImg.pixelColor(x, y);
                if (std::abs(c.red() - bg.red()) + std::abs(c.green() - bg.green()) +
                        std::abs(c.blue() - bg.blue()) > 60) {
                    ++irLeftInk;
                }
            }
        }
        QVERIFY2(irLeftInk > 20, "IR plot must render y-axis tick labels and axis label");
    }

    void testXtbWaterOptFreqAndMd() {
        if (!isEngineAvailable(rho::engines::EngineId::Xtb)) {
            QSKIP("xtb not installed");
        }
        rho::engines::CalculationManager mgr;
        const auto water = rho::Molecule::createWater();

        rho::engines::CalculationSpec freqSpec;
        freqSpec.engine = rho::engines::EngineId::Xtb;
        freqSpec.calcType = rho::engines::CalcType::Frequency;
        freqSpec.method = "GFN2-xTB";
        freqSpec.threads = 2;

        const auto freqRes = mgr.runSynchronously(water, freqSpec, 60000);
        QVERIFY2(freqRes.success, qPrintable(freqRes.errorMessage));
        QVERIFY(freqRes.optimizedMolecule.has_value());
        const auto& opt = *freqRes.optimizedMolecule;
        QVERIFY(opt.atoms().size() == 3);
        const double oh1 = rho::MolecularProperties::distance(opt.atoms()[0].position, opt.atoms()[1].position);
        const double oh2 = rho::MolecularProperties::distance(opt.atoms()[0].position, opt.atoms()[2].position);
        const auto angOpt = rho::MolecularProperties::angleDegrees(
            opt.atoms()[1].position, opt.atoms()[0].position, opt.atoms()[2].position);
        QVERIFY(angOpt.has_value());
        QVERIFY2(oh1 > 0.90 && oh1 < 1.02, qPrintable(QString("O-H1=%1").arg(oh1)));
        QVERIFY2(oh2 > 0.90 && oh2 < 1.02, qPrintable(QString("O-H2=%1").arg(oh2)));
        QVERIFY2(*angOpt > 98.0 && *angOpt < 112.0, qPrintable(QString("H-O-H=%1").arg(*angOpt)));

        int imagCount = 0;
        double maxFreq = 0.0;
        for (double f : freqRes.frequenciesCm1) {
            if (f < 0.0) ++imagCount;
            maxFreq = std::max(maxFreq, f);
        }
        QVERIFY2(imagCount == 0, qPrintable(QString("Unexpected imaginary modes: %1").arg(imagCount)));
        QVERIFY2(maxFreq > 3300.0 && maxFreq < 4100.0, qPrintable(QString("maxFreq=%1").arg(maxFreq)));

        rho::engines::CalculationSpec mdSpec;
        mdSpec.engine = rho::engines::EngineId::Xtb;
        mdSpec.calcType = rho::engines::CalcType::MolecularDynamics;
        mdSpec.method = "GFN2-xTB";
        mdSpec.mdTimePs = 0.10;
        mdSpec.mdTimeStepFs = 1.0;
        mdSpec.mdTempK = 300.0;
        mdSpec.threads = 2;

        const auto mdRes = mgr.runSynchronously(opt, mdSpec, 60000);
        QVERIFY2(mdRes.success, qPrintable(mdRes.errorMessage));
        QVERIFY2(mdRes.mdRmsdCurve.size() >= 20, qPrintable(QString("frames=%1").arg(mdRes.mdRmsdCurve.size())));
        QVERIFY(std::abs(mdRes.mdRmsdCurve.front().second) < 1e-6);
        for (size_t i = 0; i < mdRes.mdRmsdCurve.size(); ++i) {
            QVERIFY(mdRes.mdRmsdCurve[i].second >= 0.0);
            QVERIFY(mdRes.mdRmsdCurve[i].second < 0.30);
            if (i > 0) {
                const double dt = mdRes.mdRmsdCurve[i].first - mdRes.mdRmsdCurve[i - 1].first;
                QVERIFY2(std::abs(dt - 2.0) < 1e-6, qPrintable(QString("Expected 2.0 fs dump step, got %1").arg(dt)));
            }
        }
    }

    void testCrossEngineWaterAgreement() {
        if (!isEngineAvailable(rho::engines::EngineId::PySCF) ||
            !isEngineAvailable(rho::engines::EngineId::Psi4)) {
            QSKIP("Both PySCF and Psi4 are required for cross-engine validation");
        }
        rho::engines::CalculationManager mgr;
        const auto water = rho::Molecule::createWater();

        rho::engines::CalculationSpec pyscfSpec;
        pyscfSpec.engine = rho::engines::EngineId::PySCF;
        pyscfSpec.calcType = rho::engines::CalcType::SinglePoint;
        pyscfSpec.method = "B3LYP";
        pyscfSpec.basisSet = "def2-SVP";
        pyscfSpec.threads = 4;

        rho::engines::CalculationSpec psi4Spec = pyscfSpec;
        psi4Spec.engine = rho::engines::EngineId::Psi4;

        const auto r1 = mgr.runSynchronously(water, pyscfSpec, 120000);
        const auto r2 = mgr.runSynchronously(water, psi4Spec, 120000);
        QVERIFY2(r1.success, qPrintable(r1.errorMessage));
        QVERIFY2(r2.success, qPrintable(r2.errorMessage));
        QVERIFY(r1.totalEnergyHartree.has_value() && r2.totalEnergyHartree.has_value());
        const double dE = std::abs(*r1.totalEnergyHartree - *r2.totalEnergyHartree);
        QVERIFY2(dE < 1e-3, qPrintable(QString("PySCF vs Psi4 energy mismatch: %1 Eh").arg(dE)));

        if (r1.homoLumoGapEv.has_value() && r2.homoLumoGapEv.has_value()) {
            const double dGap = std::abs(*r1.homoLumoGapEv - *r2.homoLumoGapEv);
            QVERIFY2(dGap < 0.25, qPrintable(QString("PySCF vs Psi4 gap mismatch: %1 eV").arg(dGap)));
        }
    }

    void testNitrobenzeneUvVis() {
        if (!isEngineAvailable(rho::engines::EngineId::PySCF)) {
            QSKIP("PySCF not installed");
        }
        rho::engines::CalculationManager mgr;
        const auto nb = makeNitrobenzene();

        rho::engines::CalculationSpec spec;
        spec.engine = rho::engines::EngineId::PySCF;
        spec.calcType = rho::engines::CalcType::ExcitedStates;
        spec.excitedMethod = rho::engines::ExcitedMethod::TDA_CIS;
        spec.method = "B3LYP";
        spec.basisSet = "6-31G";
        spec.nExcitedStates = 5;
        spec.generateCubeFiles = false;
        spec.threads = 4;

        const auto res = mgr.runSynchronously(nb, spec, 180000);
        QVERIFY2(res.success, qPrintable(res.errorMessage));
        QVERIFY(!res.excitedStates.empty());

        double maxOsc = -1.0;
        double peakNm = 0.0;
        for (const auto& es : res.excitedStates) {
            QVERIFY(es.energyEv > 0.0);
            QVERIFY(es.wavelengthNm > 0.0);
            QVERIFY(es.oscillatorStrength >= 0.0);
            QVERIFY2(es.wavelengthNm < 600.0,
                     qPrintable(QString("Unphysical red-shifted transition: %1 nm").arg(es.wavelengthNm)));
            if (es.oscillatorStrength > maxOsc) {
                maxOsc = es.oscillatorStrength;
                peakNm = es.wavelengthNm;
            }
        }
        QVERIFY2(peakNm >= 150.0 && peakNm <= 360.0,
                 qPrintable(QString("Dominant nitrobenzene UV-Vis band out of UV range: %1 nm").arg(peakNm)));
    }

    void testSolvationStabilizesWater() {
        if (!isEngineAvailable(rho::engines::EngineId::PySCF)) {
            QSKIP("PySCF not installed");
        }
        rho::engines::CalculationManager mgr;
        const auto water = rho::Molecule::createWater();

        rho::engines::CalculationSpec gas;
        gas.engine = rho::engines::EngineId::PySCF;
        gas.calcType = rho::engines::CalcType::SinglePoint;
        gas.method = "B3LYP";
        gas.basisSet = "def2-SVP";
        gas.solvation = rho::engines::SolvationModel::None;
        gas.generateCubeFiles = false;
        gas.threads = 4;

        rho::engines::CalculationSpec smd = gas;
        smd.solvation = rho::engines::SolvationModel::SMD;
        smd.solvent = "water";

        const auto rGas = mgr.runSynchronously(water, gas, 120000);
        const auto rSmd = mgr.runSynchronously(water, smd, 120000);
        QVERIFY2(rGas.success, qPrintable(rGas.errorMessage));
        if (!rSmd.success && rSmd.errorMessage.contains("SMD module is not available")) {
            QSKIP("PySCF build lacks SMD module");
        }
        QVERIFY2(rSmd.success, qPrintable(rSmd.errorMessage));
        QVERIFY(rGas.totalEnergyHartree.has_value() && rSmd.totalEnergyHartree.has_value());
        QVERIFY2(*rSmd.totalEnergyHartree < *rGas.totalEnergyHartree,
                 qPrintable(QString("Expected E(SMD) < E(gas), got %1 vs %2")
                                .arg(*rSmd.totalEnergyHartree).arg(*rGas.totalEnergyHartree)));
    }
};

QTEST_MAIN(TestScience)
#include "test_science.moc"
