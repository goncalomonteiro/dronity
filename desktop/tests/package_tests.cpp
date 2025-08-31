#include "project_package.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace dronity;
namespace fs = std::filesystem;

int main() {
    fs::path tmp = fs::temp_directory_path() / "dronity_test_project.sceneproj";
    if (fs::exists(tmp)) {
        std::error_code ec; fs::remove_all(tmp, ec);
    }

    // Create project
    auto pkg = ProjectPackage::create(tmp, "Test Project");
    assert(fs::exists(pkg.rootPath() / "project.db"));
    assert(fs::exists(pkg.rootPath() / "assets"));

    // Basic add
    auto sceneId = pkg.addScene("Scene A");
    auto trackId = pkg.addTrack(sceneId, "Track 1", "curve");
    auto keyId = pkg.addKeyframe(trackId, 1000, 1.0, "linear");
    (void)keyId;

    // Autosave and snapshot
    pkg.autosave();
    assert(fs::exists(pkg.rootPath() / ".autosave" / "project.db"));
    auto snap = pkg.createSnapshot("after basic add");
    assert(fs::exists(snap / "project.db"));

    // Re-open
    auto pkg2 = ProjectPackage::open(tmp);
    assert(fs::exists(pkg2.rootPath() / "project.db"));

    std::cout << "Desktop package tests passed" << std::endl;
    return 0;
}
