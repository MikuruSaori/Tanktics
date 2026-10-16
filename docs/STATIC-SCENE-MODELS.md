# Static scene objects and models

Accepted 2026-10-16 as **v0.3.4**: the user compared against the original game, inspected the lower-right grove and confirmed accuracy. The apparent missing-tree report is resolved for that area: those trees were already present below startup, while B visited a different representative instance. Accepted application source is `e405f08`; promotion changes documentation only, with no new code, rebuild or automated regression runs. All 200 first Training grid-scenery instances are retained. Main and the annotated milestone preserve the accepted build; prior tags remain unchanged. Dynamic entities/other meshes and exact original runtime rounding/depth-tie behavior remain unfinished. This visual acceptance is not a pixel-level original-game comparison. The sections below retain historical research and validation; their unresolved-comparison/pending-acceptance statements are superseded by this paragraph.

## Location audit after original-game feedback

2026-10-16: the user compared with the original game and reported generally correct trees but an apparently missing block of regular trees toward the lower right. This is an unresolved original-runtime comparison, not acceptance of scenery completeness. The earlier intuition-based feedback only supported natural-looking ground anchoring.

The current source contains a candidate grove: 31 type-62 regular trees in grid X 50..54, Y 34..40. Their zero-based source indices are 84..92, 99..106, 113..116 and 125..134 (not every record between the endpoints). All lie below the startup viewport's bottom edge. The B shortcut's representative view for their sprite type is at camera `(904,263)`, a different area; B visits one instance per type and cannot establish map-wide coverage. The candidate grove is already in the original 200-instance cache; no additional trees were invented, added or moved during this audit.

Added `--inspect-at X Y` for interactive inspection and `--capture-at FILE.bmp X Y TICK` for bounded, fixed-tick native captures. Launch the candidate grove from the repository root with:

```powershell
& .\native-prototype\bin\tanktics-world.exe --inspect-at 1560 1000
```

`node native-prototype/audit-scenery-locations.cjs` reproduces the audit. It compares the installed native scenery cache byte-for-byte with source-derived data, sweeps twenty overlapping native captures covering the entire 3120 x 1794 raster, and adds a grove capture. All **200 source records** have final visible pixels in the reference ownership map; all **6,451,200 native capture pixels** agree with the compositor. Six invalid camera/tick inputs were rejected. The script writes excluded `world-research/scenery-location-audit.json`, `scenery-lower-right-grove.png`, `scenery-full-map.png` and `scenery-full-map-marked.png` under `native-prototype/`. Yellow marks startup, cyan marks the grove viewport. These outputs show what the native viewer actually renders; they are not an independent original-game screenshot comparison.

Reused REA evidence for `0x4b60b0`, `0x47ac20` and `0x4b6230` identifies the scenery loader chain as their only analyzed direct callers (retained in `scenery-rendering-evidence.json`). This supports the serialized group as the examined initialization source, but incomplete indirect/runtime coverage does not establish that the original can never add scenery. The user's same-area comparison remains needed before concluding this explains the report.

New validation: rebuild and 20 preview / 12 water / 14 scenery native checks passed; 61 scenery checks matched 7,065,600 pixels, and 156 preview checks passed with the accepted 307,200-pixel terrain/water startup control unchanged. The map audit passed as above. Scenery cache SHA-256 remains `0e2d2c06718840f077f8c90eb21a92b9965c556e7b21d550f2eb1a7262036b5d`; placement/rendering and accepted ground/water data are unchanged. Fresh manifest comparison still finds only the previously reported `TANKTICS.RPT` mismatch. Menu/audio regressions remain the preceding integration run; they were not rerun for these camera-only diagnostic additions. Main and v0.3.3 remain preserved.

## Native scenery working version

2026-10-16: the separate Training viewer now draws all 200 grid-scenery instances using the eleven verified sprites. Integration awaits user visual acceptance on `research/static-scene-models`; main/tag `v0.3.3` remain preserved. Dynamic entities, other mesh objects and gameplay are absent. The remainder of this document retains historical research; this section supersedes its integration-pending descriptions.

