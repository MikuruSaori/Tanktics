# Static scene objects and models

Initial research pass, 2026-10-16, on `research/static-scene-models`. Accepted water remains preserved by annotated tag `v0.3.3`; the viewer and menu are unchanged. This pass establishes model-bank structure and the start of scenario object serialization. Static scenery identification and rendering remain unfinished.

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
