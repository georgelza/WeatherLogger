# Enclosure 3D Assembly + Native Fusion Script (design v0.17.2.9)

Current design is **v0.17.2.9** (geometry of v0.17.2.8; all 14 objects included separately in both STEP and Fusion script, matching the old v0.17.2 object list plus link strip). Previous designs archived in `enclosure/old/` (`v0.17.2.8`, `v0.17.2.7`, `v0.17.2.6`, `v0.17.2.5`, `v0.17.2.4`, `v0.17.2.3`, `v0.17.2.2`, `v0.17.2`). Source `.py` and `.step` files live in `enclosure/`; exported print files live in `enclosure/3D/`.

## Current files

| File | Purpose |
|---|---|
| **`enclosure_v0.17.2.9.step`** | Single combined 3D STEP assembly — **all 14 named objects** as separate solids (same object set as `old/enclosure_v0.17.2.step` plus the link-strip reference) |
| **`enclosure_f360_v0.17.2.9.py`** | Fusion 360 master script — builds **all 14 components separately** natively in ONE active Design document (save as `.f3d`), matching the STEP object list |
| `README.md` | This file |
| `3D/` | User-exported per-part STLs, G-code and PrusaSlicer project files (BatteryLid, Case_main, MasterLid, MountingBoard) |

Archived older designs: `enclosure/old/` (v0.17.2.8 and earlier scripts/STEP/README copies; prior renders are in `old/`).

## Components

- `Case_Main_v0.17.2.9` — L-shaped case; main/PCB bay outer lip/wall is now **2.0 mm thick** (`X -1.5..0.5`, inner face/lid edge stays `X0.5`); main/PCB bay shortened 5 mm to switch wall **Y96–97.5**; left bay ends Y97.5 (no bottom/side lip); battery bay/spine end Y106.5; battery side/lid to Y110; upward-open bottom U-channel for lid tongue; wire slots; fixed carrier bosses + pilots (unchanged coordinates); switch/LED holes; only upper battery-lid screw pilot retained; front-left lid support tube Ø4.2 (r2.1) at `(4.5,5.2)` with **no cutout/notch** — 0.2 mm clear of the fixed carrier edge
- `MountingBoard_v0.17.2.9` — **unchanged flat** 2.0 mm carrier plate inside main enclosure: 4 main case holes only at the same fixed coordinates; **NO studs/bosses**; no PCB holes modelled — drill using PCB as guide and fasten with washer + nut on the far side
- `MasterLid_v0.17.2.9` — single L-shaped 3.5 mm lid; **4 BME vent slots**; left edge follows widened wall (`X0.5`); 4 complete circular Ø6.0 × 2.3 counterbores (front-left rim 0.7 mm at `(4.5,5.2)`, other 3 rims ≥1.0 mm); left lobe ends Y97.5, battery lobe ends Y106.5
- `BatteryLid_v0.17.2.9` — **sliding battery lid**: 3.5 mm vertical plate `Y106.5–110, Z2.5–22`, **bottom tongue** `X37.5–73.5, Y107.25–109.25, Z0.8–2.6`, 0.5 mm inner strip recess, **only 1 upper screw at z15.5**
- `Battery_Link_Strip_Reference` — 0.5 mm copper strip in lid recess (`X42–70.5`, `Y106.5–107.0`, `Z8.5–12.5`)
- `PCB_Board_Reference` — PCB board alone with measured mounting holes (separate object)
- `D1Mini_Reference`, `USB_Port_Reference`, `BME280_Reference`, `DS3231_RTC_Reference` — separate component envelopes
- `Battery_Cell_1..4` — four separate AA reference cylinders

## Changes in v0.17.2.9

**No geometry changes from v0.17.2.8** — this revision makes the object set complete and consistent with `old/enclosure_v0.17.2.step`:

