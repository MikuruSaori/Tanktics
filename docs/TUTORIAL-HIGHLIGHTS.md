# Training tutorial markers

2026-10-16, feature/tutorial-highlights. The accepted recovery point is main/v0.3.11. This feature implements the original tutorial's animated target arrows; user comparison is pending.

## Recovered behavior

Training L:24 issues sixteen highlight-on actions63 and corresponding clear actions64. Targets are the seven tank components and nine switches. Action63 takes both a named reference and an animation number; every Training request selects7. The prior interpreter retained only an on/off flag. It now preserves the sequence and a restart revision as well.

Script dispatch4bc000 resolves the named object through4bc040 and calls440ce0. Clear4bc0f0 calls440d40. These script paths were corroborated with local original x86 disassembly; fresh default Ghidra analysis does not identify4bc000 as a function. Setter440ce0 stores sequence at entity+1e3, resets the packed frame/countdown at+1e4, and sends the first marker index to render-node+30 through466330. Clear sets sequence255 and marker123, the renderer's no-marker sentinel. These fields do not recolor the object's material.

Initialization440e60 allocates seven earlier sequences, then441200 creates sequence7: six frames0–5, dwell1, looping. Advance440d90 processes each entity;440d60 visits the active entity pool from43f350. The viewer applies the recovered sequence on its existing49ms simulation updates, initially frame0 and nominally294ms per cycle. Exact phase relative to original input, script and rendering has not been compared at runtime.

Descriptor loader470000 selects19:0 through4346f0/434729/4354f0, and47010d/466010 populates six-byte records at528000. The first six source rows are named SKULL_0–5, but their high-resolution artwork visibly depicts bouncing downward white/gray arrows. Their rectangles are X224, Y42/74/106/138/170/202, 32×32. The texture is the last loaded common texture:52e6d8 maps to archive11:16 in the current high-resolution mode (common count17 from46e060/46e760; local binding4336b6). The same coordinates in11:8 are unrelated art; no low-resolution variant is claimed.

Renderer402000/404b0c checks marker!=123 and object-visible bit16, then appends a screen-aligned sprite into queue4. Ordinary mesh projection places it32 pixels immediately above the clipped object screen top, centered on the projected object originX. It uses the original inclusive atlas endpoints and a32×32 screen quad. Descriptor type O selects flags0x12; the sprite renderer43d8ea calls461289, skipping source index0. It has no blend tint or invented halo. Queue drain46abf0 draws queue4 after the other object queues.

## Viewer integration and limits

The original six cutouts are prepared into an excluded6,256-byte TNSC cache. Display markers follow current component poses, including lifted, moving and tilted parts, and the existing switch sprite bounds. Red/orange blinking, depressed green switches, source meshes and coverage remain intact. Script clear, removal and reset suppress the cue. Repeated highlight requests restart the animation. Markers render after scene objects/forcefields and before the inspection HUD.

This remains a bounded reconstruction: only sequence7 is supported. Camera/viewport geometry, mesh edge rounding and bounding-rectangle visibility use the current viewer. The original alternate404ada bounds branch remains unresolved. Original rendering also expands the cached object's screen rectangle to include the marker; whether that changes original picking needs a separate input trace. This feature leaves the existing crane/selection picking adapter in place. No new modernization is classified. Continuous original camera following, gate transform effects, narration and later combat remain separate.

## Validation

The preparation verifies the pinned archive/executable hashes, exact441200 initializer bytes, original descriptor rows and texture bounds. Tests compare all6,144 source pixels and zero masks. Native tests cover the original intro scheduler, phase/restart/clear/reset, all sixteen target references, rotations/tilt/lift/motion/removal, clipping, switch artwork isolation and actual indexed compositing. Native captures compare every pixel against a marker-free baseline plus the independently extracted atlas cutout for all six phases above tracks and the first shielded button. These establish reconstruction consistency, not original-game runtime equivalence.

Local raw evidence/snapshot and captures remain under native-prototype/world-research and are excluded from Git. Run from the repository root:

```powershell
powershell -ExecutionPolicy Bypass -File native-prototype/build-world.ps1
node native-prototype/test-world-highlights.cjs
native-prototype/bin/tanktics-world.exe --training-test
```

For isolated captures use `--capture-highlight FILE.bmp REF PHASE`, with REF0–6 or10–18 and PHASE0–5; phase-1 provides the same camera/scene without an arrow.

## Evidence ledger

| Original function | Fresh REA evidence |
|---|---|
|440ce0 set sequence|ev_7f89bcf9e30e815fdccb927f42d7817f98546bec7b03ef2d3c29e62501f94199|
|440d40 clear sequence|ev_17cb65aa4a79838d6b0bbd7a6ca68afeef36f82a17bc513ff73046f40b56fdc8|
|440d90 advance|ev_19427de4ce6a4ebbe3558f5b1a0d59417032cd3bac07b73ae1723acbe0228cbd|
|441200 six-frame initialization|ev_786d1ffbddfacd04a2ffc028904cd1f4661343e66127ff64301d361e2b58ffc2|
|440e60 initializer order|ev_1d17049642342912bfd65d93654cccd03d7573264778e1028cddb547353d1f91|
|466330 node marker setter|ev_55343dbf7857a873507e453420cb340f6d68ebc29a367c1d6150b3d989461824|
|402000 marker rendering|ev_ed9878a1e04c95b4985b52fbd6ac430ccb564c423996ddb9c48244f183de253c|
|46abf0 queue order|ev_767f5760f751b9475a5e73d240910287a00ea0a3d7f0dc71e710f717ba5d5175|
