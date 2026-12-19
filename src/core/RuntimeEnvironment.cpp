#include "core/RuntimeEnvironment.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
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

} // namespace rho
