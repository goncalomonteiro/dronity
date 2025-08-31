# Desktop

Placeholder app until Qt shell is integrated.

## Build

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/desktop
```

## Project Package (.sceneproj)
- Structure: `project.db`, `assets/`, `bakes/`, `thumbs/`, hidden `.autosave/`, `.snapshots/`
- SQLite WAL mode, all writes via short transactions

### Create/Open/Save
```cpp
#include "project_package.hpp"
using namespace dronity;

auto pkg = ProjectPackage::create("MyShow.sceneproj", "My Show");
auto sceneId = pkg.addScene("Intro");
auto trackId = pkg.addTrack(sceneId, "Drone1.X", "curve");
pkg.addKeyframe(trackId, 0, 0.0, "linear");

pkg.autosave();
auto snap = pkg.createSnapshot("milestone");

auto reopened = ProjectPackage::open("MyShow.sceneproj");
```

### Tests
```
ctest --test-dir build --output-on-failure
```
