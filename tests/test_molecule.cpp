#include "core/ElementData.h"
#include "core/MolecularProperties.h"
#include "core/Molecule.h"
#include "core/UndoCommands.h"
#include "core/Units.h"

#include <QtTest>
#include <QUndoStack>
#include <cmath>

class TestMolecule : public QObject {
    Q_OBJECT

private slots:
    void testPeriodicTableCompleteness() {
        QCOMPARE(rho::ElementData::allElements().size(), size_t{118});
        const auto* c = rho::ElementData::bySymbol("C");
        QVERIFY(c != nullptr);
        QCOMPARE(c->atomicNumber, 6);
        QVERIFY(std::abs(c->atomicMass - 12.011) < 1e-6);

        const auto* og = rho::ElementData::byAtomicNumber(118);
        QVERIFY(og != nullptr);
        QCOMPARE(og->symbol, QString("Og"));
        QVERIFY(rho::ElementData::byAtomicNumber(0) == nullptr);
        QVERIFY(rho::ElementData::byAtomicNumber(119) == nullptr);
    }

    void testWaterPropertiesAndGeometry() {
        const rho::Molecule water = rho::Molecule::createWater();
        QCOMPARE(water.atoms().size(), size_t{3});
        QCOMPARE(water.bonds().size(), size_t{2});
        QCOMPARE(rho::MolecularProperties::hillFormula(water), QString("H2O"));
        QCOMPARE(water.totalElectrons(), 10);
        QVERIFY(water.isSpinMultiplicityValid());

        const double mass = rho::MolecularProperties::molarMass(water);
        QVERIFY(std::abs(mass - 18.015) < 0.01);

        const auto& atoms = water.atoms();
        const auto dOH = rho::MolecularProperties::distance(water, atoms[0].id, atoms[1].id);
        QVERIFY(dOH.has_value());
        QVERIFY(std::abs(*dOH - 0.9572) < 1e-3);

        const auto angleHOH = rho::MolecularProperties::angleDegrees(
            water, atoms[1].id, atoms[0].id, atoms[2].id);
        QVERIFY(angleHOH.has_value());
        QVERIFY(std::abs(*angleHOH - 104.2) < 1.0);
    }

    void testDihedralAndSpinValidation() {
        const auto dih = rho::MolecularProperties::dihedralDegrees(
            {1.0, 0.0, 0.0},
            {0.0, 0.0, 0.0},
            {0.0, 1.0, 0.0},
            {0.0, 1.0, 1.0});
        QVERIFY(dih.has_value());
        QVERIFY(std::abs(std::abs(*dih) - 90.0) < 1e-6);

        rho::Molecule radical("Methyl");
        radical.addAtom(6, {0, 0, 0});
        radical.addAtom(1, {1, 0, 0});
        radical.addAtom(1, {-1, 0, 0});
        radical.addAtom(1, {0, 1, 0});
        QCOMPARE(radical.totalElectrons(), 9);
        radical.setMultiplicity(1);
        QVERIFY(!radical.isSpinMultiplicityValid());
        radical.setMultiplicity(2);
        QVERIFY(radical.isSpinMultiplicityValid());
    }

    void testUndoRedoCommands() {
        rho::Molecule mol("Test");
        QUndoStack stack;

        auto* addC = new rho::AddAtomCommand(&mol, 6, {0.0, 0.0, 0.0});
        stack.push(addC);
        const rho::AtomId cId = addC->addedAtomId();
        QCOMPARE(mol.atoms().size(), size_t{1});

        auto* addH = new rho::AddAtomCommand(&mol, 1, {1.09, 0.0, 0.0});
        stack.push(addH);
        const rho::AtomId hId = addH->addedAtomId();
        QCOMPARE(mol.atoms().size(), size_t{2});

        stack.push(new rho::AddBondCommand(&mol, cId, hId, 1));
        QCOMPARE(mol.bonds().size(), size_t{1});

        stack.push(new rho::RemoveAtomCommand(&mol, hId));
        QCOMPARE(mol.atoms().size(), size_t{1});
        QCOMPARE(mol.bonds().size(), size_t{0});

        stack.undo();
        QCOMPARE(mol.atoms().size(), size_t{2});
        QCOMPARE(mol.bonds().size(), size_t{1});

        stack.undo();
        QCOMPARE(mol.bonds().size(), size_t{0});

        stack.redo();
        QCOMPARE(mol.bonds().size(), size_t{1});
    }

    void testUnitConversions() {
        QVERIFY(std::abs(rho::Units::bohrToAngstrom(1.0) - 0.529177210903) < 1e-12);
        QVERIFY(std::abs(rho::Units::angstromToBohr(rho::Units::bohrToAngstrom(2.5)) - 2.5) < 1e-12);
    }

    void testInternalCoordinateEditing() {
        rho::Molecule mol = rho::Molecule::createWater();
        const auto& atoms = mol.atoms();
        const rho::AtomId o = atoms[0].id;
        const rho::AtomId h1 = atoms[1].id;
        const rho::AtomId h2 = atoms[2].id;

        QVERIFY(rho::MolecularProperties::setBondLength(mol, o, h1, 1.25));
        auto d = rho::MolecularProperties::distance(mol, o, h1);
        QVERIFY(d.has_value());
        QVERIFY(std::abs(*d - 1.25) < 1e-6);

        QVERIFY(rho::MolecularProperties::setBondAngle(mol, h1, o, h2, 120.0));
        auto ang = rho::MolecularProperties::angleDegrees(mol, h1, o, h2);
        QVERIFY(ang.has_value());
        QVERIFY(std::abs(*ang - 120.0) < 1e-5);

        // Linear-ish 4-atom chain for dihedral edit
        rho::Molecule chain("Chain");
        const auto a1 = chain.addAtom(6, {1.0, 0.0, 0.0});
        const auto a2 = chain.addAtom(6, {0.0, 0.0, 0.0});
        const auto a3 = chain.addAtom(6, {0.0, 1.5, 0.0});
        const auto a4 = chain.addAtom(6, {0.0, 1.5, 1.5});
        chain.addBond(a1, a2, 1);
        chain.addBond(a2, a3, 1);
        chain.addBond(a3, a4, 1);
        QVERIFY(rho::MolecularProperties::setDihedral(chain, a1, a2, a3, a4, 45.0));
        auto dih = rho::MolecularProperties::dihedralDegrees(chain, a1, a2, a3, a4);
        QVERIFY(dih.has_value());
        QVERIFY(std::abs(*dih - 45.0) < 1e-5);
    }
};

QTEST_MAIN(TestMolecule)
#include "test_molecule.moc"
