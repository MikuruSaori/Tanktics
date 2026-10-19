# First Training tank activation and driving

## Source assembly lifecycle integration (2026-10-19)

The accepted snow-corner correction remains unchanged. Stone Age drive eligibility now uses a separate runtime activation view refreshed from current component groups, radar ownership and readiness; immutable source initialization stays in LoadedLevel.activation. Original tanks can lose their radar through the shared crane, invalidate stale orders, regain readiness on collision reattachment and accept a new destination. Newly constructed source tanks also register through this path rather than requiring an original preassembled-root entry. Source-era/state-aware assembly preserves each saved yaw while resetting relative heading. Both an original reassembled tank and a newly built original loose-parts tank reach normal destinations in source-scene regressions. Crane/mission scope and approximation limits are in CRANE-GRABBING.md; broader Stone Age acceptance is pending.


## Snow-corner precision follow-up (2026-10-19)

The user still encountered a corner snag after the first repair below. A new shared-engine regression reproduces it from(20.19,20.23), detouring around a forbidden rectangle X20..23/Z23..26 toward(23.17,28.27). The old smoothed route passes through the exact corner(23,23); the tank stops near(22.9712,22.9717), replans the same tangent corner and waits. Exact material traversal alone did not ensure that discrete4096-heading/fixed-point propulsion could execute a zero-clearance ideal segment.

Turn-safe detour checks now reserve a1/32-world-unit neighboring-sample terrain guard along the material traversal. This is a portable numerical clearance allowance, not recovered original physics or an enlarged traversable area. It applies to planner nodes, edges, smoothing and waypoint shortcuts. The existing checked forward/reverse connector can take a driveable boundary pose back to planning clearance. Actual movement still enforces the original material/water/bounds predicates with no exemption; heading-aligned direct passages retain ordinary checks. Tight detours and goals immediately beside forbidden terrain can be conservatively rejected. The user subsequently verified that this follow-up resolves the spotted snow-corner issue (2026-10-19). This scoped acceptance is preserved by `checkpoint/stoneage-snow-corner-accepted-20261019`; exact original routing/reverse behavior and broader Stone Age gameplay remain incomplete.

## Snow-boundary and corner recovery repair (2026-10-19)

User clarification identifies the reported obstacle as non-driveable snow. A deterministic shared-engine case reproduces the failure: an armed tank starts at(20.1,20), accepts a route toward(20.1,27), moves toZ23.803, blocks at update37 and remains there through800 updates while repeatedly accepting the same route. Its center remains on driveable material1. A forbidden sector2 in cell(20,23) occupies only the end of that cell for this X coordinate: the planner's quarter-unit samples skip it while short propulsion updates encounter it. This is a planner/runtime sampling inconsistency, not evidence of a defective original snow rule or collision response. The exact user's click path was not recorded; the regression reproduces its begin-move/graze/stop/retry pattern.

A separate elongated-assembly case accepts a detour whose turn is not clear in the new heading; the old driver clears the route after ten rejected turns without even calling the contact solver (zero contacts). Original-style steering alone is not responsible: the portable planner had not reserved the clearance that steering needed. Retained `4b3580/4b2320/4b22c0` findings were reused. No new executable scan or REA session was needed.

Shared corrections in `world-drive.h`:

- Material/water/bounds traversal visits every crossed1/32 material square, including short corner intervals and boundary points. Planning, smoothing, waypoint advancement and actual movement use the same test. Endpoint checks also use ContactPhysics's actual fixed-point conversion, which can otherwise change the selected sector.
- Eight-neighbor A* is retained. Search starts connect from the actual continuous pose to reachable nearby grid nodes rather than relying on one rounded start. Detours reserve an assembly-derived circular turning envelope with0.14 clearance for the0.125 waypoint tolerance; heading-aligned direct passages retain ordinary oriented clearance so straight narrow corridors still work.
- Waypoint tolerance cannot cut across a forbidden sector/obstacle. Runtime turns check intermediate headings and restore every member's own previous yaw on rejection. Recovered30-degree steering limit, speed/load coefficients and49ms driving cadence are preserved.
- Blocked translation, blocked rotation and lack of actual commanded progress share recovery. A near-wall pose can use a fully checked straight forward/reverse leg to reach turning space. This is actual propulsion through clear, driveable positions; no relocation, removed collider or impassable-terrain exemption is used.
- An unresolved order retains its destination and reports waiting/blocked, not arrival. An unchanged pose/collision/material/protection scene does not repeat the same search. Scene or protection changes can wake it, and a later user order remains usable. A brief contact lift suspends propulsion without discarding an intact assembly's destination. ContactPhysics's separation/impulse behavior is unchanged; a regression resolves real shallow contact and then drives from that resulting non-grid pose.

