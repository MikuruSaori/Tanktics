# Tanktics: initial static architectural overview

## Scope and identity

Continued the existing REA/Ghidra session against the verified working copy, not the installed/downloaded original. Target: `game/tanktics.exe`, SHA-256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`. Ghidra 12.1.4, x86 PE32; image base 0x00400000.

The `binary_overview` query triggered initial import/default automatic analysis and returned successfully. REA serves these results only after default auto-analysis completes. This establishes completed static analysis, not execution of the game. No target code was run, no executable patches or database annotations were applied, and no rewriting began. All 26 source files and all 26 working-copy files still match the original SHA-256 manifest after analysis. [E1]

Labels below are descriptive analyst labels, not recovered source names. **Confirmed** means directly observed in static code, references, imports or Ghidra inventory; it does not mean observed at runtime. **Hypothesis** marks inferred purpose or source organization.

## Function and section inventory

Ghidra reports **3,124 procedures**: 218 external import entries, 31 local thunks and 2,875 other local functions. These are analyzed procedure records, not a claim to have recovered every original source function. Ghidra also defines 849 string objects. Full addresses/names/classifications are in [functions.csv](functions.csv). [E1] [E2]

The PE has 85 sections (previous byte-level inventory: [pe-sections.csv](pe-sections.csv)). Ghidra exposes 87 memory blocks: those sections plus Headers and a synthetic `tdb` block at 0xffdff000. Ghidra block ends below are **exclusive**; file virtual sizes and mapped raw padding need not have identical ends. All blocks and function-entry counts are in [ghidra-memory-blocks.csv](ghidra-memory-blocks.csv). [E1]

| Block(s) | Address range(s) | Observed organization / cautious interpretation |
|---|---|---|
| 3DMA_COD | 0x402000–0x405c00 | 16 function entries; likely shared engine code (hypothesis from name). |
| .text | 0x406000–0x465c00 | 1,665 local entries, including startup, file/archive loading, audio, Win32 and DirectX support. These sampled roles are confirmed below. |
| C3DANIM_, C3DARCH_, C3DGL_CO, C3DINIT_, C3DIO_CO, C3DLITE_, C3DSHAD_ | Individual blocks between 0x466000 and 0x475400 | Names suggest 3D engine components; exact roles not traced. |
| COBJECT_, COBJHAND, COBJMOVE | 0x480000–0x48d200; 0x48e000–0x495800; 0x496000–0x49fa00 | 256 / 108 / 151 function entries. Object handling/movement roles are hypotheses based on section names. |
| CPLAYER_, CPROJECT, CROUTON_, CWEAPON_ | Blocks between 0x4a0000 and 0x4a7600 | Likely player/projectile/routing/weapons components; names alone do not confirm behavior. |
| MAPC1_CO, MAPC2_CO, TANK_COD, TERRAIN_, TNKTYPE_, TRIG_COD, TRIGGER_ | Blocks between 0x4a8000 and 0x4bcc00 | Likely map/tank/terrain/type/trigger components; not yet decompiled for semantics. |
| VIDEOC_C | 0x4bd000–0x4bf200 | Video-related role is a name-based hypothesis. |
| Named zero-raw-size blocks | Within 0x4c0000–0x61e0f4 | Observed uninitialized storage, often matching code section names. |
| .rdata; .data; .rsrc | 0x61f000–0x623400; 0x624000–0x678b68; 0x693000–0x6f9c00 | Conventional PE data/resource blocks; numerous additional named initialized-data blocks are listed in the CSV. |

## Entry point and initialization

**Confirmed:** entry at **0x44ac70** sets up exception handling, queries Windows version, calls runtime setup routines, obtains/parses the command line, reads startup information and module handle, then calls **0x459ca0** at instruction **0x44adbd**. It passes the conventional instance/previous-instance/command-line/show-state arguments and sends the result to **0x44cda0**. **Hypothesis, high confidence:** this is a C-runtime WinMain startup path. Individual helper names such as heap/argv/environment setup have not been assigned without further verification. [E3]

**WinMain candidate: 0x459ca0 — high confidence.** Its call position and arguments, window-class registration, and literal `WinMain: Direct draw failure` support this role, although Ghidra names it `FUN_00459ca0` and recovers only three used parameters. Confirmed operations include:
- Call **0x459be0**, then `CoInitialize`.
- Check DirectX through **0x459bb0**; reject an existing `TANKTICS` window.
- Register the `TANKTICS` class with window procedure address **0x45a030**. The procedure body itself was not examined.
- Create a window through **0x45a510**, enumerate display devices through **0x45b000**, and call **0x45a550** (DestroyWindow). This create/enumerate/destroy sequence is visible; its rationale remains unconfirmed.
- Call **0x446970** (game initialization), **0x459ef0** (video-mode attempts), **0x458e20** (input initialization), **0x459040** (input-device enumeration), **0x4468c0** (application/front-end path), and **0x459730** (cleanup). These calls occur on conditional success paths, not unconditionally. [E4]

**0x459be0** statically attempts to change into an `ereg` directory and launch `reg32.exe FALSE`, optionally waiting. Calling this a registration helper is a hypothesis from the names. This code was only decompiled; neither process was launched by this investigation. [E35]

**0x446970** performs broad game initialization: process priority/mouse-button handling, several unidentified setup calls, archive index setup via **0x42ddf0**, localization/error handling, further prerequisite checks and state resets. [E5]

**0x4468c0** sets capture and window title, references build string `TankticsUS_F1_5`, calls audio setup **0x4063e0**, and reaches **0x410f20**. The build string is an embedded label, not independently authenticated version metadata. Its final indirect jump is not cleanly recovered by Ghidra. [E17]

## DirectDraw and DirectInput

| Address | Confirmed static behavior | Evidence |
|---|---|---|
| **0x45b000** | Calls DirectDrawEnumerateA with callback **0x45c340**, building a display-driver list rooted at **0x66b61c**. | [E7] |
| **0x45c340** | Allocates a 0x31c-byte driver record, copies descriptions/GUID data, calls DirectDrawCreate, queries an interface and capabilities/modes through COM calls, then releases temporary interfaces. Error text names ExDriverCallback. | [E8] |
| **0x45b080** | Creates a COM object into **0x66ba9c** and initializes it. Its use by the DirectDraw mode path supports a DirectDraw object role; exact GUID/interface version was not independently decoded. | [E9] |
| **0x459ef0** | Alternates **0x45b6c0** and **0x45b930** as display setup attempts. Fullscreen/windowed interpretation is a hypothesis; error paths explicitly concern video modes. | [E11] |
| **0x45b6c0** | Adjusts window styles/position and invokes the shared display COM object's vtable at +0x54 with mode dimensions/depth from a descriptor. SetDisplayMode interpretation is strongly supported by context but vtable types remain unrecovered. Decompilation has stack/register artifacts. | [E10] |
| **0x458e20** | Calls DirectInputCreateA with version **0x500**, saves interface at **0x66b57c**, constructs two device wrappers at **0x66b584 / 0x66b588**, sets formats/cooperation properties and acquires a device. | [E12] |
| **0x459040** | Clears a device table and calls the input interface's enumeration slot with callback **0x459070**. Joystick enumeration is a hypothesis from arguments/context; callback not analyzed. | [E13] |
| **0x459210** | Processes buffered input events, maintains a ring buffer and key-repeat timing, and retrieves a 0x100-byte state array at **0x66bec0**. Keyboard handling is a high-confidence hypothesis; GUIDs were not independently decoded. | [E14] |

Import thunk addresses are **0x463264** (DirectDrawEnumerateA), **0x46326a** (DirectDrawCreate) and **0x464318** (DirectInputCreateA). See the API search record in evidence-index.json.

## Miles Sound System

Confirmed associations are based on explicit MSS32 AIL imports; an exact Miles release was not determined.

| Address | Observed behavior | Evidence |
|---|---|---|
| **0x406000 / 0x406020** | Two guarded users of AIL_startup, tracking separate initialization flags. | [E18] [E19] |
| **0x4063e0** | High-level audio setup: calls **0x43d900** for digital audio and **0x40e2e0** for CD audio, updates availability/configuration flags. | [E20] |
| **0x43d900** | Opens a digital driver via AIL_waveOutOpen into **0x66cae8**, queries configuration, handles an Emulated configuration branch, allocates/initializes sample handles. Recovered loops show 8 + 7 + 1 handles. Some early arguments are poorly recovered; do not rely on their displayed prototypes. | [E21] |
| **0x40e2e0** | Opens a redbook/CD handle with AIL_redbook_open, tracks success and queries volume. | [E22] |
| **0x43e6e0** | Selects STN/MED/MOD/FUT win/lose WAV filenames, opens a stream, sets volume to 0x7f and starts playback. Result/era-based audio selection is strongly supported by the literals and branches. | [E23] |

## tankdata.bin loading

**Confirmed filename:** `data\\tankdata.bin` at **0x626e70** has references at **0x42de19**, **0x43168f** and **0x435521**. Containment queries map these to **0x42ddf0**, **0x4313c0** and **0x4354f0**, respectively; these are actual function-body memberships rather than guesses from nearest entries. [E24]

| Address | Confirmed code behavior | Evidence |
|---|---|---|
| **0x42ddf0** | Opens the named file with flag 0x41, calls **0x4351e0** and **0x4353c0** to initialize tables, then closes it. Reached from game initializer **0x446970**. | [E25] [E5] |
| **0x4351e0** | Reads an initial 4-byte field, then 12 bytes containing two counts and a byte length; allocates arrays of 12-byte records, reads the record table, and splits it into two groups. The first field's meaning and precise record schema are unconfirmed. | [E26] |
| **0x4353c0** | Seeks to offsets from the first record group, reads a count and entry lengths, computes payload offsets, and fills global tables rooted at **0x65fee0** (offsets), **0x661f80** (lengths), **0x65fcf0** (counts). Table rows advance by **0x32 = 50** entries. | [E27] |
| **0x4354f0** | Computes index **group * 50 + item**, rejects insufficient destination capacity, opens tankdata.bin, seeks to the indexed offset, reads the indexed length into the supplied buffer and closes it. | [E28] |
| **0x4313c0** | Constructs level-related paths (stlvl0/melvl0/molvl0/fulvl0/trlvl0; trigger and tank-type suffixes). On a flag-controlled path, opens tankdata.bin and seeks to an offset selected from the second 12-byte-record group rooted at **0x661be4**. | [E29] |

The file wrapper chain supports these interpretations: **0x40e800 → 0x448f30 → 0x448f50 → CreateFileA**; read path **0x40e900 → 0x40e930 → 0x449680 → 0x449700 → ReadFile**; seek path **0x40e970 → 0x4499e0 → 0x449a60 → SetFilePointer**. Flag 0x41 maps through the observed open wrapper to read-only binary mode/open-existing, not creation. [E30] [E31] [E32] [E33]

**Architectural inference:** tankdata.bin is an indexed resource container with at least two record groups, supporting individual resource reads and level-oriented access. Asset type IDs, compression, record meanings, group limits and file integrity rules are not yet established. Its bytes were not parsed against this inferred layout in this phase. Short-read/error handling also needs review before treating the loader as a format specification.

## Application loop and architectural sketch

**0x410f20** loads `data\\fe\\main.iff`, creates two mutexes, runs a stateful loop, pumps platform messages through a thunk to **0x459f60**, calls multiple front-end/update functions, handles transitions, and busy-waits until at least **20 ms** have elapsed per iteration. This is a confirmed loop, with a strong front-end role from the asset and transitions. A nominal upper rate of about 50 iterations/s is an inference; it does **not** establish the gameplay simulation or render rate. **0x459f60** uses PeekMessage/GetMessage/TranslateMessage/DispatchMessage, waits while an activity flag is clear, then calls input update **0x459210**. [E16] [E15]

```text
0x44ac70 entry (CRT-like startup)
  -> 0x459ca0 likely WinMain
       -> COM / window class / display-driver enumeration
       -> 0x446970 game initialization
            -> 0x42ddf0 archive table setup
                 -> 0x4351e0 record groups
                 -> 0x4353c0 resource offset/length tables
       -> 0x459ef0 video mode attempts
       -> 0x458e20 DirectInput setup
       -> 0x4468c0 application path
            -> 0x4063e0 audio orchestration
                 -> 0x43d900 digital samples
                 -> 0x40e2e0 CD audio
            -> 0x410f20 front-end/state loop
                 -> thunk -> 0x459f60 message pump
                                -> 0x459210 input update
       -> 0x459730 cleanup (COM/input/display resources)
