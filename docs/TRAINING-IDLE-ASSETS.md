# Training 1 idle objects

Accepted on 2026-10-16 as **v0.3.6**, application source `9566e0f`: the user confirmed placement/general appearance and then successful opaque-black correction. Main preserves this milestone; all earlier tags remain intact. Acceptance changes documentation only, with no new build/tests. Pending-acceptance wording below is historical and superseded. Rendering approximations and idle-only interaction limits remain.

Working branch: `research/training-idle-assets`, based on accepted annotated `v0.3.5`. Visual acceptance is pending. The viewer adds idle appearances of wooden panels, compound wooden gates and switches. These objects have gameplay roles in the original; this pass does not implement operation, collision, scripts, gate movement or switch interaction.

## Recovered records and assets

REA/Ghidra inspected the owned executable SHA256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`; the archive remains pinned to `65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f`. Static analysis only; the original executable was not launched.

| Training group | Records | Original construction | Visible idle objects |
|---|---:|---|---:|
| Reader `0x437180`, offset 5716 | 2 | `0x4303e0` → `0x486960` → `0x486600` | 8 gate components |
| Reader `0x437230`, offset 5780 | 12 | `0x430460` → `0x4861c0` | 12 wooden panels |
| Reader `0x4372e0`, offset 6164 | 9 | `0x4304f0` → `0x486b80` | 9 switches |

The two compound gate controllers are at X/Z `(58,33)` and `(58,42)`, beside the previously verified grove at X 50..54, Z 34..40. Their wooden tower/leaf models are a strong candidate for the user's reported structure, awaiting same-area original-game comparison. The controller itself has no visible mesh. `0x486600` generates four visible components per controller: model67 at -3.0999908447 units, model66 at +3.0999908447, model68 at -1.8999938965, model69 at +1.8999938965 along the rotated horizontal axis. Each component Y is the controller's sampled terrain height minus its own minimum mesh Y bound. Both Training anchors are integer coordinates on shape0 terrain; preparation rejects other anchor shapes rather than inventing general interpolation.

`0x4801a0` dispatches object type24 to `0x480860`: Training type0/variant0 selects canonical model64. Type25 dispatches through `0x4808e0`, selecting model70 for all nine Training switches. `0x4862f0`/`0x4864b0` and `0x480780`/`0x4807e0` establish the four compound component models. These model IDs are in Stoneage bank `12:1`, whose texture pages relocate by +21 into archive group11. Model70 is a placeholder mesh: the established sprite substitution maps it to sprite189, `SPRITE_TYPE_SWITCH_STONEAGE`. Its original atlas artwork is used instead of the placeholder triangle.

Panel/switch records hold flags at +0, three signed 16.16 position values at +4/+8/+12, orientation at +16..25 and constructor arguments at +28/+29. `0x485460`, `0x483bd0` and `0x4837f0` establish the copied orientation representation and Y rotation using the low12 angle bits. Training's supported cases have only Y rotation and rotation order0 or2. Mesh positions are signed 8.8 vectors, corroborated by `0x476240` shifting their bounds left8. Original source values remain in the local placement report; panel/switch Y is retained, without a second terrain anchoring step.

Switches use queue1; wooden meshes use queue3 (`0x4737f0`). Frame drain `0x46abf0` visits queues1/2, sorts queue3, then visits queue4. The accepted 200-tree cache is retained byte-for-byte. The added cache has a queue1 switch layer and a queue3 composite containing those same trees and twenty wooden meshes.

## Switch idle animation continuation

Accepted on 2026-10-16 as **v0.3.7**, application source `b814a4b`, after the user confirmed successful red/orange blinking. Main preserves the accepted animation and all earlier tags remain intact. Acceptance adds documentation only; no new build/tests. Pending-acceptance wording below is historical and superseded; nominal-clock and gameplay/rendering limits remain.

Current work is on `research/switch-idle-animation`, pending visual acceptance after the user's report of red/orange blinking. Original setup `0x486af0` selects sequence83 for Stoneage switches. Its three-byte descriptor at executable `0x686000+83*3` holds frame base606, two frames, three updates per frame and loop flag128. Animation loader `0x470150` enumerates individual frame rectangles in resource `20:0`; the named `stoneswoff` row starts after 606 preceding rectangles. Frames606/607 are atlas `11:25`, `(63,0,63,33)` and `(126,0,63,33)`. They differ in 108 pixels but have identical zero/transparency masks. The new `training1-idle-blink.bin` supplies the original orange frame; accepted red/front caches retain their data.

`0x47f000` advances the packed frame/countdown state and loops via `0x47f0d0`. `0x425bf0` updates it for renderable objects, through `0x425bb0` → `0x447080`. The game loop `0x446ed0` waits until at least 49ms has elapsed per update. Thus each color lasts nominally 147ms and the cycle 294ms. The viewer uses elapsed time at this nominal cadence, beginning red. Original slowdown, pause history and exact first displayed phase remain unverified. All nine start from the same idle sequence. This is recovered animation with a nominal preview clock, not a user-designated modernization; gate/switch gameplay still does not operate.

Interactive viewing includes the animation. Existing idle capture TICK values retain their 33ms water-clock meaning; switch phase uses `TICK*33` milliseconds. Ticks4/5 and8/9 straddle phase transitions, and the native self-test checks exact 146/147 and 293/294ms boundaries. New validation: 363 idle checks and 10,752,000 pixels across 35 captures passed; red startup is byte-identical to the accepted opaque-black grove control. Earlier acceptance and check counts describe the static milestone.

Evidence/snapshot: excluded `switch-animation-evidence.json` / `switch-animation-snapshot.json`. Setup/state selection: `ev_eae5f90047676fdc4679bc614d107dc0e3d7ab43c06e4d70d9f3c277faf96164`; advancement: `ev_2ed6b43014f56537db05c78cbf74044af50c5a3b7e3afe421fe500ae08b7d912`; atlas frame loading: `ev_8842cf2ba16643550ebb9e5a01495c78c3e16a627de01b7b99ea7d280a9a78d9`; object update: `ev_78fcb421d2c80b7f0cbe49ec41a3b1797665cb32550775791c70a66f5e6a75df`; loop timing: `ev_488ea7ee9fdda3f28aa533881c4c9653374554cba256ed4de53cf6678034f292`.

## Portable mesh rendering limits

Opacity follow-up (2026-10-16): user verified placement/general appearance and reported black areas appearing transparent. Mesh rasterization now retains binary face coverage independently from palette indices. Version2 idle caches carry both pixel bytes and coverage bytes; covered palette index0 draws opaque black, while uncovered bounds remain transparent. Trees and switch sprites derive coverage from their existing zero transparency key. Version1 tree-only caches remain unchanged. This corrects a reconstruction defect; it introduces no modernization. The grove comparison restores 10,401 black pixels with all other pixels identical; corrected opacity awaits user verification.

Model/texture choice, source transforms, compound offsets and queue classification are recovered behavior. To inspect these objects with the current fixed camera, preparation rasterizes their decoded meshes into local transparent indexed cutouts at scene scale. It uses affine texture sampling, a per-object Z buffer, unshaded palette colors and object-center sorting among trees. This is a temporary rendering approximation, not original-runtime pixel equivalence or a user-designated modernization. Original lighting/shadows, integer matrix/edge rounding, backface rules, per-face painter ordering, and exact interleaving of switches/water in unsorted queue1 remain unverified. Ground is precomposed as before; no terrain Z buffer was added.

## Inspection and checks

Run from the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
native-prototype/bin/tanktics-world.exe --inspect-at 1800 1040
node scripts/training-idle-assets.cjs
node native-prototype/test-world-idle.cjs
```

