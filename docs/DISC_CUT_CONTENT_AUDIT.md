# NTSC-U Xbox Disc Cut-Content Audit Report

Generated via [`scripts/inspect_paks.py`](../scripts/inspect_paks.py) (read-only TOC metadata scan; zero copyrighted bytes extracted or committed).

---

## 1. TimeSplitters 2 (`0x4553000A`, `P8CK` Format)

- **Total Archives:** `68` `.pak` files (`36,021` TOC entries)
- **Arcade & Frontend PAKs (`data/arcade/`):** `28` archives (`l_100`–`l_106`, `l_10_AR`, `l_11_AR`, `l_13_AR`, `l_21_AR`, `l_29_AR`, `l_32_AR`, `l_33_AR`, `l_34_AR`, `l_35_AR`, `l_36_AR`, `l_42_AR`, `l_43_AR`, `l_45_AR`, `l_46_AR`, `l_47_AR`, `l_48_AR`, `l_50_AR`, `l_55_AR`, `l_56_AR`, `l_64_AR`, `l_65_AR`).
- **Character Meshes (`ob/chrs/*`):** `318` mesh entries across `chr.pak` / `chrinc.pak` / level PAKs — confirms the full unplayable/story-only character pool is physically resident on the NTSC-U Xbox disc.
- **MapMaker Cut Gothic Tileset:** `3` `gothic` asset references verified inside the Xbox `.pak` string tables.
- **Restoration Path (`xlink_safe: false`):**
  1. Map `default.xbe` (`0x001CEF99` USA) arcade map-select, mode-select (*One on One*), and character roster tables — verified USA tables saved in [`titles/ts2/config/usa_tables.json`](../titles/ts2/config/usa_tables.json) (`roster_table` at `0x002BA840`, 127 × 32-byte entries, 19 `.text` xrefs; `texture_table` at `0x002BF390`, 548 × 16-byte entries) and [`titles/ts2/config/usa_restorations.json`](../titles/ts2/config/usa_restorations.json) (`consultant_slot_126` at `0x002BB800`, `game_modes_table` at `0x002BD5A4`, `tilesets_table` at `0x002BD408`, `cheats_table` at `0x002BDC20` with disabled entries `0`/`7`).
  2. Unlock hidden disc-resident arenas, characters (The Consultant slot 126 / `chr 92` live behind `RECOMP_RESTORATIONS`/`restorations` in [`ts2_main_wrap.c`](../titles/ts2/src/ts2_main_wrap.c)), and the Gothic MapMaker tileset, bypassed automatically when `XLink-Safe Mode` is enabled.

---

## 2. TimeSplitters: Future Perfect (`0x45410066`, `P5CK` Format)

- **Total Archives:** `403` `.pak` files (`78,081` CRC32-indexed TOC entries)
- **MapMaker Tileset Archives (`pak/stream/lv100/tileset/`):** `6` archives (`tileset1.pak`–`tileset6.pak`).
- **Restoration Path (`xlink_safe: false`):**
  1. Audit `default.xbe` (`0x0038024D`) character/weapon/map tables and MapMaker memory/object budgets.
  2. Expose expanded MapMaker budgets, unused roster/armory entries, and online Story Co-op over Collection Relay (`RECOMP_SYSLINK=host/join`), bypassed in `XLink-Safe Mode`.
