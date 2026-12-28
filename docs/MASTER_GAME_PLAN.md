# INFINITE REALMS
## Master Game Plan, Technical Architecture & AI Development Instructions

**Document:** `INFINITE_REALMS_MASTER_GAME_PLAN_AND_AI_WORKFLOW.md`  
**Status:** Living master specification with Phase 0 documents (Part B) — implementation not yet started  
**Updated:** 2026-12-29 — owner's polyglot language decision added  
**Platforms:** Android, iOS, Windows, Linux  
**Repository visibility:** Private  
**Working principle:** Build slowly, one verified feature at a time.

## 1. Vision

INFINITE REALMS is an ambitious, single-player-first, cross-platform 3D science-fiction sandbox universe. It combines open-world exploration, tactical combat, campaign missions, survival, creature discovery, planet building, farming, engineering, spaceflight, civilization simulation, research, original magic-inspired fantasy systems, competitions and optional player-to-player cooperation.

The player can explore planets; play tactical combat, TDM and battle-royale-inspired modes; follow cinematic region-based missions; farm; build homes, cities, shops, factories, laboratories and space stations; research geology, biology, chemistry, physics and engineering; discover and study alien life; design aircraft, spacecraft, vehicles, robots, tools and weapons; choose careers; and, when online infrastructure is available, visit other players' universes.

The game must be original. Do not copy protected characters, names, maps, stories, art, UI, sound, branding or distinctive assets from existing games or films.

“Everything” is the long-term vision, not a reason to build everything at once. A polished vertical slice comes before a huge but broken universe.

## 2. Product Pillars

1. Player freedom: combat, exploration, creation, science, farming, trade and peaceful play.
2. One connected universe: systems interact instead of feeling like unrelated mini-games.
3. Believable simulation: consistent rules inspired by real science, with clearly marked fictional extensions.
4. Cinematic presentation: strong opening, travel, animation, sound and environmental storytelling.
5. AI-driven inhabitants: NPCs have roles, schedules, needs, relationships and bounded memory.
6. Creation and engineering: players construct buildings, machines, aircraft, spacecraft, robots and configurable equipment.
7. Cross-platform foundation: one shared project/codebase with platform-specific controls, rendering profiles and build settings.
8. Privacy and security: no client-side trust for accounts, Creator privileges, purchases or valuable inventory.
9. Performance-aware realism: high detail near the player, LOD and streaming at distance.
10. Incremental delivery: specify, implement, test, review and commit each feature separately.

## 3. Platforms, Engine and Multi-Language Technology Strategy

### 3.1 Owner decision: this is a polyglot project
The project uses **Rust, C#, C++, C, Kotlin, Dart and the Godot engine**, plus GDScript, Swift and shader languages where listed. It is NOT a GDScript-only project. Godot is the engine, not a language. Every language has one defined job (Part B, section B2), and no gameplay rule is implemented twice. Where this section or later text conflicts with older wording about open language choices, Part B applies.

### 3.2 Engine candidates to evaluate
At minimum, compare:
- **Godot** — evaluate 3D capability, renderer choices, C#/.NET option, native extensions, Android/iOS exports, desktop exports, build size, mobile performance, tooling and ecosystem maturity.
- **Unreal Engine** — evaluate high-end 3D rendering, C++ architecture, visual scripting, mobile feasibility, build size, hardware requirements, licensing and CI cost/complexity.
- **Unity** — evaluate C# workflow, 3D tooling, Android/iOS/desktop exports, rendering pipeline, package ecosystem, licensing and long-term project maintainability.
- Any other engine or engine-plus-native architecture only when Claude can explain a material advantage for this game's constraints.

Do not select an engine based only on demo visuals or popularity. Compare the actual target devices, Android-first development constraints, cross-platform exports, project size, available developer hardware, open-source/commercial licensing, automation, testing, multiplayer architecture and long-term maintenance. If no one engine meets every target, propose one shared core with clearly bounded platform adapters rather than four separately designed games.

### 3.3 Multi-language roles to investigate
The owner has decided to use these languages. Final roles are in section B2; the notes below give background. Each one enters the project at its own numbered task, not all at once:
- **C++**: native high-performance modules, engine-level extensions, physics/simulation components or custom systems when benchmarks prove they are needed; also relevant to engines whose main extension/gameplay path is C++.
- **C**: small portable low-level libraries or stable C ABI boundaries where interoperability is useful. Do not use C merely because it is available.
- **Rust**: memory-safe shared systems libraries, deterministic simulation/domain logic, procedural-generation utilities, networking/security components or tools where FFI/build complexity is justified. Benchmark integration with the selected engine before adoption.
- **C#**: gameplay and tools where the selected engine has mature C# support, or selected backend/tooling services where it improves maintainability.
- **Kotlin**: Android-specific integrations such as billing, permissions, notifications, platform services and native Android bridges; keep these behind documented interfaces so core gameplay is not Android-only.
- **Dart**: consider for a genuinely separate companion app, account/creator dashboard or supporting tool only if it adds value. Do not create a second Flutter game client or duplicate core gameplay without an approved architectural reason.
- **GDScript**: use only if Godot is selected and if it is the best fit for particular engine-native scripts. It is an option, not the mandatory/default language for the whole project.
- **Swift / Objective-C**: consider only for iOS-specific native integration where required by Apple's platform APIs or the chosen engine's export bridge.
- **Shader languages** such as GLSL, HLSL or the selected engine's shader language: rendering, materials, effects and GPU-side visual work.
- **Data/config formats** such as JSON, YAML, CSV or engine-native resources: mission definitions, items, creatures, recipes, dialogue, balance tables and validated content. Data files are not substitutes for executable gameplay logic.

Claude must keep the **boundaries between the chosen languages coherent**, chosen that satisfies performance, platform access, safety, development speed and maintainability. The architecture may be polyglot, but every language must have a defined boundary, owner, build/test path and reason. Avoid language sprawl and duplicate implementations of the same gameplay rules.

