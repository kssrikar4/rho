#pragma once

#include <QProcessEnvironment>
#include <QString>

namespace rho {

class RuntimeEnvironment {
public:
    static QString runtimeRoot();
    static bool hasBundledRuntime();

    static QString pythonExecutable();
    static QString workerScriptPath(const QString& scriptName);
    static QString findEngineExecutable(const QString& name);

    // Returns a QProcessEnvironment isolated from host Python/site-packages
    static QProcessEnvironment isolatedEnvironment(int threads = 0, const QString& scratchDir = {});
};

} // namespace rho
