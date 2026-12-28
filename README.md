# INFINITE-REALMS
shree ganeshay namah

A single-player-first, cross-platform 3D science-fiction sandbox universe targeting **Android, iOS, Windows, and Linux**.

> **Status:** **Phase 0, Task 0.1 — Repository and Toolchain Baseline** (no game project or gameplay code yet).  
> **Workflow:** Strictly sequential, one verified task at a time with independent review between tasks.

## Documentation

- [docs/MASTER_GAME_PLAN.md](docs/MASTER_GAME_PLAN.md) — Living master specification, architecture, polyglot language matrix, and Phase 0 plan (includes **Part B** from the Claude audit).
- [docs/TOOLCHAIN.md](docs/TOOLCHAIN.md) — Verified host toolchain versions, missing dependencies, and platform status matrix.
- [docs/INFINITE_REALMS_MASTER_GAME_PLAN_AND_AI_WORKFLOW (2).md](docs/INFINITE_REALMS_MASTER_GAME_PLAN_AND_AI_WORKFLOW%20%282%29.md) — Earlier pre-Part-B snapshot kept for reference.

## Planned Polyglot Architecture (Master Plan Part B)

| Language / Tool | Responsibility | Planned Path | Starts At |
|---|---|---|---|
| **Godot 4.8 (.NET)** | Game engine & renderer | `game/` | Task 0.2 |
| **C#** | Gameplay, player, missions, NPC behavior, UI | `game/` | Task 0.2 |
| **Rust** | Core rules, inventory, economy, saves, seeds, orbit math | `core/` | Task 0.4 |
| **C** | Stable C ABI headers & shims between Rust and callers | `core/include/` | Task 0.4 |
| **C++** | GDExtension modules for terrain meshing & chunk generation | `modules/` | Task 0.5 |
| **Kotlin** | Android platform adapter (auth, ads, billing, permissions) | `native/android/` | Task 0.6 |
| **GDScript** | Small editor scripts & scene glue only (no rules) | `game/` | As needed |
| **Godot Shaders** | Terrain, atmosphere, visual effects | `game/shaders/` | Task 0.8 |
| **Dart (Flutter)** | Separate creator/admin dashboard & companion app | `apps/dashboard/` | Task 0.10 |
| **Swift** | iOS platform adapter | `native/ios/` | When macOS / Apple Dev account available |
| **JSON / Python** | Content data & validation/build tooling | `data/`, `tools/` | As needed |

## Repository Rules

- **Private visibility:** Required by Section 33 of the master plan (currently flagged as `PUBLIC` — pending owner action).
- **No secrets in Git:** Keystores, `.env` files, tokens, and provider credentials are excluded by `.gitignore`.
- **Git LFS:** Binary game assets are configured in `.gitattributes`; install `git-lfs` before committing binary assets.
- **One task at a time:** Every task is verified, committed once, and reviewed before moving to the next task.