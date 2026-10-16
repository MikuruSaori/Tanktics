# Tanktics native main-menu prototype

Newest accepted build: **v0.3.9**, application `f43cdb4`, on `main`. The separate Training viewer now includes crane capture/carry, partial terrain/contact/water behavior and original action SFX. Build with `native-prototype/build-world.ps1` and launch `native-prototype/bin/tanktics-world.exe --alignment-test`. See [current progress](../docs/PROGRESS.md) and [action sounds](../docs/WORLD-ACTION-AUDIO.md). Entries below retain historical milestone context.

Accepted on 2026-10-16 as **v0.3.6**, application source `9566e0f`: the user confirmed placement/general appearance and then successful opaque-black correction. Main preserves this milestone; all earlier tags remain intact. Acceptance changes documentation only, with no new build/tests. Pending-acceptance wording below is historical and superseded. Rendering approximations and idle-only interaction limits remain.

Current world-viewer work on `research/training-idle-assets` adds 29 idle gate/panel/switch objects, pending visual acceptance. Build with `native-prototype/build-world.ps1`, then run `native-prototype/bin/tanktics-world.exe --inspect-at 1800 1040` from the repository root to inspect the wooden gates beside the grove. I cycles new objects. Run `node native-prototype/test-world-idle.cjs` for native/data checks. Geometry and transforms come from the original, while mesh rasterization/shading remain temporary approximations; gates and switches do not operate. See [idle asset details](../docs/TRAINING-IDLE-ASSETS.md). Accepted main/v0.3.5 remain preserved; older descriptions below retain historical scope.

The separate terrain/water/scenery viewer is accepted as **v0.3.4** after the user's original-game comparison and grove inspection. Application source is `e405f08`; previous milestone tags are preserved. Pending-acceptance wording in the older working-build description below is superseded. No new application changes or automated tests during acceptance.

The separate world viewer's current research build includes first Training terrain, water and 200 scenery instances. From the repository root, build with `powershell.exe -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1` and run `native-prototype/bin/tanktics-world.exe`. B cycles scenery views, N water views, Home restores accepted framing, WASD/arrows pan and Esc closes. Run `node native-prototype/test-world-scenery.cjs` for focused checks. Scene integration awaits user acceptance; see [scenery evidence and limitations](../docs/STATIC-SCENE-MODELS.md). The accepted menu is unchanged.

Campaign/Credits accepted milestone `v0.2.0`: Main Menu opens Campaign Select and scrolling Credits. Campaign choices preserve original progression locks and lead to the corresponding level-selection layouts. Fresh state allows Training, Stoneage and Time Trial; later eras/levels remain locked. Briefing/gameplay and save/load remain unavailable. Credits uses locally recovered text with a temporary SDL font and fixed line spacing. See `campaign-credits-findings.md`; run `node validate-campaign-credits.cjs` for navigation, source-byte and rendering checks.

Working launch update: the Windows executable opens without a separate console and targets a 1280 x 960 window (reduced to fit smaller displays). The logical canvas remains 640 x 480 with nearest-neighbor scaling. Interactive diagnostics are saved in `tanktics.log` here; native test modes retain piped output. See `../docs/BUILD.md` for commands.

Working-version slider improvement: pressing a Music or FX knob keeps that slider selected until release, focus loss or screen change, even when the pointer moves above/below the knob. Arrow and track formulas remain as recovered. See `../docs/PROGRESS.md` for branch, validation and milestone status.

Sound Options milestone: the main-menu music-note button now opens original screen28:11. Its cross button returns to Main Menu. Original sliders, arrows, track-click behavior, animation and help labels are integrated; FX gain updates live and settings persist only in `native-settings.ini` here. Music/CD playback remains unavailable. See `sound-options-findings.md` for original formulas, evidence, tests and manual checks. The prior working build is in `known-good-before-sound-options/`. Run `node validate-sound-options.cjs` for the new screen and artwork tests; existing audio regressions remain available. Earlier notes calling screen28:11 unreconstructed are superseded.

