## Original minimap keyboard zoom (2026-11-23)

The original command dispatcher42d490 maps comma/period scan codes33/34 through42dbf0/42dc00 into46d040. Comma subtracts8192 and period adds8192 from the map scale, clamped65536..196608. The existing Minimap owner already implemented that crop and icon-scale range, but normal gameplay had no callers. The shared controlled, unpaused normal-host keyboard path now passes these two keys to that owner. This does not change world-camera zoom, selection, physics, or add mouse/controller/touch gestures. Hidden-sidebar input preserves the map scale for its return; paused input does not change it. Other sidebar-button behavior is not inferred from its artwork.

Evidence: ev_07e7f809a14b141d874e2f25bad72865e295690fea919f833a0c45cb4bc8d53b (dispatcher), ev_12cf629c0082eb4f20145d194343b2c9316b50497eadb0309664086c8fbf707a / ev_23c62011bd4f121af926047a5319dd75af43610b402bc613185d9734af27ce3a (adapters), ev_870e6fa53849c97b8bd414e41b216734ee401085a1749c8ff1ffc7852012480d (scale mutation). Exact original efb9650f; excluded full records native-prototype/world-research/native-minimap-key-input-20261123.json. Actual normal Medieval1 host key-input course passed in2.417s on initial candidate, seven private files unchanged. Final build/install state is recorded in PROGRESS.md; this source result is not installation or human acceptance.
# Gameplay sidebar reconstruction

## Four-era panel-hidden borders (2026-11-11)

The normal host selects STON, MEDI, MODN or FUTU artwork from the local player's era. Pressing T uses that era's four original BRDN strips instead of cropping PANL. The source rectangles are top0,0,640,8; bottom0,472,640,8; left0,8,8,464; right632,8,8,464. The 8-pixel frame leaves the ordinary world aperture intact.

Generated `*-gameplay-border.bin` companions retain all source palette-index pixels and keep the existing TNSBv1/v2 sidebar caches unchanged for rollback compatibility. The approved widescreen extension preserves the original corner caps and side strips while repeating only the horizontal interior. This is a widescreen adaptation; the 640-pixel layout is the original artwork without that extension. Source checks independently compare all four eras against pinned archive offsets; native checks cover frame composition and the normal T/menu path.

## Current shared runtime (2026-10-22)

Both live levels now draw the recovered minimap, camera footprint/icons and original stone corner trim. After map drawing, the shared sidebar restores PANL pixels outside the diamond and overlays original idle corner widgets24..27/52..55. Their commands/hover states remain separate.

The right tall bar measures the object actually attached to the crane (maximum1024), confirmed by48ad10 pickup,48b0a0 release and4829d0 damage refresh through419a80. The previous selected-health field name was misleading; it is now carriedHealth. It remains unknown while seeking, absent or bound to unknown model health. Training component health initializes from the same original model table as source campaign components.

The left factory-view bar measures the local Part-o-matic intake child (maximum6144), confirmed419d20. Stone Age binds that existing live health; Training1 has no original factory, so none is invented. The bird-side update416d20 is a no-op in the original. These bindings do not claim a bird HP system or completed inventory/Tab/corner-button interaction.

The following sections retain historical reconstruction milestones.

The Training viewer restores the original Stone Age interface frame and idle
widgets from archive resource `0:0`, `STON/BODY/FORM`. This is a bounded artwork
slice. The minimap aperture remains empty: original terrain rasterization,
visibility/fog, camera footprint and map interaction have not been recovered.
Bird health, part health, Partomatic production/health, and sidebar commands are
not simulated by this artwork layer. No full-health values or map contents are
fabricated.

The original binding is explicit:41ba80 selects era0's STON immediate at
41baa1, calls432d20 at41bac7, then passes that buffer and STON tag to41bcb0
at41bade. 432d76–432d82 fetch archive group0/item0 through4354f0. Its file
fallback uses the literal `spanel.iff` at627100. This establishes the resource
selection independently of widget names. 41b100 submits four opaque frame
rectangles through4bd290.

