# Training water rendering

## Initial pool state selection (2026-10-22)

Saved water groups contain alternate states.445c00 installs each group's first record as its current head and links later records for state changes;445040 returns that head.444f50 generates polygons for active heads, and40a820 follows their sibling links.4462b0 initializes contact from the first active record. Every initial head in the40 shipped maps has previous=-1. Selecting these heads makes the portable polygon counts match each map's independent serialized count exactly; drawing all saved records was incorrect.

Stone Age has10 active pools and16 saved states. Its initial render uses1510 polygons rather than2224:372 ordinary water,257 acid,97 material4 and784 material5. Drawing the three nested ordinary-water states together produced the reported shifted strips at curves. A retained before/after crop of the top-left pool changes42785 pixels and removes those strips. Contact now uses the same initial heads, preserving the correct surface height throughout each pool. All saved source records/focus points remain available as provenance; runtime lowering/alternate-state activation is not implemented by this correction.

TNWL v2 marks active-state rendering; TNCT v6 retains the prior binary layout with corrected startup liquid contacts. Builds refresh older caches independently of terrain/meshes. Training has one state per group and its artwork/contact bytes remain unchanged. The expanded water test checks all40 original polygon counts and retains18 Training SDL comparisons. Raw evidence remains excluded in world-research/water-initial-state-rules.json. This is recovered startup behavior, not an invented shoreline blend or new original-runtime observation.

## Acid composition recovery (2026-10-22)

The shared renderer now supports the original acid material3 as well as opaque water.40bb50 initializes water and calls40be50, which sets the special-render default only for type3.40bb00 applies that default through40a4d0: acid uses flags200a (textured blend), while the other currently represented materials use42 (opaque texture).43d520 selects blend slot1, backed by original archive17:0; inner loop4620e7-4620f3 indexes source texture in the high byte and existing framebuffer ground in the low byte. This explains why rendering grayscale atlas10:3 directly produced the wrong appearance. Source0 also passes through the table; it is not transparent.

TNWW version2 appends the complete65536-byte blend table to acid data, while type1/4/5 and the accepted Training cache retain version1. Preparation reads original resources without recoloring them. The existing build refreshes stale acid data independently of terrain, meshes and contacts. The reference indexed renderer and native framebuffer renderer implement the same source-first composition. Native source tests exercise the three actual atlas shades, original known blend probes, uncovered ground/pitch padding, opaque material preservation and malformed cache rejection. Actual-pool reference renders show a brown/gold interior and green rim. This is static-source reconstruction with automated checks and a visual inspection of reconstructed output; no new original-runtime comparison is claimed.

The native framebuffer reconstructs palette indices from RGB, as existing scenery blending does. Duplicate RGB palette entries can therefore alias; exact indexed-framebuffer equivalence and original scanline rounding remain unverified. Acid damage particles/possible white part feedback and the separately reported water-edge texture seam are still unresolved. Earlier notes below describe the original Training-only milestone and its historical limits. Retained evidence: excluded world-research/liquid-presentation-rules.json.

Accepted milestone: `v0.3.3` on `main`, application source `8e049f2`, developed from `v0.3.2`. This restores the first Training map's water using original scenario records, texture and animation configuration. The user accepted the corrected water preview. Static objects, gameplay and the briefing tour are outside this change.

## Recovered path

REA/Ghidra analysis of the pinned owned executable establishes the following:

- `0x4457f0` loads Water.c state after the terrain grid and eight terrain thresholds. Version-14 readers `0x436490`, `0x436540` and `0x4365f0` consume a 36-byte header, 16-byte region headers and four-byte coordinate pairs. A zero-outline-count header ends each group. The read-only parser validates all 40 levels: 766 region records, 31,006 shoreline samples and 74,039 interior samples. This does not establish general rendering support for those levels.
- `0x445440` marks quads adjacent to interior water samples; `0x445550` applies directed shoreline rules using `0x445730`. `0x4450b0` produces full diamonds, clipped triangles and shoreline wave-pinning flags. The Training map yields 275 polygons, independently matching its serialized polygon count: 48, 60 and 167 for its three regions. Other levels can have linked/nested regions, different water types and runtime edits; the renderer is intentionally restricted to this Training scene.
- `0x40a820` creates the projected vertices and UVs. The high-resolution diamond spans 48 x 24 pixels, with six screen pixels per terrain height unit. The Training water elevations are 5, 6 and 6. UVs use 16px parity offsets, 32px animation-band spacing. The separate 14-step counter belongs to rotated UVs, not the ordinary Training path. Bank vertices retain their recovered pinning flags.
- `0x4333c0` selects water resources from archive group 10 as `era * 7 + type`. First Training uses Stoneage type 1, resource `10:1`, containing 16,384 indexed pixels. `0x40a360` packs those into 256-byte texture rows. `0x470710` reads twelve profiles from `22:0`; `0x40beb0`, `0x40a130` and `0x40b6e0` establish initialization, the texture-band sequence and wave decay. Initial waves settle; texture animation continues.

