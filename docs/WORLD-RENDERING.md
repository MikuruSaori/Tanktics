# World rendering investigation

2026-10-15. Research branch: `research/world-rendering`, continuing the briefing research. Accepted application recovery point: `v0.2.0`. This pass adds a terrain decoder and a rendering decision; it does not add a playable world or change the menu build.

## What the shipped program establishes

Target: local `game/tanktics.exe`, SHA-256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`. Archive: local `game/data/tankdata.bin`, SHA-256 `65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f`. Findings below are static REA/Ghidra observations, not original runtime captures.

The game has a custom software polygon renderer. Previously recovered texture-sampling instructions at `0x45fb00` use 256-byte texture rows and indexed texels; the palette conversion is documented in [graphics findings](../graphics-format-findings.md). Current tracing connects the scenario frame path to polygon dispatch and DirectDraw presentation:

- `0x447070` -> `0x4473f0` -> `0x4471d0` performs scene preparation, including `0x425ca0` -> `0x46a600` and `0x46abf0`.
- `0x46a600` iterates scene objects, applies visibility/flag decisions, and queues geometry through `0x402000`. It also invokes `0x40a820`, whose observed water polygon construction writes three- and four-vertex records with texture coordinates and projected screen positions. This function alone is not proof of the complete terrain projection path.
- `0x46abf0` drains multiple queues through `0x4051a0`. Queue entries route to `0x43d520` or `0x43d870`; the former tests screen bounds and dispatches through polygon-function tables, while the latter selects specialized raster routines. Recovered signatures omit register arguments in some calls; pseudocode must not be treated as compilable source.
- `0x4be860` locks the display back surface through `0x45c5f0`, copies pixels through `0x42ac50` or `0x42abf0`, and unlocks through `0x45c6b0`. Unlock failure explicitly reports a DirectDraw error. The copy loops have 640-byte destination row stride and 736-byte source stride, copying 624 or 464 bytes per row for 464 rows. These are observed copy dimensions, not a claim that every world viewport uses the same size.

Conclusion: replacing legacy display plumbing does not require replacing the original scene representation or immediately adopting a new 3D engine. A faithful portable software implementation is feasible in principle; performance and fidelity remain to be measured.

## Recovered terrain prefix

The scenario-loading chain `0x431770` -> `0x4312d0` -> `0x430e20` selects `0x4310c0` for version 14. The earlier scenario header loader reads 15 bytes (`0x430c60` -> `0x436770`). Header byte 13 counts player records and byte 14 selects the format. Version-14 player records consume 44 bytes each (`0x436a00`). All 40 local levels use version 14 and two player records.

At relative offset `15 + playerCount * 44`, `0x4368b0` reads a four-byte map header: two dimension bytes, the format byte, and an as-yet unnamed fourth byte. `0x436960` reads the product of those dimensions as raw terrain bytes for version 14. Do not reinterpret the remaining level bytes as terrain; water, entities and triggers follow.

`0x4311d0` consumes one byte per grid entry. It preserves the low six bits in a runtime cell, sign-extends that six-bit value, and stores its absolute magnitude in another field. Runtime addressing uses an outer stride of 128 cells and 16 bytes per cell. `0x4a8620` then compares neighboring cell heights and derives terrain-shape codes; its extensive case table is not ported yet. World-axis orientation, height units and the relationship between signed storage and rendered surfaces remain unresolved.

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

Unresolved: terrain template geometry and materials; camera/projection scale; draw/depth order; palette shading; water integration; model/animation decoding; runtime visual reference; briefing scripting. No 3D environment has been implemented or launched in this pass.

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
