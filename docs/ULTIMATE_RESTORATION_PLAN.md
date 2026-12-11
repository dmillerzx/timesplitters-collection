# Ultimate Edition: Cut & Incomplete Content Restoration Plan

Restoring cut and incomplete content from both discs is a first-class pillar of the **TimeSplitters 2 & 3 Collection (Ultimate Edition)** — complementing modern rendering/controls while remaining strictly **BYOD** and **XLink-Safe**.

---

## 1. Non-Negotiable Rules

1. **Strict BYOD ("Bring Your Own Disc"):**
   - Restorations must **only** unlock, patch, or complete assets already present on the user's legally owned Original Xbox disc (`.pak` archives, `.xbe` tables, audio/text banks) or clean-room community replacements.
   - **Never** commit or distribute copyrighted disc assets, lifted game C, or extracted `.pak`/`.xbe` data.
2. **XLink-Safe Gating Contract (`xlink_safe: false`):**
   - Every cut-content restoration toggle is strictly tagged `xlink_safe: false`.
   - When **XLink-Safe Mode** is active (joining or hosting retail System Link / XLink Kai lobbies), all cut maps, cut characters, custom modes, and lifted MapMaker/bot limits are **automatically bypassed** so stock Original Xbox, Xbox 360, Series X|S Back-Compat, and `xemu` players never crash or desync on unknown entity/map IDs.
   - Restored content is enabled in **Solo**, **Local Split-Screen**, and **Collection-to-Collection Online** lobbies.

---

## 2. TimeSplitters 2 (Xbox `0x4553000A`) Disc Audit Targets

Community reverse-engineering (notably on the PS2 *Crystal Cut* project) documented substantial unused content left inside *TimeSplitters 2* retail disc archives. Once the NTSC-U Xbox disc is extracted, Phase 1/4 will audit the Xbox `.pak` files and `default.xbe` tables for parity:

| Category | Target Items to Audit on Xbox Disc | Restoration Scope |
| :--- | :--- | :--- |
| **Cut Arcade Maps** | Unused/hidden Arcade arenas (e.g., *Spacestation*, *Robot Factory*, and other disc-resident map entries) | Verify `.pak` geometry/textures/navmeshes exist on Xbox disc; hook map-select tables and fix missing spawn/bot paths if incomplete. |
| **Hidden Game Modes** | *One on One* mode & incomplete rule flags | Locate mode enum/menu table offsets in Xbox `default.xbe` (`recomp_manual.c` / XBE patches) and wire UI strings. |
| **Unplayable / Story Characters** | ~25 hidden/story-only characters & unused voice sets | Audit character roster tables in `default.xbe` and unlock valid models/animations/voices for Arcade & MapMaker. |
| **MapMaker Restorations** | Cut *Gothic* tileset, MapMaker Story Co-op flags, expanded enemy/prop memory budgets | Verify tileset assets on disc; lift guest heap/object caps only in Modern/Collection mode. |
| **Story Enemy Variants** | Cut story enemy spawns/variants | Verify stability and frame pacing without breaking mission scripts. |

---

## 3. TimeSplitters: Future Perfect (Xbox `0x45410066`) Disc Audit Targets

| Category | Target Items to Audit on Xbox Disc | Restoration Scope |
| :--- | :--- | :--- |
| **Unused Characters, Maps & Weapons** | Cut/debug Arcade characters, unused weapon variants, and test/cut map entries in `.pak`s | Audit TSFP `.pak` file manifests and `default.xbe` roster/armory tables; expose stable entries behind `xlink_safe: false`. |
| **MapMaker Expansion** | Cut/locked tileset pieces, lifted object/lighting/bot budgets | Lift retail Xbox RAM/entity caps in Modern Mode (enforce retail budgets in `XLink-Safe Mode`). |
| **Incomplete / Networked Modes** | **Online Story Co-op** (building on `TheDoffman`'s experimental Story Co-op findings) & expanded bot counts in online Arcade | Implement over Collection Relay / `RECOMP_SYSLINK=host/join` (disabled in `XLink-Safe Mode` since retail System Link is Arcade-only). |

---

## 4. Verified NTSC-U Xbox Disc Manifest Inventory

Read-only inventory of the extracted NTSC-U Xbox dumps confirms the expected `.pak` and `.xmv` layouts are intact for Phase 1/4 restoration auditing (full TOC audit in [`DISC_CUT_CONTENT_AUDIT.md`](DISC_CUT_CONTENT_AUDIT.md)):

- **TimeSplitters 2 (`0x4553000A`, Entry `0x001CEF99`):**
  - `data/`: 25 `.pak` files (`anim.pak`, `anim_md.pak`, `anim_mg.pak`, `anim_nt.pak`, `anim_rb.pak`, `anim_z.pak`, `chr.pak`, `chrinc.pak`, 13 `cs_l_*.pak` cutscenes, `demos.pak`, `fe_anim.pak`, `gun.pak`, `sounds.pak`).
  - `data/arcade/`: 28 `.pak` files (`l_100.pak`–`l_106.pak` + 21 `l_*_AR.pak` arena/level paks).
- **TimeSplitters: Future Perfect (`0x45410066`, Entry `0x0038024D`):**
  - `pak/arcade/`: 21 `.pak` files (`l_100.pak`–`l_106.pak` + 16 `l_*_ar.pak`), plus 19 `pak/arcademem/` paks.
  - `pak/challenge/`: 21 `.pak` files (`l_60_ch.pak`–`l_80_ch.pak`) + `pak/challengemem/`.
  - `pak/story/`: 14 `.pak` files + `pak/storymem/`, `pak/anim/` + `pak/anim/gun/`, `pak/stream/lv100/tileset/tileset1.pak`–`tileset6.pak`, `musicts.pak`, `sounds_*.pak`.
  - `xmv/`: 6 `.xmv` video files.

---

## 5. Implementation Workflow (Phase 1 → Phase 4)

1. **Disc Manifest Inventory (Read-Only):** After lifting TS2 and TSFP from the user's NTSC-U Xbox ISOs, run a read-only `.pak` / string-table inventory script to confirm exactly which cut maps, characters, tilesets, and modes are physically present on the Xbox discs.
2. **XBE Offset & Seed Mapping:** Map each verified item to its `default.xbe` table address and add clean, toggleable hooks in `titles/ts2/` and `titles/tsfp/` (`recomp_manual.c` / runtime patches).
3. **Hub Integration:** Group all restoration toggles under **Collection Hub → Game Settings → Ultimate Restorations**, displaying a clear `Disabled in XLink-Safe Mode` badge when XLink Kai compatibility is selected.
