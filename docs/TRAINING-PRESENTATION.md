# Training presentation

The Training viewer uses the original game font for tutorial messages. It renders text over the scene with a transparent background. The user requested text in the middle of the screen; the current adapter centers each wrapped line and centers the complete message block vertically in the 640 by 480 logical viewport.

## Recovered font

The pinned executable is SHA256 `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`; the archive is SHA256 `65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f`. The findings below come from original executable instructions inspected with the local LLVM disassembler and original resource bytes. They are static findings, not a newly recorded original runtime comparison.

| Original address | Finding |
| --- | --- |
| `0x4bb5e0`, `0x4bb620` | Script message actions obtain mission text through `0x41ea10`/`0x41ea40` and enqueue it through `0x43d350`. |
| `0x417350` | Consumes that queue through `0x43d470`, then passes messages into `0x4173d0`. |
| `0x4173d0`, `0x417480`, `0x4175c0` | Retain message text and draw it using the font pointer at `0x66d428`. The original also has a message history and gradual character reveal; this font slice does not reconstruct that full display state machine. |
| `0x41bba0` | Calls font loader `0x40f9f0` with slot **3** and stores its result at `0x66d428`. This establishes the font selection independently of asset names. |
| `0x40f9f0`, `0x433d30` | Load the matching metadata and pixel resources, **14:3** and **15:3**. |
| `0x40f1c0` | Draws each glyph from its indexed pixel span and advances by its stored width, without an added character gap. |
| `0x40f550`, `0x40f7a0` | Sum glyph widths for text measurement and obtain the maximum glyph height for line advance. |

Resource 14:3 contains 256 records of eight bytes: little-endian unsigned 16-bit width, unsigned 16-bit height and unsigned 32-bit pixel offset. Resource 15:3 contains 38,835 original indexed pixels. Maximum glyph height is **21 pixels**; for example, `A` advances 14 pixels and `M` advances 17. The original loader zeroes a larger runtime font structure; extra unused slots are not invented in the bounded cache.

The glyphs use original scene palette entries 112, 126, 127, 128 and 135, with index 0 transparent. Their RGB values are respectively `(20,20,20)`, `(200,252,240)`, `(164,228,216)`, `(132,208,192)` and `(4,56,56)`. These source pixels include their dark edging. The renderer preserves those colors and adds no substitute font, constant recolor or additional shadow.

The local cache `native-prototype/world-assets/training1-font.bin` contains a bounded TNTF version 1 header followed by unchanged metadata and pixels. Preparation verifies the executable/archive identity and the exact slot-3 binding instructions. Commercial font bytes, generated caches, screenshots and research files remain excluded from Git.

## Placement and reconstruction limits

The original `0x4175c0` sets a left-aligned text rectangle with horizontal bounds 10 through 630 and bottom bound 250. Its top bound is either 10 or 170, selected by `0x448970`, which reads the boolean at `0x66aeb8`. The meaning of that mode is unresolved. This is not sufficient evidence to claim the original always centers text or always uses the 170-pixel top bound.

The adapter retains the original 620-pixel wrapping width and glyph advances, then centers the result as requested by the user. Centering, whitespace normalization, long-word fallback and showing the complete current script message are explicit presentation choices for this viewer, not newly established original behavior or a newly classified modernization. All 66 first-Training messages are printable ASCII; none contain formatting controls, explicit newlines, leading whitespace or empty strings. Four messages contain trailing spaces, which are ignored for centering. The byte-based renderer is bounded to this verified English text set; it does not claim to implement the original UTF-16 localization mapping for other missions/languages.

## Tank command markers

The viewer replaces the temporary green ground ring and yellow destination cross with original command artwork. Friendly tank hover uses original 3D model **663**; a selected tank's valid terrain-order cursor uses model **664**. These are meshes in common model bank **12:0**, with unchanged vertices and flat faces. They move with the pointer's world target. No evidence establishes the old persistent destination cross as an original feature, so no persistent destination marker is synthesized.

The selected tank also has an original **2D radar marker**. Original selection action `0x41a3c0` obtains the radar with `0x48c550` and starts sequence `8 + 6*playerColor + tankStyle` through `0x440ce0`; deselection `0x41a560` clears it with `0x440d40`. Initial Training player/style0 uses sequence8: one looping sprite, descriptor75, dwell254. Preparation retains player0's six source styles, `SELECT_G0_R0` through `R5`, from **19:0** and texture **11:16**. Each is a 32 by32 zero-transparent rectangle at X0/32/64/96/128/160, Y42. The marker follows the current radar mesh bounds and draws above the radar in the final object-marker layer, using the same recovered placement as tutorial arrows. It remains a sprite even though the pointer cursor and range indicators are 3D meshes.

