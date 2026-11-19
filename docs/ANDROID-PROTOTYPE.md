# Android prototype

Target: Samsung Galaxy S24 Ultra, ARM64, landscape. This is an isolated native port prototype, not a browser recreation or a replacement for the installed Windows game.

## Baseline and delivery benchmark

Branch `codex/android-prototype`, based on `33f82584` (installed gameplay source `b2d3faa9`, frontend `d0f7e178`), protected by annotated tag `checkpoint/android-prototype-baseline-20261117`. Ongoing TKT-214 performance edits are excluded. Tracker read on 2026-11-17: no Android ticket; existing core queue remains owned by core development and unchanged.

Primary candidate: open the original main menu, select Training 1, advance dialogue, fly the crane, operate the magnet, pause and return to the same menu on an Android device. Expected behavior is the existing game simulation/rendering/audio with Android input and storage boundaries. Ordinary hooks remain `main.cpp` -> `enterScene` -> `playLevelPreview` and the shared host. Missing dependencies at selection were Android compiler/package tools, private runtime storage, Windows-only video, and touch adaptation. Next validation is actual APK launch/Training 1 on the user's phone, including background/resume and observed frame rate. Compilation/input checks alone do not establish that benchmark.

## Current scope

- Native C++ game and SDL 3.4.18 compiled for Android ARM64; no gameplay reconstruction or alternate simulation.
- Separate app identifier `org.tanktics.prototype` and app label **Tanktics To Go**.
- Normal menu selection uses touch with or without a physical controller. The relative-touch candidate on `codex/android-relative-touch` uses3x-gain finger deltas through the native mouse/crane path and camera follow, with separate current-target command taps and no action on drag release. Blue/yellow Attack, Group, Multi-Click, Magnet, Home and Pause controls are visible only without a physical controller. Physical sticks retain PC behavior; minimap taps/drags retain ultra-speed travel. Candidate installation/acceptance is recorded in PROGRESS.md.
- Pause menus use direct touch. Held touch controls clear on pause, focus loss and scene teardown. Android Back is mapped to Escape.
- App-private extracted assets preserve existing filesystem readers. Settings, saves and diagnostics live in the app's own directory, never the PC game directory. Asset extraction runs on SDL's game thread, not Android's UI thread, and records its version only after completion.
- Original effects and all 11 WAV soundtrack tracks are packaged locally. The media candidate adds Android hardware MP4 playback with embedded audio and gallery thumbnails for the seven approved enhanced clips. Windows Media Foundation stays unchanged. Android rendering/audio synchronization still needs on-device verification; see the media milestone below.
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

## Earlier ground-target controls (historical)

The S24 Ultra uses19.5:9 gameplay (1040×480logical), without desktop Display roots or stick/Group/Fast overlay buttons. The previous camera-to-bird image anchoring and second-finger magnet design are superseded by the user's ground-hover controls. Native fixed-clock carrier view-vector packets implement travel; actors/cargo are never teleported. A20-unit view vector is the recovered V cap; ground magnet zip requests40 and minimap catch-up80, with a smaller final vector and a20-second blocked-trip timeout. Magnet only queues within1/16world unit after two stationary fixed updates of arrival, once; a new touch, focus loss or pause cancels a pending trip. Camera pans only in the96logical-pixel edge band (up to1440logicalpx/sec), preserving a stationary interior view. The user removed release glide: lifting a drag stops camera panning and cancels drag steering, and never activates magnet. Command taps query existing semantic body candidates at touched terrain then use ordinary selection/attack/movement admission. Minimap input retains its actual diamond/crop inversion.

82focused puregesture/realSDL checks pass, including tap position/mode, no magnet on drag/chord release, held Shift/Ctrl, swatches, minimap drag, zip speed/direction/arrival/cancel, edge camera pressure and sidebar clearance. Full ARM64 build and final incremental package succeeded. APKF026B4E9 (1,348,199,936bytes) is installed over paired wireless debugging on the S24 Ultra. Actual L0 play logs show successful arrival at ground magnet taps and real Command-mode input. User is actively testing; further injected input stopped to avoid overlap. Controlled minimap-arrival, edge-scroll and touch-only exit checks remain pending a brief user handoff. Previous APK84306B13 and source cec2d3f0 remain protected. The intermediate93609F91APK had actual phone checks for full-width Training1, body-image alignment, no Display buttons and touch pause confirmation; those checks do not validate this newer ground-target navigation. Original icon is copied from the retained executable and density-scaled without AI; prepared assets/originals stay separate and ignored.

