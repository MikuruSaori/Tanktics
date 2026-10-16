# Sound Options: original implementation and native reconstruction

## Outcome and preservation

**Native usability update (2026-10-15):** the working branch `feature/slider-drag-capture` deliberately extends the reconstructed held-input behavior. Pressing either knob captures that slider until release, focus loss or screen change. Dragging now follows horizontal pointer position even above/below the original hitbox or across the other control; release cannot activate the underlying track or return button. The original center alignment, clamping, percentage formulas, arrow actions and track clicks remain. The original executable evidence below describes the earlier hover-dependent implementation and is retained as provenance.

Main Menu → Sound Options → Main Menu is implemented using original resource **28:11**, `data\fe\soundopt.iff`. FX volume adjusts the existing SDL stream immediately. Music volume retains its original control geometry and stored value, but no CD music is available in this reconstruction. No other screen or gameplay was added.

Before changes, **114 files** were copied into `known-good-before-sound-options/`, including source, executable, DLLs, assets, prior reports and captures. Its `manifest-backup.json` hashes all copied files and was rechecked. Dependencies remain local and unchanged. Existing REA evidence and original game files were not edited. Integrity checks confirm all 26 original files and 26 working copies, plus 97 earlier project files, retain their hashes. Native source/build files and progress documents were updated as requested; earlier evidence is supplemented by new files.

## Resource structure and artwork

28:11 starts at archive offset **19,075,842**, with **613,420 bytes**. Its PANL is at relative offset 12, with a DATA descriptor `(0,0,640,480)` and 307,200 indexed BODY bytes. Palette is **25:0**, RGB6 components shifted left by two. Original index zero controls transparency; RGB black is not used as a substitute transparency test.

`prepare-sound-options.cjs` reuses the existing archive parser, chunk reader, panel decoder, palette conversion and PNG writer. It exports a base panel and **34 widget images**, as raw indices and PNG views, into `assets/sound-options/`. It does not alter the established graphics tools or main-menu asset exports. `sound-options-structure.json` records original descriptor words, source offsets, padding and hashes. BODY storage is rounded to four bytes; image copies use width×height, including the 58×41=2,378-byte knob in a 2,380-byte BODY.

| ID | Type/list | Role | Original x,y | Size | BODY images |
|---|---|---|---|---|---|
| 101 | 4/FEND | Music knob | 291,178 | 58×41 | 2 |
| 102 | 5/FEND | Music increase | 468,181 | 34×34 | 3 |
| 103 | 6/FEND | Music decrease | 139,181 | 34×34 | 3 |
| 104 | 7/NEND | Music track | 186,178 | 266×41 | 2 |
| 105 | 4/FEND | FX knob | 291,262 | 58×41 | 2 |
| 106 | 5/FEND | FX increase | 468,265 | 34×34 | 3 |
| 107 | 6/FEND | FX decrease | 139,265 | 34×34 | 3 |
| 108 | 7/NEND | FX track | 186,262 | 266×41 | 2 |
| 109 | 0/FEND | Cross/return button | 278,335 | 82×74 | 3 |
| 332 | 8/FEND | Help strip | 90,424 | 466×40 | 1 |
| 110 | 16/FEND | Animated music emblem | 250,17 | 142×142 | 10 |

The stored knob x=291 is replaced during screen setup. At the saved configuration's 75%, both knobs start at **x=342**. The same 640×480 logical canvas, letterboxing, event-coordinate conversion, palette and original magnet cursor are reused. Type-16 animation reuses the nominal 75 ms timer logic.

The existing front-end renderer **0x4109f0** draws the generic list before the FEND list; hit testing **0x410dc0** checks FEND first. The prototype draws tracks first, then FENDs in reversed file order: **110,332,109,107,106,105,103,102,101**. The two nonoverlapping tracks are visited 108 then 104; their relative ordering has no visible effect. Inclusive original hitboxes remain `x..x+width`, `y..y+height`, including dynamically positioned knobs.

