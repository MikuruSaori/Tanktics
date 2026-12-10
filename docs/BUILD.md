# Play, set up, or build Tanktics

**Windows, ready to play:** download [Tanktics-Windows.zip](https://github.com/MikuruSaori/Tanktics/releases/download/release-v0.4.0/Tanktics-Windows.zip), extract the entire ZIP to a writable folder, then open **Tanktics.exe**. All game data, movies and music are included. Requires 64-bit Windows 10 or 11. Keep the extracted folders together; no compiler, original disc, or separate download is needed for this package.

**Android:** the [ready-to-install APK](https://github.com/MikuruSaori/Tanktics/releases/download/release-v0.4.0/Tanktics-To-Go.apk) is self-contained and includes the game data, movies and music. See [Install on Android](#install-on-android).

**Windows setup and source builds:** you need your own English copy of the original Tanktics. The easiest supported input is an **extracted game RIP or a ZIP containing that RIP**. This is the starting point used to develop the port.

## Archived Windows setup

This archived installer builds **Version 0.2**. For the current version, use the ready-to-play Windows ZIP above or the [source-build instructions](#windows-build-from-source). Requires 64-bit Windows 10 or 11.

1. Download [Tanktics-Setup.exe](https://github.com/MikuruSaori/Tanktics/releases/download/v0.2.0-preview/Tanktics-Setup.exe)
2. Open it and choose your original game folder with **Folder...**, or its RIP archive with **ZIP...**
3. Choose an empty installation folder and click **Install Tanktics**
4. When setup finishes, use the **Tanktics** desktop shortcut

Setup reads your original game files, downloads the port source and build tools, imports the upscaled movies and recovered CD soundtrack, prepares the game assets, and builds the Windows application. It does not run the old game executable or change your original copy. An internet connection is needed for setup; the finished game works offline. The first build can take a while and needs several gigabytes of free space. Detailed progress is saved in `setup.log` inside the installation folder.

Setup installs into your user folder without requiring a system-wide compiler or Node.js installation. It preserves an existing Tanktics desktop shortcut, using `Tanktics (Native)` if necessary. Choose a fresh folder; this first setup version does not overwrite an existing installation or migrate saves.

### Starting from a CD or ISO

Install or extract your original game first, then choose the resulting Tanktics folder. **The setup launcher does not directly unpack disc images or InstallShield installers yet.** A disc image may contain an installer rather than the finished game files. Some images described as ISO releases are actually CloneCD `.ccd/.img/.sub` sets.

The selected game folder must contain:

```text
tanktics.exe
data/
  tankdata.bin
  hstable
  audio/
    stnwin.wav   stnlose.wav
    medwin.wav   medlose.wav
    modwin.wav   modlose.wav
    futwin.wav   futlose.wav
```

The folder picker can find this layout inside a containing folder or ZIP. The command-line setup below expects the folder directly containing `tanktics.exe`.

### Supported original version

The asset readers currently support the English edition with these SHA-256 hashes:

| Original file | SHA-256 |
| --- | --- |
| `tanktics.exe` | `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10` |
| `data/tankdata.bin` | `65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f` |

Setup checks these files and reports unsupported versions instead of silently preparing incompatible data. It never downloads the original game executable or archive.

## Movies and music

Setup automatically downloads the separate [Tanktics media pack](https://github.com/MikuruSaori/Tanktics/releases/download/media-v1/Tanktics-Media.zip). It contains all seven upscaled movies and eleven recovered CD music tracks. The original RIP used for development lacked the full CD soundtrack; the media pack supplies it without requiring you to rip the CD separately.

The media pack does not contain `tanktics.exe`, `tankdata.bin`, personal saves or settings. The source repository does not contain the movie/audio files. Setup verifies the pack's checksum and each media file before importing it into the finished build.

## Windows: build from source

Use this route if you prefer a command line or want to edit the port. Install [Git](https://git-scm.com/downloads) and [Node.js LTS](https://nodejs.org/), then open PowerShell:

```powershell
git clone --branch release-v0.4.0 https://github.com/MikuruSaori/Tanktics.git
cd Tanktics
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\setup.ps1 -GamePath "D:\Games\Tanktics"
```

Replace `D:\Games\Tanktics` with your original game folder. The script downloads the tested LLVM-MinGW compiler, SDL3 development files and media pack into the local project, verifies their checksums, prepares runtime assets and compiles the combined game. It does not modify system PATH permanently.

Launch from the project folder:

```powershell
.\native-prototype\bin\tanktics-menu.exe --lock-campaign
```

The historical output filename `tanktics-menu.exe` runs the combined game. `--lock-campaign` enables normal mission progression.

### Existing dependencies or offline preparation

You can supply the media ZIP and an existing compiler/SDL installation:

```powershell
.\scripts\setup.ps1 -GamePath "D:\Games\Tanktics" -MediaPack "D:\Downloads\Tanktics-Media.zip" -Compiler "D:\Tools\llvm-mingw\bin\clang++.exe" -SDLRoot "D:\Tools\SDL3\x86_64-w64-mingw32"
```

With those inputs already available, this route does not need setup downloads. The tested toolchain is LLVM-MinGW 20261006 UCRT x64 and SDL 3.4.18. `-PrepareOnly` imports the original game/media and generates the runtime without compiling Windows; it is also useful for Android development.

For later Windows rebuilds after setup:

```powershell
.\native-prototype\build.ps1 -Compiler ".\native-prototype\deps\llvm\llvm-mingw-20261006-ucrt-x86_64\bin\clang++.exe" -SDLRoot ".\native-prototype\deps\sdl\SDL3-3.4.18\x86_64-w64-mingw32"
```

## Update an existing Windows installation

1. Close Tanktics and back up the `native-prototype/saves` folder inside your installation
2. Download [Tanktics-Windows-Update.zip](https://github.com/MikuruSaori/Tanktics/releases/download/release-v0.4.0/Tanktics-Windows-Update.zip)
3. Extract its contents directly into your installation’s `native-prototype/bin` folder, replacing matching files
4. Launch with your existing desktop shortcut

The update ZIP contains the executable and required DLLs, not game data, saves or settings. It works with installations prepared by Tanktics Setup. Keep the rest of your installation intact; new users should download the full Windows ZIP instead. Older releases remain available on the [Releases page](https://github.com/MikuruSaori/Tanktics/releases).

## Install on Android

[Download Tanktics-To-Go.apk](https://github.com/MikuruSaori/Tanktics/releases/download/release-v0.4.0/Tanktics-To-Go.apk) to your phone, then open it from Downloads. If Android asks, allow installation from the browser or file manager you used. Install the app and open Tanktics. The full package contains the game data, seven enhanced movies and eleven music tracks. No PC, source build or separate asset preparation is required for this download.

Requires Android 9 or newer on a 64-bit ARM device. Allow additional storage for the unpacked game data on first launch. Gesture help is available from **Controls > Help** in the main and pause menus. Keep your existing app installed when updating so its saves are retained.

## Android developers

The mobile port targets **64-bit ARM devices running Android 9 or newer**. A full APK contains the prepared runtime. The ready-to-install download above is the simplest way to play; the following steps are for building from source.

First prepare a runtime with the Windows source checkout above, using `-PrepareOnly` if you do not need its Windows executable. Then get the Android source separately:

```powershell
git clone --branch codex/android-core-sync https://github.com/MikuruSaori/Tanktics.git Tanktics-Android
cd Tanktics-Android
.\scripts\build-android.ps1 -RuntimeRoot "D:\Projects\Tanktics"
```

Replace `D:\Projects\Tanktics` with the prepared runtime project. The Android build also requires JDK 17, SDK platform/build-tools 35, NDK 28.2.13676358, CMake 3.31.6 and SDL 3.4.18 source under that runtime's `native-prototype/deps/android/`. **The Windows setup does not install the Android toolchain.** The current Android build additionally expects a Stone Age 1 screenshot for its Controls preview; prepare it with `scripts/prepare-android-controls.ps1 -RuntimeRoot ... -SourceImage ...` before building. Android packaging remains a developer workflow, rather than a one-click installer.

The output is `android/app/build/outputs/apk/debug/app-debug.apk`. Use a full build for a new device; `-UpdateOnly` requires an existing installation with matching runtime data. Signing certificates must match when updating an existing app. On mobile, gesture instructions are available at **Controls > Help** from the main or pause menu.

## Troubleshooting

- **Unsupported original file:** compare the hashes above. Other editions are not automatically compatible
- **Setup failed:** read `setup.log` and `setup-errors.log` in its installation folder. Asset-preparation details are in the source checkout's `native-prototype/setup-assets.log`
- **A source-build input differs:** use a fresh checkout rather than replacing a working runtime or saves
- **Windows fails before opening:** keep SDL3 and the compiler runtime DLLs beside the executable; the build copies them there
- **Moving a working copy:** move its source/runtime folder as a unit and update the shortcut target and working directory

## Why provide both setup and source instructions?

Other reconstruction projects use both patterns: [SM64's decompilation](https://github.com/n64decomp/sm64) extracts assets from a user-supplied game before building, while [DevilutionX](https://github.com/diasurgical/DevilutionX/blob/master/docs/installing.md) offers packages plus original-data instructions and [OpenRCT2](https://github.com/OpenRCT2/OpenRCT2) offers downloads alongside source-build instructions. Tanktics provides ready-to-play downloads as well as a Windows setup launcher that automates building from your own original files.
