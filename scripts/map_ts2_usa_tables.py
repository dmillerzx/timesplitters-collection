"""Read-only structural scanner mapping TimeSplitters 2 USA (0x001CEF99) roster,
texture, and System Link addresses from private/games/ts2/default.xbe.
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
    out = {}
    for i in range(num_sec):
        o = hdr_off + i * 0x38
        vaddr, vsize, raddr, rsize, name_va = struct.unpack("<5I", xbe[o + 4 : o + 24])
        noff = name_va - base
        end = xbe.find(b"\x00", noff, noff + 32)
        name = xbe[noff : (end if end != -1 else noff + 32)].decode("ascii", "ignore")
        out[name] = (vaddr, vsize, raddr, rsize)
    return out


def va_to_off(sections: dict, va: int) -> int | None:
    for vaddr, _, raddr, rsize in sections.values():
        if vaddr <= va < vaddr + rsize:
            return raddr + (va - vaddr)
    return None


def read_cstr(xbe: bytes, sections: dict, va: int, maxlen: int = 64) -> str | None:
    off = va_to_off(sections, va)
    if off is None or off >= len(xbe):
        return None
    end = xbe.find(b"\x00", off, min(len(xbe), off + maxlen))
    if end == -1:
        return None
    try:
        return xbe[off:end].decode("ascii")
    except UnicodeDecodeError:
        return None


def find_roster(xbe: bytes, sections: dict) -> dict | None:
    vaddr, _, raddr, rsize = sections[".data"]
    blob = xbe[raddr : raddr + rsize]
    # 127 entries * 32 bytes (0xFE0), last entry (126) is chr_id 0x5C (92), with >=10 .text xrefs.
    for off in range(0, len(blob) - 0xFE0, 4):
        last_chr = struct.unpack("<I", blob[off + 126 * 32 : off + 126 * 32 + 4])[0]
        if last_chr != 0x5C:
            continue
        ok = True
        for i in range(127):
            e = off + i * 32
            chr_id, portrait, bg = struct.unpack("<3I", blob[e : e + 12])
            if chr_id >= 300 or portrait >= 1000 or bg >= 1000:
                ok = False
                break
        if ok:
            va = vaddr + off
            refs = find_text_refs(xbe, sections, va)
            if len(refs) >= 10:
                return {
                    "va": f"0x{va:08X}",
                    "entries": 127,
                    "stride_bytes": 32,
                }
    return None


def find_textures(xbe: bytes, sections: dict) -> dict | None:
    vaddr, _, raddr, rsize = sections[".data"]
    blob = xbe[raddr : raddr + rsize]
    # 548 entries * 16 bytes: (+0 kind <= 10, +4 flags, +8 str_va -> .rdata ASCII path, +C handle == 0)
    for off in range(0, len(blob) - 548 * 16, 4):
        kind, flags, str_va, handle = struct.unpack("<4I", blob[off : off + 16])
        if kind > 10 or handle != 0 or str_va == 0:
            continue
        s0 = read_cstr(xbe, sections, str_va)
        if not s0 or ("/" not in s0 and "\\" not in s0 and not s0.endswith(".xbt")):
            continue
        # Verify at least 10 consecutive entries look valid
        valid = 0
        for i in range(10):
            k2, _, sv2, h2 = struct.unpack("<4I", blob[off + i * 16 : off + i * 16 + 16])
            if k2 <= 10 and h2 == 0 and read_cstr(xbe, sections, sv2):
                valid += 1
        if valid == 10:
            return {
                "va": f"0x{vaddr + off:08X}",
                "entries": 548,
                "stride_bytes": 16,
                "sample_0": s0,
            }
    return None


def find_text_refs(xbe: bytes, sections: dict, target_va: int) -> list[str]:
    vaddr, _, raddr, rsize = sections[".text"]
    blob = xbe[raddr : raddr + rsize]
    pat = struct.pack("<I", target_va)
    refs = []
    pos = 0
    while True:
        idx = blob.find(pat, pos)
        if idx == -1:
            break
        refs.append(f"0x{vaddr + idx:08X}")
        pos = idx + 1
    return refs


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--xbe", default=str(ROOT / "private" / "games" / "ts2" / "default.xbe"))
    ap.add_argument("--out", default=str(ROOT / "titles" / "ts2" / "config" / "usa_tables.json"))
    args = ap.parse_args()

    xbe_path = Path(args.xbe)
    if not xbe_path.is_file():
        print(f"error: XBE not found at {xbe_path}", file=sys.stderr)
        return 1

    xbe = xbe_path.read_bytes()
    sections = parse_sections(xbe)
    roster = find_roster(xbe, sections)
    textures = find_textures(xbe, sections)

    roster_refs = find_text_refs(xbe, sections, int(roster["va"], 16)) if roster else []
    tex_refs = find_text_refs(xbe, sections, int(textures["va"], 16)) if textures else []

    out_data = {
        "title_id": "0x4553000A",
        "region": "USA",
        "entry_point": "0x001CEF99",
        "roster_table": roster,
        "roster_text_xrefs": roster_refs,
        "texture_table": textures,
        "texture_text_xrefs": tex_refs[:12],
    }

    out_path = Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(out_data, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(out_data, indent=2))
    return 0 if (roster and textures) else 1


if __name__ == "__main__":
    sys.exit(main())
