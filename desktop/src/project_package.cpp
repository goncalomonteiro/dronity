#include "project_package.hpp"

#include <stdexcept>
#include <system_error>
#include <vector>

#include <sqlite3.h>

namespace fs = std::filesystem;

namespace dronity {

static const char* SCHEMA_V1 = R"SQL(
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS meta (
  key TEXT PRIMARY KEY,
  value TEXT
);

CREATE TABLE IF NOT EXISTS projects (
  id INTEGER PRIMARY KEY CHECK (id = 1),
  name TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS scenes (
  id INTEGER PRIMARY KEY,
  name TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS tracks (
  id INTEGER PRIMARY KEY,
  scene_id INTEGER NOT NULL REFERENCES scenes(id) ON DELETE CASCADE,
  name TEXT NOT NULL,
  type TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS keyframes (
  id INTEGER PRIMARY KEY,
  track_id INTEGER NOT NULL REFERENCES tracks(id) ON DELETE CASCADE,
  t_ms INTEGER NOT NULL,
  value REAL NOT NULL,
  interp TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS curves (
  id INTEGER PRIMARY KEY,
  track_id INTEGER NOT NULL REFERENCES tracks(id) ON DELETE CASCADE,
  data BLOB
);

CREATE TABLE IF NOT EXISTS assets (
  id INTEGER PRIMARY KEY,
  uri TEXT NOT NULL,
  kind TEXT NOT NULL,
  hash TEXT
);

CREATE TABLE IF NOT EXISTS revisions (
  id INTEGER PRIMARY KEY,
  ts INTEGER NOT NULL,
  label TEXT,
  payload BLOB
);

CREATE TABLE IF NOT EXISTS jobs (
  id INTEGER PRIMARY KEY,
  kind TEXT NOT NULL,
  status TEXT NOT NULL,
  params BLOB,
  result BLOB
);

CREATE TABLE IF NOT EXISTS events (
  id INTEGER PRIMARY KEY,
  ts INTEGER NOT NULL,
  level TEXT NOT NULL,
  message TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_tracks_scene_id ON tracks(scene_id);
CREATE INDEX IF NOT EXISTS idx_keyframes_track_id_t ON keyframes(track_id, t_ms);
)SQL";

ProjectPackage::ProjectPackage() : m_db(nullptr) {}

ProjectPackage::ProjectPackage(ProjectPackage&& other) noexcept {
    m_rootPath = std::move(other.m_rootPath);
    m_dbPath = std::move(other.m_dbPath);
    m_db = other.m_db;
    other.m_db = nullptr;
}

ProjectPackage& ProjectPackage::operator=(ProjectPackage&& other) noexcept {
    if (this != &other) {
        close();
        m_rootPath = std::move(other.m_rootPath);
        m_dbPath = std::move(other.m_dbPath);
        m_db = other.m_db;
        other.m_db = nullptr;
    }
    return *this;
}

ProjectPackage::~ProjectPackage() { close(); }

void ProjectPackage::close() {
    if (m_db) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
}

void ProjectPackage::ensureDirs() {
    fs::create_directories(m_rootPath / "assets");
    fs::create_directories(m_rootPath / "bakes");
    fs::create_directories(m_rootPath / "thumbs");
    fs::create_directories(m_rootPath / ".autosave");
    fs::create_directories(m_rootPath / ".snapshots");
}

void ProjectPackage::openDb() {
    if (sqlite3_open(m_dbPath.u8string().c_str(), &m_db) != SQLITE_OK) {
        throw std::runtime_error("Failed to open project.db");
    }
}

void ProjectPackage::runPragmas() {
    execOrThrow("PRAGMA journal_mode=WAL;");
    execOrThrow("PRAGMA synchronous=NORMAL;");
    execOrThrow("PRAGMA foreign_keys=ON;");
}

void ProjectPackage::migrate() {
    execOrThrow(SCHEMA_V1);
}

void ProjectPackage::execOrThrow(const char* sql) {
    char* err = nullptr;
    if (sqlite3_exec(m_db, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        std::string msg = err ? err : "unknown error";
        sqlite3_free(err);
        throw std::runtime_error("SQLite exec failed: " + msg);
    }
}

void ProjectPackage::beginTx() { execOrThrow("BEGIN IMMEDIATE"); }
void ProjectPackage::commitTx() { execOrThrow("COMMIT"); }
void ProjectPackage::rollbackTxNoThrow() {
    char* err = nullptr;
    sqlite3_exec(m_db, "ROLLBACK", nullptr, nullptr, &err);
    if (err) sqlite3_free(err);
}

ProjectPackage ProjectPackage::create(const fs::path& packagePath, const std::string& projectName) {
    ProjectPackage pkg;
    pkg.m_rootPath = packagePath;
    pkg.m_dbPath = packagePath / "project.db";
    pkg.ensureDirs();
    pkg.openDb();
    pkg.runPragmas();
    pkg.migrate();

    pkg.beginTx();
    try {
        sqlite3_stmt* stmt = nullptr;
        const char* sql = "INSERT OR REPLACE INTO projects(id, name) VALUES (1, ?1)";
        if (sqlite3_prepare_v2(pkg.m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            throw std::runtime_error("prepare failed");
        }
        sqlite3_bind_text(stmt, 1, projectName.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            sqlite3_finalize(stmt);
            throw std::runtime_error("insert failed");
        }
        sqlite3_finalize(stmt);
        pkg.commitTx();
    } catch (...) {
        pkg.rollbackTxNoThrow();
        throw;
    }

    return pkg;
}

ProjectPackage ProjectPackage::open(const fs::path& packagePath) {
    ProjectPackage pkg;
    pkg.m_rootPath = packagePath;
    pkg.m_dbPath = packagePath / "project.db";
    pkg.openDb();
    pkg.runPragmas();
    pkg.migrate();
    return pkg;
}

int64_t ProjectPackage::addScene(const std::string& name) {
    beginTx();
    try {
        sqlite3_stmt* stmt = nullptr;
        const char* sql = "INSERT INTO scenes(name) VALUES (?1)";
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            throw std::runtime_error("prepare failed");
        }
        sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            sqlite3_finalize(stmt);
            throw std::runtime_error("insert failed");
        }
        sqlite3_finalize(stmt);
        int64_t id = sqlite3_last_insert_rowid(m_db);
        commitTx();
        return id;
    } catch (...) {
        rollbackTxNoThrow();
        throw;
    }
}

int64_t ProjectPackage::addTrack(int64_t sceneId, const std::string& name, const std::string& type) {
    beginTx();
    try {
        sqlite3_stmt* stmt = nullptr;
        const char* sql = "INSERT INTO tracks(scene_id, name, type) VALUES (?1, ?2, ?3)";
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            throw std::runtime_error("prepare failed");
        }
        sqlite3_bind_int64(stmt, 1, sceneId);
        sqlite3_bind_text(stmt, 2, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, type.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            sqlite3_finalize(stmt);
            throw std::runtime_error("insert failed");
        }
        sqlite3_finalize(stmt);
        int64_t id = sqlite3_last_insert_rowid(m_db);
        commitTx();
        return id;
    } catch (...) {
        rollbackTxNoThrow();
        throw;
    }
}

int64_t ProjectPackage::addKeyframe(int64_t trackId, int64_t tMs, double value, const std::string& interp) {
    beginTx();
    try {
        sqlite3_stmt* stmt = nullptr;
        const char* sql =
            "INSERT INTO keyframes(track_id, t_ms, value, interp) VALUES (?1, ?2, ?3, ?4)";
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            throw std::runtime_error("prepare failed");
        }
        sqlite3_bind_int64(stmt, 1, trackId);
        sqlite3_bind_int64(stmt, 2, tMs);
        sqlite3_bind_double(stmt, 3, value);
        sqlite3_bind_text(stmt, 4, interp.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            sqlite3_finalize(stmt);
            throw std::runtime_error("insert failed");
        }
        sqlite3_finalize(stmt);
        int64_t id = sqlite3_last_insert_rowid(m_db);
        commitTx();
        return id;
    } catch (...) {
        rollbackTxNoThrow();
        throw;
    }
}

void ProjectPackage::autosave() {
    // Simple WAL checkpoint and copy the DB to .autosave/project.db
    execOrThrow("PRAGMA wal_checkpoint(FULL)");
    fs::path dst = m_rootPath / ".autosave" / "project.db";
    fs::create_directories(dst.parent_path());
    sqlite3* backupDb = nullptr;
    if (sqlite3_open(dst.u8string().c_str(), &backupDb) != SQLITE_OK) {
        throw std::runtime_error("autosave open failed");
    }
    sqlite3_backup* backup = sqlite3_backup_init(backupDb, "main", m_db, "main");
    if (!backup) {
        sqlite3_close(backupDb);
        throw std::runtime_error("backup init failed");
    }
    sqlite3_backup_step(backup, -1);
    sqlite3_backup_finish(backup);
    sqlite3_close(backupDb);
}

fs::path ProjectPackage::createSnapshot(const std::string& label) {
    // Create timestamped snapshot directory and copy DB
    auto now = std::chrono::system_clock::now();
    auto secs = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    fs::path dir = m_rootPath / ".snapshots" / (std::to_string(secs));
    fs::create_directories(dir);
    fs::path dst = dir / "project.db";

    sqlite3* backupDb = nullptr;
    if (sqlite3_open(dst.u8string().c_str(), &backupDb) != SQLITE_OK) {
        throw std::runtime_error("snapshot open failed");
    }
    sqlite3_backup* backup = sqlite3_backup_init(backupDb, "main", m_db, "main");
    if (!backup) {
        sqlite3_close(backupDb);
        throw std::runtime_error("backup init failed");
    }
    sqlite3_backup_step(backup, -1);
    sqlite3_backup_finish(backup);
    sqlite3_close(backupDb);

    // record revision
    beginTx();
    try {
        sqlite3_stmt* stmt = nullptr;
        const char* sql = "INSERT INTO revisions(ts, label) VALUES (?1, ?2)";
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            throw std::runtime_error("prepare failed");
        }
        sqlite3_bind_int64(stmt, 1, secs);
        sqlite3_bind_text(stmt, 2, label.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        commitTx();
    } catch (...) {
        rollbackTxNoThrow();
    }

    return dir;
}

} // namespace dronity
