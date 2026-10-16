# World rendering investigation

Research completed 2026-10-15 on `research/world-rendering`, continuing the briefing research. User visually tested and accepted the separate first-Training terrain preview on 2026-10-16 with no issues. It is preserved as milestone `v0.3.0`; the earlier menu milestone `v0.2.0` remains intact. The menu executable and gameplay remain unchanged.

Accepted update (2026-10-16): the terrain-blending feature adds recovered terrain transition rules and original edge artwork to the first Training preview. The user tested it successfully; it is preserved on main as milestone `v0.3.1`. The base-only material descriptions below record the earlier `v0.3.0` milestone; see [TERRAIN-BLENDING.md](TERRAIN-BLENDING.md) for the new implementation, evidence and checks. Water, objects and the original starting camera remain unfinished.

## What the shipped program establishes

Target: local `game/tanktics.exe`, SHA-256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`. Archive: local `game/data/tankdata.bin`, SHA-256 `65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f`. Findings below are static REA/Ghidra observations, not original runtime captures.

The game combines an isometric tile compositor for ground with a custom software polygon renderer for objects/water. The earlier description of the entire world as polygon-rendered was too broad. Previously recovered texture-sampling instructions at `0x45fb00` use 256-byte texture rows and indexed texels; the palette conversion is documented in [graphics findings](../graphics-format-findings.md). Tracing connects the scenario frame path to polygon dispatch and DirectDraw presentation:

- `0x447070` -> `0x4473f0` -> `0x4471d0` performs scene preparation, including `0x425ca0` -> `0x46a600` and `0x46abf0`.
- `0x46a600` iterates scene objects, applies visibility/flag decisions, and queues geometry through `0x402000`. It also invokes `0x40a820`, whose observed water polygon construction writes three- and four-vertex records with texture coordinates and projected screen positions. This function alone is not proof of the complete terrain projection path.
- `0x46abf0` drains multiple queues through `0x4051a0`. Queue entries route to `0x43d520` or `0x43d870`; the former tests screen bounds and dispatches through polygon-function tables, while the latter selects specialized raster routines. Recovered signatures omit register arguments in some calls; pseudocode must not be treated as compilable source.
- `0x4be860` locks the display back surface through `0x45c5f0`, copies pixels through `0x42ac50` or `0x42abf0`, and unlocks through `0x45c6b0`. Unlock failure explicitly reports a DirectDraw error. The copy loops have 640-byte destination row stride and 736-byte source stride, copying 624 or 464 bytes per row for 464 rows. These are observed copy dimensions, not a claim that every world viewport uses the same size.

Conclusion: replacing legacy display plumbing does not require replacing the original scene representation or immediately adopting a new 3D engine. A faithful portable software implementation is feasible in principle; performance and fidelity remain to be measured.

## Recovered terrain prefix

The scenario-loading chain `0x431770` -> `0x4312d0` -> `0x430e20` selects `0x4310c0` for version 14. The earlier scenario header loader reads 15 bytes (`0x430c60` -> `0x436770`). Header byte 13 counts player records and byte 14 selects the format. Version-14 player records consume 44 bytes each (`0x436a00`). All 40 local levels use version 14 and two player records.

At relative offset `15 + playerCount * 44`, `0x4368b0` reads a four-byte map header: two dimension bytes, the format byte, and an as-yet unnamed fourth byte. `0x436960` reads the product of those dimensions as raw terrain bytes for version 14. Do not reinterpret the remaining level bytes as terrain; water, entities and triggers follow.

`0x4311d0` consumes one byte per grid entry. It preserves the low six bits in a runtime cell, sign-extends that six-bit value, and stores its absolute magnitude in another field. Runtime addressing uses an outer stride of 128 cells and 16 bytes per cell. `0x4a8620` then compares neighboring cell heights and derives terrain-shape codes, including neighbor-dependent seam decisions. The preview implements this shape selection for the first Training map. General signed-height semantics outside this scene still require investigation.

`scripts/inspect-world-terrain.cjs` implements only this verified version-14 prefix. It pins the archive hash, validates bounds/version/dimensions and writes a local inventory for all 40 maps. It labels dimensions outer/inner deliberately until camera/world axes are confirmed. First Training (`L:24`) has 63 x 63 samples, raw derived magnitudes 4 through 10. Its grid begins at archive offset 26,007,656, length 3,969, SHA-256 `e901c792a96f3e17adcfb10dea10456a588aac404cbb561f9858aa8771579387`.

Run from the project root:

```powershell
node scripts/inspect-world-terrain.cjs
node scripts/test-world-terrain.cjs
```

The generated `native-prototype/world-research/terrain-inventory.json` contains commercial map data and remains excluded from Git.

## Rendering decision and next implementation

Start with a portable CPU renderer displayed using the existing SDL3 dependency. Keep scene decoding, camera transforms, polygon preparation and pixel presentation separate. Preserve indexed texture/palette behavior and the original logical resolution as the reference path. Expand the completed indexed framebuffer to a supported RGB format, write each row respecting SDL's returned pitch, and display it through a streaming texture. SDL documents streaming texture locking for frequently updated pixel data; locked contents are write-only and must be fully supplied by the application. See [SDL_LockTexture](https://wiki.libsdl.org/SDL3/SDL_LockTexture) and [SDL_UpdateTexture](https://wiki.libsdl.org/SDL3/SDL_UpdateTexture).

This is a proposed native-port implementation approach, not recovered original SDL usage or a user-designated visual modernization. No new graphics dependency is needed for the first slice. Keep a later hardware renderer possible, but defer choosing one until a reference scene exposes actual performance requirements and visual comparisons. Current evidence does not establish original Z-buffer/painter ordering, perspective correction, full lighting or clipping behavior.

The first visible milestone should load the real first Training terrain in a separate development entry point, with read-only camera movement and original textures. Before implementing its surfaces, trace the terrain geometry producer, slope-template table, texture assignment, camera transform and depth ordering. Do not silently replace slope templates with generic heightfield triangles and call it faithful. Then add water, static models and entity placement, followed by the in-world briefing overlay and scripted camera ownership. Campaign progression, gameplay and the accepted menu interactions remain outside that first renderer slice.

## Validation and remaining work

This pass: 130 terrain checks passed, covering every grid's source hash/length, truncation of every level, known map sizes, all 64 signed six-bit values with high flag bits present, invalid dimensions, format mismatch and truncated headers/records. The existing 60 mission-briefing checks also passed, including original-file integrity. These are decoder checks, not visual or rendering-performance tests. Native source/executable unchanged; native menu/audio regressions were not rerun.

The preceding paragraph records the initial decoder pass. The continuation below records the new implementation and validation; it supersedes the earlier implementation-pending status.

## First Training terrain preview

Ground rendering is established by `0x4ab5c0` -> `0x4bd500`, also used by the incremental terrain redraw path `0x40df50`. It composes four packed raster fragments per cell, selected from 47 terrain shape codes. It does not send the ground through the object polygon pipeline. `0x4bd3b0` maps material and transition nibbles to one of 13 TILE bodies loaded by `0x41db40`. The high-resolution variant stride is 5,184 bytes. Each variant has four quadrant banks of 1,296 bytes; fragments within each bank have lengths 216,144,72,183,150,177,111,105,138. The native blitters at `0x42adb0` through `0x42c2d0` expand these packed pixels into a 736-byte-stride buffer. Zero-valued texels are written too; this is not a color-key sprite operation.

`prepare-world.cjs` decodes only the pinned executable's straight-line MOVS/ADD/INC blitter instruction subset into pixel placements. It checks short prologue/epilogue signatures and fails on unsupported instructions; it never executes original machine code. No copied executable sections, raw decompilations or tile pixels are embedded in committed assets. The build reads the owner's local executable/archive and generates the raster data locally. The 47-code fragment dispatch and neighbor-based slope decisions are separately reconstructed in authored source.

The high-resolution setup `0x4488f0` supplies tile width 48, flat tile height 24 and vertical height step 6. `0x447bf0` and `0x4ab0c0` establish the ground projection: horizontal difference between map axes, vertical sum, and an elevation offset of `(31 - height) * 6`. The preview uses `pixelX = (outer - inner - 1) * 24 + originX` and `pixelY = (outer + inner) * 12 + (31 - height) * 6 + originY`. Its origin adds margin around the map. This is a recovered isometric view, not a free perspective/orbit camera.

The first Training header selects STON graphics. Eight bytes immediately after the grid carry thresholds loaded by `0x437640`/`0x4310c0`; slot order is 0,2,1,3,4. For Training1 these become 0,7,8,9,10. `0x4ab490` builds the height-category lookup; `0x4aaf80` assigns a base category from the average of the cell's four corner heights. The preview uses that recovered base selection. `0x4aba30` and its material-transition helpers remain unported; boundaries are consequently abrupt and may differ from the original. Runtime edits/random variants are also pending.

The 63 x 63 samples produce 62 x 62 cells and a 3120 x 1794 image including margins. All 2,225,808 terrain pixel writes have unique destinations in this scene. The first Training scene exercises 17 shape codes. This helps validate the recovered seam geometry; it is not an original-runtime image comparison.

The ground is precomposed at build time into an indexed raster cache. `world-preview.cpp` expands the palette and presents a movable 640 x 480 viewport with SDL3 streaming textures. It is an environment inspection tool, not a live world simulation. Ground recomposition for runtime edits and integration with object/water rendering will follow. Arrow/WASD panning, Home reset, camera speed, initial centering and the diagnostic strip are temporary development controls, not claims about original player controls or user-designated modernizations.

Build and run from the project root, using the retained dependencies:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\native-prototype\build-world.ps1
& .\native-prototype\bin\tanktics-world.exe
```

