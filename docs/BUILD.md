# Reproduce the native Windows build

2026-10-20 placed-powerup checkpoint (unmerged feature/factory-sidebar): current existing executable SHA2567793F2635FA716D4C3089CF37392262049DF9A310AF40FF8EC410F3EC7D7C8C4 restores the six original placed powerups and115 original animation frames shared with factory outputs. Build normally with build-level-review.ps1; it prepares the three new companions only when missing. Regenerate those companions explicitly with node native-prototype/prepare-scene-powerups.cjs after changing preparation inputs; accepted world/contact/art caches need no regeneration. Focused preparation check: node native-prototype/test-scene-powerups.cjs. Normal Campaign -> Stone Age -> level1 uses the restored placements. Ordinary magnet pickup/release of the placed rank powerup can validate rank delivery without waiting for the production queue. Other placed effects remain carryable but unsupported; there is no placed repair1 in this level. Factory HUD is user verified; powerup artwork/collection remain pending acceptance. Exact checks and source-only checkpoint are in PROGRESS.md. Earlier build hashes and acceptance requests below are historical.

2026-10-20 LIVE FACTORY OUTPUT (unmerged feature/factory-production): current existing executable SHA256C6540124E3BBA0C4B22DE053447FF0EF595CEB9FC6815D8F8C4FDA2D1E346535 dispenses original queued parts and physical powerups from the source output tower. Normal produced parts can be captured, assembled and driven through shared gameplay;48 new source lifecycle checks per visit and all shared/source regressions pass. The three factory companions are already installed locally; the level builder prepares missing ones without regenerating accepted terrain/contact/art packages. A short comparison of output position/ejection/pickup would help: normal Campaign -> Stone Age -> level1, B focuses Part-o-Matic, feed one boulder into the upper hopper and wait one normal production cycle (about20 seconds without sheep). Visible factory HUD/preview, sheep-base workers and powerup collection/effects remain pending. Previous accepted intake/damage tests need no repeat. Earlier hashes and backend-only status below are historical.

2026-10-20 FACTORY CLOCK/QUEUE FOUNDATION (feature/factory-production): accepted intake is on main d057ba2. Current existing executable SHA256DC434EBCE0ACA1E8F8389D9B2E0CE466D0A5E6F74DD1D5D0DE52D91628B7790E loads the separate original59-entry queue companion. The existing level builder prepares/copies it when missing; no art/contact rebuild is required. For this workspace the280-byte file is already prepared and installed. Shared/source suites pass, including14 clock/queue and105 source factory checks per visit. Live sheep-base attachment, output production and HUD remain unconnected; no new manual native replay is requested for this backend milestone. Older hashes and pending comparisons below are historical.

2026-10-20 PART-O-MATIC INTAKE (unmerged feature/resource-receivers): accepted resource contact/damage is now merged on main7857ca1 and checkpoint/resource-contact-accepted-20261019. Current existing executable SHA2564148D4F2E07EF5DB6E1C4409A41043449797F85EE6A2ADC28556C2B89A5A3123 adds original upper-intake recycling and stock accounting through shared scene contacts; source/Training regressions pass, including36 source factory checks per visit. No art/contact/health preparation is needed. Launch normally, choose Campaign -> Stone Age -> level1 and use the existing B focus key for the Part-o-Matic. A short comparison of released boulder/sheep/spare-component consumption at its upper intake versus ordinary base contact is useful. Production, stock HUD, intake travel effects and sheep base routing remain incomplete. Do not repeat accepted three-boulder damage, carrying or navigation. Earlier headers/hashes below are historical.

