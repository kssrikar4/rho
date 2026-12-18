#pragma once

#include "core/Molecule.h"

#include <QString>
#include <vector>

namespace rho::io {

struct XyzParseResult {
    bool ok = false;
    std::vector<Molecule> frames;
    QString error;
};

class XyzCodec {
public:
    static XyzParseResult parseString(const QString& content, const QString& defaultName = "Imported",
                                      bool perceiveBonds = true);
    static XyzParseResult readFile(const QString& filePath, bool perceiveBonds = true);

    static QString toString(const Molecule& mol);
    static bool writeFile(const QString& filePath, const Molecule& mol, QString* errorOut = nullptr);
};

} // namespace rho::io