`PANL` at resource offset60 supplies an opaque168×480 image at0,0. Its BODY
pixels start92. Three `BRDP` records at80732,84540,88348 supply the top
168,0,472,8; bottom168,472,472,8; and right632,8,8,464 borders. The resulting
world aperture is168,8 through632,472, with exclusive right/bottom edges. The
viewer keeps its existing terrain projection and offsets its startup camera for
that aperture. World mouse actions are restricted to the aperture.

The remaining33 records retain original widget IDs, positions, dimensions and
six BODY state slots where present. `HLTK` has no BODY. WINS/LOSE artwork,
panel-hidden BRDN borders and other eras are excluded from the cache. Idle draw
uses original six buttons0–5, inspection background12, bird-side background16,
unbound charge background6, and production meter background49/indicator51.
The original background images themselves contain red vertical bars. Those
static pixels do not represent measured health or an invented current value.
Minimap corner widgets52–55 and24–27 are preserved in the cache but are not
drawn because their active contexts remain unresolved. Buttons are artwork;
unimplemented original commands are not attached to them.

Original widget rendering at41ae80 passes mode1 to4bd310, selecting42aa10.
42aa774–42aa77f explicitly skip source zero pixels. The viewer consequently
uses zero-key transparency for widgets while copying PANL/BRDP opaquely,
including black pixels. Widget byte+0x67 bit1 is a dirty flag, not visibility:
416860 tests it and clears it after drawing. Byte+0x66 suppresses widget draws.

Readout research establishes that419a70 reads the inspected entity health via
41a0e0 (signed entity word+0x1da), calls419fe0 with maximum1024, updates fill17
or19, and moves marker18 to the resulting level. 419fe0 returns the missing
rows of the175-pixel bar. 419d20 resolves the player's Partomatic entity and
uses maximum6144 for fill46/marker47 with background45. 416cc0 submits that
fill. The optional artwork API accepts explicit selected/Partomatic values;
interactive Training leaves both unknown because those gameplay health systems
are not implemented. The helper's intermediate original fixed-point rounding
is not fully reproduced; it is currently unused by interactive Training.

416bf0 refreshes production meter widgets49/51 and conditionally draws fill50
from the original production state. The initial empty artwork is retained; no
production simulation or artificial fill is added. 43a230 was examined and is
status/Partomatic-health logic, not the minimap terrain renderer. 416d20 is a
stub, so it does not establish a bird-health implementation.

Preparation pins both the original archive and executable identities. The
local `TNSB` cache contains37 records and174025 bytes; it and commercial art
remain excluded from version control. `prepare-gameplay-sidebar.cjs` creates
the cache. `world-gameplay-sidebar.h` validates/loads it and draws indexed
source pixels through the Training world palette. Its native checks exercise
world-aperture preservation, pitch padding, keyed widget pixels and bar bounds.
`test-world-gameplay-sidebar.cjs` independently checks pinned source offsets,
rectangles, BODY states and identity/malformed guards, and compares a native
`--capture-gameplay-sidebar FILE` image against original source artwork. New
validation results are recorded in PROGRESS.md only after the checks run.

New source/capture validation on2026-10-16 passed938 checks covering172189
source-state pixels,28187 zero-key widget pixels, source/runtime cache equality
and one native capture with91904 exact source RGB comparisons. The capture was
visually inspected. Native suite totals are recorded separately by the main
integration workflow; they are not inferred from this JavaScript runner.


Factory binding dependency update (2026-10-20): the user confirms original sheep at the base accelerate production and the left resource/production meters and output order reflect the Part-o-Matic. Recovered419c60 scales unsigned stock over20 units;419640/4196b0 maps400-unit production progress horizontally. The new shared FactoryProduction backend and source-bound59-entry queue retain the authoritative stock/progress/order state. The source gameplay loop does not yet spend stock or advance that queue because actual output body/powerup registration is incomplete. Source HUD remains unbound; this is not permission to render an artificial production value or add guessed order controls. Clarify preview versus editable output order before connecting interaction handlers. See CRANE-GRABBING.md for evidence and lifecycle dependencies.


