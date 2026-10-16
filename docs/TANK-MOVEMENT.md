# First Training tank activation and driving

2026-10-16. Working branch: `feature/tank-movement`. Accepted moving-part pickup is preserved by annotated `checkpoint/moving-part-pickup` (application `03f2352`, acceptance record `c818584`); `main`/`v0.3.9` remain recovery points. The user accepted the implemented driving features on2026-10-16; checkpoint/tank-movement preserves applicationc0ab36d/acceptance recordab52276.

Run from the project root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
& native-prototype/bin/tanktics-world.exe --tank-test
```

Assemble tracks, engine and radar using the existing right-click crane. Radar rotation shows activation. Left-click any visible part of the completed tank to select it (green ground ring), then left-click terrain to issue a destination (yellow cross). Clicking another destination replaces the order. Right-click still grabs/drops the top part, including during driving; removing radar cancels selection and the order. Bare tracks or incomplete assemblies cannot be selected as tanks.

`G` resets this isolated test and assembles the initial three-part Training tank. `R` resets everything; WASD/arrows pan; Home restores startup framing. Tutorial prerequisites are bypassed in `--tank-test`; default/`--training-test` retain the scheduler and control lock. Existing debug keyboard moves remain available. The first original switch is X3,Z49, four world cells ahead of the tank's source position X3,Z53. This test adds continuous movement through the existing switch and gate simulation, without adding a new button action.

## Recovered evidence

Pinned original executable SHA-256: `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`. Static Ghidra observations are not original-runtime verification. Local evidence/snapshot: `native-prototype/world-research/tank-movement-evidence.json` and `tank-movement-snapshot.json`; excluded from Git.

| Finding | Original procedure / evidence |
| --- | --- |
| Radar attachment assigns ownership; radar speed is0 when power minus load is negative,0x38 for0..3,0x177 for4+ | `48a0a0`, retained `ev_f14c64ce67a5e73791574ab4179e0c26a1694d2d585ca508a346fc751c94e498`; rotation `4429a0`, `ev_8978717f879de4e27718d579fc7a8aaeaa6c9a31d32b06c9b6395f3fd2b86117` |
| First assembly member must be kind0 for the track lookup | `48c500`, `ev_5a52b09a3337e7215612790d5da348f312b391bbc498ce35aeca1e327bd69d85` |
| Tracks load25 records of40 bytes from archive6:0; engines14 records of104 bytes from24:0; weapons80 records of24 bytes from7:0 | `41ec40`, `ev_2775f55da9eff5f685929cd14624be014bdd7c2761e0bd66232ffbfd255e3ec9`; `41ec20`, `ev_8b83c17184a421cb2373c2b1e2a0ae6b124fd52775d098670dca70b5e1f90445`; `41ec60`, `ev_9c527b3c8a7e9f11d2a93d6c9e57a548e02bea062a6cdcfa0c83cdb6a7739521`; archive mapping `4330b0`, `ev_edc8074c0a0aec41119e011ffacdbd02a5f9dea988974d411463e85ab380c688` |
| Full-throttle speed uses track speed, current surface coefficient and sqrt(2*engine power/(engine weight + weapon count +2)) | `4b23c0`, `ev_416867d53f329b43f4379e4b3afd080f81c7593256e86c7666a65ec4f4194a39`; counts `4b2570`, `ev_978919f0ef4c44986955fc251dc18926ff4b248f6b2f8e133a04616569660151`; weights `4b25d0`, `ev_14cfd24645c05f70026b7715b721e9edf8512a66d36388f89dc3892505f44311` |
| Steering wraps heading differences and clamps turn to30 degrees/update | `4b3580`, `ev_b088d4cce5bc408adefddb5ccbedc429d2255e3f3833ec9226f3e97b4ea92322` |
| Navigation computes a desired heading and distance-limited speed; path traversal feeds successive grid targets | `4b2320`, `ev_c9d2d751db9226e4450a59a387cb2daf011fc5e22c4c140272cab511bc85c9ac`; `4b22c0`, `ev_f2db06fac23125dc9fb143a2c658b7f130a3c87afb68f6c603232f12195c365f`; `4b1d70`, `ev_cdb9096b1a8861986d5fd30028a4d7c22e14151a051dbe4d35341ab02d297065`; `4b1e00`, `ev_aa4a98116c265d5192f071c20ba5d1877bf6bed36202daa65092cc8a746987d7` |
| Drive integration distinguishes track flags and derives acceleration/braking from capped force/mass | `4b3140`, `ev_b54673503fca3d16a7dfc366f51b5ce5b80b5f20bc3107fb361640ba3b71c611`; `4b31a0`, `ev_0f875ee15ed9eb7f2135ebf094d52e4ec3530261bcd582cad3b97ac58a8bfb52`; `4b3460`, `ev_a1984d1c4b7ceb52efb6eafd00d3c5e7b6e545a3e5941bbdccababfa6183a129`; `4b34c0`, `ev_fd120dcb1283f258d01c54519cdb4f4ab68ff09a1b4f7c6da5fa8b04d2596334` |
| Radar removal unregisters ownership, cancels orders and stops engine state | Retained `48aa20`, `ev_f8b63f112f6846e975da658e9ba441196f29a1991c2ff9c9b6aaa872425188a4`; `4b1020`, `ev_c544bca146020ae4f82da9e45ab018b0d6914e50945543759abd4f020f9b882d`; `4b1350`, `ev_6d820828997b94e5e00dd82327d0d5fc1bd75537ad7923d9014286aa68663564` |

Source extraction pins the existing archive SHA. The local1,114-byte `TNDV` cache retains original track records and engine-power/weapon-load bytes; commercial data is never committed. Only the first five track surface coefficients are interpreted. The remaining three words in each track record are preserved without assigning a meaning.

## Portable adapter and remaining work

Activation is derived each update from current Training composition: a track base, player0 radar, positive engine power and sufficient power for weapon load. Ownership, power/load and radar rates are recovered; this readiness predicate is a bounded reconstruction, not the complete original faction/entity state machine. Combat is not required to activate the initial unarmed tank.

Single-tank left-click controls, covered-pixel selection, green ring/yellow destination cross, terrain screen-ray search, A* grid search with swept clearance and route smoothing,0.125-unit waypoint tolerance, turn-in-place handling, blocked-order timeout and current treatment of tutorial control locks are temporary inspection adapters. They have not been approved as modernizations. Terrain targets must reproject within one pixel. Current heading influences route clearance; a narrow turn can stop with a blocked message rather than reproducing the original planner's recovery. The complete original route planner, asynchronous search, unit avoidance and retry policy remain unported.

Powered grounded motion shares the existing contact loop, slope alignment and scene collision data. It supplies a desired velocity each49ms update, bypassing passive loose-part drag and downhill forces for that powered contact. The0.125 speed-change cap is derived from the recovered force/mass cancellation, but exact fixed-point throttle, braking, traction, sideways drift, track-specific integration and contact ordering are not fully ported. Airborne assemblies retain ordinary falling physics and lose their route. Losing radar/readiness or changing composition cancels stale orders. Local radar yaw is rendered separately from the base heading and preserved when picked up; general engine/tread articulation remains unported.

This first slice drives on land. Submerged destinations are rejected; original water navigation, sinking/damage/amphibious behavior and all terrain mobility classes remain separate. Weapons, targeting/firing, autonomous AI, original selection UI, engine loops and original activation/selection SFX are not added here. Existing action SFX remain operational. Later tutorial lessons still need user verification.

## Validation

Native activation, movement, collision, original-map and input regressions are run through:

```powershell
node native-prototype/prepare-world-drive.cjs --self-test
& native-prototype/bin/tanktics-world.exe --self-test
& native-prototype/bin/tanktics-world.exe --drive-input-test
```

`--capture-drive FILE.bmp STAGE` records activation0, travel1 and arrival2 with the original first-switch route. Source-derived visual checks and native tests validate this reconstruction, not original runtime equivalence. Current run results are recorded in [PROGRESS.md](PROGRESS.md).

Tank audio follow-up: original ready, selection, terrain-order and radar-removal responses plus continuous movement engines are added on feature/tank-audio. This supersedes the earlier audio exclusions for those implemented actions; combat/other audio remains unfinished. See [tank sounds](TANK-AUDIO.md).
