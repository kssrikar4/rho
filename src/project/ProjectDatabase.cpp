#include "project/ProjectDatabase.h"
#include "core/MolecularProperties.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <sqlite3.h>

namespace rho::project {

namespace {

class StmtGuard {
public:
    StmtGuard() = default;
    ~StmtGuard() {
        if (stmt) sqlite3_finalize(stmt);
    }
    StmtGuard(const StmtGuard&) = delete;
    StmtGuard& operator=(const StmtGuard&) = delete;
    sqlite3_stmt* stmt = nullptr;
};

QString utcNowIso() {
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
}

QByteArray serializeAtoms(const Molecule& mol) {
    QJsonArray arr;
    for (const auto& a : mol.atoms()) {
        QJsonObject obj;
        obj["id"] = static_cast<qint64>(a.id);
        obj["z"] = a.atomicNumber;
        obj["x"] = a.position.x;
        obj["y"] = a.position.y;
        obj["z_coord"] = a.position.z;
        obj["formal_charge"] = a.formalCharge;
        obj["isotope"] = a.isotopeMassNumber;
        obj["fragment_id"] = a.fragmentId;
        obj["label"] = a.label;
        obj["frozen"] = a.frozen;
        arr.append(obj);
    }
    return QJsonDocument(arr).toJson(QJsonDocument::Compact);
}

QByteArray serializeBonds(const Molecule& mol) {
    QJsonArray arr;
    for (const auto& b : mol.bonds()) {
        QJsonObject obj;
        obj["id"] = static_cast<qint64>(b.id);
        obj["a"] = static_cast<qint64>(b.atomA);
        obj["b"] = static_cast<qint64>(b.atomB);
        obj["order"] = b.order;
        arr.append(obj);
    }
    return QJsonDocument(arr).toJson(QJsonDocument::Compact);
}

bool deserializeMolecule(const QByteArray& atomsBytes, const QByteArray& bondsBytes, Molecule& mol) {
    const QJsonDocument atomsDoc = QJsonDocument::fromJson(atomsBytes);
    const QJsonDocument bondsDoc = QJsonDocument::fromJson(bondsBytes);
    if (!atomsDoc.isArray() || !bondsDoc.isArray()) {
        return false;
    }

    for (const auto& val : atomsDoc.array()) {
        const QJsonObject obj = val.toObject();
        Atom atom;
        atom.id = static_cast<AtomId>(obj["id"].toInteger());
        atom.atomicNumber = obj["z"].toInt(6);
        atom.position = {
            obj["x"].toDouble(),
            obj["y"].toDouble(),
            obj["z_coord"].toDouble()
        };
        atom.formalCharge = obj["formal_charge"].toInt(0);
        atom.isotopeMassNumber = obj["isotope"].toInt(0);
        atom.fragmentId = obj["fragment_id"].toInt(1);
        atom.label = obj["label"].toString();
        atom.frozen = obj["frozen"].toBool(false);
        mol.insertAtomWithId(atom);
    }

    for (const auto& val : bondsDoc.array()) {
        const QJsonObject obj = val.toObject();
        Bond bond;
        bond.id = static_cast<BondId>(obj["id"].toInteger());
        bond.atomA = static_cast<AtomId>(obj["a"].toInteger());
        bond.atomB = static_cast<AtomId>(obj["b"].toInteger());
        bond.order = obj["order"].toInt(1);
        mol.insertBondWithId(bond);
    }
    return true;
}

} // namespace

ProjectDatabase::~ProjectDatabase() {
    close();
}

bool ProjectDatabase::createOrOpen(const QString& filePath, const QString& projectName,
                                   QString* errorOut) {
    close();
    const QByteArray utf8Path = filePath.toUtf8();
    if (sqlite3_open(utf8Path.constData(), &m_db) != SQLITE_OK) {
        if (errorOut) {
            *errorOut = m_db ? QString::fromUtf8(sqlite3_errmsg(m_db))
                             : QString("Failed to open SQLite database");
        }
        close();
        return false;
    }
    m_filePath = filePath;

    if (!execSql("PRAGMA foreign_keys = ON;", errorOut)) {
        close();
        return false;
    }
    if (!initSchema(projectName, errorOut)) {
        close();
        return false;
    }
    return true;
}

void ProjectDatabase::close() {
    if (m_db) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
    m_filePath.clear();
}

bool ProjectDatabase::execSql(const char* sql, QString* errorOut) const {
    char* errMsg = nullptr;
    const int rc = sqlite3_exec(m_db, sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        if (errorOut) {
            *errorOut = errMsg ? QString::fromUtf8(errMsg) : QString("SQLite error %1").arg(rc);
        }
        if (errMsg) sqlite3_free(errMsg);
        return false;
    }
    return true;
}

bool ProjectDatabase::initSchema(const QString& projectName, QString* errorOut) {
    const char* ddl = R"SQL(
        CREATE TABLE IF NOT EXISTS project_meta (
            key TEXT PRIMARY KEY,
            value TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS molecules (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            formula TEXT NOT NULL,
            atom_count INTEGER NOT NULL,
            charge INTEGER NOT NULL,
            multiplicity INTEGER NOT NULL,
            comment TEXT,
            atoms_json TEXT NOT NULL,
            bonds_json TEXT NOT NULL,
            created_utc TEXT NOT NULL,
            updated_utc TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS calculations (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            molecule_id INTEGER NOT NULL REFERENCES molecules(id) ON DELETE CASCADE,
            engine TEXT NOT NULL,
            engine_version TEXT,
            calc_type TEXT NOT NULL,
            method TEXT NOT NULL,
            basis_set TEXT,
            charge INTEGER NOT NULL,
            multiplicity INTEGER NOT NULL,
            status TEXT NOT NULL,
            input_text TEXT,
            output_text TEXT,
            energy_hartree REAL,
            error_message TEXT,
            created_utc TEXT NOT NULL,
            updated_utc TEXT NOT NULL
        );
    )SQL";
    if (!execSql(ddl, errorOut)) {
        return false;
    }

    auto insertMetaIfMissing = [this, errorOut](const char* key, const QString& val) -> bool {
        StmtGuard guard;
        const char* sql = "INSERT OR IGNORE INTO project_meta (key, value) VALUES (?1, ?2);";
        if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
            if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
            return false;
        }
        sqlite3_bind_text(guard.stmt, 1, key, -1, SQLITE_STATIC);
        const QByteArray valUtf8 = val.toUtf8();
        sqlite3_bind_text(guard.stmt, 2, valUtf8.constData(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(guard.stmt) != SQLITE_DONE) {
            if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
            return false;
        }
        return true;
    };

    return insertMetaIfMissing("schema_version", "1") &&
           insertMetaIfMissing("project_name", projectName) &&
           insertMetaIfMissing("created_utc", utcNowIso());
}

QString ProjectDatabase::projectName() const {
    if (!m_db) return {};
    StmtGuard guard;
    const char* sql = "SELECT value FROM project_meta WHERE key = 'project_name';";
    if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
        return {};
    }
    if (sqlite3_step(guard.stmt) == SQLITE_ROW) {
        const unsigned char* txt = sqlite3_column_text(guard.stmt, 0);
        return txt ? QString::fromUtf8(reinterpret_cast<const char*>(txt)) : QString{};
    }
    return {};
}

int64_t ProjectDatabase::saveMolecule(const Molecule& mol, int64_t existingId, QString* errorOut) {
    if (!m_db) {
        if (errorOut) *errorOut = "Database is not open";
        return 0;
    }

    const QByteArray nameUtf8 = mol.name().toUtf8();
    const QByteArray formulaUtf8 = MolecularProperties::hillFormula(mol).toUtf8();
    const int atomCount = static_cast<int>(mol.atoms().size());
    const QByteArray commentUtf8 = mol.comment().toUtf8();
    const QByteArray atomsJson = serializeAtoms(mol);
    const QByteArray bondsJson = serializeBonds(mol);
    const QByteArray nowUtf8 = utcNowIso().toUtf8();

    StmtGuard guard;
    if (existingId > 0) {
        const char* sql = R"SQL(
            UPDATE molecules
            SET name = ?1, formula = ?2, atom_count = ?3, charge = ?4, multiplicity = ?5,
                comment = ?6, atoms_json = ?7, bonds_json = ?8, updated_utc = ?9
            WHERE id = ?10;
        )SQL";
        if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
            if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
            return 0;
        }
        sqlite3_bind_text(guard.stmt, 1, nameUtf8.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(guard.stmt, 2, formulaUtf8.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(guard.stmt, 3, atomCount);
        sqlite3_bind_int(guard.stmt, 4, mol.charge());
        sqlite3_bind_int(guard.stmt, 5, mol.multiplicity());
        sqlite3_bind_text(guard.stmt, 6, commentUtf8.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(guard.stmt, 7, atomsJson.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(guard.stmt, 8, bondsJson.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(guard.stmt, 9, nowUtf8.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(guard.stmt, 10, existingId);
        if (sqlite3_step(guard.stmt) != SQLITE_DONE) {
            if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
            return 0;
        }
        return existingId;
    }

    const char* sql = R"SQL(
        INSERT INTO molecules
            (name, formula, atom_count, charge, multiplicity, comment, atoms_json, bonds_json, created_utc, updated_utc)
        VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10);
    )SQL";
    if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return 0;
    }
    sqlite3_bind_text(guard.stmt, 1, nameUtf8.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(guard.stmt, 2, formulaUtf8.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(guard.stmt, 3, atomCount);
    sqlite3_bind_int(guard.stmt, 4, mol.charge());
    sqlite3_bind_int(guard.stmt, 5, mol.multiplicity());
    sqlite3_bind_text(guard.stmt, 6, commentUtf8.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(guard.stmt, 7, atomsJson.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(guard.stmt, 8, bondsJson.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(guard.stmt, 9, nowUtf8.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(guard.stmt, 10, nowUtf8.constData(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(guard.stmt) != SQLITE_DONE) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return 0;
    }
    return sqlite3_last_insert_rowid(m_db);
}

std::optional<Molecule> ProjectDatabase::loadMolecule(int64_t id, QString* errorOut) const {
    if (!m_db) {
        if (errorOut) *errorOut = "Database is not open";
        return std::nullopt;
    }

    StmtGuard guard;
    const char* sql = R"SQL(
        SELECT name, charge, multiplicity, comment, atoms_json, bonds_json
        FROM molecules WHERE id = ?1;
    )SQL";
    if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return std::nullopt;
    }
    sqlite3_bind_int64(guard.stmt, 1, id);

    const int rc = sqlite3_step(guard.stmt);
    if (rc != SQLITE_ROW) {
        if (errorOut && rc != SQLITE_DONE) {
            *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        }
        return std::nullopt;
    }

    auto colStr = [&](int col) -> QString {
        const unsigned char* txt = sqlite3_column_text(guard.stmt, col);
        return txt ? QString::fromUtf8(reinterpret_cast<const char*>(txt)) : QString{};
    };
    auto colBytes = [&](int col) -> QByteArray {
        const char* txt = reinterpret_cast<const char*>(sqlite3_column_text(guard.stmt, col));
        return txt ? QByteArray(txt) : QByteArray{};
    };

    Molecule mol(colStr(0));
    mol.setCharge(sqlite3_column_int(guard.stmt, 1));
    mol.setMultiplicity(sqlite3_column_int(guard.stmt, 2));
    mol.setComment(colStr(3));

    if (!deserializeMolecule(colBytes(4), colBytes(5), mol)) {
        if (errorOut) *errorOut = "Corrupted molecule JSON in project database";
        return std::nullopt;
    }
    return mol;
}

std::vector<MoleculeSummary> ProjectDatabase::listMolecules(QString* errorOut) const {
    std::vector<MoleculeSummary> out;
    if (!m_db) return out;

    StmtGuard guard;
    const char* sql = R"SQL(
        SELECT id, name, formula, atom_count, charge, multiplicity, updated_utc
        FROM molecules ORDER BY id ASC;
    )SQL";
    if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return out;
    }

    while (sqlite3_step(guard.stmt) == SQLITE_ROW) {
        MoleculeSummary s;
        s.id = sqlite3_column_int64(guard.stmt, 0);
        auto colStr = [&](int col) -> QString {
            const unsigned char* txt = sqlite3_column_text(guard.stmt, col);
            return txt ? QString::fromUtf8(reinterpret_cast<const char*>(txt)) : QString{};
        };
        s.name = colStr(1);
        s.formula = colStr(2);
        s.atomCount = sqlite3_column_int(guard.stmt, 3);
        s.charge = sqlite3_column_int(guard.stmt, 4);
        s.multiplicity = sqlite3_column_int(guard.stmt, 5);
        s.updatedUtc = colStr(6);
        out.push_back(std::move(s));
    }
    return out;
}

bool ProjectDatabase::deleteMolecule(int64_t id, QString* errorOut) {
    if (!m_db) return false;
    StmtGuard guard;
    const char* sql = "DELETE FROM molecules WHERE id = ?1;";
    if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return false;
    }
    sqlite3_bind_int64(guard.stmt, 1, id);
    if (sqlite3_step(guard.stmt) != SQLITE_DONE) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return false;
    }
    return true;
}

std::vector<CalculationRecord> ProjectDatabase::listCalculations(int64_t moleculeId,
                                                                 QString* errorOut) const {
    std::vector<CalculationRecord> out;
    if (!m_db) return out;

    StmtGuard guard;
    const char* sqlAll = R"SQL(
        SELECT id, molecule_id, engine, engine_version, calc_type, method, basis_set,
               charge, multiplicity, status, energy_hartree, created_utc
        FROM calculations ORDER BY id DESC;
    )SQL";
    const char* sqlByMol = R"SQL(
        SELECT id, molecule_id, engine, engine_version, calc_type, method, basis_set,
               charge, multiplicity, status, energy_hartree, created_utc
        FROM calculations WHERE molecule_id = ?1 ORDER BY id DESC;
    )SQL";

