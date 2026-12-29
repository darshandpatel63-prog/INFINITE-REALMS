# INFINITE REALMS

Open-world sci-fi exploration & survival game built with a **native polyglot 3D stack (zero Godot)**:

- **C++20** custom 3D engine (`engine/`) — OpenGL 3.3 Core (desktop) & OpenGL ES 3.0 (Android)
- **GLSL** shaders (`shaders/`) — Rayleigh sky + drifting FBM clouds, multi-biome terrain (wet sand, dry sand, meadow, rock cliffs, snow peaks), animated wave water with Fresnel & sun glitter, Blinn-Phong + rim lighting, anti-aliased SDF analog joystick & HUD *(HLSL/DXC backend planned)*
- **Rust** (`core/`) — authoritative gameplay simulation, SplitMix64 RNG, atomic saves, movement state machine (`ir_move_step`), survival, combat, and space math (pure `std`, zero external crates)
- **C99** (`engine/c_bridge/`, `core/include/`) — stable C ABI boundary, radial analog joystick deadzone/curve math, and frame `dt` clamping
- **Kotlin** (`android/`) — native fullscreen Android host with multi-touch `GLSurfaceView` (ES 3.0) + JNI bridge (`arm64-v8a`)
- **C#** (`.NET 10`) (`tools/InfiniteRealms.Tools/`) — pure .NET JSON schema & cross-reference validator (zero Godot SDK)
- **Dart / Flutter** (`apps/dashboard/`) — companion dashboard app shell
- **Shell** (`scripts/run_tests.sh`) & **Python** stdlib (`tools/`) — build, shader embedding, PNG verification, and test automation

## Current Status

- Branch: `half-game` (Draft/Audit PR #2 — **do not merge**)
- Gate: **G1 (Native Polyglot Pivot)** — rebuilding playable Varuna-Minor scene with smooth draggable SDF analog joystick, rich sky/terrain/water/character visuals, and CI-verified screenshots + Android APK.
- **Owner reminder:** GitHub repository visibility is still `PUBLIC`. Switch to `PRIVATE` in GitHub Settings → Danger Zone when ready (per Master Plan Section 33).

## Quick Commands

```bash
# Run offline unit tests (Python, Rust, C99 ABI, C99 joystick bridge, C++20 terrain, C# tools)
./scripts/run_tests.sh

# Generate embedded GLSL shader header
python3 tools/embed_shaders.py --shader-dir shaders --output /tmp/embedded_shaders.hpp

# Validate game data JSONs
python3 tools/validate_data.py
```

See [docs/TOOLCHAIN.md](docs/TOOLCHAIN.md), [docs/DECISIONS.md](docs/DECISIONS.md), and [docs/PROGRESS.md](docs/PROGRESS.md) for architecture and honest verification status.