2026-10-19 COMPONENT HEALTH / DAMAGE COMPARISON (unmerged feature/resource-contact): current existing executable SHA256DCFEFD0BBA77EEB43F09E0376A283311DDB593F427B6FA5C39E136AAB8BE426B. The user has confirmed carrier push-away with a captured boulder and boulder breakage on tank impact; do not repeat those tests. Recovered normal-mode constructors now halve off-era component starting health while preserving model maximum. Live assembly health follows current membership. New shared/Training and source/menu suites pass, including35 shared health checks and89 source health/lifecycle checks per visit. Actual original player-tank members all have1024 health and zero armor: recovered distributed impact damage predicts640,256,then-128 per member after three full-health boulders, which the real native source simulation reproduces. Whole-tank death is not yet original-game-verified; the user recalls top-part loss. A focused comparison of successive fresh boulders on a fresh original four-part player tank would resolve this before altering the recovered rule. No fresh artwork/contact/health preparation is needed. Full effects, regeneration/status initialization and exact parented breakup timing remain incomplete. Keep this work isolated from accepted main. Launch the existing target normally with & .\native-prototype\bin\tanktics-stoneage-contact-review.exe; choose Campaign -> Stone Age -> level1.

2026-10-19 AIRBORNE ASSEMBLY (user-accepted): implementation d13fa0e is merged on main ed101c7 and preserved by checkpoint/component-attraction-accepted-20261019. Its reviewed executable SHA2568F3FC1700A066B309354602CCEDC011ED922670887FAFA2B80F9387E2CBF0E49 restored candidate-state retirement and airborne component approach/contact assembly. The user confirmed visually identical close-range radar attachment and successful tank commands against the original game. No repeat comparison is pending. Exact collision/tie-order limits are in CRANE-GRABBING.md.

2026-10-19 RESOURCE LIFECYCLE (user-accepted): implementation f68ac48 is merged on main599e1a2 and preserved at checkpoint/resource-carrier-accepted-20261019. The earlier reviewed executable SHA256635F25E212BF67A8F33428A930B077B72F2A29A0B6E5F51E77831CDF25D20233 supported whole-boulder and whole-sheep magnet pickup/carry/drop/repick and original component dismantling locks. Original source positions/art/contact packages remain preserved. No repeated resource comparison is pending. AI/receiver interactions, general contact wake and full tilted/animated collision remain incomplete. Earlier physical-control acceptance below remains valid.


2026-10-19 LIVE PHYSICAL CONTROL CHECKPOINT (user-accepted 2026-10-19): existing native-prototype/bin/tanktics-stoneage-contact-review.exe SHA2569A6ADA3AB515734D48FD1544EA06A18650535768BC5B3AD09C21D08A9A0FA8AE. Launch normally with & .\native-prototype\bin\tanktics-stoneage-contact-review.exe and choose Campaign -> Stone Age -> level1. Mouse motion now flies the source carrier through shared physics; right-click toggles the magnet (armed-empty attracts eligible nearby parts, off releases). Left-click uses the world target beneath the body for player-tank selection and terrain orders. Camera follows the recovered predicted target with quarter-error correction; WASD/Alt+WASD speeds are unchanged and keyboard/inspection panning pauses follow until new crane input. Escape restores normal menu mouse mode and permits re-entry. Training retains its accepted controls. The user confirmed the control elements functional and similar to the original; no repeat comparison is pending. The source level and Training-opening integration suites pass on this exact build. No art/contact regeneration is required. Older pointer-control instructions/hashes below are historical.


2026-10-19 normal carrier-filter checkpoint: existing executable SHA256482C6388796D54639EE6C58EF6C46B7BE854A64BAE1488CF320C427FDE9DCB24. The build now prepares the source1:0 input-table companion independently when missing. Existing art/contact caches need no regeneration. Normal filter/backend integration is verified; live SDL mouse positioning still uses the current pointer adapter. No manual replay is requested for this backend change. Earlier hashes below are historical.

2026-10-19 carrier input-phase checkpoint: existing executable SHA256073D69F030EA9AA7DEB49B82B5350162F976BD905D4F7D791C01D674C0C202B0. Stone Age right-click pickup/drop now applies on the next normal49ms simulation tick. Live mouse positioning remains the current adapter; physical input stages are integrated separately, without a camera or zoom change. No assets need regeneration or new manual replay for this checkpoint. Earlier hashes below are historical.

