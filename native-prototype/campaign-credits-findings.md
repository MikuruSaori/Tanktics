# Campaign Select and Credits - v0.2.0

2026-10-19 source simulation handoff: Training1 and Stone Age1 now request their original level IDs24/0 through one frontend scene dispatcher. Normal campaign selection and menu re-entry launch the same source Stone Age simulation already user-verified for pathing/construction/crane interaction. Progression locks and Training result bookkeeping remain; opening/exiting Stone Age awards no completion. No briefing, mission objectives, save/load or later campaign simulation is implied. The original menu and initial placeholder descriptions below are historical. Exact lifecycle/regression results are in docs/PROGRESS.md.


## Implemented screens

Main Menu now opens original Campaign Select (`28:1`) and Credits (`28:21`). Campaign choices lead to Training (`28:2`), Stoneage (`28:3`), Medieval (`28:4`), Modern (`28:5`), Future (`28:6`) and Time Trial (`28:24`) level layouts. Return controls preserve difficulty and sound settings. Briefing/gameplay and save/load workflows are not reconstructed; selecting those actions reports the limitation without launching or saving a game.

The user requested original progression locks. Fresh native state allows Stoneage, Training and Time Trial; later eras are locked. Only the first Stoneage level is unlocked; Training and Time Trial use their separate completion-mask behavior. Clicking a level does not award progress. Original saves/configuration are neither imported nor modified. Later era layouts are prepared/tested but remain locked until the appropriate progress exists. There is no new unlock cheat or artificial advancement.

## Original code evidence

