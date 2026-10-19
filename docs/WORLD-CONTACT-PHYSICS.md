# Training contact physics working slice

## Level-specific contact prerequisite (2026-10-19)

Unmerged `feature/stoneage-1-opening` now prepares and loads Stone Age contact data with the shared `ContactWorld` decoder. This is a data prerequisite, not movement or crane gameplay. Recovery tag `checkpoint/stoneage-before-level-contact-20261019` preserves accepted selection/placements at `3dbbb8b`; main/v0.3.15 remains unchanged.

`prepare-level-contact.cjs` emits an excluded713,532-byte TNCT v3 package:127x127 source terrain cells, four recovered material sectors per cell,47x1024 fractional height samples, original friction/restitution and slope tables, and72 component records with source flags, archive4:0 mass and constructor-adjusted collision bounds. The shared `componentCollision` helper preserves the existing Training clamp/weapon-height rules (`476240`, `486f70`; see TANK-COMPONENTS.md). Enemy radar models use the serialized owner's recovered era. Source entity index, parent, radar owner, serialized state, source offset and model bind every collision record to the existing component bridge. Original transforms/grouping remain in the level cache and are neither reset nor activated by loading contacts.

The contact grid includes **all16 serialized water regions**, including types3/5 whose art is still omitted:351 type1 cells,243 type3,103 type4,779 type5 and14,653 dry/type7 cells. Region cells and outlines use the retained original grid preparation rule; type/height are data, not proof of damage, buoyancy or mobility behavior. Shared terrain/material preparation retains its documented deterministic material RNG approximation. No Training cells or obstacles are copied into this map. Global executable terrain/slope tables are shared original resources.

Coverage is explicitly incomplete:557 source scene records have no prepared contact adapter (491 scenery,29 resources,11 crates,11 switches,1 factory,4 receivers and10 unresolved records). This count is not a claim that every record is solid or independently active. No scene collider is guessed from an accepted visual bound. All72 component activation states remain unverified for simulation. TNCT v3 retains these counts, always marks this preparation incomplete, and `ContactPhysics` refuses it. Clearing a counter is rejected, rather than turning missing geometry into empty walkable space. Existing Training TNCT v2 remains separately validated and byte-identical.

Retained activation evidence was reread, without a new executable scan or original-runtime test. `48a0a0` (`ev_f14c64ce67a5e73791574ab4179e0c26a1694d2d585ca508a346fc751c94e498`) registers ownership from the attached radar and derives dish speed from power minus load. `48c500` (`ev_5a52b09a3337e7215612790d5da348f312b391bbc498ce35aeca1e327bd69d85`) also queries member count/first member and a private member-state byte at+0x3d. The existing selection readiness predicate does not establish the complete serialized flag/template state machine or carrier/control eligibility. These observations are static evidence only. Next targeted work: trace constructor/loader flags and compound collision setup from `4301f0 -> 4897e0` and resource/structure constructors, supply scene contact adapters, then connect one verified owner0 assembly to shared `TankDrive`. Shared powered movement, pointer target transforms and dynamic rendering must be verified together before enabling ordinary orders. Crane remains deferred behind those prerequisites.

New validation is recorded in PROGRESS.md. The new source suite checks all cell fields/water, source bindings, model-overlap collision compatibility, and byte-identical Training contact preparation; the native loading suite rejects malformed/mixed caches, checks owner/state bindings and proves incomplete data cannot start simulation. This does not establish original-runtime trajectories or Stone Age movement.

## Seeking contact integration (2026-10-17)

`feature/contact-aware-seeking` routes pre-capture magnet movement through the existing contact loop with seeking-only swept substeps. Seeking uses its recovered half-distance command, without introducing new gravity/drag tuning. It shares part/prop/wrapper queries, impulses and sound dispatch, gate solidity and tree/terrain queries. A seeking contact retains the last swept position rather than accepting a depenetration jump across neighboring geometry; existing free-part support, canopy slide-off, slope forces and powered driving are unchanged. Initial tree overlap permits conservative escape; exact original tree response remains unresolved. Seeking parts stay out of automatic assembly until released, and ordinary groups continue updating once per tick. Capture additionally checks clearance against moving parts and terrain. These are bounded corrections using the portable solver, not recovery of the full original narrow phase or update ordering. Details/evidence limits are in CRANE-GRABBING.md; new validation is in PROGRESS.md.

