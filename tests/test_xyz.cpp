#include "core/MolecularProperties.h"
#include "core/Molecule.h"
#include "io/XyzCodec.h"

#include <QTemporaryDir>
#include <QtTest>
#include <cmath>

class TestXyz : public QObject {
    Q_OBJECT

private slots:
    void testRoundTripFile() {
        const rho::Molecule benzene = rho::Molecule::createBenzene();
        QCOMPARE(benzene.atoms().size(), size_t{12});
        QCOMPARE(rho::MolecularProperties::hillFormula(benzene), QString("C6H6"));

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("benzene.xyz");

        QString err;
        QVERIFY(rho::io::XyzCodec::writeFile(path, benzene, &err));

        const auto parsed = rho::io::XyzCodec::readFile(path, true);
        QVERIFY2(parsed.ok, qPrintable(parsed.error));
        QCOMPARE(parsed.frames.size(), size_t{1});

        const auto& loaded = parsed.frames.front();
        QCOMPARE(loaded.atoms().size(), size_t{12});
        QCOMPARE(loaded.bonds().size(), size_t{12});
        QCOMPARE(rho::MolecularProperties::hillFormula(loaded), QString("C6H6"));

        for (size_t i = 0; i < 12; ++i) {
            QCOMPARE(loaded.atoms()[i].atomicNumber, benzene.atoms()[i].atomicNumber);
            QVERIFY(std::abs(loaded.atoms()[i].position.x - benzene.atoms()[i].position.x) < 1e-8);
            QVERIFY(std::abs(loaded.atoms()[i].position.y - benzene.atoms()[i].position.y) < 1e-8);
            QVERIFY(std::abs(loaded.atoms()[i].position.z - benzene.atoms()[i].position.z) < 1e-8);
        }
    }

    void testMultiFrameAndMalformed() {
        const QString multi =
            "2\nframe1\nH 0 0 0\nH 0 0 0.74\n"
            "2\nframe2\nH 0 0 0\nH 0 0 0.80\n";
        const auto res = rho::io::XyzCodec::parseString(multi, "H2");
        QVERIFY(res.ok);
        QCOMPARE(res.frames.size(), size_t{2});

        const auto badElement = rho::io::XyzCodec::parseString("1\nbad\nXx 0 0 0\n");
        QVERIFY(!badElement.ok);
        QVERIFY(!badElement.error.isEmpty());

        const auto truncated = rho::io::XyzCodec::parseString("3\ntrunc\nH 0 0 0\n");
        QVERIFY(!truncated.ok);
    }
};

QTEST_MAIN(TestXyz)
#include "test_xyz.moc"
