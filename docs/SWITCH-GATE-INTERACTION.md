# Training switch and gate inspection

Step1 continuation: [Training progression recovery](TRAINING-PROGRESSION.md) maps all switch prerequisites, flags, timers and actions and provides an offline script replay. That research does not change this viewer's tutorial bypass; native integration is Step2.

Working branch: `research/switch-gate-interaction`, based on accepted `main` / annotated `v0.3.8` (accepted application `f9e883e`, acceptance record `679ecbf`). This adds an isolated, testable slice of Training switch scripts and gate motion. Visual/interaction acceptance is pending. It is not the complete Training tutorial or original tank movement.

## Recovered activation path

The earlier suggestion to implement generic switch contact detection is superseded by script evidence. Training uses condition opcode2, registered by `0x4ba5e0` to `0x4bae90`. This queries a two-cell spatial bucket through `0x4baf00`, requiring entity type2 (tank) and matching player ownership at private payload+0x10d. A loose component is type0 and cannot satisfy it. Bucket occupancy can become true before the tank origin reaches the exact drawn button center; there is no circular button-distance test in this predicate.

Action opcode50 (`0x4bbcd0`) sets bit2 at switch payload+2. This is a script pulse, separate from the switch's active bit1. First Training examples are trigger83 at player0 bucket(1,24) -> switch reference10, trigger101 at(2,14) -> reference11, and repeatable trigger250 at(29,9) -> reference18. `0x4ba4c0` loads named references as 40-byte names plus a four-byte entity identifier. The pinned table begins at level offset8888, has19 entries and ends before the existing trigger block at9747. References7/8 name gate1/gate2 with entity IDs11/16. References10..18 are the nine switches with entity IDs33..41; the last is spelled `swithch6` in the owned data. Its position is X59,Z19, not the switch beside the gate at X59,Z37.

Tutorial scripts include variable tests, enable/disable actions, messages and other prerequisites. Those are not executed here. Inspection enables each switch's occupancy demonstration directly, consumes the non-timed demonstration once until reset (matching the one-shot activation pattern, without reproducing all tutorial prerequisites), and uses repeatable occupancy pulses for the timed switch. These are explicitly temporary scope decisions. The generic recovered switch state transitions remain separate from this inspection routing.

## Switch states and artwork

Switch type25 constructor `0x486b80` stores mode at payload+0 and era at+1; loader `0x4304f0` copies a 16-bit duration from serialized record+32 to payload+3 and clears countdown+5. Training modes are `[1,1,1,0,1,1,1,1,2]`, with duration40 for the first eight and240 for the last. Update dispatch at `0x495430` selects:

- Mode0 (`0x495470`): consume pulse and turn on if off; it remains on.
- Mode1 (`0x4954a0`): consume pulse, toggle only when countdown is zero, set countdown to duration, then decrement it in the same update.
- Mode2 (`0x495500`): consume pulse; if off, activate and start duration. While active decrement a nonzero countdown, otherwise turn off. A pulse while already active does not refresh this countdown in this handler. Continuous repeatable pulses can activate it again after expiry; exact original script/update presentation phase has not been compared at runtime.

On function `0x486a30` sets bit1, requests sound4:0x40 and Stoneage animation84. Off function `0x486af0` clears bit1 and selects83. The green on artwork is `stoneswon`, atlas11:25 rectangle(0,0,63,33); the accepted red/orange off artwork and its nominal147ms/color clock are retained. The new slice uses a separate nominal49ms update clock for switches and gates. Original slow-frame/pause history is not emulated; audio is not yet integrated into this viewer.

## Timed gate connection and motion

Repeatable Training triggers251/252 test switch state via condition46 (`0x4babc0`) and gate state via condition45 (`0x4bab70`). Active reference18 plus closed reference7 requests action48; inactive reference18 plus not-closed reference7 requests49. Handlers `0x4bbc70/4bbca0` set open-request bit1 / close-request bit4 on the controller payload. The original predicates inspect the controller's terminal closed bit0x10, not an invented nearest-gate association.