The build script accepts `-Compiler` and `-SDLRoot` overrides. It produces `tanktics-world.exe` independently of `tanktics-menu.exe`, copies the generated `world-assets/training1.bin` beside the viewer and retains the existing DLL dependencies. Asset lookup is relative to the executable; no launch-directory assumption. Interactive errors go to `native-prototype/tanktics-world.log`. No extra console window; startup targets 1280 x 960 with display-fit sizing.

New validation: build passed without compiler warnings; 14 native camera/pitch/asset checks and 156 preview checks passed. The viewer's actual SDL render readback matched all 307,200 expected viewport RGB pixels. A hidden-window smoke test confirmed a 1280 x 960 client/render setup. The 130 terrain-prefix and 60 briefing/original-file checks passed again. Established Campaign/Credits, Sound Options, audio and asset suites passed: 81 menus, 34 Sound Options, 28 main-menu, 6 sound events, 115 audio, 20 audio integrity, 15 archive, 20 graphics and 46 menu-asset checks. All 10 historical main-menu captures matched, Sound Options matched 307,200 pixels, and Campaign/Credits matched 2,393,804 art pixels across eight layouts. No accepted menu source or menu binary was rebuilt or changed.

Run the new verification with `node native-prototype/test-world-preview.cjs`. Its expected image hash is a local preview regression baseline, not an original screenshot. Generated raster, screenshots, validation reports, raw REA records and analysis snapshots remain excluded. User acceptance and stable promotion occurred on 2026-10-16; this documentation-only acceptance did not rerun automated checks or change the application.

