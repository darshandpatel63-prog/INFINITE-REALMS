# INFINITE REALMS — Progress Ledger

> **Governing rules:** `docs/AI_WORK_INSTRUCTIONS/AUDIT_AND_NEXT.md` (PR #2 audit evidence rule) + Owner Override `D-008` (remove Godot completely, build native polyglot 3D game).
>
> **PR #2 status:** Open on branch `half-game` (**do not merge**). Tags `phase-1-done` through `phase-5-done` remain deleted. Only `phase-0-done` exists.

## Current Gate: G1 (Native Polyglot Pivot — Zero Godot)

| Component | Language | Status | Notes |
|---|---|---|---|
| `core/` (rules, RNG, save v2, movement, survival, combat, space) | Rust (`std`) | VERIFIED (offline + CI) | 26 unit tests + C99 ABI test + Android/Windows cross-compiles |
| `engine/c_bridge/` (analog joystick deadzone/curve + `dt` clamp) | C99 | BUILDING (CI pending) | Standalone `ir_joystick_test` |
| `engine/terrain/` (procedural terrain math) | C++20 | BUILDING (CI pending) | Standalone `ir_terrain_test` |
| `engine/` (custom 3D renderer, articulated explorer, SDF joystick/HUD) | C++20 + GLSL | BUILDING (CI pending) | OpenGL 3.3 Core (desktop CI) + OpenGL ES 3.0 (Android) |
| `shaders/` (`sky`, `terrain`, `water`, `lit`, `hud`) | GLSL (HLSL planned) | BUILDING (CI pending) | Guarded `pow()` bases for Adreno/Mali GLES 3.0 |
| `android/` (fullscreen `GLSurfaceView` ES 3.0 + multi-touch JNI) | Kotlin + NDK | BUILDING (CI pending) | `arm64-v8a` APK, zero `libgodot` |
| `tools/InfiniteRealms.Tools/` (JSON schema validator) | C# (`.NET 10`) | BUILDING (CI pending) | Zero Godot SDK, zero NuGet deps |
| `apps/dashboard/` (companion dashboard shell) | Dart / Flutter | BUILDING (CI pending) | Separate from game client |
| `scripts/run_tests.sh` | Shell | READY | Runs all offline checks locally |
| Godot engine, SDK, `godot-cpp`, templates, `game/`, `modules/`, `native/android/` | — | **REMOVED** | Enforced by `repo-hygiene` CI job |

## Upcoming (WAIT FOR OWNER CONFIRMATION AFTER G1 APK)
- Physical Android phone verification of the new native APK (owner will test analog joystick, visuals, 3P/1P, jump, settings)
- **G2:** Save v3 migration + recovery proof
- **G3:** Silent Relay playable mission slice
- Do **not** start Phase 6 or later until G7 passes Claude audit.
