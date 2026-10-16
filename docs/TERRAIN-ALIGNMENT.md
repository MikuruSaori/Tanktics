# Terrain orientation and adjacent-prop contacts

2026-10-16. Active branch: `feature/carrier-dynamics`; preceding terrain build1e7495e is preserved by `checkpoint/terrain-alignment`. Annotated `checkpoint/contact-inspection` preserves `f01d5e4`, with user-confirmed improved slopes/independent pickup and known unresolved mixed-prop stalls. It does not claim complete physics acceptance. Main/v0.3.8 and previous checkpoints remain unchanged.

The user clarified that the original game changes part orientation on slopes and the reconstruction should match it. Grounded parts now acquire pitch and roll while retaining yaw. Pickup retains that world orientation initially. Pre-contact attraction and released/tree slide velocity can drive recovered angular updates; captured parts preserve their orientation under the level inspection carrier.

## Recovered original behavior

Analysis reuses local evidence for executable SHA256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`, plus retained original disassembly. No new original runtime observation or REA session occurred.

| Path | Finding |
|---|---|
| `0x49af40 -> 0x49af60 -> 0x49b0f0` | Grounded objects with main flag `0x800` receive terrain alignment. All seven Training loose parts have the flag. |
| `0x49b150` | Sample center and four world-axis collision-footprint edge points. Write pitch `+0x104`, roll `+0x108`, retain yaw `+0x106`. Anchor Y to center height minus collision minimum Y. |
| Archive `1:0`, offset `0x5200`, 256 bytes | Original 128-entry terrain atan lookup, mapped to `0x61c000`. Conversion uses float32 ratio, fixed-point truncation and 127-scaled indexing. |
| Original rotation mode 2 | Matrix is `Rz(roll) * Rx(pitch) * Ry(yaw)`: apply yaw, then pitch, then roll. |
| `0x49b530` | Airborne transform update preserves angle values rather than resampling terrain beneath a carried object. |
| `0x477d50` | Pickup sets airborne state/target-directed velocity without resetting orientation. |
| `0x48ad10` | Carrier attachment computes/reexpresses a relative matrix through reparenting. This does not establish arbitrary pickup yaw reset. |

Retained evidence IDs: grounded/airborne dispatch `ev_f55437def1fdc24c83bdae8b160cf73827f032bbd72a77d922665923e49b1c67`; ground response `ev_8ab0fc2944e0fedc5bdbb420334f33f99543cac2a7755336584397a710607081`; airborne transform `ev_f4ecd9d585e0f770dbf1c1751a95fa8e4a1f2f25f7ed40259a8e45a09b39dc09`; pickup `ev_78033ba0adf81a56e44d134362df18dd784e8eda5dde53baad7c94cf95a4e07c`; carrier transform `ev_c2abae111206a05cd1426d932e8f7710f6c301a61a71591ebc15874ee73e7e52`. The five-sample helper and rotation construction were checked in retained disassembly, without inventing new analyzed-function IDs.

## Implementation and limits

`prepare-part-meshes.cjs` derives a local TNPMv1 cache: seven source models, two texture pages, original angle lookup bytes, 163,088 bytes total. Generated commercial-derived data stays excluded. The C++ mesh renderer rotates vertices in the original order and produces a coverage-masked, affine-textured cutout with a per-object Z buffer. Black remains opaque. Seven reusable dynamic slots avoid accumulating images; rasterization repeats only when angles change. Flat parts use their accepted pre-rendered yaw frames. Rendering and mouse picking share the same tilted cutout.

`world-alignment.h` reproduces footprint sampling and table-based angle conversion. `ContactPhysics` aligns terrain-supported parts, carries stack members along the base's rotated up axis, and preserves captured orientation under the level inspection carrier. Earlier sampled-displacement held rolling is superseded by the carrier correction below. Diagnostic turn controls still change yaw explicitly; compatible assembly inherits its base orientation. Reset restores original poses.

This is partial reconstruction, not original-runtime pixel/trajectory equivalence. The wrapper derives footprint bounds from yaw; original transforms can include pitch/roll bounds. Collision boxes remain yaw-oriented. Full tilted collision-bound propagation, original matrix rounding, face clipping/lighting, fully equivalent angular integration, detailed carrier animation and dynamic parenting remain unfinished. Synthetic angle ratios beyond the table domain are defensively saturated. Stack tilt propagation is an adapter for the existing approximate grouped tank representation.

## Adjacent objects

The reported stall reproduced with a tree next to taller wood, then again in a full-scene fixture by the wooden panels. Tree exit selection had checked trees but omitted solid props and other parts; a whole-position rollback could also undo progress against a neighboring surface.

Exit selection now checks the landing point and sampled route against solid props and settled parts. Anchored-prop contact resolves overlapping boxes over bounded iterations and responds along the separating face, rather than repeatedly restoring the entire old position. These contact geometry/solver choices are temporary approximations; recovered mass/restitution constants and the user-observed tree slide-off outcome remain separate. Independent crane pickups, sensor-only switches, terrain friction and water recovery remain in place.

## Build and inspect

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
Start-Process native-prototype/bin/tanktics-world.exe -ArgumentList '--alignment-test'
```

