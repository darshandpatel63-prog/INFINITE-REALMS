# INFINITE REALMS — Antigravity Work Order: Half Game (Phases 0–5)

Issued by: Claude (architect), on the owner's instruction, 2026-12-29.
Executor: Antigravity. Auditor: Claude, **only after all of Phases 0–5 are complete** (or a hard stop in section 3).

## 1. Authority
- Read `docs/MASTER_GAME_PLAN.md` (including Part B) first. It stays the source of truth for design and security.
- **Owner override:** for Phases 0–5, the "one task then stop for Claude review" rule (sections 27, 33, B5–B7) is replaced by this document. Still do one task at a time and one commit per task, but continue without waiting.
- Save this file as `docs/AI_WORK_INSTRUCTIONS/HALF_GAME.md`.
- "Half game" means roadmap Phases 0–5. Phases 6–11 are out of scope.

## 2. How to work
1. Task 0.1 is done (commit `eefa2d3`, review PASS WITH NOTES). Merge PR #1 into `main` if it is not merged.
2. Create branch `half-game` from the updated `main`. All work goes there. Push after every task.
3. Keep one draft PR `half-game -> main`. **Do not merge it.** The audit happens on it.
4. Maintain `docs/PROGRESS.md`: task, status (VERIFIED / PARTIAL / BLOCKED / UNVERIFIED), commit, test command, result, CI link, known issues, next task. Update it in the same commit.
5. A new session starts by reading this file and `PROGRESS.md`, then continues from the next unfinished task.
6. Do not ask the owner about ordinary choices. Decide, and record it in `docs/DECISIONS.md`.
7. Tag each finished phase: `phase-0-done` … `phase-5-done`, and attach build artifacts (Android debug APK, Windows, Linux) with short retention.

### Every task must pass before the next
Format/lint clean; `cargo test`, C# tests and data schema validation pass; headless Godot import and run with no errors; CI green; old save fixtures still load; no secrets in the diff; every dependency and asset recorded with its license.

A failing test is fixed, not skipped, deleted or weakened. Never report a result without the command output or CI link. What cannot be tested on your machine (real phone, iOS, frame rate on device) is marked UNVERIFIED and you continue.

## 3. Hard stops (stop, report, wait for the owner)
- C# or Rust cannot be built or packaged for Android after three different documented approaches (Tasks 0.3, 0.4).
- Terrain streaming cannot work within memory limits after profiling (Task 0.9).
- Work would require payment, a new account, credentials, a signing secret, or changing repository settings.
- Work would delete user data or rewrite Git history.
- An engine or language change seems necessary.

For anything else: record it, mark it, continue with independent work.

## 4. Fixed decisions for this half
- Godot 4.8 .NET, pinned. Languages and boundaries as in Part B sections B2–B3. Rust alone owns rules and saves. Dart gets only the hello task. Swift/iOS is BLOCKED: no iOS work.
- Offline single-player, start button "Play (guest)". No login, Creator role, ads, purchases, networking or backend.
- Design for age 13+. Non-graphic combat, no gore, no loot boxes.
- English UI with all text in localization keys.
- Assets: procedural shapes, self-made or CC0 only. No copied names, art, maps or sounds from any game or film.
- No mantras, scripture or real sacred figures in this half.
- Visual goal: clean, readable stylized realism. Performance comes before detail.
- Android targets: 30 FPS minimum, frame time p95 <= 33 ms, memory <= 1.5 GB, install <= 300 MB, cold start <= 10 s.
- Controls: touch (virtual stick, look drag, context buttons) and keyboard/mouse from the first playable scene.

## 5. Phase 0 — Feasibility (Tasks 0.2–0.11)
Use the task table in Part B section B7. Additions:
- 0.2: CI actions pinned by commit SHA, `permissions: contents: read`. Prove once on a throwaway branch that CI turns red.
- 0.3 and 0.4: these are gates (section 3). Pin Android NDK and Rust targets in `docs/TOOLCHAIN.md`.
- 0.11: write `docs/TESTING/PLATFORM_MATRIX.md`; then continue to Phase 1.

## 6. Phase 1 — Core 3D vertical slice
| ID | Work | Done when |
|---|---|---|
| 1.1 | Player movement: walk, sprint, jump, crouch, climb, swim, fall | State transitions tested; no stuck state in test scene |
| 1.2 | Third-person default, first-person toggle, camera collision | Switching works on touch and keyboard |
| 1.3 | Animation state machine (simple rig) | Every movement state has an animation |
| 1.4 | Interaction system with on-screen prompt | Pick up, open, talk use one interface |
| 1.5 | 1 km² test region: terrain, rocks, plants, water, sun cycle, LOD | Same seed, same layout |
| 1.6 | Settings: Low / Balanced / High, sensitivity, audio | Persisted and applied after restart |
| 1.7 | Save/load of player and world changes; 3 slots with backup | Corrupt file recovers from backup |
| 1.8 | Debug overlay: FPS, frame time, memory | Toggle in debug builds only |

**Exit:** walk, look, interact, save, quit and resume on desktop; APK built.

## 7. Phase 2 — Opening and first mission
Story: the player is a new pilot at **Tessaract Station** above the world **Varuna-Minor**. A survey relay has gone silent. Mentor: engineer **Mira Kest**. Station assistant: **ORO**. Write `docs/STORY_BIBLE/` before dialogue.

