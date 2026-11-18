# Android prototype

Target: Samsung Galaxy S24 Ultra, ARM64, landscape. This is an isolated native port prototype, not a browser recreation or a replacement for the installed Windows game.

## Baseline and delivery benchmark

Branch `codex/android-prototype`, based on `33f82584` (installed gameplay source `b2d3faa9`, frontend `d0f7e178`), protected by annotated tag `checkpoint/android-prototype-baseline-20261117`. Ongoing TKT-214 performance edits are excluded. Tracker read on 2026-11-17: no Android ticket; existing core queue remains owned by core development and unchanged.

Primary candidate: open the original main menu, select Training 1, advance dialogue, fly the crane, operate the magnet, pause and return to the same menu on an Android device. Expected behavior is the existing game simulation/rendering/audio with Android input and storage boundaries. Ordinary hooks remain `main.cpp` -> `enterScene` -> `playLevelPreview` and the shared host. Missing dependencies at selection were Android compiler/package tools, private runtime storage, Windows-only video, and touch adaptation. Next validation is actual APK launch/Training 1 on the user's phone, including background/resume and observed frame rate. Compilation/input checks alone do not establish that benchmark.

## Current scope

- Native C++ game and SDL 3.4.18 compiled for Android ARM64; no gameplay reconstruction or alternate simulation.
- Separate app identifier `org.tanktics.prototype` and app label **Tanktics To Go**.
- Normal menu selection uses Android touch-to-mouse input. The first installed prototype used a virtual stick/button layout; the current candidate replaces it with screen-wide ground-hover dragging, edge scrolling and swipe-release glide. Magnet-mode taps fly to the touched terrain then toggle the magnet on arrival; a persistent Command toggle instead issues ground-context selection/orders. Drag release never toggles the magnet and extra gesture fingers do not either. Actual swatches select groups; minimap taps/drags pan and send the bird to the latest destination at twice original V maximum. Pause/Factory remain on the right; mode/Multiselect/Attack are just right of the sidebar, never over it. The existing physical-controller path remains present; simultaneous physical-controller/touch ownership is not validated.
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

## Ground-touch revision installed for phone testing

The S24 Ultra uses19.5:9 gameplay (1040×480logical), without desktop Display roots or stick/Group/Fast overlay buttons. The previous camera-to-bird image anchoring and second-finger magnet design are superseded by the user's ground-hover controls. Native fixed-clock carrier view-vector packets implement travel; actors/cargo are never teleported. A20-unit view vector is the recovered V cap; zip navigation requests40, with a smaller final vector and a20-second blocked-trip timeout. Magnet only queues within0.20world units of arrival, once; a new touch, focus loss or pause cancels a pending trip. Camera pans only near the40logical-pixel edge band (up to480logicalpx/sec), preserving a stationary interior view. Release glide has180ms decay/700ms cap and does not activate magnet. Command taps query existing semantic body candidates at touched terrain then use ordinary selection/attack/movement admission. Minimap input retains its actual diamond/crop inversion.

82focused puregesture/realSDL checks pass, including tap position/mode, no magnet on drag/chord release, held Shift/Ctrl, swatches, minimap drag, zip speed/direction/arrival/cancel, edge camera pressure and sidebar clearance. Full ARM64 build and final incremental package succeeded. APKF026B4E9 (1,348,199,936bytes) is installed over paired wireless debugging on the S24 Ultra. Actual L0 play logs show successful arrival at ground magnet taps and real Command-mode input. User is actively testing; further injected input stopped to avoid overlap. Controlled minimap-arrival, edge-scroll and touch-only exit checks remain pending a brief user handoff. Previous APK84306B13 and source cec2d3f0 remain protected. The intermediate93609F91APK had actual phone checks for full-width Training1, body-image alignment, no Display buttons and touch pause confirmation; those checks do not validate this newer ground-target navigation. Original icon is copied from the retained executable and density-scaled without AI; prepared assets/originals stay separate and ignored.
