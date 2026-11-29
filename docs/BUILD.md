# Build and run Tanktics

The current port has separate [Windows](https://github.com/MikuruSaori/Tanktics/tree/codex/pc-display-aspects) and [Android](https://github.com/MikuruSaori/Tanktics/tree/codex/android-core-sync) source branches. Use the branch for the platform you want to build.

## If you already have a test build

**Windows:** use the Tanktics shortcut supplied with the build. Keep the executable together with its runtime libraries and game-data folders.

**Android:** open the supplied APK on the phone and choose Install. If Android asks, allow installation from the app you used to open the file. The full testing APK contains its runtime data; an update-only APK requires an existing installation with matching data. Gesture instructions are under **Controls > Help**, accessible from the main menu or pause menu.

There is no public installer download on this repository yet.

## Before building from source

You need your own copy of the original game. Commercial assets, generated game-data caches, generated headers, and downloaded dependencies are excluded from Git.

A fresh clone is **not yet a ready-to-build game folder**. The build commands below assume a prepared local runtime: original data under `game/`, generated menu assets under `native-prototype/assets/`, world caches under `native-prototype/bin/world-assets/`, and the generated headers and media used by the selected branch. The `prepare-*.cjs` scripts contain the asset-preparation tools; some expect earlier generated inputs. A complete clean-clone setup workflow is still being developed.

All commands below run from the repository root.

## Windows

Requirements:

- 64-bit Windows
- A C++17 compiler compatible with the project's MinGW build scripts
- SDL3 development files for the same architecture (current development uses SDL 3.4.18)
- Node.js and PowerShell
- The prepared game data and media described above

Get the current source:

```powershell
git clone --branch codex/pc-display-aspects https://github.com/MikuruSaori/Tanktics.git
cd Tanktics
```

Build with your compiler and SDL installation. Adjust these example paths to match your setup:

```powershell
.\native-prototype\build.ps1 -Compiler ".\native-prototype\deps\llvm\llvm-mingw-20261006-ucrt-x86_64\bin\clang++.exe" -SDLRoot ".\native-prototype\deps\sdl\SDL3-3.4.18\x86_64-w64-mingw32"
```

The script prepares menu assets, builds the combined game, copies the required runtime libraries, and runs its frontend checks. Its output retains the historical filename `tanktics-menu.exe`; it runs the combined game:

```powershell
.\native-prototype\bin\tanktics-menu.exe --lock-campaign
```

The `--lock-campaign` option enables normal mission progression. Saves and settings live beside the local runtime and are not part of Git.

## Android

The current Android build targets **64-bit ARM devices running Android 9 or newer**.

In addition to prepared runtime data, the build scripts expect the Android toolchain under `native-prototype/deps/android/`: JDK 17, the Android SDK with platform/build-tools 35, NDK 28.2.13676358, CMake 3.31.6, and the SDL 3.4.18 source tree. These dependencies are not downloaded by cloning this repository.

Get the Android source:

```powershell
git clone --branch codex/android-core-sync https://github.com/MikuruSaori/Tanktics.git Tanktics-Android
cd Tanktics-Android
```

Once the runtime and toolchain are prepared, create a full testing APK:

```powershell
.\scripts\build-android.ps1 -RuntimeRoot .
```

The output is `android/app/build/outputs/apk/debug/app-debug.apk`. This is a signed development package. Use a full build for a new device; `-UpdateOnly` packages are for existing installations with matching runtime data.

## Common problems

- **Missing game data, generated header, or media:** cloning the source does not supply the prepared runtime. Check the required folders above and the error's named input.
- **Windows app fails before opening:** check that SDL3 and the compiler's required runtime DLLs are beside the executable.
- **Android update will not install:** the installed app and new APK must have compatible signing certificates. Back up saves before uninstalling an existing copy.

## Relocate an existing working copy

Keep the runtime's relative folder structure intact. Move the prepared project as a unit, then update shortcuts and local toolchain paths. Back up saves and settings first. Generated assets and dependencies must move with the copy; Git alone does not contain them.

See the [project map](PROJECT-MAP.md) for the source and asset layout.
