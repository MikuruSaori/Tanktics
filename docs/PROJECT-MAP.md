# Project map

Tanktics is a C++17/SDL3 native port for Windows and Android. The two platforms share gameplay code; Android adds touch controls and mobile presentation.

## Current source

| Platform | Branch |
| --- | --- |
| Windows | [codex/pc-display-aspects](https://github.com/MikuruSaori/Tanktics/tree/codex/pc-display-aspects) |
| Android | [codex/android-core-sync](https://github.com/MikuruSaori/Tanktics/tree/codex/android-core-sync) |

Use the platform branch when following the [build guide](BUILD.md). The default branch's landing page describes the project; the current platform implementations are linked above.

## Repository layout

| Path | Purpose |
| --- | --- |
| `native-prototype/main.cpp` | Menus and the combined application frontend |
| `native-prototype/world-*.h`, `world-preview.cpp` | Gameplay, missions, rendering, sound, and focused regressions |
| `native-prototype/prepare-*.cjs` | Extract and prepare local game assets |
| `android/` | Android application, Java integration, and native build configuration |
| `scripts/` | Android build/preparation scripts and repository tooling |
| `docs/` | Setup, technical findings, and development references |
| Root extraction tools | Original archive and resource analysis |

## Local runtime data

These folders are needed by a prepared working copy but are not included in Git:

| Path | Contents |
| --- | --- |
| `game/` | Original game data and locally prepared media |
| `native-prototype/assets/` | Generated menu artwork, fonts, and audio |
| `native-prototype/bin/world-assets/` | Generated level and shared gameplay resources |
| `native-prototype/bin/` | Compiled Windows programs and runtime libraries |
| `native-prototype/deps/` | Local compilers, SDL, and Android build dependencies |
| `native-prototype/saves/` | Local saved games |

## Developer references

- [Asset and source policy](VERSION-CONTROL.md)
- [Intentional modernizations](https://github.com/MikuruSaori/Tanktics/blob/codex/pc-display-aspects/docs/MODERNIZATIONS.md)
- [Current engineering handoff](https://github.com/MikuruSaori/Tanktics/blob/codex/pc-display-aspects/docs/PROGRESS.md)

Detailed research documents remain available for development. They describe the evidence and limitations at the time they were written; use the current engineering handoff for present implementation status.