Normal menu launch/re-entry (2026-10-19): launch the existing updated executable without preview arguments, then use Main Menu -> Campaign -> Stone Age -> level1. Escape returns to Main Menu; the same menu path opens a fresh source-loaded scene again. This shares the verified window/audio/input handoff with Training1. Exact executable SHA256:BEA9698EEA9ECE0E319913434FBF6CC831269C31678D42E99FC7387D651076B0. No asset regeneration or additional manual gameplay replay is needed for this frontend-only change.

```powershell
& .\native-prototype\bin\tanktics-stoneage-contact-review.exe
```


Source crane/component milestone (2026-10-19), user-verified for pathing, construction and general crane functionality: the existing level target now supports right-click pickup/drop, source loose-part physics, seeking/capture, compatible assembly and readiness changes. Run the build command below with -PrepareContacts once to regenerate the TNAP v2 era bindings; source terrain/contact/art placements are unchanged. Verified executable SHA256: 5217FF8170D615A2BB8A072A2504EAB69BEC5B8265BBC4088E26DADEB3F2CD2B. Launch the same --level-preview L:0 target below. F7 focuses player tanks; right-click a tank to remove its top radar, wait for capture, move over its remaining top and right-click to release. After reattachment, left-click the tank and issue a new movement order. Tab cycles source loose parts for pickup/carry/drop checks. Escape/F8 checks fresh re-entry. Source crane motion retains the existing pointer adapter; this is not full original carrier flight or mission gameplay. Earlier hashes below describe preceding milestones.


Navigation follow-up (2026-10-19): the user still encountered a snow-corner snag in the previous build. The shared driver now excludes zero-clearance terrain corner routes and uses checked boundary recovery. Verified SHA256: `5A1EE0AD6E6116BEE443A4716857B37D31B609A18B27083DF048E1788AB7BA45`. Expanded snow-corner/recovery and shared/Training checks pass; the user has now verified that this build resolves the spotted snow-corner issue. Broader Stone Age gameplay and release acceptance remain pending. No contact/artwork regeneration is required. Repeat the specific snow route that failed, replace the destination while detouring and after arrival, then check Escape/F8 re-entry. Snow remains impassable. No full Training playthrough is requested. Earlier milestone hashes below are historical.

## Stone Age level-loading review (unaccepted feature)

