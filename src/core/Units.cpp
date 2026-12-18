#include "core/Units.h"

namespace rho::Units {

double bohrToAngstrom(double bohr) { return bohr * BOHR_TO_ANGSTROM; }
double angstromToBohr(double angstrom) { return angstrom * ANGSTROM_TO_BOHR; }
double hartreeToEv(double hartree) { return hartree * HARTREE_TO_EV; }
double hartreeToKcalMol(double hartree) { return hartree * HARTREE_TO_KCAL_MOL; }
double hartreeToKjMol(double hartree) { return hartree * HARTREE_TO_KJ_MOL; }

} // namespace rho::Units
