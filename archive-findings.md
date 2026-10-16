# tankdata.bin: validated layout and initial extraction

## Result and provenance

The archive can be extracted without running Tanktics or changing its files. Its outer layout is confirmed against all **26,587,019 bytes**: **37 resource groups containing 226 payloads**, followed by **40 level-associated records**, for **266 extractable entries**. Four resource groups are empty.

Input was the working copy `game/data/tankdata.bin`. SHA-256:
`65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f`.

The earlier architectural overview, selected-decompilations.c, supporting-decompilations.json and initial-analysis-evidence.json were reused. The executable was reopened in REA/Ghidra using initial-analysis-snapshot.json. Cached evidence supplied the four requested loader routines; additional caller decompilations established asset categories. No database annotations or executable changes were made.

**Confirmed** below means supported by static code and/or measured bytes, not runtime observation. Format/role **hypotheses** remain explicitly identified.

## Outer structures (confirmed for this archive)

All outer integers are **unsigned 32-bit little-endian**, packed with no inter-record padding. Offsets are absolute file offsets, not executable virtual addresses.

| File offset | Field | Observed value |
|---|---|---|
| 0x00 | Four-byte marker | ASCII `KALI` (4b 41 4c 49) |
| 0x04 | Resource-group record count | 37 |
| 0x08 | Level-associated record count | 40 |
| 0x0c | Combined index byte length | 924 = (37 + 40) * 12 |
| 0x10 | Resource-group index | 37 records, ending at 460 / 0x1cc |
| 0x1cc | Level-associated index | 40 records, ending at 940 / 0x3ac |
| 0x3ac | First group block | First member payload starts at 948 / 0x3b4 |

A top-level record is:

```c
// Description of bytes, not recovered source declarations.
struct Record {
    uint32_le offset;        // group header OR direct level payload
    uint32_le ordinal_tag;   // observed 0..36 / 0..39 in the two lists
    uint32_le payload_bytes;
};
```

The ordinal tag matches each record's position in this build. Its general semantic meaning is not established: the examined loader indexes by position and does not need the tag.

For a resource group, `offset` points to:

```text
u32le member_count
u32le member_sizes[member_count]
byte  member_payloads[sum(member_sizes)]
```

**Important correction to the earlier uncertainty:** a group record's `payload_bytes` is exactly the sum of member sizes. It **excludes** its count word and size table. Its complete on-disk span is `4 + 4*member_count + payload_bytes`.

Member j starts at:

```text
record.offset + 4 + 4*member_count + sum(member_sizes[0:j])
```

For a level-associated record, `offset` points directly to its opaque payload and `payload_bytes` is its full span. There is no group member-count prefix on these records.

Evidence: **0x4351e0** reads the initial 4-byte field and then three words, allocates two lists of 12-byte records and splits the index at the first count. It does not validate the KALI marker in the shown code; the tool validates it as a conservative profile check. **0x4353c0** seeks to each first-list offset, reads the count and sizes, computes exactly the member formula above and populates flattened globals with row stride 50. **0x4354f0** uses group*50+item and the computed offset/length to read a member. Their complete evidence is in the existing initial bundle:

- 0x4351e0: `ev_6612e989804ff906dcbc8a0e87460d743e754a902690ae022a0852aac78238d6`
- 0x4353c0: `ev_bac8584c7d5aea7ec4df7d94cfc1f7e21908ca64f745ff1c20141e994c71c604`
- 0x4354f0: `ev_54274d2e94e1b9c455a44259626888b5d3a4858f906e7e8f70404a1146efdeaa`

The 0x1ce8-byte cleared offset/length arrays fit 37*50*4 bytes. Observed group sizes are at most 47 members. The tools conservatively reject more than 37 groups or 50 members per group; this is a supported game/profile boundary, not a universal KALI format rule.

## Validation against bytes

[archive-validation.json](archive-validation.json), [archive-index.csv](archive-index.csv), and [archive-samples/manifest.json](archive-samples/manifest.json) preserve measured values and hashes.