With the existing menu/Training caches and retained dependencies present, run from the project root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\native-prototype\build-level-review.ps1 -PrepareContacts
& .\native-prototype\bin\tanktics-stoneage-contact-review.exe --level-preview L:0
```

This builds a separate executable using the `stoneage1-content` runtime package, preserving earlier review executables and accepted releases. Existing assets are reused; use `-PrepareAssets` explicitly after preparation changes, or for a missing package. The script runs `--level-loading-test` and checks source mappings/captured green-water pixels. F7 focuses the original player tanks: left-click either assembly to select it and display the existing original selection marker. Left-click a player tank, then terrain to issue a shared land-movement order; click another destination while moving to replace it. Shared component crane controls are enabled; mission rules remain disabled. Six powerups, two gates and two panels have contacts but still lack visual adapters. F1 focuses crates, F2 sheep, F3 enemy tanks, F4 switches, F5 boulders and F6 green liquid; repeat a category key to cycle. B focuses the Part-o-Matic, R a recovered structure, Tab cycles records, arrows/WASD pan, Alt+WASD pans3x, Home restores setup and Escape returns to the menu. F8 reopens the preview during this explicit development launch. Normal Campaign -> Training 1 remains available, including Alt+WASD. Zoom remains deferred. Water types1/4 are supported; types3/5 remain omitted. Source tests: `node .\native-prototype\test-stoneage-world.cjs`. Scope and unresolved original behavior are in `docs/PROGRESS.md`.

Shared movement milestone (2026-10-19): use `-PrepareContacts` once after updating from TNCT v4; it rebuilds only the contact/setup package and reuses accepted visual assets. TNCT v5 retains original terrain/material/all16 water regions and72 components, with562 contact entries covering all557 source scene records, source identities and separate constructor runtime flags. Decode remains inert; the bounded level simulation advances only eligible player assemblies that receive an order. No Training scene data or substitute movement engine is used. The existing target is reused; accepted releases remain preserved.

The optimized executable verified for this milestone has SHA256 `80E43C2AA8F1B91369D2E7224A1512B771E7E0197D3438702F0DC3E7034E3FEB`. A short manual check would now help assess the significant first Stone Age movement integration: F7, select each original player tank, click nearby clear terrain, change the destination during movement, check a blocked structure/tree direction, then Escape and F8 re-entry. Enemy tanks should remain unselectable. Compare steering and terrain response with the original if available. This is not a complete mission; resource motion/collection, gate/receiver transitions, AI, combat, crane and production remain pending. Existing tree/box/land-only movement approximations still apply. No full Training replay is requested.

Manual camera check: launch the command above, press F7 and select either accepted player tank. Pan with normal WASD; hold either Alt key with the same direction to check3x speed, then release Alt to check immediate normal speed. Try diagonals and map edges, Home, Escape and F8 re-entry. Campaign -> Training can check the same camera control with established gameplay. Arrow-only speed should stay normal. Wheel zoom remains deferred.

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
  -Compiler '.\native-prototype\deps\llvm\llvm-mingw-20261006-ucrt-x86_64\bin\clang++.exe' `
  -SDLRoot '.\native-prototype\deps\sdl\SDL3-3.4.18\x86_64-w64-mingw32'
```

The process-scoped execution-policy argument does not change system policy. The script derives graphics, PCM WAV wrappers, widget metadata and the few required localized strings directly from the owned archive, generates the excluded headers, compiles the native executable, deploys SDL/C++ runtime DLLs, and runs the menu tests. No previously exported asset, saved localization JSON, REA/Ghidra, Python or running original game is required for this build.

If using CMake instead, first run the four preparation scripts (`prepare-assets.cjs`, `prepare-audio.cjs`, `prepare-sound-options.cjs`, `prepare-campaign-credits.cjs`), then configure with a suitable SDL3_DIR and C++ toolchain. CMake is optional and was not installed for this project. Keep the executable in `native-prototype/bin/` with its SDL and C++ runtime DLLs so executable-relative asset paths work. The tested/recommended Windows route is build.ps1.

## Run and test

```powershell
.\native-prototype\bin\tanktics-menu.exe --self-test | Out-Host
.\native-prototype\bin\tanktics-menu.exe --sound-options-test | Out-Host
.\native-prototype\bin\tanktics-menu.exe --audio-test | Out-Host
.\native-prototype\bin\tanktics-menu.exe
```

Audio tests require a working SDL playback device. The deliberate malformed-audio fixture is ordinary authored text in `native-prototype/tests/invalid-wave.txt`, not game audio. Settings persist only under `native-prototype/native-settings.ini`.

Normal Windows launches use the GUI subsystem and open only the game window. The initial client size targets 1280 x 960, reduced proportionally when necessary to leave room on the primary display. Rendering remains a 640 x 480 logical canvas with nearest-neighbor scaling and letterboxing; the window remains resizable. Capture modes retain 640 x 480 for comparable regression images.

Interactive stdout, stderr and SDL diagnostics are saved to `native-prototype/tanktics.log`, replaced on each normal launch and excluded from Git. Fatal errors also display a message box. Native test/capture modes preserve their stdout/stderr for automation; piping to `Out-Host` makes PowerShell wait for the GUI executable and expose its exit code. The PowerShell build script uses this waiting behavior for its self-test. The CMake target also requests the Windows GUI subsystem, but the CMake build route has not been executed on this host.

## Relocate an existing working copy

The permanent workspace uses a `OneDrive\Documents\Projects\Tanktics` layout under the operator's profile; any writable checkout location is supported. Copy the entire working directory, including hidden `.git`, local `game/`, dependency folders, research and known-good backups. Keep the original copy until verification is complete. Do not reinstall existing dependencies or merge generated build directories from different locations.

Open PowerShell at the new repository root and run the relative build command above. Dependency arguments resolve against the calling directory before the build script changes directories. Runtime assets resolve relative to the executable. Optional CMake build trees must be freshly configured in a new directory because CMake caches absolute paths.

Verify Git with `git status --short`, `git branch -vv`, `git remote -v` and `git fsck --full`. The existing origin is `https://github.com/MikuruSaori/Tanktics.git`; retain its history. If Git is not on PATH, invoke the existing installation, for example `& "$env:ProgramFiles\Git\cmd\git.exe" status --short`.

