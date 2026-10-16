# Training contact physics working slice

2026-10-16. Active branch: `feature/world-contact-physics`. Annotated `checkpoint/crane-grabbing` preserves `7c28fb1`, including the user's verified crane checks and the unresolved incompatible-landing response. Main/v0.3.8 and earlier checkpoints remain unchanged. This working slice awaits user comparison.

The seven Training parts now fall with recovered gravity/drag, collide with one another, attach in compatible order, and receive impulse/separation when assembly fails. Radar release onto bare treads remains allowed; contact pushes the incompatible parts apart. Terrain landing uses a separate recovered fractional height query and material restitution. Existing accepted static object placement is unchanged. Twelve wooden panels, four gate posts, nine switch collision shapes, two gate-controller planes and 200 scenery trees participate in the portable contact adapter. Closed gates block movement; their existing recovered animation threshold removes blocking when open. Wood and posts remain anchored. They have not been made grabbable.

Fresh loose parts entering ordinary Training water sink toward the terrain bed and remain recoverable. This includes loose amphibious treads: their serialized flags do not enable buoyancy. Water entry/exit state and increased drag are represented. Splash/audio, damage, destruction, powered tank behavior and the assembled amphibious tank's derived flags are not implemented. Do not infer assembled-tank water behavior from these loose-part checks. Underwater artwork still uses the existing scene compositor; original water occlusion/effects are unresolved.

## Evidence and classifications

Original executable SHA256: `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`. Analysis is static binary evidence, not a new original-game runtime comparison. Local excluded records: `native-prototype/world-research/world-contact-evidence.json` and `world-contact-snapshot.json`.

| Original entry/resource | Recovered behavior used |
|---|---|
| `0x49a3c0`, `0x49ae00` | Gravity `0x2000` (0.125/update), velocity integration and speed-dependent drag; ordinary water drag `0x1999` versus air `0x666` |
| `0x49c860`, `0x49ca20`, `0x49cc60` | Dispatch and compatible assembly before failed-contact response |
| `0x496130`, `0x496660` | Line-of-centers mass impulse, restitution `53083/65536`; kinematic effective mass multiplied by 256 |
| `0x496920`, `0x4a8200` | Failed part assembly adds upward/outward `0x1999`; coincident XZ centers use two original LCG draws for separation |
| `0x49d9b0`, `0x498d30`, `0x499050` | Bottom/terrain contact, ground anchoring and normal restitution |
| `0x4ae290`, `0x4ab1f0`, `0x4ab900` | Fractional 32-by-32 subcell query, 47 terrain shapes, diagonal tie branches and surface material |
| `0x49dad0`, `0x4a8560` | Collision-water grid from region cells plus outline; submerged when bottom is below the cell's nonzero water surface |
| `0x49dcf0`, `0x49df60`, `0x49f2c0` | Water state entry/exit; fresh type-0 private state `0x10000` does not enter the loose-part removal/reset branch |
| `0x4861c0`, `0x4862f0`, `0x4863f0`, `0x496e40` | Anchored panels/posts; invisible gate-controller collision plane; closing push along local negative Z |
| `0x49e410`, `0x49ea80`, `0x49e540` | Lightweight tree grid contacts, position restoration, loose-part damped reflection and distinct tank path |
| Archive `4:0`, loader `0x4330b0` | Model mass table: tracks 5, engine 2, radar 1, weapon 4 |
| Archive `9:0` | Seven terrain friction/restitution pairs; this slice uses restitution |

Useful retained evidence IDs: failed-assembly response `ev_41e1db02692f7545be0094f44425a0bc9ada2bb55c8f66433e0265dca7750cc7`; terrain response `ev_320764af8aa6722cd377a72d7a5f15ce094614ca6573392fca34067505e51c24`; water entry `ev_bab3c8e287c26af3d0f81b6d7f88129b78af062e96c120019ba6ba598638475d`; fresh-part water callback `ev_c10b1addc70e0ff3b5b850544a674a42fb04020147f0273ad66377f6366e5000`; scenery query `ev_9226b70375947b27733a1f24047dba5e70dce827da3ab243a0bbda88fbe5b8a1`.

The force constants, mass source, assembly-first dispatch and ordinary-water survival are recovered behavior. The adapter remains a partial reconstruction: yaw-oriented box overlap replaces the original sphere/box hierarchy; penetration restores the old position rather than the original bounded half-step search; slope normals use finite differences instead of original slope tables; tree radius/search ordering, group response, movement and contact iteration are approximations. Low-speed resting on an anchored prop top also uses a temporary support snap. Terrain friction, rolling/rotation, contact damage and original fixed-point rounding throughout the complete solver are unfinished. Deterministic separation RNG starts at zero for inspection; the original runtime RNG history is unknown. There is no claimed original-runtime pixel or trajectory equivalence.

The existing right-click crane targeting/carry and Shift+arrow movement remain temporary inspection controls. Physics now preserves fractional positions; switch occupancy and targeting follow those offsets. Shift movement samples the path against parts and scene obstacles, but does not implement powered driving. F/U/G remain diagnostic shortcuts. Legacy automated visual captures intentionally retain the earlier isolated fixtures; new physical assembly is checked separately through `--physics-input-test`. No new modernization is declared.

## Build and inspect

From the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
Start-Process native-prototype/bin/tanktics-world.exe -ArgumentList '--physics-test'
```

Right-click to grab/drop, move the mouse to carry, WASD to pan, N to cycle water views, I to cycle props, T to select/focus a part, and R to reset. Shift+arrows attempts inspection movement against scene contacts. `--physics-test` bypasses tutorial progression; `--training-test` retains tutorial controls/protection. The contact HUD reports contacts and submerged groups. Only one part can be carried, and another pickup waits for the released part to settle.

## Validation and next work

The new native scenario suite covers invalid radar/track separation, compatible construction, fractional terrain landing, water entry and crane recovery for engine/amphibious treads, anchored prop/tree blocking, gate threshold passage, mass/RNG/impulse reference cases and malformed caches. The terrain suite checks 106,572 conditions across all 48,128 subcells. Its original fractional query differs from the older integer placement helper at ten of 47 shape origins; accepted static placement is deliberately preserved. These are static-transcription and adapter checks, not an original runtime comparison.

Next: user comparison of drops and water recovery; recover original narrow-phase/penetration and slope/friction response, then prop-specific effects and assembled-tank terrain/water behavior. The later deferred tutorial lessons also remain pending. Do not broaden to destructible/grabbable wood or assume destruction rules without evidence.
