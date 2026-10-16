# Tanktics graphics: first authentic decode

## Outcome

**Success:** resource **11:21** decodes as a **256×256, 8-bit indexed texture atlas** using palette bytes from **29:0 / CPAL / BODY**. It displays recognizable Tanktics rock, wood, metal, pipe and machinery artwork. This conclusion rests on original byte ranges, texture allocation/addressing code and palette conversion code; recognition is an additional sanity check.

Canonical outputs are in **[graphics-decoded-final](graphics-decoded-final)**:
- [11:21 texture atlas](graphics-decoded-final/resource_11_21.png)
- [Labeled texture contact sheet](graphics-decoded-final/texture_contact_sheet.png)
- [28:0 base menu panel](graphics-decoded-final/resource_28_0_base_panel.png), decoded as a separate check of the CDAT path.
- Three more texture pages (11:22–24) and three runtime water strips (10:0–2).

These are **asset-space decodes**, not screenshots. They do not simulate geometry mapping, lighting, transparent-index behavior, palette cycling, buttons or animation. No game code was executed. Source and working-copy binaries and assets remain unchanged.

## Inputs and provenance

Reused archive-findings.md, archive-index.csv, archive-samples, the unchanged extract_tankdata_fallback.cjs, prior saved decompilations/evidence and **archive-analysis-snapshot.json**. REA reopened the copied executable with Ghidra 12.1.4 using that snapshot, then made focused static queries. No database edits or instruction creation were requested.

Archive SHA-256: `65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f`.
Executable SHA-256: `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`.

The decoder consumes only the already validated archive layout. The old extractor, old evidence and old samples are preserved. **graphics-decoded** is an earlier identical-pixel run without contact-sheet labels; **graphics-decoded-final** is the canonical reviewed output.

## 1. FORM/CDAT byte inspection

These files use custom CDAT structures with big-endian chunk length words. They are not assumed to be ILBM, PNG, planar Amiga bitmaps, or a standard image format. A chunk length excludes its eight-byte tag/length header; FORM additionally starts with the four-byte type CDAT.

| Source | Relative offset | Header / payload | Measured boundary |
|---|---:|---|---:|
| 0:0, 923,576 bytes | 0 | FORM, length 923,568, type CDAT | 923,576 |
| 0:0 | 12 | STON, length 226,556 | 226,576 |
| 0:0 | 226,576 | MEDI, length 239,056 | 465,640 |
| 0:0 | 465,640 | MODN, length 230,636 | 696,284 |
| 0:0 | 696,284 | FUTU, length 227,284 | 923,576 |
| 28:0, 810,828 bytes | 0 | FORM, length 810,820, type CDAT | 810,828 |
| 28:0 | 12 | PANL, length 307,224 | 307,244 |
| 28:0 | 20 | DATA, length 8; bytes 0000 0000 0280 01e0 | 36 |
| 28:0 | 36 | BODY, length 307,200 | 307,244 |
| 28:0 | 307,244 onward | Seven FEND widget chunks | 810,828 |

0:0's era chunks contain BODY-wrapped nested FORM/CDAT files. Its first PANL is at relative offset 60. 28:0's FEND chunks contain DATA and multiple BODY states, including empty states. They are not composited into the exported base panel.

The conservative chunk walker validates declared boundaries and descends only supported container tags and BODY-wrapped FORM files. Unknown widget chunks remain opaque: validating their outer span is not decoding their internals. Complete inspected trees are saved in **graphics-decoded-final/cdat-chunks.json**. No generic IFF padding or compression scheme is guessed. The sampled structures land on exact boundaries; the game's cursor arithmetic advances by explicit lengths.

### Supporting game code

- **0x41dae0** checks FORM/CDAT, using **0x41da00** for a big-endian 32-bit read and **0x41da50** for a four-byte tag.
- **0x41c5b0** dispatches `PANL` at **0x41c94d → 0x41d230** and `CPAL` at **0x41c93b → 0x41dc50**.
- **0x41d230** interprets PANL DATA as four big-endian 16-bit values: x, y, width, height. For BODY it allocates width*height storage and calls **0x41b440**.
- **0x41b440** copies exactly width*height bytes with **0x418430**. There is no per-pixel decompression in this path.
- Thus the selected PANL's dimensions are **640×480**, and its BODY is **307,200 indices**. These dimensions are from the descriptor and code, not from a filename.
- A UI routine at **0x41b470** indexes stored pixels as `base + y*width + x`, independently supporting row-major orientation.

