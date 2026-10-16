# Tanktics original main menu: recovered structure

Analysis date: 2026-10-15. This is static analysis of the original x86 executable through REA/Ghidra, checked against archive bytes. No replacement menu was built. Existing artifacts and game files were preserved.

## Confirmed assembly

Resource **28:0** contains the 640×480 base panel and all seven FEND widgets below. Its archive offset is **10,913,452**, length **810,828** bytes. Buttons and the blue animated emblem are embedded BODY images in this resource; they are not separate assets guessed from filenames.

| ID | Role | x, y | Width × height | Nonempty BODY images |
|---|---|---|---|---|
| 0 | Campaign | 47, 133 | 206×93 | 3 |
| 2 | Sound Options | 389, 235 | 206×93 | 3 |
| 3 | Standard/Tough toggle | 389, 133 | 206×93 | 5 |
| 4 | Credits | 47, 235 | 206×93 | 3 |
| 5 | Exit | 244, 330 | 154×82 | 3 |
| 332 (0x14c) | Help/message strip | 90, 424 | 466×40 | 3 |
| 6 | Animated blue title emblem | 265, 16 | 111×127 | 10 |

Coordinates are logical panel coordinates. `main-menu-structure.json` records the machine-readable structure, callbacks, hitboxes and timing. `main-menu-widget-byte-inventory.json` and the exported asset manifest contain exact source boundaries and hashes.

**Loader evidence:** `0x41d620` reads each 20-byte FEND DATA descriptor as big-endian fields: type at +0, ID +2, x +4, y +6, width +8, height +10. The low byte at +13 becomes runtime +0x64; it is the frame count for type 16 (10 here), not a universal count of stored button images. Fields +14/+16 populate fill-color values; remaining descriptor semantics are not fully established. BODY data is raw indexed pixels. The loader copies width×height bytes, advancing the source by the stored chunk size. Stored payloads include four-byte alignment padding: 206×93=19,158 pixels versus 19,160 stored bytes; 111×127=14,097 versus 14,100. Zero-length BODY chunks become null pointers. No image decompression is needed for these assets.

For example, Campaign's three images start at archive offsets **11,220,740**, **11,239,908**, **11,259,076**. The emblem's first image starts at **11,583,208**, with subsequent payload starts 14,108 bytes apart. The decoder uses **25:0**, the front-end 768-byte RGB6 palette, with component conversion `value << 2`.

The loader prepends widgets to a linked list. Thus the confirmed traversal/draw order is **6 → 332 → 5 → 4 → 3 → 2 → 0**, reversing file order. `0x41bb60` clears both widget lists before screen loading. `0x410ce0` loads the screen via `0x41bc40`, then `0x4109f0` draws generic widgets followed by FEND widgets. The generic list is empty for this resource. `0x41ae80 → 0x4bd310 → 0x42aa10` copies nonzero widget pixels into the base panel. The resulting panel goes through `0x41b140`; `0x410e80 → 0x41ae10 → 0x4be420 → 0x4bd130` prepares/presents it. If the difficulty flag is set, screen-zero setup selects ID 3's Tough image and redraws it afterward.

## Button states and actions

Type 0 widgets use BODY 0 as normal, BODY 1 as a mostly-zero yellow hover overlay, BODY 2 as pressed, and a null BODY 3. Hover uses nonzero-index copying (`0x411d00 → 0x412200 → 0x4be650 → 0x42ab80`). Normal-state restoration uses opaque copying (`0x411990 → 0x4be490 → 0x42ab20`). These distinct paths explain why the hover images are masks, rather than standalone complete button artwork.

Type 1 ID 3 uses BODY 0 Standard, BODY 1 hover overlay, BODY 2 Tough, BODY 3 pressed-from-Standard, BODY 4 pressed-from-Tough, and null BODY 5. Mouse release switches the corresponding pressed image to the opposite normal image; leaving while pressed restores the previous normal image (`0x412030`). The callback toggles flag `0x664040` through `0x437910`; `0x437920` reads it.

