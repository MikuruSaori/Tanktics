# Tanktics project record

Last updated: 2026-10-15. This is the central progress and handoff record. Maintain it with substantive project work; see [project instructions](../AGENTS.md).

## Current state

The C++17/SDL3 Windows native prototype reconstructs Main Menu and Sound Options. Main-menu hover/press/release audio and rare hover variations use original samples. Sound Options uses recovered artwork, slider geometry and formulas; FX gain updates live, returning preserves menu state, and settings persist locally.

The permanent workspace is under `OneDrive/Documents/Projects/Tanktics` in the operator's profile. Treat this record's paths as repository-relative. The former Downloads project is preserved and must not be modified. Build dependencies, commercial game files, research evidence and known-good backups remain local; source and reviewed documentation are version controlled.

Repository: [MikuruSaori/Tanktics](https://github.com/MikuruSaori/Tanktics), private, branch `main`.
Known-good milestone: **`v0.1.0`**, annotated tag at `b7950a65af1ab72afb221665574a8be0dfe4d87c`. It covers Main Menu, audio, Sound Options and verified workspace migration. Later documentation commits do not change this tested application baseline.

## Latest application validation

The migration run on 2026-10-15 built from the permanent workspace using retained LLVM-MinGW 20261006 / Clang 23.1.3, SDL3 3.4.18 and Node.js 24.22.0. Standalone application launch succeeded. Git 2.55.0 is installed but absent from this session's PATH; its existing executable can be invoked explicitly. REA reported Ghidra 12.1.4 and Java available. No dependency reinstall was needed.

| Check | Result |
|---|---|
| Native Main Menu / sound events | 28 / 6 passed |
| Native Sound Options | 16 passed |
| Native audio, including actual playback-device drain | 115 passed |
| Audio source and integrity | 20 passed |
| Archive / graphics / menu assets | 15 / 20 / 46 passed |
| Localization extraction and malformed-input checks | Passed |
| Main-menu visual regressions | 10 captures byte-identical to retained baselines |
| Sound Options composition | All 307,200 pixels matched |
| Owned local game files | All 26 matched manifest hashes |
| Historical backup integrity | Passed |

These are recorded application results, not a claim that every later documentation session reran the build. Audio asset validation always checks `game/`; an additional retained source can be checked with `TANKTICS_ORIGINAL_ROOT`. That optional external copy was not checked during migration. See [build and validation procedures](BUILD.md).

## Known limitations and safeguards

Gameplay, the 3D engine, campaign and credits screens remain unreconstructed. Music/CD playback, original help font and palette fades remain incomplete. Help text uses a temporary SDL debug font; original scheduling fidelity is not fully established. Older reports contain superseded preparation-stage limitations.

Commercial game data and extracted assets must stay excluded from Git. Historical evidence and backups may retain old absolute paths as provenance. Do not rewrite them merely to remove those paths. Do not change gameplay or slider behavior as part of maintenance work. Preserve a verified milestone before expanding scope; use a feature branch for larger changes.

## Next steps

No new feature has been selected. Confirm the next reconstruction target with the user, then develop it on a feature branch from the current baseline. Keep this record current with decisions, validation and any unfinished work before handing off a session.

## Milestone history

- **2026-10-15 — Initial source baseline:** `741c9ef` established the reviewed 52-file source/documentation repository, excluding proprietary payloads and generated output.
- **2026-10-15 — Migration verified:** `b7950a6` made the remaining active audio-integrity path portable and documented relocation/build procedures. Native regression, visual and asset-integrity checks passed; the application launched from the permanent workspace. Original Downloads project untouched.
- **2026-10-15 — Recovery point:** annotated `v0.1.0` created and pushed at `b7950a6` before widening scope.
- **2026-10-15 — GitHub audit:** live remote advertised only `main` and `v0.1.0`. Both reachable commits contained exactly the reviewed 52-file allowlist; no unexpected paths, binary payloads or common credential-pattern matches were found. Repository integrity passed. This describes the audit before adding this record.
- **2026-10-15 — Centralized continuity:** added this record and root project instructions requiring ongoing updates. Added both to the source allowlist and linked the record from the README. No application behavior changed; application regression results above remain the latest run.

## Supporting records

- [Build, relocation and test commands](BUILD.md)
- [Project map](PROJECT-MAP.md) and [version-control policy](VERSION-CONTROL.md)
- [Main Menu findings](../main-menu-findings.md)
- [Audio findings](../native-prototype/menu-audio-findings.md)
- [Sound Options findings](../native-prototype/sound-options-findings.md)
- [Historical prototype progress](../native-prototype/progress-report.md) and [runtime fix report](../native-prototype/runtime-fix-report.md)

Generated test reports, raw REA evidence, assets and backups are retained locally and intentionally absent from GitHub.
