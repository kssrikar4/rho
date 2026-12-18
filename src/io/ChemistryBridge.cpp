#include "io/ChemistryBridge.h"
#include "core/RuntimeEnvironment.h"
#include "io/XyzCodec.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryFile>

namespace rho::io {

namespace {

QJsonObject runWorkerJson(const QString& scriptName, const QJsonObject& payload, QString* errorOut) {
    const QString pyExe = RuntimeEnvironment::pythonExecutable();
    const QString scriptPath = RuntimeEnvironment::workerScriptPath(scriptName);
    if (pyExe.isEmpty() || scriptPath.isEmpty()) {
        if (errorOut) {
            *errorOut = QString("Bundled Python or worker script '%1' not found.").arg(scriptName);
        }
        return {};
    }

    QProcess proc;
    proc.setProcessEnvironment(RuntimeEnvironment::isolatedEnvironment(0));
    proc.start(pyExe, {scriptPath});
    if (!proc.waitForStarted(10000)) {
        if (errorOut) *errorOut = "Failed to start worker: " + proc.errorString();
        return {};
    }

    proc.write(QJsonDocument(payload).toJson(QJsonDocument::Compact));
    proc.closeWriteChannel();

    if (!proc.waitForFinished(120000)) {
        proc.kill();
        if (errorOut) *errorOut = "Worker timed out";
        return {};
    }

    const QByteArray out = proc.readAllStandardOutput();
    const QJsonDocument doc = QJsonDocument::fromJson(out);
    if (!doc.isObject()) {
        if (errorOut) {
            const QString err = QString::fromUtf8(proc.readAllStandardError()).trimmed();
            *errorOut = err.isEmpty() ? "Invalid JSON response from worker" : err;
        }
        return {};
    }
    return doc.object();
}

Molecule moleculeFromJsonObj(const QJsonObject& obj) {
    Molecule mol(obj["name"].toString("Imported"));
    mol.setCharge(obj["charge"].toInt(0));
    mol.setMultiplicity(obj["multiplicity"].toInt(1));

    for (const auto& v : obj["atoms"].toArray()) {
        const QJsonObject ao = v.toObject();
        Atom a;
        a.id = static_cast<AtomId>(ao["id"].toInteger());
        a.atomicNumber = ao["z"].toInt(6);
        a.position = {ao["x"].toDouble(), ao["y"].toDouble(), ao["z_coord"].toDouble()};
        a.formalCharge = ao["formal_charge"].toInt(0);
        a.isotopeMassNumber = ao["isotope"].toInt(0);
        mol.insertAtomWithId(a);
    }
    for (const auto& v : obj["bonds"].toArray()) {
        const QJsonObject bo = v.toObject();
        Bond b;
        b.id = static_cast<BondId>(bo["id"].toInteger());
        b.atomA = static_cast<AtomId>(bo["a"].toInteger());
        b.atomB = static_cast<AtomId>(bo["b"].toInteger());
        b.order = bo["order"].toInt(1);
        mol.insertBondWithId(b);
    }
    return mol;
}

QJsonArray serializeAtomsForWorker(const Molecule& mol) {
    QJsonArray atomsArr;
    for (const auto& a : mol.atoms()) {
        atomsArr.append(QJsonObject{
            {"id", static_cast<qint64>(a.id)},
            {"z", a.atomicNumber},
            {"x", a.position.x},
            {"y", a.position.y},
            {"z_coord", a.position.z},
            {"formal_charge", a.formalCharge},
            {"isotope", a.isotopeMassNumber}
        });
    }
    return atomsArr;
}

QJsonArray serializeBondsForWorker(const Molecule& mol) {
    QJsonArray bondsArr;
    for (const auto& b : mol.bonds()) {
        bondsArr.append(QJsonObject{
            {"a", static_cast<qint64>(b.atomA)},
            {"b", static_cast<qint64>(b.atomB)},
            {"order", b.order}
        });
    }
    return bondsArr;
}

} // namespace

BridgeResult ChemistryBridge::moleculeFromSmiles(const QString& identifier, bool optimize) {
    BridgeResult res;
    QString err;
    const QJsonObject obj = runWorkerJson(
        "mol_bridge.py",
        {{"op", "from_identifier"}, {"identifier", identifier}, {"optimize", optimize}},
        &err);
    if (obj.isEmpty() || !obj["ok"].toBool(false)) {
        res.error = obj.isEmpty() ? err : obj["error"].toString("Identifier conversion failed");
        return res;
    }
    res.ok = true;
    res.molecule = moleculeFromJsonObj(obj);
    return res;
}

bool ChemistryBridge::toIdentifiers(const Molecule& mol, QString& smilesOut, QString& inchiOut,
                                      QString* errorOut) {
    QString err;
    const QJsonObject obj = runWorkerJson(
        "mol_bridge.py",
        {{"op", "to_identifiers"},
         {"atoms", serializeAtomsForWorker(mol)},
         {"bonds", serializeBondsForWorker(mol)}},
        &err);
    if (obj.isEmpty() || !obj["ok"].toBool(false)) {
        if (errorOut) {
            *errorOut = obj.isEmpty() ? err : obj["error"].toString("Identifier generation failed");
        }
        return false;
    }
    smilesOut = obj["smiles"].toString();
    inchiOut = obj["inchi"].toString();
    return true;
}

BridgeResult ChemistryBridge::cleanGeometry(const Molecule& mol) {
    BridgeResult res;
    QString err;
    const QJsonObject obj = runWorkerJson(
        "mol_bridge.py",
        {{"op", "clean"},
         {"atoms", serializeAtomsForWorker(mol)},
         {"bonds", serializeBondsForWorker(mol)}},
        &err);
    if (obj.isEmpty() || !obj["ok"].toBool(false)) {
        res.error = obj.isEmpty() ? err : obj["error"].toString("Geometry cleanup failed");
        return res;
    }
    res.ok = true;
    res.molecule = moleculeFromJsonObj(obj);
    res.molecule.setName(mol.name());
    res.molecule.setCharge(mol.charge());
    res.molecule.setMultiplicity(mol.multiplicity());
    return res;
}

ConformerResult ChemistryBridge::generateConformers(const QString& smiles, int count) {
    ConformerResult res;
    QString err;
    const QJsonObject obj = runWorkerJson(
        "mol_bridge.py",
        {{"op", "conformers"}, {"smiles", smiles}, {"n_confs", count}},
        &err);
    if (obj.isEmpty() || !obj["ok"].toBool(false)) {
        res.error = obj.isEmpty() ? err : obj["error"].toString("Conformer generation failed");
        return res;
    }
    for (const auto& v : obj["conformers"].toArray()) {
        const QJsonObject co = v.toObject();
        ConformerEntry entry;
        entry.molecule = moleculeFromJsonObj(co);
        if (co.contains("energy_kcal_mol") && !co["energy_kcal_mol"].isNull()) {
            entry.energyKcalMol = co["energy_kcal_mol"].toDouble();
        }
        res.conformers.push_back(std::move(entry));
    }
    res.ok = true;
    return res;
}

BridgeResult ChemistryBridge::importViaOpenBabel(const QString& filePath, const QString& format) {
    BridgeResult res;
    QString err;
    const QJsonObject obj = runWorkerJson(
        "mol_bridge.py",
        {{"op", "ob_read"}, {"path", filePath}, {"format", format}},
        &err);
    if (obj.isEmpty() || !obj["ok"].toBool(false)) {
        res.error = obj.isEmpty() ? err : obj["error"].toString("Open Babel import failed");
        return res;
    }
    res.ok = true;
    res.molecule = moleculeFromJsonObj(obj);
    return res;
}

bool ChemistryBridge::exportViaOpenBabel(const Molecule& mol, const QString& filePath,
                                          const QString& outFormat, QString* errorOut) {
    QString err;
    const QJsonObject obj = runWorkerJson(
        "mol_bridge.py",
        {{"op", "ob_export"},
         {"atoms", serializeAtomsForWorker(mol)},
         {"bonds", serializeBondsForWorker(mol)},
         {"name", mol.name()},
         {"charge", mol.charge()},
         {"out_format", outFormat}},
        &err);
    if (obj.isEmpty() || !obj["ok"].toBool(false)) {
        if (errorOut) *errorOut = obj.isEmpty() ? err : obj["error"].toString("Open Babel export failed");
        return false;
    }

    QFile out(filePath);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errorOut) *errorOut = "Cannot write file: " + out.errorString();
        return false;
    }
    out.write(obj["output"].toString().toUtf8());
    return true;
}