Audio milestone: original menu hover/press/release and rare hover variations now use SDL3 audio. See `menu-audio-findings.md` for verified mappings, original addresses, timing limits and test results. Known-good pre-audio source, executable and assets are preserved in `known-good-before-audio/`. Run `node run-audio-validation.cjs` for native audio/menu/regression checks and `node test-audio-assets.cjs` for source-byte/integrity checks. Missing audio files/devices leave the menu running silently with diagnostic warnings. No extra dependency is needed. Earlier notes below describing absent sound are superseded by this milestone.

Status: built and launched successfully with locally installed LLVM-MinGW 20261006 and SDL3 3.4.18. Fixed missing C++ runtime DLL deployment; 28 native checks pass. Five renderer captures are saved, and the initial capture matches all 307,200 source-derived pixels exactly. See `runtime-fix-report.md` for current results; the dependency-blocked notes below describe the earlier preparation stage.

Required: a Windows x64 C++17 compiler/toolchain and SDL3 (3.2 or later) development headers, import library and runtime DLL. Approved project-local packages are LLVM-MinGW UCRT x64 and SDL3 MinGW x64, under `deps/`. No CMake installation is necessary for `build.ps1`. Official sources: https://github.com/mstorsjo/llvm-mingw/releases and https://github.com/libsdl-org/SDL/releases . From an internet-enabled PowerShell session, run `& .\install-local-deps.ps1` to download, verify, extract and build. Then run `& .\bin\tanktics-menu.exe --verify` for captures and `& .\bin\tanktics-menu.exe` for interaction. The installer has been syntax-checked but could not execute past network access in this session.

## Build and run

After dependencies are available, run PowerShell from this directory:

```powershell
.\build.ps1 -Compiler '.\deps\<llvm-mingw-folder>\bin\clang++.exe' -SDLRoot '.\deps\<SDL-folder>\x86_64-w64-mingw32'
.\bin\tanktics-menu.exe
```

Use absolute paths for the two dependency arguments if launching from a different directory. Additional compiler runtime DLLs may be required by the selected toolchain; inspect build/runtime errors before distributing. Alternatively use CMake with an installed SDL3 package and `SDL3_DIR`. Multi-configuration generators may place the executable in `bin/Debug` or `bin/Release`; move it and its runtime DLLs to `bin/` so executable-relative asset discovery works.

`node prepare-assets.cjs` reads the verified working-copy archive and existing findings. It writes only this directory's assets and generated header. Index bytes are retained, so transparency tests original index zero, not an inferred RGB black color. No image library or SDL_image is needed.

Controls: mouse for buttons; Y/N for exit confirmation; F12 captures renderer output to `screenshots/`. Closing the window also exits. The window is resizable with a 640×480 letterboxed logical canvas and nearest-neighbor texture scaling. Campaign, Sound Options and Credits retain their recovered destinations (28:1, 28:11, 28:21); activating them reports an unreconstructed destination and stays on the menu. The notification is prototype UI, not original game art.

## Fidelity and limitations

All panel, button, hover, pressed, emblem and cursor imagery comes from the original archive. The recovered list order and inclusive rectangular hitboxes are used. The Standard/Tough state and nominal 75 ms animation steps are implemented. Release dispatch uses the current hit widget, matching inspected code rather than introducing press-origin capture.

**Temporary font approximation:** help/confirmation text uses SDL's 8×8 debug font, centered in the recovered strip. It is not the original NEWHEAD font. This is stated in the window title. Button text remains original embedded artwork. Original localized ASCII strings are generated from the saved localization table. No replacement graphical assets are used.

No sound, palette fades, unreconstructed destination screens, gameplay or 3D engine are implemented. Host timing replaces WinMM timers; identical original scheduling/presentation is not claimed. Composition follows original initial transparent, normal-restore opaque and hover-mask transparent paths, but has not yet been compared in a running window. Pressed-state zero pixels and emblem wraparound need runtime comparison for strict pixel fidelity. The loop renders continuously instead of reproducing every original dirty-buffer operation.

