# Project map

Existing paths are retained to preserve tool imports and research links; no original files were moved or deleted.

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
| native-prototype/known-good-*/ | Complete historical working backups | Local only; preserved |
| *evidence*.json, *snapshot*.json, selected-decompilations.c, supporting-decompilations.json | Raw analysis output, decompiled code, source-byte evidence | Local only pending separate review |
| Screenshots, test reports, native-settings.ini | Generated runtime evidence and personal state | Local only |

The exact positive list is `scripts/repository-policy.json`. `.gitignore` is generated from this list, denying every other file by default. Add a new authored file to the list and regenerate the review rather than force-adding an ignored file.