## Smaller development updates

After the full package has prepared game data, `./scripts/build-android.ps1 -SkipAssets -UpdateOnly` packages the native app with only a matching runtime version and update marker. It preserves extracted assets/settings and refuses startup if matching app-private data is absent, with instructions to install the full package. This update APK is not a standalone first installer. Default builds still package the full data. Prior full installers remain in ignored `android/build-archive`; no assets are deleted or moved from originals.

2026-11-18 edge refinement is installed as signed22,955,832byte update APK D17C1476. Cold launch verified reuse of matching private974126da data.85focused checks pass; Android pause cursor removal, no-glide release stop,96px/1440px-per-sec edge tuning,80-unit minimap catch-up and Magnet/Command labels are included. Both magnet activation and release use the same arrival-only deferred toggle (within0.20world units). No injected gameplay test after user retained control; manual acceptance remains pending. Full F026B4E9 installer preserved separately. Packaging mode switches clear only validated generated ZIP packager cache/output to avoid retaining stale removed asset bytes.
2026-11-18 correction installed:18EEC863(41,185,796bytes),88focused checks. Previous D17 accidentally left vertical pan at480 while horizontal1440; equal-pressure axis regression now guards shared1440target.90ms velocity easing reduces held-edge jitter; immediate release/interior/pause stop retains no glide. Wireless install/launch verified, user retains play controls. Engine compile stamp alone remains unchanged across small adapter-only builds; use recorded APK hash to distinguish these updates.

2026-11-18 early-release correction: old single-sample0.20world-unit gate could trigger while visible flight was still catching up. New magnet-only arrival radius1/16, commanded stop, two stationary fixed updates (<1/64world-unit change per update) required; drift/overshoot resets the gate.97focused checks pass. Both activate/release remain one native toggle after settling, never direct item manipulation. Physics, camera tuning and minimap speed unchanged.

## Physical controller mode candidate (2026-11-18)

A connected Android/SDL gamepad selects the existing PC controls and native camera-follow path. It takes priority over the virtual touch adapter at startup or on connection; all touch travel, delayed magnet actions, held modifiers and camera-pan state are cancelled. Touch overlay/ground-target navigation stop while connected. PC menu/pause confirmation and cursor ownership rules apply, with the phone aspect ratio and removed Display buttons retained. Unplug/disconnect restores touch mode without replay.121focused checks use genuine SDL virtual-device/event stand-ins to exercise selection, hot-plug, saved touch mode, no-overlay rendering, event routing and preconnected menu/gameplay lifetimes. They are not Bluetooth hardware validation. Windows frontend syntax check passes, and controller behavior after device selection matches the current core source. Android compilation and phone installation results follow in PROGRESS.md. Previous Wi-Fi debugging connection is unavailable; user asked to reconnect or send its current address.

Controller-mode candidate build is complete: signed update E000FEBF (41,188,684bytes),121focused SDL checks, Windows frontend syntax check, and ordinary ARM64 host compile pass. Not installed: phone debugging connection is unavailable, last verified phone artifact1AF38561. Reconnect USB or current Wireless debugging address, then install the update APK and validate real Bluetooth hardware. All desktop behavior changes are conditional Android boundaries; PC bindings/flight/zoom/remap body matches the current core source.

## Android media and simultaneous menu input (2026-11-18)

Active branch `codex/android-media` retains the controller candidate and adds Android MediaPlayer/TextureView playback through SDL JNI. Normal startup order is Interplay, DMA, Intro; the existing campaign movie hooks and Animation Gallery use the same backend. Touch or ordinary controller buttons skip; pause/resume and surface recreation preserve playback state, and stale callbacks cannot revive a finished/skipped session. The first opening clip retains its approved border-trim/cover treatment; other clips retain their aspect ratio. Seven supplied enhanced MP4s are staged without altering originals. The missing `end.avi` is still missing; the demo outro remains gallery-only.

All 11 soundtrack files already used the native SDL stream and existing menu/alternate-menu/era/gameplay/time-trial/outcome/gallery routes. This task verifies that implementation instead of replacing it. Menu touch-to-mouse input remains available with a physical controller connected, including pause and frontend Yes/No confirmations. Nonblocking in-game confirmation buttons preserve controller navigation and touch simultaneously; gameplay still prioritizes the controller. No desktop changes.

