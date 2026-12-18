#include "core/Molecule.h"
#include "core/ElementData.h"

#include <algorithm>
#include <cmath>

namespace rho {

Molecule::Molecule(QString name) : m_name(std::move(name)) {}

AtomId Molecule::addAtom(int atomicNumber, const Vec3& position, int formalCharge,
                         int isotopeMassNumber, const QString& label, bool frozen) {
    Atom atom;
    atom.id = m_nextAtomId++;
    atom.atomicNumber = atomicNumber;
    atom.position = position;
    atom.formalCharge = formalCharge;
    atom.isotopeMassNumber = isotopeMassNumber;
    atom.label = label;
    atom.frozen = frozen;
    m_atoms.push_back(atom);
    return atom.id;
}

bool Molecule::insertAtomWithId(const Atom& atom) {
    if (atom.id == 0 || findAtom(atom.id) != nullptr) {
        return false;
    }
    m_atoms.push_back(atom);
    if (atom.id >= m_nextAtomId) {
        m_nextAtomId = atom.id + 1;
    }
    return true;
}

bool Molecule::removeAtom(AtomId id) {
    auto it = std::find_if(m_atoms.begin(), m_atoms.end(),
                           [id](const Atom& a) { return a.id == id; });
    if (it == m_atoms.end()) {
        return false;
    }
    m_atoms.erase(it);
    m_bonds.erase(std::remove_if(m_bonds.begin(), m_bonds.end(),
                                 [id](const Bond& b) {
                                     return b.atomA == id || b.atomB == id;
                                 }),
                  m_bonds.end());
    return true;
}

Atom* Molecule::findAtom(AtomId id) {
    for (auto& a : m_atoms) {
        if (a.id == id) return &a;
    }
    return nullptr;
}

const Atom* Molecule::findAtom(AtomId id) const {
    for (const auto& a : m_atoms) {
        if (a.id == id) return &a;
    }
    return nullptr;
}

int Molecule::atomIndex(AtomId id) const {
    for (size_t i = 0; i < m_atoms.size(); ++i) {
        if (m_atoms[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

bool Molecule::setAtomPosition(AtomId id, const Vec3& pos) {
    Atom* a = findAtom(id);
    if (!a) return false;
    a->position = pos;
    return true;
}

bool Molecule::setAtomElement(AtomId id, int atomicNumber) {
    if (!ElementData::byAtomicNumber(atomicNumber)) return false;
    Atom* a = findAtom(id);
    if (!a) return false;
    a->atomicNumber = atomicNumber;
    return true;
}

bool Molecule::setAtomFrozen(AtomId id, bool frozen) {
    Atom* a = findAtom(id);
    if (!a) return false;
    a->frozen = frozen;
    return true;
}

bool Molecule::setAtomIsotope(AtomId id, int massNumber) {
    Atom* a = findAtom(id);
    if (!a || massNumber < 0) return false;
    a->isotopeMassNumber = massNumber;
    return true;
}

bool Molecule::setAtomFragment(AtomId id, int fragmentId) {
    Atom* a = findAtom(id);
    if (!a || fragmentId < 1) return false;
    a->fragmentId = fragmentId;
    return true;
}

BondId Molecule::addBond(AtomId a, AtomId b, int order) {
    if (a == b || !findAtom(a) || !findAtom(b)) {
        return 0;
    }
    if (const Bond* existing = findBondBetween(a, b)) {
        return existing->id;
    }
    Bond bond;
    bond.id = m_nextBondId++;
    bond.atomA = a;
    bond.atomB = b;
    bond.order = std::clamp(order, 1, 4);
    m_bonds.push_back(bond);
    return bond.id;
}

bool Molecule::insertBondWithId(const Bond& bond) {
    if (bond.id == 0 || bond.atomA == bond.atomB ||
        !findAtom(bond.atomA) || !findAtom(bond.atomB) ||
        findBond(bond.id) != nullptr || findBondBetween(bond.atomA, bond.atomB) != nullptr) {
        return false;
    }
    m_bonds.push_back(bond);
    if (bond.id >= m_nextBondId) {
        m_nextBondId = bond.id + 1;
    }
    return true;
}

bool Molecule::removeBond(BondId id) {
    auto it = std::find_if(m_bonds.begin(), m_bonds.end(),
                           [id](const Bond& b) { return b.id == id; });
    if (it == m_bonds.end()) return false;
    m_bonds.erase(it);
    return true;
}

bool Molecule::removeBondBetween(AtomId a, AtomId b) {
    auto it = std::find_if(m_bonds.begin(), m_bonds.end(), [a, b](const Bond& bond) {
        return (bond.atomA == a && bond.atomB == b) || (bond.atomA == b && bond.atomB == a);
    });
    if (it == m_bonds.end()) return false;
    m_bonds.erase(it);
    return true;
}

bool Molecule::setBondOrder(BondId id, int order) {
    Bond* b = findBond(id);
    if (!b) return false;
    b->order = std::clamp(order, 1, 4);
    return true;
}

Bond* Molecule::findBond(BondId id) {
    for (auto& b : m_bonds) {
        if (b.id == id) return &b;
    }
    return nullptr;
}

const Bond* Molecule::findBond(BondId id) const {
    for (const auto& b : m_bonds) {
        if (b.id == id) return &b;
    }
    return nullptr;
}

const Bond* Molecule::findBondBetween(AtomId a, AtomId b) const {
    for (const auto& bond : m_bonds) {
        if ((bond.atomA == a && bond.atomB == b) || (bond.atomA == b && bond.atomB == a)) {
            return &bond;
        }
    }
    return nullptr;
}

void Molecule::perceiveBonds(double toleranceAngstrom) {
    m_bonds.clear();
    const size_t n = m_atoms.size();
    for (size_t i = 0; i < n; ++i) {
        const ElementInfo* elA = ElementData::byAtomicNumber(m_atoms[i].atomicNumber);
        const double rA = elA ? elA->covalentRadius : 0.75;
        for (size_t j = i + 1; j < n; ++j) {
            const ElementInfo* elB = ElementData::byAtomicNumber(m_atoms[j].atomicNumber);
            const double rB = elB ? elB->covalentRadius : 0.75;
            const Vec3 d = m_atoms[i].position - m_atoms[j].position;
            const double dist = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
            const double maxDist = rA + rB + toleranceAngstrom;
            if (dist >= 0.40 && dist <= maxDist) {
                addBond(m_atoms[i].id, m_atoms[j].id, 1);
            }
        }
    }
}

void Molecule::clear() {
    m_atoms.clear();
    m_bonds.clear();
    m_nextAtomId = 1;
    m_nextBondId = 1;
}

int Molecule::totalElectrons() const {
    int electrons = -m_charge;
    for (const auto& a : m_atoms) {
        electrons += a.atomicNumber;
    }
    return electrons;
}

bool Molecule::isSpinMultiplicityValid() const {
    const int nElec = totalElectrons();
    if (nElec < 0 || m_multiplicity < 1) {
        return false;
    }
    const int unpaired = m_multiplicity - 1;
    if (unpaired > nElec) {
        return false;
    }
    return (nElec % 2) == (unpaired % 2);
}

Molecule Molecule::createWater() {
    Molecule mol("Water");
    mol.setComment("H2O experimental geometry (r_OH = 0.9572 A, angle = 104.52 deg)");
    const AtomId o = mol.addAtom(8, {0.000000, 0.000000, 0.117790});
    const AtomId h1 = mol.addAtom(1, {0.000000, 0.755453, -0.471161});
    const AtomId h2 = mol.addAtom(1, {0.000000, -0.755453, -0.471161});
    mol.addBond(o, h1, 1);
    mol.addBond(o, h2, 1);
    return mol;
}

Molecule Molecule::createMethane() {
    Molecule mol("Methane");
    mol.setComment("CH4 tetrahedral geometry (r_CH = 1.089 A)");
    const double a = 1.089 / std::sqrt(3.0);
    const AtomId c = mol.addAtom(6, {0.0, 0.0, 0.0});
    mol.addBond(c, mol.addAtom(1, { a,  a,  a}), 1);
    mol.addBond(c, mol.addAtom(1, { a, -a, -a}), 1);
    mol.addBond(c, mol.addAtom(1, {-a,  a, -a}), 1);
    mol.addBond(c, mol.addAtom(1, {-a, -a,  a}), 1);
    return mol;
}

Molecule Molecule::createBenzene() {
    Molecule mol("Benzene");
    mol.setComment("C6H6 D6h geometry (r_CC = 1.397 A, r_CH = 1.084 A)");
    constexpr double rCC = 1.397;
    constexpr double rCH = 1.397 + 1.084;
    constexpr double pi = 3.14159265358979323846;
    std::array<AtomId, 6> carbons{};
    for (int i = 0; i < 6; ++i) {
        const double theta = i * pi / 3.0;
        carbons[static_cast<size_t>(i)] =
            mol.addAtom(6, {rCC * std::cos(theta), rCC * std::sin(theta), 0.0});
    }
    for (int i = 0; i < 6; ++i) {
        const double theta = i * pi / 3.0;
        const AtomId h = mol.addAtom(1, {rCH * std::cos(theta), rCH * std::sin(theta), 0.0});
        mol.addBond(carbons[static_cast<size_t>(i)], h, 1);
        mol.addBond(carbons[static_cast<size_t>(i)],
                    carbons[static_cast<size_t>((i + 1) % 6)], 4);
    }
    return mol;
}

} // namespace rho
