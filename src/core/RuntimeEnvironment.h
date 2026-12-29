#pragma once

#include <QProcessEnvironment>
#include <QString>

namespace rho {

struct GpuCapabilities {
    bool hasCuda = false;
    QString cudaName;
    QString cudaSm;
    bool hasOpenCL = false;
    QString openclSummary;
    bool hasHip = false;
    bool hasSycl = false;
};

class RuntimeEnvironment {
public:
    static QString runtimeRoot();
    static bool hasBundledRuntime();

    static QString pythonExecutable();
    static QString workerScriptPath(const QString& scriptName);
    static QString findEngineExecutable(const QString& name);
    static GpuCapabilities detectGpuCapabilities();

    // Returns a QProcessEnvironment isolated from host Python/site-packages
    static QProcessEnvironment isolatedEnvironment(int threads = 0, const QString& scratchDir = {});
};

} // namespace rho
