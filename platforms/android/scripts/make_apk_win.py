"""Windows wrapper around DirectXbox-Recomp/tools/android/make_apk.py.

Resolves .bat wrappers (d8.bat, apksigner.bat) in Android SDK build-tools
on Windows without modifying external/DirectXbox-Recomp.
"""

import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TOOLS_ANDROID = ROOT / "external" / "DirectXbox-Recomp" / "tools" / "android"
sys.path.insert(0, str(TOOLS_ANDROID))

import make_apk


def _win_run(cmd, **kw):
    resolved = list(cmd)
    if sys.platform == "win32" and resolved:
        exe = resolved[0]
        if not os.path.isfile(exe) and os.path.isfile(exe + ".bat"):
            resolved[0] = exe + ".bat"
    print("+ " + " ".join(resolved), flush=True)
    subprocess.run(resolved, check=True, **kw)


if __name__ == "__main__":
    make_apk.run = _win_run
    make_apk.main()