The ground raster SHA256 remains `1dd481c6f4f291e0288144bef96ff13f62f85a4a9dcebef5e85cf0b331156630`; its heights, palette, blending and startup-camera metadata are unchanged. Water geometry, animation profiles and original texture are generated into the separate excluded `training1-water.bin` cache. The native viewer draws animated water over ground through the existing SDL streaming framebuffer. The accepted menu executable/source are unchanged.

## Portable implementation and limits

The native C++ implementation uses a CPU affine triangle rasterizer with nearest indexed texture sampling and a top-left edge convention. The reference Node renderer validates fixed states against real SDL readback. This establishes consistency between the portable implementations and recovered input/geometry rules; it is not an original-game screenshot comparison.

Exact x86 scanline rounding, original fixed-point sine-table values, x87 rounding and runtime update timing have not been matched. Wave evaluation uses a 4096-angle quantized sine approximation; interactive updates use a temporary 33ms preview clock. Full original depth ordering with entities, reflections, other water types, nested regions, water edits and scripted disturbances remain unfinished. None of these approximations are user-designated modernizations.

## Build and inspect

From the repository root, using existing dependencies and the owned archive/executable:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
node native-prototype/test-world-water.cjs
node native-prototype/test-world-preview.cjs
& ./native-prototype/bin/tanktics-world.exe --water-test
```

The water test opens over the first pond. N cycles through the second pond, long channel and first pond. WASD/arrows pan; Home restores accepted setup framing; Esc exits. These are development inspection controls. A normal launch retains the accepted starting camera. Fixed captures use `--capture-water FILE.bmp REGION TICK`, with zero-based region 0 through 2.

Validation after the user-reported looping artifact: 113 water checks and 12 native water checks passed. Eighteen captures cover all three regions at ticks 0, 7, 11, 23, 35 and 200, matching all 5,529,600 rendered pixels and checking for black holes in water samples. A 168-tick sweep checks the complete UV footprint for both axis parities against unused black texels. This new check failed on the former implementation at tick 5 before the correction. Parser tests include truncated records, invalid counts/version/elevation/coordinates; native cache tests cover invalid length/version/count/focus/polygon/profile values and streaming pitch padding. Pinned shoreline vertices remain fixed. Existing 20 native preview checks, 156 preview checks, 21 camera checks, 38 blending checks, 130 terrain-prefix checks and 60 briefing/integrity checks also pass. Established menu, Campaign/Credits, Sound Options, audio and asset integrity regressions pass. No proprietary assets are committed.

## Loop artifact correction

The user confirmed good bank alignment and animation but reported repeating square/rectangle transparency-like patches. Re-reading retained `0x40a820` evidence showed the portable implementation incorrectly added the rotation counter to ordinary UVs. This sampled unused black atlas texels during untested animation states. Removed only that extra shift from native and reference paths. Bank geometry, wave state, texture data, camera and ground are unchanged. The initial nine-frame checks missed these states; expanded cycle/coverage tests now exercise them. The user retested the correction and accepted it. No additional code changes or automated test runs during acceptance.

## Retained evidence

Raw records and a reusable snapshot stay excluded under `native-prototype/world-research/water-rendering-evidence.json` and `water-rendering-snapshot.json`. Selected Evidence IDs:

| Finding | Evidence |
|---|---|
| Polygon producer `0x40a820` | `ev_5d38cc11f6f1b872a4268133d68987f17748f63ab8d6c44ee8bc581a9ec14d4a` |
| Shoreline rules `0x445550` | `ev_773e01389ee16bee5c28c3846231189600cd5b05d22f6ebd8e46336fa16fb4b0` |
| Polygon records `0x4450b0` | `ev_03dbdf51604e29e9c6bb6fc332b5a4158176d3c3d034476d4e08abc0bb6ac678` |
| Texture selection `0x4333c0` | `ev_4613ff1c8127984e6eb3dc3c92c0dc9b465d83ffeba43dbcf3ff723553431e10` |
| Texture packing `0x40a360` | `ev_818be6d790b348af354b69ff45665322f99c5724d217a53a4c8b5c2a2573853a` |
| Animation updates `0x40b6e0` | `ev_6b35a69c5c6810adf7304260a2100ad8019cc17ef7a789020e4a8362a2b59696` |
| Wave evaluation `0x40b820` | `ev_eaf72223e09e2a95d7652b5e1a729eb5e76c668cd2d393ae2bee6e10769e68a6` |