`0x412850` installs the type-0 action table at `0x6372f8`; `0x412820` installs the type-1 ID-3 action at `0x63c254`. Raw instruction decoding confirms the following label entry addresses, including labels that Ghidra did not define as independent functions:

| ID | Action entry | Confirmed destination/effect |
|---|---|---|
| 0 | `0x4129b0` | Screen 1, **28:1**, `data\fe\spc.iff`; campaign preparation `0x4129e0` |
| 2 | `0x412ce0` | Screen 11, **28:11**, `data\fe\soundopt.iff`; slider/volume setup |
| 3 | `0x412840` | Jumps to `0x437910`, toggling Standard/Tough |
| 4 | `0x412e90` | Screen 21, **28:21**, `data\fe\cr.iff`; credits setup `0x412eb0` |
| 5 | `0x411750` | `0x411770` shows “ARE YOU SURE? Y/N” in the help strip and polls Y/N |

Screen transitions invoke cleanup `0x415400`, including cancellation of the emblem timer and freeing the current widgets. ID 332 is excluded from normal button input; type-16 ID 6 has no button action. A Multiplayer localized string exists, but ID 1 is absent from 28:0 and no main-menu ID-1 action is installed by the inspected setup. This does not establish why it is absent.

## Mouse and help behavior

`0x41f3b0 → 0x43b340` polls mouse state. `0x41f430` produces held flags 2/4 and changed flags 0x20/0x40. `0x411a20` updates the hovered widget, invokes leave handling, hover rendering and help text, then `0x411c30` dispatches input. Type handlers are instruction entry points **0x414f00** (type 0) and **0x414e40** (type 1). On left-button release, type-specific dispatch at **0x414930 / 0x414960** invokes the action table. Hover plays sound 3, press sound 0, release sound 1, subject to the inspected widget exclusions.

`0x410dc0` searches FEND widgets before generic widgets. Assembly at **0x410e30** confirms rectangular, **inclusive** comparisons: `left <= mouseX <= left+width`, `top <= mouseY <= top+height`. Thus accepted right/bottom edges extend one pixel past the image's last pixel. There is no per-pixel transparency test. The current-widget release dispatch does not establish a separate press-origin capture; do not infer conventional capture semantics beyond the recovered code.

`0x411b10` selects help strings by widget ID. For ID 332, a screen mapping selects string **323, MAIN MENU** on screen 0. ID 6 selects string 6, also MAIN MENU. ID 3 selects **3, STANDARD GAME**, or **350, TOUGH GAME**, according to its state. Null hover does not unconditionally replace text with MAIN MENU: the inspected helper skips writing when it has no text.

Localization setup `0x412420 → 0x41e8a0 → 0x41e760` loads selected English-locale resource **33:40**. Its verified structure is two little-endian u32 values (546 strings, 14,438 following bytes), then 546 length-prefixed UTF-16LE strings, totaling 14,446 bytes. All strings and IDs are saved in `main-menu-localized-strings.json`. `0x415430` updates and centers text in widget 332. Normal help uses font index 2, **NEWHEAD**; alternate modes use **FENDFNT1/FENDFNT2**. `0x412740 → 0x40f9f0 → 0x433d30` loads font resources from **groups 14 and 15, items 0–2**. Font names are established by `0x40f800` and executable bytes. Full glyph rasterization was not needed for the asset extraction and is not reproduced here.

## Animated elements and timing

**Title emblem:** `0x410e80` creates a periodic `timeSetEvent(75,25,0x410ef0,0,1)`. Callback **0x410ef0** increments `0x643364`. `0x412280` consumes that flag and calls `0x4122c0` for type-16 widgets. The latter cycles ten image pointers with wraparound, then uses `0x4be570 → 0x42ab20` for an opaque frame copy. This wrapper does not itself present the frame. The nominal ten-frame cycle is 750 ms, about 13.33 frame steps/second. Scheduling, flag coalescing and presentation can change visible timing; this was not measured in a running game.

