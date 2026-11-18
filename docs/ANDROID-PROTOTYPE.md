# Android prototype

Target: Samsung Galaxy S24 Ultra, ARM64, landscape. This is an isolated native port prototype, not a browser recreation or a replacement for the installed Windows game.

## Baseline and delivery benchmark

Branch `codex/android-prototype`, based on `33f82584` (installed gameplay source `b2d3faa9`, frontend `d0f7e178`), protected by annotated tag `checkpoint/android-prototype-baseline-20261117`. Ongoing TKT-214 performance edits are excluded. Tracker read on 2026-11-17: no Android ticket; existing core queue remains owned by core development and unchanged.

Primary candidate: open the original main menu, select Training 1, advance dialogue, fly the crane, operate the magnet, pause and return to the same menu on an Android device. Expected behavior is the existing game simulation/rendering/audio with Android input and storage boundaries. Ordinary hooks remain `main.cpp` -> `enterScene` -> `playLevelPreview` and the shared host. Missing dependencies at selection were Android compiler/package tools, private runtime storage, Windows-only video, and touch adaptation. Next validation is actual APK launch/Training 1 on the user's phone, including background/resume and observed frame rate. Compilation/input checks alone do not establish that benchmark.

## Current scope

- Native C++ game and SDL 3.4.18 compiled for Android ARM64; no gameplay reconstruction or alternate simulation.
- Separate app identifier `org.tanktics.prototype` and app label **Tanktics To Go**.
- Normal menu selection uses Android touch-to-mouse input. Gameplay touch controls drive a real SDL virtual gamepad through the existing gamepad mapping: movement, Command, Magnet, Fast, Factory, Pause, and group cycling. The existing physical-controller path remains present; simultaneous physical-controller/touch ownership is not validated.
- Pause menus use direct touch. Held touch controls clear on pause, focus loss and scene teardown. Android Back is mapped to Escape.
- App-private extracted assets preserve existing filesystem readers. Settings, saves and diagnostics live in the app's own directory, never the PC game directory. Asset extraction runs on SDL's game thread, not Android's UI thread, and records its version only after completion.
- Original effects and WAV music are packaged locally. Movies are deliberately skipped and animation thumbnails are unavailable in this first prototype; the Windows Media Foundation decoder is retained for Windows. No claim of Android movie support.
- All prepared world assets are included to avoid guessing which shared loaders a course needs. Initial staged payload is about 1.315GB before APK packaging; installation also extracts it into private storage. Size optimization is future work.
- Touch UI is a functional prototype; it does not yet expose every keyboard/controller action or replace the accepted PC artwork.

## Local build

Authorized dependencies live in the original project's ignored `native-prototype/deps/android`: SDK/API35/build-tools35.0.0, NDK28.2.13676358, CMake3.31.6, SDL3.4.18 source, isolated Temurin JDK17, and Gradle8.12. These are not committed. SDL source archive SHA256 `9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3`; JDK archive SHA256 `98518ecf554465057ee5509462631deeee374bc368c12a411d225cd29381f84b`. Official Android CLI downloaded the pinned SDK packages. Android command-line tools zip SHA1 verified against Google's repository metadata: `57d04f2d75eb8e8fffc5000a987e5de4b5a63e9d`.

From this worktree:

```powershell
./scripts/build-android.ps1 -RuntimeRoot ../..
```

Requires Node on PATH. `prepare-android.cjs` stages local commercial assets and generated headers, emits an asset manifest, and never stages commercial files for Git. Later source-only rebuilds can use `-SkipAssets` when assets have not changed. APK output: `android/app/build/outputs/apk/debug/app-debug.apk`. This is a local debug-signed package, not a Play Store release. Do not distribute commercial game assets publicly.

With a USB-debugging-authorized phone connected, the SDK's `platform-tools/adb.exe install -r <apk>` installs the separate prototype. The user must approve Android's USB debugging prompt on the phone. No device was connected during the initial tool inventory.

## Validation record

2026-11-17: 52 real SDL mobile-input checks pass on the Windows host, exercising virtual-gamepad recognition, full and diagonal stick movement, simultaneous actions, releases/cancel, all seven buttons, pause/focus clearing, renderer-state restoration and teardown. This validates the input adapter with SDL, not Android rendering, physical controller behavior or phone performance. APK compilation and on-device results are recorded in `docs/PROGRESS.md` as they become available.