BatchRunResult ChemistryBridge::runParallelBatchXtb(const std::vector<Molecule>& molecules,
                                                    const QStringList& xtbArgs, int maxWorkers) {
    BatchRunResult res;
    const QString xtbExe = RuntimeEnvironment::findEngineExecutable("xtb");
    if (xtbExe.isEmpty()) {
        res.error = "xtb executable not found in bundled runtime.";
        return res;
    }

    QJsonArray tasks;
    QJsonArray argsArr;
    for (const auto& a : xtbArgs) argsArr.append(a);

    for (size_t i = 0; i < molecules.size(); ++i) {
        tasks.append(QJsonObject{
            {"id", QString("%1_%2").arg(i + 1).arg(molecules[i].name())},
            {"xyz", XyzCodec::toString(molecules[i])},
            {"args", argsArr},
            {"xtb_exe", xtbExe},
            {"threads", 1}
        });
    }

    QString err;
    const QJsonObject obj = runWorkerJson(
        "batch_runner.py",
        {{"op", "batch_xtb"}, {"tasks", tasks}, {"max_workers", maxWorkers}},
        &err);
    if (obj.isEmpty() || !obj["ok"].toBool(false)) {
        res.error = obj.isEmpty() ? err : obj["error"].toString("Batch runner failed");
        return res;
    }

    res.ok = true;
    res.workers = obj["workers"].toInt(1);
    res.totalElapsedSeconds = obj["total_elapsed_s"].toDouble();
    for (const auto& v : obj["results"].toArray()) {
        const QJsonObject ro = v.toObject();
        BatchEnergyItem item;
        item.id = ro["id"].toString();
        item.ok = ro["ok"].toBool(false);
        if (!ro["energy_hartree"].isNull()) {
            item.energyHartree = ro["energy_hartree"].toDouble();
        }
        item.elapsedSeconds = ro["elapsed_s"].toDouble();
        item.error = ro["error"].toString();
        res.items.push_back(std::move(item));
    }
    return res;
}

bool ChemistryBridge::exportProjectArchive(const QString& dbPath, const QString& zipPath,
                                           const QString& projectName, QString* errorOut) {
    QString err;
    const QJsonObject obj = runWorkerJson(
        "mol_bridge.py",
        {{"op", "archive_export"}, {"db_path", dbPath}, {"zip_path", zipPath}, {"project_name", projectName}},
        &err);
    if (obj.isEmpty() || !obj["ok"].toBool(false)) {
        if (errorOut) *errorOut = obj.isEmpty() ? err : obj["error"].toString("Archive export failed");
        return false;
    }
    return true;
}

bool ChemistryBridge::importProjectArchive(const QString& zipPath, const QString& destDbPath,
                                           QString* errorOut) {
    QString err;
    const QJsonObject obj = runWorkerJson(
        "mol_bridge.py",
        {{"op", "archive_import"}, {"zip_path", zipPath}, {"dest_db_path", destDbPath}},
        &err);
    if (obj.isEmpty() || !obj["ok"].toBool(false)) {
        if (errorOut) *errorOut = obj.isEmpty() ? err : obj["error"].toString("Archive import failed");
        return false;
    }
    return true;
}

} // namespace rho::io
