# Training tank components

2026-10-19: shared Components storage now also supports the source-loaded Stone Age lifecycle. Original era bindings from ERAINFO, saved loose-part state, constructor-member state, runtime supported-target policy and source-yaw-relative attachment feed the same collision/drop assembly path. New and modified tanks refresh radar ownership/readiness without rebuilding their serialized source records. Source-level checks build an original loose-parts tank through pickup/drop and then drive it. See CRANE-GRABBING.md and PROGRESS.md for current scope/results; the initial Training-only milestone below is historical.


Accepted on 2026-10-16 as `v0.3.8`, application source `f9e883e`, including the radar correction and demo assembly. This reconstructs seven loose assets in the first Training map with temporary movement/rotation/stack inspection; playable tanks and the crane remain unported. The subsequent switch/gate working slice is documented in [switch/gate findings](SWITCH-GATE-INTERACTION.md).

## Recovered source data

The first serialized object group of `L:24` has seven 36-byte records. Loader `0x42fe60` dispatches kinds 0/1/2/3 to constructors `0x487b90`, `0x487d30`, `0x487e90`, `0x488090`. These are independent blocks, not scenery or preassembled tanks. Flags are at +0, state at +4, signed 16.16 XYZ at +8, orientation at +20 and kind/subtype at +32/+33. All seven use order2, zero Euler rotation and state0.

| Record | Kind/subtype | Grid X,Z | Source Y (16.16 integer) | Model |
|---|---|---|---|---|
| 0 | Tracks 0/0 | 3,53 | 114140 | 0 |
| 1 | Engine 1/0 | 13,59 | 103900 | 8 |
| 2 | Radar 3/0 | 7,49 | 116188 | 60 |
| 3 | Tracks 0/1 | 9,27 | 114140 | 2 |
| 4 | Tracks 0/2 | 35,31 | 91220 | 4 |
| 5 | Weapon 2/4 | 51,47 | 106716 | 37 |
| 6 | Tracks 0/3 | 57,5 | 117724 | 6 |

Model dispatcher `0x4801a0` calls `0x480460/480480/4804a0` for kinds0/1/2. Their 16-bit executable tables are at `0x687000/687038/687070`, with 25/14/80 entries; 0xffff means unassigned. Radar `0x480500` maps player era to models60/199/337/475/566; Training player0 is Stoneage. These seven models reside in bank `12:1`; texture page relocation is +21 in group11. The inspector pins the owned executable SHA and the existing archive inspector validates the archive.

Visual bounds are signed model shorts times256 in world fixed point (`0x476240`). Collision bounds clamp X/Z to +/-55705 (`0x486f70`); weapon bounds additionally scale Y by0.75. Consequently weapon37's visual minimum Y=-96 shorts differs from collision minimum=-72. Its slight ground penetration is preserved rather than changing the saved position. Every saved source Y plus collision minimum equals the recovered integer-coordinate terrain height. `0x4ae290` selects sector3 at integer X/Z; `0x4ab1f0` samples the eight height tables at `0x68c018 + i*512`. The integer-grid helper covers all47 terrain codes; continuous sampling is not implemented.

## Pickup, release and assembly research

Shared entity allocator `0x487b30` creates type0 blocks with a 64-byte private payload, including kind at +0x3d, subtype at +0xe and state at +0x3e. Player crane setup `0x477000` creates flying body (`0x488b40`), claw (`0x488250`) and carrier wrapper (`0x489550`). Pickup contact `0x48ac80` requires a pickup-enabled claw (mode1), valid empty carrier and neutral/same faction candidate. `0x48ad10` attaches through `0x4833b0`, computes relative transforms, transfers mass/velocity and aligns carried visual top with carrier visual bottom. This is recovered behavior, not currently interactive crane code.

Claw toggle `0x477750` changes open/closed mode and calls `0x48b060` when releasing a carried item. That delegates to `0x48b0a0`: carrier mass/bounds are restored, world transform is recovered, release Y is offset by -0x4000, parent linkage is detached through `0x483670`, carried slot becomes 0xffff, physics is enabled through `0x484fa0`, and velocity/transform state is restored. Full input, contact integration and falling remain unported; no claim of original runtime equivalence is made.

