# Tanktics initial inspection

Source: locally owned `Tanktics - RIP` directory (outside this repository).
Second copy: locally retained `Tanktics_Win_EN_RIP-Version/Tanktics - RIP` directory.
Working copy: `game/`, relative to the repository root.

All 26 copied files (95,724,737 bytes) were SHA-256 verified against the source. The second source tree matches every corresponding file except TANKTICS.RPT. Originals were read only; the game was not executed.

Executable: tanktics.exe, 1,265,152 bytes.
SHA-256: efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10
REA open_binary observed PE executable, x86. Copied-file PE headers show machine 0x014c, PE32 magic 0x010b, Windows GUI subsystem 2, image base 0x00400000, entry RVA 0x0004ac70 (preferred VA 0x0044ac70), and 85 sections.

Direct import dependencies: WINMM.dll, KERNEL32.dll, USER32.dll, GDI32.dll, ADVAPI32.dll, ole32.dll, mss32.dll, DDRAW.dll, DINPUT.dll.
DirectDrawCreate, DirectDrawEnumerateA and DirectInputCreateA are explicit imported symbols. The bundled mss32.dll is also PE32 x86; its imported dependencies are KERNEL32.dll, USER32.dll and WINMM.dll. AIL-prefixed imports suggest Miles audio, including sample, stream and CD audio APIs. This attribution is an inference from API naming, not a checked product version.

LoadLibraryA/GetProcAddress imports in both images mean the static import inventory may omit runtime-selected dependencies. Windows DLL availability and runtime compatibility have not been tested.

Associated files: data\tankdata.bin (26,587,019 bytes; format not yet examined), data\hstable (360,001 bytes; purpose unknown), nine .wav audio files, seven .avi movies, tank.ini, usamap.txt, saves\Save.001, readme.txt, TANKTICS.RPT, Uninst.isu, mss32.dll.

REA session is open against the working-copy executable, explicitly bound to Ghidra 12.1.4. Import mode: ephemeral-source-immutable. Session run ID: 3f71648b-b883-4c28-90d1-1cf47023efc1. Profile digest: 3c06738e45e144d5f073edbd3244c6bff46222f389525fe659bc92dca2ccdece.
Ghidra activity/process lineage: not_observed. Opening prepared the target/provider binding; no provider analysis query, auto-analysis or decompilation was requested. The ephemeral database has not been created or saved. Session intentionally remains bound for the user's requested next stage.

Evidence files: manifest.json (all copied-file hashes and alternate-source comparisons); pe-inspection.json (copied-file PE headers, sections and complete import names).

Next stage after review: request a Ghidra overview to trigger import/default auto-analysis, then choose a focused investigation. No deeper reverse engineering has been performed.

## Graphics decoding phase

See [graphics-format-findings.md](graphics-format-findings.md). Resource 11:21 was decoded as a 256x256 indexed texture atlas using CPAL palette bytes from 29:0 and the game's RGB6 left-shift conversion. Eight assets and a labeled contact sheet are in graphics-decoded-final. Twenty checks passed, including source-byte equality for all 618,496 asset pixels. Water outputs use a code-supported 256x64 runtime strip layout; the older 128x128 size-based hypothesis is superseded. The main menu base panel (28:0) is also decoded with its separate palette (25:0). No dynamic lighting, animation, transparency or live-game screenshot agreement is claimed. The Node decoder and tests require no added tools. Original and working-copy files remain unchanged; prior extractor and evidence files were preserved. New graphics evidence and a snapshot were saved, then the temporary REA/Ghidra session was closed.

## Archive extraction phase

See [archive-findings.md](archive-findings.md) for the validated KALI archive structure, asset categories, supporting function addresses and Evidence IDs. The archive contains 226 resources across 37 groups plus 40 level records. Fourteen sample payloads totaling 3,014,826 bytes were extracted into archive-samples and verified byte-for-byte. A complete offset/size/hash inventory is in archive-index.csv and archive-samples/manifest.json. The Python extractor and its tests are provided but could not be executed because no usable Python runtime was available; the Node fallback completed extraction and passed 15 checks. All source and working-copy files remain unchanged (archive-integrity.json). New REA evidence and a provider-neutral snapshot are saved as archive-analysis-evidence.json and archive-analysis-snapshot.json. The temporary session was closed after saving. No gameplay rewriting or target execution occurred.

## Subsequent initial analysis

The historical status above was superseded by the completed initial Ghidra analysis. See architectural-overview.md for startup, platform, audio and archive-loader findings, addresses, confirmed observations versus hypotheses, and Evidence IDs. Complete inventories, selected decompilations and the REA evidence bundle are saved alongside it. All 26 original/source files and working-copy files were verified unchanged against manifest.json after inspection. No game code was executed or rewritten. A provider-neutral REA snapshot was saved as initial-analysis-snapshot.json on closing the temporary session; this is retained analysis evidence, not a persistent Ghidra project.
