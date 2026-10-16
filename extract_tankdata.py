#!/usr/bin/env python3
"""Read-only Tanktics KALI archive inspector/extractor. Python 3.9+, stdlib only.

Validated profile: 37 resource groups + 40 level-associated records.
No decompression or asset conversion; output files contain exact archive slices.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path

U32 = struct.Struct("<I")
RECORD = struct.Struct("<III")

def sha256(data):
    return hashlib.sha256(data).hexdigest()

def sniff(data):
    if data.startswith(b"FORM") and len(data) >= 12:
        declared = int.from_bytes(data[4:8], "big") + 8
        return {"kind": "iff-like", "form_type": data[8:12].decode("ascii", "replace"),
                "declared_bytes": declared, "root_size_matches": declared == len(data)}
    if data.startswith(b"3DE0"):
        return {"kind": "3DE0-custom", "role": "model/engine-data candidate"}
    if data and sum(c in (9, 10, 13) or 32 <= c < 127 for c in data) / len(data) > .95:
        return {"kind": "text"}
    return {"kind": "unknown-binary"}

def parse(data):
    def check(ok, message):
        if not ok:
            raise ValueError(message)
    def u32(offset):
        check(0 <= offset <= len(data) - 4, "truncated uint32")
        return U32.unpack_from(data, offset)[0]
    check(len(data) >= 16, "truncated header")
    check(data[:4] == b"KALI", "expected KALI magic")
    groups, levels, table_bytes = struct.unpack_from("<III", data, 4)
    check(groups <= 37, "resource group count exceeds observed game table capacity")
    check(table_bytes == 12 * (groups + levels), "index byte count mismatch")
    index_end = 16 + table_bytes
    check(index_end <= len(data), "truncated index")
    entries, records = [], []
    cursor = index_end
    for i in range(groups + levels):
        offset, identifier, size = RECORD.unpack_from(data, 16 + 12 * i)
        is_group = i < groups
        ordinal = i if is_group else i - groups
        check(offset == cursor, "record gap, overlap, or unordered offset at record %d" % i)
        check(offset <= len(data) and size <= len(data) - offset, "record outside file")
        record = {"record": i, "kind": "group" if is_group else "level",
                  "ordinal": ordinal, "identifier": identifier, "offset": offset,
                  "payload_bytes": size, "index_offset": 16 + 12 * i}
        if is_group:
            count = u32(offset)
            check(count <= 50, "group count exceeds game row stride")
            payload = offset + 4 + count * 4
            check(payload <= len(data), "truncated group size table")
            sizes = [u32(offset + 4 + 4 * j) for j in range(count)]
            check(sum(sizes) == size, "group payload sum mismatch")
            check(size <= len(data) - payload, "group payload outside file")
            record.update(count=count, size_table_bytes=4 + count * 4)
            for item, length in enumerate(sizes):
                entries.append({"selector": "%d:%d" % (ordinal, item), "kind": "resource",
                                "group": ordinal, "item": item, "identifier": identifier,
                                "offset": payload, "size": length})
                payload += length
            cursor = payload
        else:
            entries.append({"selector": "L:%d" % ordinal, "kind": "level",
                            "level": ordinal, "identifier": identifier,
                            "offset": offset, "size": size})
            cursor = offset + size
        record["end_exclusive"] = cursor
        records.append(record)
    check(cursor == len(data), "unaccounted trailing bytes")
    for entry in entries:
        payload = data[entry["offset"]:entry["offset"] + entry["size"]]
        entry.update(sha256=sha256(payload), format=sniff(payload),
                     head_hex=payload[:32].hex(),
                     ascii_preview="".join(chr(c) if 32 <= c < 127 else "." for c in payload[:100]))
    return {"format": "KALI", "archive_bytes": len(data), "archive_sha256": sha256(data),
            "group_count": groups, "level_count": levels, "index_bytes": table_bytes,
            "index_end": index_end, "logical_entry_count": len(entries),
            "validated": ["magic", "index length", "all record and entry bounds",
                          "group size sums", "contiguous complete file coverage",
                          "game group and row capacities"],
            "records": records, "entries": entries}

SAMPLE = ["0:0", "10:0", "11:0", "12:0", "18:0", "19:0",
          "20:0", "21:0", "22:0", "25:0", "26:0", "28:0", "33:0", "L:0"]

def extract(data, manifest, out, selectors):
    out = Path(out).resolve()
    # Fresh directory only: no overwrites, partial previous runs must be reviewed.
    selected = {e["selector"]: e for e in manifest["entries"]}
    unknown = set(selectors) - selected.keys()
    if unknown:
        raise ValueError("unknown selectors: " + ", ".join(sorted(unknown)))
    out.mkdir(parents=True, exist_ok=False)
    written = []
    for selector in dict.fromkeys(selectors):
        e = selected[selector]
        ext = {"iff-like": ".iff", "3DE0-custom": ".3de", "text": ".txt"}.get(e["format"]["kind"], ".bin")
        name = ("level_%03d" % e["level"] if e["kind"] == "level"
                else "group_%02d_item_%02d" % (e["group"], e["item"])) + ext
        payload = data[e["offset"]:e["offset"] + e["size"]]
        with (out / name).open("xb") as f:
            f.write(payload)
        if sha256((out / name).read_bytes()) != e["sha256"]:
            raise IOError("output verification failed: " + name)
        written.append(dict(e, filename=name))
    manifest = dict(manifest, extraction={"files": written, "count": len(written),
                                        "bytes": sum(e["size"] for e in written)})
    with (out / "manifest.json").open("x", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
        f.write("\n")
    return manifest

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("--out", type=Path, required=True, help="new output directory")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--sample", action="store_true", help="extract 14 representative entries")
    mode.add_argument("--extract", action="append", metavar="GROUP:ITEM_OR_L:LEVEL",
                      help="repeat for specific entries")
    mode.add_argument("--all", action="store_true", help="extract all indexed entries")
    args = parser.parse_args()
    source, out = args.archive.resolve(), args.out.resolve()
    if out == source.parent or source.parent in out.parents or out in source.parents:
        parser.error("output must be separate from archive directory and its ancestors")
    try:
        data = source.read_bytes()  # input opened read-only, never executed
        manifest = parse(data)
        manifest["source"] = str(source)
        selectors = SAMPLE if args.sample else (
            [e["selector"] for e in manifest["entries"]] if args.all else args.extract or [])
        result = extract(data, manifest, out, selectors)
        if sha256(source.read_bytes()) != manifest["archive_sha256"]:
            raise IOError("source changed during extraction")
        print(json.dumps({k: result[k] for k in ("archive_sha256", "group_count", "level_count",
                                                "logical_entry_count", "extraction")}, indent=2))
    except (OSError, ValueError, struct.error) as exc:
        parser.exit(1, "error: %s\n" % exc)

if __name__ == "__main__":
    main()