Static REA/Ghidra analysis used the original executable SHA256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`. It was not executed. Full raw evidence is local-only under `menu-research/`.

- Campaign setup `0x4129e0` derives era availability through `0x437d50`. Normal/locked image selection is in `0x412b00`/`0x412bf0`. Fresh progression is initialized by `0x437980`.
- Release handler `0x4140c0` maps IDs10-15 to campaign values; `0x413300` loads screens3/4/5/6/2/24. Level setup `0x4118e0` distinguishes sequential era progression from Training/Time Trial masks. BODY3 is locked artwork; extra grayscale frames represent available, uncompleted levels.
- Campaign return ID18 (`0x4130e0`) reloads Main Menu. Level-screen return routes reload Campaign Select. Load/save enters separate original workflows outside this update.
- Credits setup `0x412eb0` clears fifteen line slots, calls `0x411670`, `0x4116b0` and `0x411380`, then starts a 25ms timer. `0x4112d0` scrolls one pixel per two timer ticks, feeds localized lines through ID545, then repeats. `0x411670` initially places IDs352-359 in the latter eight slots. The prototype retains the fifteen-slot queue, string range, nominal 50ms scroll step, repeat and reset-on-entry behavior.
- Credits return ID302 (`0x413500`) stops the original timer and reloads Main Menu. Display-only widget303 defines the text region `(55,191,284,159)`; widget301 is the ten-frame emblem. Help ID332 remains display-only.

Credits uses the existing temporary 8px SDL debug font, not the original fonts. After user feedback, it uses a fixed 16px line pitch, retaining the source's intentional blank lines and heading breaks. Newly inserted rows are positioned relative to the previous row, preventing overlap. This is a native readability adjustment; exact original typography, initial text positions and special `*0` font effects are not claimed. Original strings are generated locally and excluded from Git.

## Music verification

The original has a CD soundtrack: `0x406840` selects tracks2/3/4/5 for the four eras and tracks1/11 for general menu contexts. Playback `0x40e3c0` calls Miles `_AIL_redbook_play@12`; volume `0x40e390` calls `_AIL_redbook_set_volume@8`. Existing Sound Options research separately established this CD channel.

The owned project copy contains nine loose WAV effects/win/lose clips and movie AVIs, but no soundtrack files, CD tracks or disc image. These effects/movies are not substituted for the OST. Music integration is blocked on obtaining the authentic tracks from the owner's game media; no soundtrack was downloaded or fabricated. Music volume state remains stored, while FX audio remains functional.

## Assets, input and validation

Acceptance (2026-10-16): the user confirmed the icon issue is fully fixed. Application source `555d181` is accepted in milestone `v0.3.5` on main. The following pending-acceptance notes are historical; acceptance adds documentation only, with no new build or automated test runs.

2026-10-16 press follow-up: user confirmed corrected hover but found no depression on click. Type-12 mouse-down retained normalFrame in the previous patch. It now selects BODY5 for uncompleted gray levels and BODY2 for completed levels, while hover continues using BODY1. Campaign choices retain their existing BODY2 press. Added checks that mouse-down changes the rendered interior, leaving cancels the pressed image, and level release restores normal artwork plus outline. All 647 selection checks and unchanged layout/source-artwork comparisons pass; main/audio and Sound Options runners pass again. Visual acceptance is still pending. This supersedes the previous patch's incomplete press coverage.

2026-10-16 hover correction, pending user acceptance on `fix/level-select-hover`: the renewed report isolated premature depression to uncompleted level icons. The existing renderer overlaid BODY5 (full gray pressed artwork) on BODY4 during hover. Retained REA evidence establishes that `0x411d00` instead temporarily selects runtime +0x70 and calls transparent `0x412200`; loader `0x41d620` maps BODY1 to +0x70, BODY4 to +0x14 and BODY5 to +0x18. Hover now uses BODY1 for these icons too. This is a correction to recovered behavior, with existing press/release handling retained. The earlier warning against speculative button changes below remains historical context; this correction has a reproduced cause.

Added pixel-level hover checks across all seven selection screens in fresh and completed progression states: enabled icons change only the original yellow mask, their interiors and normal state remain intact, leaving restores artwork, and locked icons remain unchanged. The regression failed before the correction and passes afterward: 380 Campaign/Credits checks total. Build/self-test, original-artwork layout comparison (2,393,804 pixels), audio validation and Sound Options validation passed again; ten main-menu captures remain byte-identical. World and full-manifest integrity suites were not rerun for this isolated menu change.

`prepare-campaign-credits.cjs` verifies the archive identity, parses CDAT chunks, validates original coordinates and padded BODY lengths, and skips empty terminators. It regenerates assets for eight screens, the excluded `generated-campaign-credits.h`, and a local structure report. Conflicting existing asset bytes are refused. The build runs this fourth preparation script.

The user accepted the credits-spacing correction but reported that the attempted button correction made behavior worse. At their request, both recent button changes were reverted: the extra pressed-frame assignment and the render-time restoration guard. Button behavior is restored to the initial Campaign/Credits test build. The originally reported minor icon issue remains deferred; do not apply another speculative button fix. Existing sliders and accepted credits changes are preserved.

Run from the repository root:

```powershell
.\native-prototype\bin\tanktics-menu.exe --menus-test | Out-Host
node native-prototype/validate-campaign-credits.cjs
node native-prototype/run-audio-validation.cjs
node native-prototype/validate-sound-options.cjs
node native-prototype/test-audio-assets.cjs
```

The new validator runs headless SDL software rendering and saves nine captures: eight layouts and scrolled Credits. Original artwork is compared independently from archive bytes. Credits text/help regions are excluded because their font is temporary. Test modes do not write native settings.

Results after the requested button rollback: **81** native Campaign/Credits checks passed; **487** widget images and **4,930,686** source pixel bytes matched; **2,393,804** rendered pixels matched with zero differences. Credits scroll/loop/reentry, fixed line spacing, original locks, all return paths and retained settings are covered. Existing **28** menu, **6** sound-event, **34** Sound Options, **115** audio, **20** audio-integrity, **15** archive, **20** graphics and **46** menu-asset checks, plus localization, passed. Ten menu captures remain byte-identical; Sound Options matches307,200 pixels. Original game files and known-good backups passed integrity checks.

The user confirmed Credits is fixed and accepted the complete build after the button rollback. The accepted application source at `d472ec6` is promoted to stable milestone `v0.2.0`; this promotion only updates documentation. All images, raw evidence, screenshots, reports, original text, generated headers, binaries, dependencies and runtime state remain local-only. The earlier `v0.1.2` milestone remains unchanged as a recovery point.


## 2026-10-31 original-font restoration

Normal playable now draws original indexed FENDFNT1 names/font0 and FENDFNT2 headings/font1. Normal-mode `*0` strips both marker characters and uses font0. Font loader mapping412740 is retained in native-menu-newhead-font.json, evidence ev_bd87922dea3a218f8ba14c9b3a3744a3bf3aaa2aec114462a16dbf80dfb5ff2b. Credit renderer411380 is retained in campaign-credits-evidence.json, evidence ev_092ab09c7a52dec5400d4c7aacfefe2620b3535b0d0f6ed5168a8194e5bb8f5b; row layout4116b0 is ev_16a1c14c2788c6e37d64811c286edd3326437241aea83a53ef4b819e9fa10a67. All bind original executable SHA efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10 and Ghidra12.1.4 static evidence; this does not claim observed original runtime execution.

Assets14:0/14:1 each contain257 eight-byte glyph descriptors;15:0/15:1 each contain45954 original indexed pixels. Maximum height18 gives19px source-derived pitch. Clipping/centering uses native glyph metrics and the original text panel. The old debug-font paragraph above is historical; uniform relative row insertion remains the accepted overlap-avoidance adjustment. The optional M-key alternate-font mode and original placement quirks remain outside this restoration.1018 credits/menu assertions and native capture validate the installed implementation.