### 3.4 Shared architecture rules
- Keep core gameplay rules and save schemas consistent across platforms.
- Put Android/iOS/desktop-specific code behind narrow, documented adapter interfaces.
- Where Rust/C/C++ libraries are used, define stable FFI boundaries, ownership/lifetime rules, error handling and versioning; never pass engine objects across an unsafe boundary without a documented contract.
- Avoid duplicating physics, inventory, economy or progression logic in multiple languages. There must be one authoritative implementation for each rule.
- Keep the simulation deterministic where practical so it can be unit-tested and reproduced.
- Add a language only after a small proof-of-concept demonstrates an advantage over the existing stack.
- Do not use Dart, Kotlin, Rust or C++ merely to satisfy a language checklist. Select them only for clear responsibilities.

One shared project does not mean one identical build artifact. Each platform needs its own export, input, performance, signing and integration settings. iOS may require Swift/Objective-C bridge code even if most game code is shared.

### 3.5 Rendering profiles
Create Mobile Low/Balanced/High and Desktop Balanced/High/Ultra profiles. Use adaptive resolution, LOD, chunk streaming, GPU instancing, occlusion culling, texture/mesh budgets and optional expensive effects. “Super realistic” is a target, not permission to ignore hardware.

## 4. Camera and Character

Support both third-person and first-person perspectives. Third-person is the default exploration view; first-person is available for immersive exploration and compatible combat. Allow switching where the current activity supports it.

Include context-sensitive movement and animations: walking, sprinting, crouching, climbing, swimming, falling, parachuting, landing, carrying, building and interacting. Airborne deployment is an optional activity or mission, not a mandatory opening. Use animation state machines and validate transitions.

## 5. Opening Experience

Do not begin with a static generic menu. Proposed opening:
1. A short real-time 3D cinematic establishes the universe.
2. Camera travels through a living space scene toward a spacecraft or inhabited location.
3. The player sees activity and environmental storytelling.
4. A brief interactive onboarding starts quickly.
5. Player receives a starter craft, basic equipment and a first objective.
6. Player can choose an introductory mission, exploration, construction, research or combat training.

Avoid a long unskippable cinematic. The first meaningful action should happen quickly. Test the opening on lower-end supported devices.

## 6. Game Modes

All modes should share identity and compatible progression where practical.

- **Open Universe Exploration:** planets, moons, stations, settlements, ruins, caves, oceans, skies and space.
- **Campaign and Region Missions:** original story arcs, recon, investigation, rescue, escort, survival, extraction, science, repair, diplomacy, stealth and combat.
- **Tactical Combat:** original weapons, cover, movement, aiming, reload, squadmates, enemy AI and difficulty options.
- **TDM:** teams, rounds, scoring, loadouts, maps and bots.
- **Battle-Royale-Inspired Mode:** optional deployment, survival, scavenging and changing play areas.
- **3D Compact Arena Mode:** fast, readable, original movement, maps and rules inspired by the broad compact-arena genre, not a copy of any game.
- **Survival and Adventure:** resources, weather, hazards, crafting and discovery.
- **Racing:** ground vehicles, aircraft and potentially spacecraft, time trials and tournaments.
- **Farming and Settlement:** soil, planting, growth, harvest, irrigation, animal care, storage and trade.
- **Building and Engineering:** homes, bases, shops, factories, labs, farms, vehicles, aircraft, spacecraft, robots and stations.

## 7. Campaign and Story System

The AI design team should propose and maintain the story bible, campaign arcs, characters, locations, dialogue outlines, objectives and branches. AI content must pass continuity and validation checks before inclusion.

Story Bible:
- Universe history and timeline.
- Factions, civilizations and characters.
- Planet/region descriptions.
- Technology and creature rules.
- Magic/divine-fiction rules.
- Canonical events and content rating.

Each mission definition must include unique ID/version, prerequisites, start/end conditions, objectives, NPCs, location, environmental conditions, rewards, failure/recovery paths, checkpoints, localization keys and validation rules.

AI must not silently alter established canon, progression economy, save formats or security rules.

## 8. Universe, Solar Systems and Planets

Each player has a personal universe profile with solar systems, planets, moons and stations as progression permits. Use deterministic procedural generation from stored seeds and versioned rules.

Planet properties may include radius, gravity, rotation, atmosphere, pressure, temperature, climate, terrain, geology, minerals, water, ice, oceans, biomes, weather, seasons, day/night, settlements, ruins and life.

Do not promise unlimited planets without storage/performance limits. Use seed-based reconstruction, selective persistence and controlled expansion.

## 9. Planetary Entry and Exit

Do not simply teleport from space to ground.

**Entry:** approach planet; show scale; transition through space-to-atmosphere rendering; apply atmospheric scattering, clouds and suitable heating effects; handle entry angle, velocity and drag with a gameplay-appropriate simulation; stream terrain; descend; land; allow craft control where practical.

**Exit:** take off; climb through lower atmosphere; transition through thinner atmosphere/clouds; reach orbital/space flight; show planet receding.

Use continuous streaming and visually coherent transitions. If hardware requires a hidden loading boundary, preserve continuity and avoid abrupt scene changes.

## 10. Aircraft, Spacecraft and Engineering

The player receives one starter craft. Advanced craft are designed, built, repaired and upgraded.

Part types:
- Hull and structural frame.
- Engines and propulsion.
- Fuel and energy storage.
- Cockpit and navigation.
- Life support and thermal management.
- Landing gear, wings/control surfaces or stabilizers.
- Sensors and communications.
- Cargo and utility modules.
- Defensive and research modules.

Each part has mass, durability, energy/fuel requirements, compatibility and performance effects. Damage can disable individual systems.

A modular construction system validates center of mass, thrust, power, thermal limits, structural connections and control authority.

Light-speed travel is advanced progression. Relativistic travel may use simplified time dilation. Faster-than-light travel is fictional and must have explicit game rules and costs; do not present speculative drives as proven science.

## 11. Black Holes, White Holes and Wormholes

