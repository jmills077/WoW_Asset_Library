# WoWAssetLibrary — Regression baseline

## W0.1 — Git and build baseline

Verification reported 2026-12-07. Build and test validation complete; M0 tag and documentation commit pending.

| Item | Value |
|---|---|
| Branch | `feature/refactor` |
| Baseline commit | `661e6c6038ea26c92a0cf36d54fbe15d851137cd` |
| Commit message | added 4cc logic to blp files |
| Working tree | Clean at initial Git verification |
| Remote | Up to date with origin/feature/refactor at initial verification |
| M0 tag | `pre-architecture-refactor` (pending) |
| Project | WoWAssetLibrary 0.1.0 |
| Platform | Windows x64 |
| Language | C++20, extensions disabled |
| Compiler | MSVC 19.51.36260.0 (Debug CMake compiler record) |
| CMake | 4.4.4 |
| Ninja | 1.13.2 |
| GoogleTest | v1.17.0 |
| nlohmann/json | v3.11.3 |

### Build reproduction

Run from the repository root in an initialized x64 MSVC environment, using fresh baseline directories:

```cmd
cmake --preset x64-debug -B out/baseline/x64-debug
cmake --build out/baseline/x64-debug --parallel
ctest --test-dir out/baseline/x64-debug --output-on-failure
cmake --preset x64-release -B out/baseline/x64-release
cmake --build out/baseline/x64-release --parallel
ctest --test-dir out/baseline/x64-release --output-on-failure
```

| Configuration | Build | Passed | Failed |
|---|---|---:|---:|
| Debug | Successful | 1649 | 0 |
| Release | Successful | 1649 | 0 |

Results are user-reported local executions, not independently executed by the assistant. Compiler warnings were not recorded. Release compiler version was not separately captured. Root, test and inspector CMake files, presets and ignore rules were reviewed; production src/CMakeLists.txt was not supplied. F-001 registration was inspected; F-001 and F-018 inclusion was locally confirmed by the user. No production changes were made during this checkpoint.

## W0.2 — Reference outputs (pending)

Reference models: DesolaceRock01 (opaque) and SwampSorrowCanopyTree02 (four material assignments, three unique textures, opaque/masked). Previously visually validated in Blender; reproducible baseline capture pending.

Record native input identities/checksums, geometry counts and attributes, bounds, sections, batch state/shaders/bindings/order, texture identities/encoding/dimensions/mips/decoded pixel checksums, OBJ/MTL/TGA output evidence and Blender appearance. Keep native inputs outside version control. Do not invent missing measurements.

## W0.3 — Real-asset integration tests (pending)

Record configuration, resource requirements, test cases, comparison policy and results. Explicitly enabled tests must fail clearly when required assets are missing.

## W0.4 — Performance baseline (pending)

Record build configuration, hardware, workloads, measurement procedure, execution times and memory observations. Keep benchmarks separate from correctness tests; no timing thresholds in regression tests.

## M1 — Regression ready (pending)

Both reference models must be reproducibly validated before production refactoring begins. Suggested tag: `refactor-regression-ready`.