- All 77 index records and 266 logical payloads are within the file.
- Every group's size-table sum equals its top-level payload-byte field.
- All complete top-level spans are contiguous, starting exactly after the index.
- The final level record ends exactly at EOF, **26,587,019**. There are no unexplained gaps, overlaps or trailing bytes.
- Resource groups end at **24,371,128**, where the first level begins.
- Empty groups: **31, 32, 34, 36**. Each still occupies its four-byte zero-count word.
- Outer alignment is not imposed: many valid offsets are unaligned.
- 18 entries start with `FORM`, have form type `CDAT`, and a big-endian root length that matches the entire extracted payload. They are **custom IFF-like containers**, not confirmed standard ILBM bitmaps.
- Five group-12 entries begin with `3DE0`. Nineteen entries meet the conservative printable-text heuristic. Remaining entries are retained as unknown binary; that label does not mean their role is unknown.
- No outer decompression step is needed: the game reads these exact byte spans directly. This does not rule out compression/encoding inside individual assets.

## Resource identities and evidence

A major identification method is the paired packed/loose-file branches: with flag **0x66ae5b** set, routines call **0x4354f0(group,item,...)**; otherwise they load descriptively named loose files. This confirms the association with an asset category even where its internal format is undecoded. These names are not filenames stored in the archive; extraction uses stable numeric names.

| Group(s), decimal | Association | Supporting routine and status |
|---|---|---|
| 0 | Command-box/panel UI, custom CDAT | **0x432d20**, packed (0,0) vs `data/comboxes/...` and `spanel.iff`; confirmed association. |
| 1 | `DATA/OBJECTS/TRIG.BIN` lookup tables | **0x432eb0**; confirmed filename association. Trigonometric rather than trigger-script interpretation remains a hypothesis. |
| 2,3,4,5 | OBJHITS, OBJARM, MASS, PROJINFO binary tables | **0x4330b0**, corresponding packed branches and loose filenames; confirmed. |
| 6,7,8,9 | WHEELINF, WEAPINFO, FIREENV, SURFACES tables | **0x4330b0**; confirmed. Field definitions remain unknown. |
| 10 | Water texture data: 28 entries, each 16,384 bytes | **0x4333c0**, `data/3d/water/hires/...`; confirmed association. 128x128 8-bit images are a size-based hypothesis. |
| 11 | General texture data: 47 entries, each 65,536 bytes | **0x4335b0**, `data/3d/textures/hires/...`; confirmed association. 256x256 8-bit images are a hypothesis. |
| 12 | Five model banks, all `3DE0` | **0x433880**, `data/3d/models/hires/...`; model association confirmed, vertices/materials/animation encoding not decoded. |
| 13 | `data/mmspr/mmspr...` sprite-associated data | **0x433bb0**, group 13; probable sprite role from loose path. Pixel/packing layout unknown. |
| 14,15 | Font metadata and glyph data | **0x433d30**, group 14 descriptor and group 15 separately allocated body, loose `data/fonts/...` branches; strong association. Glyph encoding unknown. |
| 16,17 | Shade and light lookup tables | **0x434010**, **0x4341a0**, loose `shade` / `litetbl` paths; confirmed association. These are not texture images. |
| 18 | Four numeric-text tables, first starts `75,25`, followed by four-component rows | Measured bytes only. Palette/color-table interpretation is a hypothesis. |
| 19 | `pctash.txt`: named sprite rectangles | **0x4346f0** maps case 0 to group 19 and the loose filename; bytes include `SKULL_0,O,224,42,32,32`. Confirmed text; exact columns partly inferred. |
| 20 | `pctah.txt`: animation definitions | **0x4346f0**, case 1/group 20; text includes `heathaz fr=14 tb=5 disp generic` and repeated rectangles. Animation role strongly supported, grammar not fully decoded. |
| 21 | `pctchr.txt`: projectile/sprite definitions | **0x4346f0**, case 2/group 21; symbolic `SPRITE_TYPE_WEAPONBLOCK_...` names. Confirmed association. |
| 22 | `waterv.txt`: water vertex-animation definitions | **0x4346f0**, case 3/group 22; named vertex-animation entries and numeric parameters. Strong association; numeric semantics unknown. |
| 23,24 | ERAINFO and ENGINFO binary tables | **0x4330b0** packed groups 0x17/0x18 vs corresponding filenames; confirmed. |
| 25 | Front-end palette, 768 bytes | **0x432c50** packed group 0x19 vs `data/fe/fend.pal`, exact 0x300-byte read. Palette association confirmed; RGB/BGR channel ordering not verified. |
| 26,27 | Audio sample banks and companion metadata | **0x432940**, packed 0x1a/0x1b vs `data/audio/style%02d` / `fronth` paths. Audio association confirmed. Raw PCM layout/rates not verified; these are not model banks. |
| 28 | Front-end screens/UI, 25 entries including small placeholders | **0x4324f0**, group 0x1c vs `main.iff`, campaign, load/save/options and other FE filenames. Fourteen entries are complete FORM/CDAT roots. |
| 29 | Tile graphics container | **0x432380**, group 0x1d vs `stile.iff`; bytes are FORM/CDAT with STON/TILE markers. Confirmed association. |
| 30 | Two dialog containers | Measured FORM/CDAT DIAL/TEXT bytes, including CD prompt text; no caller mapping established. |
| 31–34 | Locale-dependent data | **0x4320b0** selects 0x1f–0x22 by **0x66ae29**. Only group 33 is populated here (47 entries), with UTF-16LE text such as `Receiver detected!`. Exact language-name mapping not independently verified. |
| 35 | Front-end raw graphics | **0x431d20**, group 0x23 vs `trail.raw`, `fendcur.raw`, `llogo.raw`, high-score sprite paths. Member sizes 108, 12,960 and four times 307,200 bytes; dimensions/encoding not verified. |
| 36 | Empty/unknown role | Zero count, no inspected caller. |

