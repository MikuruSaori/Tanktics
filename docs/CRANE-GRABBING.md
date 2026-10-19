# Shared crane and component lifecycle

## Source-loaded Stone Age integration (2026-10-19)

The existing Crane, BirdMagnet, Components and ContactPhysics now run in the Stone Age level simulation. The user verified pathing, tank construction and general crane functionality on2026-10-19; checkpoint/stoneage-crane-lifecycle-accepted-20261019 preserves that scope on unmerged feature/stoneage-1-opening. Full mission/carrier fidelity is not implied. The verified snow-corner driver is unchanged. The empty compatibility Training host is never stepped; no Training spawn, tutorial or collision data is imported. Existing globally prepared Stone Age model71/bird meshes are reused (their historical cache filenames contain training1).

Retained source loader4300e0 passes the carrier record's owner byte+25 and XYZ to477000, ignoring its saved Euler/Y initialization. Stone Age record82 at source offset27044 belongs to player0, era0/control0, XZ106,106; its saved XYZ remains traceable. Constructor477000 creates carrier11, flying body10 and child magnet3, initially with empty load and inactive magnet; the body starts at fixed504480 (7.69775390625 units), and the carrier meets the nominal model73 lower visual bound. Existing49be40 then uses terrain+504480; bird/magnet yaw and banking use the shared implementation. Actual pointer control continues the accepted3.2-unit targeting/carry adapter after input, rather than claiming original flight physics.

All20 original loose records retain saved flags/state and source transforms, with independent shared contact eligibility. Original attached tank members retain constructor state and initial grouping. A carrier eligibility hook limits pickup to supported neutral/local-owner components; enemy groups stay anchored, collidable and unavailable for dismantling. Source records are immutable. Runtime activation separately observes current membership, held/captured parentage, radar ownership, power/load and player control. Removing radar cancels readiness/selection/stale orders; restoring it or building a new compatible tank restores order eligibility. A later order is required after readiness/composition changes.

Shared assembly now enforces recovered lock/era constraints and resets relative yaw even when source yaw fields differ. A shared stacking policy prevents attaching into unsupported enemy groups. ERAINFO is archive23:0,476 bytes: new targeted initializer48c7e0 calls retained4330b0 with selector8/length0x1dc; that loader selects23:0. Retained482fc0 scans119 kind/subtype/era tuples, defaults to4, and gets radar era from its player. TNAP v2 binds all72 part eras by source entity ID;28 are era0 and44 era1. No artwork-bank inference is used. The existing uncertainty about the complete constructor bit16/time-dependent state lifecycle is not silently removed.

Seeking, contact-aware capture, pointer carry, release minus0.25Y, falling, compatible collision assembly and top-part removal reuse the existing code. Capture skips independent load integration; release restores it through the shared held-reference/launch path. Pickup forgets only the detached member's state and preserves unrelated group motion. Live component poses/picking/depth and the existing bird/magnet meshes are composed in the same scene. Right-click pickup/drop is connected through the already converted input coordinates; mouse motion and camera panning update the shared target. Exiting while seeking discards that level instance; re-entry loads fresh source groups and an empty carrier.

Verified automated scenarios include original radar removal/capture/drop/reattachment and subsequent movement, loose engine pickup/carry/terrain drop, neutral/local eligibility, enemy rejection, lock/era rejection and a complete new tank constructed by actual drops onto original tracks0 at(5,121), yaw1624. The latter uses source engine8 and radar16, and reaches a normal land destination through TankDrive. No artificial assembly shortcut or demonstration target was added. PROGRESS.md records exact executable/hash/counts.

Remaining approximations: pointer teleportation while captured,3.2-unit pointer clearance, zero release velocity, incomplete original spatial search/local-space magnet collision/mass transfer, constructor state timers and carrier command/flight integration. Source scene resources remain anchored and unavailable to pickup; the ten contact-only scene records are not component candidates and their visual backlog is unchanged. Source gameplay audio is not connected in this level preview. Full mission logic, production, enemies and combat remain outside this integration. The user supplied that manual validation on2026-10-19. The separate normal campaign re-entry routing defect is now corrected and covered by the frontend/source lifecycle checks in PROGRESS.md; no repeat of the accepted crane playthrough is requested.

