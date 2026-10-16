# Original Tanktics main-menu audio

## Result and preservation

Authentic archive samples now play through SDL3 in the native menu. No replacement sounds or additional menus were added. Before edits, **53 files** (source/build inputs, executable, runtime DLLs and original indexed graphics) were copied to `known-good-before-audio/`; its manifest hashes were rechecked. The backup executable runs from its own `bin/` with its own assets. Dependencies were reused; nothing was installed. All 26 original game files and all 26 working copies still match the original manifest.

## Confirmed source and event map

The menu-specific bank is **26:5**, offset **10,807,128**, size **103,924**; its index is **27:5**, offset **10,913,264**, size **84**. Seven little-endian records contain `<u32 relative_offset, u32 byte_count, u32 sample_rate>`. Offsets are relative to the group-26 payload, not archive start. All seven records are contiguous and exhaust the bank exactly.

| Event/sample ID | Confirmed use | Relative offset | Absolute offset | PCM bytes | Rate | Duration |
|---|---|---:|---:|---:|---:|---:|
| 0 | Button press | 0 | 10,807,128 | 6,338 | 22,050 Hz | 143.719 ms |
| 1 | Button release | 6,338 | 10,813,466 | 6,598 | 22,050 Hz | 149.615 ms |
| 2 | Present in front-end bank; not assigned to this menu | 12,936 | 10,820,064 | 13,006 | 22,050 Hz | 294.921 ms |
| 3 | Ordinary hover | 25,942 | 10,833,070 | 546 | 11,025 Hz | 24.762 ms |
| 4 | Rare hover variation | 26,488 | 10,833,616 | 9,790 | 22,050 Hz | 221.995 ms |
| 5 | Rare hover variation | 36,278 | 10,843,406 | 12,108 | 18,000 Hz | 336.333 ms |
| 6 | Rare hover variation | 48,386 | 10,855,514 | 55,538 | 16,000 Hz | 1,735.563 ms |

Each extracted `assets/audio/menu_N.wav` has a new standard 44-byte PCM WAV wrapper around **unchanged original sample bytes**. These filenames are prototype export names, not claimed original filenames. `prepare-audio.cjs` uses the existing verified archive parser and refuses different archive builds or conflicting existing exports. `audio-resource-inventory.json` preserves all source ranges, rates and hashes.

