# Training tank sounds

2026-10-16. Working branch: `feature/tank-audio`. User accepted basic activation/selection/driving; annotated `checkpoint/tank-movement` preserves application `c0ab36d` and acceptance record `ab52276`. User accepted the tank sounds after listening; saved on main as `v0.3.10` (application `d242407`). `v0.3.9` and earlier checkpoints remain recovery points.

Run `native-prototype/bin/tanktics-world.exe --tank-test` from the project root. Assemble tracks/engine/radar or press G. Listen for the ready response, select the tank with left-click, then left-click terrain to order movement. Engine sound starts with the movement order, changes pitch while running and winds down after stopping. Right-click removes radar and stops the engine, with the original removal response. R resets all playback and the scene.

## Original mappings

| Implemented tank action | Bank:sample | Recovered source |
| --- | --- | --- |
| Radar joins an assembly / unit ready | 4:77 | `48a0a0` calls response event10 |
| Select a tank | 4:67 | `440120` calls event0 when adding a selection |
| Terrain destination order | 4:70 | `43f0b0` calls event3 |
| Radar removed from assembly | 4:75 | `48aa20` calls event8 |
| Moving Stoneage track variants0..3 | 0:12..15, looping | `407070` dispatches by track subtype; navigation starts engine state through `4b2040` |

These are original PCM clips already in the182-clip local cache. No replacement audio or additional commercial payload is committed. Captured-part, assembly, switch, gate, impact and water sounds retain the accepted implementation. There is no invented separate engine-start or arrival clunk. The ready response is distinct from the movement engine loop; a newly assembled idle tank does not continuously run its engine.

Original responses use a dedicated centered channel, separate from eight persistent world sources and seven transient effects. `408550` maps event to sample `67+event`, queues up to five requests while busy, prioritizes lower event numbers and suppresses duplicate unit/event pairs. `4086b0` drains that queue. `4065a0` derives response pitch from sample4:67, with a per-unit level adjustment. Current Training units use the base level:11025Hz, volume80/127, centered pan64; no distance attenuation or random pitch jitter. Other original response categories and level progression remain unported. Re-selecting the existing selection is silent because the accepted inspection control does not implement the original deselection toggle/event9.

Engine requests use the original approximately32-unit Manhattan distance cutoff and projected pan, reduce attenuation volume by1/8 and compress values above30 toward20. `408060` derives playback rate from absolute force, with its asymmetric rise/fall and28400Hz ceiling. `4080e0` keeps matching sources playing and smooths playback rate by200Hz/update and volume/pan by5/update; `43df60` supplies the distance-change adjustment. Engine state has the retained15-update tail and800Hz/update decay toward1500 after movement ends. Removing radar cancels its persistent source immediately. Losing engine power alone does not fabricate a radar-removal response.

## Evidence and reconstruction limits