Retained staging was augmented using `node scripts/prepare-android-media.cjs ../..`, avoiding an unrelated sync of newer core caches. New full data version `0d8992730f029b92637cb00b79a0ebc55b85e04d7c8a744034ba5747db7438b8`, 2,089 files, 1,390,037,456 bytes; seven movies add 75,488,100 bytes. This first media delivery requires a full installer because earlier installed data lacks the MP4s. Later code-only updates may use UpdateOnly with this new matching version. The old controller-only candidate is retained in `android/build-archive/tanktics-to-go-controller-e000febf.apk`.

New checks: 47 real staged soundtrack/stream/transition checks, 128 SDL gesture/controller/menu-confirmation checks and 20 movie callback-state checks pass. Android Java compilation passes. Full ARM64 packaging and actual phone status are recorded in PROGRESS.md. These checks do not establish physical Bluetooth behavior or hardware movie playback.

Media full package built and signed successfully: E782D3A0 (1,423,729,546bytes), seven MP4s/11WAVs, no update-only marker. Full build13m21s/final incremental5s. Phone disconnected; NOT installed or on-device validated. Last installed phone1AF38561 remains unchanged. Use a full install-r on reconnection, then check ordinary startup/gallery/music and controller-connected touch menus; preserve user control.

2026-11-18 E782D3A0 full media/controller update is now installed on S24 Ultra via Wi-Fi; cold launch and normal main menu observed, new runtime version verified. PC Blempy SAVE.000 and All Levels SAVE.009 copied into app-private saves and byte-verified again after extraction. Prior mobile saves directory absent; originals preserved on PC and ignored transfer snapshot. Use the ordinary Load Game menu. No injected play input or claim of full hardware media/controller acceptance.

2026-11-18 latency trial on codex/android-frame-pacing was declined:32-33ms ready-frame delay came with about56FPS and missed refreshes versus58ms/60FPS baseline. Stable media/controller source restored on codex/android-media, signed small rollback46E5C8F0 installed and remote hash verified; both saves/new media data retained. The latency issue remains unfinished; rejected scheduling is not part of this branch. See archived experiment progress/tag for measurements and failed variants.

## Relative touch and Controls layout candidate (2026-11-18)

Touch drag moves the crane relatively with native camera follow;3x raw touch delta gain is the initial requested high-sensitivity setting, independent of controller sticks. A separate world tap commands at the crane current ground target; releasing a drag does nothing. Magnet immediately invokes the native magnet action. Attack and Multi-Click latch Ctrl/Shift, display a yellow active border and clear on pause/focus/controller handoff. Group requests assignment of selected tanks to the actual highlighted native swatch; no guessed color or fabricated selection. Home invokes Q factory return. Minimap taps/drags keep native80view-unit travel (four times original V), never magnet activation.

Pause -> Controls occupies the old Display location on Android. It shows the supplied static StoneAge1 spawn preview and draggable buttons while the real level stays paused. Done saves normalized positions to private `files/runtime/native-prototype/touch-layout.ini` and returns to pause; Reset Layout restores defaults. Dragging is bounded outside the sidebar and toolbar; overlapping buttons hit the visible topmost control. Layout editing remains available with a controller, but normal gameplay touch buttons stay hidden with one connected.

Source preview is preserved separately at runtime-root `game/media-original/mobile-controls/stoneage1-spawn.jpg`; generated BMP stays ignored under Android build/shared-ui-assets and is bundled as a small APK UI asset. `scripts/prepare-android-controls.ps1 -SourceImage <spawn screenshot> -RuntimeRoot ../..` can prepare it; ordinary Android builds regenerate the BMP from the preserved source. This leaves existing private media data/version and saves untouched and supports UpdateOnly packaging. No AI alteration or new live simulation is used for the preview.

Focused candidate checks:157 gesture/realSDL/editor/persistence/hotplug checks and55 native group lifetime/key checks pass. Windows syntax checks and actual SDL editor visual review pass; ARM64 packaging/on-device installation results follow in PROGRESS.md. Rejected frame-pacing changes are excluded; previous stable46E5C8F0 remains available for rollback.