Recovered anchoring follows `0x4b62d0` -> `0x476000` -> `0x4ae290`: horizontal coordinates are cell centers and elevation subtracts the sprite's model-space lower bound. At cell centers the original chooses quadrant 1 and samples `0x4ab1f0(16,15,table)`; the eight signed offsets are 15,-15,1,31,16,-16,-31,-1, read from the pinned executable's original tables. Terrain elevation uses factor `0x3144` and the recovered shape dispatch. Of 200 placements, 192 use flat shape 0; eight use shapes 2,4,8,31,32. General signed/off-center interpolation remains outside this Training slice.

`0x4480d0` supplies center projection using original 48/24/6 geometry and vertical coefficient `7.9289566e-05`. Sprite lower bounds use high-resolution scale `0x21f0ed`. `0x461199` uses original atlas width/height, including asymmetric odd-dimension bounds. `0x405b30` reverses native scanline pointers; together with `0x461289`'s decreasing V this produces top-down atlas rows on screen. The native port copies those indices at original logical pixel dimensions and skips index zero. Contact-sheet enlargement is not used in the scene.

`0x4471d0` prepares ground before `0x425ca0`. Water enters queue 1 (`0x40a820`), while these sprites use queue 3 (`0x4737f0`). `0x46abf0` drains water first and sorts queue 3 through `0x404fe0` -> `0x4050c0`. The port draws scenery over terrain/water in ascending view-Z direction from `0x405310`; it does not invent a terrain Z buffer. Exact x87 intermediate precision, integer key quantization and equal-key quicksort order remain unverified. Preparation uses portable float32/nearest-even anchoring and fractional relative depth keys. These are disclosed implementation approximations, not user-designated modernizations or proof of original-runtime equivalence.

`prepare-scenery.cjs` generates excluded `training1-scenery.bin` and placement metadata locally; the build copies the cache beside the other world assets. The native reader bounds counts, coordinates, sprite indices and contiguous pixel spans. The compositor clips all edges and honors texture pitch. `world-scenery.cjs` supplies the JS reference compositor. Ground and water assets are unchanged.

