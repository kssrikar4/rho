#include "core/RuntimeEnvironment.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

namespace rho {

namespace {

QString firstExistingDir(const QStringList& candidates) {
    for (const auto& c : candidates) {
        if (!c.isEmpty() && QDir(c).exists()) {
            return QDir(c).canonicalPath();
        }
    }
    return {};
}

} // namespace

QString RuntimeEnvironment::runtimeRoot() {
    const QString envDir = qEnvironmentVariable("RHO_RUNTIME_DIR");
    QString appDir;
    if (QCoreApplication::instance()) {
        appDir = QCoreApplication::applicationDirPath();
    } else {
        appDir = QDir::currentPath();
    }

    return firstExistingDir({
        envDir,
        appDir + "/runtime",
        appDir + "/../runtime",
        appDir + "/../lib/rho/runtime",
        appDir + "/../Resources/runtime"
    });
}

bool RuntimeEnvironment::hasBundledRuntime() {
    return !runtimeRoot().isEmpty();
}

QString RuntimeEnvironment::pythonExecutable() {
    const QString root = runtimeRoot();
    if (!root.isEmpty()) {
#ifdef Q_OS_WIN
        const QString winPy = root + "/python.exe";
        if (QFileInfo::exists(winPy)) return winPy;
#else
        const QString unixPy = root + "/bin/python3";
        if (QFileInfo::exists(unixPy)) return unixPy;
        const QString unixPy2 = root + "/bin/python";
        if (QFileInfo::exists(unixPy2)) return unixPy2;
#endif
    }
    const QString sysPy = QStandardPaths::findExecutable("python3");
    return sysPy.isEmpty() ? QStandardPaths::findExecutable("python") : sysPy;
}

QString RuntimeEnvironment::workerScriptPath(const QString& scriptName) {
    QString appDir = QCoreApplication::instance()
                         ? QCoreApplication::applicationDirPath()
                         : QDir::currentPath();
    const QStringList candidates = {
        appDir + "/rho_worker/" + scriptName,
        appDir + "/../rho_worker/" + scriptName,
        appDir + "/../share/rho/rho_worker/" + scriptName,
        appDir + "/../Resources/rho_worker/" + scriptName
    };
    for (const auto& path : candidates) {
        if (QFileInfo::exists(path)) {
            return QFileInfo(path).canonicalFilePath();
        }
    }
    return {};
}

QString RuntimeEnvironment::findEngineExecutable(const QString& name) {
    const QString root = runtimeRoot();
    if (!root.isEmpty()) {
#ifdef Q_OS_WIN
        const QString winExe = root + "/Library/bin/" + name + ".exe";
        if (QFileInfo::exists(winExe)) return winExe;
        const QString winExe2 = root + "/Scripts/" + name + ".exe";
        if (QFileInfo::exists(winExe2)) return winExe2;
#else
        const QString unixExe = root + "/bin/" + name;
        if (QFileInfo::exists(unixExe)) return unixExe;
#endif
    }
    if (name == "cp2k.ssmp" || name == "cp2k") {
        const QString envCp2k = qEnvironmentVariable("RHO_CP2K_BIN");
        if (!envCp2k.isEmpty() && QFileInfo::exists(envCp2k)) return envCp2k;
        const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
        const QString appDir = QCoreApplication::instance()
                                   ? QCoreApplication::applicationDirPath()
                                   : QDir::currentPath();
        for (const QString& cand : {dataDir + "/rho/engines/cp2k/bin/cp2k.ssmp",
                                    dataDir + "/rho/engines/cp2k/bin/cp2k.psmp",
                                    dataDir + "/rho/engines/cp2k/bin/cp2k",
                                    appDir + "/../../engines_build/cp2k_build/bin/cp2k.ssmp",
                                    QString("/home/igris/ρ/engines_build/cp2k_build/bin/cp2k.ssmp")}) {
            if (QFileInfo::exists(cand)) return QFileInfo(cand).canonicalFilePath();
        }
    }
    return QStandardPaths::findExecutable(name);
}

QProcessEnvironment RuntimeEnvironment::isolatedEnvironment(int threads, const QString& scratchDir) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString root = runtimeRoot();

