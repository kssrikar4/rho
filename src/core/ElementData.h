#pragma once

#include <QColor>
#include <QString>
#include <vector>

namespace rho {

enum class ElementCategory {
    Nonmetal,
    NobleGas,
    AlkaliMetal,
    AlkalineEarth,
    Metalloid,
    Halogen,
    TransitionMetal,
    PostTransition,
    Lanthanide,
    Actinide
};

struct ElementInfo {
    int atomicNumber = 0;
    QString symbol;
    QString name;
    double atomicMass = 0.0;      // u (g/mol)
    double covalentRadius = 0.7;  // Angstrom
    double vdwRadius = 1.7;       // Angstrom
    QColor cpkColor;
    int group = 0;                // 1-18 (0 for lanthanides/actinides)
    int period = 0;               // 1-7
    ElementCategory category = ElementCategory::Nonmetal;
    int defaultValence = 0;
};

class ElementData {
public:
    static const ElementInfo* byAtomicNumber(int z);
    static const ElementInfo* bySymbol(const QString& symbol);
    static const std::vector<ElementInfo>& allElements();
    static QString categoryName(ElementCategory category);
};

} // namespace rho
