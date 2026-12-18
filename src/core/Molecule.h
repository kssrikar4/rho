#pragma once

#include <QString>
#include <array>
#include <cstdint>
#include <vector>

namespace rho {

using AtomId = uint64_t;
using BondId = uint64_t;

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(double s) const { return {x / s, y / s, z / s}; }
};

struct Atom {
    AtomId id = 0;
    int atomicNumber = 6;
    Vec3 position;               // Angstrom
    int formalCharge = 0;
    int isotopeMassNumber = 0;   // 0 = standard atomic weight
    int fragmentId = 1;          // 1-based molecular fragment index
    QString label;
    bool frozen = false;
};

struct Bond {
    BondId id = 0;
    AtomId atomA = 0;
    AtomId atomB = 0;
    int order = 1;               // 1=single, 2=double, 3=triple, 4=aromatic
};

class Molecule {
public:
    Molecule() = default;
    explicit Molecule(QString name);

    const QString& name() const { return m_name; }
    void setName(const QString& name) { m_name = name; }

    int charge() const { return m_charge; }
    void setCharge(int charge) { m_charge = charge; }

    int multiplicity() const { return m_multiplicity; }
    void setMultiplicity(int multiplicity) { m_multiplicity = multiplicity; }

    const QString& comment() const { return m_comment; }
    void setComment(const QString& comment) { m_comment = comment; }

    const std::vector<Atom>& atoms() const { return m_atoms; }
    const std::vector<Bond>& bonds() const { return m_bonds; }

    AtomId addAtom(int atomicNumber, const Vec3& position, int formalCharge = 0,
                   int isotopeMassNumber = 0, const QString& label = {}, bool frozen = false);
    bool insertAtomWithId(const Atom& atom);
    bool removeAtom(AtomId id);

    Atom* findAtom(AtomId id);
    const Atom* findAtom(AtomId id) const;
    int atomIndex(AtomId id) const;

    bool setAtomPosition(AtomId id, const Vec3& pos);
    bool setAtomElement(AtomId id, int atomicNumber);
    bool setAtomFrozen(AtomId id, bool frozen);
    bool setAtomIsotope(AtomId id, int massNumber);
    bool setAtomFragment(AtomId id, int fragmentId);

    BondId addBond(AtomId a, AtomId b, int order = 1);
    bool insertBondWithId(const Bond& bond);
    bool removeBond(BondId id);
    bool removeBondBetween(AtomId a, AtomId b);
    bool setBondOrder(BondId id, int order);

    Bond* findBond(BondId id);
    const Bond* findBond(BondId id) const;
    const Bond* findBondBetween(AtomId a, AtomId b) const;

    void perceiveBonds(double toleranceAngstrom = 0.45);
    void clear();

    int totalElectrons() const;
    bool isSpinMultiplicityValid() const;

    static Molecule createWater();
    static Molecule createMethane();
    static Molecule createBenzene();

private:
    QString m_name = "Untitled";
    int m_charge = 0;
    int m_multiplicity = 1;
    QString m_comment;
    std::vector<Atom> m_atoms;
    std::vector<Bond> m_bonds;
    AtomId m_nextAtomId = 1;
    BondId m_nextBondId = 1;
};

} // namespace rho
