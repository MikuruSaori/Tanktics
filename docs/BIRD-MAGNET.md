# Stoneage bird and magnet

## Shared original ground shadow (2026-10-22)

Both live levels use the same original shadow path.468090 selects style2 for constructor model73;4740a0 supplies the four-corner template at X/Z +/-179/256.474c90 scales it from the nominal body's X/Z bounds,474610 turns it with the root heading, and4748c0 samples each corner against terrain or an opaque water surface. The recovered liquid offset is360/256 on X/Z and281/256 on Y.4af190 uses terrain beneath specially blended acid; ordinary water gets its active liquid height.474740 selects original11:0 UVs64..96 by0..31 and flags804a, whose render slot4 is17:3.

The shared renderer draws this textured quad over ground/water before scene bodies, with no new collision actor or effect lifetime. It uses nominal model73 bounds through every wing frame. Smooth motion supplies the same display XZ as the crane; yaw retains the existing discrete original-clock presentation. The independently prepared local shared-carrier-shadow.bin contains only the original atlas/table plus strict header identity. Original assets stay excluded from Git.28 focused checks pass in shared and both source visits; shared/source/Training-opening lifecycle checks also pass. Full renderer sorting, fixed-point trigonometry, exact scanline rounding and palette RGB aliases remain portable limitations; no new original-runtime comparison is claimed.

Training cutscene visibility remains unresolved. Recovered command27/4bb720 changes the carrier input-mask bit80, and477430 suppresses movement from that bit. This evidence alone does not establish a draw-visibility change, so the port does not blindly hide the bird during every narration lock. The remaining presentation report is retained in PROGRESS.md. Local evidence: world-research/carrier-shadow-rules.json.

2026-10-19 source-level integration: the existing rig now initializes from Stone Age carrier record82, owner0/era0/control0 at XZ106,106. Loader4300e0 ignores the saved Euler fields;477000 supplies fixed initial flying-body height504480 and parent-bound alignment. The shared update then applies49be40's terrain clearance until pointer input uses the existing3.2-unit carrier adapter. Model/palette assets and visual animation code are reused; no cosmetic poses were added. Source runtime meshes share depth composition with live components. Full carrier flight/control and release momentum remain incomplete. See CRANE-GRABBING.md for lifecycle/evidence and PROGRESS.md for exact validation. Earlier visual milestone text below is historical.


2026-10-16. Development branch: `feature/bird-magnet`, based on accepted `main`/`v0.3.10` (application `d242407`). The animated visual rig is implemented for inspection; user acceptance is pending. Existing pointer pickup, carrier height, contact physics and tank driving remain in place.

The original stores these as polygon models in archive resource `12:1`, rather than an animated image or a skeleton. Model71 is the red magnet; models72–84 are thirteen complete blue-bird poses, with different wing geometry and sometimes different topology. Their textured faces use `11:21`. Positions are signed8.8 coordinates. `prepare-crane.cjs` preserves the existing static TNCR cache and also writes a local TNPM companion with14 meshes, original texture and angle table. Commercial geometry/textures and generated caches remain excluded from Git.

Saddle-color correction: after accepting the bird's motion, the user identified the saddle should be red. All13 bird poses have exactly three leading flat color102 faces, the same runtime instance-color markers previously recovered for the radar. Constructor `488b40` calls `4a0450` then `46ac60` to install the owning player's color. Player-color initialization `4a03b0` requests RGB(255,32,32) for color0; the Training palette red is index66, RGB(252,0,0). Preparation now applies the existing prefix-only `instanceColors` helper to cloned bird poses, leaving every other face, texture, vertex and coverage rule unchanged. This corrects omitted instance coloring, not opacity. Retained evidence: player-color lookup `ev_b776726783e2902c5f79878a599d2a97627a3445b950a4ef019647ed2833a92c`; color initialization `ev_88e996087de16a007c49439501763b1bb470e2c10ce3246a5768f387ad989e65`; marker replacement `ev_cd86917cdce765e89a0636f42ac1aa92aefd9739608240919824692bef847282`. A bounded local llvm-objdump read of `4719b0` confirms squared RGB-distance matching with eligibility filtering; this slice uses the Training red index, not a generalized player/palette allocator.