User original-game clarification (2026-10-20): output order is a read-only preview for the small tower beside the Part-o-Matic. Entries progress top-to-bottom; bottom is the next dispense. The top-left meter is progress toward that output. This resolves the earlier preview-versus-editable question; do not add queue editing commands.


## Live source factory view (2026-10-20)

The Stone Age source simulation now shares the era0 STON frame with Training and binds actual local factory stock/progress. The historical cache name is shared artwork only. SidebarReadouts keeps -1 for unknown values; source stock is explicitly converted from signed16 storage to unsigned16 display before scaling over20. The production marker uses4196b0's staged float/fixed conversions, including truncation; the original fill image is submitted beneath it. The current draw omits the original dirty/blinking refresh cadence. Default readouts preserve the existing Training artwork path. Selected/factory health and minimap state are still unbound; static artwork is not measured health.

Recovered416920 ->46c1c0/46c1e0 reads ten descriptors from the live cursor without mutation and wraps only when the source repeat flag permits it.46c380 draws successive models at18-pixel steps. The user confirms the next item is at the bottom and the preview is read-only. FactoryProduction.preview preserves descriptor bytes, finite exhaustion and wrapping. FactorySidebar reuses the same source model catalog as live output and never registers bodies or alters stock. Its half-scale native orthographic model projection and widget clipping are explicit portable presentation approximations; original small-model matrices, sprite-special conversion, palette/shadows and temporal refresh are incomplete. No output editor or artificial queue was introduced.

The source world uses the original aperture168,8 through632,472 and existing Camera bounds. Source focus and physical crane follow use that center,400,240; original-scale world rendering, terrain/picking coordinates and relative/body input remain shared. Frame composition masks world pixels outside the aperture. Live diagnostic overlays are omitted; existing automated captures retain them. Alt+WASD is unchanged; zoom remains deferred.

Evidence: factory-preview-render.json (416920/4169d0/416a50); factory-preview-content.json (46c1c0,41b470/41b5e0,41ab90); factory-preview-layout.json ev_0cdf5501dda5b4359ba184efdc28aa0d5cba3742e0f166329d1de84cd68d3469 (46c1e0); factory-preview-slots.json ev_40e38b6a0f6507c1dc4965385ab12d4e91303d97c47d9aaf580bcd1a879f7636 (46c380); factory-preview-projection.json (46c760/46c8a0); factory-preview-setup.json ev_066a282010438f5496b880176f9898f25bcdb13a12fc602713a7c314b8530a07 (46c290/46c630).52c5e0 is uninitialized data; its zero-byte static read did not recover runtime values. Closed factory-sidebar-* preserves49 UI records separately from the worker gameplay snapshot. See PROGRESS.md for actual tests and remaining dependencies.

Shared blitting now validates horizontal spans as well as rows, including the moved production marker. Focused pixel checks assert source marker offsets0/63/127 for progress0/200/399 and reject an out-of-bounds draw; complete current validation is recorded in PROGRESS.md.


## Minimap entry recovered (2026-10-21)

User requests the original viewport square and important-map-detail markers in both levels. New bounded static instructions identify41ad00 as the sidebar minimap pass: it checks448970, calls46d0b0 to prepare map texture crop, gets independent zoom via46d2b0, optionally clears screen8,8..144,144, draws the terrain polygon through46cfd0/43d520 and overlays markers via43a160.416660 calls this when its every-other-source-frame6433bc dirty request is set by425b70/416e60. This is not41d2xx background-window decoding,416d20 or43a230 (earlier wrong leads).46d040 changes map zoom in steps8192fixed, clamped65536..196608.43a160 calls ordered marker passes43ac90,43ac00,43ad00,43ab90,43aed0,43aab0,43a3d0. Exact projection/viewport outline, icon categories/palette/visibility and terrain source preparation remain unfinished; none is enabled in native yet. Continue with one shared minimap service for separate scene/mission loops after the requested crane shadow/cursor fixes. Original raw instructions remain in excluded local research.