FEND type-0 return uses normal BODY0, nonzero hover BODY1, pressed BODY2. Knob hover uses BODY1 over the underlying track. **0x412030** explicitly restores type-4 knobs through the transparent redraw path **0x412200**, unlike normal opaque button restoration; this was checked and implemented. Type-7 tracks are excluded from hover overlay drawing by **0x411d00**. The inspected type-dispatch table does not install ordinary press-state handlers for types 4/5/6/7, so unused third arrow images are exported without inventing a pressed animation.

## Navigation and control evidence

Most Sound Options handlers are labels rather than Ghidra-defined functions. They were checked using raw decoded instructions where pseudocode was unavailable or lost x87 calculation details. `sound-options-function-evidence.json` preserves Evidence IDs and complete selected pseudocode/instructions/assembly. `sound-options-analysis-evidence.json` and `sound-options-analysis-snapshot.json` retain the full updated REA/Ghidra session. Addresses refer to the original x86 executable.

- **0x412ce0** is the main-menu Sound Options action. Raw instructions load screen **11** through **0x410e80**, construct the Music control tuple `[101,102,103,104]` and FX tuple `[105,106,107,108]`, and call **0x4137d0** to redraw their tracks and knobs. Saved prior label evidence is also in `../main-menu-function-evidence.json`, under its historically named `loadAction` collection.
- Initialization at **0x412d5f–0x412db9** reads Music volume `0x66ae20`; **0x412e2b–0x412e7a** reads FX volume `0x66ae1f`. The double at **0x61f4e8 is -0.01**, giving knob x=`186 + trunc(208*percent/100)`. The sign was verified from executable bytes; it must not be inferred from the apparent subtraction instruction alone.
- **0x412850** installs ID109 action **0x4133d0**. This handler frees the slider tuples and reloads main screen **0** via **0x410e80**, then fades in. The cross therefore returns to Main Menu, despite localized help text **109 = EXIT**; it does not close the program.
- **0x4135d0** installs increase handlers **0x413600 / 0x4136e0** for IDs102/106. **0x413970** installs decrease handlers **0x4139a0 / 0x413a60** for IDs103/107. Type dispatch at **0x414990 / 0x4149c0** invokes them on left release. There is no invented arrow auto-repeat.
- Increase/decrease move the knob by **floor(266/58)=4 pixels**, clamped to **186..394**. **The original formulas differ**: increase reports `trunc((knobX-186+58)*100/266)`, while decrease reports `trunc((knobX-186)*100/266)`. For example from x342, increase gives x346/value81; decrease back to x342 gives value58. This surprising behavior is confirmed in assembly and intentionally preserved, rather than replaced with a conventional slider percentage.
- **0x413b20** installs track-release handlers **0x413b50 / 0x413b80** for IDs104/108. They set the knob's left x to the mouse x and call the increase handler, including its four-pixel increment, clamping and formula. A click at x250 gives knob x254/value47. Track clicks are not replaced with center-to-pointer dragging.
- **0x414b10 → 0x414b30 → 0x413bb0** dispatches held-left input for knob IDs101/105 to **0x413be0 / 0x413ce0**. These align the knob center with the pointer, clamp left x to186..394, and report `trunc((knobX-186)*100/208)`, reaching 0..100. They only update when x changes. The prototype polls held-knob updates at nominal 20 ms, matching the front-end loop interval. No separate widget capture is established by the inspected path; dragging requires the current hit widget to remain the knob. Very fast pointer movement can leave it.
- The global callback flow **0x411a20 / 0x411c30** and same authenticated UI sound bank are reused. Hover entry produces event3 except the established exclusions. FX arrow/track routines explicitly preview event0 before applying the new gain (**0x41376f / 0x413acf**, or the track route through increase). Music arrows do not acquire invented click sounds. Dragging neither channel adds a preview absent from the inspected drag routines. Return uses original type-0 press/release sounds.

## Audio channels and persistence

**0x406150** converts FX percent0..100 to digital master volume `floor(percent*127/100)` and calls **0x43dbc0**, Miles digital master volume. The existing sample gain100/127 remains; the SDL stream gain is now updated live using `(100/127)*(floor(percent*127/100)/127)`. Zero mutes the stream; existing menu effects retain their original assets, single-voice replacement and rare-hover policy.

