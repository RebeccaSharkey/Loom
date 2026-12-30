# Building the Engine

For working on Loom itself, and for setting the repository up on a new machine.

---

## Prerequisites

| Tool | Notes |
|---|---|
| Visual Studio C++ Build Tools | Windows x64. Presets select the newest installed VS; consumers must match the SDK compiler version. |
| CMake 3.25+ | CMake 4.2+ for VS 2026. Bundled with CLion, or install standalone and add it to PATH. |
| vcpkg | Needed to build the engine. Not needed to *use* an installed one. |
| Git | With Git LFS if you intend to commit binary assets. |

### Set up vcpkg

```powershell
git clone https://github.com/microsoft/vcpkg C:\dev\vcpkg
C:\dev\vcpkg\bootstrap-vcpkg.bat
[Environment]::SetEnvironmentVariable('VCPKG_ROOT','C:\dev\vcpkg','User')
```

**Open a new terminal afterwards.** `CMakePresets.json` reads `$env{VCPKG_ROOT}`
at configure time, and running processes do not see newly set variables.

Dependencies are declared in `vcpkg.json` and installed automatically during
CMake configure — you never run `vcpkg install` by hand.

---

## Clone and build

```powershell
git clone https://github.com/RebeccaSharkey/Loom.git
cd Loom
```

```powershell
.\Tools\Build.bat
```

That configures and builds both Debug and Release. Artifacts land in `Build\`.

The first configure is slow: vcpkg builds SDL3 from source. Later configures
reuse the binary cache and take seconds.

To build a single configuration:

```powershell
.\Tools\Build.ps1 -Config Debug
```

---

## Install your changes

Building does **not** update the engine that your games use. An install is a
snapshot, so games keep seeing the old engine until you install again.

```powershell
.\Tools\Install.bat
```

This does a **clean install**: it deletes the target folder, builds both
configurations, installs them, and sets `LOOM_ROOT`. Press Enter at the prompt to
reuse your current install location.

After installation it asks **Add Loom to your Start menu? [y/N]**. Choose yes to
create or update a per-user **Loom** shortcut pointing to the installed Loom.exe.
Updates at the same installation path keep that shortcut working. Choosing no
leaves existing shortcuts unchanged. This does not require administrator rights.

Scripted `-Yes` installs skip this optional prompt by default. Use `-StartMenu Add`
to create/update the shortcut explicitly, or `-StartMenu Skip` to skip it.

The installer refuses to delete a folder that is not an existing Loom install, so
a mistyped path cannot destroy unrelated files.

Avoid `C:\Program Files` — it requires administrator rights on every install, and
you will be doing this often.

---

## Repository layout

```
Loom/
├── CMake/                LoomConfig.cmake.in, LoomProject.cmake (shipped in the install)
├── Docs/                 This documentation
├── LoomEngine/
│   ├── LoomCore/         Application, window, input, events, log
│   ├── LoomMath/         Native mathematics and private SIMD implementations
│   └── LoomRender2D/     2D renderer (stub)
├── Sandbox/              Example application for engine development
├── Tools/                Build.bat, Install.bat and their PowerShell scripts
├── CMakePresets.json     Generator, toolchain and triplet
└── vcpkg.json            Dependency manifest
```

`Sandbox` builds as part of the engine and is for trying things out. It is never
installed.

Every game links `Loom::Core` and `Loom::Math`. Core also links Math publicly
so existing targets that link only Core can still use math through `LoomEngine.h`.

---

## Adding a module

1. Create `LoomEngine/LoomYourModule/` with `Include/` and `Source/`.
2. Give it a `CMakeLists.txt` that mirrors `LoomRender2D`: a `STATIC` library,
   a `Loom::YourModule` alias, `set_target_properties(... EXPORT_NAME YourModule)`,
   and `$<BUILD_INTERFACE>` / `$<INSTALL_INTERFACE:include/LoomYourModule>`.
3. Add it to `LoomEngine/CMakeLists.txt`.
4. In the root `CMakeLists.txt`, add install rules following the existing pattern:
   its own `EXPORT LoomYourModuleTargets`, its own header install destination.

`LoomConfig.cmake` discovers modules by looking for `Loom<Name>Targets.cmake`, so
no change is needed there — a game can request `COMPONENTS YourModule` as soon as
the module installs.

### Link visibility

If a module's **public headers** include another module's headers, link it
`PUBLIC` so the include directory propagates. If it is only used inside `.cpp`
files, use `PRIVATE` — that is why SDL3 is `PRIVATE` on `LoomCore` and invisible
to games.

---

## Conventions that matter

**Never include an SDL header from any public engine header.** Third-party
headers stay in private implementation files. This keeps games from needing to know
what the engine is built on.

**`CMAKE_DEBUG_POSTFIX` is load-bearing.** Debug libraries get a `d` suffix so
they can coexist with Release in one install. Remove it and the second install
silently overwrites the first, producing `_ITERATOR_DEBUG_LEVEL` link errors in
consuming projects.

Loom builds static libraries for the SDK.

---

## Releasing

1. Commit the changes you want to ship on `main`. Start with a clean working tree.
2. Double-click `Tools\UpdateVersion.bat` and enter the next `major.minor.patch`
   version without a `v` prefix. **Pressing Enter starts publication.**

The updater checks `origin/main` and the proposed tag, then updates CMake, vcpkg,
the starter descriptor and both guides. It commits those five files, pushes
`main`, tags that exact commit and pushes the tag. Backups are stored in
`Generated/VersionUpdates`. If the commit fails, the updater restores the version
files and stops. To update your local SDK, run `Tools\Install.bat`.

If a push fails, leave the release commit at the tip of `main` and run the
updater again with the same version. It resumes without another commit and
never replaces a published tag. For scripting, `UpdateVersion.bat -Version <version>`
performs the same release without prompting for a version.

Only a new version tag starts the [Release workflow](https://github.com/RebeccaSharkey/Loom/actions/workflows/release.yml).
It checks the tag against CMake, vcpkg and the starter project, then builds the
Windows x64 SDK in Debug and Release. GitHub publishes `Loom-v0.3.1-win64.zip`
with a download link, linked commit titles since the previous version and a
link to the full comparison. Merge commits are omitted from the list.

---

## Build state gets stale

Most confusing failures in this project have turned out to be caches, not code.
If behaviour does not match what you just wrote, suspect the build tree first:

```powershell
cmake --preset msvc --fresh
```

Changing a toolchain file, triplet, generator or compiler **requires** a fresh
tree — those are read once when a build directory is first configured and are
ignored on later runs.

The same applies to installs: editing engine source changes nothing for games
until you run `Tools\Install.bat` again.