New caller/decompilation evidence is preserved in [archive-function-evidence.json](archive-function-evidence.json) and [archive-analysis-evidence.json](archive-analysis-evidence.json). No asset is treated as instructions or executed.

## Level-associated records

**0x4313c0** constructs level names using stlvl0/melvl0/molvl0/fulvl0/trlvl0 prefixes, trigger and tank-type suffixes. In packed mode it calls **0x437930**, then uses the low-byte result to select a second-list 12-byte record and seeks directly to its first word (absolute offset), keeping a shared file handle.

**0x437930** confirms the index arithmetic: main-era cases use `param_1*6 + param_2`; other cases add 0x18 or 0x20 to the level argument. This strongly supports campaign/training/other level partitioning, but argument ranges and all campaign labels have not been traced.

All 40 records contain serialized binary data; the sampled first record has UTF-16LE player names. The first three bytes vary with campaign-like groupings. Exact terrain, object, trigger and player substructures are **not** decoded, and pointer-like values must not be interpreted as valid runtime addresses.

Original level-seek evidence:
`ev_4069be1217033b69bd5d84c609646f730d82c4e3ddd46eabb9283915083ebd7f`.
New selector evidence:
`ev_2b362a86d8f1d46a1d4a285e65fd7abed3d72128d570dc2f802ca44d08f6f16c`.

## Sample extraction

Fourteen byte-exact files totaling **3,014,826 bytes** were written to [archive-samples](archive-samples). Source-slice equality and per-file SHA-256 checks passed. Selected examples:

| Selector | Absolute offset | Bytes | Output |
|---|---:|---:|---|
| 0:0 | 948 | 923,576 | group_00_item_00.iff — UI CDAT |
| 10:0 | 968,244 | 16,384 | group_10_item_00.bin — water texture |
| 11:0 | 1,427,188 | 65,536 | group_11_item_00.bin — texture |
| 12:0 | 4,507,404 | 789,704 | group_12_item_00.3de — model bank |
| 19:0 | 7,728,144 | 3,467 | group_19_item_00.txt — sprite definitions |
| 20:0 | 7,731,619 | 14,236 | group_20_item_00.txt — animation definitions |
| 22:0 | 7,759,748 | 1,106 | group_22_item_00.txt — water animation definitions |
| 25:0 | 7,762,810 | 768 | group_25_item_00.bin — palette |
| 28:0 | 10,913,452 | 810,828 | group_28_item_00.iff — front-end UI |
| L:0 | 24,371,128 | 66,442 | level_000.bin — level data |

The sample also includes 18:0, 21:0, 26:0 and 33:0. Extensions are identification aids, not guarantees of compatibility with external viewers.

## Tools and reproduction

[extract_tankdata.py](extract_tankdata.py) uses Python 3.9+ standard library only. It opens input read-only, validates the complete structure before output creation, uses generated filenames, rejects an existing output directory and writes exact slices with hashes. With no extraction mode it writes only a complete manifest.

From this project directory:

```powershell
python .\extract_tankdata.py .\game\data\tankdata.bin --out .\archive-samples-python --sample
python .\extract_tankdata.py .\game\data\tankdata.bin --out .\chosen-resources --extract 12:0 --extract L:0
python -m unittest test_extract_tankdata.py
```

**Testing limitation:** this host exposes Python Store aliases, not a usable interpreter. A project-local embedded-runtime download was attempted but the connection failed; no Python runtime was installed. The Python extractor and Python tests were written/reviewed but **not executed**. They must not be described as runtime-tested.

