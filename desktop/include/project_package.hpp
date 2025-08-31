#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct sqlite3;

namespace dronity {

struct SceneInfo {
    int64_t id;
    std::string name;
};

struct TrackInfo {
    int64_t id;
    std::string name;
    std::string type;
};

class ProjectPackage {
public:
    static ProjectPackage create(const std::filesystem::path& packagePath,
                                 const std::string& projectName);
    static ProjectPackage open(const std::filesystem::path& packagePath);

    ProjectPackage();
    ProjectPackage(ProjectPackage&& other) noexcept;
    ProjectPackage& operator=(ProjectPackage&& other) noexcept;
    ~ProjectPackage();

    const std::filesystem::path& rootPath() const { return m_rootPath; }
    const std::filesystem::path& dbPath() const { return m_dbPath; }

    // Basic operations
    int64_t addScene(const std::string& name);
    int64_t addTrack(int64_t sceneId, const std::string& name, const std::string& type);
    int64_t addKeyframe(int64_t trackId, int64_t tMs, double value, const std::string& interp);

    // Autosave & snapshots
    void autosave();
    std::filesystem::path createSnapshot(const std::string& label = "");

private:
    std::filesystem::path m_rootPath;
    std::filesystem::path m_dbPath;
    sqlite3* m_db;

    void close();
    void ensureDirs();
    void openDb();
    void runPragmas();
    void migrate();
    void execOrThrow(const char* sql);
    void beginTx();
    void commitTx();
    void rollbackTxNoThrow();
};

} // namespace dronity