1. **STEP includes all 14 named objects as separate solids:** `Case_Main_v0.17.2.9`, `MountingBoard_v0.17.2.9`, `MasterLid_v0.17.2.9`, `BatteryLid_v0.17.2.9`, `PCB_Board_Reference`, `D1Mini_Reference`, `USB_Port_Reference`, `BME280_Reference`, `DS3231_RTC_Reference`, `Battery_Link_Strip_Reference`, `Battery_Cell_1..4`.
2. **Fusion master script now builds every one of those 14 objects as its own component** (previously the PCB, D1 Mini, USB, BME, RTC were merged into one `PCB_Reference` body and the cells were not generated). Each reference box/solid is a separate component with the same names and coordinates as the STEP.
3. **Reference geometry follows v0.17.2.8:** carrier plate unchanged/flat, batteries/cells unchanged, link strip in battery-lid recess; only the enclosure parts carry the v0.17.2.7/v0.17.2.8 updates.


## Changes in v0.17.2.8

1. **Outside lip widened 0.5 mm outward** — the main-bay left outer face moved from `X-1.0` to **`X-1.5`** while the inner face/lid edge stays `X0.5`; the left wall/lip is now **2.0 mm thick** (was 1.5 mm). Overall envelope is **110 L × 76.5 W × 22 H mm** (`X -1.5..75`). Interior bay width remains 37.0 mm (`X0.5–37.5`); carrier plate, PCB, battery bay and lid edges are unaffected.
2. **Tube cutout removed — no need to move the 4 carrier mounting pins** — moving the 4 carrier pins/board 1 mm would break compatibility with the already-printed mounting board, so the carrier bosses stay fixed at `(6.5,11.3)`, `(32.5,11.3)`, `(6.5,84.7)`, `(32.5,84.7)`. Instead:
   - Front-left long screw/lid hole moved slightly from `(4.5,5.5)` to **`(4.5,5.2)`**.
   - Front-left lid support tube slimmed from Ø5.0 (r2.5) to **Ø4.2 (r2.1)**; its footprint now reaches only `Y7.3`, giving **0.2 mm clearance** to the fixed carrier front edge at `Y7.5` with no notch/cutout. Pilot hole (`Ø2.5`, `Z10–18.5`) is unchanged; tube wall around the pilot is 0.85 mm.
   - All four Ø6.0 × 2.3 counterbores are complete circular cavities: front-left has **0.7 mm front rim / 1.0 mm left rim**; the other three keep ≥1.0 mm rims.
   - Master-lid long-screw set: **`(4.5,5.2), (4.5,93.0), (56.25,7.0), (56.25,98.0)`**.
3. **Fusion script synced** — updated wall lip, front-left tube radius/position, screw coordinates, and removed the notch so the native Fusion generator matches the STEP.

## Changes carried from earlier revisions

- **Flat mounting board (unchanged geometry)** — 2.0 mm carrier plate `X2.0–37.0, Y7.5–88.5, Z3.5–5.5` with 1.5 mm corner chamfers; only the 4 main-case Ø3.4 holes (no underside studs/bosses, no PCB holes). PCB→carrier holes are drilled using the PCB as a guide and fastened with washer + nut on the opposite side. **Bosses/hole pattern stayed unchanged in v0.17.2.8/.2.9, so the existing printed board still fits.**
- **Sliding battery lid** — bottom tongue `X37.5–73.5, Y107.25–109.25, Z0.8–2.6` drops into upward-open case U-channel `X37.0–73.5, Y107.15–109.35, Z0.75–2.6`; undo the single upper short screw at `(x=56.25, z=15.5)` and slide the lid left over the open switch cutout. Bottom screw removed.
- **Main compartment shortened 5 mm** — switch wall at `Y96–97.5`, left bay ends `Y97.5`; switch/LED reference tips must stay at/inside `Y105.5` to clear sliding lid plane `Y106.5`.
- **Battery bay** — inner length `Y1.5–106.5` = 105.0 mm = 2× AA (101.0) + 4.0 mm spring slack; row 1 spring at deep/front, row 2 spring at lid end; open-ended with lid removed (no inner stop plate).
- **Wire pass-throughs** — spine `Y2.0–5.0 × Z3.5–5.5`; divider `Y2.25–4.25 × Z3.5–6.5`.
- **Copper link strip recess** — 0.5 mm deep in battery lid inner face `X42–70.5, Y106.5–107.0, Z8.5–12.5`.
- **4 lid vents** — `x=6.0, 9.4, 12.8, 16.2`, width 1.8, `Y53–75`.

