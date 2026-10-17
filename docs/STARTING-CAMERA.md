# Original camera setup

The working preview restores the first Training map's setup framing, recovered through REA/Ghidra from the owned executable. This is original initialization behavior, not a modernization. It does not yet reproduce the settled player-follow view or the briefing tour; no original runtime screenshot comparison has been performed.

## Setup and projection

High-resolution initializer `0x4488f0` and low-resolution initializer `0x448930` call `0x447bf0`. At 640 x 480, the original 160px side panel and 8px borders leave a 464 x 464 terrain viewport. The 63-sample map has a 2976 x 1674 projection extent. Setup centers each scroll range using two separate integer divisions, giving scroll (1260, 609). Adding the preview raster's 48px margin gives asset crop (1308, 657). Legacy terrain/capture inspection still displays the full640?480 canvas. Interactive Training now restores the original sidebar and border, with world aperture168,8 through632,472; its full-screen crop is offset to1140,649 so the aperture still starts at original world crop1308,657. Home restores that setup position; target framing centers on400,240 in this mode. See GAMEPLAY-SIDEBAR.md.

`world-camera.cjs` records the recovered arithmetic, including low-resolution rounding. Generated TNKW version-2 assets carry the initial crop coordinates; the native reader also supports version-1 caches with their former centered framing. Terrain indices, heights, palette and blending are unchanged.

## Later camera ownership

`0x425900` computes targets for player-follow, explicit coordinates and named entities. `0x447410` moves toward the target by a quarter of the remaining displacement per update; its following clamp routine constrains scroll. Player targeting depends on runtime entities and terrain height, so a guessed static player position is not substituted.

Script registration maps commands 24/25/26 to handlers `0x4bb660` (player follow), `0x4bb680` (object follow) and `0x4bb6c0` (explicit ground coordinates). Level loading `0x42e4c0`, record reader `0x434a50` and argument readers `0x434d30`/`0x434dd0` establish the serialized trigger layout. The hash-pinned first Training inspector decodes 356 records and finds 39 camera commands in success branches. The first is conditional, at record index 34, and follows object reference 0; it is not an unconditional startup-camera declaration. The inspector does not execute conditions, actions or timing and is not a general level parser.

## Reproduce and evidence

Run from the repository root:

```powershell
node scripts/inspect-starting-camera.cjs
node native-prototype/test-world-camera.cjs
powershell.exe -NoProfile -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
node native-prototype/test-world-preview.cjs
```

Validation: 21 camera/research checks, 20 native checks and 156 preview checks passed, including all 307,200 SDL readback pixels. The blended terrain-index SHA256 remains `1dd481c6f4f291e0288144bef96ff13f62f85a4a9dcebef5e85cf0b331156630`. These establish consistency with recovered setup arithmetic, not a complete original runtime comparison.

Raw evidence and snapshot remain excluded locally under `native-prototype/world-research/starting-camera-evidence.json` and `starting-camera-snapshot.json`. Key retained observations: setup `ev_fb47ed33570b06d36862e7e676a7bf9ce75814a56e7cb0ce99c6258941d3f4c1`, target selection `ev_05e5653e85ecae5c328235cc5441182aa075c803d9913d2e225c52fc1711ecad`, trigger reader `ev_81cf1f7ebe81a5a40e74c79c14c7e6bb5d0af718d156aeb10d969fccd7812527`. Asset identity is pinned in the inspector. No commercial data or raw decompilation is distributed.