This starts the treads on a known Training slope and bypasses tutorial scripts. Right-click to lift/drop, WASD to pan and Shift+arrows to attempt inspection movement. Watch pitch/roll change on terrain, remain stable while dragging a captured part, and rotate during tree slide-off. A stationary carrier preserves its current orientation. R restores original source positions. `--physics-test` retains the usual source layout; `--training-test` retains tutorial controls/protection. These remain temporary inspection controls, not reconstructed original input.

Reproducible example capture:

```powershell
native-prototype/bin/tanktics-world.exe --capture-alignment native-prototype/world-research/tilted-tracks.bmp 0 9.4 40.6 0 0
```

Last argument 1 captures the same orientation while lifted. The command writes orientation/cutout metadata to stdout. Captures and reports remain local/excluded.

## Validation

The complete build and native contact/alignment results are recorded in PROGRESS.md. New coverage includes the previously failing tree/wood adjacency, 1,400 all-part drops at all 200 original tree locations with every original scene prop retained, and the earlier 400 isolated radar-tree fixtures. Native alignment cases cover signed table conversion, flat anchoring, matrix axes, all seven parts at four yaws, rendered picking, pickup orientation retention and malformed mesh caches.

The persistent alignment runner passed 2,385 checks across 168 captures: seven parts, four yaws, three signed/diagonal slopes, grounded and carried. Pitch/roll, projected bounds, coverage and opaque-black counts match the portable reference; 289,730 visible reference pixels match. Scene occlusion is allowed, so this is not an exact whole-frame comparison. Grounded and carried tread captures were visually inspected.

Additional development harnesses passed 1,008 tilted raster checks and 11 component-cache integration assertions. A 112-view zero-tilt raster comparison matched bounds/coverage across 310,763 pixels but had 23 palette differences from floating arithmetic; accepted zero-tilt images remain in use. These standalone harnesses are excluded local diagnostics. Existing component, crane, physical SDL input and Training regressions passed after integration; see the central record for counts. Manual comparison is still pending.

## Airborne rotation and slope reversal follow-up

Original0x49a3c0 derives pitch from signed Z velocity and roll from negative signed X velocity, normalized by the entity radius at+0x18a. Original0x483270 derives radius as max(abs(min/max X/Y/Z)), not a diagonal or speed limit. The seven cached radii are55705/39168/27904/55705/55705/49664/55705 in16.16. Angular helper uses original float32 scaling745654, mode2 delta*current matrix composition, arithmetic shift8 of input coefficients and original asin lookup for Euler extraction. Original sine/cosine-table rounding remains approximated by generated trig. Eligibility preserves entity0x80,0x20,0x800 and visible-node gates. Original0x402000 updates render visibility; the viewer approximates that using projected cutout/viewport bounds. Fine composed yaw is separate from diagnostic16-step turn and resets with the original pose.

Pickup0x477d50 writes velocity=(target-position)>>1. The pointer adapter uses half the displacement since the previous49ms sample for angular motion; it still teleports positions and releases with zero launch velocity. This is not full original pursuit, carry parenting, swing or throw momentum. Tree0x49e590 changes velocity only; original0x49e7b0 uses a3D normal from the visual tree origin. That full response remains unported: current canopy escape/side depenetration feeds recovered rolling while retaining anti-stall guards. The exact tree originY is derivable from cached height as groundY+ceil(3*collisionHeight/5), for future recovery.

Original low-speed snap occurs after downhill force and friction; original activation is separate (0x499f80). The adapter's permanent speed-only sleep was stronger than this. Unblocked active slopes now integrate through low-speed reversal; a0.14-unit sampled downhill route permits rest when terrain creases/edges or solid scenery oppose descent. Snap exemption on a continuously forced slope is an explicit adapter correction, not a recovered original exception. Static unlaunched original props are not automatically awakened. Incompatible dynamic part overlaps now use the existing portable separating-face correction; no original narrow-phase equivalence is claimed.

Evidence reused: forces/angular ev_fd27e672eba61803e525ece0dbda1a3fb8c350396c0207e4a7491a7f595ca6a0; activation ev_4834bdb9b8b5884b39b2b9b450994cb1c9a9e38f54eb388989394ffe6e6a97e2; matrix ev_a29cd4b04730bc7682bfb004524b065b0cef00534a52b2126493a57f6642cdc2; pickup ev_78033ba0adf81a56e44d134362df18dd784e8eda5dde53baad7c94cf95a4e07c. Radius, culling and tree-normal details were traced in retained disassembly; no new evidence IDs are invented.

## Carrier/crease correction (2026-10-16)

feature/carrier-dynamics supersedes the prior sampled-displacement rolling during steady carry. Original seeking is a free-body phase; capture parents the part and suppresses independent angular integration. The fixed-yaw inspection carrier now preserves captured world orientation during translation; free rolling remains after release and during tree slide-off. See CRANE-GRABBING.md for new evidence and incomplete original carrier transforms. Low-speed opposing-bank support also damps motion across a valley crease using material restitution, with bounded approximate contact geometry; the reference valley settles in30rather than34updates while retaining reversal/open-bank movement.