Normal interactive viewing includes idle assets. I cycles all 29 added objects; B retains tree views, N water views, Home starting framing. Existing capture modes preserve the accepted tree/terrain/water controls. `--capture-idle FILE.bmp X Y TICK` explicitly captures the added scene at a bounded camera/tick.

Generated inventory, caches, previews, captures and REA evidence remain excluded under `native-prototype/world-research/` and `world-assets/`. The initial visual inspection shows wooden tower/gate assemblies beside the grove and wooden panels elsewhere. User comparison remains pending. The final session validation counts are recorded in `docs/PROGRESS.md`; native capture comparisons validate integration against this portable renderer, not against a running original game.

Retained evidence: `training-idle-evidence.json` / `training-idle-snapshot.json`. Selected Evidence IDs:

| Observation | Evidence |
|---|---|
| Panel constructor `0x4861c0` | `ev_ef72e41e7890c0f6e32a5e77eeb69ec7f1dc88ac9ecae241a8048dbb8679ef31` |
| Panel model `0x480860` | `ev_158a00be4cedec38c5bb6df14a9d391209bf5cb4dd15f1508d92e9a084d25db8` |
| Switch model `0x4808e0` | `ev_caae42d228b8cae943ff674cc13cee427b90b90c83b3bac917c67970d1d7d3b6` |
| Compound assembly `0x486600` | `ev_fbe8cb0a65feeb56f8b0815ada1f29535dc86ca6b7f1e95a5f1b3faabcf32707` |
| Orientation `0x483bd0` | `ev_a29cd4b04730bc7682bfb004524b065b0cef00534a52b2126493a57f6642cdc2` |
| Y rotation `0x4837f0` | `ev_bbab6286828f32ee319acc7bf0c59648510275e525b7e4eda1b41e4a8c300248` |
| Bounds/units `0x476240` | `ev_9bb529103b916be1f70b1825a0821256cef062f2b218f752c0562e2592823b95` |
| Queue selection `0x4737f0` | `ev_c8ff967317662704f15d8b8c7e76ecac35f629c04b5de023bff1e04abe8b69eb` |