Ghidra's pseudocode for 0x41c5b0 and 0x41bcb0 incorrectly removes many blocks and loses call arguments. The saved **assembly**, not that unreliable pseudocode, establishes the dispatch addresses. No signature or code modifications were made to work around this.

## 2. General texture format: confirmed 256×256 indexed pages

**0x4335b0** selects a member of archive group 11 and reads it directly via **0x4354f0**; its alternate branch loads texture files. In this build all 47 members are 65,536 bytes, but the size alone was not used to choose dimensions.

**0x46efb0** loads each texture into a **64 KiB aligned page**, passing exactly 0x10000 bytes to 0x4335b0. **0x46e760** builds the texture-pointer table at **0x50d1a0** in 0x10000-byte increments. **0x43d520** selects a page pointer into **0x66cb08**.

The raw rasterizer instructions are decisive:

```asm
0x45fb00  MOV EBX,[0x66cb08]       ; aligned page base
0x45fb06  MOV BL,[0x62b7ca]       ; horizontal byte coordinate
0x45fb0c  MOV BH,[0x62b7c2]       ; vertical byte coordinate
...
0x45fb2c  MOV DL,[EBX]            ; one-byte texel index
0x45fb32  MOV DL,[EDX]            ; lighting/index translation table
0x45fb36  MOV [EDI],DL            ; output pixel
```

The effective texel offset is **low-coordinate + 256*high-coordinate**, with independent byte-coordinate wrapping. Together with the allocation/copy path, this establishes **256×256, one byte per texel, row-major, no file header, no swizzle or decompression on the examined path**.

Ghidra decodes these instructions but has not assigned this rasterizer region to a function. Addresses above are exact instruction addresses, not invented function boundaries. Full instruction bytes and Evidence IDs are retained.

For the selected texture, **0x4335b0**'s type/era case 0 adds **0x15 = 21** to the requested texture number. Therefore **11:21** corresponds to that branch's first texture. “Stone-era atlas” is a strong interpretation from surrounding naming and the era selector, while the storage decode itself is confirmed.

### Exact successful resource

- ID: **11:21**
- Archive offset: **2,803,444**
- Bytes: **65,536**
- Source SHA-256: `9c59fdc030c38eccfba19bcbb675c73d6c4de200259f63346724db1ea7e7201d`
- Output: `graphics-decoded-final/resource_11_21.png`
- PNG SHA-256: `2cca3d4e33a438b4b8f89818450599eca8d47821cca1f819492f41d33320d64c`
- RGB SHA-256: `fd7211fbb7541e6c762d0f9aed0e806b596dfef0b4a58dba7f0ca5d945c924a4`

## 3. Palette selection and conversion

The engine palette is embedded in resource **29:0** (tile CDAT), not assumed to be front-end palette 25:0 or numeric text 18:0.

The tile resource has four era branches, each containing a **CPAL** with a **BODY of exactly 768 bytes**. All four palette bodies are byte-identical in this build. Each component is in 0..63.

- Tile resource archive offset: **22,179,314**
- First CPAL relative offset: **217,976**
- First palette BODY data relative offset: **217,992**
- First palette absolute archive offset: **22,397,306**
- Palette SHA-256: `ee9f7473ed34e70ecb78a8bbb43b333330223aea51f2529897088aa88c146acd`

The other palette-body offsets relative to 29:0 are **436,740**, **655,488**, **874,236**.

The code path supports using these bytes for engine textures:

1. **0x41b920** loads 29:0 through **0x432380**, chooses STON/MEDI/MODN/FUTU, then passes it to **0x41c5b0**.
2. CPAL dispatch reaches **0x41dc50**, which copies its BODY and records the active palette pointer via **0x4be7f0**.
3. Level setup **0x41f4a0** calls 0x41b920 before texture/water setup. **0x4713a0** reads the active palette and expands its channels.
4. **0x447700** obtains the active palette and passes it to **0x4be730** for display setup.
5. **0x4be730** converts each consecutive source triple into palette entry channels with **left shift 2**, stepping source by 3 and destination by 4.
6. **0x45efc8** puts the first destination component in RGB565's high red bits, the second in green bits and the third in low blue bits. This independently establishes **R,G,B order**.
7. **0x45cad0** handles the indexed palette and RGB565/RGB555/24/32-bit lookup paths. The exported images use the expanded RGB palette, without emulating display quantization.