Build/run from the repository root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
node native-prototype/test-world-scenery.cjs
& .\native-prototype\bin\tanktics-world.exe
```

Normal launch shows scenery. WASD/arrows pan; **B** cycles eleven scenery views, **N** cycles water views, Home restores accepted setup framing, Esc closes. `--scenery-test` begins at the first scenery view. These inspection controls are temporary development controls. `--capture-scene FILE.bmp` captures startup with scenery; `--capture-scenery FILE.bmp TYPE TICK` captures a type at a fixed water tick. Legacy `--capture`/`--capture-water` retain the accepted terrain/water-only controls for regression testing; those images do not represent the new interactive view.

New validation: build passed with **20 preview, 12 water and 14 scenery native checks**. **61 scenery checks** matched all **7,065,600 SDL pixels** across 23 captures (startup and every type at two water ticks). **156 preview checks**, **113 water checks** (5,529,600 pixels), **21 camera**, **38 material**, **84 model**, **17 isolated preview** and **130 terrain** checks passed. The accepted startup control matched 307,200 pixels. Smoke reported 1280 x 960. Campaign/Credits, Sound Options, archive/graphics/menu-assets and menu/audio runners passed again, including eight layout compositions, Sound Options pixels and ten byte-identical menu captures. Comparisons establish reference consistency and regression protection, not an original-runtime scene match. Fresh manifest comparison still finds only the known `TANKTICS.RPT` mismatch; the other 25 files match. Briefing/audio-asset full-manifest suites were not rerun; their known report-file mismatch was not bypassed or rewritten.

Raw evidence/snapshot remain excluded as `native-prototype/world-research/scenery-rendering-evidence.json` / `scenery-rendering-snapshot.json`. Key REA IDs: cell-center height `ev_b2a04482f9ca848c538e5f31a09d55998cbcf8855b9d17f5db648f44427b90cb`, slope lookup `ev_7929f86974062a76068445e76b9892d2ddd92e8b9ca4bcecdd5e15c6141f2785`, queue classification `ev_f17ae1fda2ac539068f4db566f1146b60dd0d1fcfe0496dbe293d1415cd74975`, sorting `ev_b4eec81935083c0e6b45dbdb2468f6c0eb75907de1334d4db6f3c59b1f64a23e`, sprite bounds `ev_091ed8a30c312f5c3151b011dbf6fc0a59a59b80ed9f5a90a29a41defdc243bc`, reverse scanlines `ev_e1be1175bbc12570b63ad2929c29d05bd8fd43622a7b3ee545ba59806da3cf81`, view-Z `ev_1439471dcfbad3801a3bb0af8c707ee9307adc5e7bff0ab5a919c45dcb11eb29`.

Next: user verification of placement, size and overlap, then preserve acceptance before widening to dynamic entities/meshes. Exact runtime rounding/order and original visual comparison remain open.

Initial research pass, 2026-10-16, on `research/static-scene-models`. Accepted water remains preserved by annotated tag `v0.3.3`; the viewer and menu are unchanged. This pass establishes model-bank structure and the start of scenario object serialization. Static scenery identification and rendering remain unfinished.

## Continuation: scenery, faces and isolated previews

User verification (2026-10-16): the contact sheet contains three cacti, one palm, six regular trees and one snow tree, with differing proportions. The user verified these eleven isolated sprites. The bottom-right black square is an unused twelfth sheet slot. This is artwork verification, not acceptance of scene integration, positioning or scale; no new automated checks ran for this confirmation.

2026-10-16: the inspector now bounds all nineteen version-14 object arrays in original read order. First Training's arrays end at offset 8888; this is not the trigger offset (9747). The intervening scenario tables remain separate. Counts/strides come from `0x42f5b0` and its individual reader callees, not allocation sizes alone. Both header version bytes are checked. All forty levels parse, including 15,374 grid-scenery records. Most other object groups retain raw records with unresolved semantics.

The `0x437440` group contains 12-byte grid-scenery records. `0x430940` selects type from record+8, grid X from byte+0 and grid Y from byte+2. `0x4b60b0` allocates from a 512-entry pool, and `0x4b6230` claims the grid cell. `0x4b62d0` places the object at `(cell + 0.5)` in 16.16 horizontal coordinates, gets terrain elevation through `0x4ae290`, and subtracts the model's minimum vertical bound. The inspector validates coordinate range, unique occupied cells, capacity and model references; actual scene placement/interpolated height is not implemented yet.

Selection follows `0x4b61a0` -> `0x47ac20` -> `0x479e50` (case 13) -> `0x47a0b0`. The last routine maps scenery type to canonical model ID. IDs span four era banks followed by the common bank, with base IDs 0, 134, 283, 422 and 559. The mapping intentionally has no type 49. Canonical ID is not always a drawable mesh: `0x467010` initializes a sprite-substitution table through `0x467040`, and `0x473620` returns a generated sprite model for substituted IDs.

**First Training's 200 scenery instances use eleven sprite types, not the placeholder mesh geometry.** Their canonical IDs are 705,706,709,712,713,714,716,719,721,722,724; substituted sprite indices are 67,68,71,89,90,91,93,112,115,116,139. The named table identifies cacti, a palm, several trees and a snow tree. All eleven use texture resource `11:9`. First Training instance counts respectively are 3,35,73,3,8,7,7,6,38,3,17. The isolated mesh view exposed identical placeholder triangles for these IDs, which prompted the substitution trace; those triangles must not be integrated as scenery.

`0x4702c0` loads 215 sprite definitions from resource `21:0` (`pctchr.txt`, selected by `0x4346f0`). Each row has a name, texture page, X, Y, width and height; `*` terminates the text. `0x46f3f0` generates sprite model/face records and `0x46f440` assigns inclusive atlas endpoints. `0x467da0` supplies era/common page relocation. `0x461289` copies nonzero texels and skips zero. Its native sampler decrements V; native screen/scanline coordinates must be considered together when porting it. The diagnostic PNG uses top-down source atlas rows and integer scaling; independently applying a V reversal to that PNG makes the artwork upside down.

The earlier inventory's **107,247 “vertices” were total vectors**. `0x402000` and bounding routine `0x476000` distinguish 57,078 geometry positions from 50,169 face normals: position count is total vector count minus face count. The decoder now exposes those arrays separately. Every face in the five serialized banks has flags 0 (flat color) or 2 (textured), and three or four corners. Recovered face fields are:

| Face offset | Field |
|---|---|
| +0 | Color byte |
| +1 | 16-bit flags |
| +3 | 16-bit corner count |
| +5 | 16-bit bank-local texture page |
| +7 | 16-bit normal vector index |
| +9 | Up to four 16-bit position indices |
| +17 | Up to four packed UV pairs, U low byte / V high byte |

All 50,169 faces pass position-index and normal-index validation; every normal index lies in its model's normal tail. These rules apply to serialized mesh records; generated sprite records have different flags/counts and are kept separate. `0x4335b0` maps era/common texture pages to archive group 11 starts 21,27,34,41,0 respectively. Runtime lighting, face masks, clipping and painter ordering remain unported.

Run `node scripts/preview-scene-models.cjs` for excluded local artifacts:

- `native-prototype/world-research/scene-sprite-sheet.png`: the eleven recovered scenery cutouts, arranged by canonical ID, with instance counts/names/rectangles in `scene-model-preview.json`.
- `native-prototype/world-research/scene-mesh-diagnostic.png`: a genuine polygon model rendered with decoded faces/UVs. This uses a fitted orthographic camera, generic Z buffer, affine triangles and unshaded palette. It is a temporary inspection aid, not recovered original rendering or a modernization.

New checks: **84 scene/model**, **17 sprite/diagnostic preview**, and **130 terrain** checks passed. Coverage includes malformed counts/offsets, all bank face indices/normals, truncation of the complete object-array span in every level, scenery mapping gaps, sprite metadata bounds, executable identity, UV sampling and diagnostic depth-order independence. Both previews were generated and visually inspected. A fresh manifest comparison again found only `TANKTICS.RPT` differs; the other 25 game files match. Native builds and world/menu/audio regressions were not rerun because no native source/build/assets were changed.

Remaining: recover original sprite screen placement and scale, terrain interpolation and bounds, queue ordering/occlusion with terrain and water, and flags/shading for mesh objects. Then integrate a bounded first-Training scenery view and run native/pixel regressions before user acceptance. No native feature is awaiting acceptance in this research pass.

Continuation evidence/snapshot: local excluded `static-scene-details-evidence.json` / `static-scene-details-snapshot.json` under `native-prototype/world-research/`. Selected REA IDs:

| Procedure | Evidence ID |
|---|---|
| Grid scenery construction `0x430940` | `ev_aa738b14145960e693d5f51048c4191e3d0b0b38b2842ddd852a338f67040c57` |
| Grid scenery placement `0x4b6230` | `ev_badf418d599674ff33cef7b9ddde0d2c3dc03fbd4422243ebbdceb77efb6283f` |
| Scenery ID mapping `0x47a0b0` | `ev_1f761290f9eec3938a7b5208d954ca8e0d9a881a792ce7b7a1f1e3c3e4843d52` |
| Sprite substitution `0x467040` | `ev_5cf39d0d9af3f6f4fe5e9744a1cb507d2ef297078f57031940e4bb63b80370b2` |
| Sprite metadata `0x4702c0` | `ev_a0dc7a1be07ec724819e67515c9b8311a8ac27bb4abd6da82f4c80e955453abf` |
| Sprite transparency sampler `0x461289` | `ev_58d6e2add2f93a4c6eee88519d61b57aeebbd723585aac9accb72ec4502243f9` |
| Vector bounds `0x476000` | `ev_5996c52ba12a7b701a82a8cdd612d23851e1dcef4c8a170ebd59e8969ae41ca8` |

The following sections retain the initial research pass; continuation findings above supersede their unfinished decoder descriptions and vertex terminology.

## Recovered structure

Static REA/Ghidra evidence uses local `game/tanktics.exe`, SHA-256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`, and the hash-pinned archive used by the terrain inspector. These are shipped-code observations, not original runtime captures.