## Original HEALTH inspection drawing (2026-10-31)

Recovered416ec0/4170e0 health bars now have a shared, read-only drawing implementation in GameplaySidebar. This is a dependency checkpoint on codex/sidebar-health-line, not activation of Tab or a playable HEALTH inspector. The installed normal executable remains22FB3CFB.

- Source419e20/419e60/419ee0/419fa0 map positive signed health to HLTK width using truncating division by1024. Receiver30..33 use2048 after the original parent-health lookup; class34 uses the shipped61f530 double0.00009765625 followed by truncation. Unsupported actor classes refuse. Class9 variants other than0/4 draw zero width as in416ec0.
- HLTK23 supplies x88/y251/width32/height3.41aae0 returns TWND13 height200: its extra stack arguments in the decompilation are NOT independent rectangle clamps. The normal640-mode tank rows therefore start at428 and step18; a single object starts426. The lower-resolution source branches retain spacing10/gap2. Source spans remain half-open through41b230.
-4194c0/4195a0 use the actual624580/624588 palette tables, neutral4e/55, and single-object66/c1. The source foreign-style predicate halves only the trailing endpoint, not measured health. Missing component UIDffff retains the previous row width, including initial0. Overfull values and reversed/empty remainder spans retain source behavior. Host output validates every nonempty span before writing.
- The output is transient draw geometry; live actor health, membership and ownership remain external canonical owners. This step creates no synthetic actors, inspection camera, health simulation, temporary controls or alternate demo.

Fresh validation: warning-as-error syntax check, final warning-as-error O2 build and --world-self-test passed.24 new independent source/golden-pixel/admission checks passed beside375510 existing sidebar checks. Logs: native-prototype/world-research/sidebar-health-bars-self.{stdout,stderr}.txt (stderr empty). Retained original evidence: sidebar-health-inspection-evidence-20261031.json. No broader native integration matrix or manual playtest was rerun for this read-only renderer addition.

Remaining normal-play integration: genuine current/previous inspected-object ownership (41a460 temporary hover restoration,41a4b0 non-tank inspection,41a3c0 ordered selection), native miniature-model context/projection and dynamic widget imagery, then factory-gated41aaf0 Tab switching in both scene loops. The retained native-enemy-hover-20261025.json already contains440560 and43fb20; reuse it rather than repeat analysis. Existing queue half-scale imagery is a historical portable approximation, not proof of the original HEALTH projection. Controller Tab wording/binding remains pending the user's answer; DpadDown currently means T/aperture, not Tab.

Normal-level benchmark when complete: Training3, select/hover a tank or loose part and press Tab with a live Part-o-Matic; inspect actual part models and per-part health, then switch back to the real production queue. Until selection, models and both modes compose in normal play, this milestone is a verified dependency rather than completed integration.


### Original miniature camera recovered (2026-10-31)

NativeRendererView now implements46c8a0 directly, borrowing the genuine camera Y and reusing4059a0. Its640-mode first tank row at widget origin0,164 / size48x48 yields source eyeX1365332 and eyeZ425984. Four448a80 conversions truncate extended intermediates, whereas the y/24 product alone spills to double. This is independent of4227b0's float/nearest-even contract.

During that integration, original4059a0 instructions proved the port had reversed the two projection branches. Source bit2 set is radius532920.75/extent0xad7a1; clear is1065841.5/0x15af42. Corrected shared matrices have independent literal-derived projection goldens. Full native matrix, world self-test and50 training lifecycle checks pass;11 new camera/profile checks. A projection-dependent pixel fixture now crops the actual quad rather than old fixed world coordinates; the source texture/blend kernel still receives an interior clipped rectangle.

