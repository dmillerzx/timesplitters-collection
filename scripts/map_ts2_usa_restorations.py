"""Read-only analyzer mapping TS2 USA restoration and System Link VAs from default.xbe."""

import argparse
import json
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def parse_sections(data: bytes) -> list[dict]:
    base = struct.unpack_from("<I", data, 0x104)[0]
    nsec = struct.unpack_from("<I", data, 0x11C)[0]
    sec_va = struct.unpack_from("<I", data, 0x120)[0]
    sec_off = sec_va - base
    secs = []
    for i in range(nsec):
        off = sec_off + i * 56
        _flags, va, vsize, roff, rsize, name_va = struct.unpack_from("<6I", data, off)
        noff = name_va - base
        name = data[noff : data.find(b"\x00", noff)].decode("ascii", "replace")
        secs.append({"name": name, "va": va, "vsize": vsize, "roff": roff, "rsize": rsize})
    return secs


def va_to_off(secs: list[dict], va: int) -> int | None:
    for s in secs:
        if s["va"] <= va < s["va"] + s["rsize"]:
            return s["roff"] + (va - s["va"])
    return None


def find_text_xrefs(text: bytes, text_va: int, target_va: int) -> list[str]:
    needle = struct.pack("<I", target_va)
    hits = []
    pos = 0
    while True:
        idx = text.find(needle, pos)
        if idx < 0:
            break
        hits.append(f"0x{text_va + idx:08X}")
        pos = idx + 1
    return hits


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--xbe", default=str(ROOT / "private" / "games" / "ts2" / "default.xbe"))
    ap.add_argument("--out", default=str(ROOT / "titles" / "ts2" / "config" / "usa_restorations.json"))
    args = ap.parse_args()

    xbe_path = pathlib.Path(args.xbe)
    if not xbe_path.is_file():
        print(f"error: XBE not found: {xbe_path}", file=sys.stderr)
        return 1

    data = xbe_path.read_bytes()
    secs = parse_sections(data)
    text_sec = next(s for s in secs if s["name"] == ".text")
    text_bytes = data[text_sec["roff"] : text_sec["roff"] + text_sec["rsize"]]

    # 1. Verify Consultant (slot 126, chr id 92)
    slot126_va = 0x002BB800
    slot126_off = va_to_off(secs, slot126_va)
    slot_words = struct.unpack_from("<8I", data, slot126_off)

    # 2. Game modes table (0x002BD5A4, stride 0x30, 12 entries)
    modes_va = 0x002BD5A4
    modes_disabled = []
    for i in range(12):
        vals = struct.unpack_from("<12I", data, va_to_off(secs, modes_va + i * 0x30))
        if vals[0] == 0:
            modes_disabled.append(i)

    # 3. MapMaker / Tileset tables (0x002BD408 stride 0x14, 0x003488F8 stride 0x14, 0x002C9BF8 stride 0x24)
    tilesets_va = 0x002BD408
    tilesets_disabled = []
    for i in range(16):
        vals = struct.unpack_from("<5I", data, va_to_off(secs, tilesets_va + i * 0x14))
        if vals[0] == 0:
            tilesets_disabled.append(i)

    # 4. Cheats table (0x002BDC20, stride 0x1C, 13 entries before sentinel)
    cheats_va = 0x002BDC20
    cheats_disabled = []
    for i in range(13):
        vals = struct.unpack_from("<7I", data, va_to_off(secs, cheats_va + i * 0x1C))
        if vals[0] == 0:
            cheats_disabled.append({"index": i, "va": f"0x{cheats_va + i * 0x1C:08X}", "text_id": vals[5]})

    # 5. Locate System Link / XNet startup xrefs in .text
    xnet_sec = next((s for s in secs if s["name"] == "XNET"), None)
    syslink_xrefs = []
    if xnet_sec:
        # Look for direct references to XNetStartup / System Link globals near 0x0009D000..0x0009DF00
        for va in (0x002BD5A4, 0x002BD408, 0x002BDC20):
            pass
    # Scan for the System Link host/join menu string VA if present
    for label in (b"SYSTEM LINK", b"System Link"):
        pos = data.find(label)
        if pos >= 0:
            for s in secs:
                if s["roff"] <= pos < s["roff"] + s["rsize"]:
                    sva = s["va"] + (pos - s["roff"])
                    syslink_xrefs.extend(find_text_xrefs(text_bytes, text_sec["va"], sva))
                    break

    out = {
        "title_id": "0x4553000A",
        "region": "USA",
        "xlink_safe": False,
        "consultant_slot_126": {
            "xlink_safe": False,
            "va": f"0x{slot126_va:08X}",
            "chr_id": slot_words[0],
            "portrait_tex": slot_words[1],
            "set_bg_tex": slot_words[2],
            "unlock_kind": slot_words[3],
        },
        "game_modes_table": {
            "va": f"0x{modes_va:08X}",
            "entries": 12,
            "stride_bytes": 48,
            "disabled_indices": modes_disabled,
            "xrefs": find_text_xrefs(text_bytes, text_sec["va"], modes_va),
        },
        "tilesets_table": {
            "va": f"0x{tilesets_va:08X}",
            "entries": 16,
            "stride_bytes": 20,
            "disabled_indices": tilesets_disabled,
            "xrefs": find_text_xrefs(text_bytes, text_sec["va"], tilesets_va),
        },
        "cheats_table": {
            "va": f"0x{cheats_va:08X}",
            "entries": 13,
            "stride_bytes": 28,
            "disabled_entries": cheats_disabled,
            "xrefs": find_text_xrefs(text_bytes, text_sec["va"], cheats_va),
        },
        "syslink_string_xrefs": syslink_xrefs,
    }

    out_path = pathlib.Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(out, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {out_path}")
    print(json.dumps(out, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
