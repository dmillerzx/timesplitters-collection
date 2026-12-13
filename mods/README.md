# TimeSplitters Collection — Modding Guide (`RECOMP_MODS`)

`DirectXbox-Recomp`'s virtual filesystem (`kernel_path.c`) supports non-destructive, file-level mod overrides via `RECOMP_MODS`. You never need to modify or repack your original Xbox disc files.

## Directory Layout

Place mod files inside the matching title folder using the same relative paths as the retail Xbox disc:

```text
mods/
├── ts2/
│   └── data/
│       └── ...         # e.g. chr.pak, gun.pak, arcade/l_100.pak
└── tsfp/
    └── pak/
        └── ...         # e.g. arcade/l_100.pak, stream/lv100/tileset/tileset1.pak
```

## How It Works

1. **Automatic Hub Mounting:** When launching **TimeSplitters 2** or **TimeSplitters: Future Perfect** from Collection Hub in **Modern Mode**, Hub checks for `mods/ts2/` or `mods/tsfp/` and automatically sets `RECOMP_MODS` to that directory.
2. **XLink-Safe Mode Protection:** When **XLink-Safe Mode** is active (`xlink_safe = 1`), Hub explicitly clears `RECOMP_MODS` so modded assets never cause crashes or desyncs in retail Xbox / `xemu` System Link lobbies.
3. **Multi-Mod Stacking (Advanced):** You can also set `RECOMP_MODS` manually before launch to a `;`-separated (Windows) or `:`-separated (POSIX) list of mod folders. Earlier folders take priority over later folders and over the retail disc.