| Original address | Finding |
| --- | --- |
| `0x43f350`, `0x43fa80`, `0x440560` | Choose pointer context, instance color and visibility; friendly hover uses selector400f. |
| `0x43fb20`, `0x43fc3a` | With selected tanks and valid terrain, choose selector4011. |
| `0x47aba0`, `0x41e360`, `0x41e3b0` | Construct the type11 cursor and resolve model-animation descriptors400e through4015 from the executable table at6253b0. These descriptors refer to meshes, rather than the similarly named 2D cursor atlas records. |
| `0x41e450` | Advance model/dwell pairs and loop according to descriptor flags. The cache preserves all eight related sequences, covering models663 through675. |
| `0x4406d0`, `0x440790` | Position object-hover cursors above the highest component; place terrain cursors at the terrain target. |
| `0x43f532`, `0x46ac60` | Apply the current command color to the leading flat color102 material faces, retaining other source materials. |
| `0x43ee46`, `0x43ee5c`, `0x43ee70`, `0x4407f0` | Request green/red command colors and a twelve-color green-to-white-to-green click flash. |
| `0x43f020`, `0x4408c0` | Allocate forty model979 nodes and place them around a friendly hovered tank. Each node is a small flat triangular mesh, following terrain with half a world unit of clearance. |
| `0x489f10`, `0x48a8c0`, `0x41ec60` | Obtain the ring's inner/outer radii from the first two words of weapon records in **7:0**, combining weapon members' ranges. An unarmed tank has no range ring. |
| `0x4410d0`, `0x440e60` | Build the selected-radar marker sequences from the source sprite descriptors. |

The range indicators orbit and pulse using the original sine table in **1:0**. Their phase advances by250 and125 units per update; individual triangles advance the orbit by102 units. Valid friendly hover sets shade offset8; after hover ends it falls to -16 and hides the triangles. Their original render flags6009 select indexed blending through **17:2**, with the shade table from **16:0**. This is a weapon-range indication, not a generic selection outline. The reconstruction has no firing behavior yet.

The local **TNCM** cache contains fourteen mesh records, eight original model-animation sequences, sine/shade/blend resources, weapon ranges and six selected-radar sprites. Preparation pins both source identities and validates the expected source animation descriptors; generated payloads remain excluded from Git.

Command context, covered-pixel picking, pointer target observations, current single-tank selection and49ms scheduling remain the existing inspection adapters. Model geometry, source material replacement and sprite pixels are recovered; the current unlit mesh raster does not recreate original per-face lighting. The range shader uses the viewer's closest-identity shade row24 plus the recovered hover/fade offset, rather than claiming original lighting equivalence. The nearest-color helper follows `0x4719b0`'s squared RGB distance and first-tie rule, but does not reproduce its runtime palette exclusion mask. The current Training palette resolves green/red to79/66. The cursor constructor sets matrix mode5 at entity+44; that mode's complete transform path has not been independently established, and the adapter currently renders zero local rotation. Full original fixed-point/x87 rounding, complete command context transitions, unit factions and selection-marker interaction with concurrent tutorial highlights remain bounded or unresolved. Marker graphics do not change the crane's current picking rules; original cached-bound expansion may have affected original picking.

## Validation

`node native-prototype/prepare-training-font.cjs` prepares the local font. `node native-prototype/test-world-training-text.cjs --assets-only` checks identity, cache bytes, all glyph spans, malformed inputs and character coverage for all 66 messages. The runner without `--assets-only` additionally invokes `--capture-training-text FILE MESSAGE`: message -1 supplies the unchanged scene baseline; messages 0 and 1 test the original single-line introduction and a wrapped instruction. It compares every resulting RGB pixel against the baseline plus independently sampled source glyphs and palette colors.

`trainingTextTests` covers original metrics, every actual Training message, empty bounds, explicit newline and long-word fallback, complete transparent glyph coverage and non-default output pitch. The isolated warning-enabled native harness passed 309,560 checks with all 66 original messages; source/cache checks passed 4,907 checks. Integrated capture/build results are recorded in `PROGRESS.md` once run; they are not implied by these isolated results.

`node native-prototype/prepare-command-markers.cjs` prepares the local command cache. `node native-prototype/test-world-command-markers.cjs --assets-only` checks all fourteen meshes against source vertices/faces, all eight original sequences, source sine/shading/blend/weapon records and6,144 selected-marker pixels. Without that flag the runner also verifies the installed runtime cache and invokes eighteen `--capture-command-marker FILE MODE TICK` fixtures. Its independent local affine raster compares visible cursor mesh pixels, and source atlas samples verify selected-radar pixels. Mode3 fixtures additionally verify forty armed-hover markers; terrain placement, fade and mesh/source immutability have native policy checks.

The integrated command runner passed **7,876 checks**, **18 captures**, **6,829 cursor pixels** and **2,556 selected-marker pixels**. The integrated native command suite passed **185 checks**. These verify the reconstruction and source resource fidelity; no original-runtime visual equivalence is claimed.
