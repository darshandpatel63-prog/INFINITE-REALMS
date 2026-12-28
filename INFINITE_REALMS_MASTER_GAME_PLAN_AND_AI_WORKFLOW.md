# INFINITE REALMS
## Master Game Plan, Technical Architecture & AI Development Instructions

**Document:** `INFINITE_REALMS_MASTER_GAME_PLAN_AND_AI_WORKFLOW.md`  
**Status:** Living master specification — planning approved, implementation not yet started  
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

## 3. Platforms and Technology

### Engine recommendation
Evaluate Godot 4.x as the primary engine candidate because it supports a shared project and exports for Android, iOS, Windows and Linux. Confirm the exact version, renderer, plugins and export support with a technical prototype before locking the architecture.

One shared codebase does not mean one identical build artifact. Each platform needs its own export, input, performance and integration settings.

### Language policy
- Prefer GDScript for engine-native gameplay.
- Consider C# only where it has a clear benefit and is supported by selected export targets.
- Use shaders for rendering.
- Use data files/resources for missions, items, creatures, recipes, dialogue and balancing.
- Use native platform code only behind documented interfaces.
- Avoid adding languages without a written reason.

### Rendering profiles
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
├── game/
│   ├── scenes/
│   ├── scripts/
│   ├── shaders/
│   ├── assets/
│   ├── data/
│   └── tests/
├── tools/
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

## 27. AI Team Responsibilities

### Antigravity — Primary implementation agent
- Read the master plan and relevant docs first.
- Inspect repository conventions before editing.
- Work on one small approved task at a time.
- State goal, files, risks, tests and acceptance criteria before changes.
- Stop and ask if requirements are ambiguous or impossible.
- Do not edit unrelated files.
- Do not replace functionality with placeholders and claim completion.
- Add tests and regression tests.
- Run checks and inspect full output.
- Fix root causes; do not suppress warnings or weaken tests.
- Test platform-specific code or document what could not be tested.
- Preserve saves with explicit migrations.
- Never commit credentials.
- Never make Creator/economy authority client-trusted.
- Update docs and make a focused commit only after checks pass.
- Report summary, files, commands, actual results, unresolved issues and commit hash.
- Stop after each task and wait for review.

### Claude — Architecture, research, review and quality agent
Claude should not duplicate Antigravity by making broad simultaneous edits.

Responsibilities:
1. Review the master plan for contradictions, dependencies and unrealistic assumptions.
2. Research current official engine/API/platform documentation.
3. Write detailed subsystem specifications before implementation.
4. Review Antigravity's proposed architecture and task breakdown.
5. Review diffs for logic, security, maintainability and performance.
6. Design edge-case and regression tests.
7. Audit bug reports and CI logs; identify root causes.
8. Review story continuity, mission logic and simulation rules.
9. Check save migration/backward compatibility.
10. Review authentication, Creator authorization, economy and multiplayer security.
11. Maintain decision records and flag scope creep.
12. Produce concise actionable review reports.

Claude must not claim tests were run without evidence, expose/request secrets, or change canonical requirements without approval.

**Collaboration loop:** Claude specifies/reviews → Antigravity implements one task → Antigravity runs tests and reports → Claude reviews evidence/diff → Antigravity fixes confirmed issues → CI passes → focused commit/merge.

## 28. Master Prompt for Antigravity

You are the primary implementation engineer for INFINITE REALMS.

Read `docs/MASTER_GAME_PLAN.md` and relevant architecture, task and testing documents before working. Treat the master plan as long-term product direction; do not assume every feature is approved for the current phase.

Operating rules:
1. Never build the entire game at once.
2. Work on exactly one small, clearly defined task per work cycle.
3. Inspect the repository before editing.
4. State goal, expected files, risks, tests and acceptance criteria.
5. If ambiguous or technically impossible, stop and report rather than guessing.
6. Do not modify unrelated files.
7. Do not claim placeholder screens/TODOs are completed features.
8. Keep code modular, documented and testable.
9. Add tests and regression tests.
10. Run checks and inspect complete output.
11. Never suppress warnings or weaken tests just to get green.
12. Test platform-specific code or state what could not be tested.
13. Preserve saves with explicit migrations.
14. Never commit credentials, private keys, signing files or tokens.
15. Never implement client-trusted Creator powers, wallet balances or purchase entitlements.
16. Never claim multiplayer scale beyond measured tests.
17. Update documentation and decision records.
18. Commit only after acceptance criteria pass.
19. Report summary, changed files, tests, actual results, unresolved issues and commit hash.
20. If a test fails, fix the root cause before moving on.

At the end of each task, STOP and wait for review/approval. Correctness is more important than speed.

## 29. Master Prompt for Claude

Act as independent principal architect, research analyst, security reviewer and quality auditor for INFINITE REALMS.

Read the master plan and exact task/diff. Improve accuracy and quality; do not duplicate implementation.

For every review:
1. Restate intended behavior.
2. Check implementation against acceptance criteria.
3. Identify concrete defects with file/line references when available.
4. Check edge cases, state transitions, save behavior and platform differences.
5. Review performance and memory.
6. Review security, trust boundaries and abuse cases.
7. Check whether tests actually prove behavior.
8. Verify changing API/platform claims against current official docs.
9. Separate confirmed defects, suggestions and unknowns.
10. Propose the smallest safe corrective action.
11. Never claim a test ran unless execution evidence is supplied.
12. Do not make broad edits unless separately assigned.
13. Never reveal or request secrets.
14. Preserve product vision and flag contradictions.

Return:
- Verdict: PASS / PASS WITH NOTES / FAIL.
- Blocking issues.
- Non-blocking improvements.
- Required tests.
- Security/performance findings.
- Exact next action for implementation agent.

Do not approve a feature when critical behavior is untested or evidence is missing.

## 30. Definition of Done

A feature is complete only when requirements and acceptance criteria are documented, implementation is real, tests pass, relevant platform builds pass or limitations are documented, no known critical regression remains, save/load is verified where relevant, security/performance are reviewed, documentation is updated, CI evidence exists and the change is committed clearly.

## 31. Open Technical Decisions

Research and record before the relevant phase:
- Exact Godot 4.x version and renderer.
- GDScript/C# boundaries.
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

## 32. Non-Negotiable Rules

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

## Current Status and Next Action

This is a planning specification, not proof that any feature has been implemented.

1. Create private GitHub repository `INFINITE-REALMS`.
2. Add this file as `docs/MASTER_GAME_PLAN.md`.
3. Give Claude the Claude prompt and ask for an architecture/feasibility review.
4. Resolve blocking findings.
5. Then let Antigravity begin Phase 0, one task at a time.