`0x4312d0` loads terrain, water, then objects through `0x42e750` -> `0x42f500`. Version 14 reads a 24-byte header (`0x4366c0`) and a 20-byte header (`0x437500`). `0x42f5b0` reads multiple typed arrays, not one uniform entity list. Its first group count is the high word at first-header offset 8; its records are 36 bytes (`0x436ab0`). The next group uses the low word there and 32-byte records (`0x436b60`). Subsequent groups remain to decode.

`0x42fe60` dispatches first-group kinds 0..3 to four constructors, copies flags/state, and applies position/orientation through `0x485460`. This group includes dynamic entities: it must not be equated with trees/rocks/static scenery. Position is copied as three 32-bit values from record+8 (`0x437730`). Orientation copies ten bytes from record+20 (`0x4376d0`); units/angle semantics remain unresolved. First Training has seven records at offsets 5432..5684, after water ends at 5388 and the two headers. The inspector retains serialized values without inventing names or model mappings.

`0x433880` loads five model banks from archive group 12. Runtime bank types 0,1,2,3,4 select archive members 1,2,3,4,0 respectively. `0x46ef00` hands each bank to relocation function `0x405220`:

| Bank-relative field | Recovered interpretation |
|---|---|
| +0 | `3DE0` marker observed in all five payloads |
| +4 | 32-bit model count |
| +8 | Table of 32-bit model offsets |
| model+2 | 16-bit face count |
| model+4 | 16-bit vertex count, corroborated by `0x402000` |
| model+6 | 32-bit vertex-array offset |
| model+10 | 32-bit face-offset-table offset |
| vertex | Three signed 16-bit coordinates, six bytes total (`0x402000`) |
| face+5 | 16-bit texture-page index, adjusted during relocation |

