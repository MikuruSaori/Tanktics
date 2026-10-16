# Tanktics project record

Last updated: 2026-10-16. This is the central progress and handoff record. Maintain it with substantive project work; see [project instructions](../AGENTS.md).

The user has verified this file locally. When asked about progress, direct them here; File Explorer and Notepad are their confirmed access method.

## Current state

The accepted stable version adds Campaign Select, Training/Stoneage/Medieval/Modern/Future/Time Trial level layouts and scrolling Credits. The user requested original progression locks: fresh state allows Training, Stoneage and Time Trial, with later eras and era levels locked. No progress is awarded by menu selection. Briefing/gameplay and native save/load remain unavailable. Original artwork/text are generated locally.

The C++17/SDL3 Windows native prototype reconstructs Main Menu and Sound Options. Main-menu hover/press/release audio and rare hover variations use original samples. Sound Options uses recovered artwork, slider geometry and formulas; FX gain updates live, returning preserves menu state, and settings persist locally. Captured knob dragging is accepted and preserved in `v0.1.1`: vertical drift and fast pointer motion no longer interrupt either slider. The accepted stable version opens a larger game window without a separate console and writes interactive diagnostics to a local log.

The permanent workspace is under `OneDrive/Documents/Projects/Tanktics` in the operator's profile. Treat this record's paths as repository-relative. The former Downloads project is preserved and must not be modified. Build dependencies, commercial game files, research evidence and known-good backups remain local; source and reviewed documentation are version controlled.