2026-10-16. Active branch: `feature/terrain-alignment` (building on the preserved contact branch). Annotated `checkpoint/crane-grabbing` preserves `7c28fb1`, including the user's verified crane checks and the unresolved incompatible-landing response. Main/v0.3.8 and earlier checkpoints remain unchanged. This working slice awaits user comparison.

The seven Training parts now fall with recovered gravity, grounded surface friction and air/water drag, collide with one another, attach in compatible order, and receive impulse/separation when assembly fails. Radar release onto bare treads remains allowed; contact pushes the incompatible parts apart. Terrain landing uses a separate recovered fractional height query and material restitution. Existing accepted static object placement is unchanged. Twelve wooden panels, four gate posts, two gate-controller planes and 200 scenery trees participate in physical contact. The nine floor switches are sensors: their original flag0x4 is clear, so they must not push loose treads away. Complete-tank activation remains a separate occupancy rule. Closed gates block movement; their existing recovered animation threshold removes blocking when open. Wood and posts remain anchored. They have not been made grabbable.

Fresh loose parts entering ordinary Training water sink toward the terrain bed and remain recoverable. This includes loose amphibious treads: their serialized flags do not enable buoyancy. Water entry/exit state and increased drag are represented. Splash/audio, damage, destruction, powered tank behavior and the assembled amphibious tank's derived flags are not implemented. Do not infer assembled-tank water behavior from these loose-part checks. Underwater artwork still uses the existing scene compositor; original water occlusion/effects are unresolved.

## Evidence and classifications

Original executable SHA256: `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`. Analysis is static binary evidence, not a new original-game runtime comparison. Local excluded records: `native-prototype/world-research/world-contact-evidence.json` and `world-contact-snapshot.json`.

| Original entry/resource | Recovered behavior used |
|---|---|
| `0x49a3c0`, `0x49ae00` | Airborne gravity `0x2000` (0.125/update), velocity integration and speed-dependent drag; grounded uses surface friction, ordinary water `0x1999`, air `0x666` |
| `0x49c860`, `0x49ca20`, `0x49cc60` | Dispatch and compatible assembly before failed-contact response |
| `0x496130`, `0x496660` | Line-of-centers mass impulse, restitution `53083/65536`; kinematic effective mass multiplied by 256 |
| `0x496920`, `0x4a8200` | Failed part assembly adds upward/outward `0x1999`; coincident XZ centers use two original LCG draws for separation |
| `0x49d9b0`, `0x498d30`, `0x499050`, `0x49ed60` | Bottom/terrain contact, ground anchoring, normal restitution and slope-ID downhill acceleration instead of repeated full vertical gravity |
| `0x4ae290`, `0x4ab1f0`, `0x4ab900` | Fractional 32-by-32 subcell query, 47 terrain shapes, diagonal tie branches and surface material |
| `0x49dad0`, `0x4a8560` | Collision-water grid from region cells plus outline; submerged when bottom is below the cell's nonzero water surface |
| `0x49dcf0`, `0x49df60`, `0x49f2c0` | Water state entry/exit; fresh type-0 private state `0x10000` does not enter the loose-part removal/reset branch |
| `0x4861c0`, `0x4862f0`, `0x4863f0`, `0x496e40` | Anchored panels/posts; invisible gate-controller collision plane; closing push along local negative Z |
| `0x49e410`, `0x49ea80`, `0x49e540` | Lightweight tree grid contacts, position restoration, loose-part damped reflection and distinct tank path |
| Archive `4:0`, loader `0x4330b0` | Model mass table: tracks 5, engine 2, radar 1, weapon 4 |
| Archive `9:0` | Seven terrain friction/restitution pairs; both are used |

Useful retained evidence IDs: failed-assembly response `ev_41e1db02692f7545be0094f44425a0bc9ada2bb55c8f66433e0265dca7750cc7`; terrain response `ev_320764af8aa6722cd377a72d7a5f15ce094614ca6573392fca34067505e51c24`; water entry `ev_bab3c8e287c26af3d0f81b6d7f88129b78af062e96c120019ba6ba598638475d`; fresh-part water callback `ev_c10b1addc70e0ff3b5b850544a674a42fb04020147f0273ad66377f6366e5000`; scenery query `ev_9226b70375947b27733a1f24047dba5e70dce827da3ab243a0bbda88fbe5b8a1`.