**Magnet cursor:** `0x412550` loads **35:1** through `0x431d20(1)`. `0x4125c0 / 0x412600` split a **360×36** indexed strip into ten **36×36** frames by taking source x=0,36,…,324, with a 360-byte source row stride. The strip and native frames were exported separately. A 25 ms timer calls **0x40fed0**, incrementing `0x64336c`; **0x4111a0** advances after the counter exceeds 2, giving a nominal 75 ms step, not a 25 ms frame step. It restores/saves background and draws with `0x4be650`. Cursor drawing clamps its top-left to x≤604/y≤444; hit-testing still uses actual mouse coordinates. Initial pointer coordinates are 320,240 (`0x410d70`).

The front-end loop **0x410f20** pumps Windows events, audio, keyboard/mouse, hover/input, auxiliary animation helpers and cursor/emblem updates, with a minimum nominal 20 ms loop interval. Calling a helper does not prove its effect is enabled on screen zero. In particular, the inspected palette-cycle timer is started from high-score setup **0x40ff90**, and the credits timer from **0x412eb0**. Neither should be added to the main-menu animation solely because its polling helper appears in the shared loop.

## Resource ownership: groups 19–22 versus front end

The observed group loader routes are **0x470000 → 19**, **0x470150 → 20**, **0x4702c0 → 21**, **0x470710 → 22**, through `0x4346f0`. Direct callers lead through gameplay setup `0x466000 / 0x46e3d0 / 0x46e000` and `0x40bb50`, reached by level initialization `0x41f4a0`. This is positive evidence of gameplay ownership for the observed paths, rather than evidence that these groups supply the main-menu buttons. It is not a proof that no unexamined indirect use exists anywhere.

The confirmed main-menu graphics are **28:0** (panel, buttons and emblem), **25:0** (palette), **35:1** (cursor), with **14/15:0–2** fonts and **33:40** text. Front-end setup also preloads **35:0**, but the traced use is statistics bars; no visible main-menu contribution was established. It should not be called a cursor trail merely from its filename.

## Outputs, validation and limits

- `inspect_main_menu_assets.cjs`: read-only widget asset exporter; `main-menu-assets/` contains **30** native-size PNGs, a labeled contact sheet and source manifest. The contact sheet presents states separately, not an assembled replacement menu.
- `inspect_main_menu_cursor.cjs`: read-only cursor strip/frame exporter; `main-menu-cursor-assets/` contains **10** native frames and the original-layout strip.
- `test_main_menu_assets.cjs` and `main-menu-validation.json`: **46 checks passed**, comparing **515,946 pixels across 40 images** directly against original archive indices and palette conversion. PNG CRCs, descriptors, padding, six empty BODY chunks, title frame count, hover-mask zeros, localization boundaries and truncated-archive rejection were checked.
- `main-menu-function-evidence.json`: selected REA pseudocode, assembly and raw decoded instruction records, with original Evidence IDs. Note its internal instruction collection names `loadAction` and `optionsAction` correspond to Sound Options and Credits respectively; use the addresses and this document's action names.
- `main-menu-analysis-evidence.json`: full exported REA evidence; `main-menu-analysis-snapshot.json`: saved analysis session. These supplement, and do not replace, earlier snapshots and evidence.
- `main-menu-integrity.json`: hash comparison against every preexisting project file and the original game manifest.

Confirmed conclusions concern the shipped bytes and inspected execution paths. Remaining obstacles to a faithful future reconstruction are exact runtime timer/presentation behavior, complete font/glyph rendering and text clipping, background-buffer coordinate/crop details (including observed internal 48/36 offsets), and full press/release behavior under unusual pointer movement. Native widget coordinates, frame bytes, state transitions, menu actions and nominal timer parameters are recovered; no runtime observation or rebuilt menu is claimed.
