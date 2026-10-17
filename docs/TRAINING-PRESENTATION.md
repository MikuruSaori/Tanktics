# Training presentation

Training messages use original font3 with the original font7 highlighted next character and underscore cursor. The user corrected the earlier centered preview: text belongs at the top and reveals gradually with typing sound. The original sidebar-enabled rectangle is left170, top10, right630, bottom250 in the full640?480 logical screen; without the sidebar its left edge is10. Debug controls are hidden in normal Training; F1 toggles the inspection strip.

## Original text and sound

The executable SHA256 is efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10; archive SHA256 is65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f. These are static executable/resource findings, not a new original-runtime recording.

| Address/resource | Recovered behavior |
| --- | --- |
| 41bba0 /41bbaf | Load normal font3 at66d428 and cursor font7 at66d420 through40f9f0. |
| 14:3 /15:3 | 256 normal glyph descriptors and38835 indexed pixels. |
| 14:7 /15:7 | 256 highlighted glyph descriptors and38823 indexed pixels. |
| 40f1c0 /40f550 /40f7a0 | Glyph-width advances, width measurement and21-pixel maximum line height. |
| 43d350 /43d470 /417350 | Message queue insertion, one dequeue per display update and a200-update display lifetime. |
| 4173d0 /417480 /417580 | Append history, retaining up to four message slots and dropping the oldest. |
| 4175c0 /40f5b0 | Rectangle(left=170 with panel, otherwise10; top=10; right=630; bottom=250); sequential two-UTF16-unit reveal. |
| 417920 | Normal prefix in font3, next character plus underscore literal6243c4 in font7, then typing sound408bd0. |
| 408bd0 /448a50 /43e000 | Three RNG draws: bank4 sample93or94, rate21000+rand%1000, gain80+rand%25; dedicated centered response channel. |
| 41fa60 | Full640?480 image at padded-buffer(48,36), matching text origin0x67b0 at stride736. No implicit168-pixel text shift. |

The initial investigation incorrectly interpreted the conditional170 as the rectangle's top bound. Tracing40f5b0's coordinate/extent writes resolves it as the left bound; this is corrected evidence, not a layout modernization. 416760 also uses448970 to gate sidebar drawing.

Normal glyph index0 is transparent; original dark edging and pale green pixels remain intact. Cursor font7 supplies its own gold palette pixels. TNTF cache version2 retains both fonts, totaling81778bytes. Generated commercial caches and screenshots remain excluded from Git.

## Adapter and limits

Training action16/73 now emits each message occurrence to the display adapter, including repeated IDs. Following the user's runtime comparison, the adapter replaces the displayed instruction on every new dialogue event, including repeated IDs, reveals two verified-English bytes per display step, refreshes a200-step lifetime, and clears on reset. Original four-slot log/history storage remains a recovered fact; displaying all four together was incorrect for the requested Training view. Space still advances tutorial narration through the existing script input; it also finishes currently displayed text. Enter/keypad Enter adds the explicitly requested modernization described below. Font layout measures the complete text before clipping the revealed prefix, so advancing letters do not recenter or rewrap prior letters.

The portable viewer schedules display updates at49ms, rather than claiming the original render-call rate has been measured. Typing uses a separate copy of the original MSVCRT RNG formula, avoiding changes to simulation randomness; the original shared random state is not reconstructed. Typing interrupts the existing centered response channel as recovered; action effects and continuous engines retain their other channels. No original spoken narration waveform was identified in the bounded417350?4179d0 message path. Full message history wrapping/clipping, exact per-call first/last-frame phase, global queue arbitration and localized UTF16 handling remain bounded reconstruction limits. All66 Training messages are printable ASCII; other locales are not claimed.

See [gameplay sidebar](GAMEPLAY-SIDEBAR.md) for the recovered frame and outstanding minimap/readout work.

## Tank command markers

The viewer replaces the temporary green ground ring and yellow destination cross with original command artwork. Friendly tank hover uses original 3D model **663**; a selected tank's valid terrain-order cursor uses model **664**. These are meshes in common model bank **12:0**, with unchanged vertices and flat faces. They move with the pointer's world target. No evidence establishes the old persistent destination cross as an original feature, so no persistent destination marker is synthesized.

The selected tank also has an original **2D radar marker**. Original selection action `0x41a3c0` obtains the radar with `0x48c550` and starts sequence `8 + 6*playerColor + tankStyle` through `0x440ce0`; deselection `0x41a560` clears it with `0x440d40`. Initial Training player/style0 uses sequence8: one looping sprite, descriptor75, dwell254. Preparation retains player0's six source styles, `SELECT_G0_R0` through `R5`, from **19:0** and texture **11:16**. Each is a 32 by32 zero-transparent rectangle at X0/32/64/96/128/160, Y42. The marker follows the current radar mesh bounds and draws above the radar in the final object-marker layer, using the same recovered placement as tutorial arrows. It remains a sprite even though the pointer cursor and range indicators are 3D meshes.

