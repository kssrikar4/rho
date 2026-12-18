#include "core/MolecularProperties.h"
#include "core/ElementData.h"
#include "core/Units.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <queue>
#include <unordered_set>
#include <vector>

namespace rho::MolecularProperties {

namespace {

Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

double dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

double norm(const Vec3& v) {
    return std::sqrt(dot(v, v));
}

} // namespace

QString hillFormula(const Molecule& mol) {
    if (mol.atoms().empty()) {
        return "-";
    }
    std::map<QString, int> counts;
    for (const auto& atom : mol.atoms()) {
        const ElementInfo* el = ElementData::byAtomicNumber(atom.atomicNumber);
        const QString sym = el ? el->symbol : QString("X%1").arg(atom.atomicNumber);
        counts[sym] += 1;
    }

    QString out;
    auto appendTerm = [&out](const QString& sym, int count) {
        out += sym;
        if (count > 1) {
            out += QString::number(count);
        }
    };

    if (auto itC = counts.find("C"); itC != counts.end()) {
        appendTerm("C", itC->second);
        counts.erase(itC);
        if (auto itH = counts.find("H"); itH != counts.end()) {
            appendTerm("H", itH->second);
            counts.erase(itH);
        }
    }
    for (const auto& [sym, count] : counts) {
        appendTerm(sym, count);
    }
    return out;
}

double molarMass(const Molecule& mol) {
    double mass = 0.0;
    for (const auto& atom : mol.atoms()) {
        if (atom.isotopeMassNumber > 0) {
            mass += static_cast<double>(atom.isotopeMassNumber);
        } else if (const ElementInfo* el = ElementData::byAtomicNumber(atom.atomicNumber)) {
            mass += el->atomicMass;
        }
    }
    return mass;
}

Vec3 centerOfMass(const Molecule& mol) {
    if (mol.atoms().empty()) return {};
    double totalMass = 0.0;
    Vec3 sum{};
    for (const auto& atom : mol.atoms()) {
        double m = 1.0;
        if (atom.isotopeMassNumber > 0) {
            m = static_cast<double>(atom.isotopeMassNumber);
        } else if (const ElementInfo* el = ElementData::byAtomicNumber(atom.atomicNumber)) {
            m = el->atomicMass > 0.0 ? el->atomicMass : 1.0;
        }
        sum = sum + atom.position * m;
        totalMass += m;
    }
    return totalMass > 0.0 ? sum / totalMass : Vec3{};
}

Vec3 geometricCenter(const Molecule& mol) {
    if (mol.atoms().empty()) return {};
    Vec3 sum{};
    for (const auto& atom : mol.atoms()) {
        sum = sum + atom.position;
    }
    return sum / static_cast<double>(mol.atoms().size());
}

double distance(const Vec3& a, const Vec3& b) {
    return norm(b - a);
}

std::optional<double> distance(const Molecule& mol, AtomId a, AtomId b) {
    const Atom* atomA = mol.findAtom(a);
    const Atom* atomB = mol.findAtom(b);
    if (!atomA || !atomB) return std::nullopt;
    return distance(atomA->position, atomB->position);
}

std::optional<double> angleDegrees(const Vec3& a, const Vec3& b, const Vec3& c) {
    const Vec3 ba = a - b;
    const Vec3 bc = c - b;
    const double n1 = norm(ba);
    const double n2 = norm(bc);
    if (n1 < 1e-12 || n2 < 1e-12) return std::nullopt;
    const double cosTheta = std::clamp(dot(ba, bc) / (n1 * n2), -1.0, 1.0);
    return std::acos(cosTheta) * Units::RAD_TO_DEG;
}

std::optional<double> angleDegrees(const Molecule& mol, AtomId a, AtomId b, AtomId c) {
    const Atom* atomA = mol.findAtom(a);
    const Atom* atomB = mol.findAtom(b);
    const Atom* atomC = mol.findAtom(c);
    if (!atomA || !atomB || !atomC) return std::nullopt;
    return angleDegrees(atomA->position, atomB->position, atomC->position);
}

std::optional<double> dihedralDegrees(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    const Vec3 b1 = b - a;
    const Vec3 b2 = c - b;
    const Vec3 b3 = d - c;
    const double n2 = norm(b2);
    if (n2 < 1e-12) return std::nullopt;

    const Vec3 n1 = cross(b1, b2);
    const Vec3 n3 = cross(b2, b3);
    if (norm(n1) < 1e-12 || norm(n3) < 1e-12) return std::nullopt;

    const Vec3 b2u = b2 / n2;
    const Vec3 m1 = cross(n1, b2u);
    const double x = dot(n1, n3);
    const double y = dot(m1, n3);
    return std::atan2(y, x) * Units::RAD_TO_DEG;
}

std::optional<double> dihedralDegrees(const Molecule& mol, AtomId a, AtomId b, AtomId c, AtomId d) {
    const Atom* atomA = mol.findAtom(a);
    const Atom* atomB = mol.findAtom(b);
    const Atom* atomC = mol.findAtom(c);
    const Atom* atomD = mol.findAtom(d);
    if (!atomA || !atomB || !atomC || !atomD) return std::nullopt;
    return dihedralDegrees(atomA->position, atomB->position, atomC->position, atomD->position);
}

namespace {

std::vector<AtomId> mobileFragment(const Molecule& mol, AtomId start, AtomId anchor) {
    std::unordered_set<AtomId> visited;
    std::queue<AtomId> q;
    visited.insert(start);
    q.push(start);
    bool hitAnchor = false;

    while (!q.empty()) {
        const AtomId u = q.front();
        q.pop();
        for (const auto& bond : mol.bonds()) {
            AtomId v = 0;
            if (bond.atomA == u) v = bond.atomB;
            else if (bond.atomB == u) v = bond.atomA;
            if (v == 0) continue;
            if (u == start && v == anchor) continue;
            if (v == anchor) {
                hitAnchor = true;
                continue;
            }
            if (!visited.count(v)) {
                visited.insert(v);
                q.push(v);
            }
        }
    }
    if (hitAnchor) {
        return {start}; // Ring/cyclic: move only the target atom
    }
    return {visited.begin(), visited.end()};
}

Vec3 rotateAroundAxis(const Vec3& pt, const Vec3& origin, const Vec3& axisUnit, double angleRad) {
    const Vec3 p = pt - origin;
    const double c = std::cos(angleRad);
    const double s = std::sin(angleRad);
    const Vec3 rotated = p * c + cross(axisUnit, p) * s + axisUnit * (dot(axisUnit, p) * (1.0 - c));
    return origin + rotated;
}

} // namespace

bool setBondLength(Molecule& mol, AtomId a, AtomId b, double newLengthAngstrom) {
    if (newLengthAngstrom <= 0.0) return false;
    const Atom* atomA = mol.findAtom(a);
    const Atom* atomB = mol.findAtom(b);
    if (!atomA || !atomB) return false;

    const Vec3 diff = atomB->position - atomA->position;
    const double curLen = norm(diff);
    if (curLen < 1e-12) return false;

    const Vec3 delta = (diff / curLen) * (newLengthAngstrom - curLen);
    for (AtomId id : mobileFragment(mol, b, a)) {
        if (Atom* m = mol.findAtom(id)) {
            m->position = m->position + delta;
        }
    }
    return true;
}

bool setBondAngle(Molecule& mol, AtomId a, AtomId b, AtomId c, double newAngleDegrees) {
    const auto curOpt = angleDegrees(mol, a, b, c);
    if (!curOpt.has_value()) return false;
    const Atom* atomA = mol.findAtom(a);
    const Atom* atomB = mol.findAtom(b);
    const Atom* atomC = mol.findAtom(c);
    if (!atomA || !atomB || !atomC) return false;

    const Vec3 ba = atomA->position - atomB->position;
    const Vec3 bc = atomC->position - atomB->position;
    Vec3 axis = cross(ba, bc);
    const double axNorm = norm(axis);
    if (axNorm < 1e-12) {
        axis = cross(bc, {0.0, 0.0, 1.0});
        if (norm(axis) < 1e-12) axis = cross(bc, {1.0, 0.0, 0.0});
        axis = axis / norm(axis);
    } else {
        axis = axis / axNorm;
    }

    const double deltaRad = (newAngleDegrees - *curOpt) * Units::DEG_TO_RAD;
    const Vec3 origin = atomB->position;
    for (AtomId id : mobileFragment(mol, c, b)) {
        if (Atom* m = mol.findAtom(id)) {
            m->position = rotateAroundAxis(m->position, origin, axis, deltaRad);
        }
    }
    return true;
}

bool setDihedral(Molecule& mol, AtomId a, AtomId b, AtomId c, AtomId d, double newDihedralDegrees) {
    const auto curOpt = dihedralDegrees(mol, a, b, c, d);
    if (!curOpt.has_value()) return false;
    const Atom* atomB = mol.findAtom(b);
    const Atom* atomC = mol.findAtom(c);
    if (!atomB || !atomC) return false;

    const Vec3 bc = atomC->position - atomB->position;
    const double bcNorm = norm(bc);
    if (bcNorm < 1e-12) return false;
    const Vec3 axis = bc / bcNorm;

    const double deltaRad = -((newDihedralDegrees - *curOpt) * Units::DEG_TO_RAD);
    const Vec3 origin = atomC->position;
    for (AtomId id : mobileFragment(mol, d, c)) {
        if (Atom* m = mol.findAtom(id)) {
            m->position = rotateAroundAxis(m->position, origin, axis, deltaRad);
        }
    }
    return true;
}

} // namespace rho::MolecularProperties