| ID | Work | Done when |
|---|---|---|
| 2.1 | Data-driven mission system with all fields from plan section 7 | Invalid mission JSON fails CI |
| 2.2 | Dialogue and objective UI, markers, checkpoints | Resume from checkpoint works |
| 2.3 | Skippable opening cinematic, under 60 s | Player moves within 90 s of first start |
| 2.4 | Starter craft "Kite" as a guided descent to the surface | Scripted now; free flight comes in 5 |
| 2.5 | Mission "Silent Relay": talk to Mira, descend, scan 3 markers, repair relay with 2 parts, return signal | Completable start to finish; failure has a retry path |
| 2.6 | Onboarding hints and reward screen | Hints can be turned off |

**Exit:** an automated test completes the mission through game events; a new player needs no outside help.

## 8. Phase 3 — Survival and building
| ID | Work | Done when |
|---|---|---|
| 3.1 | Inventory with stacks and weight (Rust) | Property tests: items never duplicate or go negative |
| 3.2 | Gathering: stone, iron ore, fibre, wood, water, crystal | Nodes respawn by rule |
| 3.3 | Data-driven crafting, about 20 recipes | All recipes validated and reachable |
| 3.4 | Health, stamina, oxygen, temperature | Forgiving; death returns to checkpoint, items recoverable |
| 3.5 | Grid building: floor, wall, door, roof, storage, workbench, generator | Place, remove, save, reload |
| 3.6 | Farming: till, plant, water, grow, harvest; 3 original crops | Growth continues correctly after reload |

**Exit:** gather, craft, build a shelter, farm, restart, everything persists.

## 9. Phase 4 — Combat and modes
| ID | Work | Done when |
|---|---|---|
| 4.1 | Damage, health and hit rules in Rust | Unit tested |
| 4.2 | Three original energy tools: pulse pistol, arc rifle, scatter emitter; aim, reload, cover | Touch aim assist, adjustable |
| 4.3 | Bot AI: patrol, detect, take cover, attack, retreat; 3 difficulties | Bots never read hidden player state |
| 4.4 | Team deathmatch against bots, 4v4, one map | Full match with score and result |
| 4.5 | Compact arena mode, one map, jump pads | Full match |
| 4.6 | Optional drop-in survival: parachute, scavenge, shrinking storm, bots | Match ends with a winner |
| 4.7 | Loadouts, accessibility: colour-safe markers, text size, control layout | Persisted |

**Exit:** all three modes finish repeatedly; mode items do not leak into campaign inventory.

## 10. Phase 5 — Planet and space
Solar system **Aster**: one star, Varuna-Minor (home), one airless moon, one dry planet, Tessaract Station.

| ID | Work | Done when |
|---|---|---|
| 5.1 | Orbit and flight math in Rust, gameplay-simplified | Deterministic tests |
| 5.2 | Flight controls with assist mode | Take off, hover, land |
| 5.3 | Modular parts: hull, engine, fuel, cockpit, gear, sensor, cargo | Mass, thrust, power and connections validated |
| 5.4 | Damage and repair per system | Disabled part changes handling |
| 5.5 | Planet terrain streaming with origin shifting (C++ where benchmarks require) | No visible jitter; stable memory for 30 min |
| 5.6 | Continuous atmosphere entry and exit | No teleport; hidden loading only if documented |
| 5.7 | Navigation map, travel between all bodies, land and build there | State persists per body |
| 5.8 | Mission "Beyond the Relay" that uses flight to the moon and back | Completable |

**Exit:** new game → opening → Silent Relay → build → fly to orbit → moon → return → save → reload.

## 11. Final self-check before asking for the audit
1. Clean clone builds by following `README.md` only.
2. All CI green on the last commit; APK, Windows and Linux artifacts attached.
3. Full playthrough of section 10's exit route, with log.
4. Save from `phase-1-done` still loads.
5. Secret scan and dependency/license review done.
6. `docs/HALF_GAME_REPORT.md`: per task status and evidence, deviations, known bugs, every UNVERIFIED item, device-test checklist for the owner, exact versions.

Then stop, mark the PR ready, and say: **"HALF GAME READY FOR CLAUDE AUDIT"** with the PR link and report path. Do not start Phase 6.

## 12. Claude audit (after completion only)
The auditor reviews the PR, report, tests, security, language boundaries, saves and originality, and returns PASS / PASS WITH NOTES / FAIL with a numbered fix list. Nothing merges to `main` before PASS.

## 13. Start prompt for Antigravity
> Read docs/MASTER_GAME_PLAN.md and this work order completely. Save this file as docs/AI_WORK_INSTRUCTIONS/HALF_GAME.md. Merge PR #1 if still open, create branch half-game, and execute Tasks 0.2 through 5.8 in order. Commit and push after each task and keep docs/PROGRESS.md current. Do not wait for review between tasks. Stop only for a hard stop in section 3 or when section 11 is complete. Never claim anything without evidence.

## 14. Resume prompt (new session)
> Continue the half-game work order. Read docs/AI_WORK_INSTRUCTIONS/HALF_GAME.md and docs/PROGRESS.md, verify the last task still passes, then continue with the next unfinished task.