    if (!root.isEmpty()) {
        // Isolate from host Python (e.g. system Python 3.14)
        env.remove("PYTHONPATH");
        env.insert("PYTHONHOME", root);
        env.insert("PYTHONNOUSERSITE", "1");

#ifdef Q_OS_WIN
        const QString winPaths = QStringList{
            root + "/Library/bin",
            root + "/Scripts",
            root + "/DLLs",
            root
        }.join(QDir::listSeparator());
        const QString oldPath = env.value("PATH");
        env.insert("PATH", winPaths + QDir::listSeparator() + oldPath);
        env.insert("CONDA_DLL_SEARCH_MODIFICATION_ENABLE", "1");
#else
        const QString binDir = root + "/bin";
        const QString libDir = root + "/lib";
        const QString oldPath = env.value("PATH");
        env.insert("PATH", binDir + QDir::listSeparator() + oldPath);
#endif

#if defined(Q_OS_LINUX)
        const QString oldLd = env.value("LD_LIBRARY_PATH");
        env.insert("LD_LIBRARY_PATH",
                   oldLd.isEmpty() ? libDir : (libDir + ":" + oldLd));
#elif defined(Q_OS_MACOS)
        const QString oldDyld = env.value("DYLD_LIBRARY_PATH");
        env.insert("DYLD_LIBRARY_PATH",
                   oldDyld.isEmpty() ? libDir : (libDir + ":" + oldDyld));
#endif

        const QString xtbShare = QDir(root + "/Library/share/xtb").exists()
                                     ? (root + "/Library/share/xtb")
                                     : (root + "/share/xtb");
        if (QDir(xtbShare).exists()) {
            env.insert("XTBPATH", xtbShare);
        }
    }

    if (threads > 0) {
        const QString t = QString::number(threads);
        env.insert("OMP_NUM_THREADS", t);
        env.insert("MKL_NUM_THREADS", t);
        env.insert("OPENBLAS_NUM_THREADS", t);
        env.insert("OMP_DYNAMIC", "FALSE");
        env.insert("MKL_DYNAMIC", "FALSE");
    }
    if (!scratchDir.isEmpty()) {
        env.insert("PSI_SCRATCH", scratchDir);
        env.insert("TMPDIR", scratchDir);
    }
    return env;
}

GpuCapabilities RuntimeEnvironment::detectGpuCapabilities() {
    GpuCapabilities caps;
    if (const QString nvsmi = QStandardPaths::findExecutable("nvidia-smi"); !nvsmi.isEmpty()) {
        QProcess p;
        p.start(nvsmi, {"--query-gpu=name,compute_cap", "--format=csv,noheader"});
        if (p.waitForFinished(3000) && p.exitCode() == 0) {
            const QString out = QString::fromUtf8(p.readAllStandardOutput()).trimmed();
            const QString firstLine = out.split('\n').value(0).trimmed();
            const QStringList parts = firstLine.split(',');
            if (!parts.isEmpty() && !parts[0].trimmed().isEmpty()) {
                caps.hasCuda = true;
                caps.cudaName = parts[0].trimmed();
                if (parts.size() >= 2) {
                    QString cc = parts[1].trimmed();
                    cc.remove('.');
                    if (!cc.isEmpty()) caps.cudaSm = "sm_" + cc;
                }
            }
        }
    }
    if (const QString clinfo = QStandardPaths::findExecutable("clinfo"); !clinfo.isEmpty()) {
        QProcess p;
        p.start(clinfo, {"-l"});
        if (p.waitForFinished(3000) && p.exitCode() == 0) {
            const QString out = QString::fromUtf8(p.readAllStandardOutput()).trimmed();
            QStringList devs;
            for (const auto& line : out.split('\n')) {
                const QString t = line.trimmed();
                if (t.contains("Device #")) devs << t.section(':', 1).trimmed();
            }
            if (!devs.isEmpty()) {
                caps.hasOpenCL = true;
                caps.openclSummary = devs.join(", ");
            }
        }
    }
    caps.hasHip = !QStandardPaths::findExecutable("rocm-smi").isEmpty();
    caps.hasSycl = !QStandardPaths::findExecutable("sycl-ls").isEmpty();
    return caps;
}

} // namespace rho