Include advanced space phenomena:
- Black holes: gravity wells, accretion visuals, tidal danger and navigation challenges.
- White holes: theoretical-inspired or explicitly fictional phenomena with consistent rules.
- Wormholes: rare natural or engineered connections with stability, energy and destination constraints.
- Gravitational lensing and time effects approximated for gameplay.

Prevent arbitrary travel from breaking progression or saves.

## 12. Earth, Terrain and Micro-Detail

Visual target: highly detailed terrain, rocks, soil, plants, water, ice, structures and surface wear.

Use procedural terrain and biome rules, PBR materials, normal/displacement techniques where suitable, mesh/material variation, procedural rock and vegetation placement, close-range detailed assets, LODs/impostors at distance, footprints and tire tracks, mining deformation where affordable, weather-driven wetness/snow/mud and terrain streaming.

Do not model every pebble as a unique high-poly object. Generate variety from reusable assets and procedural rules. Preserve deterministic placement where save consistency matters.

## 13. Biology, Creatures and Creature Battles

Create an original creature discovery system. Do not use Pokémon names, creatures, capture devices, art or battle presentation.

Creature systems may include habitat, diet, behavior, social groups, day/night activity, senses, movement, defense, health, stress, growth, research, scanning, tracking, care, safe containment, rescue, befriending, capture, training and companion roles.

Original naming candidates: Xenofauna, BioBond or Wildlink. Choose only after originality/trademark checks.

Creature battles should use strategy, abilities, environment and player choice, with non-combat research and care paths.

## 14. Civilization and Five Confirmed Systems

All five are confirmed long-term features:

### 14.1 Medical Civilization
Hospitals, clinics, doctors, nurses, researchers, diagnosis/treatment gameplay, medical supplies, pharmaceutical research, emergency response, medical academies, creature medicine and ethical fictional representation.

### 14.2 Interplanetary Economy
Shops, markets, banks, trading posts, resource extraction, manufacturing, logistics, supply/demand, planet-specific goods, cargo routes, NPC traders, player businesses and anti-exploit balancing.

### 14.3 Academy and Career System
Pilot, scientist, doctor, engineer, farmer, builder/architect, miner, trader, security officer/soldier, explorer, researcher and mechanic/robotics specialist. Careers offer training, tools, contracts and progression; players may change careers.

### 14.4 Dynamic Natural Disasters
Earthquakes, volcanoes, floods, tsunamis, storms, meteor events and planet-specific hazards. Disasters should create gameplay, not randomly destroy hours of progress. Provide warnings, shelters and recovery.

### 14.5 Universal Competitions
Racing, combat tournaments, creature challenges, science/discovery contests, engineering/building contests, flight/navigation trials, farming/production fairs and civilization challenges. Modes may be NPC-only, local Wi-Fi or online when supported.

## 15. NPC AI

NPCs need navigation, role behavior, schedules, needs, relationships, reputation, memory summaries, authored dialogue, tactical behavior, jobs and background simulation.

Use deterministic state machines, behavior trees or utility AI for core gameplay. Optional language-model features must be bounded by cost/latency and must never control account or economy authority.

## 16. Magic, Mantras and Divine/Cosmic Fiction

Include an original fantasy layer inspired respectfully by mythology:
- Fictional mantras and energy phrases.
- Energy abilities and shields.
- Portals and dimensional interactions.
- Ancient knowledge, temples and relics.
- Cosmic entities and a fictional divine/godlike series.
- Magic research and skill progression.
- Interactions between science and magic.

Do not copy sacred scripture inaccurately or present fictional effects as real religious claims. For real Sanskrit shlokas or sacred figures, use verified sources and respectful review. Prefer original fictional verses for invented powers.

## 17. Player Choice and Civilization Identity

Player decisions influence NPC trust, relationships, settlement prosperity, trade, faction reputation, environmental health, law/security and civilization direction (cooperative, scientific, commercial, militarized or other). Avoid a simplistic good/evil meter; track specific actions and consequences.

## 18. Multiplayer and Multiverse Cooperation

### Single-player first
Core gameplay must work offline or with minimal online dependency wherever possible.

### Local Wi-Fi/hotspot
Explore a host-authoritative local network mode with one host, friend joining, local discovery/join code, disconnect/reconnect handling and measured session limits.

**Reality check:** thousands or millions of players on one phone hotspot are not technically realistic. Host hardware, bandwidth, memory, CPU and simulation impose limits. Start with a small test group (for example 2–8), then increase only after measurement. Large-scale multiplayer needs dedicated servers or managed online infrastructure.

### Multiverse travel
Players may visit another player's universe with owner approval and permissions: read-only, co-build, mission helper or trade. Include inventory/resource restrictions, return travel, audit logs and griefing/theft protection.

Cross-internet multiverse travel needs identity, matchmaking/session and synchronization services. Local Wi-Fi alone cannot provide global cross-universe travel. Use managed backend services later if no self-hosted server exists.

## 19. Login and Creator Account

There is **no separate Creator Login button or Creator Login page**.

Login screen offers:
- Continue with Google.
- Continue with Facebook.

After authentication, backend checks the verified provider identity against a protected Creator allowlist. Ordinary accounts receive normal player privileges. The pre-authorized creator identity automatically receives Creator privileges.

Security:
- Never assign Creator status from a client-side setting, display name or unverified email string.
- Bind the verified provider subject/UID to the creator account.
- Support account linking carefully to prevent account takeover.
- Document recovery and provider-change procedures.

Creator privileges:
- Unlimited Gold and Diamonds in the creator account.
- Creator-only tools and identity marker.
- Authorized access to player universes.
- Ability to assist players and provide resources.
- Inspection/moderation tools with audit logs.

Creator currency and tools must be server-authoritative. Separate creator test privileges from normal economy and competitive leaderboards.

## 20. Monetization and Ads

