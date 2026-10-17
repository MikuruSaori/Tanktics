# Training 1 trigger progression recovery

Step1 research, 2026-10-16. Active branch: `research/switch-gate-interaction`; accepted recovery point: `main` / `v0.3.8`. The native viewer is unchanged by this work. Its tutorial bypass remains in place. This document and the offline replay establish the prerequisites and actions needed for Step2 integration.

## Evidence and scope

The owned executable and archive remain hash-pinned by the existing inspectors. Training resource `L:24` has356 trigger records,19 named object references, eight condition opcodes and30 action opcodes. `scripts/training-triggers.cjs` derives a semantic report from the owned archive; `verifyHandlers` independently checks every used opcode's registration against original x86 push/call sequences in `0x4ba5e0`, rather than trusting a handwritten dispatch map. Generated reports, original strings, raw disassembly, captures and REA evidence remain excluded.

REA scheduler evidence: `0x4ba070` (`ev_628a5bccd8f2b7f7f61c4ff2928ef3d0e6cd300db502e7dc58653cc0e70376d1`); variable initialization `0x4bc960` (`ev_6acf8914d89f668e51d4740a907a223ebc36ad5e8ef358d20340ab432b15e8dd`); missing-text lookup `0x41ea10` (`ev_3fb7e0f9e74a8a3321c651da45a3100fa26415bacaaf7f46aa158b761aa1124b`). Other handlers are identified below and retained in local `training-progression-evidence.json` / `training-progression-snapshot.json`, alongside prior switch/gate evidence. Labels without provider function bodies were inspected as original x86 instructions in the retained disassembly; a label is not presented as recovered original source.

## Execution rules

Loader `0x434a50` initializes every trigger enabled; author IDs are metadata, while commands refer to zero-based record indices. The live trigger stride is0x172. Disable action18 sets bit1 of the target record; action17 clears it. Training uses inclusive range wrappers40/41 to enable/disable groups. Boot records2..15 disable later lessons before the scheduler reaches them in the same pass. There are no false-branch actions in this Training program.

`0x4ba070` visits records in index order. A flag set or later range enabled by one record can affect later records immediately in that pass. Self-disable does not cancel the remaining actions of that record. The engine also supports stop/jump controls, but this Training program does not use them; the offline replay does not implement unused opcodes. Mode1 uses short-circuit AND (`0x4ba170`), mode2 uses short-circuit OR (`0x4ba210`), and a record with zero conditions is true. Condition inversion is applied individually (`0x4ba1c0`).

Initialization clears32 boolean flags at `0x61d208` and64 integers at `0x61d298`. Training timers are separate from its level clock: seconds are converted by multiplying by executable double20.0 at `0x61f778`, then truncating through `0x448a80`. `0x4ba110` decrements enabled nonzero timer slots0..14 after all trigger records. Thus setting a timer to80 seconds and starting it produces1599 remaining updates at the end of that pass. Comparisons use exact equality to `seconds*20`, not elapsed host milliseconds. Input conditions can stop a timer, replace its value and restart it to skip a narration segment.

The engine initializes16 timer slots, but its update loop excludes slot15; Training only uses slots1..14. Timer-active byte15 shares the level-clock control byte `0x61d247`. Initialization `0x4bc9d0` leaves it zero. Actions42/43 stop/start the level-clock increment controlled by action23; they do not stop the tutorial timers. These handlers alone do not prove a global physics pause. Original input and simulation scheduling remain integration requirements.

## Conditions used in Training

| Opcode | Handler | Recovered test |
|---|---|---|
| 0 | `0x4bab50` | Named reference has been marked gone |
| 1 | `0x4bb180` | Boolean flag is nonzero |
| 2 | `0x4bae90` / `0x4baf00` | A tank owned by the specified player is linked into a two-cell spatial bucket |
| 35 | `0x4bb230` | Two integer variables have equal values |
| 36 | `0x4bb1a0` / `0x41f430` | Original input result has bit2 or bit4 set; exact native input hookup remains separate |
| 45 | `0x4bab70` | Gate controller terminal closed bit0x10 is clear |
| 46 | `0x4babc0` | Switch active bit1 is set |
| 85 | `0x4bc8a0` | Specified timer equals the supplied seconds times20 |

