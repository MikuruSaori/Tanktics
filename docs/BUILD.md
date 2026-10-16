# Reproduce the native Windows build

## Inputs

- Windows x64, Node.js24 (tested24.22.0), a C++17 compiler and SDL3 development package.
- Tested local dependencies: LLVM-MinGW20261006 UCRT x64 / Clang23.1.3 and SDL3 3.4.18 MinGW x64. Official release URLs and archive SHA256 values are in `docs/tested-dependencies.json`. Download/install dependencies only with the operator's approval; the existing project already has working local installations.
- A locally owned compatible game data copy. The supported `tankdata.bin` SHA256 is `65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f`. Other builds fail the identity check rather than silently extracting wrong offsets.

## Prepare a source checkout

1. Put the owned game's data directory under `game/data/`, including `tankdata.bin` and `audio/` loose WAVs used by the inventory. Copy files; retain originals elsewhere. The native build does **not** need or execute the original `tanktics.exe` or `mss32.dll`.
2. Provide SDL3 and the compiler locally, for example under `native-prototype/deps/`. Do not rerun `install-local-deps.ps1` over existing directories; it intentionally refuses to overwrite them. On a fresh machine its official-release download workflow needs internet access and installation approval. To reproduce the tested versions, use the pinned release metadata rather than the installer's moving `latest` selection.
3. From the repository root, run (substitute your own dependency paths):

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\native-prototype\build.ps1 `
  -Compiler 'C:\absolute\path\to\llvm-mingw\bin\clang++.exe' `
  -SDLRoot 'C:\absolute\path\to\SDL3\x86_64-w64-mingw32'
```

The process-scoped execution-policy argument does not change system policy. The script derives graphics, PCM WAV wrappers, widget metadata and the few required localized strings directly from the owned archive, generates the two excluded headers, compiles the native executable, deploys SDL/C++ runtime DLLs, and runs the menu tests. No previously exported asset, saved localization JSON, REA/Ghidra, Python or running original game is required for this build.

If using CMake instead, first run the three preparation scripts (`prepare-assets.cjs`, `prepare-audio.cjs`, `prepare-sound-options.cjs`), then configure with a suitable SDL3_DIR and C++ toolchain. CMake is optional and was not installed for this project. Keep the executable in `native-prototype/bin/` with its SDL and C++ runtime DLLs so executable-relative asset paths work. The tested/recommended Windows route is build.ps1.

## Run and test

```powershell
.\native-prototype\bin\tanktics-menu.exe --self-test
.\native-prototype\bin\tanktics-menu.exe --sound-options-test
.\native-prototype\bin\tanktics-menu.exe --audio-test
.\native-prototype\bin\tanktics-menu.exe
```

Audio tests require a working SDL playback device. The deliberate malformed-audio fixture is ordinary authored text in `native-prototype/tests/invalid-wave.txt`, not game audio. Settings persist only under `native-prototype/native-settings.ini`.

The established checkout additionally supports `node native-prototype/validate-sound-options.cjs`, `node native-prototype/run-audio-validation.cjs` and `node native-prototype/test-audio-assets.cjs`. These compare with historical local snapshots, captured BMPs, extracted manifests and known-good backups that are deliberately excluded from Git. A fresh checkout can run the three native test modes above; baseline/integrity suites need the corresponding retained local evidence or a separately reviewed new baseline. They must not be described as passing on a fresh clone without those inputs.

Current limits: temporary help font, missing CD soundtrack, unreconstructed additional screens and gameplay. Source copying does not grant permission to distribute the commercial game data. See authored research notes for the evidence behind reconstructed behavior.