These are **portable reconstruction corrections**, not recovered original routing/retry behavior or newly classified modernizations. The circular detour envelope is conservative and can reject tight turns that an orientation-aware planner could solve. The existing sampled solid geometry and incomplete original terrain/drive/contact fidelity remain documented limitations; the repair does not introduce a new navigation engine. Original inefficient route choices, exact retry timing and reverse/avoidance behavior still require comparison. Crane integration was deferred because navigation debugging consumed this milestone. Alt+WASD and the zoom roadmap are unchanged.

## Stone Age shared land driving (2026-10-19)

Both original owner0 assemblies now use the existing `TankDrive` planner, steering, terrain projection and `ContactPhysics` integration. There is no second movement engine. `LevelSimulation` explicitly converts the inert TNCT v5 package into a bounded land-driving world only after source coverage, constructor flags and activation metadata are available. `TankDrive::eligible` consults the existing owner/control/readiness metadata; enemy assemblies remain unavailable for player orders.

`ContactPhysics::integrateGroup` limits advancement to eligible player groups that have received an accepted order. Unordered tanks, enemies and loose components retain accepted source poses and remain collision participants. This is a conservative partial-simulation policy, not original immobility. Anchored actors cannot receive secondary collision impulses. Ordered player tanks use normal terrain alignment and the shared land/water/material/boundary restrictions. The normal left-click path selects an assembly or projects a terrain destination; replacement orders reuse the existing planner. Camera focus, live depth sorting, component meshes and covered-pixel picking now follow runtime positions/headings through `LoadedLevel::syncComponents`; source records are unchanged.

Recovered common runtime template: `48c840` zeroes the entity then installs `0x40069c0f`, confirmed from instructions because overlapping AL/AH writes obscure the decompiler expression. Evidence `ev_75640fbc9ae81ce86ab7798f3094b383c0a1e4cb987430ec7a37e162171fb6e7`; instruction evidence is retained in `world-research/stoneage-template-instructions.json`. Combined with retained `485600`, `487b30`, `487b90`, `487d30`, `487e90` and `488090`, preparation now keeps constructor runtime words separately from saved member words. Loose parts retain the loader's saved-word policy. Attached children still use group integration, not independent physics.

Limits: this is operational **land movement in the existing development scene**, not a playable mission or accepted release. Sheep/crates/boulders/powerups, inactive tanks and loose parts are anchored; collection, push/resource dynamics, gate/switch/shield transitions, carrier and combat are not connected. The ten source records without visual/entity adapters now have contacts; six powerups, two gates and two panels can therefore obstruct movement before their visual adapters are added. No cosmetic animation or placement reconstruction was repeated. Exact cross-water mobility and complete original command/state machines remain unresolved. The existing shared interfaces temporarily retain an empty Training control host, whose VM is never stepped; no Training level objects/contact data are used. Crane needs a reviewed carrier/loose-part activation scope, source carrier/art and component interaction lifecycle before enabling pickup/drop. Zoom stays deferred to the shared renderer/HUD/input-transform milestone.

The earlier initialization and contact-preparation sections below are historical handoffs.

## Stone Age source initialization (2026-10-19)

The shared engine now represents source initialization separately from saved flags, visible components and movement readiness. `world-activation.h` holds player setup, per-part construction/parent state and assembly ownership/readiness. `LoadedLevel::initializeActivation` adapts existing source identities and groups without rebuilding or moving them. The shared `tankComposition` computes readiness for any owner; `tankStats` retains Training's player0 policy. Both original owner0 assemblies pass local order-eligibility checks. The eight owner1 assemblies register as AI-owned without executing AI. Stone Age simulation/movement is still disabled by incomplete scene contacts; readiness is not evidence of a running mission.

Recovered/verified static behavior:

- Root constructor `485ab0` allocates class2 with a cleared0x10e-byte private payload, zero engine power/load, owner0xff, no mesh and enabled root physics. It initializes command flags and calls normal behavior setup. New targeted Ghidra evidence: `ev_888120c3e3ce44dc44c1ad4133a794eeb68b991ca9ca28a6befc750f4f55bc34`, retained locally in `world-research/stoneage-root-constructor.json` and `stoneage-activation-snapshot.json`.
- `4301f0` constructs each member using only kind/subtype, attaches it via `4897e0`, then copies root saved flags into **private command flags at+0xb3**, adds0x40000000 and adds0x80000000 for owner control mode2. Member saved flags, state, transforms and orientation are not applied on this path. Evidence: `ev_05a373919669cbb67df5979712179fd3783b82f941dbbc7b20086ecf4ccb562e` and `ev_4bf19d45f7871bf6df6063121cd67851e3b1e75c4b75f89b5a9ce0d2662307ef`.
- Loose loader `42fe60` instead copies saved entity flags and private state. Common part allocation `487b30` starts private state bit8; constructors may add bit16 for era mismatch. Attachment parents members to the root and calls `484fa0(member,0)`; root owns integration. Original saved values remain intact in `LevelData` and `PartActivation`, even when not applied. Evidence: `ev_0772f65dd2c46ca6d463ecab47eb55c5b205032595b91b05319f56631e5fa9d8`, `ev_a9202fb3ac4d17a1536e6d5e131dbfc8ee3811b32db652ecc3e8e50ce674a0d6`, `ev_4f87dc59add84b408450fe60dd10a723e79428dbb22975decd000b1f98ae722b`.
- `48c500` validates the first member's **kind byte+0x3d==0**, not an unresolved activation flag. `48a0a0` registers radar ownership and sets dish speed from engine power minus weapon load, as documented below. The original serialized players are owner0/era0/control0 and owner1/era1/control2; a60-byte TNAP setup cache retains their original setup independently of artwork.

Implementation limits: member state bit16 is explicitly unknown (`stateKnownMask=0xef`) until the original era table is adapted; the known constructor state/lock bits are not copied from serialized members. This initialization layer does not emulate every entity-template flag, command-state transition, network control mode, carrier update or mission scheduler. Local order eligibility combines initialized registration, current owner/control, shared power/load/track/radar readiness and explicit global-control/carrier gates; it remains the existing bounded land-driving policy, not a claim of complete original input eligibility. The v4 contact header's zero unverified-activation count denotes established **loader lifecycle initialization**, not permission to run the simulation or proof of all original physics flags.

Movement prerequisites fixed in the shared bridge: original stack offsets are retained for terrain alignment, and collision boxes include source yaw. Training's source yaw is zero; Stone Age roots need their serialized heading. The existing driver/pathfinder was not duplicated. Remaining work is scene coverage (see WORLD-CONTACT-PHYSICS.md), installing runtime physics flags at the simulation boundary, dynamic component rendering/order updates and ordinary input integration. Crane depends on that shared runtime boundary. No new temporary controls or manual review are needed for this initialization milestone.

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

Single-tank left-click controls, covered-pixel selection, green ring/yellow destination cross, terrain screen-ray search, A* grid search with swept clearance and route smoothing,0.125-unit waypoint tolerance, turn-in-place handling, blocked-order timeout and current treatment of tutorial control locks are temporary inspection adapters. They have not been approved as modernizations. Terrain targets must reproject within one pixel. The later navigation repair above supersedes the original fixed-heading clearance and discarded-route timeout; exact original routing remains unported. The complete original route planner, asynchronous search, unit avoidance and retry policy remain unported.

Powered grounded motion shares the existing contact loop, slope alignment and scene collision data. It supplies a desired velocity each49ms update, bypassing passive loose-part drag and downhill forces for that powered contact. The0.125 speed-change cap is derived from the recovered force/mass cancellation, but exact fixed-point throttle, braking, traction, sideways drift, track-specific integration and contact ordering are not fully ported. Airborne assemblies retain ordinary falling physics; an intact assembly now retains its destination and resumes propulsion after landing. Losing radar/readiness or changing composition cancels stale orders. Local radar yaw is rendered separately from the base heading and preserved when picked up; general engine/tread articulation remains unported.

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