## Verification and manual tests

`bin/tanktics-menu.exe --self-test` checks inclusive bounds, toggle states, press/leave behavior, destinations and confirmation without opening a window. `--verify` opens SDL, exercises normal/hover/pressed/tough/exit-confirmation states, saves five renderer captures and exits. These commands have not run yet because the compiler and SDL3 are missing. No screenshots are currently claimed.

After building, inspect the five captures, then test resizing to wide/tall windows, pointer alignment through letterboxing, every hover border and pressed state, Standard/Tough in both directions, dragging off a pressed button, destination notices, cursor/emblem animation, exit N cancellation and Y exit. The recovered right/bottom hitbox edge is intentionally one pixel beyond the image span.

Behavior provenance: `../main-menu-findings.md`, `../main-menu-structure.json`, `../main-menu-function-evidence.json`, and saved REA snapshots. No additional original-executable analysis or execution was needed to prepare this prototype.

## Tank component inspection working build

Branch `research/tank-components` adds the seven loose Training pieces, pending visual acceptance. Build with `native-prototype/build-world.ps1`, test with `node native-prototype/test-world-components.cjs`, and launch `native-prototype/bin/tanktics-world.exe --components-test` from the repository root. T cycles pieces; Shift+arrows moves in world X/Z; Q/E turns; F stacks a compatible loose part on another at the same grid cell; R resets. These are temporary inspection controls; original crane/physics, powered tank behavior and gameplay remain unported. See [component evidence and limits](../docs/TANK-COMPONENTS.md). Main/v0.3.7 remain the accepted recovery point.

Tank inspection follow-up: radar dish runtime recoloring is restored to black. Press **G** to reset and assemble a four-part example automatically; **R** separates/resets the parts again. These remain temporary inspection controls.

## Switch and timed gate inspection

Tank component rendering/assembly inspection is accepted as `v0.3.8` (application `f9e883e`). The new `research/switch-gate-interaction` build adds switch activation and the original timed switch/gate1 connection, pending acceptance. Launch `native-prototype/bin/tanktics-world.exe --components-test` from the repository root, then press **P** for a reset-and-place gate demonstration. Shift+arrows moves the sample away; wait for the remaining timer and gate closing. G/R reset the sample/all pieces and interactions. Tutorial prerequisites are bypassed explicitly; gate2 progression, physical gate blocking, original input, audio and full simulation remain unported. Run `node native-prototype/test-world-interactions.cjs`; see [evidence and limitations](../docs/SWITCH-GATE-INTERACTION.md).

## Training progression test

On `feature/training-progression`, launch `native-prototype/bin/tanktics-world.exe --training-test` from the repository root. G builds the initial three-part tank; Shift+arrows moves it, Space skips narration, U splits a group for track replacement, T selects parts and F stacks at the same cell. R resets the lesson. The recovered scheduler now controls lesson transitions, part releases and both gates. `--components-test` retains the older bypass demo. See [controls, validation and limits](../docs/TRAINING-PROGRESSION.md). Original controls/physics, audio and material effects remain unfinished; this build awaits user verification.

## Crane grabbing test

Build with `native-prototype/build-world.ps1`, then launch `native-prototype/bin/tanktics-world.exe --crane-test` from the repository root. Right-click a part to grab, move the mouse, then right-click to drop. Compatible parts attach automatically; grabbing a tank takes its top part. WASD pans while carrying; T focuses another part; R resets. `--training-test` also supports grabbing, with tutorial narration/control locks and protected parts enforced. Right-click and motion/falling behavior are temporary inspection approximations. Run `node native-prototype/test-world-crane.cjs`. See [crane findings and limits](../docs/CRANE-GRABBING.md). The previous tutorial build is preserved at `checkpoint/training-progression`; its later validation is deferred while this feature is tested.