Bucket coordinates are coarse spatial-link queries, not pixel proximity to a button. Full original spatial membership, ownership and lifecycle are observations supplied to the offline replay; it does not manufacture them from treads or rendered overlap.

## Switch progression and consequences

The table is in lesson order, which differs from serialized switch order. World coordinates below are the original button anchors; prerequisite buckets cover two world cells each.

| Lesson / reference | World X,Z | Required progression | Original consequences |
|---|---|---|---|
| First switch /10 | 3,49 | Owned-unit count reaches1; construction flag1 enables records61..84; tank in bucket(1,24) | Record83 pulses switch10;84 sets flag2, stops timer2 and enables85..102 |
| Second switch /11 | 5,29 | Second lesson enabled; tank in bucket(2,14) | 101 pulses11 and releases protected half-tracks reference3;102 sets flag3 and enables103..143 |
| Sand switch /12 | 31,33 | First visit bucket(11,15), setting flag4; then bucket(15,16) | 130 sets success flag5, pulses12 and enables144..184; missing flag4 selects warning records131..143 instead |
| Snow switch /13 | 3,3 | First visit bucket(4,3), setting flag7; then bucket(1,1) | 171 sets flag8, pulses13 and enables185..205; missing flag7 selects warning records172..184 |
| Hill switch /15 | 51,3 | Hill lesson enabled; tank in bucket(25,1) | 205 sets flag10 and enables206..228;206 pulses15 and releases protected amphibious tracks reference6 |
| Timed gate switch /18 | 59,19 | Amphibious lesson enabled; tank in bucket(29,9) | 228 sets flag11/enables229..248;229 pulses18;233 opens gate1 during narration. At narration end, flag12/record249 enables repeatable250..256 |
| Beyond gate /16 | 59,37 | Visit either bucket(28,16) OR(29,16), setting flag21; then bucket(29,18) | 254 sets flag13 and enables270..284. 270 pulses16, closes gate1/reference7 and opens gate2/reference8;271 disables the preceding gate lesson |
| Flamethrower lesson /14 | 57,57 | Post-gate lesson enabled; tank in bucket(28,28) | 284 sets flag14/enables285..328;285 pulses14 and releases protected flamethrower reference5 |
| Final switch /17 | 35,59 | Final-route records enabled; required row-history flags18 and19 true; tank in bucket(17,29) | 335 pulses17, declares player0 winner and stops the level clock |