**0x406100 → 0x40e390** controls Miles **Redbook/CD audio**, separately from digital sound effects. The latter has an additional five-unit reduction for one specific track when volume>5. No CD tracks are supplied to this prototype. Music volume therefore changes/stores the original numeric state and artwork position, while producing no music or misleading generic preview. No unsupported toggle, mixer category or synthesized music is added.

**0x41f070** reads `SOUND/FXVOL` and `SOUND/AUDIOVOL` from `TANK.INI`. **0x41f2a0**, called by cleanup **0x446c40**, writes these fields via **0x428850**, then closes/flushes the configuration with **0x428780**. The Sound Options return handler itself has no configuration write. The original file contains both volumes75.

The native application starts at75 unless its own **native-settings.ini** exists. It saves the two values on normal shutdown/window close, and retains them on screen return. This deliberately relocates persistence into the prototype directory; it never writes original or working-copy `tank.ini`. Missing/invalid/out-of-range settings safely retain defaults. Tests use separate fixture files under `tests/`, not the user's native settings.

## Text and validation

Localized strings101–110 and332 come from the saved original UTF-16 localization resource33:40, generated into `generated-sound-options.h`. Help retains original labels such as MUSIC VOL SLIDER, FX VOL UP, EXIT and SOUND OPTIONS MENU. As before, rendered help uses the **clearly marked temporary SDL debug font**, not original NEWHEAD glyphs. Embedded artwork text, arrows, knobs and title graphics are original.

Final build exits0 with no reported compiler warnings/errors. New `--sound-options-test` passes **16 checks**, including navigation, knob priority, original asymmetric arrow formulas, track positioning, drag endpoints, preview events, live-volume callback, return preserving difficulty, in-memory values and safe local persistence. Existing menu tests were updated only to return from the newly implemented Sound Options destination before continuing their Credits/Exit assertions.

All supported existing regressions pass:

- **28** native menu behavior and **6** menu sound-hook checks.
- **115** audio checks, including actual WASAPI output, missing files/devices, stream interruption, exact PCM roundtrip, and new actual SDL gain checks at0/75/100.
- **20** audio asset/integrity checks.
- **15** archive, **20** graphics and **46** main-menu asset checks. The old scripts were evaluated in memory with only report destinations redirected into native-prototype, preserving earlier reports. Python remains unavailable; no dependencies were installed for it.
- **34** Sound Options widget images / **305,492 source pixel bytes** match the archive exactly. The initial SDL Sound Options frame matches **307,200** independently composed original pixels with **zero differences**.
- The existing ten main-menu audio-enabled/disabled regression captures remain byte-identical to the known-good captures. Sound Options has eight BMP captures and PNG conversions in `sound-options-screenshots/`; these cover initial75%, hover/drag, arrow preview, track release, pressed return and return to Main Menu.

Reproduce with `node validate-sound-options.cjs`, `node run-audio-validation.cjs`, and `node test-audio-assets.cjs`. Results and complete stdout/stderr are saved in the corresponding JSON reports and `sound-options-build-log.txt`. The updated native executable is launched for manual testing.

## Remaining limits and manual testing

Faithful artwork, navigation, slider geometry/formulas, localized labels, live FX gain and local persistence are implemented. Music playback is absent because the original CD soundtrack is not recovered; moving its slider must not change FX loudness. Original fades, original help-font rasterization, exact WinMM/SDL scheduling, and original Redbook gain/track behavior remain incomplete. Pixel equality validates the recovered source composition, not a new runtime observation of the Windows98 program.

Manually open Sound Options from the music-note button. Check both knob/arrow hover visuals, arrow release behavior, track click behavior, slow knob dragging to both endpoints, and sound previews at low/high FX levels. Expect the documented arrow percentage jumps; check that zero is silent and increasing from zero restores audio. Test at wide/tall window sizes for hit alignment. The cross returns to Main Menu; check Standard/Tough, title/cursor animation, hover/press/release sounds and Exit confirmation there. Close/reopen the native prototype and re-enter Sound Options to confirm its local settings persist. Avoid expecting audible music from the upper slider at this milestone.