For a texel i, the exported channels are:

```text
R = palette[3*i + 0] << 2
G = palette[3*i + 1] << 2
B = palette[3*i + 2] << 2
```

The maximum is **252**, not 255. The decoder does not use bit replication, gamma correction, RGB/BGR guessing, or a visually chosen palette.

For the separate front-end check, **0x412800** loads palette **25:0** via **0x432c50** and applies the same 0x4be730 conversion. Its output is the **28:0 base panel**, without FEND widget states. The panel's black areas are genuine source indices; absent overlay text/buttons are not decoding failures.

## 4. Water: supported runtime strips, not assumed 128×128 images

Group 10 members are 16,384 bytes. Earlier findings described 128×128 only as a size-based hypothesis. The current code evidence supports a different **runtime layout**:

- **0x4333c0** selects `group 10, era*7 + type` and reads the payload unchanged.
- **0x40a360** allocates a 0x4000-byte temporary buffer, reads into it and copies each populated buffer contiguously into texture-page storage.
- It advances each slot by **0x4000 bytes** and records a coordinate offset as **slot << 6**, i.e. **64 texture rows**.
- Combined with the sampler's **256-byte stride**, each loaded payload occupies a **256×64 strip** within a 256×256 texture page.

Exports 10:0–2 therefore show the **runtime strip representation** using the confirmed engine palette. This is not a claim about the dimensions of the original art-authoring file or an emulation of water animation, tiling, selected-slot packing or UV motion. Black/unused portions are kept exactly; no cropping, retouching or invented pixels are applied. The visible lava/blue-water/murky-water interpretation is visual corroboration, not the source of layout decisions.

## 5. Decoder and validation

**[decode_graphics.cjs](decode_graphics.cjs)** uses Node.js standard libraries only: the existing archive parser, Buffer, crypto and zlib. No Python or additional packages/tools were installed.

It:
- Restricts input to the investigated archive SHA-256.
- Reads the archive and existing samples without changing them.
- Validates resource spans/hashes, CDAT lengths, palette size/range and all four era palette copies.
- Uses hard-supported texture dimensions and rejects unexpected sizes.
- Writes 8-bit RGB PNGs with standard PNG compression. PNG compression is output encoding, not a supposed game-asset decompressor.
- Creates a **new output directory** and refuses existing output rather than replacing it.
- Saves source offsets, palette provenance, RGB/PNG hashes, chunk trees and contact-sheet cell IDs.

Run from the project directory:

```powershell
node .\decode_graphics.cjs .\game\data\tankdata.bin .\new-graphics-output
node .\test_graphics.cjs
```

**[test_graphics.cjs](test_graphics.cjs)** passed **20 checks**. Its reference path independently traverses the outer archive index and reads known CPAL byte ranges; it does not reuse the decoder's texture/palette lookup functions for expected pixels.

The tests parse PNG headers, verify CRCs with a separate bitwise implementation, inflate IDAT and compare **all 618,496 pixels** of the eight asset outputs to original index bytes expanded through the code-supported palette rule. A synthetic 2×2 fixture tests channel order and scanline orientation. Every contact-sheet asset cell is also byte-equal to its source image.

Other checks reject truncated/out-of-bounds CDAT, unsupported FORM types, invalid palette components, invalid PNG spans/dimensions and existing output. PNG and RGB hashes match saved provenance. Results: **graphics-validation-tests.json**.

Visual inspection confirms a coherent texture atlas and recognizable menu panel. **No live-game screenshot comparison was performed**; static byte-exact asset reconstruction is the confirmed result. In-game shading uses additional lookup tables, so a rendered scene need not have identical colors to these unshaded source views.

## 6. Outputs and next obstacles

Outputs: four 256×256 texture PNGs (11:21–24), three 256×64 water strips (10:0–2), one 640×480 base menu panel (28:0), and a labeled texture contact sheet. Complete source ranges and hashes are in **graphics-decoded-final/manifest.json**.

