"""Read-only structural scanner mapping TimeSplitters: Future Perfect USA
(0x45410066, entry 0x0038024D) unlock, frontend, and XBE section addresses
from private/games/tsfp/default.xbe.
"""

import argparse
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def parse_sections(xbe: bytes) -> dict[str, tuple[int, int, int, int]]:
    base = int.from_bytes(xbe[0x104:0x108], "little")
    num_sec = int.from_bytes(xbe[0x11C:0x120], "little")
    hdr_off = int.from_bytes(xbe[0x120:0x124], "little") - base
    out: dict[str, tuple[int, int, int, int]] = {}
    for i in range(num_sec):
        o = hdr_off + i * 0x38
        vaddr, vsize, raddr, rsize, name_va = struct.unpack("<5I", xbe[o + 4 : o + 24])
        noff = name_va - base
        end = xbe.find(b"\x00", noff, noff + 32)
        name = xbe[noff : (end if end != -1 else noff + 32)].decode("ascii", "ignore")
        out[name] = (vaddr, vsize, raddr, rsize)
    return out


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
    ap.add_argument("--xbe", default=str(ROOT / "private" / "games" / "tsfp" / "default.xbe"))
    ap.add_argument("--out", default=str(ROOT / "titles" / "tsfp" / "config" / "usa_tables.json"))
    args = ap.parse_args()

    xbe_path = Path(args.xbe)
    if not xbe_path.is_file():
        print(f"error: XBE not found: {xbe_path}", file=sys.stderr)
        return 1

    data = xbe_path.read_bytes()
    sections = parse_sections(data)
    text_va, _, text_roff, text_rs = sections[".text"]
    text_bytes = data[text_roff : text_roff + text_rs]

    unlock_master_va = 0x0075AEF4
    unlock_str_va = 0x0049DCDC
    front_net_va = 0x0049DCA4
    front_online_va = 0x0047E018
    tileset_table_va = 0x0052EC8C

    out = {
        "title_id": "0x45410066",
        "region": "USA",
        "entry_point": "0x0038024D",
        "unlock_features_flag": {
            "va": f"0x{unlock_master_va:08X}",
            "xrefs": find_text_xrefs(text_bytes, text_va, unlock_master_va),
            "format_string_va": f"0x{unlock_str_va:08X}",
            "format_string_xrefs": find_text_xrefs(text_bytes, text_va, unlock_str_va),
        },
        "mapmaker_tileset_table": {
            "va": f"0x{tileset_table_va:08X}",
            "entries": 6,
            "stride_bytes": 24,
            "xrefs": find_text_xrefs(text_bytes, text_va, tileset_table_va),
        },
        "front_network": {
            "source_tag_va": f"0x{front_net_va:08X}",
            "xrefs": find_text_xrefs(text_bytes, text_va, front_net_va),
        },
        "front_online": {
            "source_tag_va": f"0x{front_online_va:08X}",
            "xrefs": find_text_xrefs(text_bytes, text_va, front_online_va),
        },
        "sections": {
            name: {"va": f"0x{va:08X}", "vsize": vs, "raw_size": rs}
            for name, (va, vs, _roff, rs) in sections.items()
            if name in (".text", ".rdata", ".data", "D3D", "DSOUND", "XONLINE", "XNET", "XMV")
        },
    }

    out_path = Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(out, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {out_path}")
    print(json.dumps(out, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