New evidence:48c7e0 ev_cb680be793cd48ef0851aadae32af67e874ade913b3e610e33fe3e12bb33eae9; retained4330b0 ev_edc8074c0a0aec41119e011ffacdbd02a5f9dea988974d411463e85ab380c688;4300e0 ev_f386f5d68f4359944741750072a63615842203b15458a2f6e212f71b9db29300;477000 ev_c75945df0702a5afc03a779bbb292404efba883d03560ad27e16cb92294c3741;482fc0 ev_e1864f64c67ca577863e4b64ed860ecf8279aa6629a8bf5ddd9b2e0d943c3ec5. One Ghidra import was reused for targeted queries; raw evidence/snapshot stays excluded in world-research/stoneage-carrier-era-*.json. No original runtime comparison is claimed. The earlier sections below are historical.


## Contact-aware seeking (2026-10-17)

Working branch `feature/contact-aware-seeking`; annotated `checkpoint/contact-aware-seeking` preserves accepted main/v0.3.12 at `ad50bb5`. Pending user comparison; no merge or promotion. This section supersedes the seeking bypass/capture description in the historical carrier follow-up below.

Seeking now enters `ContactPhysics::step` rather than translating outside the solver. Existing part/structure/protection-shell overlap, impulse, gate solidity, tree and terrain queries constrain its path. Seeking alone uses movement intervals no larger than 1/32 unit and retains the last swept position on contact. Absolute interpolation preserves unobstructed half-distance displacement without accumulating substep truncation. A tree-overlapping pickup can make conservative upward/outward escape progress; it does not invoke the free-drop canopy-exit displacement. Ordinary drops/driving retain their previous integration, and seeking parts cannot assemble until released.

Final alignment within the existing 1/32 convergence envelope also traverses contacts. Capture requires alignment to fixed-point precision, a part beneath the magnet's visual lower plane, and clearance from terrain, trees, solid structures/wrappers and other parts, including moving ones. Top-only detachment, tutorial gating/protection, attached orientation, controls, release offset/zero launch velocity and bird/magnet/audio interfaces remain.

Evidence reused: `477d50/477e00`, `4985e0/496750`, `48ac80/48ad10`, `499f80`. Retained `496750` transforms the second entity into the first's frame (`484a40`) and compares half-height extents; it is not a world-distance capture test. The level-carrier visual-plane check is a bounded approximation, not a port of that exact local-space collision geometry. The 1/32 movement interval, precision guard, rollback and initial-overlap escape rule are adapter safeguards, not recovered original constants/trajectories. Original sphere/box hierarchy, seeking gravity/drag phase, exact magnet collision bounds, carrier yaw/input and release momentum remain unresolved. Captured pointer carry remains the accepted teleporting adapter; this correction constrains pre-capture seeking only. No new REA/Ghidra session or original-game execution was needed.

Targeted regression: `native-prototype/bin/tanktics-world.exe --seeking-self-test` (also included in `--self-test`). See PROGRESS.md for actual results and manual comparison still required.

Current working branch: `feature/carrier-dynamics`; the initial crane slice used `feature/crane-grabbing`. Annotated tag `checkpoint/training-progression` preserves `371ba57`, including the Step2 application at `ddea3f5`. The user verified the opening tutorial and considers that build generally correct; later lesson/gate verification is deliberately deferred while crane interaction is added. Main/v0.3.8 remain separate recovery points. No full-tutorial acceptance is implied by this checkpoint.

The sections below describe the initial crane slice. The carrier recovery follow-up at the end records the current physical mode and supersedes its earlier simplified carrying/falling approximations.

## Use

