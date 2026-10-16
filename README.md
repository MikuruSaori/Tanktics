# Tanktics native reconstruction and research

Private development repository for the C++17/SDL3 Windows prototype and the tools used to understand a locally owned copy of Tanktics. Stable milestone: `v0.3.2`, adding a separately launched first Training terrain preview to the accepted Main Menu, Sound Options, Campaign Select, six level-selection layouts and scrolling Credits. Original graphics/audio are extracted locally at build time, and progression locks are preserved. The terrain preview and original transition blending are accepted; objects, dynamic camera following, briefing and gameplay remain incomplete. The water development branch adds the first Training map's three animated water regions and awaits visual acceptance; see [water findings](docs/WATER-RENDERING.md). The accepted camera update restores original setup framing; see [camera findings](docs/STARTING-CAMERA.md).

- [Build from source and an owned game copy](docs/BUILD.md)
- [Current progress and session handoff](docs/PROGRESS.md)
- [Mission-briefing research](docs/MISSION-BRIEFING.md)
- [World-rendering findings and separate Training terrain preview](docs/WORLD-RENDERING.md#first-training-terrain-preview)
- [Accepted terrain transition blending](docs/TERRAIN-BLENDING.md)
- [Intentional modernizations](docs/MODERNIZATIONS.md)
- [Move an existing working copy](docs/BUILD.md#relocate-an-existing-working-copy)
- [Project map](docs/PROJECT-MAP.md)
- [Version-control and asset policy](docs/VERSION-CONTROL.md)
- [Main-menu research](main-menu-findings.md)
- [Sound Options research](native-prototype/sound-options-findings.md)
- [Campaign Select and Credits](native-prototype/campaign-credits-findings.md)

The source proposal excludes game files, extracted assets, generated localized headers, compiled programs, dependency packages, screenshots and raw reverse-engineering evidence. Existing local files remain in place. Links in older research notes may refer to these local-only files.

The owner approved the initial 52-file source-only commit to `https://github.com/MikuruSaori/Tanktics.git`. GitHub confirmed private visibility on 2026-10-15. Git LFS is not enabled. Source and reviewed research belong in Git; original commercial assets remain local. See the version-control policy for resource hashes and future allowlist additions.
