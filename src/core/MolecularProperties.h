#pragma once

#include "core/Molecule.h"

#include <QString>
#include <optional>

namespace rho::MolecularProperties {

QString hillFormula(const Molecule& mol);
double molarMass(const Molecule& mol);
Vec3 centerOfMass(const Molecule& mol);
Vec3 geometricCenter(const Molecule& mol);

double distance(const Vec3& a, const Vec3& b);
std::optional<double> distance(const Molecule& mol, AtomId a, AtomId b);

// Angle a-b-c in degrees [0, 180]
std::optional<double> angleDegrees(const Vec3& a, const Vec3& b, const Vec3& c);
std::optional<double> angleDegrees(const Molecule& mol, AtomId a, AtomId b, AtomId c);

// Dihedral angle a-b-c-d in degrees (-180, 180]
std::optional<double> dihedralDegrees(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d);
std::optional<double> dihedralDegrees(const Molecule& mol, AtomId a, AtomId b, AtomId c, AtomId d);

// Internal-coordinate editing with graph-based connected-component fragment motion
bool setBondLength(Molecule& mol, AtomId a, AtomId b, double newLengthAngstrom);
bool setBondAngle(Molecule& mol, AtomId a, AtomId b, AtomId c, double newAngleDegrees);
bool setDihedral(Molecule& mol, AtomId a, AtomId b, AtomId c, AtomId d, double newDihedralDegrees);
double kabschRmsd(const Molecule& ref, const Molecule& frame);

} // namespace rho::MolecularProperties