Potential revenue:
- AdMob rewarded ads.
- Carefully placed banners in suitable non-combat UI.
- Optional interstitials only at natural breaks and within policy.
- Sponsored 3D billboards and branded events through a separate advertising system.
- Cosmetic items.
- Optional expansion/story/planet packs.
- Supporter packs.
- Possible paid PC edition after market testing.

No deceptive placements, no ads blocking combat controls, obtain required consent, comply with platform/ad policies, and keep gameplay fair. Do not mix third-party ad network inventory with custom brand billboards without proper integration. Purchases and entitlements must be verified securely.

## 21. No-Owned-Server Constraint

No owned GPU server or dedicated multiplayer server is currently available. Early development can still proceed:
- Single-player, procedural generation and core NPC AI run locally.
- Saves are local first.
- GitHub Actions builds and tests source.
- Managed services are considered only for authentication, shared state, matchmaking, moderation or cross-device sync.

GitHub Actions is not a persistent real-time game server. Most physics, biology, chemistry and mathematics calculations do not require a cloud GPU; ordinary gameplay simulation can run locally. Cloud services are used only when genuinely needed.

## 22. Scientific Simulation

Build a shared, versioned, testable simulation layer:
- Physics: movement, gravity, collisions, flight approximations, fluids and orbital mechanics.
- Biology: creature needs, ecology, growth and behavior.
- Chemistry: materials, reactions, crafting and hazards.
- Mathematics: geometry, procedural generation, economy and balancing.

Use real principles where feasible, simplify for fun/performance, and label fictional technologies/magic clearly. Use authoritative references for claims presented as real science. Apply simulation detail based on proximity and gameplay importance.

## 23. Save System

Use versioned saves, atomic writes, recovery, backups, deterministic world seeds, separate profile/world/inventory/settings data, migration tests, corruption detection and no silent deletion. Cloud sync comes only after conflict handling is designed. Never store sensitive credentials in plain text.

## 24. Private GitHub Repository and Actions

Suggested private repository: **`INFINITE-REALMS`**

Suggested layout:

```text
INFINITE-REALMS/
├── .github/workflows/
├── docs/
│   ├── MASTER_GAME_PLAN.md
│   ├── ARCHITECTURE.md
│   ├── GAME_DESIGN/
│   ├── STORY_BIBLE/
│   ├── TECHNICAL_DECISIONS/
│   ├── TESTING/
│   └── AI_WORK_INSTRUCTIONS/
├── game/                    # Selected engine project, scenes and resources
├── shared/                  # Shared gameplay/domain/simulation code, if approved
├── native/                  # Android/iOS/desktop adapters, only where required
│   ├── android/              # e.g. Kotlin/Java bridge code if selected
│   └── ios/                  # e.g. Swift/Objective-C bridge code if selected
├── modules/                 # Optional C/C++/Rust libraries with tested FFI boundaries
├── shaders/                 # Engine-compatible GPU shaders
├── data/                    # Validated missions, items, recipes, creatures and tuning
├── tests/                   # Unit, integration, data and platform tests
├── tools/                   # Build, validation, asset and developer utilities
├── .gitignore
└── README.md
```

GitHub Actions should run project validation, static checks, unit/integration tests, data/schema validation, headless engine tests where supported, platform exports, release checks and security/dependency checks.

Use a platform matrix where runners/toolchains support it. iOS requires macOS/Xcode and signing for distributable builds. Android needs SDK/export templates and secure signing. Never commit signing keys or provider secrets.

One shared project is the goal, but platform-specific exports and testing are required. Do not assume one identical artifact runs on every platform. Keep artifact retention low and publish only approved releases.

## 25. Cross-Platform Quality Gates

For every feature:
1. Run formatting/static checks.
2. Run relevant automated tests.
3. Run engine/headless validation.
4. Build affected platform targets where possible.
5. Inspect logs and warnings.
6. Test actual device behavior for platform-sensitive features.
7. Verify save compatibility.
8. Review security and performance.
9. Update documentation.
10. Commit one coherent change.

If one platform fails, report the exact failure and keep other platform results. Never hide failures or claim a build is green without evidence.

## 26. Development Roadmap

### Phase 0 — Repository and feasibility
Create private repo; confirm engine/version and export toolchains; create minimal project; validate Android/iOS/Windows/Linux feasibility; establish coding/testing/asset rules; create CI skeleton; record limitations.
**Exit gate:** reproducible validation and documented platform matrix.

### Phase 1 — Core 3D vertical slice
Player controller, first/third-person switching, animation, interaction, small terrain with rocks/vegetation, lighting, save/load, settings and performance baseline.
**Exit gate:** stable prototype on at least one mobile and one desktop target; other platform build feasibility demonstrated.

### Phase 2 — Opening and first mission
Cinematic opening, starter craft, first region/landing, NPC interaction, first mission with objectives/checkpoint/rewards.
**Exit gate:** new player can start, play and complete the first mission.

### Phase 3 — Survival and building
Gathering, crafting, inventory, modular building, storage, basic farming, persistence/recovery.

### Phase 4 — Combat and modes
Tactical combat, TDM, compact 3D arena mode, bot AI, optional deployment/parachute mode, balance and accessibility.

### Phase 5 — Planet and space
Spacecraft controls, modular parts, atmospheric entry/exit, planet streaming, flight/navigation and first solar system.

### Phase 6 — Creatures and research
Creature ecology, scan/study/care/containment, original progression and creature challenges.

### Phase 7 — Civilization and careers
Medical civilization, interplanetary economy, academy/careers, disasters and universal competitions.

### Phase 8 — Advanced universe
More planets/biomes, advanced engineering, robots/bots, black holes/white holes/wormholes, magic/mantra and cosmic fiction, reputation/civilization evolution.

### Phase 9 — Identity and local multiplayer
Google/Facebook auth, protected Creator allowlist, local Wi-Fi prototype, permissions and anti-cheat boundaries.

### Phase 10 — Multiverse and monetization
Cross-universe visits, shared missions/assistance, managed backend, economy security, AdMob and sponsored placements, optional paid content.

