# INFINITE REALMS — Engineering Decisions Log

Ordinary technical decisions recorded per `docs/AI_WORK_INSTRUCTIONS/HALF_GAME.md` Section 2.6.
Architectural / hard-stop changes are NOT made here without owner approval.

| ID | Date | Decision | Rationale |
|---|---|---|---|
| D-001 | 2026-12-29 | Pin Godot to `4.8-stable` (.NET edition, released `2026-12-10`) | Matches Master Plan Part B B1 and is the latest stable 4.8 release on `godotengine/godot`. |
| D-002 | 2026-12-29 | Use `global.json` or explicit `TargetFramework` compatible with Godot 4.8 .NET SDK (`net8.0` / `net9.0` / `net10.0` — verified against Godot 4.8 NuGet packages in Task 0.2) | Ensures reproducible builds across host and GitHub Actions. |
| D-003 | 2026-12-29 | Pin GitHub Actions by full commit SHA with `permissions: contents: read` | Required by work order Section 5 (Task 0.2). Verified SHAs: `actions/checkout` `v7.0.1` (`3d3c42e5aac5ba805825da76410c181273ba90b1`), `actions/setup-dotnet` `v6.1.0` (`0f4a354dd5547a28c70b7853dbd95d5b67886e73`), `actions/upload-artifact` `v7.0.2` (`cf430e030ddbb5b0abf93d22962f4752f3646cd9`). |
| D-004 | 2026-12-29 | Keep single draft PR `half-game -> main` for audit; do not merge `half-game` | Required by work order Section 2.3. Direct push to `main` is also blocked by environment policy. |
| D-005 | 2026-12-29 | Do not change GitHub repository visibility automatically | Changing repo settings is a hard stop in Section 3; repo visibility (`PUBLIC` vs `PRIVATE`) stays flagged for owner action. |
| D-006 | 2026-12-29 | Keep Rust `core/` pure-`std` with zero external crates | Runs `cargo test` offline and in CI with zero crate-supply-chain/license risk. |
| D-007 | 2026-12-29 | *(Superseded by D-008)* Historical: Godot 4.8 GDExtension & `godot-cpp 10.0.1-stable` | Removed when owner explicitly instructed removing Godot and its SDK completely. |
| D-008 | 2026-12-29 | **Owner override:** Remove Godot engine, SDK, `godot-cpp`, and templates completely. Build native polyglot 3D game: **C++20** engine + **GLSL** (ES 3.0 / GL 3.3 Core, HLSL planned) shaders + **C99** bridge + **Rust** authoritative `core/` + **Kotlin** Android host (`GLSurfaceView` ES 3.0, NDK `arm64-v8a`) + **C#** (`.NET 10`) tools + **Dart/Flutter** companion dashboard + **Shell** test runner | Explicit user request after testing the old Godot G1 APK (no joystick, ugly view). Rust `core/` remains the single source of truth for rules (`ir_move_step`, saves). |
| D-009 | 2026-12-29 | Pin `subosito/flutter-action` `v2` (`65e5822761c45b7f5db6a348c78e39e77e3ff2dc`) and `actions/download-artifact` `v8.0.2` (`9000827ccba6bdab643e8b6fd33ac0654aef8333`) | Matches SHA-pinning policy in D-003. |