Stack collision `0x49cc60` uses `0x49cef0` to determine the upper/lower object. A new assembly accepts tracks below engine, or engine below weapon. Appending rejects tracks, engine above weapon, locked state bit1, incompatible eras, and stacks already containing radar. Era5 is the compatibility wildcard. Attachment `0x4897e0` has a ten-part ceiling, centers X/Z, resets relative rotation and offsets the new part by the previous visual maximum Y minus its own visual minimum Y. `0x48a180` updates mesh parenting; `0x49c2e0` updates compound collision. Successful assembly plays sample4:0x1b. The research helper recovers type/era/state/order constraints; the native preview only handles these seven unlocked Stoneage records and uses explicit same-grid-cell stacking in place of original collision contact detection.

Radar sets player ownership via `0x48a0a0`. Radar update `0x4429a0` advances yaw by stored speed, initially zero while loose. Powered assembly sets speed0 when engine slack is negative, 0x38 for slack0..3, or0x177 for slack>=4 per update. Engine callback `0x441340` and weapon callback `0x441ae0` depend on assembled tank state. Weapon subtype4 also calls particle path `0x442870` while loose. Engine power, aiming/firing, radar motion, smoke/particles, collision, audio and driving are not implemented by this inspection build.

## Test viewer

From the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
node native-prototype/test-world-components.cjs
& native-prototype/bin/tanktics-world.exe --components-test
```

The launch focuses the first track assembly. T cycles all seven pieces and the overlay identifies the selected piece and grid position. Shift+Left/Right changes world X; Shift+Up/Down changes world Z by one cell. Q/E rotates the selected piece or assembly through16 sampled poses. Move a compatible loose piece onto a target's grid cell and press F to stack. R restores all source poses. G resets the scene and builds a tracks/engine/weapon/radar example at the first track position, then focuses it. WASD/unmodified arrows pan; I/B/N inspect props/trees/water, Home restores accepted setup framing and Esc exits.

These are temporary research controls, not recovered original controls or an intentional modernization. Assembly moves as a group; this is not powered tank driving. The ground helper anchors moved pieces at integer positions; baked cutout translation/16 sampled yaw angles replace continuous transforms. Mesh lighting/shadows, rasterization and depth ordering retain the previously documented idle renderer approximations. There is no general terrain/asset collision, picking crane or gameplay scripting.

`--capture-components FILE.bmp ID DX DZ TURN TICK` captures a source/moved/turned piece (ID0..6, TURN0..15, water TICK0..10000). `--capture-assembly FILE.bmp TICK` builds a deterministic tracks0+engine1+weapon5+radar2 fixture. These modes include all accepted scenery/idle assets. Older capture modes retain their accepted baselines, intentionally excluding tank components. Local `TNPC` v1 cache contains bounded metadata, integer ground heights and a nested covered scenery cache. Generated cache, meshes, screenshots and REA evidence/snapshot remain excluded from Git.

Validation compares native capture pixels with the source-derived portable reference, not an original-game frame. Native self-tests cover movement/reset/turn wrap, valid/invalid stacking, group offsets and malformed caches. The component runner covers all seven source/moved/quarter-turn views, a full16-pose track turn and the four-piece stack. Next work is user comparison of these assets and recovery/integration of crane movement, pickup/release and falling/contact physics before gate-trigger gameplay.

## Radar color correction (2026-10-16)

User verified the other six pieces but reported white on the radar where the original is black. The archive stores a leading prefix of four flat color102 faces on model60; these are runtime recolor markers. `0x46f1f0` counts only consecutive leading color102 faces with texturing bit2 clear. Render traversal `0x46a600` calls `0x46ac30`, which replaces this prefix with the instance color byte at +0x31. Radar constructor `0x488090` explicitly calls `0x46ac60(instance,0)`, setting that byte to black. Preparation now clones/recolors precisely this prefix before rasterizing all16 radar poses; shared source geometry, textured faces and all other components remain unchanged. This corrects missing recovered instance recoloring, not transparency or a lighting approximation. General original lighting remains unported. REA evidence/snapshot are retained locally as `radar-recolor-evidence.json` / `radar-recolor-snapshot.json`.

G is a temporary reset-and-assemble demonstration, using the same tested stack operation as F and `--capture-assembly`. It is not original game input. Manual stacking still requires matching grid positions and valid type/order. The demo addresses inspection usability without claiming recovered crane interaction.

## Crane grabbing working slice

The `feature/crane-grabbing` branch now adds original-mesh claw rendering and mouse pickup/carry/drop for these seven parts, including top-only dismantling and drop assembly. The earlier inspection-only limitations above describe the accepted v0.3.8 milestone. See [crane controls, evidence and current limits](CRANE-GRABBING.md). Full original crane motion/physics and articulated animation remain unported.

## Runtime components and resource bodies (2026-10-19)

Shared storage now records original entity type separately from tank component kind. Original type0 components retain kind0..3; supported type9 boulders/sheep have no tank kind and cannot be stacked on either side of an assembly. Resource registration extends existing mesh/contact/order storage without resetting other actors; source grouping and the original72 component bindings are not rewritten. Resources are registered only at actual magnet selection, preserving accepted initial scene placements. The normal source query covers14 boulders and15 sheep; unrelated crate/powerup/resource classes remain unsupported.

Recovered4429d0 ticks component lock bit1's countdown:1..254 decrement, zero after decrement clears only the lock, and0/255 do not expire.477980 clears a selected free component's lock/countdown, but detaching a tank top starts12 ticks and sets seeking state8. Generic resource state is excluded from this component-private interpretation. Existing Training pointer controls remain unchanged. The600-step era-mismatch path is now identified as conditional destruction/blinking, not a harmless lock timer; it remains deferred until constructor ownership and complete removal behavior are supported. The next section corrects the earlier grounded-attraction interpretation.

## Airborne component attraction and candidate state (2026-10-19)

The continuation's earlier "grounded self-attraction" interpretation was incorrect:484fa0 sets entity18e bit1 for free/airborne physics,49a3c0 applies gravity in that mode, and49af40 selects its free-body branch.4429d0 requires that bit, no parent, no seeking state8 and an inactive/zero-countdown lock before calling442b50. The tick expiring a nonzero lock does not also attract. This is separate from resting alignment or ownership-based activation.

Shared Components now exposes a mutation-free442dd0 compatibility query. Independent engine seeks tracks; independent weapon seeks engine; radar requires a wrapper with an engine/weapon at its top. Wrapper engine seeks engine, and wrapper weapon/radar seek engine or weapon. The top member's era must match exactly; the contact assembly era5 wildcard does not widen attraction. Actual attachment still uses the existing contact checks, ownership/support policy, locks, radar ceiling and ten-member limit.

The source entity clock assigns the recovered half-delta velocity to eligible airborne parts, then shared ContactPhysics resolves terrain, objects and eventual assembly. Original477750/477800 clears seeking bit8 when the candidate is forgotten; cancellation and physical release now preserve the other component state while restoring this eligibility. Source parts are not snapped together from a distance. Original contact attachment still centers and parents compatible pieces when actual contact occurs. Legacy Training does not enable the newly recovered source entity phase. See CRANE-GRABBING.md for evidence, distance rules and portable solver limits.

## Shared source health and damaged-member lifecycle (2026-10-19)

TankPiece now carries runtime health metadata separately from immutable source identity/state. Source simulation initializes it from original model health/armor; resource registration uses the same shared data. Logical death queues a component for deferred removal, updates the current wrapper and clears movement eligibility when essential parts are lost. Surviving pieces keep health and world transforms; invalid wrappers dissolve under the recovered tracks/engine or engine/weapon adjacency rule. Reassembly continues to use existing Components/Crane contacts; no repair-to-full-health or artificial assembly shortcut is introduced. Temporary state2 arithmetic is supported, but complete constructor/expiry and regeneration behavior remain pending. See CRANE-GRABBING.md for evidence and original-versus-portable cleanup limits.


Root/child free-motion metadata (2026-10-19): ContactPhysics retains separate known18e bit1 state for each component/resource and its assembly wrapper. An attached child's bit is cleared independently of wrapper launch/impulse. Seek, release and breakup use the shared root request; capture preserves the child mode while parenting prevents independent integration. Imported unrecorded modes remain unknown outside convergent near-rest samples. Rendering airborne is unchanged and cannot authorize the new tracks/sheep destruction rule. See CRANE-GRABBING.md and PROGRESS.md for exact gates and validation.

## Constructor health context and live totals (2026-10-19)

Recovered487b90/487d30/487e90/488090 initialize model health, then halve its current value if437920 returns zero and482fc0's component era differs from the active player's era. Maximum health and armor remain the original model values; era5 assembly compatibility does not bypass this comparison.437920 reads DAT_00664040, initialized to zero by437980. The alternate byte's complete semantics are unresolved; the currently supported Stone Age campaign uses normal mode, not an invented multiplayer interpretation. Resource constructor488d40 has no such component penalty. Shared initializeComponentHealth accepts this context explicitly and rejects unknown eras. Source simulation now initializes44 off-era assembled members at512 rather than1024; all original player-owned tank members remain at1024.

Components::health and AssemblyActivation::health expose current/max totals, active member count and an explicit known flag. Inert decoded components retain unknown health; runtime refresh recomputes totals after damage or assembly changes without healing parts or changing readiness/ownership rules. These are portable live totals, not a claim to reproduce the original packed parent-health storage or status UI.

Actual source-level repeated-impact checks use an original four-member player tank and three distinct original boulders through shared simulation/contact. Every original player member has health1024, armor0 and class1; each full-health boulder distributes256 impact units to each member, scaled to384 damage. The resulting640/256/-128 sequence removes the whole tank on the third strike, clears the wrapper/selection/orders and preserves immutable source identity. This supports the recovered496fc0 arithmetic; it does not establish the original game's visible result. The earlier partial-death test deliberately gives radar uneven starting health and is not evidence that a fresh tank naturally loses radar first. See CRANE-GRABBING.md for the useful original-game comparison and remaining transient/effect limitations.


Acceptance update (2026-10-19): the user confirmed in the original game that three boulders destroy all tank parts and approved merging implementation975f255. The earlier tentative top-only recollection and requests for that comparison are resolved. Prior native suites remain valid; no unchanged tests were rerun for this acceptance record.


## Persistent wrapper rank (2026-10-20, pending consolidated acceptance)

Source wrapper status now has a lifetime independent from component/radar records. Post-mutation Components.groupChanged events preserve rank through refresh/deselection/radar replacement, reset it on successful engine/weapon addition and discard it on wrapper dissolution, death or reset. Shared damage cleanup also emits the dissolution event. Rebuilding with the same root ID starts fresh. AssemblyActivation.status exposes a snapshot; original source bytes and member health remain unchanged. The factory rank output uses normal armed crane/drop/contact delivery and the existing original rank marker styles. Source combat and complete temporary effects remain unfinished; see CRANE-GRABBING.md and PROGRESS.md. Training installs no source status callback.
## Stone Age firing targets and accuracy audit (2026-11-11)

Original485f20 resolves the addressed actor root or explicit point. A tank attack descriptor names its wrapper; it does not select a weapon/motor height as the launch destination. Native projectile owners already consumed this reference. Remaining older launch owners now use the same real reference/position provider through `SourceCombat::weaponTargetPoint`; their precise/ballistic arithmetic reuses recovered4a6510/4a6ad0.

The original callback's fifth launch argument determines target jitter. Catapult1, boulder2, lava3, flame4/19, dart16, heavy18, mortar21 and electric27 pass precision1. Pebble8 passes precision0, consuming three resolved-target offsets in [-65536,65532]. Rapid20 has one muzzle-position draw followed by those three aim draws. Scatter9 retains seven original angular offsets with precision1, rather than a guessed random accuracy penalty. Guidance7 and sticky68 retain their distinct recovered native launch paths.

The traced Standard/Tough global664040 and getter437920 lead to menu/save, health construction and display; no weapon-accuracy modifier was found in these Stone Age launch/caller paths. This does not claim an audit of every original subsystem. Rank, ownership, damage, cadence and health remain their own systems; no difficulty-specific aim multiplier has been invented.

Focused normal-emission tests cover nine variants (2,3,8,16,18,20,21,27,64) in original Stone Age1–6 contexts:40 cases, friendly14/enemy26 and Standard20/Tough20. They place and restore an actual opposing authored/template tank within weapon range, resolve its original root reference and compare both launch position and velocity with recovered arithmetic. The original template constructor supplies a target where a course starts without an opposing built tank. These are automated regression fixtures, not extra playable scenes or controls. Remaining-era accuracy must be checked alongside each weapon's recovery/integration, including the Future5 weapon69 continuation.


## Stone Age accuracy coverage extension (2026-11-12)

A fresh source inventory across Stone Age1–6 and Training1–8 enumerated all active weapon parts; the training snapshot is cold-start only and does not include scripted constructor branches. The actual campaign launch matrix has44 cases across variants2,3,8,16,18,19,20,21,27,64, with friendly/enemy and Standard/Tough samples only where authored maps provide that owner. Special authored paths now have focused tests: weapon1 precise ballistic/catapult, flame4, guided7, sticky68; the dedicated Stone Age6 weapon9 firing gate remains430 checks. Variant4/7 appear loose at cold start; variant68 is mounted in Stone Age6. The combined focused test selector passed; no accuracy discrepancy was demonstrated in these Stone Age paths. This is source/test coverage, not a new normal-build installation or a user acceptance. Broader-era accuracy remains unfinished under TKT-154.
## Later-era precision argument audit (2026-11-12)

Exact REA decoded instructions from original game/tanktics.exe SHA256 efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10 establish the following helper arguments. These are source observations of precision policy, not proof of full normal-host muzzle geometry, owner/profile coverage or lifecycle.

| Variant | Callback | Precision argument / shared helper | Normal host comparison |
| --- | --- | --- | --- |
| 32 | 420f50 | push1 at420f65, call4a63c0 at420f6d | Precise path consistent |
| 48 | 4205c0 | push1 at4205d5, call4a63c0 at4205dd | Precise path consistent |
| 66 | 4a74e0 | push1 at4a74f5, call4a63c0 at4a74fd | Precise path consistent |
| 67 | 4a7550 | push1 at4a7562, call4a63c0 at4a756a | Precise path consistent |
| 22 | 420470 | push0 at4204cc, call4a6980 at4204d3 | Ballistic spread consistent |
| 36 | 4211d0 | push0 at4212a6, call4a6980 at4212ad | Ballistic spread consistent |
| 38 | 421410 | push1 at421434, call4a6980 at421454 | Precise ballistic path consistent |
| 70 | 4a7060 | push0 at4a7088, call4a6980 at4a70a4 | Ballistic spread consistent |
| 65 | 4a70c0 | push1 at4a7150, call4a63c0 at4a7157 | Specialized guided target-reference path; no generic aim noise justified |
| 69 | 4a71c0 | push0 at4a73cf, call4a6980 at4a73f1 | Five allocation attempts (counter5 at4a73a8), lifetime60 at4a7404 and angular rotation4b8110 at4a740a. Source connection implemented for Future5; validation pending, no installed claim. Projectile47 / sprite70, local(0,maxY-1999,maxZ-8000), headingf05 plus128 after each successful birth |

Retained exact disassembly and float32 constants737280/745654.0625 resolve variant69 step128 (8388608 arithmetic>>16). Native programme400b flags14 has seven one-tick models872/873/874/875/874/873/872. REA on original SHAefb9650f confirms497160 default for47 calls4975a0 with death1/momentum1;48e000 type47 dispatches490cc0:47a630(4), applied-pose position,palette6009,sound4:32. Evidence batch ev_3377e5316282c05f91d4f1e41f19ce302835b06fadcae67120fe962f019d9f5d and direct490cc0/4975a0 decompilation,2026-11-12. Weapon69 is now connected to the ordinary host and passes59 Standard/Tough launch comparisons plus actualL22 natural drawing/retirement/sound checks. Future5 frontend admission and installation await real outcome validation. This does not complete TKT-154 ownership coverage or unfinished weapon65.
