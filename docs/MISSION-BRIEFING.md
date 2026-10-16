# Mission briefing: original-build investigation

Research baseline: accepted `v0.2.0`. Branch: `research/mission-briefing`. This investigation does not change the native application or its compiled build.

## Result

**Briefing is an in-world sequence, according to the user's direct gameplay observation:** the game loads the 3D environment, overlays text, temporarily takes camera control from the player, and shows key objectives. This is original behavior to reconstruct, not a requested modernization. Camera/input ownership, scripted tour cues and the condition that returns control still need independent code/runtime verification.

The initial investigation incorrectly focused on a separate front-end briefing menu. The archive contains briefing-related labels, but its apparent briefing slot (`28:7`, following the campaign screens) is only two bytes, CRLF. No widgets81-90 occur in any of the 25 front-end resource slots. The original action-table initializer does not register Continue Brief, Restart Brief, Start Scenario or Exit Brief handlers.

The confirmed path from level selection instead validates progression, sets the selected scenario and enters scenario setup. During that setup, the original loads a per-mission text table. All40 such tables are present and parse successfully, containing601 strings total. First Training uses `33:24` and contains66 strings. These are instructional/objective text, including instructions conditional on gameplay actions; treating the whole table as one pre-mission briefing would not establish original timing or behavior.

The faithful reconstruction target is **scenario setup plus the in-world briefing sequence**: scripted camera control, objective presentation, text overlay, sequencing, and return of camera control to the player. First Training remains a useful bounded entry point, but its instructional messages should not automatically be treated as identical to every campaign briefing.

## Confirmed observations and evidence

Original executable SHA256: `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`.
Archive SHA256: `65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f`.
Static provider: REA/Ghidra12.1.4. The original executable was not launched.

| Observation | Evidence |
|---|---|
| Briefing labels occupy localization IDs81-90; candidate slot28:7 has no CDAT/PANL/FEND content; no matching widgets across all front-end resources | `scripts/inspect-mission-briefing.cjs`, byte/structure checks against the pinned archive |
| Level widget IDs map to a zero-based level, then call `0x414040` | `0x413ec0` decoded instructions, `ev_e6902497b76adfe3bbdbff9e04852b86bc6749a1fcea3de8f2a6291d7360e67b` |
| `0x414040` calls progression validator0x437bd0; on success it sets scenario flag+0x2d and selected level, then cleans up/fades the front end | `ev_eafae72853b3d9948bc6316db0096079be385f99108ebef902a4d31df8037adb` |
| Training/Time Trial bypass the sequential era level limit; era levels require selected level <= progress | `0x437bd0`, `ev_5c6968da0df352970ace08257ce22ead469ae6c6075f3d9e87eae850ee420148` |
| Front-end loop copies level/campaign to scenario fields and calls0x41f4a0 | `0x410f20`, `ev_788612db8074cea83a94d4b7c9193b0bff88a0a1144c889672430010809be5be` |
| Scenario setup loads level data, objects, triggers and messages before entering the game loop0x446ed0 | `0x41f4a0`, `ev_a6d6300ee2f5a15465838296b63b35c0b41fe60de0b409c35830c6ba8f04bc48` |
| Level archive selection uses the same campaign/level mapping as mission text | `0x4313c0`, `ev_9adc7ec953fdf24303d6a86219e0137b7aba920bd2a868f37192c283d12f0fd8` |
| Setup0x431780 calls0x41e8f0; that maps the scenario then loads text pool1 through0x41e760 | `ev_2ca33276f6c7ba2ed8bfc296d6160f8552099c77ba667bd8cfedbab2f8a51861`, `ev_c7383c7223c45bce010c24bc6d3016c65a136bc4fca91ee1dfb56dcdf26ff956` |
| Message loader uses count/byte headers followed by length-prefixed UTF-16LE strings, with four possible text pools and capacity1024 per pool | `0x41e760`, `ev_b0814b6ba176b230b5343c1cd25519f7ddc1e14795fa0fef317210ccb6cf0759` |
| English loader selects archive group33 (0x21); other language switches use groups31/32/34, absent from this particular archive | `0x4320b0`, `ev_f1c528d76d6a30e48fa67d1fe071eb17d9a1f1bd17ae68933badc1a16aa991a7`; archive inventory |
| Action table initialization clears1000 entries and installs no handlers for IDs86-89; corresponding initial data slots are zero | `0x412850` instructions, `ev_fd0406b1f3e322b69e2eb3c9ea2d05055558a4c5a3e17e90d142670129ccc0f3`; read0x637450, `ev_3aacb7e7ef8df191c3dbcd1ed5b2b3da4af7de6b3087c6cbf06cd98900636bff` |

The earlier removed/unfinished-briefing interpretation is withdrawn: the placeholder and inactive front-end labels describe unused menu material, not the absence of an in-world briefing. The user supplied the gameplay observation after the static investigation. It has not yet been independently verified in the original runtime; the static code and archive findings above remain valid.

## Campaign-to-text mapping

`0x437930` arithmetic was checked against decoded instructions (`ev_21146b37d89343d4e5255dd98b8f96cb9a9937b1c15c7a01b63a1c669205d2f7`). Indices below are zero-based internally.

| Campaign | Value | Levels | Text resources |
|---|---:|---:|---|
| Stoneage | 0 | 6 | 33:0-5 |
| Medieval | 1 | 6 | 33:6-11 |
| Modern | 2 | 6 | 33:12-17 |
| Future | 3 | 6 | 33:18-23 |
| Training | 4 | 8 | 33:24-31 |
| Time Trial | 5 | 8 | 33:32-39 |

The original chooses its mapping branch using the current scenario campaign global; callers normally pass that same campaign value. The research tool validates explicit campaign/level arguments rather than reproducing unsafe out-of-range indexing.

## Reproduce and inspect locally

```powershell
node scripts/inspect-mission-briefing.cjs
node scripts/test-mission-briefing.cjs
```

The inspector verifies executable/archive identity and writes `native-prototype/briefing-research/mission-briefing-inventory.json`. That local-only file includes source offsets, hashes, all mission text and screen/widget inventories. Raw REA evidence is retained beside it as `mission-briefing-final-evidence.json`; it is a cumulative research export and includes preceding menu investigations.

Validation: **60 research checks passed**, covering all40 message tables byte for byte, complete/unique campaign mapping, the placeholder and widget inventory, malformed/truncated inputs, unsupported build rejection, and all26 owned game-file hashes. No gameplay tests were rerun: native source, assets and executable were unchanged by this research.

## Implementation boundary and remaining questions

The next faithful step is to trace scenario-start triggers and camera ownership together: how player camera input is disabled, how scripted views visit objectives, which cues display/advance overlay text, and how camera control is restored. Also determine whether simulation pauses, whether skipping/restarting is supported, and how Training differs from campaign briefings. Text-table order by itself does not establish these behaviors. Scenario setup also depends on actual level/object state; it should not be replaced with an invented Start button and called faithful.

A future implementation should test the in-world camera/text sequence against original runtime observations, maintain the user's original progression locks, and leave the accepted slider modernization intact. A separate pre-mission briefing UI would require an explicit design decision and an entry in [the modernization record](MODERNIZATIONS.md).
