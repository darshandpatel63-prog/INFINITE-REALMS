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
| D-007 | 2026-12-29 | Pin `godot-cpp` `10.0.1-stable` for Godot `4.8-stable` GDExtension; CI Android NDK `30.0.16248370` | `godot-cpp 10.0.1-stable` includes PR #2074 updating bindings for Godot 4.8; NDK `30.0.16248370` verified compiling `aarch64-linux-android` Rust cdylib in run `52437549601`. |