All offsets above are relative to the bank start before relocation. The inspector never applies native pointer values or executes machine code. It validates ranges but does not yet decode face bodies or validate their vertex references. `0x402000` has mesh and sprite-style branches; a complete renderer needs those flags, face layouts, clipping, palette/shading, texture relocation and depth ordering.

| Archive member | Models | Vertices | Faces |
|---|---:|---:|---:|
| 12:0 | 421 | 39,264 | 18,846 |
| 12:1 | 134 | 19,879 | 9,562 |
| 12:2 | 149 | 21,549 | 10,085 |
| 12:3 | 139 | 13,743 | 5,822 |
| 12:4 | 137 | 12,812 | 5,854 |

These are serialized records, not counts of unique visible objects or animation clips.

## Reproduction and validation

Run `node scripts/inspect-scene-models.cjs` and `node scripts/test-scene-models.cjs` from the repository root. The generated `native-prototype/world-research/scene-model-inventory.json` includes geometry and remains excluded. New validation: 20 scene/model checks passed, including signed-coordinate decoding, bounds/corruption rejection, all five complete banks and forty object prefixes. The 130 terrain checks passed. The briefing suite reached its final manifest check, which failed for `game/TANKTICS.RPT`; a separate full manifest comparison found only that report differs, with the other 25 files matching. No original files were modified by this investigation. Native build, rendering, water and menu/audio checks were not rerun; prior results remain historical.

Next: decode the remaining typed object groups, identify static scenery constructors and model IDs, then decode face records/UVs and build an isolated model inspection view before adding correctly ordered objects to the accepted terrain/water viewer. No modernization decisions were introduced.

## Evidence ledger

Complete cumulative evidence and snapshot remain excluded under `native-prototype/world-research/static-scene-evidence.json` and `static-scene-snapshot.json`. Reused observations also remain in `water-rendering-evidence.json`.

| Procedure | Evidence ID |
|---|---|
| Version-14 object loading `0x42f500` | `ev_e098fe3190800062ced017bf4b3ace1f9def6db034bd5faf6508e6a4b199b23f` |
| Group reader `0x436ab0` | `ev_23d5a0d69ac8f120b1b4f1ac82ae3edc37140417488ce1db61d4ab2c6697d393` |
| Second group reader `0x436b60` | `ev_a32d64107163328151accc11bcb42f966855dd103fb641c7748c527c3023bd3c` |
| Orientation copy `0x4376d0` | `ev_32dc1fe078c58338850ce50a07d8ab23a1a3f79812ad57c8e97ddfa3101df7c5` |
| Model bank selection `0x433880` | `ev_2f45c4f4686fb2742440676831ce3559bf51e8435ee82f7281484fedcc569331` |
| Bank relocation `0x405220` | `ev_e7828641dad19b56fed392a8946e15033c1a8d431a97ecf3040f826fc803f177` |
| Object geometry `0x402000` | `ev_c766914f2503ca27835905a5ddf041924bd2e2dd668e3c43a4290eb0a248609b` |
