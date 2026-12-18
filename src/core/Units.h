#pragma once

namespace rho::Units {

// CODATA 2018/2022 exact conversion constants
inline constexpr double BOHR_TO_ANGSTROM = 0.529177210903;
inline constexpr double ANGSTROM_TO_BOHR = 1.0 / BOHR_TO_ANGSTROM;

inline constexpr double HARTREE_TO_EV = 27.211386245988;
inline constexpr double EV_TO_HARTREE = 1.0 / HARTREE_TO_EV;

inline constexpr double HARTREE_TO_KCAL_MOL = 627.5094740631;
inline constexpr double KCAL_MOL_TO_HARTREE = 1.0 / HARTREE_TO_KCAL_MOL;

inline constexpr double HARTREE_TO_KJ_MOL = 2625.4996394799;
inline constexpr double KJ_MOL_TO_HARTREE = 1.0 / HARTREE_TO_KJ_MOL;

inline constexpr double PI = 3.14159265358979323846;
inline constexpr double RAD_TO_DEG = 180.0 / PI;
inline constexpr double DEG_TO_RAD = PI / 180.0;

double bohrToAngstrom(double bohr);
double angstromToBohr(double angstrom);
double hartreeToEv(double hartree);
double hartreeToKcalMol(double hartree);
double hartreeToKjMol(double hartree);

} // namespace rho::Units
