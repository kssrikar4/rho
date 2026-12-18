#include "io/XyzCodec.h"
#include "core/ElementData.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTextStream>
#include <cmath>

namespace rho::io {

XyzParseResult XyzCodec::parseString(const QString& content, const QString& defaultName,
                                     bool perceiveBonds) {
    XyzParseResult result;
    const QStringList lines = content.split(QRegularExpression("\r?\n"), Qt::KeepEmptyParts);

    int lineIdx = 0;
    const int totalLines = static_cast<int>(lines.size());
    int frameIdx = 0;
    static const QRegularExpression wsRe("\\s+");

    while (lineIdx < totalLines) {
        // Skip trailing/inter-frame blank lines
        while (lineIdx < totalLines && lines[lineIdx].trimmed().isEmpty()) {
            ++lineIdx;
        }
        if (lineIdx >= totalLines) {
            break;
        }

        bool countOk = false;
        const int atomCount = lines[lineIdx].trimmed().toInt(&countOk);
        if (!countOk || atomCount <= 0) {
            result.error = QString("Line %1: invalid XYZ atom count '%2'")
                               .arg(lineIdx + 1)
                               .arg(lines[lineIdx].trimmed());
            return result;
        }
        ++lineIdx;

        if (lineIdx >= totalLines) {
            result.error = QString("Line %1: unexpected end of file expecting comment line")
                               .arg(lineIdx + 1);
            return result;
        }

        const QString comment = lines[lineIdx].trimmed();
        ++lineIdx;

        if (lineIdx + atomCount > totalLines) {
            result.error = QString("Line %1: expected %2 atom lines, found %3")
                               .arg(lineIdx + 1)
                               .arg(atomCount)
                               .arg(totalLines - lineIdx);
            return result;
        }

        Molecule mol(frameIdx == 0 ? defaultName
                                   : QString("%1 (frame %2)").arg(defaultName).arg(frameIdx + 1));
        mol.setComment(comment);

        for (int i = 0; i < atomCount; ++i) {
            const QString rawLine = lines[lineIdx + i].trimmed();
            const QStringList parts = rawLine.split(wsRe, Qt::SkipEmptyParts);
            if (parts.size() < 4) {
                result.error = QString("Line %1: expected '<symbol> x y z', got '%2'")
                                   .arg(lineIdx + i + 1)
                                   .arg(rawLine);
                return result;
            }

            const ElementInfo* el = ElementData::bySymbol(parts[0]);
            if (!el) {
                bool zOk = false;
                const int z = parts[0].toInt(&zOk);
                if (zOk) {
                    el = ElementData::byAtomicNumber(z);
                }
            }
            if (!el) {
                result.error = QString("Line %1: unknown element '%2'")
                                   .arg(lineIdx + i + 1)
                                   .arg(parts[0]);
                return result;
            }

            bool xOk = false, yOk = false, zOk = false;
            const double x = parts[1].toDouble(&xOk);
            const double y = parts[2].toDouble(&yOk);
            const double z = parts[3].toDouble(&zOk);
            if (!xOk || !yOk || !zOk || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
                result.error = QString("Line %1: invalid coordinates in '%2'")
                                   .arg(lineIdx + i + 1)
                                   .arg(rawLine);
                return result;
            }

            mol.addAtom(el->atomicNumber, {x, y, z});
        }

        lineIdx += atomCount;
        if (perceiveBonds) {
            mol.perceiveBonds();
        }
        result.frames.push_back(std::move(mol));
        ++frameIdx;
    }

    if (result.frames.empty()) {
        result.error = "XYZ input contains no molecular frames";
        return result;
    }

    result.ok = true;
    return result;
}

XyzParseResult XyzCodec::readFile(const QString& filePath, bool perceiveBonds) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        XyzParseResult res;
        res.error = QString("Cannot open file '%1': %2").arg(filePath, file.errorString());
        return res;
    }
    QTextStream in(&file);
    const QString content = in.readAll();
    const QString baseName = QFileInfo(filePath).completeBaseName();
    return parseString(content, baseName.isEmpty() ? "Imported" : baseName, perceiveBonds);
}

QString XyzCodec::toString(const Molecule& mol) {
    QString out;
    QTextStream ts(&out);
    ts << mol.atoms().size() << "\n";
    const QString comment = mol.comment().isEmpty() ? mol.name() : mol.comment();
    ts << comment << "\n";
    for (const auto& atom : mol.atoms()) {
        const ElementInfo* el = ElementData::byAtomicNumber(atom.atomicNumber);
        const QString sym = el ? el->symbol : QString("X");
        ts << qSetFieldWidth(4) << Qt::left << sym << qSetFieldWidth(0)
           << " " << QString::number(atom.position.x, 'f', 10)
           << " " << QString::number(atom.position.y, 'f', 10)
           << " " << QString::number(atom.position.z, 'f', 10)
           << "\n";
    }
    return out;
}

bool XyzCodec::writeFile(const QString& filePath, const Molecule& mol, QString* errorOut) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errorOut) {
            *errorOut = QString("Cannot write file '%1': %2").arg(filePath, file.errorString());
        }
        return false;
    }
    QTextStream out(&file);
    out << toString(mol);
    return true;
}

} // namespace rho::io
