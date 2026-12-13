"""Split large game ISOs or PAK archives into chunks for Xbox Device Portal upload.

Xbox Device Portal can return HTTP 500 on single uploads above ~900 MiB.
Splitting into 250 MiB `.part1`, `.part2`, ... files lets `uwp_reassemble_split_files()`
reconstruct the original file in `LocalState` on first launch.
"""

from __future__ import annotations

import argparse
import hashlib
import os
from pathlib import Path


def split_file(src: Path, chunk_mib: int) -> int:
    chunk_bytes = chunk_mib * 1024 * 1024
    digest = hashlib.sha256()
    part_idx = 0

    with src.open("rb") as f:
        while True:
            data = f.read(chunk_bytes)
            if not data:
                break
            part_idx += 1
            digest.update(data)
            dst = Path(f"{src}.part{part_idx}")
            tmp = Path(f"{dst}.tmp")
            with tmp.open("wb") as out:
                out.write(data)
            os.replace(tmp, dst)
            print(f"{dst.name}: {len(data)} bytes")

    print(f"Created {part_idx} part(s); SHA-256: {digest.hexdigest()}")
    return part_idx


def main() -> int:
    parser = argparse.ArgumentParser(description="Split large files for Xbox Device Portal upload.")
    parser.add_argument("file", type=Path, help="Path to the .iso or .pak file to split.")
    parser.add_argument("--chunk-mib", type=int, default=250, help="Chunk size in MiB (default: 250).")
    args = parser.parse_args()

    if not args.file.is_file():
        parser.error(f"File not found: {args.file}")
    if args.chunk_mib <= 0:
        parser.error("--chunk-mib must be positive")

    split_file(args.file, args.chunk_mib)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