Run the native modes and established-checkout suites listed here. `test-audio-assets.cjs` always verifies `game/` against `manifest.json`; set `$env:TANKTICS_ORIGINAL_ROOT` to a separately retained source directory to verify that copy too. Its report counts only the copies actually checked.

Historical evidence, logs, packaged dependency debug strings and known-good backups can contain former absolute paths. Preserve these as provenance; they are not active build inputs. Project-local Codex instructions should use repository-relative paths. REA/Ghidra are research tools and are not needed to build; their external installation and MCP configuration remain outside this repository. Keep commercial assets, dependencies, generated reports, settings and binaries excluded by the source allowlist.

Relocation verified on 2026-10-15 using the retained LLVM-MinGW/Clang 23.1.3 and SDL3 3.4.18 packages, Node.js 24.22.0 and the existing Git installation. REA reported Ghidra 12.1.4 and its Java runtime available. The relative build and a standalone application launch succeeded at the new location.

Regression results: 28 native menu checks, 6 sound-event checks, 16 Sound Options checks, 115 audio checks, 20 audio source/integrity checks, 15 archive checks, 20 graphics checks, 46 menu-asset checks and localization validation passed. Ten menu captures matched retained baselines byte for byte; Sound Options matched all 307, 200 rendered pixels. All 26 local game files matched their manifest, and retained backup hashes passed. No gameplay or slider implementation changed. The separately retained source copy is optional and was not part of this relocation run.

The established checkout additionally supports `node native-prototype/validate-sound-options.cjs`, `node native-prototype/run-audio-validation.cjs` and `node native-prototype/test-audio-assets.cjs`. These compare with historical local snapshots, captured BMPs, extracted manifests and known-good backups that are deliberately excluded from Git. A fresh checkout can run the three native test modes above; baseline/integrity suites need the corresponding retained local evidence or a separately reviewed new baseline. They must not be described as passing on a fresh clone without those inputs.

The Campaign/Credits working version also supports `--menus-test | Out-Host` and `node native-prototype/validate-campaign-credits.cjs`. This prepares and validates eight original layouts with original progression locks. Briefing/gameplay and save/load remain unavailable. See `native-prototype/campaign-credits-findings.md`.

Current limits: temporary help/credits font, missing CD soundtrack, unreconstructed additional screens and gameplay. Source copying does not grant permission to distribute the commercial game data. See authored research notes for the evidence behind reconstructed behavior.

## Separate terrain research preview

Original red/orange floor-switch blinking is accepted as **v0.3.7**, application source `b814a4b`, on main. The animation build and inspection commands below remain current; their pending-acceptance status is superseded. This promotion adds documentation only.