Next technical work:
- Trace water slot selection, animated UV offsets and blend/shade tables before claiming a complete water-rendering reconstruction.
- Decode additional CDAT widget types, OFFS/MRKR alias semantics, FEND states and runtime composition. The current parser is intentionally not a universal CDAT decoder.
- Map texture-atlas rectangles to model materials and animation definitions. Storage orientation is confirmed; per-face UV orientation varies with geometry.
- Validate any additional texture loading/rendering paths independently; no blanket assertion is made that every graphics resource is uncompressed or uses this layout.
- Investigate group 18's numeric data separately; it was not needed or used as a guessed palette here.

Complete REA evidence: **graphics-analysis-evidence.json**. Focused decompilations, dispatch assembly and rasterizer instruction observations: **graphics-function-evidence.json**. A provider-neutral snapshot is saved on completion as **graphics-analysis-snapshot.json**, followed by closure of the temporary session.

## Evidence index (selected)

- **0x46efb0**: `ev_7283c738c0863088b2b02cb90a34d17b2fcda0bbf0828f34ffba7ff66e56118c`.
- **0x46e760**: `ev_020f493984efd8b7cab302bc89836d5fc1ace9a387b6886c73f080ba29fe4d31`.
- **0x40a360**: `ev_e8893d4dbd41e444ea974a20d06a919573231b0f03a72476db2e8d17e055cd91`.
- **0x41b920**: `ev_bd3692704f29891df2f688169e9824f52de02f62491f87ca3f408c66189f3203`.
- **0x41f4a0**: `ev_271a230b23837704779b064fd194d416ce299c21692131a6046cf88d4b3c19a9`.
- **0x41c5b0**: `ev_7d1d768bfdc3058beaf8a653ab3bb7425bdd7ca0efefc464bd0a1753d85ebab2`.
- **0x41da00**: `ev_7d0a20a4b7e16778304f011e22067c9df2673a5bddb47bc2dd831e8f6d919a24`.
- **0x41d230**: `ev_74d00d0eeb0dfe6636dcde8caf3441937310078b0e00120f8d6d943b95d9597f`.
- **0x41b440**: `ev_8bc82e90e70b2adabe9dc5eee252a9fb0a87babab82a1df27eafe1210c854a54`.
- **0x41dc50**: `ev_d9ecab97adc13fb1b8b076e3cd96071da7cc34bd62374a729face28a6ad9a1ed`.
- **0x4be730**: `ev_96a66af9f7829f7c22b4ecc96fc92b72967745c3bea6201b4f28dd180b783639`.
- **0x45efc8**: `ev_d8f54d7759392a4c9e425d625ffaea439a43506849f90636258be7a5d696d907`.
- **0x45cad0**: `ev_71013b52082e036cf53e79d291f7306ca2518bd5ef27465608a26565ed42a763`.
- **0x4713a0**: `ev_cdcc731876ff0570617deae32f82035ad7e0ab089f5d2bdf14416f911f138a7a`.
- **0x412800**: `ev_9ba16bdb29afd4f617f8f77ed5ecdcd814bab2a877991f0759ca7185dc6bf2a2`.

Rasterizer page base: **0x45fb00** — `ev_7d498dbd22fe3e2c9e812f33ef1ae8da7a73bffd6ebefe06d5aa24eb3ff1b59d`.
Horizontal byte: **0x45fb06** — `ev_10bc7eefaa52fa66d4ace01c1ff83e29aa9e69e664b24641c075bc0d9f030a95`.
Vertical byte: **0x45fb0c** — `ev_1362c66744194a8b1b31bb0406cbfcf37dbae4dff896d8d9b9ccb2e7cab94ec4`.
Texel byte read: **0x45fb2c** — `ev_d229fdc9eb6bb0788c9cfa8f20cbaa69936974471cbe80365c0e0a30157892db`.
The remaining instruction Evidence IDs and bytes are in the focused evidence file.

Archive texture loader evidence is reused from archive-analysis-evidence.json:

Row-major UI pixel indexing at **0x41b470**: `ev_35b4044da2d7bf9e88d9608f2b38a1692d8c53bec6cb3a5497e0afc4f1f32ff1` (the query address 0x41b4a0 resolved to the containing routine).

**0x4333c0** `ev_bd8b0d6512f9332a29d4db8a5147b28368da5e460c8ead2c13385cc499a07e4a`;
**0x4335b0** `ev_18bdf8e229151a53252b1f5beff8e20b1f281c2fe775685310400d04b2d70bcf`;
**0x432380** `ev_cb0609d5b412a51611ec8ae0454aebb30f2ae59ea44f0672e043dc846e2189b4`.