To complete extraction, [extract_tankdata_fallback.cjs](extract_tankdata_fallback.cjs) implements the same profile using the installed Node.js standard library. It was executed successfully:

```powershell
node .\extract_tankdata_fallback.cjs .\game\data\tankdata.bin .\new-sample-output
node .\test_archive_fallback.cjs
```

**15 executed checks passed:** full-file accounting, corrupt marker/index/offset/size/count rejection, truncation/trailing-byte rejection, all 14 extracted files matching source slices, output reuse/source-directory rejection and unknown-selector rejection. Details: [archive-validation-tests.json](archive-validation-tests.json). The Node tests do not establish that the Python implementation executes correctly.

The parsers intentionally require a contiguous layout matching this observed archive. They may reject other variants that the game's permissive reader would accept. No names are recovered from an archive directory, no assets are converted, and no generic unpacker/decompressor is invoked.

## Remaining uncertainties and next useful work

1. Decode CDAT chunks and indexed-pixel/palette interpretation, starting with group 28:0 and palette 25:0; engine textures may require different palettes.
2. Decode the 3DE0 model bank and how animation is embedded/referenced. Model count/geometry layout remains unknown.
3. Specify the animation-definition text grammars and their relation to textures/sprites.
4. Trace level reads after 0x4313c0 to recover substructures. Current extraction preserves the entire indexed level block without inventing boundaries.
5. Verify sample audio encodings and sample-rate metadata before producing WAV files.
6. Test the Python implementation on a working interpreter. The outer archive layout and Node-extracted samples are validated now; this runtime gap remains explicit.

## New function evidence index

- **0x431d20**: `ev_71d3ef09c1d8120ed77a80984cc43273278aba7ce56be7231d7e8f3c720ced59`.
- **0x4320b0**: `ev_e46de071e197be66db1150971722bc2c3c645f6c64e7f75ead2f7ca0b41e0a6d`.
- **0x432380**: `ev_cb0609d5b412a51611ec8ae0454aebb30f2ae59ea44f0672e043dc846e2189b4`.
- **0x4324f0**: `ev_ab830dbcafffbc3debcb7f4aafcdb26fde2c57196558d71b1829cf5e651a7f37`.
- **0x432940**: `ev_4d8e30e8db472bc6159a8827a5582ddd9b6f7542202335d7d0ea593e64bb2d18`.
- **0x432c50**: `ev_8e7d790d21a36f7b576d198b802f7817b0c31a62813e3cc87ece3b847b847037`.
- **0x432d20**: `ev_7ca2ff4c7e491d9fe733ddc0b7b3294874ddcb9dd50e0649265a2114f4db44f5`.
- **0x432eb0**: `ev_a4e00e6e5d621018c584406ee05c5c0d14a870982d6e90db62eae03ccfa94cfa`.
- **0x4330b0**: `ev_828d219bda34e37e5f9f081099d59ba795e88d95fcdfb9718a424958ebd55cda`.
- **0x4333c0**: `ev_bd8b0d6512f9332a29d4db8a5147b28368da5e460c8ead2c13385cc499a07e4a`.
- **0x4335b0**: `ev_18bdf8e229151a53252b1f5beff8e20b1f281c2fe775685310400d04b2d70bcf`.
- **0x433880**: `ev_f0eea6a18a0048141032c650c28aacfb643722d91ba094d2d74d4613de1f90b3`.
- **0x433bb0**: `ev_c20dc1843f30f262f1802c8d1c01076a965b9c1e2372aaad3dc229f18a695da3`.
- **0x433d30**: `ev_5a65440fc480c5953c120edc953f1fc78e690686c7527b240a653925e606f28c`.
- **0x434010**: `ev_51b4311a23d60ebc3699dca599079f01fe0bf6d81675064f856662812a9e1dd9`.
- **0x4341a0**: `ev_a84b93cd2a41c0cbbeb5b85d9d1591db4aba3949e458f98677da777ce6731663`.
- **0x4346f0**: `ev_74e62e0177985a402396390f2d8d113b82871831669993958e57a7bfd1effebe`.
- **0x437930**: `ev_2b362a86d8f1d46a1d4a285e65fd7abed3d72128d570dc2f802ca44d08f6f16c`.

Prior initial-analysis findings remain historical; this report supersedes their archive-layout uncertainties. Preservation hashes and completed session lifecycle are recorded in archive-integrity.json and the project findings index.

