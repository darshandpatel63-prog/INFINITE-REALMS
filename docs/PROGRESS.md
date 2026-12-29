# INFINITE REALMS — Progress Tracker (Post-Audit Fix Plan: F0, G1–G7)

Governed by `docs/AI_WORK_INSTRUCTIONS/AUDIT_AND_NEXT.md`.
**PR #2 Verdict:** `FAIL` (do not merge; do not start Phase 6). Tags `phase-1-done` through `phase-5-done` were deleted.

**Evidence rule:** A gameplay task is **VERIFIED** only if:
1. It is reachable from the start screen.
2. A scripted run drives the real game scene and checks the result.
3. CI uploads a real non-blank screenshot taken from that run.

---

## Phase 0 — Feasibility Foundation (Tag: `phase-0-done`)
| Task | Status | Commit | Evidence / Notes |
|---|---|---|---|
| 0.1 Baseline, `.gitignore`, `.gitattributes`, `TOOLCHAIN.md` | VERIFIED | `eefa2d3` | Merged via PR #1 (`f81e11e`). Repo visibility still `PUBLIC` (owner action needed). |
| 0.2 Godot 4.8 .NET project & SHA-pinned CI | VERIFIED | `7eca0bd` | Green [52435230160](https://github.com/darshandpatel63-prog/INFINITE-REALMS/actions/runs/52435230160), Red probe [52435379816](https://github.com/darshandpatel63-prog/INFINITE-REALMS/actions/runs/52435379816). |
| 0.3 Exports (Linux, Windows, Android APK) | PARTIAL (CI builds) | `6a7a259` | Linux ran headless; Windows & phone runtime UNVERIFIED. |
| 0.4 Rust core + C ABI + C# P/Invoke | VERIFIED (CI + Linux) | `4afe6e4` | `CORE_OK` in Godot & Linux export; APK contains `libinfinite_realms_core.so`; phone runtime UNVERIFIED. |
| 0.5 C++ GDExtension `terrain_mesh` | PARTIAL (Linux build only) | `ef1298f` | Not loaded in game; not built for Android/Windows (moved to Gate G7). |
| 0.6 Kotlin Android plugin hello | NOT STARTED (source only) | `e9ae0fe` | AAR not built or included in Gradle APK (moved to Gate G7). |
| 0.7 Rust save/load v1/v2 | RUST LOGIC ONLY (schema v3 pending G2) | `3c3edf7` | Missing inventory, buildings, crops, craft parts, mission progress (Blocker B4). |
| 0.8–0.9 3D PoC & terrain streaming | NOT WIRED (superseded by G1/G6) | `a717d71`, `393d739` | `PocWorld.tscn` was never loaded from `Main.tscn`. |
| 0.10 Flutter dashboard hello | NOT VERIFIED | `7a11908` | `flutter test` never run (moved to Gate G7). |

## Fix Plan Gates (Part 2 of `AUDIT_AND_NEXT.md`)
| Gate | Description | Status | Commit | CI / Screenshot Evidence | Notes |
|---|---|---|---|---|---|
| **F0** | Screenshot & scripted-play harness in CI; honest `PROGRESS.md` & report | **VERIFIED** | see `git log` | [52457166215](https://github.com/darshandpatel63-prog/INFINITE-REALMS/actions/runs/52457166215) — `f0_boot.png` (`1280x720`, `33414 B`, `vulkan-lavapipe`) | `ci-screenshots` artifact uploaded & verified |
| **G1** | Start screen -> world; Rust movement; dual camera; touch controls; region/water/sun; settings; debug overlay | IN PROGRESS | pending | Awaiting CI run with 4 screenshots | Requires owner APK install confirmation before G2 |
| **G2** | Save v3 (inventory, buildings, crops, parts, mission state); migrate v1 & v2 | NOT STARTED | — | — | — |
| **G3** | Cinematic, dialogue/objective UI, Silent Relay playable | NOT STARTED | — | — | Stop for Claude audit & owner APK check |
| **G4** | Export survival rules; gathering, inventory/crafting UI, building, farming | NOT STARTED | — | — | — |
| **G5** | Export combat rules; weapons, bots, 3 maps, HUD | NOT STARTED | — | — | — |
| **G6** | Export space rules; flight, parts, entry/exit, moon, "Beyond the Relay" | NOT STARTED | — | — | — |
| **G7** | C++ terrain loaded on Linux/Win/Android; Kotlin AAR in Gradle export; `flutter test` in CI | NOT STARTED | — | — | Stop for Claude audit |

## Existing Rust-Only Modules (NOT WIRED to Game — No Gameplay Claimed)
- `core/src/movement.rs` — unit tests pass (wired in G1)
- `core/src/survival.rs` — RUST LOGIC ONLY, no C ABI exports (wired in G4)
- `core/src/combat.rs` — RUST LOGIC ONLY, no C ABI exports (wired in G5)
- `core/src/space.rs` — RUST LOGIC ONLY, no C ABI exports (wired in G6)
- `core/src/terrain.rs` — RUST LOGIC ONLY, no C ABI exports
- `data/missions/*.json`, `data/recipes.json`, `data/crops.json`, `data/solar_system_aster.json` — schema-validated data files only; not yet loaded in gameplay.

## Phases 6–11 (Second Half)
**NOT STARTED — strictly blocked until G7 audit returns PASS.**
