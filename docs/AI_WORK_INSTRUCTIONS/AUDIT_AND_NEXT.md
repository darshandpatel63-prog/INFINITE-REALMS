# INFINITE REALMS — Audit of PR #2 and Next Plan

Auditor: Claude. Date: 2026-12-29. Commit audited: `d9804d4` (branch `half-game`).

## Part 1 — Verdict: FAIL (do not merge, do not start Phase 6)

The foundation is useful and should be kept. The half game is not there: the exported game boots into an empty node with no 3D world, no UI and no gameplay.

### What passed (re-run by the auditor)
- Rust: 26/26 tests pass (lock file removed in a temporary copy because the auditor's cargo is older).
- C99 ABI test, standalone C++ mesh test and data validator pass.
- The newest CI run listed for `half-game` shows success. Logs and artifacts were not inspected. Godot, device and Flutter were not run by the auditor.

### Blockers
| ID | Finding | Evidence |
|---|---|---|
| B1 | The game starts `Main.tscn`, a single node that only prints two checks. Nothing loads `PocWorld.tscn`. | `project.godot`, `scenes/Main.tscn`, `Boot.cs` |
| B2 | `MissionRunner`, `SaveManager`, `VarunaRegion`, `TerrainStreamer`, `PlayerAnimController`, `DebugOverlay` and `IInteractable` are not used by any scene or other class. | code search |
| B3 | `combat.rs`, `survival.rs`, `space.rs` and `terrain.rs` have no C ABI exports, so the game cannot call them. | `ir_*` export list |
| B4 | Saves hold only seed, position, vitals, body and flags. Inventory, buildings, crops, craft parts and mission progress are lost. | `SaveRecordV2` |
| B5 | The "Section 10 end-to-end persistence" test reloads only `body_id` and `flags`; inventory, grid and craft are never saved. The report overstates it. | `space.rs` test |
| B6 | Mode tests only call `record_ko` repeatedly. No match, map or bot play exists. | `combat.rs` test |
| B7 | Tags `phase-1-done` … `phase-5-done` are wrong: no phase exit criterion is met. | work order sections 6–10 |

### Other issues
- `PocController` has its own movement speeds and never calls the Rust movement rules (two sources of truth).
- The C++ extension is not loaded by the game and not built for Android or Windows.
- The Kotlin plugin is source only; the Flutter test was never run.
- The repository is still public.

### Cause
The work order let tasks continue when runtime was unverified, and accepted unit tests in place of playable results. Gates below fix that.

## Part 2 — Fix plan: make the first half really playable

Branch: keep `half-game`. Delete the five wrong tags (phase 1–5). One task per commit.

**New evidence rule.** A gameplay task is VERIFIED only if (a) it is reachable from the start screen, (b) a scripted run drives the real game scene and checks the result, and (c) CI uploads a screenshot taken from that run (virtual display with software rendering; if that cannot work after three approaches, stop and report). A Rust unit test alone never completes a gameplay task.

| Gate | Work, in order | Passes when |
|---|---|---|
| F0 | Screenshot and scripted-play harness in CI; honest `PROGRESS.md` and report | A screenshot artifact exists; unbuilt items say NOT STARTED |
| G1 | Start screen → world; movement through Rust; camera; touch controls on screen; region, water, sun; settings; debug overlay | Scripted walk, jump, camera toggle; **owner installs APK** |
| G2 | Save v3 with inventory, buildings, crops, parts, mission state; migrate v1 and v2 | Save, restart process, compare every field |
| G3 | Cinematic, dialogue and objective UI, Silent Relay playable | Scripted run completes mission from new game; **owner installs APK** |
| G4 | Export survival rules; gathering, inventory and crafting UI, building, farming | Gather → craft → build → farm → reload in game |
| G5 | Export combat rules; weapons, bots, three maps, HUD | A full match of each mode played by bots in the real scene |
| G6 | Export space rules; flight, parts, entry and exit, moon, "Beyond the Relay" | Whole route: new game → moon → return → save → reload |
| G7 | C++ terrain loaded on Linux, Windows, Android; Kotlin AAR in a Gradle export; `flutter test` in CI | CI proves each on each platform |

Stop for Claude audit after G3 and after G7. Owner checks at G1 and G3 are required: if the owner has not confirmed the APK opens, do not start the next gate.

## Part 3 — Second half (Phases 6–11)

**Starts only after the G7 audit returns PASS.** Same evidence rule; one audit after each block.

| Block | Phase | Work | Exit | Owner must provide |
|---|---|---|---|---|
| H1 | 6 Creatures | 6 original creatures, habitat and behaviour AI, scan, care, containment, companion, turn-based challenge | Discover → study → befriend → challenge → reload | name approval |
| H2 | 7 Civilization | NPC schedules; medical centre; markets and trade routes; careers (start with pilot, engineer, farmer, medic); disasters with warning and shelter; competitions | Each system playable from a settlement; economy cannot create items from nothing | — |
| H3 | 8 Advanced universe | 3 more bodies, advanced parts, robots, wormhole travel, original fictional magic, reputation | Choices visibly change a settlement; performance budget holds | content review |
| H4 | 9 Identity and local Wi-Fi | Guest stays; Google, Facebook, Sign in with Apple; server-verified Creator role; local co-op for 2–4 with host authority | Two phones share a session; client cannot grant itself anything | developer accounts, backend choice |
| H5 | 10 Online and money | Managed backend, cloud save with conflict handling, visits by invite and consent, ads with consent flow | Test ads only; server owns online economy; no loot boxes | budget, AdMob account, privacy policy |
| H6 | 11 Hardening | Performance, device matrix, accessibility, Gujarati and Hindi localization, security review, crash reporting, store listing | Release candidate, signed by the owner's keys | signing keys, store accounts |

H4 and H5 are hard stops until the owner provides the items listed. Secrets never go into Git or chat.

## Part 4 — Prompt for Antigravity (paste now)

> Read AUDIT_PR2_AND_NEXT_PLAN.md and save it as docs/AI_WORK_INSTRUCTIONS/AUDIT_AND_NEXT.md. PR #2 is FAIL: do not merge. Its evidence rule replaces the UNVERIFIED-and-continue rule of HALF_GAME.md for gameplay. Delete the tags phase-1-done to phase-5-done. Do F0, then G1, on branch half-game. After G1, give me the APK download link and wait for my confirmation. Then do G2 and G3 and stop for Claude audit. Do not work on Phase 6 or later. Show the CI link and screenshot for every VERIFIED claim.
