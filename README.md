# Tanktics

A native port of **Tanktics** for modern **Windows**, with a fully featured **Android mobile port**, built in C++ and SDL3.

Build tanks from interchangeable parts, command them with a flying magnet, and put sheep to work. This project preserves the original game's art, sound, missions, and unusual mechanics while bringing it to modern PCs and phones.

Tanktics is fully playable from start to finish on Windows and Android. Ongoing updates focus on bug fixes and quality-of-life improvements.

## Download

**Windows:** [Download Tanktics-Windows.zip](https://github.com/MikuruSaori/Tanktics/releases/download/release-v0.6.0/Tanktics-Windows.zip), extract the entire ZIP into a writable folder, and open **Tanktics.exe**. Includes the game data, movies and music; no building or separate download is needed. Requires 64-bit Windows 10 or 11.

**Android:** [Download Tanktics-To-Go.apk](https://github.com/MikuruSaori/Tanktics/releases/download/release-v0.6.0/Tanktics-To-Go.apk) on your phone, open it and follow Android’s installation prompts. The APK includes all game data, movies and music. Requires Android 9 or newer and a 64-bit ARM device.

**Already playing?** [Download the update](https://github.com/MikuruSaori/Tanktics/releases/tag/release-v0.6.0). Windows users should extract the small **Tanktics-Windows-Update.zip** into their installation’s **native-prototype/bin** folder after closing the game. Android users can install the new APK over the existing app; do not uninstall first. Your saves and settings are retained.

Want to build from source? See the **[build guide](docs/BUILD.md)** for original game data, CD/ISO instructions and developer builds.

**Experimental co-op** supports campaign play on Windows and Android, with split-screen on Windows. See the [release notes](https://github.com/MikuruSaori/Tanktics/releases/tag/release-v0.6.0) for controls and setup.

On mobile, **Controls > Help** is available from the main and pause menus.

## Source code

Source for this release:

| Platform | Source |
| --- | --- |
| Windows | [Windows 0.6 source](https://github.com/MikuruSaori/Tanktics/tree/windows-release-v0.6.0-mouse-fix) |
| Android | [Android 0.6 source](https://github.com/MikuruSaori/Tanktics/tree/android-release-v0.6.0) |

For the source layout and developer references, see the [project map](docs/PROJECT-MAP.md).

## Optional modernizations

Open **Options > New Stuff** from the main menu, or **New Stuff** while paused. These settings apply to PC and Android and are saved between sessions.

- **Hovered Part Highlight** - Adds a pickup glow so loose parts and powerups are easier to spot
- **Smooth Motion** - Adds 60 FPS movement interpolation over the original roughly 20 FPS
- **Skyboxes** - Replaces the original game’s black void beyond the map edges with themed skies
- **Camera Zoom** - Lets you zoom out for a wider battlefield view<br>
  **Mouse:** scroll wheel · **Mobile:** pinch
- **Tanks Push Parts** - Lets tanks push loose parts and powerups aside to reduce navigation blockages
- **Group Selection** - Selects multiple tanks with a drag box for easier group commands<br>
  **Mouse/keyboard:** Shift + left-drag · **Mobile:** long-press and drag
- **Smart Tanks** - Improves route planning, bottleneck waiting, and enemy patrol retaliation
- **Live Menu Backdrop** - Shows roaming tanks and battles across the first two levels of each era behind the menus; turn it off for the original black background
- **Thunderstorms** - Adds occasional rain, thunder and lightning, with changing skies and water dripping from tanks

All are enabled by default except **Thunderstorms**.

## Report a problem

Please include the platform, mission, what you did, and what went wrong. Include the build version if available. A screenshot or short recording helps with visual problems.

This is an independent project, not an official Tanktics release. **The Windows ZIP and Android APK are self-contained. Setup and source builds require your own original game files.** Original assets are kept out of the source-code repository.