```

The diagram condenses selected observed calls; it omits intermediate branches and unidentified calls. Gameplay object/movement/weapon/terrain/trigger sections suggest a large custom engine separated from Win32/DirectX/audio support, but their detailed interfaces and simulation loop remain hypotheses. Cleanup **0x459730** frees driver lists, invokes subsystem cleanup functions and calls CoUninitialize. [E34]

## Deliverables and limits

- [selected-decompilations.c](selected-decompilations.c): ten selected startup, input, audio, archive and loop decompilations, each with address and Evidence ID.
- [supporting-decompilations.json](supporting-decompilations.json): additional inspected routines and their full returned limitations.
- [initial-analysis-evidence.json](initial-analysis-evidence.json): complete REA evidence export (58 records).
- [evidence-index.json](evidence-index.json): operation/parameter to Evidence ID mapping.
- [initial-analysis-snapshot.json](initial-analysis-snapshot.json): provider-neutral retained analysis snapshot saved on close (58 evidence records, 2 primitive query bindings and 1 workflow binding). It does not serialize every live Ghidra operation or replace a persistent Ghidra database. Reopen the working-copy executable with provider ghidra and this snapshot_path to reuse eligible observations; uncached queries may require a fresh import/analysis.
- [functions.csv](functions.csv), [ghidra-memory-blocks.csv](ghidra-memory-blocks.csv), [pe-sections.csv](pe-sections.csv): complete observed inventories.

Session lifecycle: the temporary Ghidra session was closed after saving the snapshot and evidence. No active target remains open.

Ghidra reports an NB10 reference to `Tanktics.pdb` (signature 378f15c3, age hex 16); PDB load state is unknown. Generic names and recovered signatures must not be mistaken for original declarations. COM dispatch and other indirect calls remain partly unresolved; missing call edges are not proof of absence. The 849-string inventory covers Ghidra-defined strings only. Some pseudocode has overlapping-global, stack-recovery and indirect-jump warnings, especially **0x43d900**, **0x45b6c0** and the tail of **0x4468c0**. [E1]

Checklist: initial auto-analysis, inventory/entry, likely WinMain/init, DirectDraw/DirectInput/Miles associations, tankdata loader code and selected decompilations are covered. Detailed gameplay architecture and an independently validated archive specification remain future work.

## Evidence references

All IDs below refer to complete records in the exported bundle; evidence-index.json also includes discovery, caller and containment queries.

- **E1** — overview: `ev_d76b4b82f1b8f716276a085420b4fb9f02a9734192e313957b2b3bf1809306df`.
- **E2** — procedures: `ev_59b2862617837fafdd726d0da014a8addba6f07c20e61f5397f9410cd9c25677`.
- **E3** — entry: `ev_f463835d0e81c4ad579ba12a3a5a441ce62d5eee3c8462f854ff0528f7b24406`.
- **E4** — winmain: `ev_5f5d361742494b83bd02cfa1d10ecbb7e6898627fea87d0cd35dfe89b43cb52a`.
- **E5** — pseudo_0x446970: `ev_156ad45e46e3ef8efcef623bc22a1afb3310b2d1d19fad14610387f08f2c524f`.
- **E6** — pseudo_0x45a510: `ev_05feeb3498fca7b7c85927582aa0a3d3f809ab462a9b483efcc01c46a525991b`.
- **E7** — pseudo_0x45b000: `ev_39e78d55d11f524d585ea53206ca59629b223584db1945cce59bcf8f8a6ee8c0`.
- **E8** — pseudo_0x45c340: `ev_e31af00d94f62a29f4d21db5bea5c2036bfbb167077384109002d797f7f53c12`.
- **E9** — drawCreate: `ev_50a3f69884232ad1c9ecb73fe6a52c1067a31064b40b42f23f2e099b1f3967f2`.
- **E10** — drawMode: `ev_8a6151ac23e9b4dddf07ee646ffd52ce01485a9308219326af6d11e472501445`.
- **E11** — pseudo_0x459ef0: `ev_c631c338242fc9a166aa46e25062dded6649029c29f218631967f5f9a5a55721`.
- **E12** — pseudo_0x458e20: `ev_64742ef67a4c91c5d7094515ca6f6c5c8981f285df8e0bc05e4f8ebf2483b11f`.
- **E13** — pseudo_0x459040: `ev_582f04041a1260b0a6f8699d5cacdfb53e979632a321a20c7ccff664c852df18`.
- **E14** — inputUpdate: `ev_1905b6e35f9d8a9f56ac0af5760fb43f5b6a3bf2f5dcf3532c33e5f4842d00e7`.
- **E15** — pseudo_0x459f60: `ev_008540086810ac2218824bcd75d9629f7e12a5af0c605e8abf3b032e7c04102c`.
- **E16** — loop: `ev_5e91109e3bdcd52070fbfb3439d658b8ba56be7dffa90f39fc404d320e1a3109`.
- **E17** — pseudo_0x4468c0: `ev_5034da2739e3bea32514485d299a5bc2cb632824e4215464138887cd14fa2af3`.
- **E18** — pseudo_0x406000: `ev_7a241a04f61422278a6ad1fa4f2526fcadda99a82c3fecb6b6842783cb7cfb6c`.
- **E19** — pseudo_0x406020: `ev_21302620cd7c4afbac3aaf8c9bfebabb0eea0629638bacaac8e4f3b46b366961`.
- **E20** — pseudo_0x4063e0: `ev_e5da466b0f058ba6069da4711aee076f04cde358b421e58710271f06387fd4d6`.
- **E21** — pseudo_0x43d900: `ev_193e20077355dd514b4f2169c45386bf53e279cf8c8323910e1c601b014d41d0`.
- **E22** — pseudo_0x40e2e0: `ev_9b34d0178b25a035969be399439c8bcc2105bfc0230e760e2c557158a5d82705`.
- **E23** — pseudo_0x43e6e0: `ev_af1cb302095ebdcef944b84f1cb82824fa874c13c6afb71be00ee932d257f7f1`.
- **E24** — tankdataXrefs: `ev_ff89a8fbb702f05af2a7049ed3cdcb4f9d2c4a34bad908ca0ad971707a4a80c9`.
- **E25** — pseudo_0x42ddf0: `ev_cad0f3dc4ea428248c718ecdc859f1a8c06fa3b9c0ab1427d7459b951e495c0d`.
- **E26** — pseudo_0x4351e0: `ev_6612e989804ff906dcbc8a0e87460d743e754a902690ae022a0852aac78238d6`.
- **E27** — pseudo_0x4353c0: `ev_bac8584c7d5aea7ec4df7d94cfc1f7e21908ca64f745ff1c20141e994c71c604`.
- **E28** — pseudo_0x4354f0: `ev_54274d2e94e1b9c455a44259626888b5d3a4858f906e7e8f70404a1146efdeaa`.
- **E29** — pseudo_0x4313c0: `ev_4069be1217033b69bd5d84c609646f730d82c4e3ddd46eabb9283915083ebd7f`.
- **E30** — pseudo_0x40e800: `ev_f18eede272346483855dfcd7e60e061a7a1172dc066b97085ab6c1c9a11a1980`.
- **E31** — pseudo_0x448f50: `ev_a7efa904dd3c4ec7b5702b27fe8d47c20d0aa0f9593ba60d88a60e5c741d9410`.
- **E32** — readImpl: `ev_6b980024e044cf7c789ab43371181704272a72b81db23e3725ee65918a43c523`.
- **E33** — seekImpl: `ev_d0b150a6531a01b1956722c888ad89c5c798bb9a04ea3cfb873932f5632b4180`.
- **E34** — pseudo_0x459730: `ev_706a451be0fb9f07b91bac71bf1befaac03532e417094d83f18b239039fa300d`.
- **E35** — pseudo_0x459be0: `ev_7658b3b7c8ce76ccd05a2320bd7479c96f421bde92b0bac56b314d8d16ed0e2c`.


## Native reconstruction direction (user guidance, 2026-10-21)

The campaign shell is shared construction, crane/camera, tank motion, component health and settling, targeting/combat, item protection, cargo transport and factory interactions. Level adapters supply original placements, stable named-object bindings and mission conditions/actions. Training uses the same engine with its teaching script. Do not duplicate gameplay systems for individual stages.

The user identifies two principal campaign structures across four ages of six stages each: five regular stages expose and destroy receivers; each age finale defeats evil tanks, releases the protected transmitter power switch, deactivates it and transports the captured transmitter to the designated starting-factory zone. The final campaign stage may differ. Receiver mechanical shell protection and item forcefields require their distinct original object behaviors. Shared cargo handles attachment/transport; the mission decides whether delivery credits the factory or satisfies a transmitter objective. Quicksand material state, revealed danger, route knowledge and tread destruction are separate relationships.

Recover original constructors, named identities, interactions and trigger ordering before enabling behavior. Preserve unknown mission commands for investigation and fail closed in execution rather than substitute guessed rules. The new source mission parser decodes data only; it does not enable campaign AI, objectives or protection release. See docs/PROGRESS.md for current implementation/validation.
