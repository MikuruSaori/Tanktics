# Tanktics

A native port of **Tanktics** for modern **Windows**, with a fully featured **Android mobile port**, built in C++ and SDL3.

Build tanks from interchangeable parts, command them with a flying magnet, and put sheep to work. This project preserves the original game's art, sound, missions, and unusual mechanics while bringing it to modern PCs and phones.

## Windows and Android

- **Windows:** mouse and keyboard controls, optional controller support, and adjustable display and mouse settings
- **Android:** touch gestures, on-screen controls, haptic feedback, and mobile menus with built-in gesture help
- **Game modes:** training missions, campaigns, and time trials
- **Optional improvements:** smooth motion, camera zoom, group selection, and tanks that push loose parts

The port is playable and in active testing. Bug fixes and work to match the original game's behavior are ongoing.

## Play or build

**Windows:** [Download Tanktics Setup](https://github.com/MikuruSaori/Tanktics/releases/download/setup-v1/Tanktics-Setup.exe), choose your original English game folder or RIP ZIP, and let setup build the port and create a desktop shortcut. Movies, CD music and build tools are prepared automatically.

**Android:** [Download Tanktics-To-Go.apk](https://github.com/MikuruSaori/Tanktics/releases/download/android-preview-20261129/Tanktics-To-Go.apk) on your phone, open the file and follow Android’s installation prompts. This full package includes the game data, movies and music; no compiling or separate data download is needed. Requires Android 9 or newer and a 64-bit ARM device.

Windows setup builds locally using your own original data. Both versions are in active testing.

After setup, launch Tanktics from the Windows desktop shortcut or the Android app icon. On mobile, **Controls > Help** is available from the main menu and pause menu.

See the **[setup and source-build guide](docs/BUILD.md)** for supported original files, CD/ISO instructions, source builds and the Android developer workflow.

## Source code

Use the platform branch for the current implementation:

| Platform | Source |
| --- | --- |
| Windows | [PC development branch](https://github.com/MikuruSaori/Tanktics/tree/codex/pc-display-aspects) |
| Android | [Android development branch](https://github.com/MikuruSaori/Tanktics/tree/codex/android-core-sync) |

For the source layout and developer references, see the [project map](docs/PROJECT-MAP.md).

## Optional modernizations

Open **Options > New Stuff** from the main menu, or **New Stuff** while paused. These settings apply to PC and Android and are saved between sessions.

| Setting | What it does |
| --- | --- |
| Hovered Part Highlight | Adds a pickup glow to loose tank parts and powerups under the crane’s hover marker |
| Smooth Motion | Smooths displayed movement between game updates without changing game speed |
| Skyboxes | Adds themed sky backgrounds beyond the edges of the map |
| Camera Zoom | Lets you zoom the world view in or out while keeping the interface readable; use the mouse wheel on PC or pinch on mobile |
| Tanks Push Parts | Lets friendly and enemy tanks push past loose parts and powerups instead of treating them as route obstacles; dense piles can still jam |
| Group Selection | Drag a box to select friendly tanks together; tanks inside glow green before release. Use Shift + left-drag on PC, L2 + Cross-drag on controller, or long-press and drag on mobile |

All are enabled by default except **Camera Zoom**. Existing saved preferences are preserved.

## Report a problem

Please include the platform, mission, what you did, and what went wrong. Include the build version if available. A screenshot or short recording helps with visual problems.

This is an independent project, not an official Tanktics release. **Windows setup and source builds require your own original game files. The Android APK is self-contained and includes the game data, movies and music.** Original assets are kept out of the source-code repository.