Gate controller callback `0x495070` processes requests and updates in order. Open setup `0x495150` sets opening bit2 and selects leaf material animation9; close setup `0x4952e0` sets closing bit8 and selects animation8. Opening `0x495250` rotates model68 by -0x38 and model69 by +0x38 each update, increments position0..18 and finishes on the following update. Closing `0x495360` reverses the rotations, decrements position and marks closed on the following zero-position update. Thus the leaf angle reaches1008/4096 turns, approximately88.6 degrees, before terminal state changes. Original solid flag4 clears after position9 on opening and sets below position9 on closing. The inspection state machine retains that flag, but it does not enforce physical gate blocking against the temporary slide controls.

Preparation rasterizes all19 original angle steps for both leaves of both controllers; accepted posts and closed-pose artwork are retained. Gate1 operates through the timed switch connection. Gate2 stays closed because its command at trigger270 depends on tutorial progression that this slice does not execute. Original gate audio, leaf material animations, navigation updates, collision response and full per-face rendering are not ported.

## Use and validation

From the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
node native-prototype/test-world-interactions.cjs
& native-prototype/bin/tanktics-world.exe --components-test
```

Press P to reset/assemble the sample on the timed switch and frame gate1. It turns green beneath the tank and the gate opens. Move the sample away with Shift+arrows (four cells left is sufficient) and allow the remaining timer to expire; the gate closes. P restarts this demonstration. G restores the sample at the original first track position; moving it toward the nearby first switch demonstrates a one-shot activation. R resets all loose pieces, switches and gates. The overlay explicitly identifies the tutorial progression bypass and displays on-count / gate step. These shortcuts and movement are temporary inspection controls, not modernizations or recovered original input.

The occupancy adapter unions rotated component collision X/Z bounds for radar-owned assembled groups and tests the corresponding coarse buckets. This approximates the original spatial-link membership using currently available component state. It does not reconstruct carried-entity removal, general broad-phase updates, continuous physics, tank statistics, pathfinding or complete tutorial enablement. It does not stop sliding through closed gates, terrain restrictions or trees.

`--capture-interaction FILE.bmp SWITCH ON_TICKS OFF_TICKS VIEW` uses switch index0..8 and49ms simulation updates (each count0..1000); VIEW0 focuses the switch and VIEW1 frames the timed gate. It assembles and places the sample, advances occupied updates, moves four X cells away when OFF_TICKS is nonzero and advances departure updates. Water stays at capture tick0. Legacy capture modes intentionally exclude this simulation and retain accepted baselines.

Native checks cover ownership, activation, one-shot behavior, cooldown, timed departure, gate terminal/solid states, reset and malformed caches. The reference runner compares off/on/departed views of all nine switches and gate rotation/timer boundaries, including continuous occupancy expiry. Capture comparisons validate this portable implementation, not original-game runtime pixels. Existing mesh shading/raster/order and clock limits still apply. Derived `TNPI` cache, captures, disassembly and REA `switch-gate-evidence.json` / `switch-gate-snapshot.json` remain local and excluded from Git.

Next: user comparison of switch/gate behavior, then authentic tank/crane input and physics, complete tutorial prerequisites/trigger scheduling, second-gate progression, collision blocking, material animation and audio.

## Closer inspection contact (2026-10-16)

At the user's request the active viewer requires a switch center to lie beneath the yaw-rotated track collision footprint of a complete, grounded tracks/engine/radar assembly. Training switch buckets use this predicate; other approach/route buckets retain coarse occupancy. Original script records, prerequisites and timers are unchanged. Original condition2 uses coarse spatial buckets (4bae90?4baf00), populated from entity AABBs through485110; the tighter plate predicate is an explicit inspection adjustment, not recovered original behavior. Treads alone remain on a plate without activating it.