Next: original material-transition blending, original camera start from scenario setup, then water and static scene objects/models. Original draw ordering, complete object projection/shading, general terrain edits and in-world briefing scripting remain open. Original-runtime visual comparison is still needed before describing the scene as faithful in full.

Continuation evidence is retained locally in `native-prototype/world-research/terrain-preview-evidence.json`. Key IDs:

| Procedure | Evidence ID |
|---|---|
| Ground compositor `0x4bd500` | `ev_10fdb6278a2486e819a3d38a9de709d23b70b6061d6cd83ad682f6e6b4b0f837` |
| Material tile lookup `0x4bd3b0` | `ev_89b80eae23f1777d51a92eaaaa79ada2929326b6a122232468a506b031c99702` |
| Ground projection `0x4ab0c0` | `ev_e325348157c195e601cd6c24b6082200e822152df6616815168e2c316e46fe83` |
| High-resolution setup `0x4488f0` | `ev_43b9a51824615ac1175cf55a8633e4b5fd459c7cf8d7d135828fdec88d6f15c5` |
| World setup `0x447bf0` | `ev_fb47ed33570b06d36862e7e676a7bf9ce75814a56e7cb0ce99c6258941d3f4c1` |
| Tile loading `0x41db40` | `ev_35c28cff5957dbf9c559a0bd4d42909b1da260ddf2c9f9a7f2206a333e0d1e43` |
| Base materials `0x4aaf80` | `ev_c39bb284075c3bf9ffc386d2ada2079cd2a66559ecc20aaace00d1c9e0c5f2b3` |
| Material thresholds `0x437640` | `ev_27bb6e31a64746a33cf8eadfe3ae9e48689b042d30112893b46afe5ff9d0258e` |
| Terrain shapes `0x4a8620` | `ev_34f4e2d7081eaf21d6d055a6e8fad02a6f3e58a83a15a372b7fb5a62b086c9b4` |

## Evidence ledger

Full records remain local in `native-prototype/briefing-research/world-rendering-evidence.json` (267 cumulative records). Relevant REA IDs:

| Procedure | Evidence ID |
|---|---|
| Scene preparation `0x425ca0` | `ev_01649e4026c4522f58960a2e680277a9360d63f7feae6b0174e6dcb1b8f1793c` |
| Object geometry `0x46a600` | `ev_2c2baee2dd8f4e9af9407277d36b196bfe95e58e7b66f2791940d22074b540ee` |
| Water polygons `0x40a820` | `ev_5d38cc11f6f1b872a4268133d68987f17748f63ab8d6c44ee8bc581a9ec14d4a` |
| Queue drain `0x4051a0` | `ev_f094c858a5237cb27a4143a9b4ecc90d7852e3b4b930f6665805bbdd1d798a50` |
| Polygon clipping/dispatch `0x43d520` | `ev_bd81640192730968c3bb77a0c046997def71969d549f931a0dc6543c33834eeb` |
| Back-surface copy `0x4be860` | `ev_4b6f26d397e5c31e2ca35fdc9838311035fa281c8c1b536b6693ed8306fcee89` |
| Map loading `0x4310c0` | `ev_a73c658575b4b822e5ecb35cfc35a0b8e556df6c42cbfeb5c0325971af5bf4c7` |
| Player records `0x436a00` | `ev_5d3398605ef6211600ea59b8d2c539fedcc866109c36f198c3e9b078bff66ca4` |
| Map header `0x4368b0` | `ev_d806c96e87e071429739e28b0928e3d5ac710a1bf0ce9048e35e6a39092a2b87` |
| Raw grid read `0x436960` | `ev_a7250e85dd1ce2a5583b6c26dee9cb6ff21364fc1ac07e8339e3cbddfd0d61c8` |
| Grid conversion `0x4311d0` | `ev_c09e7952d063f17bafb09bfd4e151099779de5504922808b9511818fc4d0f683` |
| Slope derivation `0x4a8620` | `ev_3518d0a5ed03401c6769ad24c20649d27e5c066399533cf4ba2af7276940ab4b` |