The force constants, mass source, assembly-first dispatch and ordinary-water survival are recovered behavior. The adapter remains a partial reconstruction: yaw-oriented box overlap replaces the original sphere/box hierarchy; penetration restores the old position rather than the original bounded half-step search; slope directions/normals now use the original shape/sector IDs and basis, with portable vector normalization; tree radius/search ordering, group response, movement and contact iteration are approximations. Low-speed resting on an anchored prop top also uses a temporary support snap. Rolling/rotation, contact damage and original fixed-point rounding throughout the complete solver are unfinished. Deterministic separation RNG starts at zero for inspection; the original runtime RNG history is unknown. There is no claimed original-runtime pixel or trajectory equivalence.

The existing right-click crane targeting/carry and Shift+arrow movement remain temporary inspection controls. Physics now preserves fractional positions; switch occupancy and targeting follow those offsets. Shift movement samples the path against parts and scene obstacles, but does not implement powered driving. F/U/G remain diagnostic shortcuts. Legacy automated visual captures intentionally retain the earlier isolated fixtures; new physical assembly is checked separately through `--physics-input-test`. No new modernization is declared.

## Build and inspect

From the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
Start-Process native-prototype/bin/tanktics-world.exe -ArgumentList '--physics-test'
```

Right-click to grab/drop, move the mouse to carry, WASD to pan, N to cycle water views, I to cycle props, T to select/focus a part, and R to reset. Shift+arrows attempts inspection movement against scene contacts. `--physics-test` bypasses tutorial progression; `--training-test` retains tutorial controls/protection. The contact HUD reports contacts and submerged groups. Only one part can be carried. In physical modes, other settled parts remain pickable while released parts continue falling independently.

## Validation and next work

The new native scenario suite covers invalid radar/track separation, compatible construction, fractional terrain landing, water entry and crane recovery for engine/amphibious treads, anchored prop/tree blocking, gate threshold passage, mass/RNG/impulse reference cases and malformed caches. The terrain suite checks 106,572 conditions across all 48,128 subcells. Its original fractional query differs from the older integer placement helper at ten of 47 shape origins; accepted static placement is deliberately preserved. These are static-transcription and adapter checks, not an original runtime comparison.

Next: user comparison of drops and water recovery; recover original narrow-phase/penetration and refine grounded-state transitions/rounding, then prop-specific effects and assembled-tank terrain/water behavior. The later deferred tutorial lessons also remain pending. Do not broaden to destructible/grabbable wood or assume destruction rules without evidence.

## Sliding, switch and crane follow-up (2026-10-16)

User comparison found excessive radar travel and slope effects, treads moving off a button, and a low crane sightline. Corrected two missing original branches: grounded moving parts now use material friction and slope acceleration; original flag0x4 controls solid prop contact, excluding switches. Material0 friction is0xe666 (about0.9), versus air0x666 (about0.025). The recovered failed-assembly impulse/restitution constants remain unchanged.

Slope selection comes from the executable188-byte table at0x68e000. `0x49f550` constructs nine downhill bases with K=18059, read from archive1:0 offset0x2d8 (loader `0x4b8000 -> 0x432eb0`); `0x49f690` derives upward normals with normalized double cross products. `0x49ed60` returns zero acceleration on flat terrain, otherwise the selected downhill direction times8192. This replaces finite differences across quantized terrain seams. Local TNCT cache is now version2 (333,300bytes), adding188 slope IDs and K. Existing terrain heights/static placements remain unchanged. Ground support continuity, rebound-to-supported threshold, vector normalization and complete solver rounding remain approximations.

Retained evidence: grounded force/drag `ev_fd27e672eba61803e525ece0dbda1a3fb8c350396c0207e4a7491a7f595ca6a0`; collision flag gate `ev_06be75f2c23792a020d1d41b2921dca2e7a034308d8631882c1adf10167f8559`; downhill initialization `ev_f9c7fd19d21f102c8ca7e04e26fa360b6182ded2e85cc720c756675a9efbd403`; normals `ev_cfcbf90d1afbfbf4307abc815ed538bb2e59f363cec5c87b8a35282221aff275`. Ground acceleration/loader linkage was checked in the retained original disassembly; no new original runtime observation or REA session.

Interactive crane hover and carried-part clearance are now3.2 world units (formerly0.1 idle/0.8 carry). This is the user-requested temporary inspection adjustment; original crane flight height is still unresolved, and no modernization classification is inferred. Legacy visual fixtures retain their earlier heights.

New native suite:243 contact checks, including all188 shape/sector bases, stronger grounded drag, sensor-only switches, treads remaining over a button without activation, terrain/water recovery and raised carry height. Flat-fixture radar separation settles2.98923 world units from release; the isolated Training slope fixture settles1.41965 units. That slope fixture disables water/props to test ground behavior independently: with the neighboring pond active it traveled4.7078 units into water before settling. These are adapter measurements, not original trajectory matches. Separate water recovery tests remain enabled. Manual retest remains required for the reported feel and crane visibility.

## Radar/tree crane lock (2026-10-16)

User reported a radar stuck after a tree drop, blocking all further crane interaction. Reproduced: restoring the entire old position at each tree collision prevented descent/settling; the single-falling-part inspection restriction magnified this into a global pickup lock. A vertical tree drop now bounces/settles on a canopy support plane; side contacts move the portable collision bound out of the tree footprint before damped reflection. These are temporary support/depenetration approximations. Retained original0x49e590 calls0x49e7b0 for a three-dimensional normal from the instance transform origin; the adapter still does not reconstruct that complete original contact geometry/response or damage. No original tree landing behavior is claimed from this repair.

Physical crane pickup no longer waits for all falling motion: one settled part may be held while previous releases continue in the existing per-group simulation. A moving/held part is still excluded from picking, and tutorial locks/protection remain. Legacy automated fixtures keep their earlier single-fall model.

New suite1047 contact checks includes the previously failing centered-tree reproduction,400 centered/offset drops at the200 original tree placements (with original terrain/water and neighboring trees retained, unrelated props filtered), radar re-grab at each fixture, and independent settling while carrying another piece. All pass. Existing physical SDL input, legacy crane render/input and tutorial trace regressions also pass; see PROGRESS.md for actual counts. User comparison remains pending.

## User-observed tree slide-off (2026-10-16)

The user confirmed improved slopes and independent pickups, then compared with the original: loose items always slide off trees. This supersedes the temporary permanent-canopy landing described in the previous entry. A canopy contact now keeps the piece moving toward a nearby tree-free landing direction, crosses overlapping tree footprints when necessary, then resumes falling to terrain. It does not stop on top of the tree. Independent crane pickups remain enabled throughout.

The implementation is still a portable approximation: bounded radial search chooses a nearby clear destination, temporary canopy contact supplies a support plane only while sliding, and lateral speed is0.14 world units per49ms update. Those values/geometric choices are not recovered original constants. Side contact still uses the prior depenetration/damped response. Exact original normals, slide trajectories and damage remain unresolved.

The native suite now passes1490 contact checks. A new ground-landing assertion fails against the prior permanent-canopy implementation. All400 radar fixtures across200 original tree placements end on terrain and permit re-grab, and14 isolated centered/offset fixtures cover all seven part types. Existing terrain/water, slope, button, invalid assembly and independent-pickup scenarios continue to pass. Original-placement tests preserve neighboring trees/terrain/water and filter unrelated props. No original runtime trace was captured for this follow-up.

## Mixed-object and orientation follow-up (2026-10-16)

Tree-only fixtures had filtered unrelated prop colliders and missed a failure beside taller wood. Exit landing and route checks now include solid props and settled parts; iterative separating-face resolution replaces anchored-prop whole-position rollback. This fixes both the synthetic adjacent-wood reproduction and the full-scene panel stall. The expanded matrix covers all seven part types at200 original tree positions with all original scene props retained (1400 drops), rather than extrapolating the earlier radar-only/tree-only result. These are portable geometry/solver corrections; exact original narrow phase is still unfinished.

Original grounded pitch/roll and initially preserved pickup orientation are now integrated with runtime part meshes. See [terrain alignment](TERRAIN-ALIGNMENT.md) for evidence, controls, coverage and limits. The new annotated checkpoint/contact-inspection retains the earlier reviewed partial build before this larger rendering change; current branch is feature/terrain-alignment.

## Continuous-force and angular follow-up (2026-10-16)

Active feature/part-motion-dynamics corrects permanent speed-only slope sleep, continues through uphill reversal, and applies recovered velocity-driven airborne rotation during carry/tree slide-off. A sampled downhill route allows rest at blocked terrain/scenery. The low-speed snap exemption is a portable-adapter correction rather than an observed exception in original0x49a3c0. Rotated incompatible part overlaps now separate along contact faces. Full original tree normal/trajectory and tilted collision bounds remain unfinished. See TERRAIN-ALIGNMENT.md and PROGRESS.md for evidence, limits and new validation.