The `research/switch-idle-animation` working build adds original red/orange floor-switch blinking, pending acceptance. Build now also copies `training1-idle-blink.bin`. The existing launch and I inspection controls are unchanged; `--capture-idle` retains 33ms ticks and now evaluates switch phase from elapsed time as well. See [animation evidence and nominal timing limits](TRAINING-IDLE-ASSETS.md#switch-idle-animation-continuation).

The added Training idle gates/panels/switches and opaque-black correction are accepted as **v0.3.6** (application source `9566e0f`). Main is the accepted branch; earlier pending-acceptance descriptions below retain historical scope. Build/inspection commands remain the same. Mesh rendering approximations and missing gameplay interaction remain documented in [idle asset findings](TRAINING-IDLE-ASSETS.md).

The current `research/training-idle-assets` working build adds 29 idle gate/panel/switch objects, pending visual acceptance. `build-world.ps1` also prepares/copies `training1-idle-front.bin` and `training1-idle-back.bin`. Launch `native-prototype/bin/tanktics-world.exe --inspect-at 1800 1040` to inspect the wooden gates beside the verified grove. I cycles the new objects; `node native-prototype/test-world-idle.cjs` checks geometry/placement/cache integration and native captures. `--capture-idle FILE.bmp X Y TICK` explicitly includes the added layer; earlier capture modes retain accepted controls. Model rasterization/shading remain temporary approximations, and these objects have no gameplay interaction yet. See [idle asset evidence and limits](TRAINING-IDLE-ASSETS.md). Main/v0.3.5 remain preserved.

Scenery integration is accepted in **v0.3.4**, application source `e405f08`. Normal launch includes all 200 first Training grid-scenery instances. The user confirmed accuracy against the original game after inspecting the lower-right grove; the pending-acceptance wording in the historical working-build paragraph below is superseded. Promotion changes documentation only and does not rerun the preceding tests. v0.3.3 remains available as the terrain/water recovery point.

Location-audit controls: `native-prototype/bin/tanktics-world.exe --inspect-at 1560 1000` opens the existing lower-right grove. `node native-prototype/audit-scenery-locations.cjs` sweeps the native map and writes excluded full-map/candidate-grove PNGs and source/cache coverage metadata. Yellow/cyan rectangles in the marked map indicate startup/grove views. `--capture-at FILE.bmp X Y TICK` accepts an in-bounds camera and a water tick from 0..10000. These are inspection controls; Home retains accepted setup framing.

The current research-branch working build adds 200 first Training scenery instances and awaits visual acceptance. Build preparation now generates/copies `training1-scenery.bin`. Normal launch includes scenery; B cycles eleven scenery views, N water views, Home restores accepted framing. Run `node native-prototype/test-world-scenery.cjs` for focused validation or launch `native-prototype/bin/tanktics-world.exe --scenery-test`. Legacy capture modes retain terrain/water-only controls; `--capture-scene FILE.bmp` and `--capture-scenery FILE.bmp TYPE TICK` include scenery. See [scenery findings](STATIC-SCENE-MODELS.md) for evidence and rounding/order limits. The recovery milestone remains `v0.3.3` until acceptance. The milestone descriptions below retain their historical scope.

The development branch includes a first Training terrain viewer, independent of the stable menu application. With the same owned game files and retained dependencies, run from the repository root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\native-prototype\build-world.ps1
node .\native-prototype\test-world-preview.cjs
& .\native-prototype\bin\tanktics-world.exe
```

Use WASD/arrows to pan, Home to restore setup framing and Esc to close. Build arguments `-Compiler` and `-SDLRoot` support other local dependency locations. The viewer reads `bin/world-assets/training1.bin` relative to its executable; the build creates that local asset and copies the required runtime DLLs. It does not replace `tanktics-menu.exe`. Ground is precomposed from original tile pieces during asset preparation. Accepted milestone `v0.3.1` adds original transition artwork/rules; run `node native-prototype/test-terrain-materials.cjs` for its focused checks. Accepted milestone `v0.3.2` restores original setup framing; run `node native-prototype/test-world-camera.cjs` for focused checks. Accepted milestone `v0.3.3` additionally generates `training1-water.bin` beside the terrain cache. Run `node native-prototype/test-world-water.cjs` for data/native capture checks, and launch `tanktics-world.exe --water-test` to start over a pond. N cycles the three water views; Home still restores setup framing. See [water findings](WATER-RENDERING.md) for original evidence and portable-renderer limitations. Player/object following, scripted tours and objects remain pending. See [camera findings](STARTING-CAMERA.md). See [world-rendering findings](WORLD-RENDERING.md) and [blending findings](TERRAIN-BLENDING.md) for evidence and validation limits. All generated files remain excluded from Git.

## Tank component inspection working build

Branch `research/tank-components` adds the seven loose Training pieces, pending visual acceptance. Build with `native-prototype/build-world.ps1`, test with `node native-prototype/test-world-components.cjs`, and launch `native-prototype/bin/tanktics-world.exe --components-test` from the repository root. T cycles pieces; Shift+arrows moves in world X/Z; Q/E turns; F stacks a compatible loose part on another at the same grid cell; R resets. These are temporary inspection controls; original crane/physics, powered tank behavior and gameplay remain unported. See [component evidence and limits](TANK-COMPONENTS.md). Main/v0.3.7 remain the accepted recovery point.

Tank inspection follow-up: radar dish runtime recoloring is restored to black. Press **G** to reset and assemble a four-part example automatically; **R** separates/resets the parts again. These remain temporary inspection controls.

## Switch and timed gate inspection

Tank component rendering/assembly inspection is accepted as `v0.3.8` (application `f9e883e`). The new `research/switch-gate-interaction` build adds switch activation and the original timed switch/gate1 connection, pending acceptance. Launch `native-prototype/bin/tanktics-world.exe --components-test` from the repository root, then press **P** for a reset-and-place gate demonstration. Shift+arrows moves the sample away; wait for the remaining timer and gate closing. G/R reset the sample/all pieces and interactions. Tutorial prerequisites are bypassed explicitly; gate2 progression, physical gate blocking, original input, audio and full simulation remain unported. Run `node native-prototype/test-world-interactions.cjs`; see [evidence and limitations](SWITCH-GATE-INTERACTION.md).

## Training progression test

On `feature/training-progression`, launch `native-prototype/bin/tanktics-world.exe --training-test` from the repository root. G builds the initial three-part tank; Shift+arrows moves it, Space skips narration, U splits a group for track replacement, T selects parts and F stacks at the same cell. R resets the lesson. The recovered scheduler now controls lesson transitions, part releases and both gates. `--components-test` retains the older bypass demo. See [controls, validation and limits](TRAINING-PROGRESSION.md). Original controls/physics, audio and material effects remain unfinished; this build awaits user verification.

## Crane grabbing test

Build with `native-prototype/build-world.ps1`, then launch `native-prototype/bin/tanktics-world.exe --crane-test` from the repository root. Right-click a part to grab, move the mouse, then right-click to drop. Compatible parts attach automatically; grabbing a tank takes its top part. WASD pans while carrying; T focuses another part; R resets. `--training-test` also supports grabbing, with tutorial narration/control locks and protected parts enforced. Right-click and motion/falling behavior are temporary inspection approximations. Run `node native-prototype/test-world-crane.cjs`. See [crane findings and limits](CRANE-GRABBING.md). The previous tutorial build is preserved at `checkpoint/training-progression`; its later validation is deferred while this feature is tested.

## Training presentation follow-up

The working `feature/training-interaction-polish` adds original command cursor meshes and selection artwork, centered original-font Training messages, closer switch occupancy and a discrete-contact assembly correction. Build with `native-prototype/build-world.ps1`, then launch `native-prototype/bin/tanktics-world.exe --training-test`. Left-click a completed tank to select it and then terrain to order movement; right-click still grabs/drops. G builds the starting tank, R resets and Space skips narration. Original input ownership and full message reveal/history remain incomplete. See [presentation findings](TRAINING-PRESENTATION.md). New asset/render runners are `node native-prototype/test-world-command-markers.cjs` and `node native-prototype/test-world-training-text.cjs`; commercial data are generated locally and excluded from Git.

## Training text and original sidebar

The active `feature/training-narration-sidebar` restores top-of-play-area original-font text with gradual reveal/typing sound and the original Stone Age frame/idle widgets. Launch `native-prototype/bin/tanktics-world.exe --training-test`; F1 toggles the temporary debug controls. G builds the initial tank, R resets, Space advances narration, left-click selects/orders and right-click grabs/drops. The sidebar is currently artwork: live minimap, health readouts, panel commands and Partomatic simulation are pending. Run `node native-prototype/test-world-gameplay-sidebar.cjs`, `node native-prototype/test-world-training-text.cjs`, and the integrated audio runner. The new `--training-ui-input-test` checks world aperture input at three window shapes.

Training dialogue follow-up on `feature/training-dialogue-skip`: instructions now replace preceding text. **Enter/keypad Enter** skips the current dialogue/camera sequence to the next playable control handoff; **Space** keeps single-dialogue advancement. Enter does not complete assembly, button or route objectives. This skip is an explicitly requested modernization.

## Menu-integrated Training working branch

On `feature/training-menu-integration`, launch `& .\native-prototype\bin\tanktics-menu.exe` from the project root, then choose Campaign ? Training ? first level. Right-click picks up/drops parts; left-click selects a completed tank and orders movement. WASD/arrows pan, Home restores framing, Space advances narration and the accepted Enter modernization skips to a playable handoff. Escape returns to Main Menu. Inspection assembly/teleport/reset shortcuts are disabled in this path.

Automation currently reaches the first switch. The user verified progression to switch 2 by assembling a new tank outside switch 1; the failed direct-route test is not a tutorial blocker. Gameplay uses a temporary system pointer until the original crane ground-shadow targeting is implemented. Later Training remains incomplete. No selection/exit completion is awarded. See PROGRESS.md for exact scope and acceptance status.

The menu build now compiles `main.cpp` and `world-preview.cpp` with `TANKTICS_WORLD_LIBRARY`. Both the PowerShell and CMake definitions reflect this. Local Training caches/runtime DLLs are still required: prepare them with the existing world build before building the menu on a fresh workspace. They are not committed. No asset preparation is needed merely to run the installed working build.

Targeted checks on the combined executable: `--training-integration-test` exercises fresh visits, normal player-action APIs through switch 1 and scene return; `--world-self-test` runs the existing world suites from that same compiled module. Existing `--self-test`, `--menus-test`, `--sound-options-test` and `--audio-test` retain their menu meanings. Await GUI-subsystem tests via Node child_process or PowerShell piping, as described above.


Carrier contact metadata (2026-10-19): existing build-world.ps1 now copies generated training1-carrier-contact.bin alongside the unchanged crane artwork. build-level-review.ps1 prepares this small shared companion when missing. It contains source magnet mass/bounds, with no level positions or tutorial records. To regenerate only this metadata/art package, run node native-prototype/prepare-crane.cjs and copy native-prototype/world-assets/training1-carrier-contact.bin into native-prototype/bin/world-assets/. Older artwork caches remain readable, with original rig physics unavailable until the companion is installed.

The existing native executable accepts --world-seeking-test for the focused shared seeking/carrier suite. Use it when only command/capture/release behavior changed; --world-self-test retains the broader shared-engine suite. Neither is a mission playthrough.


Acceptance update (2026-10-19): the user confirmed in the original game that three boulders destroy all tank parts and approved merging implementation975f255. The earlier tentative top-only recollection and requests for that comparison are resolved. Prior native suites remain valid; no unchanged tests were rerun for this acceptance record.


Source factory sidebar (2026-10-20): the existing Stone Age target now uses the original era0 sidebar cache, bin/world-assets/training1-gameplay-sidebar.bin. Its historical Training filename identifies shared resource0:0 artwork, not Training scene/collision data. build-level-review.ps1 prepares/copies it only when missing. Existing factory definitions/meshes and accepted world/contact caches are reused; this HUD integration requires no asset regeneration. The source loop uses the original sidebar aperture with live stock/progress and a read-only queue preview.
