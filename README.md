# Tanktics native port

A work-in-progress reconstruction of **Tanktics** for modern Windows, built in C++ and SDL3.

Tanktics is a strategy game about building tanks from interchangeable parts, moving them with a flying crane, and commanding them through a world powered by sheep. This project aims to preserve the original game's look, sound, missions, and behavior while rebuilding its engine to run natively on modern systems.

## What is being built?

The goal is a complete, faithful version of the original game. Development combines research into the original program with implementation and testing in a playable native build.

Current development includes:

- Original menus, music, videos, and in-game artwork.
- Mouse, keyboard, and DualSense controller support.
- Crane movement, magnet pickup, tank assembly, and commands.
- Training and campaign gameplay, with ongoing work on combat, physics, effects, and mission behavior.

**The game is not complete yet.** Support varies by mission and system, and the development build still has bugs. Some recovered systems are tested separately before they are connected to normal gameplay.

## Getting started

This is a source repository, not a standalone game download. You need your own copy of Tanktics for the original game data. Commercial game files, music, videos, and extracted artwork are not included.

- **[Build instructions](https://github.com/MikuruSaori/Tanktics/blob/codex/playable-integration/docs/BUILD.md)** — local setup and development build notes.
- **[Current development status](https://github.com/MikuruSaori/Tanktics/blob/codex/playable-integration/docs/PROGRESS.md)** — implemented features, known limitations, and ongoing work.
- **[Project map](docs/PROJECT-MAP.md)** — an overview of the source and tools.
- **[Modernization notes](https://github.com/MikuruSaori/Tanktics/blob/codex/playable-integration/docs/MODERNIZATIONS.md)** — deliberate changes from the original behavior.

The `main` branch preserves the accepted baseline. Newer playable development lives on [`codex/playable-integration`](https://github.com/MikuruSaori/Tanktics/tree/codex/playable-integration); other branches contain focused experiments and engine research. Development progress does not imply that every change is available on `main`.

## Reporting problems

A useful report includes the mission, what you did, what happened, what you expected, and the build you tested. Screenshots or short recordings help when the problem is visual.

## About this project

This is an independent reconstruction, not an official Tanktics release. Original game assets remain separate from the authored source. Technical research and detailed development history are kept in the documentation.
