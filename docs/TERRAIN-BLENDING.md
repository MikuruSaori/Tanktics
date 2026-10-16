# Original terrain transition reconstruction

2026-10-16. Implemented on `feature/terrain-blending`, successfully tested and accepted by the user, and promoted to `main` as milestone `v0.3.1`. The preceding `v0.3.0` remains a recovery point. User clarified that terrain blending should come before the original starting camera. This change restores the original type of terrain transition using recovered rules and artwork. It is not a newly designed smoothing filter or a user-designated modernization.

## Recovered behavior

Target remains local `game/tanktics.exe`, SHA-256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`, with the same hash-pinned archive as [world-rendering findings](WORLD-RENDERING.md). REA/Ghidra static analysis supplies the rules below; original runtime output has not been captured for comparison.

The ground compositor chooses an original packed raster fragment separately for each of a cell's four quadrants. A material byte holds the category in bits 2 and above, with a variant in its low two bits. Two further bytes pack four edge selectors. Initially the four material bytes match. Edge selectors start at 2 for ordinary materials, or 5 for category 4. `0x4bd3b0` maps the category/edge combination to one of 13 era-specific TILE bodies; a high-resolution variant advances 5,184 bytes within that body.

`0x4aba30` scans interior cells with the inner axis as the outside loop. At each cell it processes two oriented edges in order. The first compares its quadrant 0 with the previous outer cell's quadrant 2; the second compares the previous inner cell's quadrant 3 with its quadrant 1. Changes are written into neighboring cells immediately, so subsequent decisions use updated material and edge state.

`0x4ad630` admits adjoining material categories, including the special 0/5 pair. Four neighborhood selectors (`0x4acf80`, `0x4ad100`, `0x4ad290`, `0x4ad410`) inspect six surrounding quadrant values for each end of the edge. `0x4ad580` finds a unique continuation; ambiguous branches or disallowed intermediate matches are rejected. The two orientations use different rotations and nibble orderings, which the reconstruction retains.

The decision tables at `0x4ac440` and `0x4ac8c0` inspect the two continuation directions and whether their edge selectors are straight (2 or 5). They can adjust the current edge, a neighboring edge, and material variants at corners. Their small helpers select opposing curved joins and modify packed nibbles with original byte wraparound. The commit routines (`0x4abd80`, `0x4abea0`, `0x4ac0e0`, `0x4ac200`) apply only flagged changes and only the permitted successor directions. A failed decision does not apply partial state.

Some ambiguous configurations use `0x4a8220(2)` and the generator at `0x4a8200`: 32-bit state multiplies by `0x41c64e6b`, adds `0x3039`, takes bits 16..30 and reduces modulo 2. The preview supplies a deterministic seed of zero; original scenario RNG state is not reconstructed. **The first Training map makes zero such random calls**, so its output does not depend on this temporary seed choice. Tests confirm the material state is identical with seeds 0, 1 and `0xffffffff`.

## Implementation and scope

`native-prototype/terrain-materials.cjs` owns the reconstructed material pass and tile selection. `prepare-world.cjs` runs it before composing the same ground shapes, and uses each quadrant's selected TILE body/variant. Disabling the pass with the programmatic `prepare({blend:false,write:false})` option reproduces the accepted v0.3.0 raster exactly. This is a diagnostic API, not a new in-game option.

All game art is still read from the owner's excluded archive at build time. The implementation introduces no generated textures, interpolated colors, executable payloads or commercial assets into Git. The viewer keeps the existing native window, camera controls and projection. Its development strip now lists water and objects as pending. No gameplay/menu/slider behavior changes.

On first Training, all 384 eligible edge operations succeed. Material variant bytes change in 180 quadrants; edge selectors also change where required. Exactly 25,001 raster indices differ from the preceding terrain preview, out of 2,225,808 covered terrain pixels. Heights, slope codes, palette, coverage and write count remain identical. The new index-raster SHA-256 is `1dd481c6f4f291e0288144bef96ff13f62f85a4a9dcebef5e85cf0b331156630`; the disabled-pass hash remains `4124c8c4ef733842e0a0e47ea2485e012a12f1d9ef3e4165f68a9d7a126fda65`. These are reconstruction regression baselines, not hashes of an original-game screenshot.

The implementation includes both orientation policies, but validation is bounded to the first Training scene plus synthetic rule checks. Other missions, live terrain edits, initial scenario RNG state and original-runtime visual parity remain unverified. Original starting camera, water and scene objects remain separate unfinished work. The user successfully tested this blending update on 2026-10-16. Acceptance and promotion add documentation only; application source remains `8ad66ec`, with no new automated test run or code changes. Milestone `v0.3.0` remains unchanged.

## Validation

Run from the project root:

```powershell
node native-prototype/test-terrain-materials.cjs
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\native-prototype\build-world.ps1
node native-prototype/test-world-preview.cjs
```

38 material checks pass: uniform surfaces remain unchanged; invalid/ambiguous continuations are rejected; BigInt arithmetic verifies the RNG's 32-bit wraparound; disabling blending restores v0.3.0 exactly; terrain geometry/palette/coverage remain unchanged; all 15,376 quadrant selections stay within their original TILE payloads; every changed pixel lies in a quadrant whose transition state changed; seed changes leave this scene identical. The native build and 14 native checks pass. All 156 preview checks pass, including an actual SDL readback match for all 307,200 viewport pixels and a 1280 x 960 hidden-window smoke test. The 130 terrain-prefix and 60 briefing/original-file checks also pass. Established menu/audio/asset suites passed again; counts and visual comparisons are recorded in `docs/PROGRESS.md`.

Generated reports and screenshots stay under excluded `native-prototype/world-assets/`; complete REA records stay in `native-prototype/world-research/terrain-blending-evidence.json` (352 cumulative records).

## Selected evidence

| Procedure | REA evidence ID |
|---|---|
| Transition scan `0x4aba30` | `ev_5585bc5dc9c23a812d441be3a79a101f0209d6602e25555583949f82116d4211` |
| Pair eligibility `0x4ad630` | `ev_b1f637334febf4f2fa332cff2210d7a5095539d169567973b6f9b05d40adea3a` |
| Unique continuation `0x4ad580` | `ev_054865fa24e3d682526b67f08b4fa007e853ada2c4bafecaeac566e9270821ef` |
| First orientation `0x4ac440` | `ev_067c66fcd82575e4049fdafb6de9242d680731c4f440d7d0c2b43db1eb5bdcba` |
| Second orientation `0x4ac8c0` | `ev_e660a84de14df44ce899b92d96c29ee9cef93820be12e1ef60949d2243d946b0` |
| First commit `0x4abd80` | `ev_4e20071e39cc5246573f37eacef44191aa446863f0af75a43f43a8df96ea01b2` |
| Second commit `0x4ac0e0` | `ev_a65e86b047ac4960912db2c84bb7d9ffc969f6d5e8304c751fc9b66d167482e5` |
| RNG step `0x4a8200` | `ev_aab9b5d6e830884aff0c1ee74d0c07fcb822d5b50ba49b874b6c353d9fdfb45c` |