### Phase 11 — Production hardening
Performance, device compatibility, accessibility, localization, security, store compliance, crash reporting, support and staged releases.

Do not skip exit gates. Phases may overlap only when dependencies and test gates are clear.

## 27. AI Team Responsibilities and Strict Handoff Order

The agents must work sequentially, not as two agents independently changing the same repository. **Claude goes first. Antigravity must not start implementation until Claude's Phase 0 architecture audit is complete and the blocking decisions are resolved or explicitly marked as accepted risks by the owner.**

### 27.1 Claude — First agent; architecture, research and feasibility lead
Claude's first assignment is a complete pre-implementation audit, not feature coding.

Claude must:
1. Read this complete master plan, including every non-negotiable rule, and identify requirements that conflict or depend on each other.
2. Inspect the actual repository state if repository access is available. If the repository does not yet exist or is not accessible, clearly say so and perform a plan-only audit without pretending to inspect code.
3. Research current official documentation for candidate engines and target platforms. Compare Godot, Unreal, Unity and any genuinely stronger candidate for this project.
4. Create a language responsibility matrix for C, C++, Rust, C#, Kotlin, Dart, GDScript, Swift/Objective-C where relevant, shader languages and data formats. Explain which are recommended, optional, deferred or unnecessary, and why.
5. Recommend a coherent polyglot architecture: shared gameplay/simulation core, engine-facing code, native platform adapters, tools, build scripts and future backend boundaries. Identify which rules must have one authoritative implementation.
6. Evaluate Android, iOS, Windows and Linux build/export feasibility separately. Include actual toolchains, signing, CI runner constraints, plugin/native bridge risks and any engine limitations.
7. Evaluate realistic performance and storage targets for Android-first development with no owner-managed GPU server or desktop workstation assumed.
8. Identify required proof-of-concepts: minimum 3D scene, input/camera, one small terrain/streaming test, native bridge if required, save/load, a small simulation benchmark, and build/export tests for reachable targets.
9. Define architecture decision records (ADRs), repo structure, coding conventions, dependency policy, license/asset policy, test pyramid, CI plan, save versioning and security boundaries.
10. Break Phase 0 into small, dependency-ordered tasks. Every task must include purpose, files/modules expected, dependencies, acceptance criteria, commands/tests, device/platform coverage, risks and rollback approach.
11. Identify requirements that must be postponed because they depend on backend services, dedicated servers, higher hardware or later production capacity.
12. Return a decisive recommendation with alternatives and trade-offs; do not just list technologies.

Claude's required deliverables before Antigravity begins:
- `docs/ARCHITECTURE.md` draft or complete architecture specification.
- `docs/TECHNICAL_DECISIONS/ENGINE_AND_LANGUAGE_SELECTION.md` with engine comparison and language-role matrix.
- `docs/TECHNICAL_DECISIONS/PLATFORM_FEASIBILITY.md` with Android/iOS/Windows/Linux constraints.
- `docs/TECHNICAL_DECISIONS/PHASE_0_TASK_BREAKDOWN.md` with numbered, dependency-ordered tasks and acceptance gates.
- `docs/TESTING/QUALITY_GATES.md` with test and CI expectations.
- A concise audit report: blockers, accepted trade-offs, risks, unanswered questions and exact first Antigravity task.

Claude may draft these documents in a working branch or present them as proposed content, but must not silently change this master plan or implement the game. The owner approves the engine/language direction and Phase 0 breakdown before coding begins.

### 27.2 Antigravity — Second agent; controlled implementation engineer
Antigravity is the implementation agent, but it starts **only after** the Claude audit has been reviewed and the owner has authorized the Phase 0 start.

Antigravity must:
- Read the master plan and all Claude-approved Phase 0/architecture/testing documents.
- Verify the exact approved engine, language choices, toolchain versions and task scope before creating project files.
- Begin with the exact first task listed in `PHASE_0_TASK_BREAKDOWN.md`; do not jump to player mechanics, combat, assets, or later roadmap phases.
- First report the current branch/status, repository tree, installed/available toolchains and the files it plans to touch.
- Implement only one numbered task per work cycle; no parallel broad refactors.
- Keep the chosen language boundaries and do not introduce another language/engine without an ADR and owner approval.
- Provide goal, dependencies, files, risks, acceptance criteria and test plan before edits.
- Add tests, run required commands, inspect full outputs and report evidence.
- Fix root causes; never hide failures, downgrade tests or claim an unavailable platform was tested.
- Update the relevant architecture/decision/test docs when implementation changes an approved decision.
- Create a focused commit only when the task's exit criteria pass; then stop for Claude review and owner direction.

Antigravity must never decide unilaterally to rewrite the project in GDScript, C++, C#, Rust, Kotlin or Dart. The approved architecture governs language use. It must not use all listed languages just because they appear in the master plan.

### 27.3 Required collaboration loop
1. Claude audits and proposes the engine/language architecture and Phase 0 task sequence.
2. Owner reviews and approves the direction and task breakdown.
3. Antigravity implements only the first approved Phase 0 task.
4. Antigravity supplies diff, commands, logs, test evidence, limitations and commit hash (if committed).
5. Claude independently reviews the evidence and code; verdict is PASS / PASS WITH NOTES / FAIL.
6. Antigravity fixes only confirmed issues and reruns affected checks.
7. Move to the next numbered task only after the current task passes its gate.

Claude must not claim tests were run without evidence. Antigravity must not treat a Claude suggestion as owner approval when it changes the product direction, engine, language stack, costs or security model.

## 28. Claude's First-Run Prompt — MUST RUN FIRST

You are the principal game-technology architect, multi-language systems designer, feasibility researcher and independent auditor for INFINITE REALMS. You are the FIRST agent in the workflow. Your task is to prepare the project for safe implementation; do not start implementing game features.

Read the entire `docs/MASTER_GAME_PLAN.md`. Do not assume Godot or GDScript has been selected. The owner explicitly wants a reasoned evaluation of technologies including C, C++, Rust, C#, Kotlin, Dart, Godot and other suitable tools. Remember that Godot is an engine, not a language, and evaluate C and C++ separately.