The original scratch-model preparation is46b4f0 ->46c800, distinct from queue46c290/46c760. The camera dependency is complete; model geometry/pixel submission, current/previous inspected identity, dynamic widgets and ordinary Tab binding remain before normal-level activation. Reuse the existing native polygon/lighting/queue/pixel owners, and preserve unresolved constructor history rather than inventing display defaults.


### Original pixel composition and TBGC (2026-10-31)

41b470 is now implemented over the original736x552 indexed framebuffer and TWND13 dimensions. It maps raw0 to opaque0x71,ff to keyed0, then casts offset shadows in the original x-major/y-minor order, excluding already-shadow-colored pixels. It preserves existing opaque targets and cannot recursively extend a newly cast shadow. It does not rasterize models or own their animation/state.

STON TBGC DATA is at original0:0 resource226568, hex005c000500030000.41caad/41cab8/41cac3 read bytes1,3,5 only: palette92,offsetX5,offsetY3. The preparer writes those to a20-byte TNMS companion, training1-sidebar-miniature.bin. Existing TNSBv1/artwork bytes remain unchanged so the installed executable is compatible. The current loader accepts absent companion as unknown, and miniature composition refuses unknown style; it never invents default colors. Build-world prepares/copies both cache files. Generated caches remain ignored.

Fresh validation:957 independent source/cache checks (172189 source pixels,28187 keyed zero texels),16 native composition/style/golden-pixel checks, retained11 camera/24 health-bar checks and50 training lifecycle checks pass. The old standalone capture flag is no longer routed by the combined frontend; its earlier test attempt timed out and is not an image-validation result. test-world-gameplay-sidebar.cjs now defaults to source/cache validation; --capture-executable PATH retains the independent BMP comparison for an explicitly compatible standalone target. Native drawing/composition runs through existing --world-self-test; no new game debug command or demo was added.

Remaining: feed genuine scratch-model packets/pixels into this compositor, then current/previous inspected actor, dynamic widget state and ordinary Tab switching. This is not yet a normal-level HEALTH inspector.


## Native production-preview integration (2026-11-01)

Normal unified source scenes now use NativeSidebarModelPainter via FactorySidebar's native callback. The old half-scale icon adapter is skipped by that constructor path; it remains only for unbound historical artwork fixtures. This is ordinary level rendering, not a demo or new inspection command.

The painter borrows the scene's original enabled-bank model/runtime/pixel data and reuses existing native vertex projection, source normal lighting, reverse face iteration, queue3 sorting and pixel kernels. It retains only source scratch matrix/vertices/queues/indexed output.46c380's18-pixel stepping feeds real FactoryOutput.model values; original467ae0 chooses small cached aliases. Radar leading faces use46ac60/46ac30 color0 on a draw-local copy.41b470 and TBGC then compose the complete widget, including inter-item shadows; shadows are not pre-baked per icon.

LevelSimulation retains one native resource context for those assets. Later full native startup should reuse its prepared catalogs/view/pixels and finish the remaining actor/renderer owners; it is not yet a complete native world frame. No actor allocation, production mutation, RNG draw or extra update clock is introduced by the preview. Cached indexed output is invalidated by source model/primitive inputs, so ordinary queue changes and mutable model colors/flags are reflected.

Fresh validation:49 native painter checks,9 actual StoneAge1 preview/state/pitch/cache checks,19 normal level/menu lifecycle checks and50 training lifecycle checks pass with warning-free O2. All three final stderr logs empty. The real source-level base capture refreshed2026-11-01T05:21:33Z was visually reviewed. Existing test diagnostics are separate from ordinary gameplay. Normal benchmark is StoneAge1L:0's left production list and its advance after an output. Manual native-game comparison is pending. HEALTH/Tab and inspected-actor binding remain the next integration step.
