"""Read-only PAK TOC & cut-content manifest auditor for TimeSplitters 2 & 3 (Xbox)."""

import argparse
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def parse_pak(path: Path) -> dict:
    size = path.stat().st_size
    with open(path, "rb") as f:
        hdr = f.read(20)
        if len(hdr) < 12:
            return {"magic": "SHORT", "entries": 0, "names": [], "size": size}
        magic = hdr[:4].decode("ascii", "replace")
        if magic == "P8CK" and len(hdr) >= 20:
            toc_off, count, str_off, str_sz = struct.unpack("<4I", hdr[4:20])
            f.seek(str_off)
            str_blob = f.read(str_sz)
            f.seek(toc_off)
            toc_blob = f.read(count * 12)
            names = []
            for i in range(0, len(toc_blob) - 11, 12):
                s_rel = struct.unpack("<I", toc_blob[i : i + 4])[0]
                if s_rel < len(str_blob):
                    end = str_blob.find(b"\x00", s_rel)
                    names.append(str_blob[s_rel : (end if end != -1 else len(str_blob))].decode("ascii", "replace"))
            return {"magic": magic, "entries": count, "names": names, "size": size}
        if magic == "P5CK":
            toc_off, toc_sz = struct.unpack("<2I", hdr[4:12])
            return {"magic": magic, "entries": toc_sz // 16, "names": [], "size": size}
        return {"magic": magic, "entries": 0, "names": [], "size": size}


def audit_tree(game_dir: Path) -> dict:
    paks = sorted(game_dir.rglob("*.pak"))
    total_entries = 0
    all_names = []
    per_pak = []
    for p in paks:
        info = parse_pak(p)
        total_entries += info["entries"]
        rel = p.relative_to(game_dir).as_posix()
        per_pak.append({"pak": rel, "magic": info["magic"], "entries": info["entries"], "size": info["size"]})
        for n in info["names"]:
            all_names.append((rel, n))
    return {"pak_count": len(paks), "total_entries": total_entries, "per_pak": per_pak, "names": all_names}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--ts2", default=str(ROOT / "private" / "games" / "ts2"))
    ap.add_argument("--tsfp", default=str(ROOT / "private" / "games" / "tsfp"))
    ap.add_argument("--json", help="Optional output JSON report path")
    args = ap.parse_args()

    ts2_dir = Path(args.ts2)
    tsfp_dir = Path(args.tsfp)

    report = {}
    if ts2_dir.is_dir():
        ts2 = audit_tree(ts2_dir)
        # Check known TS2 disc remnants
        gothic = [f"{p}:{n}" for p, n in ts2["names"] if "gothic" in n.lower()]
        chrs = sorted({n for _, n in ts2["names"] if n.lower().startswith("ob/chrs/")})
        arcade_paks = [x for x in ts2["per_pak"] if x["pak"].startswith("data/arcade/")]
        print("=== TS2 Xbox Disc Audit ===")
        print(f"PAKs: {ts2['pak_count']} | Total TOC entries: {ts2['total_entries']}")
        print(f"Arcade PAKs: {len(arcade_paks)} ({', '.join(Path(x['pak']).stem for x in arcade_paks)})")
        print(f"Character meshes (ob/chrs/*): {len(chrs)}")
        print(f"Gothic tileset refs: {len(gothic)}")
        report["ts2"] = {
            "pak_count": ts2["pak_count"],
            "total_entries": ts2["total_entries"],
            "arcade_paks": [x["pak"] for x in arcade_paks],
            "chr_mesh_count": len(chrs),
            "gothic_ref_count": len(gothic),
        }

    if tsfp_dir.is_dir():
        tsfp = audit_tree(tsfp_dir)
        tilesets = [x["pak"] for x in tsfp["per_pak"] if "tileset" in x["pak"].lower()]
        print("\n=== TSFP Xbox Disc Audit ===")
        print(f"PAKs: {tsfp['pak_count']} | Total TOC entries (P5CK CRC32): {tsfp['total_entries']}")
        print(f"MapMaker tileset PAKs: {len(tilesets)} ({', '.join(Path(p).name for p in tilesets)})")
        report["tsfp"] = {
            "pak_count": tsfp["pak_count"],
            "total_entries": tsfp["total_entries"],
            "tileset_paks": tilesets,
        }

    if args.json:
        Path(args.json).write_text(json.dumps(report, indent=2), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