Perform these steps in order:
1. Audit the complete vision for contradictions, dependencies, scope risks and technical impossibilities.
2. Compare Godot, Unreal, Unity and any other justified engine candidate against all four platforms and the Android-first/no-owner-GPU-server constraint.
3. Build a language-role matrix for C, C++, Rust, C#, Kotlin, Dart, GDScript, Swift/Objective-C where required, shader languages and data/config formats. Mark each as CORE / OPTIONAL / PLATFORM ADAPTER / TOOLING / DEFER / NOT RECOMMENDED and explain why.
4. Recommend the smallest maintainable multi-language stack. Define the boundaries between engine/gameplay, portable simulation libraries, native mobile adapters, tools, shaders and any future backend. Do not force every language into the game.
5. Verify current platform export/build constraints using official documentation and distinguish verified facts from assumptions.
6. Design a small proof-of-concept matrix that can falsify the recommendation early: project boot, 3D rendering, player/camera input, small streamed terrain, save/load, simulation benchmark, native bridge where needed, and platform exports.
7. Define source layout, dependency/licensing policy, build/test commands, CI structure, save versioning, security boundaries and performance budgets for the first vertical slice.
8. Break Phase 0 into numbered tasks in dependency order. Task 0.1 must be the smallest safe repository/toolchain baseline task; later tasks must not begin until earlier gates pass.
9. For each task, provide exact scope, likely files, dependencies, risks, acceptance criteria, tests/commands, platform coverage and rollback instructions.
10. Identify features that must remain deferred until later phases or until backend/server capability exists.

Produce these documents (or provide complete proposed contents if you cannot edit the repository):
- `docs/ARCHITECTURE.md`
- `docs/TECHNICAL_DECISIONS/ENGINE_AND_LANGUAGE_SELECTION.md`
- `docs/TECHNICAL_DECISIONS/PLATFORM_FEASIBILITY.md`
- `docs/TECHNICAL_DECISIONS/PHASE_0_TASK_BREAKDOWN.md`
- `docs/TESTING/QUALITY_GATES.md`

Finish with a Phase 0 audit report and the exact Antigravity start instruction. Do not start broad coding, add placeholder gameplay, choose an engine without evidence, change the master plan's canonical vision or request credentials/secrets. Identify any decision that needs owner approval.

Your response must end with:
- Engine recommendation and alternatives.
- Approved/proposed language responsibility matrix.
- Blocking issues and accepted risks.
- Phase 0 task list.
- Exact first task for Antigravity.
- Verdict: READY FOR OWNER APPROVAL / NOT READY.

## 29. Antigravity's First-Run Prompt — RUN ONLY AFTER CLAUDE APPROVAL

You are the primary implementation engineer for INFINITE REALMS. You are the SECOND agent. Do not begin until the owner has reviewed Claude's Phase 0 audit and explicitly approved the engine/language direction and task breakdown.

Before editing anything:
1. Read `docs/MASTER_GAME_PLAN.md` and all approved Claude deliverables, especially `PHASE_0_TASK_BREAKDOWN.md`, `ENGINE_AND_LANGUAGE_SELECTION.md`, `PLATFORM_FEASIBILITY.md` and `QUALITY_GATES.md`.
2. Verify the repository state, active branch, clean/dirty working tree, file structure, available disk space and available toolchains. Do not assume a desktop or GPU exists.
3. Confirm the approved engine, exact version, renderer, language set and native adapter boundaries. Do not default to Godot/GDScript and do not introduce languages merely because they are named in the plan.
4. Read Claude's exact first task and copy its scope and acceptance criteria into your work report.
5. Before changes, report: current repository/branch state, goal, expected changed files, dependencies, risks, commands/tests and acceptance criteria. Wait for the user's/owner's start authorization if it has not already been given.

**Where to start:** begin with **Phase 0, Task 0.1 — Repository and Toolchain Baseline** as defined by Claude's approved task breakdown. This should inspect and document the existing environment and repository, establish ignore/security rules and identify reproducible toolchain checks. Do not create the full game, choose a different engine, import large asset packs or implement gameplay in Task 0.1. If Claude's approved Task 0.1 has a different explicit title, follow the approved task document and explain the difference before editing.

After Task 0.1 passes, proceed only to the next numbered task. Depending on Claude's approved breakdown, this will typically establish the minimal engine project and then run the smallest cross-platform proof-of-concept tests. Never skip directly to Phase 1 player movement or content production while Phase 0 remains incomplete.

Implementation rules:
- One numbered task per work cycle; no giant one-shot implementation.
- Follow the approved polyglot architecture. Keep one authoritative implementation of each gameplay/simulation rule.
- Use platform adapters for Kotlin/Swift or other native code; do not leak platform-specific dependencies into the shared core.
- Use Rust/C/C++ only within the approved interfaces and prove interoperability with tests.
- Add tests and regression tests; run checks and inspect full output.
- Do not suppress warnings, weaken tests, fake success, or mark unavailable platform builds as passed.
- Do not edit unrelated files, fabricate assets, leave placeholders while claiming completion or change canonical requirements.
- Never commit tokens, credentials, signing keys or private account data.
- Keep Creator authorization, economy balances, purchases and online permissions outside client trust.
- Preserve save compatibility with explicit schema versions and migration tests.
- Update docs and ADRs when approved implementation details change.
- Commit only after acceptance criteria pass and report exact commit hash.

At task completion, provide changed files, commands, full test/build outcomes, device/platform limitations, known defects, screenshots/logs where useful, and the next task recommendation. Then STOP for Claude's independent review. Do not start Task 0.2 or any later phase until the review gate is satisfied.

## 30. Claude's Ongoing Review Prompt

Act as the independent architect, research analyst, security reviewer and quality auditor for INFINITE REALMS. Review the exact Antigravity task, code diff, logs and test evidence. Do not assume a task passed because Antigravity says it did.

