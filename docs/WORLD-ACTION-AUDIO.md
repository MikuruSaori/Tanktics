# Training action sounds

2026-10-16. Working branch: `feature/world-action-audio`. The accepted preceding build is preserved by annotated `checkpoint/carrier-inspection` (acceptance record e0a2843, application352c3f9). Main/v0.3.8 and existing checkpoints remain intact. The user accepted the sound-enabled build as the newest version, promoted to main as v0.3.9 (applicationf43cdb4).

## Recovered actions

These mappings come from the pinned original executable and archive, not replacement audio or an original-runtime recording.

| Implemented action | Original bank:sample | Trigger |
|---|---|---|
| Magnet activation/deactivation | 4:18 | Successful grab command / release, corresponding to original mode toggle477750 |
| Capturing a part | None separately | Original callback408ae0 is a RET stub; no invented pickup clunk |
| Successful assembly | 4:27 | Successful compatible contact49cc60 |
| Terrain impact | 4:24,23,22,26,25 | Materials0,1,2,3,4 respectively; strength from incoming vertical speed |
| Hard loose-part contact | 4:26 | Generic closing speed greater than1unit/update; tree incoming speed greater than0.5 |
| Ordinary water entry | 4:21 | First submerged transition; other water types use4:20 or4:19 as recovered |
| Floor switch activates | 4:64 | Off-to-on transition; no invented off sound |
| Stone gate starts opening/closing | 0:8 | Motion begins; no terminal clunk |
| Training script action84 | Supplied bank/sample | Camera-centered source, as recovered from4bc830/448710 |

Original477750 releases the load before the off sound.48ad10/48b0a0 contain no additional pickup/release sound request.47d2e0/47d330 control matrix transform animation (corrected by the bird/magnet investigation) rather than a looping magnet sound. All implemented sounds are one-shots. Continuous crane-flight sample4:92 belongs to the unimplemented flying-body effect path and is not fabricated for this static inspection claw. Diagnostic G/R/P builds and resets are silent; real resulting switch/gate transitions still sound.

## Playback and resources

`prepare-world-audio.cjs` reuses the established archive audio reader. Resources26:0..4 contain signed16-bit little-endian mono PCM;27:0..4 contain packed offset/length/rate records. Counts are20/21/18/24/99,182 clips total. Locally generated TNWAv1 cache contains3,043,522 unchanged PCM bytes and is3,047,910 bytes including metadata. The3000Hz common sample4:63 is preserved. Original files, caches, manifests, reports and recordings remain excluded from Git.

`world-audio.h` uses SDL3 on a shared output device. The recovered seven-voice pool chooses an idle voice first; when full, a nearer/equal-distance request replaces the farthest active voice and a farther request is rejected. Samples18/27/64/21 use half distance-volume;20 uses quarter volume;19/22..26 apply impact level and lower playback rate. Canonical magnet/assembly rates are retained. Other relevant requests use recovered alternating rate variation with an independent CRT-style audio RNG, leaving physics randomness untouched.

Distance attenuation uses ManhattanXZ distance with the original approximately32-unit cutoff. Pan uses original projected X-minus-Z offset and integer quantization. FX gain follows `floor(FXVOL*127/100)/127`, reading `native-prototype/native-settings.ini` at startup, default75 if unavailable. Existing menu audio is unchanged. Missing/corrupt audio or unavailable devices log and leave the viewer usable silently. R/G/P clear queued gameplay sounds along with their inspection reset.

## Evidence and limits

Same executable SHA256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`, archive SHA256 `65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f`.

New dossiers:4069a0 dispatcher `ev_b306b8a1f872eed9e4f3677af70b5989ca3b6e5eefb236e77961c8ed5ddf05f9`;43df80 attenuation `ev_900e770d7a560716bee6f64896e157c559fb6b29accdceda2de01553df57bcb0`;43dfb0 pan `ev_19e82e6ee901eebc1d25698b12ea23bbdb2848304189bfa70c1e9129087ab24a`. Dispatcher decompilation reports an unresolved jump table; its relevant case mappings, allocator,408870 rate variation, gate4951d0 and silent408ae0 were checked against retained instructions/table bytes, rather than treating the shortened pseudocode as complete.

Reused evidence: magnet `ev_79cbdd16360d480b6cae2d79b4601802dc2ecfe4512d45f2ce317173aae80ab6`; assembly `ev_6e1ed95beb005ab3d93a034541f54ad61eda30673dd04e7a7501ff4a828ad6b5`; terrain `ev_320764af8aa6722cd377a72d7a5f15ce094614ca6573392fca34067505e51c24`; generic impacts `ev_c8f1eeb43a09d98c736e126995a94bd775f64b29a3c52a9143b455420c7ff8d7`; tree `ev_a623e680929bdb3f5d359b6d24fb8249fc5909fd69e76489367af49d2571e807`; water `ev_bab3c8e287c26af3d0f81b6d7f88129b78af062e96c120019ba6ba598638475d`; switch `ev_cc9b52b7bc82f6509e34179bc508c43594c3d19d9db5533aae2349c7939a86fd`; gate motion `ev_9f56eb2e7d001477b71fa281f3e20576947ca1870feb4c27979eb1731d7ee595` / `ev_54dd396a49be124f8ee9bf3407669fbb0167df3b7f46bd15fa223048a257d5a9`.

This reconstructs action audio, with explicit adapter limits. Terrain impacts use descending airborne-to-ground contact to avoid support-solver sound spam; the original relies on different anchoring/contact order. Collision speed/geometry follows the existing partial solver. Camera listener position is estimated from this viewer's projection/terrain. SDL resampling, stereo pan gain curve and voice-completion timing approximate Miles; original seed/event scheduling and full policies for unrelated samples are not reproduced. There is no CD music, tutorial narration, powered-tank/combat audio or new modernization classification. Actual speaker output/original-game audio has not been recorded or compared by ear.

## Verification and listening

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
node native-prototype/test-world-audio.cjs
Start-Process native-prototype/bin/tanktics-world.exe -ArgumentList '--alignment-test'
```

The full build passes all existing native checks plus33 sound-event checks. Audio validation passes754 asset checks and601 native audio checks, including byte-identical PCM roundtrips, malformed caches, FX mute/gain, real WASAPI submission/drain for six representative action samples, bounded overlap/distance priority, queue reset, missing files and unavailable devices. Crane17 render checks/1,248,000 pixels plus42 legacy SDL inputs, physical SDL42 at three sizes and Training4058 cache/replay checks/4055 updates pass. Exact output waveform/speaker equivalence is not asserted. Further regression results are recorded in PROGRESS.md.

Listen for a magnet sound on grab and release, a short assembly sound on valid stacking, material-dependent landing sounds, and a splash on water entry. Gate/switch demonstration remains available with P and complete-tank movement. There should be no repeated switch sound while occupied or constant impact chatter from resting parts. Capture itself is separately silent in the recovered executable.

## Tank sound follow-up (2026-10-16)

The accepted action sounds remain in place. Feature/tank-audio adds a separate response channel and eight persistent streams for the implemented tank behavior, superseding the earlier powered-tank audio exclusion. See [tank sounds](TANK-AUDIO.md) for original mappings, retained engine rules, force estimation and new validation. Combat and tutorial narration remain unimplemented.

Bird wingbeats now use original bank0 sample7 on the recovered animation threshold crossing; see BIRD-MAGNET.md. No invented pickup sound or continuous bird loop is added.
