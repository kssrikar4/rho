#include "core/ElementData.h"

#include <QHash>

namespace rho {

namespace {

std::vector<ElementInfo> buildElements() {
    using EC = ElementCategory;
    auto c = [](int r, int g, int b) { return QColor(r, g, b); };
    return {
        {  1, "H",  "Hydrogen",      1.008,    0.31, 1.10, c(255,255,255),  1, 1, EC::Nonmetal,        1},
        {  2, "He", "Helium",        4.0026,   0.28, 1.40, c(217,255,255), 18, 1, EC::NobleGas,        0},
        {  3, "Li", "Lithium",       6.94,     1.28, 1.82, c(204,128,255),  1, 2, EC::AlkaliMetal,     1},
        {  4, "Be", "Beryllium",     9.0122,   0.96, 1.53, c(194,255,  0),  2, 2, EC::AlkalineEarth,   2},
        {  5, "B",  "Boron",        10.81,     0.84, 1.92, c(255,181,181), 13, 2, EC::Metalloid,       3},
        {  6, "C",  "Carbon",       12.011,    0.76, 1.70, c( 64, 64, 64), 14, 2, EC::Nonmetal,        4},
        {  7, "N",  "Nitrogen",     14.007,    0.71, 1.55, c( 48, 80,248), 15, 2, EC::Nonmetal,        3},
        {  8, "O",  "Oxygen",       15.999,    0.66, 1.52, c(255, 13, 13), 16, 2, EC::Nonmetal,        2},
        {  9, "F",  "Fluorine",     18.998,    0.57, 1.47, c(144,224, 80), 17, 2, EC::Halogen,         1},
        { 10, "Ne", "Neon",         20.180,    0.58, 1.54, c(179,227,245), 18, 2, EC::NobleGas,        0},
        { 11, "Na", "Sodium",       22.990,    1.66, 2.27, c(171, 92,242),  1, 3, EC::AlkaliMetal,     1},
        { 12, "Mg", "Magnesium",    24.305,    1.41, 1.73, c(138,255,  0),  2, 3, EC::AlkalineEarth,   2},
        { 13, "Al", "Aluminum",     26.982,    1.21, 1.84, c(191,166,166), 13, 3, EC::PostTransition,  3},
        { 14, "Si", "Silicon",      28.085,    1.11, 2.10, c(240,200,160), 14, 3, EC::Metalloid,       4},
        { 15, "P",  "Phosphorus",   30.974,    1.07, 1.80, c(255,128,  0), 15, 3, EC::Nonmetal,        3},
        { 16, "S",  "Sulfur",       32.06,     1.05, 1.80, c(255,255, 48), 16, 3, EC::Nonmetal,        2},
        { 17, "Cl", "Chlorine",     35.45,     1.02, 1.75, c( 31,240, 31), 17, 3, EC::Halogen,         1},
        { 18, "Ar", "Argon",        39.948,    1.06, 1.88, c(128,209,227), 18, 3, EC::NobleGas,        0},
        { 19, "K",  "Potassium",    39.098,    2.03, 2.75, c(143, 64,212),  1, 4, EC::AlkaliMetal,     1},
        { 20, "Ca", "Calcium",      40.078,    1.76, 2.31, c( 61,255,  0),  2, 4, EC::AlkalineEarth,   2},
        { 21, "Sc", "Scandium",     44.956,    1.70, 2.11, c(230,230,230),  3, 4, EC::TransitionMetal, 3},
        { 22, "Ti", "Titanium",     47.867,    1.60, 2.00, c(191,194,199),  4, 4, EC::TransitionMetal, 4},
        { 23, "V",  "Vanadium",     50.942,    1.53, 2.00, c(166,166,171),  5, 4, EC::TransitionMetal, 5},
        { 24, "Cr", "Chromium",     51.996,    1.39, 2.00, c(138,153,199),  6, 4, EC::TransitionMetal, 6},
        { 25, "Mn", "Manganese",    54.938,    1.39, 2.00, c(156,122,199),  7, 4, EC::TransitionMetal, 4},
        { 26, "Fe", "Iron",         55.845,    1.32, 2.00, c(224,102, 51),  8, 4, EC::TransitionMetal, 3},
        { 27, "Co", "Cobalt",       58.933,    1.26, 2.00, c(240,144,160),  9, 4, EC::TransitionMetal, 3},
        { 28, "Ni", "Nickel",       58.693,    1.24, 1.63, c( 80,208, 80), 10, 4, EC::TransitionMetal, 2},
        { 29, "Cu", "Copper",       63.546,    1.32, 1.40, c(200,128, 51), 11, 4, EC::TransitionMetal, 2},
        { 30, "Zn", "Zinc",         65.38,     1.22, 1.39, c(125,128,176), 12, 4, EC::TransitionMetal, 2},
        { 31, "Ga", "Gallium",      69.723,    1.22, 1.87, c(194,143,143), 13, 4, EC::PostTransition,  3},
        { 32, "Ge", "Germanium",    72.630,    1.20, 2.11, c(102,143,143), 14, 4, EC::Metalloid,       4},
        { 33, "As", "Arsenic",      74.922,    1.19, 1.85, c(189,128,227), 15, 4, EC::Metalloid,       3},
        { 34, "Se", "Selenium",     78.971,    1.20, 1.90, c(255,161,  0), 16, 4, EC::Nonmetal,        2},
        { 35, "Br", "Bromine",      79.904,    1.20, 1.85, c(166, 41, 41), 17, 4, EC::Halogen,         1},
        { 36, "Kr", "Krypton",      83.798,    1.16, 2.02, c( 92,184,209), 18, 4, EC::NobleGas,        0},
        { 37, "Rb", "Rubidium",     85.468,    2.20, 3.03, c(112, 46,176),  1, 5, EC::AlkaliMetal,     1},
        { 38, "Sr", "Strontium",    87.62,     1.95, 2.49, c(  0,255,  0),  2, 5, EC::AlkalineEarth,   2},
        { 39, "Y",  "Yttrium",      88.906,    1.90, 2.00, c(148,255,255),  3, 5, EC::TransitionMetal, 3},
        { 40, "Zr", "Zirconium",    91.224,    1.75, 2.00, c(148,224,224),  4, 5, EC::TransitionMetal, 4},
        { 41, "Nb", "Niobium",      92.906,    1.64, 2.00, c(115,194,201),  5, 5, EC::TransitionMetal, 5},
        { 42, "Mo", "Molybdenum",   95.95,     1.54, 2.00, c( 84,181,181),  6, 5, EC::TransitionMetal, 6},
        { 43, "Tc", "Technetium",   98.0,      1.47, 2.00, c( 59,158,158),  7, 5, EC::TransitionMetal, 4},
        { 44, "Ru", "Ruthenium",   101.07,     1.46, 2.00, c( 36,143,143),  8, 5, EC::TransitionMetal, 4},
        { 45, "Rh", "Rhodium",     102.91,     1.42, 2.00, c( 10,125,140),  9, 5, EC::TransitionMetal, 3},
        { 46, "Pd", "Palladium",   106.42,     1.39, 1.63, c(  0,105,133), 10, 5, EC::TransitionMetal, 2},
        { 47, "Ag", "Silver",      107.87,     1.45, 1.72, c(192,192,192), 11, 5, EC::TransitionMetal, 1},
        { 48, "Cd", "Cadmium",     112.41,     1.44, 1.58, c(255,217,143), 12, 5, EC::TransitionMetal, 2},
        { 49, "In", "Indium",      114.82,     1.42, 1.93, c(166,117,115), 13, 5, EC::PostTransition,  3},
        { 50, "Sn", "Tin",         118.71,     1.39, 2.17, c(102,128,128), 14, 5, EC::PostTransition,  4},
        { 51, "Sb", "Antimony",    121.76,     1.39, 2.06, c(158, 99,181), 15, 5, EC::Metalloid,       3},
        { 52, "Te", "Tellurium",   127.60,     1.38, 2.06, c(212,122,  0), 16, 5, EC::Metalloid,       2},
        { 53, "I",  "Iodine",      126.90,     1.39, 1.98, c(148,  0,148), 17, 5, EC::Halogen,         1},
        { 54, "Xe", "Xenon",       131.29,     1.40, 2.16, c( 66,158,176), 18, 5, EC::NobleGas,        0},
        { 55, "Cs", "Cesium",      132.91,     2.44, 3.43, c( 87, 23,143),  1, 6, EC::AlkaliMetal,     1},
        { 56, "Ba", "Barium",      137.33,     2.15, 2.68, c(  0,201,  0),  2, 6, EC::AlkalineEarth,   2},
        { 57, "La", "Lanthanum",   138.91,     2.07, 2.40, c(112,212,255),  0, 6, EC::Lanthanide,      3},
        { 58, "Ce", "Cerium",      140.12,     2.04, 2.35, c(255,255,199),  0, 6, EC::Lanthanide,      3},
        { 59, "Pr", "Praseodymium",140.91,     2.03, 2.39, c(217,255,199),  0, 6, EC::Lanthanide,      3},
        { 60, "Nd", "Neodymium",   144.24,     2.01, 2.29, c(199,255,199),  0, 6, EC::Lanthanide,      3},
        { 61, "Pm", "Promethium",  145.0,      1.99, 2.36, c(163,255,199),  0, 6, EC::Lanthanide,      3},
        { 62, "Sm", "Samarium",    150.36,     1.98, 2.29, c(143,255,199),  0, 6, EC::Lanthanide,      3},
        { 63, "Eu", "Europium",    151.96,     1.98, 2.33, c( 97,255,199),  0, 6, EC::Lanthanide,      3},
        { 64, "Gd", "Gadolinium",  157.25,     1.96, 2.37, c( 69,255,199),  0, 6, EC::Lanthanide,      3},
        { 65, "Tb", "Terbium",     158.93,     1.94, 2.21, c( 48,255,199),  0, 6, EC::Lanthanide,      3},
        { 66, "Dy", "Dysprosium",  162.50,     1.92, 2.29, c( 31,255,199),  0, 6, EC::Lanthanide,      3},
        { 67, "Ho", "Holmium",     164.93,     1.92, 2.16, c(  0,255,156),  0, 6, EC::Lanthanide,      3},
        { 68, "Er", "Erbium",      167.26,     1.89, 2.35, c(  0,230,117),  0, 6, EC::Lanthanide,      3},
        { 69, "Tm", "Thulium",     168.93,     1.90, 2.27, c(  0,212, 82),  0, 6, EC::Lanthanide,      3},
        { 70, "Yb", "Ytterbium",   173.05,     1.87, 2.42, c(  0,191, 56),  0, 6, EC::Lanthanide,      3},
        { 71, "Lu", "Lutetium",    174.97,     1.87, 2.21, c(  0,171, 36),  3, 6, EC::Lanthanide,      3},
        { 72, "Hf", "Hafnium",     178.49,     1.75, 2.12, c( 77,194,255),  4, 6, EC::TransitionMetal, 4},
        { 73, "Ta", "Tantalum",    180.95,     1.70, 2.17, c( 77,166,255),  5, 6, EC::TransitionMetal, 5},
        { 74, "W",  "Tungsten",    183.84,     1.62, 2.10, c( 33,148,214),  6, 6, EC::TransitionMetal, 6},
        { 75, "Re", "Rhenium",     186.21,     1.51, 2.05, c( 38,125,171),  7, 6, EC::TransitionMetal, 4},
        { 76, "Os", "Osmium",      190.23,     1.44, 2.00, c( 38,102,150),  8, 6, EC::TransitionMetal, 4},
        { 77, "Ir", "Iridium",     192.22,     1.41, 2.00, c( 23, 84,135),  9, 6, EC::TransitionMetal, 3},
        { 78, "Pt", "Platinum",    195.08,     1.36, 1.75, c(208,208,224), 10, 6, EC::TransitionMetal, 2},
        { 79, "Au", "Gold",        196.97,     1.36, 1.66, c(255,209, 35), 11, 6, EC::TransitionMetal, 1},
        { 80, "Hg", "Mercury",     200.59,     1.32, 1.55, c(184,184,208), 12, 6, EC::TransitionMetal, 2},
        { 81, "Tl", "Thallium",    204.38,     1.45, 1.96, c(166, 84, 77), 13, 6, EC::PostTransition,  1},
        { 82, "Pb", "Lead",        207.2,      1.46, 2.02, c( 87, 89, 97), 14, 6, EC::PostTransition,  2},
        { 83, "Bi", "Bismuth",     208.98,     1.48, 2.07, c(158, 79,181), 15, 6, EC::PostTransition,  3},
        { 84, "Po", "Polonium",    209.0,      1.40, 1.97, c(171, 92,  0), 16, 6, EC::PostTransition,  2},
        { 85, "At", "Astatine",    210.0,      1.50, 2.02, c(117, 79, 69), 17, 6, EC::Halogen,         1},
        { 86, "Rn", "Radon",       222.0,      1.50, 2.20, c( 66,130,150), 18, 6, EC::NobleGas,        0},
        { 87, "Fr", "Francium",    223.0,      2.60, 3.48, c( 66,  0,102),  1, 7, EC::AlkaliMetal,     1},
        { 88, "Ra", "Radium",      226.0,      2.21, 2.83, c(  0,125,  0),  2, 7, EC::AlkalineEarth,   2},
        { 89, "Ac", "Actinium",    227.0,      2.15, 2.47, c(112,171,250),  0, 7, EC::Actinide,        3},
        { 90, "Th", "Thorium",     232.04,     2.06, 2.45, c(  0,186,255),  0, 7, EC::Actinide,        4},
        { 91, "Pa", "Protactinium",231.04,     2.00, 2.43, c(  0,161,255),  0, 7, EC::Actinide,        5},
        { 92, "U",  "Uranium",     238.03,     1.96, 2.41, c(  0,143,255),  0, 7, EC::Actinide,        6},
        { 93, "Np", "Neptunium",   237.0,      1.90, 2.39, c(  0,128,255),  0, 7, EC::Actinide,        5},
        { 94, "Pu", "Plutonium",   244.0,      1.87, 2.43, c(  0,107,255),  0, 7, EC::Actinide,        4},
        { 95, "Am", "Americium",   243.0,      1.80, 2.44, c( 84, 92,242),  0, 7, EC::Actinide,        3},
        { 96, "Cm", "Curium",      247.0,      1.69, 2.45, c(120, 92,227),  0, 7, EC::Actinide,        3},
        { 97, "Bk", "Berkelium",   247.0,      1.66, 2.44, c(138, 79,227),  0, 7, EC::Actinide,        3},
        { 98, "Cf", "Californium", 251.0,      1.68, 2.45, c(161, 54,212),  0, 7, EC::Actinide,        3},
        { 99, "Es", "Einsteinium", 252.0,      1.65, 2.45, c(179, 31,212),  0, 7, EC::Actinide,        3},
        {100, "Fm", "Fermium",     257.0,      1.67, 2.45, c(179, 31,186),  0, 7, EC::Actinide,        3},
        {101, "Md", "Mendelevium", 258.0,      1.73, 2.46, c(179, 13,166),  0, 7, EC::Actinide,        3},
        {102, "No", "Nobelium",    259.0,      1.76, 2.46, c(189, 13,135),  0, 7, EC::Actinide,        2},
        {103, "Lr", "Lawrencium",  266.0,      1.61, 2.46, c(199,  0,102),  3, 7, EC::Actinide,        3},
        {104, "Rf", "Rutherfordium",267.0,     1.57, 2.00, c(204,  0, 89),  4, 7, EC::TransitionMetal, 4},
        {105, "Db", "Dubnium",     268.0,      1.49, 2.00, c(209,  0, 79),  5, 7, EC::TransitionMetal, 5},
        {106, "Sg", "Seaborgium",  269.0,      1.43, 2.00, c(217,  0, 69),  6, 7, EC::TransitionMetal, 6},
        {107, "Bh", "Bohrium",     270.0,      1.41, 2.00, c(224,  0, 56),  7, 7, EC::TransitionMetal, 7},
        {108, "Hs", "Hassium",     277.0,      1.34, 2.00, c(230,  0, 46),  8, 7, EC::TransitionMetal, 8},
        {109, "Mt", "Meitnerium",  278.0,      1.29, 2.00, c(235,  0, 38),  9, 7, EC::TransitionMetal, 3},
        {110, "Ds", "Darmstadtium",281.0,      1.28, 2.00, c(235,  0, 38), 10, 7, EC::TransitionMetal, 2},
        {111, "Rg", "Roentgenium", 282.0,      1.21, 2.00, c(235,  0, 38), 11, 7, EC::TransitionMetal, 1},
        {112, "Cn", "Copernicium", 285.0,      1.22, 2.00, c(235,  0, 38), 12, 7, EC::TransitionMetal, 2},
        {113, "Nh", "Nihonium",    286.0,      1.36, 2.00, c(235,  0, 38), 13, 7, EC::PostTransition,  1},
        {114, "Fl", "Flerovium",   289.0,      1.43, 2.00, c(235,  0, 38), 14, 7, EC::PostTransition,  2},
        {115, "Mc", "Moscovium",   290.0,      1.62, 2.00, c(235,  0, 38), 15, 7, EC::PostTransition,  3},
        {116, "Lv", "Livermorium", 293.0,      1.75, 2.00, c(235,  0, 38), 16, 7, EC::PostTransition,  2},
        {117, "Ts", "Tennessine",  294.0,      1.65, 2.00, c(235,  0, 38), 17, 7, EC::Halogen,         1},
        {118, "Og", "Oganesson",   294.0,      1.57, 2.00, c(235,  0, 38), 18, 7, EC::NobleGas,        0},
    };
}

const QHash<QString, int>& symbolMap() {
    static const QHash<QString, int> map = [] {
        QHash<QString, int> m;
        for (const auto& el : ElementData::allElements()) {
            m.insert(el.symbol.toLower(), el.atomicNumber);
        }
        return m;
    }();
    return map;
}

} // namespace

const std::vector<ElementInfo>& ElementData::allElements() {
    static const std::vector<ElementInfo> elements = buildElements();
    return elements;
}

const ElementInfo* ElementData::byAtomicNumber(int z) {
    const auto& all = allElements();
    if (z < 1 || z > static_cast<int>(all.size())) {
        return nullptr;
    }
    return &all[static_cast<size_t>(z - 1)];
}

const ElementInfo* ElementData::bySymbol(const QString& symbol) {
    const int z = symbolMap().value(symbol.trimmed().toLower(), 0);
    return byAtomicNumber(z);
}

QString ElementData::categoryName(ElementCategory category) {
    switch (category) {
    case ElementCategory::Nonmetal: return "Reactive Nonmetal";
    case ElementCategory::NobleGas: return "Noble Gas";
    case ElementCategory::AlkaliMetal: return "Alkali Metal";
    case ElementCategory::AlkalineEarth: return "Alkaline Earth Metal";
    case ElementCategory::Metalloid: return "Metalloid";
    case ElementCategory::Halogen: return "Halogen";
    case ElementCategory::TransitionMetal: return "Transition Metal";
    case ElementCategory::PostTransition: return "Post-Transition Metal";
    case ElementCategory::Lanthanide: return "Lanthanide";
    case ElementCategory::Actinide: return "Actinide";
    }
    return "Unknown";
}

} // namespace rho