    const char* sql = moleculeId > 0 ? sqlByMol : sqlAll;
    if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return out;
    }
    if (moleculeId > 0) {
        sqlite3_bind_int64(guard.stmt, 1, moleculeId);
    }

    while (sqlite3_step(guard.stmt) == SQLITE_ROW) {
        CalculationRecord r;
        auto colStr = [&](int col) -> QString {
            const unsigned char* txt = sqlite3_column_text(guard.stmt, col);
            return txt ? QString::fromUtf8(reinterpret_cast<const char*>(txt)) : QString{};
        };
        r.id = sqlite3_column_int64(guard.stmt, 0);
        r.moleculeId = sqlite3_column_int64(guard.stmt, 1);
        r.engine = colStr(2);
        r.engineVersion = colStr(3);
        r.calcType = colStr(4);
        r.method = colStr(5);
        r.basisSet = colStr(6);
        r.charge = sqlite3_column_int(guard.stmt, 7);
        r.multiplicity = sqlite3_column_int(guard.stmt, 8);
        r.status = colStr(9);
        if (sqlite3_column_type(guard.stmt, 10) != SQLITE_NULL) {
            r.energyHartree = sqlite3_column_double(guard.stmt, 10);
        }
        r.createdUtc = colStr(11);
        out.push_back(std::move(r));
    }
    return out;
}