The initial construction test is record60 comparing integer63 (the player's owned-unit count field, read at player+0x10 by action59) with integer62 (set to1 by record23). It is not a hardcoded test for the three specific component records. The replay supplies the observed count; it does not simulate unit registration.

Sand/snow instructions describe changing track types, but the switch success predicates above check approach history, ownership and enabled lesson state. They do not directly compare a track subtype. The original terrain traversal and collision constraints make that approach meaningful. Substituting a track-subtype check for these source predicates would change the behavior.

During the timed gate challenge, record250 repeatedly pulses switch18 while its bucket is occupied;251 opens a closed gate when that switch is active and252 closes a not-closed gate when it is inactive. Record255 disables those gate-follow records once flag13 is reached. Merely arriving at the far switch without observing the corridor instead starts the warning branch256..269.

Final-route records330..333 use OR across buckets X16/17/18 at Z25/26/27/28, setting flags15/16/17/18 respectively. Record334 requires flags15 AND16 AND17 to set flag19. Record335 needs flags18 AND19. This is route-history verification; it does not directly test that specific tree instances burned. Original blocking trees and weapon simulation remain essential for the route's intended gameplay meaning.

## Variables and action coverage

Boolean milestones1/2/3 are construction/first/second-switch progress,4/5 and7/8 are sand/snow approach and success,10/11 are hill/timed-switch arrival,12 enables the timed challenge,13 marks passage through the gate,14 begins the flamethrower lesson,15..19 track the final route and21 marks the gate corridor. Flags6/9/20/23 and reused flag0 support warning paths. Flags22..31 gate narration-skip segments. These names describe observed usage, not original symbol names; some flags are reused, including flag3 in the amphibious-track destruction path.

| Actions | Meaning / original handlers |
|---|---|
| 10 | Mark named object for removal, `0x4bba60 -> 0x480190` |
| 13,14,15 | Set integer / set flag / clear flag, `0x4bba00`, `0x4bb750`, `0x4bb760` |
| 18,40,41 | Disable one trigger / enable inclusive range / disable inclusive range, `0x4bb4f0`, `0x4bbbd0`, `0x4bbb60` |
| 23,37,42,43 | Advance/set level clock and stop/start its running flag, `0x4bb5a0`, `0x4bb550`, `0x4bbc50`, `0x4bbc60` |
| 24,25,26,27 | Player/object/ground camera targeting and player-control mask, `0x4bb660`, `0x4bb680`, `0x4bb6c0`, `0x4bb720` |
| 38 | Declare winning player, `0x4bb5c0 -> 0x4a06d0`; player0 is success, player1 is the source failure path |
| 48,49,50 | Gate open/close request and switch pulse, `0x4bbc70`, `0x4bbca0`, `0x4bbcd0` |
| 51,52 | Protect/release named object using a wrapper, `0x4bbd00 -> 0x4871a0` and `0x4bbd30 -> 0x487a90` |
| 53,55,56 | Set timer seconds / start / stop, `0x4bbd60`, `0x4bbeb0`, `0x4bbf00` |
| 59 | Copy player owned-unit count to an integer variable, `0x4bb270` |
| 63,64 | Set/clear an object highlight, `0x4bc000 -> 0x440ce0`, `0x4bc0f0 -> 0x440d40` |
| 16,73,84 | Show text / reset then show text / play world sound, `0x4bb5e0`, `0x4bb620`, `0x4bc830` |

Initial records18..22 protect amphibious tracks, full tracks, flamethrower, half-tracks and the first switch. Action51 is not simply hide artwork: `0x4871e0` creates a parent wrapper, makes the child damage-immune, clears its solid flag and preserves old flags. Release `0x4874e0` detaches it and restores those flags. Wrapper appearance and restrictions are not in the native inspection build. Presentation, control, ownership, object removal and wrapper effects are logged by the offline replay as external actions, not falsely simulated.

## Source quirks retained for review

- Record247 disables261 rather than itself;346 disables328; their repeated behavior is preserved.
- Final warning337 requires both route flags18 and19 to be false. If exactly one is true, neither that warning nor success335 matches. This is a source predicate gap, not a proposed fix.
- Amphibious-track destruction336 enables failure records347..355. They initialize timer14, but355 tests timer1. An already-zero timer1 can declare player1 winner in that same pass.
- Record351 requests text66, while the recovered Training table has66 entries (indices0..65). Original lookup `0x41ea10` returns a null text pointer out of range; `0x41ea40` returns zero length. No invented message is substituted.

These are static/replay findings, not original-runtime observations. They should be compared with the original before any behavioral correction is classified; no modernization is introduced here.

## Reproduction and validation

From the repository root:

```powershell
node scripts/training-triggers.cjs
node scripts/test-training-triggers.cjs
```

The inspector emits excluded `native-prototype/world-research/training-trigger-semantics.json`, containing all records, handler identities, named references and flag set/clear/test relationships. The test runner verifies executable registrations and data identity, initialization, same-pass enablement, prerequisites, first-switch advancement, gate corridor OR behavior, both gate commands, route flags, original quirks and missing world-observation rejection. The replay executes script flags, integers, timer and enablement semantics; all world/input/lifecycle observations are caller-supplied, and external actions are recorded for Step2 adapters. At the Step1 milestone, native rendering, movement, audio and the executable were unchanged; the Step2 integration below supersedes that limitation.

## Native Training progression (Step2, 2026-10-16)

Active branch: `feature/training-progression`; checkpoint `checkpoint/training-trigger-recovery` preserves Step1. Main/v0.3.8 remain unchanged. Build with `native-prototype/build-world.ps1`, then launch `native-prototype/bin/tanktics-world.exe --training-test` from the repository root. Default launch also enables this mode; `--components-test` retains the explicitly bypassed inspection demo, including P.

The native interpreter executes the original356 records, flags, integer variables, timer comparisons, index-order enable/disable effects and source quirks. Real component groups supply unit counts and coarse bucket occupancy. Script actions now pulse switches, request either gate, release protected parts, remove named components, change lesson text and record the winning player. Timed-gate repeat/expiry and the corridor prerequisite run through the complete scheduler rather than a hardcoded gate connection. No menu progress/save state is awarded.

Press **G** to reset and build the initial tracks/engine/radar tank (three parts; the weapon remains protected). **T** selects a part, **Shift+arrows** moves its group in world X/Z, **F** stacks a loose part onto a compatible group at the same cell, **U** splits the selected group into grounded loose pieces, and **Q/E** turns it. Move engine/weapon parts onto a replacement track first, then add radar last. Protected parts reject inspection edits/stacking until released by the script. **R** resets the whole lesson. **Space** supplies a one-update narration-skip signal; it does not directly advance phases or set route flags. The first switch is X3,Z49 and the second X5,Z29. Merely visiting later switches cannot bypass their approach/route prerequisites.

Temporary approximations, not recovered controls or approved modernizations: G/U/keyboard manipulation, Space mapping to input bit2, SDL debug-font text overlay, whole-grid movement and grounding, radar-group ownership/counting, collision-bound bucket membership and immediate component removal. Script control-mask state is shown but inspection movement deliberately remains available during narration. Original protection-wrapper and highlight material animations are stored as state only; world sound actions are counted without playback. Camera actions select a one-time approximate focus, not original continuous follow/scroll; named treecam reference9 is retained but its focus is not rendered. Gate collision, crane/physics, powered movement, water traversal restrictions, weapon combat, original text layout/font and win/failure presentation remain unported.

The adapter runs one script sweep (including timer decrement), then applies queued switch pulses and gate requests per nominal49ms update. Original intra-sweep order and20-updates/second timer arithmetic are preserved; the exact original world-versus-script update phase and runtime slowdown/pause behavior have not been compared. Existing raster/shading/depth limitations remain. Text66 stays empty as recovered, and unexpected disable targets/failure timer references remain unchanged.

Validation commands: `node native-prototype/test-world-training.cjs`, `node scripts/test-training-triggers.cjs`, and `native-prototype/bin/tanktics-world.exe --self-test`. The native suite follows actual component occupancy through construction, prerequisite failures, both gates, final route/winner, timer expiry/closing, reset, protection, disassembly/removal and malformed caches. The independent JS/native trace compares all flags, integers, timers, timer-running bits, enablement, clock state and external actions at4055 successive updates. These comparisons validate the reconstruction against recovered semantics, not a running original game.

For reproducible local UI captures: `native-prototype/bin/tanktics-world.exe --capture-training native-prototype/world-research/training-intro.bmp 0 1` or `--capture-training native-prototype/world-research/training-first-switch.bmp 1 1`. Stage0 starts loose; stage1 constructs the three-part fixture and moves onto switch1. The final argument is the number of script updates after setup. Caches, original text, captures and trace observations remain excluded from Git.

## Tutorial target markers

The feature/tutorial-highlights continuation renders the script's highlight actions as the original six-frame downward arrow sprites, using action63's second operand. Earlier descriptions calling them material animations are superseded. Source selection, frame policy, renderer placement and remaining input/viewport limits are recorded in TUTORIAL-HIGHLIGHTS.md.