| Original address | Finding |
| --- | --- |
| `0x43f350`, `0x43fa80`, `0x440560` | Choose pointer context, instance color and visibility; friendly hover uses selector400f. |
| `0x43fb20`, `0x43fc3a` | With selected tanks and valid terrain, choose selector4011. |
| `0x47aba0`, `0x41e360`, `0x41e3b0` | Construct the type11 cursor and resolve model-animation descriptors400e through4015 from the executable table at6253b0. These descriptors refer to meshes, rather than the similarly named 2D cursor atlas records. |
| `0x41e450` | Advance model/dwell pairs and loop according to descriptor flags. The cache preserves all eight related sequences, covering models663 through675. |
| `0x4406d0`, `0x440790` | Position object-hover cursors above the highest component; place terrain cursors at the terrain target. |
| `0x43f532`, `0x46ac60` | Apply the current command color to the leading flat color102 material faces, retaining other source materials. |
| `0x43ee46`, `0x43ee5c`, `0x43ee70`, `0x4407f0` | Request green/red command colors and a twelve-color green-to-white-to-green click flash. |
| `0x43f020`, `0x4408c0` | Allocate forty model979 nodes and place them around a friendly hovered tank. Each node is a small flat triangular mesh, following terrain with half a world unit of clearance. |
| `0x489f10`, `0x48a8c0`, `0x41ec60` | Obtain the ring's inner/outer radii from the first two words of weapon records in **7:0**, combining weapon members' ranges. An unarmed tank has no range ring. |
| `0x4410d0`, `0x440e60` | Build the selected-radar marker sequences from the source sprite descriptors. |

The range indicators orbit and pulse using the original sine table in **1:0**. Their phase advances by250 and125 units per update; individual triangles advance the orbit by102 units. Valid friendly hover sets shade offset8; after hover ends it falls to -16 and hides the triangles. Their original render flags6009 select indexed blending through **17:2**, with the shade table from **16:0**. This is a weapon-range indication, not a generic selection outline. The reconstruction has no firing behavior yet.

The local **TNCM** cache contains fourteen mesh records, eight original model-animation sequences, sine/shade/blend resources, weapon ranges and six selected-radar sprites. Preparation pins both source identities and validates the expected source animation descriptors; generated payloads remain excluded from Git.

Command context, covered-pixel picking, pointer target observations, current single-tank selection and49ms scheduling remain the existing inspection adapters. Model geometry, source material replacement and sprite pixels are recovered; the current unlit mesh raster does not recreate original per-face lighting. The range shader uses the viewer's closest-identity shade row24 plus the recovered hover/fade offset, rather than claiming original lighting equivalence. The nearest-color helper follows `0x4719b0`'s squared RGB distance and first-tie rule, but does not reproduce its runtime palette exclusion mask. The current Training palette resolves green/red to79/66. The cursor constructor sets matrix mode5 at entity+44; that mode's complete transform path has not been independently established, and the adapter currently renders zero local rotation. Full original fixed-point/x87 rounding, complete command context transitions, unit factions and selection-marker interaction with concurrent tutorial highlights remain bounded or unresolved. Marker graphics do not change the crane's current picking rules; original cached-bound expansion may have affected original picking.

## Validation

`node native-prototype/prepare-training-font.cjs` prepares the local font. `node native-prototype/test-world-training-text.cjs --assets-only` checks identity, cache bytes, all glyph spans, malformed inputs and character coverage for all 66 messages. The runner without `--assets-only` additionally invokes `--capture-training-text FILE MESSAGE`: message -1 supplies the unchanged scene baseline; messages 0 and 1 test the original single-line introduction and a wrapped instruction. It compares every resulting RGB pixel against the baseline plus independently sampled source glyphs and palette colors.

`trainingTextTests` covers original metrics, every actual Training message, empty bounds, explicit newline and long-word fallback, complete transparent glyph coverage and non-default output pitch. Historical centered-font validation is superseded by the top-layout, cursor-font and narration checks recorded in PROGRESS.md.

`node native-prototype/prepare-command-markers.cjs` prepares the local command cache. `node native-prototype/test-world-command-markers.cjs --assets-only` checks all fourteen meshes against source vertices/faces, all eight original sequences, source sine/shading/blend/weapon records and6,144 selected-marker pixels. Without that flag the runner also verifies the installed runtime cache and invokes eighteen `--capture-command-marker FILE MODE TICK` fixtures. Its independent local affine raster compares visible cursor mesh pixels, and source atlas samples verify selected-radar pixels. Mode3 fixtures additionally verify forty armed-hover markers; terrain placement, fade and mesh/source immutability have native policy checks.

The integrated command runner passed **7,876 checks**, **18 captures**, **6,829 cursor pixels** and **2,556 selected-marker pixels**. The integrated native command suite passed **185 checks**. These verify the reconstruction and source resource fidelity; no original-runtime visual equivalence is claimed.

## Enter to the next playable scene

On feature/training-dialogue-skip, a non-repeated Enter press fast-forwards the current noninteractive Training script with its existing skip input, silently executing normal prerequisite checks, timer changes, releases and gate actions. It stops at a control handoff; if a previously completed objective immediately starts another cutscene in that same scheduler pass, it continues to the next actual playable state. It never assembles a tank, moves one, fabricates occupancy or completes a gameplay objective. If control is already available, Enter dismisses current dialogue without additional fast-forward script ticks. Typing response playback stops and text clears at the handoff; later cutscenes still play normally. A20000-step work limit leaves an incomplete scene's real control state intact. This feature is intentionally modernized, not recovered original input. It applies to the implemented Training scheduler; other missions/cutscene systems remain unavailable.