int64_t ProjectDatabase::saveCalculation(int64_t moleculeId, const QString& engine,
                                         const QString& engineVersion, const QString& calcType,
                                         const QString& method, const QString& basisSet,
                                         int charge, int multiplicity, const QString& status,
                                         const QString& inputText, const QString& outputText,
                                         std::optional<double> energyHartree,
                                         const QString& errorMessage, QString* errorOut) {
    if (!m_db) {
        if (errorOut) *errorOut = "Database is not open";
        return 0;
    }

    StmtGuard guard;
    const char* sql = R"SQL(
        INSERT INTO calculations
            (molecule_id, engine, engine_version, calc_type, method, basis_set,
             charge, multiplicity, status, input_text, output_text, energy_hartree,
             error_message, created_utc, updated_utc)
        VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12, ?13, ?14, ?15);
    )SQL";
    if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return 0;
    }

    auto bindStr = [&](int idx, const QString& s) {
        const QByteArray b = s.toUtf8();
        sqlite3_bind_text(guard.stmt, idx, b.constData(), -1, SQLITE_TRANSIENT);
    };

    const QString now = utcNowIso();
    sqlite3_bind_int64(guard.stmt, 1, moleculeId);
    bindStr(2, engine);
    bindStr(3, engineVersion);
    bindStr(4, calcType);
    bindStr(5, method);
    bindStr(6, basisSet);
    sqlite3_bind_int(guard.stmt, 7, charge);
    sqlite3_bind_int(guard.stmt, 8, multiplicity);
    bindStr(9, status);
    bindStr(10, inputText);
    bindStr(11, outputText);
    if (energyHartree.has_value()) {
        sqlite3_bind_double(guard.stmt, 12, *energyHartree);
    } else {
        sqlite3_bind_null(guard.stmt, 12);
    }
    bindStr(13, errorMessage);
    bindStr(14, now);
    bindStr(15, now);

    if (sqlite3_step(guard.stmt) != SQLITE_DONE) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return 0;
    }
    return sqlite3_last_insert_rowid(m_db);
}

