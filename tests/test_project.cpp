#include "core/Molecule.h"
#include "io/ChemistryBridge.h"
#include "project/ProjectDatabase.h"

#include <QTemporaryDir>
#include <QtTest>
#include <cmath>

class TestProject : public QObject {
    Q_OBJECT

private slots:
    void testCreateSaveLoadDelete() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString dbPath = dir.filePath("test.rho.sqlite");

        rho::project::ProjectDatabase db;
        QString err;
        QVERIFY2(db.createOrOpen(dbPath, "Validation Project", &err), qPrintable(err));
        QCOMPARE(db.projectName(), QString("Validation Project"));

        const rho::Molecule methane = rho::Molecule::createMethane();
        const int64_t id1 = db.saveMolecule(methane, 0, &err);
        QVERIFY2(id1 > 0, qPrintable(err));

        const auto list = db.listMolecules(&err);
        QCOMPARE(list.size(), size_t{1});
        QCOMPARE(list[0].formula, QString("CH4"));
        QCOMPARE(list[0].atomCount, 5);

        const auto loaded = db.loadMolecule(id1, &err);
        QVERIFY2(loaded.has_value(), qPrintable(err));
        QCOMPARE(loaded->name(), QString("Methane"));
        QCOMPARE(loaded->atoms().size(), size_t{5});
        QCOMPARE(loaded->bonds().size(), size_t{4});
        QVERIFY(std::abs(loaded->atoms()[1].position.x - methane.atoms()[1].position.x) < 1e-12);

        const int64_t calcId = db.saveCalculation(
            id1, "xtb", "6.8.0", "SinglePoint", "GFN2-xTB", "", 0, 1,
            "Completed", "xtb input.xyz", "TOTAL ENERGY -4.19 Eh", -4.19, "", &err);
        QVERIFY2(calcId > 0, qPrintable(err));
        const auto detail = db.loadCalculation(calcId, &err);
        QVERIFY(detail.has_value());
        QCOMPARE(detail->summary.engine, QString("xtb"));
        QVERIFY(std::abs(*detail->summary.energyHartree - (-4.19)) < 1e-6);

        // Portable ZIP archive roundtrip + integrity verification
        const QString zipPath = dir.filePath("project.rho.zip");
        QVERIFY2(rho::io::ChemistryBridge::exportProjectArchive(dbPath, zipPath, "Validation Project", &err),
                 qPrintable(err));
        const QString importedDbPath = dir.filePath("imported.rho.sqlite");
        QVERIFY2(rho::io::ChemistryBridge::importProjectArchive(zipPath, importedDbPath, &err),
                 qPrintable(err));

        rho::project::ProjectDatabase db2;
        QVERIFY2(db2.createOrOpen(importedDbPath, "Fallback", &err), qPrintable(err));
        QCOMPARE(db2.projectName(), QString("Validation Project"));
        QCOMPARE(db2.listMolecules(&err).size(), size_t{1});
        QCOMPARE(db2.listCalculations().size(), size_t{1});
        db2.close();

        QVERIFY(db.deleteMolecule(id1, &err));
        QCOMPARE(db.listMolecules(&err).size(), size_t{0});
        db.close();
    }
};

QTEST_MAIN(TestProject)
#include "test_project.moc"
