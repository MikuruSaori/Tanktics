# Tanktics native port

A native port of **Tanktics** for modern Windows, with a fully featured **Android version of the game**, built in C++ and SDL3.

Tanktics is a strategy game about building tanks from interchangeable parts, moving them with a flying crane, and commanding them through a world powered by sheep. This project aims to preserve the original game's look, sound, missions, and behavior while rebuilding its engine to run natively on modern systems.

## What is being built?

The goal is a complete, faithful version of the original game. Development combines research into the original program with implementation and testing in a playable native build.

Current development includes:

- Original menus, music, videos, and in-game artwork.
- Mouse, keyboard, and DualSense controller support on PC.
- A fully featured Android port with touch gestures, on-screen controls, mobile menus, and haptic feedback.
- Crane movement, magnet pickup, tank assembly, and commands.
- Training, campaign, and time trial gameplay, with ongoing fidelity and bug fixes.

**Development and testing are ongoing.** The Android version brings the shared game content and systems to phones, with controls and presentation adapted for mobile. Bugs and fidelity issues are tracked as the native port is finalized.

## Getting started

This is a source repository, not a standalone game download. You need your own copy of Tanktics for the original game data. Commercial game files, music, videos, and extracted artwork are not included.

- **[Build instructions](https://github.com/MikuruSaori/Tanktics/blob/codex/tree-shadow-layering/docs/BUILD.md)** — local setup and development build notes.
- **[Current development status](https://github.com/MikuruSaori/Tanktics/blob/codex/tree-shadow-layering/docs/PROGRESS.md)** — implemented features, known limitations, and ongoing work.
- **[Project map](docs/PROJECT-MAP.md)** — an overview of the source and tools.
- **[Modernization notes](https://github.com/MikuruSaori/Tanktics/blob/codex/tree-shadow-layering/docs/MODERNIZATIONS.md)** — deliberate changes from the original behavior.

The `main` branch preserves the accepted baseline. The newest playable PC source is on [`codex/tree-shadow-layering`](https://github.com/MikuruSaori/Tanktics/tree/codex/tree-shadow-layering), and the Android port is backed up on [`codex/android-core-sync`](https://github.com/MikuruSaori/Tanktics/tree/codex/android-core-sync). Installed-source checkpoints are preserved with tags. Development progress does not imply that every change is available on `main`.

## Reporting problems

A useful report includes the mission, what you did, what happened, what you expected, and the build you tested. Screenshots or short recordings help when the problem is visual.

## About this project

This is an independent reconstruction, not an official Tanktics release. Original game assets remain separate from the authored source. Technical research and detailed development history are kept in the documentation.