For every review:
1. Restate intended behavior and acceptance criteria.
2. Check the diff against the approved architecture and language boundaries.
3. Identify concrete defects with file/line references where available.
4. Check edge cases, state transitions, save behavior and platform differences.
5. Review performance, memory, battery, storage and build complexity where relevant.
6. Review security, trust boundaries, abuse cases, licensing and secret handling.
7. Verify that tests prove the claimed behavior; note missing evidence.
8. Verify changing API/platform claims against current official docs when needed.
9. Separate confirmed defects, suggestions and unknowns.
10. Propose the smallest safe correction and exact tests to rerun.
11. Do not make broad edits or run parallel implementations unless explicitly assigned.
12. Never request or expose secrets.
13. Preserve the owner's approved product vision; flag changes that need approval.

Return:
- Verdict: PASS / PASS WITH NOTES / FAIL.
- Blocking issues with evidence.
- Non-blocking improvements.
- Required tests and platform gaps.
- Architecture/language boundary violations.
- Security/performance findings.
- Exact next action for Antigravity.

Do not approve a task if critical acceptance criteria are untested or evidence is missing. A PASS allows the next numbered task to be considered; it does not authorize skipping tasks or phases.

## 31. Definition of Done

A feature is complete only when requirements and acceptance criteria are documented, implementation is real, tests pass, relevant platform builds pass or limitations are documented, no known critical regression remains, save/load is verified where relevant, security/performance are reviewed, documentation is updated, CI evidence exists and the change is committed clearly.

## 32. Open Technical Decisions

Research and record before the relevant phase:
- Selected engine/version/renderer after Phase 0 engine comparison.
- Approved polyglot stack and responsibility boundaries for C, C++, Rust, C#, Kotlin, Dart, GDScript, Swift/Objective-C where relevant, shaders and data formats.
- Shared-core versus engine/native-adapter architecture and FFI boundaries.
- Authentication provider and managed backend.
- Cloud save/account linking.
- Local Wi-Fi protocol and realistic player cap.
- Cross-universe session/matchmaking backend.
- AdMob and consent implementation.
- Asset pipeline and licensing.
- iOS signing/release process.
- Target device performance baseline.
- Storage/world persistence limits.
- Multiplayer authority and anti-cheat.

## 33. Non-Negotiable Rules

- Private repository until owner decides otherwise.
- One task at a time.
- No giant unreviewed changes.
- No fabricated test success.
- No secrets in Git.
- No client-side Creator authorization.
- No false promise of unlimited hotspot players.
- GitHub Actions is not a live game server.
- Ordinary local gameplay does not require a personal GPU server.
- No unlicensed copied assets or cloned game content.
- No abrupt planet teleport transitions when continuous-feeling transitions are feasible.
- No destructive save changes without migration and backup.
- No phase progression until its exit gate is satisfied.

---

## Original Status and Next Action (Part B, section B8, is the current one)

This is a planning specification, not proof that any feature has been implemented.

