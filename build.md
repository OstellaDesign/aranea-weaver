# Build Aranea Weaver on Windows

Use x64 Visual Studio Developer PowerShell with MSVC, the Windows SDK, CMake 3.24 or newer, and Ninja. Extract `aranea-dependency-source.zip` and follow its README to build the reviewed Qt 6.12.1 static SDK.

From this repository, set `$qt` to the installed SDK folder and run the following commands.

```powershell
$qt = 'C:/path/to/static-qt-sdk'
$stb = (Resolve-Path -LiteralPath 'third_party/stb').Path
cmake -S sources/FERRUM/COMPLETE/aranea -B build/onefile -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded `
  -DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF `
  -DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF `
  "-DCMAKE_PREFIX_PATH=$qt" `
  "-DQt6_DIR=$qt/lib/cmake/Qt6" `
  "-DARMISTICE_STB_INCLUDE_DIR=$stb" `
  -DARANEA_STATIC=ON `
  -DARMISTICE_PORTABLE_DEFAULT=ON `
  -DARMISTICE_CORE_RESOURCE_PROFILE=EXTERNAL `
  -DARMISTICE_CANONICAL_PATH_FALLBACK=OFF `
  -DARMISTICE_PUBLISH_ARTIFACTS=OFF `
  -DARMISTICE_PUBLIC_BUILD_PATHS=ON `
  -DARMISTICE_MIND=OFF `
  -DARMISTICE_DIFFUSION=OFF `
  -DBUILD_TESTING=ON
cmake --build build/onefile
ctest --test-dir build/onefile --output-on-failure --no-tests=error
```

The release profile produces `build/onefile/aranea.exe`. Its portable settings, logs, and exports live in the `data` folder next to the executable. The canvas and PNG export share the Qt Widgets raster renderer.

The geometry test builds each web family and checks its output for completion, valid coordinates, and bounds. For an interactive check on Windows, open Studio, build a seeded web, and decode an exported PNG. Repeat with display scaling enabled to check the export's pixel dimensions.

## Windows CI checks

GitHub Actions builds with x64 MSVC and the shared Qt 6.8.3 SDK with Qt SVG
and Qt Image Formats, then runs every registered CTest test. The static
Qt 6.12.1 procedure above covers the one-file release profile.

To match CI locally, point `$qt` at the shared SDK, use `build/ci` throughout,
set `-DARANEA_STATIC=OFF` and omit `-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`.
Add `$qt/bin` to `PATH` before running `ctest`.

## Desktop fonts and testing

The executable includes Inter, Cinzel Bold and JetBrains Mono Regular. Their SIL Open Font License notices are in [the font directory](sources/FERRUM/CORE/resources/fonts). The Windows icon is embedded in the executable. Keep `ARMISTICE_QA_HOOKS=OFF` for distribution. Local developers can enable it for automated captures and interaction tests.