Pinned executable SHA-256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`; existing archive identity/cache bounds remain unchanged. This is static analysis, not an original runtime recording.

| Finding | Evidence |
| --- | --- |
| Ready callback | Retained `48a0a0`, `ev_f14c64ce67a5e73791574ab4179e0c26a1694d2d585ca508a346fc751c94e498` |
| Selection | `440120`, `ev_a186f284938bf0e41137d824913f1a1692ed8a3d8f1f1976406b7a12f97ca131` |
| Destination | `43f0b0`, `ev_6813b644f7c1aa16f609799ed7c2a36467626696d5d43bff53685ff88c92105a` |
| Radar removal | `48aa20`, `ev_8208df80dd3f393d693d5000326d80b4a0a425a824aa00364d4e79dfd8a5148f` |
| Response policy and queue | `408550`, `ev_d1162065293d9dd3597f1cb400b0b4bd5ce6419c2966f7ad4ab3e431a1b4f72c`; `4086b0`, `ev_8b90d4b687b46bf85bddb5c07ffa7d9d49cfb7f4bfbb3079015fcae4fc2b8274` |
| Response rate initialization | `4065a0`, `ev_e1493b0c0c99ba4b67d5f3e8ad494a28a608401ba4d35eb0e2aa906099eb5ec2` |
| Dedicated response channel | `43e000`, `ev_4fbda4921be0668111b859e0a04e90549541f99a107d621484fc2261301aab78`; busy test `43e280`, `ev_ed40f59ce6a67e2c4db4da9c6267727abf762404939acede2fa32744bd49ae94` |
| Engine sample selection, volume shaping and tail | Retained `407070`, `ev_78c2b1881d29a0db099473efad32919abe4d70d127ddbcfe94281cac07b0f240` |
| Movement starts engine | `4b2040`, `ev_41d615beb8b2286f9814800ff0d25f65b4c3a6fd1b809ba68948d3688eabdd14` |
| Engine pitch | `408060`, `ev_3582e47373ab682e349ef18484e2ad9e201831ba0b7d1ba05494daae9f3cce79` |
| Persistent channel matching/smoothing | `4080e0`, `ev_e10b69603b0e0d09c90509e12ff4a2a6e9bac59c0c561410f52dcdb8755e6d44`; nearest-source staging `407fd0`, `ev_b9d6bdbcd6baf8e532e13ee03dbf5a2a14d52aa0e25f9ce000b21b61cdff1319` |
| Infinite original loop setting and start | `43e360`, `ev_d187528c994a647c977bf03fa9bd4736412d23771229fc86a3829a9678edbc52`; `43e480`, `ev_b2897955c85a1eecfa4706183d97a057b7ab9cf959767e5dfd261dcde25adb8c` |
| Distance-change pitch correction | `43df60`, `ev_0ee590a488928cc6c7d8a1ddd62558d12e4da5d865ad5b8b67edd4e2b26dbe63` |

The Ghidra signature for `43e000` omits rate/volume parameters; its retained instructions and the callers' stack arguments establish them. No claim is based on that shortened signature alone. New local evidence/snapshot files are `native-prototype/world-research/tank-audio-evidence.json` / `tank-audio-snapshot.json`, excluded from Git.

The existing drive adapter has no exact original force accumulator. Engine pitch uses its recovered original policy with an estimated capped force from current speed error and assembly mass; precise throttle/traction/contact timing still depends on fuller driving reconstruction. Ready/removal transitions are observed at the49ms simulation boundary, while successful accepted selection/destination calls request their response directly. Already queued commands/readiness are cleared for a removed assembly to prevent stale responses; reset, mute and disabled audio discard pending requests. These lifecycle adapters and successful-command-only hooks are explicit approximations, not approved modernizations.

SDL streams retain PCM cursors across updates, wrap short stereo chunks without flushing, and use live frequency/gain controls. The bounded queue targets roughly80ms. Pan is applied to subsequent chunks; SDL resampling, device buffering and timing approximate Miles rather than reproducing its waveform. Source slots are keyed by the seven current component groups, within the original eight persistent-channel bound; the complete cross-entity nearest-eight allocator remains unported. There is no flying crane, combat, damage/death, experience/level, multi-selection, autonomous complaint or tutorial narration audio in this slice. No original-game recording or listening comparison is claimed. The user listened to the new build and accepted the sounds; this does not establish exact original waveform equivalence.

## Validation

```powershell
& native-prototype/bin/tanktics-world.exe --self-test
node native-prototype/test-world-audio.cjs
```

The audio runner compares all182 original clips byte for byte, validates caches, exercises actual WASAPI playback of responses and continuous engines alongside transient effects, and runs a real-time original Training tank through ready/select/order/travel/stop/radar-removal/reset. Persistent source tests cover wrapping, unchanged cursor on updates, queue bounds, pitch/pan/gain, mute/resume, stop/reset/source changes and missing/unavailable devices. Simulation checks cover original mappings, activation edges, engine start/wind-down, distance/pan, all four Training track variants, response priority/deduplication and no false radar-removal response on loss of engine power. Current counts and regression results are in [PROGRESS.md](PROGRESS.md).