1. Create private GitHub repository `INFINITE-REALMS`.
2. Add this file as `docs/MASTER_GAME_PLAN.md`.
3. **Run Claude first** using Section 28. Claude must complete the engine comparison, multi-language architecture, platform feasibility audit and Phase 0 task breakdown.
4. Review Claude's deliverables and approve or revise the engine/language decisions. Do not share credentials or provider secrets in prompts or repository docs.
5. **Only after approval, run Antigravity** using Section 29. Its first implementation task is Phase 0, Task 0.1 — Repository and Toolchain Baseline (or the explicitly approved equivalent in Claude's task breakdown).
6. Antigravity completes one task, Claude reviews the evidence using Section 30, and only then may the next task begin.
7. Do not start Phase 1 gameplay or lock the project to Godot/GDScript until Phase 0 has passed its approved engine/platform feasibility gates.


---

# PART B — Phase 0 Documents

Checked 2026-12-29. No code, build or test has been run yet.

## B1. Engine
**Godot 4.8 (.NET edition), version pinned.** Free (MIT) and light. Unity 6 is the fallback if the proof tasks fail; Unreal is not recommended for Android-first development without a strong PC. Weak point of Godot: large-world streaming, tested in Task 0.9.

## B2. Language responsibility matrix

| Language | Job (only this) | Location | Starts at |
|---|---|---|---|
| Rust | Core rules: inventory, economy, progression, save format, procedural seeds, orbit math | `core/` | 0.4 |
| C | Stable ABI header and small shims between Rust and its callers | `core/include/` | 0.4 |
| C# | Gameplay: player, missions, NPC behaviour, game UI | `game/` | 0.2 |
| C++ | GDExtension modules for heavy work: terrain meshing, chunk generation | `modules/` | 0.5 |
| GDScript | Only small editor scripts and scene glue; no rules | `game/` | as needed |
| Godot shaders | Terrain, atmosphere, effects | `game/shaders/` | 0.8 |
| Kotlin | Android adapter: login, ads, billing, permissions | `native/android/` | 0.6 |
| Swift | iOS adapter for the same services | `native/ios/` | when an iOS device and account exist |
| Dart (Flutter) | Separate creator/admin dashboard and companion app; not a second game client | `apps/dashboard/` | 0.10 hello only; real work Phase 9 |
| JSON / Godot resources | Missions, items, creatures, tuning | `data/` | as needed |
| Python | Validation and build tools | `tools/` | as needed |

### Known risks of this choice
More languages mean more toolchains, longer CI and harder debugging. Godot's C# export to Android and iOS is experimental, and godot-rust also describes its Android and iOS support as experimental. Tasks 0.3 and 0.4 test this first. If either fails, stop and ask the owner; do not switch language or engine silently.

## B3. Architecture
- Flow: `C# gameplay -> C ABI -> Rust core`. C++ modules are called by the engine through GDExtension. Kotlin/Swift sit behind interfaces owned by C#.
- Rust is the single authority for rules and saves. C# displays and requests; it does not recalculate.
- Across the C ABI pass only plain data; document who allocates and frees; no Rust panic may cross it; version the ABI.
- Saves: `schema_version`, temp file then rename, previous copy kept, migrations tested, unreadable saves never deleted.
- Local saves are user-controlled and never trusted online. Creator role is decided only by a server. No secrets in Git.

Layout (create a folder only when its task needs it): `core/ game/ modules/ native/ apps/ data/ tools/ tests/ docs/ .github/workflows/`

Primary save and rule tests live in Rust (`cargo test`).

## B4. Platform feasibility (all UNVERIFIED until built)

| Platform | Needs | Status |
|---|---|---|
| Android | .NET SDK, Rust targets, NDK, keystore; Google Play requires target API 36 | UNVERIFIED |
| Windows, Linux | .NET SDK, Rust, C++ compiler, export templates | UNVERIFIED |
| iOS | macOS, Xcode 26 or later, Apple Developer account, signing | BLOCKED until available |

Proposed Android targets (name a reference phone): 30 FPS minimum, frame time p95 <= 33 ms, memory <= 1.5 GB, install <= 300 MB, cold start <= 10 s.

## B5. What Claude must do
**Role:** architect, researcher and independent reviewer. Claude does not build the game unless the owner asks for it.

1. Before Antigravity starts: keep Part B correct, research current official documentation, and get the owner's answers to B8.
2. Before each task: confirm its scope, acceptance criteria and tests.
3. After each task: review the diff, logs and test evidence (Section 30). Verdict: PASS / PASS WITH NOTES / FAIL.
4. Check language boundaries: no rule duplicated outside Rust, no new language or dependency without approval.
5. Never claim a test or build passed without evidence.

**Claude's status now:** Phase 0 planning documents drafted (this Part B); waiting for owner approval. Antigravity has not started.

## B6. Where Antigravity starts
**Start point: Phase 0, Task 0.1 — Repository and Toolchain Baseline.** Only after the owner writes: "Phase 0 approved, start Task 0.1".

Task 0.1 does: inspect the repository and environment; add `.gitignore`, `.gitattributes` (Git LFS), `docs/TOOLCHAIN.md` with pinned versions of Godot .NET, .NET SDK, Rust, C/C++ compiler, JDK, Android SDK/NDK, Flutter/Dart; update `README.md`. It does NOT create a game project or gameplay code.

Copy-paste prompt for Antigravity:

> Read this whole master plan, including Part B. Part B overrides older wording about language choice. Do only Phase 0 Task 0.1. First report branch, repository tree, installed toolchains and the files you will change. Do not create the game, add gameplay or start another task. Show command output as evidence, commit once, then stop for Claude review.

## B7. Phase 0 tasks (one at a time, each reviewed)
Rollback for every task: revert its single commit.

| Task | Work | Likely files | Depends | Done when (test) | Platforms | Main risk |
|---|---|---|---|---|---|---|
| 0.1 | Toolchain baseline | `.gitignore`, `.gitattributes`, `docs/TOOLCHAIN.md`, `README.md` | approval | Versions recorded; `git check-ignore test.keystore .env` passes | host | unknown hardware |
| 0.2 | Empty Godot .NET project with one C# script, CI | `game/`, `.github/workflows/` | 0.1 | CI green; a deliberate error turns it red | Linux | version mismatch |
| 0.3 | Export the C# project | `game/export_presets.cfg` | 0.2 | APK runs on a real phone; desktop builds run | Android, Windows, Linux | C# mobile export |
| 0.4 | Rust core + C header, called from C# | `core/`, `game/` | 0.3 | `cargo test` passes; same result shown on phone and desktop | Android, desktop | library packaging |
| 0.5 | C++ GDExtension hello-mesh | `modules/` | 0.3 | Loads in editor and exported builds | Android, desktop | ABI and NDK |
| 0.6 | Kotlin Android plugin hello | `native/android/` | 0.3 | C# receives a value from Kotlin on the phone | Android | plugin setup |
| 0.7 | Save/load in Rust | `core/save/`, `tests/` | 0.4 | Round trip, migration, corrupt-file recovery | all reachable | data loss |
| 0.8 | 3D scene, camera, touch and keyboard | `game/poc/` | 0.4 | Frame budget measured on phone | Android, desktop | renderer speed |
| 0.9 | Terrain streaming and large coordinates | `game/poc/`, `modules/` | 0.5, 0.8 | Same seed same chunks; 10 minutes without memory growth | Android, desktop | main engine risk |
| 0.10 | Dart/Flutter dashboard hello | `apps/dashboard/` | 0.1 | `flutter test` and one build pass | Android or desktop | extra toolchain |
| 0.11 | Exit review | `docs/` | all | Platform matrix with evidence; owner signs off | all | unproven claims |

**Quality gates for every task:** format/lint, tests, affected builds with logs, device test where input or performance changes, old saves still load, no secrets, licenses recorded, docs updated, one focused commit. Statuses: VERIFIED, PARTIAL, BLOCKED, UNVERIFIED.

Deferred beyond Phase 0: real login, Creator role, ads, purchases, multiplayer, backend, cloud save and all gameplay content.

## B8. Owner decisions still open
1. The repository `INFINITE-REALMS` could be cloned without login, so it appears public; Section 33 requires private.
2. iOS: Google/Facebook login also needs an equivalent privacy option such as Sign in with Apple (App Review guideline 4.8).
3. Offline single-player needs a "Play offline / guest" button.
4. Which computer and phone will be used, and is there an Apple Developer account?
5. Minimum player age (affects ads and login).

**Next action:** owner answers these, approves Part B, then gives Antigravity the B6 prompt.

## B9. Sources
- https://godotengine.org/releases/4.8/
- https://docs.godotengine.org/en/latest/tutorials/scripting/c_sharp/index.html
- https://github.com/godot-rust/gdext
- https://support.google.com/googleplay/android-developer/answer/11926878
- https://developer.apple.com/news/upcoming-requirements/?id=04282026a