The original setup creates a bird (entity type10), an invisible carrier (type11) and a child magnet (type3). The bird follows the carrier's position; its lower bound meets the carrier's upper bound. Carrier yaw follows bird yaw+1024, while the magnet has another relative yaw+1024: net magnet yaw is bird yaw+2048. The bird banks independently; its pitch/roll do not bank the carrier or held part.

Direction/lean follow-up: the user confirmed the bird renders and requested verification of facing and forward lean. Constructor `488b40` explicitly selects rotation mode1 at entity+0x100 (`ev_7437baaf4596857c5c74e41b3b2995d78a333ad309e51092694e642fc553294b`). The retained rotation dispatcher `483bd0` (`ev_a29cd4b04730bc7682bfb004524b065b0cef00534a52b2126493a57f6642cdc2`) composes mode1 as Ry*Rz*Rx. The first visual build incorrectly reused the parts' mode2 Rz*Rx*Ry: yaw was correct but pitch could lean along a world axis or backwards after turning. The corrected bird renderer applies local pitch/roll before yaw. Source geometry confirms its beak points along local+Z, so atan2(X velocity,Z velocity) is the facing target. Original `49b780` closes a quarter of the heading error each update; it turns toward travel smoothly, rather than instantly matching direction during a reversal. Speed produces forward lean; heading error produces turn banking; stopping retains heading and levels the body. New regressions verify facing and nose-down lean in eight travel directions, stop leveling and wraparound near zero. Motion/angle rounding still retains the documented pointer-adapter approximations.

The executable's animation descriptor0 at `625230` has value27: thirteen frames and a loop flag. The table at `6246d0` contains `(model72, dwell1)` through `(model84, dwell1)`. Constructor `488b40` selects nominal model73, then animation initialization selects the first pose72. `49b740` advances one/two/three animation steps according to speed thresholds `0x6666` and `0xb332`; `41e450` advances frame/dwell state. The viewer applies this policy on its existing49ms simulation update.

Magnet activation requests transform animation4. Earlier notes called this a material animation; the transform consumer disproves that interpretation. Descriptor `[0,7,129]` selects seven looping frames with one update each. Matrices at `684040` have no translation or off-diagonal values: they stretch/squash the magnet along its local axes. Disabling bypasses the transform. No claw geometry swap or open/close joint was established.

| Matrix frame | X scale (16.16) | Y scale | Z scale |
|---|---:|---:|---:|
| 0 | 65536 | 65536 | 65536 |
| 1 | 72089 | 65536 | 52428 |
| 2 | 65536 | 65536 | 65536 |
| 3 | 58982 | 65536 | 78643 |
| 4 | 65536 | 65536 | 65536 |
| 5 | 63897 | 67174 | 63897 |
| 6 | 62259 | 68812 | 62259 |