## How to use in Fusion 360

### Option A — open the ready 3D STEP
1. Fusion 360 → **File > Open** → choose `enclosure/enclosure_v0.17.2.9.step`.
2. Opens as 14 true 3D solids with named components.
3. **File > Save As** → save your own `.f3d` project.

### Option B — generate the native parametric Fusion design
1. Fusion 360 → **File > New > Design**.
2. **Utilities > Scripts and Add-Ins** (or Shift+S) → **Scripts** → **Create New Script** → Python → paste `enclosure/enclosure_f360_v0.17.2.9.py` → close editor.
3. Select the script → **Run**.
4. **File > Save As** → `enclosure/enclosure_v0.17.2.9.f3d`.
5. Edit `Modify > Change Parameters` (`mb_*`) and re-run to rebuild.

## Key dimensions

| Item | Value |
|---|---|
| Envelope | 110 L × **76.5 W** × 22 H mm overall (`X -1.5..75`); main-bay outer lip widened +0.5 mm outward; battery side/lid stays at `X75`, Y110 |
| Walls / base | Main-bay left outer lip/wall **2.0 mm** `X -1.5..0.5` (inner face `X0.5`); front wall starts `X0.5`; other walls/base 1.5 mm |
| Lids | 3.5 mm; master lid + battery lid Ø6.0 × 2.3 counterbores (1.2 mm web; front-left rim 0.7 mm, other master-lid rims ≥1.0 mm) |
| Master lid outline | `(0.5,1.5)→(73.5,1.5)→(73.5,106.5)→(37.5,106.5)→(37.5,97.5)→(0.5,97.5)` (unchanged by outer lip) |
| Master lid long screws | 4× long 11.94 at `(4.5,5.2), (4.5,93.0), (56.25,7.0), (56.25,98.0)` |
| Front-left support tube | Ø4.2 (r2.1), center `(4.5,5.2)`, max `Y7.3` → 0.2 mm clear of carrier edge `Y7.5`; **no notch/cutout** |
| Carrier plate | **Unchanged flat** `X2.0–37.0`, `Y7.5–88.5`, `Z3.5–5.5`, 1.5 chamfers; 4 case holes Ø3.4 only — no studs/bosses |
| Case carrier bosses | **Unchanged** 4× Ø5.6 × 2.0 on base (`Z1.5–3.5`) at `(6.5,11.3),(32.5,11.3),(6.5,84.7),(32.5,84.7)`; pilot Ø2.5 × 3.3 deep from boss top |
| PCB ref | `65.30 × 34.16`, `X2.42–36.58`, `Y14.70–80.00`, `Z5.50–7.10`; holes `(5.12,50.60)`, `(32.88,45.05)` |
| PCB→carrier fixing | user-drilled holes with PCB guide + washer/nut underneath (no carrier studs) |
| Switch panel | wall `Y96–97.5`, `X0.5–37.5`; SW1 x12 / SW2 x27.5 / LED x19.75 at z11; lever tips ≤ `Y105.5` |
| Battery lid | plate `Y106.5–110, Z2.5–22`; bottom tongue `Y107.25–109.25, Z0.8–2.6`; case channel slot `X37–73.5, Y107.15–109.35, Z0.75–2.6` (open top + left) |
| Battery latch | **1× upper short 7.98** at `(x=56.25, z=15.5)`; bottom screw removed |
| Battery bay | inner Y1.5–106.5 = 105 mm = 2×AA(101)+4 mm spring slack; row1 spring front, row2 spring at lid |
| Wire slots | spine `Y2.0–5.0 × Z3.5–5.5`; divider `Y2.25–4.25 × Z3.5–6.5` |
| Master lid vents | 4 slots x=6.0, 9.4, 12.8, 16.2, width 1.8, Y53–75 |

## Notes

- Fusion `.f3d` is proprietary; open STEP or run master script and save `.f3d`.
- No single combined STL is shipped: export individual STL meshes per component from the STEP/Fusion assembly (e.g. Case_Main, MountingBoard, MasterLid, BatteryLid) using Fusion's right-click component → Save As Mesh / STL.
- Master script syntax-checked, not executed inside Fusion 360 here; send exact API traceback if adjustment needed.