Repository: [MikuruSaori/Tanktics](https://github.com/MikuruSaori/Tanktics), private. Stable and active branch: `main`, milestone `v0.3.4`, including accepted first Training terrain/blending, setup camera, water and 200 grid-scenery instances. On 2026-10-16 the user compared scenery with the original game, inspected the lower-right grove and confirmed accuracy. The apparent missing-tree discrepancy is resolved for that area; the grove was already present below startup. No feature is awaiting acceptance. Earlier milestones, including `v0.3.3`, remain preserved. Mission briefing, dynamic entities/other mesh objects and gameplay remain unimplemented. The accepted menu application is unchanged.
Known-good milestone: **`v0.2.0`**, covering Campaign Select, six level-selection layouts, scrolling Credits and original progression locks. The accepted application source is `d472ec6`; promotion adds acceptance documentation only. Prior milestones `v0.1.2`, `v0.1.1` and `v0.1.0` remain intact.

## Latest research

Scenery accepted (2026-10-16): after original-game comparison and direct grove inspection, the user confirmed accuracy. Promoted reviewed application source `e405f08` as `v0.3.4` on main, retaining research/static-scene-models and all prior milestone tags. This acceptance changes documentation only: no application changes, rebuilds or new automated regression runs. The latest map audit accounts for all 200 serialized scenery records, including the existing 31-tree lower-right grove; it was outside startup and absent from B's representative views, not omitted from the cache. Exact original x87/depth-tie behavior remains unverified; visual acceptance does not establish original-runtime pixel equivalence. Dynamic entities/other meshes and briefing/gameplay remain next. The entries below retain the preceding investigation and test results; their pending-acceptance/missing-tree status is superseded by this acceptance.

The rebuilt viewer was successfully opened directly at the candidate grove, camera `(1560,1000)`, for the user's comparison. Home still returns to the accepted startup framing.

Scenery location audit (2026-10-16): the user compared with the original and reported generally correct trees but an apparently missing lower-right regular-tree block. Do not treat scenery as accepted or the discrepancy as resolved. Found an existing candidate grove of 31 type-62 trees at grid X 50..54, Y 34..40, below startup; B's representative view for that type visits a different area. Added bounded `--inspect-at X Y` / `--capture-at FILE X Y TICK` diagnostics. Source/installed cache are byte-identical; twenty full-map sweep views plus a grove capture account for all 200 records and match 6,451,200 native pixels. Six invalid camera/tick cases rejected. Local full-map/grove PNGs and audit JSON remain excluded; [details and reproduction](STATIC-SCENE-MODELS.md). Awaiting same-area original-game comparison; no trees were added or moved. Build and native 20/12/14 passed, 61 scenery checks matched 7,065,600 pixels, and 156 preview checks passed with accepted startup control unchanged. Existing TANKTICS.RPT mismatch persists; menu/audio checks remain the preceding integration run. Branch remains research/static-scene-models; main/v0.3.3 unchanged.

The rebuilt scenery-enabled `native-prototype/bin/tanktics-world.exe` was launched successfully from the permanent workspace for user inspection on 2026-10-16. Normal startup preserves the accepted camera and now shows the scenery layer. Awaiting the user's scene verification; no merge or new milestone tag yet.

Scenery working version (2026-10-16), `research/static-scene-models`: integrated all 200 first Training grid-scenery instances and eleven verified sprite types into the native viewer. REA recovered slope lookup, sprite bounds/projection, native pixel size, reverse scanlines and water-before-scenery queue ordering. Normal launch includes scenery; B cycles scenery views, N water views, Home restores accepted framing. Visual acceptance of placement/size/overlap is pending; main/tag v0.3.3 remain preserved. Dynamic entities/other meshes remain absent. Exact x87 anchoring, integer depth quantization and equal-key sorting remain disclosed portable approximations, not modernizations. See [scenery implementation/evidence](STATIC-SCENE-MODELS.md).

New validation: build and 20 preview / 12 water / 14 scenery native checks passed. 61 scenery checks matched 7,065,600 SDL pixels across 23 captures. 156 preview and 113 water checks passed, including unchanged accepted startup/control images and 5,529,600 water pixels. Camera 21, materials 38, models 84, isolated previews 17 and terrain 130 passed. Campaign/Credits, Sound Options, menu/audio and archive/graphics/menu-assets runners passed again; eight layout compositions, Sound Options pixels and ten historical menu captures matched. Smoke confirmed 1280 x 960. Fresh integrity comparison still finds only the known TANKTICS.RPT mismatch; other 25 game files match. Briefing/audio-asset full-manifest suites were not rerun or bypassed. Generated assets, captures and REA evidence/snapshot stay local/excluded.

Scenery contact-sheet verification (2026-10-16): the user visually verified all eleven isolated sprite types: three cacti, one palm, six regular trees and one snow tree, noting their differing proportions. The bottom-right black square is the unused twelfth slot of the 4-by-3 sheet, not a scenery asset. This verifies the isolated artwork only; scene placement/scale/occlusion and native integration remain unfinished. No code changes, new automated checks or milestone promotion during this verification.

Static scenery continuation (2026-10-16), still on `research/static-scene-models`: decoded all nineteen object-array spans in forty levels and identified 15,374 grid-scenery records. First Training has 200 instances across eleven types. Traced canonical model IDs through runtime sprite substitution: these eleven types use named tree/palm/cactus/snow-tree billboard artwork in atlas `11:9`, rather than their placeholder meshes. Added excluded local sprite contact sheet and a separate decoded mesh/UV diagnostic. Corrected earlier vertex terminology: the 107,247 vectors contain 57,078 geometry positions plus 50,169 normals. All face indices/normals validate. New 84 scene/model, 17 sprite/diagnostic and 130 terrain checks passed; both previews were generated and visually inspected. Fresh integrity comparison again finds only `TANKTICS.RPT` differs from the manifest, with the other 25 files matching. No native source/build changes or native/render/audio regression reruns; no feature awaiting acceptance. Next: original sprite projection/scale, terrain interpolation/bounds and draw ordering before bounded first-Training integration. See [static scene/model findings](STATIC-SCENE-MODELS.md). New evidence/snapshot and all derived commercial artwork remain local/excluded.

Initial static scene/model research (2026-10-16): active branch is `research/static-scene-models`, created from accepted annotated `v0.3.3`; main remains the stable recovery point. Recovered bank-relative model/vector/face tables across five banks (980 records, 107,247 total vectors, 50,169 faces; geometry/normal distinction recovered in the continuation above), and the first typed object group in all 40 levels. First Training has seven records; this group includes dynamic entities and is not a static-scenery classification. Added a read-only inspector and [research ledger](STATIC-SCENE-MODELS.md). Initial 20 scene/model checks and 130 terrain checks passed. The briefing suite reached its final manifest check and failed for `game/TANKTICS.RPT`; a separate comparison found the other 25 files match, including executable/archive. Original files were left intact. Native source/build and viewer/menu binaries unchanged; rendering/audio checks were not rerun. The continuation above supersedes this pass's unfinished decoder work. Raw geometry/evidence/snapshot remain excluded.

Water loop correction (2026-10-16): user confirmed bank alignment and animation but reported repeating square/rectangle transparency-like patches. Reused retained REA evidence for `0x40a820` and found an erroneous rotation-counter shift in ordinary Training UVs. A new full-cycle test reproduced unused black texel sampling at tick 5. Removed that shift from native/reference code. Build, 20 native preview checks, 12 native water checks, 113 water checks, 156 preview checks and 21 camera checks passed; eighteen water captures matched 5,529,600 pixels, and startup matched 307,200. Ground/geometry/wave/camera/asset data are unchanged. Established menu/audio checks below remain the preceding run; they were not rerun for this isolated UV correction. The user retested the corrected build and accepted it. Application source is `8e049f2`, promoted as `v0.3.3`; prior milestones remain preserved. Acceptance changes documentation only; no application changes or new automated test runs.

Water working version (2026-10-16): recovered the original Water.c readers, shoreline triangulation/pinning, indexed texture selection and animation state with REA. Added three first-Training water regions (275 polygons, matching the serialized count), original blue-water texture and animated UV/wave evaluation to the native viewer. Ground raster/blending and Home/startup framing remain unchanged. The water parser validates all 40 levels; rendering is restricted to first Training type 1. See [WATER-RENDERING.md](WATER-RENDERING.md).

The latest `native-prototype/bin/tanktics-world.exe --water-test` starts over a pond. N cycles all three water views; Home returns to accepted setup framing. Build, 20 existing native checks, 12 native water checks, 84 water checks and 156 preview checks passed. Nine water captures matched all 2,764,800 pixels; startup capture matched 307,200 pixels. Camera (21), material (38), terrain-prefix (130), briefing/integrity (60) and established menu/Campaign/Credits/Sound Options/audio/assets suites passed. No menu source changes. Reviewed application source `b90f82b` was pushed; the water test was launched successfully from the permanent workspace for user verification. The corrected version was subsequently accepted as described above. Exact original x86 raster/wave rounding, runtime clock, other water types, nested regions and entity depth ordering remain incomplete; portable wave/raster approximations are documented, not classified as modernizations. Raw evidence, snapshots and assets remain local/excluded.

Starting-camera accepted version (2026-10-16), milestone `v0.3.2`, application source `59b2166`: recovered setup initialization, original viewport/border arithmetic and subsequent player/object/script camera ownership using REA. The rebuilt terrain viewer starts at recovered setup crop (1308, 657), and Home restores that view. This is setup framing before simulation, not the complete player-follow view or briefing tour; sidebar, water and objects remain absent. Terrain indices/blending are unchanged. The pinned Training trigger inspector decodes 356 records with 39 conditional camera commands. See [STARTING-CAMERA.md](STARTING-CAMERA.md).

New validation: build, 20 native checks, 21 camera/research checks, 156 preview checks and all 307,200 SDL readback pixels passed; 38 material, 130 terrain-prefix and 60 briefing/integrity checks passed. Established Campaign/Credits, Sound Options, menu/audio and asset-integrity suites passed again, including ten byte-identical historical captures. The user subsequently verified Home returns to the launch view and accepted this build. Promotion changes documentation only; no application changes or new automated tests during acceptance. Earlier milestones remain preserved. Raw evidence/snapshot and generated assets remain local/excluded.

Terrain blending working version (2026-10-16): user clarified that blending comes before the original starting camera. Added original per-quadrant transition selection, continuation/corner rules and material variants from REA, with prepainted TILE edge artwork. The first Training map applies all 384 eligible edge operations; exactly 25,001 terrain pixels change, all inside quadrants with changed transition state. Heights, geometry, palette and camera remain unchanged. No random decisions are needed for this scene. This reconstructs original behavior; it is not a new smoothing filter or a modernization. See [TERRAIN-BLENDING.md](TERRAIN-BLENDING.md).

The accepted blending build is preserved as `v0.3.1`; the latest local executable additionally includes the camera working version described above. Application source remains `8ad66ec`; this acceptance adds documentation only, with no code changes or new automated test runs. Stable `v0.3.0` preserves the preceding preview. Build and 14 native checks passed; 38 material checks passed, including all 15,376 quadrant selectors and exact restoration of the old raster with blending disabled. All 156 preview checks passed, including zero mismatches across 307,200 actual SDL readback pixels. The 130 terrain-prefix and 60 briefing/integrity checks passed. Established regressions passed again: 81 Campaign/Credits, 34 Sound Options, 28 menu, 6 sound-event, 115 audio, 20 audio-integrity, 15 archive, 20 graphics and 46 menu-asset checks. Ten historical menu captures matched; Sound Options matched 307,200 pixels and Campaign/Credits matched 2,393,804 art pixels. Original files/backups passed integrity checks. Raw REA evidence and all generated assets remain local/excluded.

First Training terrain preview (2026-10-15 continuation): recovered a hybrid rendering design: ground uses pre-rendered tile fragments in an isometric compositor; objects/water have software polygon paths. Corrected the earlier broad polygon-renderer description. Reconstructed 47 ground-shape dispatches, neighbor-based slope selection, the 48/24/6 projection and height-based base materials. The build generates a local raster cache from the owned archive/executable. A separate SDL3 native viewer presents and pans it; this is a terrain inspection tool, not live 3D simulation. No water, objects, transition blending or original starting-camera reconstruction yet. See [WORLD-RENDERING.md](WORLD-RENDERING.md).

Preview executable: `native-prototype/bin/tanktics-world.exe`. Build with `native-prototype/build-world.ps1`; WASD/arrows pan, Home restores setup framing, Esc exits. The original menu executable remains `native-prototype/bin/tanktics-menu.exe`. Preview source `35716fb` passed user visual testing and is preserved in milestone `v0.3.0`. Acceptance adds documentation only; no application changes or new automated test runs.

New checks: build and 14 native checks passed; 156 preview checks passed, including actual SDL readback matching all 307,200 viewport pixels. Hidden-window smoke confirmed 1280 x 960 startup. Re-ran 130 terrain-prefix and 60 briefing/integrity checks successfully. Re-ran established Campaign/Credits, Sound Options, audio, archive, graphics and asset checks successfully, including all 10 historical menu images, 307,200 Sound Options pixels and 2,393,804 Campaign/Credits art pixels. Original files and retained backups passed integrity checks. No menu source/binary changes. Raw evidence/cache/images stay excluded under `native-prototype/world-research/`, `world-assets/` and `bin/`.

World-rendering investigation (2026-10-15): traced software polygon queues and DirectDraw pixel presentation. Added a hash-pinned version-14 terrain-prefix decoder for all 40 levels; first Training has 63 x 63 samples. 130 terrain checks and 60 briefing checks passed; the latter verified original-file integrity. Recommended a portable CPU reference renderer presented with existing SDL3 streaming textures. No native code/build changes, native regression reruns or working 3D scene in this pass. Terrain slope templates, materials, camera and depth ordering remain to recover. See [world-rendering findings](WORLD-RENDERING.md).

Mission briefing investigation (2026-10-15): static REA/Ghidra analysis and a reproducible inspector found that candidate screen28:7 is a two-byte CRLF placeholder. None of the25 front-end resource slots contains briefing widgets81-90, and the observed action initializer registers no handlers for the four briefing controls. The user clarified that original briefing takes place inside the 3D environment: overlaid text accompanies a scripted camera tour of objectives, with player camera control temporarily disabled. The earlier removed/unfinished-briefing inference is withdrawn; the empty front-end slot does not mean the in-world briefing is absent. This gameplay observation is user-provided and still needs independent camera/trigger verification.

Recovered the confirmed level-validation -> scenario-setup -> mission-text-loading path and all40 mission text tables (601 strings). First Training uses33:24 with66 strings. The new inspector/tests passed60 checks, including byte-exact texts, full mapping, corruption rejection and unchanged hashes for all26 game files. Raw text/evidence remains excluded under `native-prototype/briefing-research/`. Native source/assets/executable were unchanged and native regressions were not rerun for this research. See `docs/MISSION-BRIEFING.md`.

The user explicitly identified captured slider dragging as a modernization. That classification and the policy for future user-designated changes are recorded in `docs/MODERNIZATIONS.md` and `AGENTS.md`.

## Latest application validation

Campaign/Credits accepted version (2026-10-15): build and 81 native checks passed after the user requested undoing the attempted button correction. Reverted only the extra pressed-frame assignment and render-time restoration guard, restoring initial Campaign/Credits button behavior. The user-accepted scrolling queue keeps fixed 16px line spacing and corrected insertion positions. Verified 487 widget images / 4,930,686 original pixel bytes and 2,393,804 rendered pixels across eight layouts with zero mismatches (credits text/help excluded). All prior menu/audio/Sound Options/archive/graphics/integrity suites and localization passed again. Ten main-menu captures remain byte-identical; Sound Options matches all307,200 pixels. Source original files/backups remain intact. The user subsequently confirmed this is the new version. No application changes or additional test runs were made during acceptance/promotion.

Music investigation confirmed original CD/Redbook playback (`0x40e3c0`, `_AIL_redbook_play@12`) and era/menu track selection (`0x406840`). No soundtrack tracks or disc image exist in this owned project copy, so authentic music integration is blocked on those assets. Effects and movie audio were not substituted. Evidence and screenshots stay local under `native-prototype/menu-research/` and `campaign-credits-screenshots/`.

Window-launch working version (2026-10-15): GUI-subsystem build and build-script self-test passed. A normal launch logged an actual 1280 x 960 client size while retaining the 640 x 480 logical canvas; PE inspection confirmed Windows GUI subsystem 2. The Sound Options, audio and audio-integrity runners passed again: 34 Sound Options, 28 menu, 6 sound-event, 115 audio, 20 audio-integrity, 15 archive, 20 graphics and 46 menu-asset checks. Ten menu captures matched baselines; Sound Options composition matched all 307,200 pixels. Game and backup integrity checks passed. Interactive diagnostics go to `native-prototype/tanktics.log`; test outputs remain available to automation. The CMake configuration was updated consistently but not built on this host. The user launched the latest build and confirmed it works. No application code changed during acceptance/promotion; automated results are from the preceding implementation run.

Slider working-version validation (2026-10-15): rebuilt successfully; 34 Sound Options checks passed, including 18 new checks covering both sliders above/below their hitboxes, fast horizontal movement, crossing the other slider, final release position, release over Return, stopping after release, focus-loss cancellation, screen changes and hover without pressing. The full Sound Options, audio and audio-integrity runners passed: 28 menu, 6 sound-event, 115 audio, 20 audio-integrity, 15 archive, 20 graphics and 46 menu-asset checks. Ten menu captures remain byte-identical to the historical baseline; Sound Options initial composition still matches 307,200 pixels. Original game/backup hashes passed. The user manually tested and accepted both sliders. This accepted build is preserved as milestone `v0.1.1`.

The table below records the preceding stable milestone's migration validation.

The migration run on 2026-10-15 built from the permanent workspace using retained LLVM-MinGW 20261006 / Clang 23.1.3, SDL3 3.4.18 and Node.js 24.22.0. Standalone application launch succeeded. Git 2.55.0 is installed but absent from this session's PATH; its existing executable can be invoked explicitly. REA reported Ghidra 12.1.4 and Java available. No dependency reinstall was needed.

| Check | Result |
|---|---|
| Native Main Menu / sound events | 28 / 6 passed |
| Native Sound Options | 16 passed |
| Native audio, including actual playback-device drain | 115 passed |
| Audio source and integrity | 20 passed |
| Archive / graphics / menu assets | 15 / 20 / 46 passed |
| Localization extraction and malformed-input checks | Passed |
| Main-menu visual regressions | 10 captures byte-identical to retained baselines |
| Sound Options composition | All 307,200 pixels matched |
| Owned local game files | All 26 matched manifest hashes |
| Historical backup integrity | Passed |

These are recorded application results, not a claim that every later documentation session reran the build. Audio asset validation always checks `game/`; an additional retained source can be checked with `TANKTICS_ORIGINAL_ROOT`. That optional external copy was not checked during migration. See [build and validation procedures](BUILD.md).

## Known limitations and safeguards

Gameplay, live scene simulation, briefing and save/load remain unreconstructed. The separate viewer renders accepted first Training ground, water and scenery in `v0.3.4`. Dynamic entities/other meshes remain absent; exact original scene rounding/order and a pixel-level original-runtime comparison remain open. Campaign/Credits layouts are accepted in `v0.2.0`. Music/CD playback, original help font and palette fades remain incomplete. Help text uses a temporary SDL debug font; original scheduling fidelity is not fully established. Older reports contain superseded preparation-stage limitations.

Commercial game data and extracted assets must stay excluded from Git. Historical evidence and backups may retain old absolute paths as provenance. Do not rewrite them merely to remove those paths. Do not change gameplay or slider behavior as part of maintenance work. Preserve a verified milestone before expanding scope; use a feature branch for larger changes.

## Next steps

Continue from accepted `v0.3.4` on a new feature branch when widening to dynamic entities/other mesh objects, followed by the in-world briefing. Keep the read-only viewer separate from the accepted menu until integration is appropriate. Exact original-runtime pixel comparison remains needed; scenery placement has user visual verification against the original game.

Continue the original mission-briefing investigation in the 3D scenario path: identify camera-input suppression, scripted objective views, overlay-message sequencing, and return of camera control. Distinguish campaign briefings from Training instructions and verify pause/skip/restart rules. Use the recovered scenario/text mapping as the starting point; do not build a separate front-end briefing screen. The minor original icon issue is deferred; do not make another button fix without a concrete reproduction and user direction. Preserve `v0.2.0`, `v0.1.2`, `v0.1.1` and `v0.1.0` as recovery points. Authentic music requires the missing original CD soundtrack files. "Update our working file" means this branch/commit/test workflow, followed by promotion of an accepted version, rather than separate temporary copies of source files.

## Milestone history

- **2026-10-16 - Water accepted:** user accepted corrected animation at `8e049f2`. Promoted to main and annotated milestone `v0.3.3`, preserving earlier versions. Progress/findings updated; no application changes or new automated tests during acceptance. Static objects/models are next.

- **2026-10-16 - Water animation artifact correction:** user found periodic square/rectangle patches. Corrected ordinary UV sampling using retained REA evidence; expanded tests reproduce the former fault and now pass through the full cycle. Rebuilt; focused water/preview/camera checks passed. Manual retest pending.

- **2026-10-16 - Water working version:** added first Training water on `feature/water-rendering`, preserving `v0.3.2`. REA recovered water records, shoreline shapes, texture and animation. Build, focused native/data/render checks and established regressions passed, including nine actual SDL captures. Manual acceptance pending; other water types, exact original runtime fidelity and objects remain unfinished.

- **2026-10-16 - Camera setup accepted:** user verified Home resets successfully and accepted the test. Promoted reviewed source `59b2166` to main as annotated `v0.3.2`, preserving prior milestones. Acceptance changes documentation only; no new code or automated test runs. Player/script following, water and objects remain unfinished.

- **2026-10-16 - Camera setup working version:** restored recovered setup framing on `feature/starting-camera`, preserving `v0.3.1`. Build, camera/terrain/native capture checks and established menu/audio/Sound Options/assets regressions passed. Manual acceptance pending; dynamic following and briefing tour remain unfinished.

- **2026-10-16 - Terrain blending accepted:** user launched the updated preview and reported success. Promoted reviewed source to main as annotated milestone `v0.3.1`, retaining `v0.3.0`. Application source is `8ad66ec`; no code changes or new automated test runs during acceptance. Original starting camera, water and objects remain unfinished.

- **2026-10-16 - Terrain blending working version:** user clarified blending first. Recovered and implemented original transition rules/artwork on `feature/terrain-blending`. Build, 38 material checks, 14 native checks, 156 preview checks and all established regressions passed. All 384 Training edge operations applied; no RNG calls for this map. Manual acceptance pending; `v0.3.0` stays unchanged. Starting camera, water and objects remain pending.

- **2026-10-16 - Terrain preview accepted:** user tested the launched preview and reported beautiful rendering with no issues. Promoted the reviewed development branch to main as `v0.3.0`, preserving earlier tags. Application source remains `35716fb`; no code changes or new automated test runs during acceptance. Material blending, original starting camera, water and objects remain pending.

- **2026-10-15 - First terrain preview:** added a separate native viewer of the original first Training ground, reconstructed from slope shapes and packed tile pixels. Corrected the renderer description to ground tiles plus polygon objects/water. Build, 14 native checks, 156 preview checks and all established regressions passed; 307,200 SDL readback pixels matched. Terrain blending/water/objects/start camera remain pending; manual acceptance pending. Stable menu remains `v0.2.0`.

- **2026-10-15 - World-rendering research:** recovered the terrain prefix for all 40 levels and traced scene polygon queues/display copy. Added decoder, 130 passing checks and rendering findings on `research/world-rendering`. Existing 60 briefing/integrity checks passed. Stable application remains `v0.2.0`; no 3D implementation yet.

- **2026-10-15 - Briefing behavior clarification:** user explained that briefing runs inside the 3D world, overlays text and takes camera control to show objectives. Corrected the earlier standalone-menu framing and withdrew the removed/unfinished inference. Next research targets are camera ownership, tour cues, overlay sequencing and restoration of player control. No application changes or new test runs.

- **2026-10-15 - Briefing research and modernization distinction:** user classified captured slider dragging as modernization and authorized mission-briefing REA. Added build-specific findings, read-only inspection tooling and60 passing research checks. Found placeholder briefing slot and confirmed mission-text loading during scenario setup. No application behavior changed; v0.2.0 remains stable.

- **2026-10-15 - Campaign/Credits accepted:** user confirmed the build at `d472ec6` is the new version. Promoted it to `main` as annotated `v0.2.0`, retaining fixed credits spacing and earlier button behavior. Documentation updated; no application changes or new test claims.

- **2026-10-15 - Requested button rollback:** user confirmed Credits is fixed but rejected the recent button changes. Restored the initial Campaign/Credits button behavior and removed tests specific to the rejected correction. Credits spacing, progression locks, screens, sliders and stable milestones retained. Rebuilt;81 Campaign/Credits tests and established regressions passed. The user subsequently accepted the resulting build.

- **2026-10-15 - Campaign/Credits working version:** restored eight original layouts and navigation with original progression locks as requested. User tested the first build and reported minor depressed-icon/credits-spacing issues; applied narrow corrections and passed93 native tests plus all established regressions. Confirmed CD soundtrack support in original code, but audio tracks are absent locally. Revised manual acceptance pending.

- **2026-10-15 - Window launch accepted:** user confirmed the latest launched build works. Promoted the reviewed window-launch feature to `main` as annotated milestone `v0.1.2`. This promotion only updates acceptance documentation; no application changes or new test-run claims.

- **2026-10-15 - Window launch working version:** on `feature/window-launch`, enabled the Windows GUI subsystem in PowerShell/CMake, added interactive file diagnostics and error dialogs, and enlarged startup presentation with display-fit sizing. Native capture dimensions preserved. Build, regressions, GUI-subsystem inspection and enlarged startup/logging checks passed; the user subsequently launched and accepted this build.
- **2026-10-15 - Stable slider milestone:** merged the accepted slider feature into `main` and created annotated `v0.1.1` at `7088d7d` before starting the window work.

- **2026-10-15 - Slider acceptance:** user confirmed the optimization works and passed manual testing. Next authorized improvement is a larger startup window and diagnostics written to a log instead of a separate console.

- **2026-10-15 — Slider working version:** user authorized improving vertical drag tolerance. Added explicit knob capture and cancellation plus 18 regression checks on `feature/slider-drag-capture`; all automated suites passed. Existing formulas/artwork retained. The user subsequently tested and accepted the change; stable promotion is now authorized. Saved the user's version-workflow preference in project instructions.

- **2026-10-15 — Initial source baseline:** `741c9ef` established the reviewed 52-file source/documentation repository, excluding proprietary payloads and generated output.
- **2026-10-15 — Migration verified:** `b7950a6` made the remaining active audio-integrity path portable and documented relocation/build procedures. Native regression, visual and asset-integrity checks passed; the application launched from the permanent workspace. Original Downloads project untouched.
- **2026-10-15 — Recovery point:** annotated `v0.1.0` created and pushed at `b7950a6` before widening scope.
- **2026-10-15 — GitHub audit:** live remote advertised only `main` and `v0.1.0`. Both reachable commits contained exactly the reviewed 52-file allowlist; no unexpected paths, binary payloads or common credential-pattern matches were found. Repository integrity passed. This describes the audit before adding this record.
- **2026-10-15 — Centralized continuity:** added this record and root project instructions requiring ongoing updates. Added both to the source allowlist and linked the record from the README. No application behavior changed; application regression results above remain the latest run.

## Supporting records

- [Mission-briefing findings](MISSION-BRIEFING.md) and [modernization record](MODERNIZATIONS.md)
- [Build, relocation and test commands](BUILD.md)
- [Project map](PROJECT-MAP.md) and [version-control policy](VERSION-CONTROL.md)
- [Campaign/Credits findings](../native-prototype/campaign-credits-findings.md)
- [Main Menu findings](../main-menu-findings.md)
- [Audio findings](../native-prototype/menu-audio-findings.md)
- [Sound Options findings](../native-prototype/sound-options-findings.md)
- [Historical prototype progress](../native-prototype/progress-report.md) and [runtime fix report](../native-prototype/runtime-fix-report.md)

Generated test reports, raw REA evidence, assets and backups are retained locally and intentionally absent from GitHub.

### 2026-10-16 - Static scene/model research

Started research/static-scene-models from accepted v0.3.3. Recovered bounded bank/object-prefix structures and added inspector validation. Remaining work and the TANKTICS.RPT manifest mismatch are recorded under Latest research.

### 2026-10-16 - Scenery and face decoding

Recovered all object-array boundaries, grid scenery and runtime sprite substitutions. Added isolated sprite/mesh previews; 84 scene/model, 17 preview and 130 terrain checks passed. Original scene integration remains next; see Latest research.

### 2026-10-16 - Native scenery working version

Integrated 200 Training scenery instances with original sprite dimensions, cell-center anchors and recovered queue order. Build, native/data/pixel and established menu regressions passed; visual scene acceptance remains pending. See Latest research for exact checks and fidelity limits.

### 2026-10-16 - Original-game scenery feedback and map-wide audit

Recorded the user-reported missing-tree discrepancy as unresolved. Native full-map audit accounts for all 200 existing records and shows a candidate 31-tree lower-right grove; added camera inspection controls and excluded comparison images. Awaiting same-area verification; no placement or asset changes.

### 2026-10-16 - Scenery accepted as v0.3.4

User confirmed accuracy against the original after lower-right grove inspection. Accepted application source e405f08; promotion changes documentation only, without new automated tests. Preserve main/v0.3.4 and prior tags; dynamic entities, other mesh objects and briefing remain unfinished.