std::optional<CalculationDetail> ProjectDatabase::loadCalculation(int64_t calcId,
                                                                  QString* errorOut) const {
    if (!m_db) {
        if (errorOut) *errorOut = "Database is not open";
        return std::nullopt;
    }

    StmtGuard guard;
    const char* sql = R"SQL(
        SELECT id, molecule_id, engine, engine_version, calc_type, method, basis_set,
               charge, multiplicity, status, energy_hartree, created_utc,
               input_text, output_text, error_message
        FROM calculations WHERE id = ?1;
    )SQL";
    if (sqlite3_prepare_v2(m_db, sql, -1, &guard.stmt, nullptr) != SQLITE_OK) {
        if (errorOut) *errorOut = QString::fromUtf8(sqlite3_errmsg(m_db));
        return std::nullopt;
    }
    sqlite3_bind_int64(guard.stmt, 1, calcId);

    if (sqlite3_step(guard.stmt) != SQLITE_ROW) {
        return std::nullopt;
    }

    auto colStr = [&](int col) -> QString {
        const unsigned char* txt = sqlite3_column_text(guard.stmt, col);
        return txt ? QString::fromUtf8(reinterpret_cast<const char*>(txt)) : QString{};
    };

    CalculationDetail d;
    d.summary.id = sqlite3_column_int64(guard.stmt, 0);
    d.summary.moleculeId = sqlite3_column_int64(guard.stmt, 1);
    d.summary.engine = colStr(2);
    d.summary.engineVersion = colStr(3);
    d.summary.calcType = colStr(4);
    d.summary.method = colStr(5);
    d.summary.basisSet = colStr(6);
    d.summary.charge = sqlite3_column_int(guard.stmt, 7);
    d.summary.multiplicity = sqlite3_column_int(guard.stmt, 8);
    d.summary.status = colStr(9);
    if (sqlite3_column_type(guard.stmt, 10) != SQLITE_NULL) {
        d.summary.energyHartree = sqlite3_column_double(guard.stmt, 10);
    }
    d.summary.createdUtc = colStr(11);
    d.inputText = colStr(12);
    d.outputText = colStr(13);
    d.errorMessage = colStr(14);
    return d;
}

} // namespace rho::project
