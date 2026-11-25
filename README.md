# Tanktics native port

A native port of **Tanktics** for modern Windows, with a fully featured **Android version of the game**, built in C++17 and SDL3. The Android port includes touch gestures, on-screen controls, mobile menus, and haptic feedback alongside the shared training, campaign, and time trial gameplay. Development and fidelity fixes are ongoing.

Current playable source is backed up on [the PC development branch](https://github.com/MikuruSaori/Tanktics/tree/codex/tree-shadow-layering) and [the Android development branch](https://github.com/MikuruSaori/Tanktics/tree/codex/android-core-sync). Main remains the accepted recovery baseline. Original game graphics, audio, and other commercial data are generated locally from an owned copy and are not uploaded. See [current progress](docs/PROGRESS.md) for exact installed-source checkpoints and known limits.

- [Build from source and an owned game copy](docs/BUILD.md)
- [Current progress and session handoff](docs/PROGRESS.md)
- [Mission-briefing research](docs/MISSION-BRIEFING.md)
- [World-rendering findings and separate Training terrain preview](docs/WORLD-RENDERING.md#first-training-terrain-preview)
- [Accepted terrain transition blending](docs/TERRAIN-BLENDING.md)
- [Training action sounds](docs/WORLD-ACTION-AUDIO.md)
- [Crane interaction and limits](docs/CRANE-GRABBING.md)
- [Intentional modernizations](docs/MODERNIZATIONS.md)
- [Move an existing working copy](docs/BUILD.md#relocate-an-existing-working-copy)
- [Project map](docs/PROJECT-MAP.md)
- [Version-control and asset policy](docs/VERSION-CONTROL.md)
- [Main-menu research](main-menu-findings.md)
- [Sound Options research](native-prototype/sound-options-findings.md)
- [Campaign Select and Credits](native-prototype/campaign-credits-findings.md)

The source proposal excludes game files, extracted assets, generated localized headers, compiled programs, dependency packages, screenshots and raw reverse-engineering evidence. Existing local files remain in place. Links in older research notes may refer to these local-only files.

The owner approved the initial 52-file source-only commit to `https://github.com/MikuruSaori/Tanktics.git`. GitHub private visibility was reverified on 2026-10-16. Git LFS is not enabled. Source and reviewed research belong in Git; original commercial assets remain local. See the version-control policy for resource hashes and future allowlist additions.
