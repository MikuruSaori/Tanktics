# Crane grabbing in the Training test

Working branch: `feature/crane-grabbing`. Annotated tag `checkpoint/training-progression` preserves `371ba57`, including the Step2 application at `ddea3f5`. The user verified the opening tutorial and considers that build generally correct; later lesson/gate verification is deliberately deferred while crane interaction is added. Main/v0.3.8 remain separate recovery points. No full-tutorial acceptance is implied by this checkpoint.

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
