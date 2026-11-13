# Project map

Source imports, original assets, research evidence and unfinished work retain their existing paths. Superseded build artifacts were consolidated on 2026-11-11.

Normal launch: `Tanktics.lnk` -> `native-prototype/bin/tanktics.exe` with `--unlock-campaign`. The former viewer filename in historical records is obsolete; see `docs/PROGRESS.md` for the current installed identity.
The project-root and Start menu Tanktics shortcuts were independently verified on 2026-11-13; the obsolete project-root viewer target was corrected. Ten superseded crate candidate executables/objects are under `native-prototype/bin/build-archive/crate-integration-candidates-20261113`, with a local recovery index; identical installed/canonical duplicates were removed.
Active normal-build source: `.worktrees/playable-cannon-launch`, branch `codex/playable-integration`. The root checkout and other checked-out worktrees retain distinct recovery or unfinished work; they are not disposable duplicate applications.

The cleanup archived 81 old executables, 117 compiler objects and 88 generated logs/reports (286 files, 6,976,190,558 bytes) under `native-prototype/bin/build-archive/general-cleanup-20261111/files`. Twelve historical rollback folders and the old separate `native-prototype/build-archive` were consolidated alongside them. The current immediate rollback is `native-prototype/bin/build-archive/before-crate-material-94d56405-20261113`; the older `before-era-interfaces-20261111` checkpoint remains historical. The archive's local `recovery-index.json` maps every moved filename and removed duplicate; historical progress entries keep their original evidence paths and can be resolved through this index.

Removed only two byte-identical compiled duplicates (20,487,281 bytes), four old empty compiler temporary files and the empty `experiments` directory. Original game files, evidence, saves, dependencies, active candidates and concurrent cosmetic/tracker work remain preserved. The two `native-prototype/known-good-before-audio` and `known-good-before-sound-options` folders remain because current regression scripts read their manifests and bytes.

Eight redundant **local branch names** were removed after checking they were not checked out and that each exact tip remained an ancestor of the privately backed-up `origin/codex/playable-integration`. No commits, remote branches or milestone tags were removed. Recovery index:

| Removed local name | Retained commit |
|---|---|
| codex/native-guided-pose-continuation | ccbb861ea36619fb789aa38b9be3022012b0d61d |
| codex/native-save-load | e8c14c637d3aefd002db674d1efb76fbf04da94f |
| codex/native-stone-flame | c0dccfd408837297c0ba681543f8adc675873c13 |
| codex/stoneage4-integration | 3d46403c63260a4ad4ca6684389aa206de7feb8a |
| codex/stoneage5-integration | f502177e44e3e14c8cfd262e626de1b3dc1eb38f |
| codex/stoneage6-integration | 576e98c003b7867c98a3466eabaef054df841f52 |
| codex/tkt086-incline-settling | 6b153018c14297eb7d13b70aa90ac5966588bd74 |
| codex/tkt106-powerup-contact | bf3b8dc8a0b7b0646e9087ffecda793a93ccb1d2 |

Recreate a local name with `git branch <name> <retained-commit>` if needed. These indices describe storage cleanup, not acceptance or a main merge.

| Path | Purpose | Version-control treatment |
|---|---|---|
| native-prototype/main.cpp, *.h | Handwritten C++ menu and audio implementation/tests | Track, except generated-*.h |
| native-prototype/*.cjs, *.ps1, CMakeLists.txt | Local extraction, validation and build scripts | Track |
| Root *.cjs and *.py | Archive/graphics extractors and regression tests | Track |
| Root and native-prototype research *.md | Authored findings, behavior descriptions, limitations | Track |
| Root metadata CSVs, manifest.json, main-menu-structure.json | Resource/function/layout metadata and hashes, without payload bytes | Track |
| docs/ | Build instructions, repository policy and project organization | Track authored documents |
| scripts/ | Local repository configuration and review tooling | Track |
| game/ | Locally owned commercial game files / working copy | Local only |
| archive-samples/, graphics-decoded*/, main-menu-assets/, main-menu-cursor-assets/ | Extracted proprietary assets and asset manifests | Local only |
| native-prototype/assets/ | Generated indexed pixels, palette and WAV wrappers | Local only |
| native-prototype/generated-*.h | Generated widget definitions plus original game text | Regenerate locally |
| native-prototype/deps/, bin/ | Downloaded toolchain/SDL and compiled executable/DLLs | Local only |
| native-prototype/known-good-*/ | Historical audio verification fixtures still read by tests; other backups are consolidated under bin/build-archive | Local only; preserved |
| *evidence*.json, *snapshot*.json, selected-decompilations.c, supporting-decompilations.json | Raw analysis output, decompiled code, source-byte evidence | Local only pending separate review |
| Screenshots, test reports, native-settings.ini | Generated runtime evidence and personal state | Local only |

The exact positive list is `scripts/repository-policy.json`. `.gitignore` is generated from this list, denying every other file by default. Add a new authored file to the list and regenerate the review rather than force-adding an ignored file.