These are static findings in the pinned executable SHA256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`, not observations of original runtime execution.

| Finding | Retained REA evidence |
|---|---|
| Era-specific bird model selector `480650` | `ev_86d1be33a7be88272b1c58642db8c6b4ef665209b9b96c987aa35bc3c1daf1e9` |
| Animation initialization `41e360`, table binding `41e230` | `ev_fe15ef48ec62c02139e7929ca0e0c36d7fcce617b90047e03d367eed418379c2`, `ev_5cfa2f5552c36ae08e62cca161b6493317d0bf4f9d8406785f928828bda58b42` |
| Pose table bytes and frame update `41e450` | `ev_6bcb2558e3c1171625e1a2d1564c167f7e5a853af157a5d8f0e7272048ba366f`, `ev_8a2848c44665310b81176cda24b702b256d203ea7fd653dce1ff745f7aef43a0` |
| Speed policy `49b740`, banking `49b780` | `ev_f85eeb5d120472f9da1bf657785c6b023b7d0384f4decca85698137c8f8a1697`, `ev_43d7d942e09f6fb048eb8c416564d208a7e00ba45e959701bbbbca4b52945a19` |
| Bird positioning `49b650`, carrier heading `49be40` | `ev_2ce346511a7d9613734e71e038ff2f9e9b18f89b0c917adf1a56dc6bcbb844cf`, `ev_1b7e7297725615a4e3631304d521712639e6c6a418d15f63de0be57ef168034f` |
| Magnet parent/relative yaw `48b200` | `ev_251656f9eedec775732fa467f1fe535c36cb03970178774b63cd355cb7e11712` |
| Magnet transform setup/update | `ev_74c0b8cfc44ceb4f227bffcc91575ea4a74b932b26ee5e6491ab079926c88130`, `ev_39cf8156860660cfbc639c85b488c41df9573ffe10538f83fca9aa26fa4ee8c4` |
| Matrix consumer `49a240` and seven matrices | `ev_7bf776ceb95aabff1f023cdac87b93a614485f1b972d1e43ad576a0c5b94f737`, `ev_3a1158cd9f01128c09dbfb0277a8f85d588b19a7c14201ab738d42f715374423` |

The Ghidra pseudocode for speed helper `41fc20` omits the x87 vector-square sum; retained disassembly confirms vector magnitude before integer square root. No banking claim relies on its shortened pseudocode.

Run `native-prototype/bin/tanktics-world.exe --tank-test`. Moving the pointer over the scene shows the complete bird/magnet rig. Right-click pickup/drop retains existing controls. Wing flapping continues at rest, with visual turning/banking during pointer movement; the magnet pulses while seeking/carrying. R/G/P reset its visual state alongside the fixture. `--capture-bird FILE.bmp TICK YAW [1]` creates a deterministic rig capture; optional1 carries the engine. Legacy captures intentionally retain their original static-claw fixture.

The original carrier terrain clearance is7.69775390625 units. This visual slice retains the accepted inspection carrier's3.2-unit clearance and attachment targeting rather than changing pickup physics. Pointer-derived displacement substitutes for original flight velocity; visual pitch/roll/yaw use the recovered quarter-error pattern with floating-point angle conversion and a capped estimated speed. Pointer visibility, flight acceleration, full original controls, persistent off-pointer flight, shadow/lighting, flight audio and exact fixed-point transforms remain incomplete. Magnet state follows this adapter's selected held/seeking part, rather than the complete original independent toggle/search state. These are explicit reconstruction approximations, not approved modernizations or a claim of final original-runtime equivalence.

Validation results and pending comparison are maintained in [PROGRESS.md](PROGRESS.md).

## Original electromagnet feedback (2026-10-23)

Native407070 selects bank4/sample54 at its original11025Hz whenever the class3 magnet's private byte1 is1. This includes armed searching and latched carrying. Spatial volume is halved, with15 subtracted if that half is at least16; native persistent pitch/volume/pan approach limits remain200/5/5 per update. The shared mixer retains eight sources, choosing nearest distance and preserving continuing stream identity. Pause silences those streams; resuming restarts current sources without changing simulation state. Toggle sample18 remains a separate one-shot at the button press.

Native477d50/477eb0 draws electrical ribbons while attracting a body, using four recursive subdivisions, shared-LCG jitter and occasional branches.46b2d0/46ae70 uses width0x1999, gray108/blue27 and draw6008 with17:2 blending. The port generates this procedural geometry during the shared crane update, caches it for render frames and retires it after latching. It does not allocate gameplay actors or colliders; rendering consumes no random values. The existing per-mesh sprite depth compositor is a portable approximation of native per-triangle sorting.

The combined executable's `--world-tank-audio-test` invokes actual SDL persistent-source playback, including the magnet, eight-source contention, pause, mute and switch-off. `--world-self-test` checks shared pickup/render lifetime and procedural geometry. See PROGRESS.md for validation and install status.

## Wingbeat audio (2026-10-16)

Original477430 dispatches Stoneage4774c0: play bank0 sample7 once when the animation crosses from frame<=7 to frame>7. There is no continuous flight loop. The earlier candidate4:92 belongs to477340 creating a scaled cloned-bird effect, not ordinary wingbeats. The adapter observes actual bird animation transitions, uses the existing positional sound callback, and resets history when hidden or reset. Full original listener, flight controls and effect triggers remain unfinished.

2026-10-16 audio balance: the original wingbeat sample and event timing stay intact. The SDL viewer applies a 0.6 per-bird playback gain after the user reported that wingbeats were too loud. This is an inspection mix adjustment, not measured original Miles gain or a new approved modernization.
