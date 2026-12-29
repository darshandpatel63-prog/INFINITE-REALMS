# INFINITE REALMS — Native Polyglot Toolchain

> **No Godot:** Godot engine, SDK, `godot-cpp`, templates, and `.gdshader`/`.tscn`/`.csproj` Godot artifacts have been completely removed per owner override (`D-008`).

| Language / Layer | Directory | Role | Local / CI Toolchain |
|---|---|---|---|
| **Rust** (pure `std`, zero crates) | `core/` | Authoritative rules, RNG, saves, movement (`ir_move_step`), survival, combat, space | `rustc`/`cargo` (host + `aarch64-linux-android` + `x86_64-pc-windows-gnu`) |
| **C99** | `engine/c_bridge/`, `core/include/`, `tests/c_abi/` | Stable C ABI boundary, radial analog joystick math, delta-time clamping | `gcc`/`clang` C99 (`-Wall -Wextra`) |
| **C++20** | `engine/` | Custom 3D renderer, articulated explorer, terrain/water/sky, SDF HUD, multi-touch | CMake >= 3.22, SDL2 + OpenGL 3.3 Core (desktop CI), Android NDK OpenGL ES 3.0 |
| **GLSL** (ES 3.0 / GL 3.3 Core) | `shaders/` | Sky + FBM clouds, multi-biome terrain, animated waves, Blinn-Phong + rim, SDF HUD | Embedded at build time by `tools/embed_shaders.py`; HLSL/DXC backend planned |
| **Kotlin** | `android/` | Native Android fullscreen `GLSurfaceView` (ES 3.0) + multi-touch JNI bridge | Gradle 8.x, AGP 8.7.3, Kotlin 2.0.21, NDK `arm64-v8a` |
| **C#** (`.NET 10`) | `tools/InfiniteRealms.Tools/` | Standalone JSON data cross-reference validator (zero Godot SDK) | .NET 10 SDK (`System.Text.Json`) |
| **Dart / Flutter** | `apps/dashboard/` | Companion dashboard app shell | Flutter 3.x / Dart 3.x |
| **Shell** | `scripts/run_tests.sh` | Repeatable local/CI test orchestration | Bash |
| **Python** (stdlib only) | `tools/` | `validate_data.py`, `embed_shaders.py`, `ppm_to_png.py`, `check_screenshot.py` | Python 3.12 |

## Running Locally (Offline)

```bash
./scripts/run_tests.sh
```

## CI Verification (`.github/workflows/ci.yml`)

- `repo-hygiene`: secret scan + **zero-Godot enforcement check** + JSON data validation + shader embed dry-run
- `rust-core`: `cargo fmt --check`, `cargo test`, C99 ABI test, Android `arm64-v8a` & Windows `x86_64` cross-compiles
- `c-cpp-tests`: standalone C99 joystick/dt bridge test + C++20 terrain math test
- `dotnet-tools`: pure `.NET 10` C# JSON validator
- `flutter-dashboard`: Flutter analyze & widget tests
- `native-engine-screenshots`: builds `ir_engine_desktop` (SDL2 + Mesa `llvmpipe` + `xvfb-run`), runs `--autotest=g1`, converts 5 PPMs → PNGs, validates every PNG via `tools/check_screenshot.py`, uploads `ci-screenshots`
- `android-native-apk`: stages Rust `libinfinite_realms_core.so` into `android/app/src/main/jniLibs/arm64-v8a/`, builds native Kotlin/NDK debug APK (`libir_engine.so` + `libinfinite_realms_core.so`, **zero `libgodot`**), verifies signature with `apksigner`, uploads `infinite-realms-android-debug-apk`