Build from the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
& native-prototype/bin/tanktics-world.exe --crane-test
```

Right-click a tank part to grab it, move the mouse, then right-click to release it. The carried part follows the pointer over the map; release targets an existing part or the nearest terrain cell. A compatible part falls into place and attaches automatically. Clicking an assembled tank takes its top part, so radar comes off first, followed by engine/weapon parts. It does not lift a completed tank as one object. Drop engine onto tracks, then radar onto engine to construct the initial Training tank. Existing assembly restrictions still apply.

WASD/arrows pans the camera while carrying. T focuses the next part. R resets loose parts; G retains the existing four-part inspection fixture in this mode. HUD, message and letterbox clicks do not release a carried item. Moving outside the map leaves it at its last valid position; return over the map to drop it. The isolated legacy fixture supports only one carried or falling part at a time. The later contact-physics adapter supports one carried part with independent released-part simulation; see [contact physics](WORLD-CONTACT-PHYSICS.md).

`--crane-test` is an isolated inspection mode with tutorial prerequisites bypassed. In `--training-test` and default launch, the same grabbing code respects the script's control mask and protected parts. Wait for narration, or use Space to supply the existing skip signal. Protected parts become available when the tutorial releases them. A tank built by dropping parts satisfies the existing construction condition. Removing its radar removes its approximate ownership and prevents the remaining incomplete stack from operating switches. No menu progress is awarded.

## Original evidence

These are static findings in the pinned executable, not observations of the original running game. Earlier attachment/release evidence remains in the retained Training snapshot; focused new dossiers are exported to excluded `world-research/crane-grabbing-evidence.json` and `crane-grabbing-snapshot.json`.

| Finding | Original path / retained REA evidence |
|---|---|
| Tutorial control bit0x80 blocks the claw update | `0x477690`, `ev_89820cc0abf1368d9924949805792f15cb4a56a9136b5003acf9611f988ad709` |
| Contact pickup requires mode1, a valid empty carrier, a contact from above and the top member of an assembly | `0x4985e0`, `ev_3fef95509ace20e1e93cce6ad099af203589cb6033979de63835d339c2f43c53`; above-contact predicate `0x496750`, `ev_d8ac1605d9a88f21cfd26d88b83889462953c372beb78b00cce00663d5cf4d3b` |
| Seeking an assembly chooses its top index, detaches that member, lifts it by0x8000 and sets temporary state bits | `0x477980`, `ev_7702ab856253687d6ec10b9c2f14711fbee77ba6ede299b8b0670e755c1153db`; detach `0x48a2d0`, `ev_eecf66027c92c5611e3f47a2283f577f85c0c36bc328a5560fd13bf871afdd17` |
| Original search filters player/neutral ownership, parentage and eligible entity types, rather than testing raster pixels | `0x477be0`, `ev_22721bfee1f42ef88bcd455434de4ca063034a24b4164c1000fa149b36a25b6b`; target motion `0x477d50`, `ev_78033ba0adf81a56e44d134362df18dd784e8eda5dde53baad7c94cf95a4e07c` |
| Pickup accepts neutral/same faction and attaches a single candidate to the empty carrier, aligning visual top with carrier bottom and transferring mass/velocity | `0x48ac80`, `ev_3a3e4e5c942b08b6f2a0c6046ca5227c9eaf994915127e0e0e84083400bb465e`; `0x48ad10`, `ev_c2abae111206a05cd1426d932e8f7710f6c301a61a71591ebc15874ee73e7e52` |
| Release restores world transform, subtracts0x4000 from Y, clears the carrier slot, detaches parentage and enables physics | `0x477750`, `ev_79cbdd16360d480b6cae2d79b4601802dc2ecfe4512d45f2ce317173aae80ab6`; `0x48b0a0`, `ev_4a24660726e61aa292a387c259337da99e103e2b62f531d465a7aba2e75b5c4e` |
| Stoneage claw uses model71 and relative yaw0x400 | Constructor `0x488250`, `ev_5d9cb86afb42a17ef5c8c859f5a09c81211aab54ce97cdb8cea24f35f00516b0`; selector `0x4804c0`, `ev_7f9317158de18a5ba3c57334aa85cc5a8939e6835accb3c7729a01b4796534d9`; attachment `0x48b200`, `ev_251656f9eedec775732fa467f1fe535c36cb03970178774b63cd355cb7e11712` |

Asset preparation verifies executable identity and the Stoneage model branch. It reads the original model from12:1, preserving covered black and flat colors; no replacement crane art is authored. The bounded local TNCR cache stores one static claw pose and its original visual bounds. Generated artwork and original geometry remain excluded from Git.

## Implemented behavior and approximations

Implemented: one carried part, top-member detachment, unchanged lower stack, protected-part restrictions, script control-mask checks, carried-reference invalidation on script removal, original top-lift/release offsets, compatible drop assembly, reset and a visible claw using original geometry. Existing keyboard inspection controls cannot move, turn or restack an airborne part.

Temporary approximations: right-click toggle binding, immediate covered-pixel targeting, continuous pointer carry over nearest-cell terrain height, a0.8-unit carry clearance, integer-cell landing, simple vertical acceleration0.035 per update and vertical resting on an incompatible stack. They support testing; they are not recovered original input, original physics or user-approved modernizations. Pixel picking considers these seven tank parts and their center-depth order; it does not implement original spatial queries or full scenery occlusion. All available parts belong to the neutral/player0 Training set; other faction/era pickup is outside this slice.

Not ported: flying crane body, articulated claw open/close animation, original seeking forces, mass/velocity transfer, general collision/continuous terrain sampling, original temporary state countdowns, sounds, other grabbable entity types, powered driving or physical gate blocking. The claw is the unshaded static mesh under the existing portable renderer, not a claim of original final appearance. The original world/script update phase and slowdown behavior remain unverified. Later tutorial validation remains deferred, not discarded.

## Validation

```powershell
& native-prototype/bin/tanktics-world.exe --self-test
node native-prototype/test-world-crane.cjs
node native-prototype/test-world-training.cjs
```

Native crane checks cover all seven pick targets, one-item capacity, original release offset, automatic tracks/engine/radar construction, construction-trigger advancement, top-only dismantling, ownership loss, terrain and incompatible drops, protection, control masks, script removal, reset, opaque-black/transparent picking and malformed caches. SDL input checks exercise standard/wide/tall windows, actual event coordinate conversion, camera offsets and HUD/message/letterbox rejection. Mouse bindings themselves are an inspection choice, not recovered original behavior.

The source-derived renderer compares five crane stages (idle claw, carried engine, attached engine, built initial tank, removed radar) across all scene rows90..479. The diagnostic-text strip is excluded from pixel comparison. Captures and input/asset checks are local reconstruction regressions, not an original-runtime comparison. Capture with `--capture-crane native-prototype/world-research/crane-preview.bmp STAGE`, where STAGE is0..4. All captures and generated validation reports remain excluded.

## Carrier recovery follow-up (2026-10-16)

The original separates attraction from attached carrying.477920 calls477980 only while the carrier slot is empty;477d50 supplies half-distance seeking velocity to a free part.477e00 derives that seeking point from claw world position minus rotated localZ?radius (retained disassembly). Collision capture48ac80?48ad10 parents the part to carrier type11, centers relativeXZ, places localY=carrier.visualMinY?part.visualMaxY, converts the preserved relative matrix to mode2Euler, and clears child-local velocity. Root-only physics499f80 skips it;49a240 composes parent/child transforms. Thus recovered free-part rolling must not run continuously on a captured load.

Carrier11 and flying body10 are separate roots, cross-linked by4895c0. Decompilation49be40 places carrierY at terrain+504480fixed (7.69775390625units), zeroesVy, and copies flying-body yaw+1024, not pitch/roll.49b650 positions the flying body above the carrier and applies its era-specific visual update. Flying-body banking does not propagate to the load through parenting. No independent pendulum spring is established by these paths. On release48b0a0 preserves composed world orientation, subtracts.25Y, removes parenting and inherits carrier velocity.

New REA evidence: carrier49be40 `ev_d0061acc9b5b29e502ed4d221042b038e93ceacb30389264babbe1f9ec3d20a5`; flying body49b650 `ev_91150462a8ccf7d164873162e5e80f4ebeba527a0ea8089df71d059cf95f2a86`. Same pinned executable identity; original game was not run. Existing attachment/release/seek/root-physics evidence is reused. Evidence/snapshot are saved locally as carrier-dynamics-evidence.json/carrier-dynamics-snapshot.json and excluded from Git.

Live adapter: pickup approaches an attachment point by half the remaining distance each49ms update, then captures within1/32unit. Before capture it is a free part eligible for rolling; after capture it follows a level, fixed-yaw inspection carrier without accumulating rotation. Pointer movement still controls the inspection carrier immediately; this is not original flying input. The seek point uses the displayed attachment position instead of the complete original negative-localZ transform/contact solver. Captured relative orientation and visual top/bottom alignment are represented in world coordinates for this fixed-yaw carrier. Real carrier yaw/matrix propagation, body banking/articulation, mass transfer and release momentum remain unported; zero launch velocity is retained because pointer teleportation does not supply a reconstructed physical carrier velocity. The3.2-unit clearance remains the existing user-requested inspection adjustment, not the recovered7.69775-unit flight height. Half-distance seeking is recovered; the capture tolerance and coordinate adapter are approximate. Seeking currently bypasses obstacle contacts and captures by distance rather than the full original claw-contact path, so it can pull through scenery. Stationary pointer updates retain the original pickup target; camera movement still retargets in world coordinates.

Wait briefly for the part to reach the claw before dragging it. Right-click during attraction releases it from its current position. A captured part retains its picked-up tilt while being carried; released/tree-sliding parts still receive free-body rolling. `--capture-carrier FILE ID X Z TURN STAGE` produces repeatable stage0approach,1attached and2dragged captures. The extended alignment runner checks attached and dragged states for all seven parts/four yaws/three slopes, in addition to legacy captures. Full original crane behavior remains partial.

## Moving-part pickup correction (2026-10-16)

Physical inspection modes allow covered-pixel pickup while a part slides, falls or slides off trees. Grabbing cancels that part's old trajectory; top-only pickup from a moving stack preserves the lower stack's motion. The held part remains excluded, with one-item capacity and tutorial protection/control enforced. Legacy isolated capture fixtures keep their prior behavior. This removes a temporary inspection restriction to meet the user requirement, without claiming newly recovered original pickup code or a modernization. Native coverage adds122 checks and the42 physical SDL input checks now catch a sliding engine. User accepted moving pickups on2026-10-16; checkpoint/moving-part-pickup preserves the accepted correction. v0.3.9 remains preserved.

Tank driving follow-up: physical live modes also support left-click tank selection and destinations. Right-click dismantling continues during driving and removing radar cancels its order. See [tank movement](TANK-MOVEMENT.md) for recovered rules and adapter limits.

## Bird and magnet visual follow-up (2026-10-16)

The feature/bird-magnet branch reconstructs the complete Stoneage bird/magnet visual rig from models71–84. Earlier references here to claw open/close articulation are superseded: recovered activation applies a seven-frame squash/stretch matrix loop to model71, with no alternate claw geometry established. Bird poses, independent banking and net bird-to-magnet yaw are now recovered. The existing accepted pointer carrier and contact physics remain in place, with documented approximations. See [bird/magnet findings](BIRD-MAGNET.md) for evidence, controls and remaining gaps.

## Timing-sensitive assembly correction (2026-10-16)

A quick release while the magnet was still pulling an engine above tracks reproduced a missed assembly: between discrete updates the engine crossed the track top and its center passed below the track center. The existing overlap dispatcher then incorrectly rejected it as contact from underneath. The adapter now retains top-entry direction from the preceding movement and checks horizontal overlap at the interpolated top-plane crossing, within an actual current overlap. Existing dimensions, attachment compatibility and distant-drop rejection remain intact. This corrects our portable discrete solver; it does not establish the original game shared the bug or reconstruct its full half-step collision solver.
