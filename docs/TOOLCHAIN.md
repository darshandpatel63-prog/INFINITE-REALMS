# INFINITE REALMS — Toolchain Baseline

**Phase:** Phase 0, Task 0.1 (Repository and Toolchain Baseline)  
**Recorded:** 2026-12-28 (UTC)  
**Host observed:** Linux `x86_64` (`devbox`, kernel `6.18.65`, Ubuntu 24.04 container, `85G` free disk on `/`)  
**Scope:** Baseline inventory only. No game project, engine export, or gameplay code has been created or tested yet.

> Do not claim a version is installed or verified unless it was directly inspected via command output. Pin exact patch/build hashes as each missing toolchain is installed in its respective Phase 0 task.

---

## 1. Repository State

| Field | Observed Value |
|---|---|
| Repository | `darshandpatel63-prog/INFINITE-REALMS` |
| Active branch | `main` (tracks `origin/main`) |
| Visibility | **PUBLIC** (`isPrivate: false`) — **CONFLICT:** Master Plan Section 33 & B8 #1 require **PRIVATE** |
| Pre-Task 0.1 HEAD | `e3d784c` |

---

## 2. Toolchain Matrix

| Tool / Component | Target / Pinned per Plan (Part B) | Observed on Host | Status | First Needed |
|---|---|---|---|---|
| **Git** | Any current 2.x | `2.56.1` | VERIFIED | Task 0.1 |
| **Git LFS** | Required for binary assets in `.gitattributes` | **NOT INSTALLED** | UNVERIFIED (missing) | Before committing binary assets |
| **Godot Engine (.NET edition)** | `4.8.stable.mono.official.6b1d9928d` (SHA512 `1f1c7470...337ca6c` verified in CI) | **NOT INSTALLED on VM** (verified in GitHub Actions `ubuntu-24.04`) | VERIFIED (CI) / UNVERIFIED (VM) | Task 0.2 |
| **Godot Export Templates (.NET)** | `4.8.stable.mono` (`Godot_v4.8-stable_mono_export_templates.tpz`, SHA512 `50110c08...30992c` verified in CI) | **NOT INSTALLED on VM** (verified in GitHub Actions `ubuntu-24.04`) | VERIFIED (CI) / UNVERIFIED (VM) | Task 0.3 |
| **.NET SDK** | Required by Godot `4.8` .NET (verify exact TFM in Task 0.2) | `8.0.134`, `10.0.115` (`dotnet --version` -> `10.0.115`) | VERIFIED (host) | Task 0.2 |
| **Rust (`rustc` / `cargo`)** | Pin via `rust-toolchain.toml` in Task 0.4 | `rustc 1.100.0 (0ef1bc386 2026-11-09)`, `cargo 1.100.0 (3acc79c0c 2026-11-05)` | VERIFIED (host) | Task 0.4 |
| **Rust targets** | Host + Android (`aarch64-linux-android`, etc.) + Windows/iOS as needed | `x86_64-unknown-linux-gnu` only | PARTIAL | Task 0.4 |
| **C / C++ compilers** | GCC/Clang for GDExtension & C ABI shims | `gcc 13.3.0`, `g++ 13.3.0`, `clang 18.1.3` | VERIFIED (host) | Task 0.4 / 0.5 |
| **CMake / Ninja** | Native build system for C/C++ | `cmake 3.28.3`, `ninja 1.11.1` | VERIFIED (host) | Task 0.5 |
| **JDK (`java` / `javac`)** | OpenJDK 17 or 21 compatible with Gradle/AGP & Godot Android export | `openjdk 21.0.13.0.3` / `javac 21.0.13.0.3` | VERIFIED (host) | Task 0.3 / 0.6 |
| **Gradle** | Pin via Gradle wrapper inside `native/android/` in Task 0.6 | `8.8` | VERIFIED (host) | Task 0.6 |
| **Android SDK** | Google Play target API **36** (per Part B B4) | `ANDROID_HOME=/opt/android-sdk`; platforms: `android-34`, `android-35`, `android-36`; build-tools: `33.0.2`, `34.0.0`, `35.0.0` (`ANDROID_SDK_ROOT` unset) | PARTIAL (API 36 present; build-tools 36 not installed) | Task 0.3 / 0.6 |
| **Android NDK** | Pin exact NDK version required by Godot 4.8 / Rust / GDExtension | **NOT INSTALLED** (`ANDROID_NDK_HOME` unset; no `/opt/android-sdk/ndk`) | UNVERIFIED (missing) | Task 0.4 / 0.5 |
| **Flutter / Dart** | Companion / creator dashboard (`apps/dashboard/`) | Flutter `3.50.0` (stable), Dart `3.14.0` (`linux_x64`) | VERIFIED (host) | Task 0.10 |
| **Python** | Validation & build tooling (`tools/`) | `Python 3.12.16` | VERIFIED (host) | As needed |
| **iOS / macOS / Xcode** | macOS + Xcode 26+ + Apple Developer account (per Part B B4) | Linux host; unavailable | BLOCKED | When macOS/account available |
| **Windows export testing** | Windows host or CI runner | Linux host; unverified | UNVERIFIED | Task 0.3 |

---

## 3. Target Platform & Environment Notes

- **Android (primary mobile target):** Proposed budget from Part B B4 (requires owner-named reference phone): 30 FPS minimum, frame time p95 <= 33 ms, memory <= 1.5 GB, install <= 300 MB, cold start <= 10 s.
- **No physical Android device** is attached to this remote Linux VM; APK runtime testing must be performed on an owner device or explicitly documented as `UNVERIFIED` / `PARTIAL`.
- **No GPU server or dedicated multiplayer server** exists; local gameplay runs on-device, and GitHub Actions is CI only (not a live game server).
- **Godot C# & Rust mobile risk (from Part B B2):** Godot's C# export to Android/iOS and `godot-rust` mobile support are marked experimental; Tasks 0.3 and 0.4 are gate tests before any gameplay work.
- **Git LFS warning:** `.gitattributes` defines LFS rules for binary assets. Install `git-lfs` and run `git lfs install` before adding PNG/GLB/WAV/etc. files to Git.

---

## 4. Reproducible Inspection Commands

```bash
git status && git branch -a && git remote -v
gh repo view darshandpatel63-prog/INFINITE-REALMS --json name,visibility,isPrivate,defaultBranchRef
for cmd in git git-lfs godot godot4 dotnet rustc cargo gcc g++ clang cmake ninja python3 java javac gradle flutter dart; do
  command -v "$cmd" >/dev/null && printf "%-10s: %s\n" "$cmd" "$("$cmd" --version 2>&1 | head -n 1)" || printf "%-10s: NOT INSTALLED\n" "$cmd"
done
dotnet --list-sdks
rustup target list --installed
ls -la /opt/android-sdk/platforms /opt/android-sdk/build-tools /opt/android-sdk/ndk
git check-ignore -v test.keystore .env
```

---

## 5. Pending Pins & Open Decisions (from Master Plan B8)

1. Switch GitHub repository visibility from `PUBLIC` to `PRIVATE` (requires owner confirmation/action).
2. Confirm exact Godot `4.8` (.NET) patch release and SHA-256 checksum in Task 0.2.
3. Confirm Android NDK version and install `git-lfs` + Android Rust targets before Tasks 0.4–0.5.
4. Name target PC and Android reference phone model, and confirm Apple Developer account availability.
5. Confirm iOS Sign in with Apple decision, offline/guest mode button, and minimum player age.