The original Miles setup at **0x43d900** sets sample type `(1,1)` and loop count 1 on the shared handle `0x66a664`. The corresponding Miles SDK constants identify signed 16-bit mono PCM (see [SDK header](https://github.com/CookiePLMonster/VBdec/blob/master/mss/mss.h)); the exact loader/player instructions and little-endian source bytes corroborate the interpretation. No ADPCM or other decompression is applied.

The nine loose files in `game/data/audio` are `stnwin.wav`, `stnlose.wav`, `medwin.wav`, `medlose.wav`, `modwin.wav`, `modlose.wav`, `futwin.wav`, `futlose.wav`, and `prtheal.wav`. Inventory includes hashes. The win/lose selections were previously traced at **0x43e6e0**. None is substituted for menu event IDs. The role of `prtheal.wav` was not investigated here.

## Original code evidence

Addresses below refer to the original x86 executable. Complete pseudocode/assembly and Evidence IDs are saved in `audio-function-evidence.json`, with full session evidence and snapshot saved separately.

- **0x412420 → 0x406570 → 0x43def0 → 0x432940** loads the dedicated front-end bank. `0x43def0` requests bank **5**, metadata size **0x54**, targeting PCM pointer `0x66a794` and record array `0x66a798`. `0x432940` reads groups **0x1a/0x1b**, or constructs front-end loose-file names in its alternative path. The archived data exists and is used by this prototype. Key Evidence: `ev_26f9e5f783857b153f8966594f6adf7e0913bef2af0bbd730358e0e5417f7354`, `ev_4d8e30e8db472bc6159a8827a5582ddd9b6f7542202335d7d0ea593e64bb2d18`.
- **0x4468c0 → 0x4064f0(4) → 0x43dcb0** separately loads style bank 4 before the front end. It does **not** establish the source of the UI sounds: menu playback uses the separate front-end pointer/records. This corrects the earlier provisional audio-bank attribution.
- **0x411a20** calls **0x4061f0(3)** when the hovered widget changes, excluding help ID 332 and types 16/8, subject to the original hover-suppression flag. Ordinary movement within a widget, blank space, the emblem and help strip produce no new hover request. Evidence `ev_852882a1106fc824d91eacbd74b421903ada112b2b9c8c217886262becf06b58`.
- Type-0 input **0x414f00** calls event 0 at **0x414f22**, after changed-left-down and pressed-image guards; event 1 at **0x414f45** on left release. Type-1 input **0x414e40** calls event 0 at **0x414e77 / 0x414e9b** for its two difficulty states; event 1 at **0x414eeb** after releasing a pressed state. Original raw decoded instructions are preserved in the earlier `main-menu-function-evidence.json`; UI hooks match these conditions without changing existing menu state/action logic.
- **0x4061f0** gates playback on enabled audio/SFX flags, then dispatches to **0x43e160**. The original initialized byte at **0x62404c is 0x32 (50)**: first 50 hover requests use sample 3. Subsequent hover requests have a `rand()%75==0` branch choosing `rand()%3+4`. While a special variation is playing, **all** UI sound requests return early. Playback-status helper **0x43e280** compares Miles status with 4. Key Evidence `ev_d034889e4db6af827ab5db279609075a9047685b28a32454dc616608cd8606a5`.
- **0x448a50** implements the CRT random recurrence `seed=seed*0x343fd+0x269ec3`, returning `(seed>>16)&0x7fff`. This recurrence and selection rule are used; identical random sequences are not claimed because original seed and unrelated random draws differ.
- **0x43e160** ends the existing shared sample, sets the indexed playback rate, sets address=`bank+offset` and indexed byte length, pan **64**, volume **100**, then starts once. Assembly was checked as well as pseudocode. Thus ordinary sounds **interrupt**, rather than mix with, the previous UI sound. Evidence `ev_8007e820e68008444bf866c432f44a80545bbbb1e25c06b58ae93ed9fb4b2327`.
- **0x406150 → 0x43dbc0** converts FXVOL percentage to master volume `floor(percent*127/100)`. Original `tank.ini` has FXVOL=75, giving 95. Prototype stream gain is `(100/127)*(95/127)` to approximate the recovered sample/master volumes without amplifying the original PCM files.

## SDL implementation and tests

`menu-audio.h` owns one SDL3 playback stream, preloads seven validated WAVs, clears the pending stream on ordinary replacement, changes the input sample rate to each original rate, queues/flushes one sample, and lets SDL convert to the output device. No SDL_mixer, new codec, DLL from the original game or additional dependency is used. Playback requests are issued at the existing menu input events. Missing/corrupt files return false and log a warning; the menu continues silently for those events. Failure to open an audio device also leaves the menu usable. SDL stream usage follows the [SDL3 audio API](https://wiki.libsdl.org/SDL3/SDL_OpenAudioDeviceStream).

`audio-tests.h`, `test-audio-assets.cjs` and `run-audio-validation.cjs` provide reproducible checks:

- **28 existing menu behavior checks** and **6 sound-event hook checks** pass.
- **112 audio checks** pass: all seven WAVs load; same-format SDL stream conversion returns exact PCM; first-50/rare-hover/blocking policy behaves as recovered; actual Windows **WASAPI** playback accepts and drains all seven clips; ordinary replacement interrupts the shared voice; invalid IDs, malformed WAV and missing files fail safely.
- **20 source/integrity checks** pass: all **103,924** exported PCM bytes match the archive; bad offsets, bounds and rates are rejected; known-good backup, previous graphics, originals and working copies retain their hashes.
- Audio-enabled and deliberately unavailable-device capture runs both exit 0. All **ten BMP captures are byte-identical** to the five previous known-good captures. Reports: `audio-validation-results.json`, `audio-visual-regression.json`, `audio-asset-test-results.json`. Expected missing-file warnings are retained in test stderr, not treated as unexpected runtime failures.
- Rebuild completes without reported compilation errors/warnings. The updated interactive process launched with a valid window handle and empty startup stderr; see `audio-interactive-launch.json`. The original executable was used only for static analysis.

## Limits and manual verification

Normal hover, press and release are positively identified and integrated. Samples 4–6 are confirmed rare-hover choices, though their sound descriptions have not been assigned by ear. Sample 2 is exported/tested but deliberately has no new menu trigger. No CD soundtrack/music or additional menu was reconstructed.

SDL resampling, device latency, gain law and stop-buffer behavior can differ from Miles/WinMM. Special-variation suppression uses the source duration on SDL's monotonic clock, rather than original Miles status; device-buffer tail timing can therefore differ slightly. Actual speaker output has not been recorded or judged by ear. FXVOL=75 reflects the saved original configuration; a dynamic options/volume UI is not added. The original suppression flag for programmatic hover changes is not separately reproduced because those other screen transitions are not reconstructed.

Manually test hover across buttons (a very short tick), press/hold/release, both Standard/Tough directions, dragging off a pressed widget, and Exit N/Y. After 50 hover entries, occasional longer variations should occur; other UI sounds should be suppressed until the variation ends while visual interaction remains responsive. Confirm the selected Windows output device and listen for unwanted overlap, clipping or latency. Missing samples should produce warnings and silence, never generic substitutes.
