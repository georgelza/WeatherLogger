# F360 — Enclosure 3D Assembly + Native Fusion Script (design v0.17.2.6)

Current design is **v0.17.2.6** (sliding battery lid). Previous designs archived in `enclosure/old/` (`v0.17.2.5`, `v0.17.2.4`, `v0.17.2.3`, `v0.17.2.2`, `v0.17.2`). Source `.py` and `.step` files live in `enclosure/`; exported print files live in `enclosure/3D/`.

## Current files

| File | Purpose |
|---|---|
| **`enclosure_v0.17.2.6.step`** | Single combined 3D STEP assembly (true solids with depth/thickness, named components) |
| **`enclosure_f360_v0.17.2.6.py`** | Fusion 360 master script — builds all components natively in ONE active Design document (save as `.f3d`) |
| `README.md` | This file |
| `3D/` | Exported per-part STLs, G-code and PrusaSlicer project files (BatteryLid, Case_main, MasterLid, MountingBoard) |

Archived older designs: `enclosure/old/` (v0.17.2.4, v0.17.2.3, v0.17.2.2, v0.17.2 scripts/STEP/STL/README copies).

## Components

- `Case_Main_v0.17.2.6` — L-shaped case; main/PCB bay shortened 5 mm to switch wall **Y96–97.5**; left bay ends Y97.5 (no bottom/side lip); battery bay/spine end Y106.5; battery side/lid to Y110; upward-open bottom U-channel for lid tongue; wire slots; fixed carrier bosses + pilots; switch/LED holes; only upper battery-lid screw pilot retained
- `MountingBoard_v0.17.2.6` — **flat** 2.0 mm carrier plate inside main enclosure: 4 main case holes only; **NO studs/bosses**; no PCB holes modelled — drill using PCB as guide and fasten with washer + nut on the far side
- `MasterLid_v0.17.2.6` — single L-shaped 3.5 mm lid; **4 BME vent slots**; counterbored long-screw holes; left lobe ends Y97.5, battery lobe ends Y106.5
- `BatteryLid_v0.17.2.6` — **sliding battery lid**: 3.5 mm vertical plate `Y106.5–110, Z2.5–22`, **bottom tongue** `X37.5–73.5, Y107.25–109.25, Z0.8–2.6`, 0.5 mm inner strip recess, **only 1 upper screw at z15.5**
- `Battery_Link_Strip_Reference` — 0.5 mm copper strip in lid recess (`X42–70.5`, `Y106.5–107.0`, `Z8.5–12.5`)
- `PCB_Reference_v0.17.2.6`, `D1Mini_Reference`, `USB_Port_Reference`, `BME280_Reference`, `DS3231_RTC_Reference`, `Battery_Cell_1..4`

## Changes in v0.17.2.6

**Removed the 2 underside studs/bosses from the mounting board.** The carrier is now a plain flat 2.0 mm plate with only the 4 main case mounting holes. PCB→carrier holes are drilled using the PCB as a guide; fasten through the plate with a washer and nut on the opposite side. This removes any requirement for the PCB hole positions to align with features on the carrier.

## Changes carried from v0.17.2.5 — sliding battery lid

1. **Removed bottom battery-lid screw** — only one upper screw remains: short 7.98 at `x=56.25`, `z=15.5` into central spine. Lower screw at `z=6.5` removed from lid and spine pilot.
2. **Upward-open bottom channel on main case** — bottom sill block `X37.5–75, Y104–110, Z0–2.5` with open-top slot `X37.0–73.5, Y107.15–109.35, Z0.75–2.6`. Front/back lips at `Y104–107.15` and `Y109.35–110` stop the lid flipping out; left end open for sideways slide-out.
3. **Battery lid bottom tongue** — lid plate is `Y106.5–110, Z2.5–22` with tongue `X37.5–73.5, Y107.25–109.25, Z0.8–2.6` that drops down into the upward-open channel. Undo the single upper screw, then slide the lid **sideways left (-X) over the open switch L-cutout** for removal.
4. **Main compartment shortened 5 mm for slide clearance** — switch wall moved from `Y101–102.5` to **`Y96–97.5`**; left wall/base/lid left lobe end at **Y97.5**. PCB end Y80 → switch wall gap now **16 mm**.
   - Switch/LED reference tips must stay at/inside **Y105.5** (≤8 mm projection from wall outer face Y97.5), giving **1.0 mm clearance** to the sliding lid inner face/plane at `Y106.5`.
   - Master-lid rear-left screw moved from `(4.5,98.0)` to **`(4.5,93.0)`** to stay inside the shortened left lobe. Screw set: `(4.5,4.5), (4.5,93.0), (56.25,7.0), (56.25,98.0)`.
5. Retained from earlier: no inner battery back-stop plate; left bay open-ended / no recess lip; battery bay inner `Y1.5–106.5` = **105 mm = 2×AA(101) + 4 mm spring slack** (row1 spring at front; row2 spring at lid); wire slots spine `Y2.0–5.0×Z3.5–5.5` and divider `Y2.25–4.25×Z3.5–6.5`; 4 lid vents at `x=6.0,9.4,12.8,16.2`, width1.8, `Y53–75`; copper-strip recess 0.5 mm deep in lid inner face.

## How to use in Fusion 360

### Option A — open the ready 3D STEP
1. Fusion 360 → **File > Open** → choose `enclosure/enclosure_v0.17.2.6.step`.
2. Opens as true 3D solids with named components.
3. **File > Save As** → save your own `.f3d` project.

### Option B — generate the native parametric Fusion design
1. Fusion 360 → **File > New > Design**.
2. **Utilities > Scripts and Add-Ins** (or Shift+S) → **Scripts** → **Create New Script** → Python → paste `enclosure/enclosure_f360_v0.17.2.6.py` → close editor.
3. Select the script → **Run**.
4. **File > Save As** → `enclosure/enclosure_v0.17.2.6.f3d`.
5. Edit `Modify > Change Parameters` (`mb_*`) and re-run to rebuild.

## Key dimensions

| Item | Value |
|---|---|
| Envelope | 110 L × 75 W × 22 H mm (left bay ends Y97.5; battery side/lid Y110) |
| Walls / base | 1.5 mm |
| Lids | 3.5 mm; master lid + battery lid Ø6.0 × 2.3 counterbores (1.2 mm web) |
| Carrier plate | **Flat** `X2.0–37.0`, `Y7.5–88.5`, `Z3.5–5.5`, 1.5 chamfers; 4 case holes Ø3.4 only — no studs/bosses |
| PCB ref | `65.30 × 34.16`, `X2.42–36.58`, `Y14.70–80.00`, `Z5.50–7.10`; holes `(5.12,50.60)`, `(32.88,45.05)` |
| PCB→carrier fixing | user-drilled holes with PCB guide + washer/nut underneath (no carrier studs) |
| Switch panel | wall `Y96–97.5`; SW1 x12 / SW2 x27.5 / LED x19.75 at z11; lever tips ≤ `Y105.5` |
| Battery lid | plate `Y106.5–110, Z2.5–22`; bottom tongue `Y107.25–109.25, Z0.8–2.6`; case channel slot `X37–73.5, Y107.15–109.35, Z0.75–2.6` (open top + left) |
| Battery latch | **1× upper short 7.98** at `(x=56.25, z=15.5)`; bottom screw removed |
| Battery bay | inner Y1.5–106.5 = 105 mm = 2×AA(101)+4 mm spring slack; row1 spring front, row2 spring at lid |
| Wire slots | spine `Y2.0–5.0 × Z3.5–5.5`; divider `Y2.25–4.25 × Z3.5–6.5` |
| Master lid vents | 4 slots x=6.0,9.4,12.8,16.2, width1.8, Y53–75 |

## Notes

- Fusion `.f3d` is proprietary; open STEP or run master script and save `.f3d`.
- No single combined STL is shipped: export individual STL meshes per component from the STEP/Fusion assembly (e.g. Case_Main, MountingBoard, MasterLid, BatteryLid) using Fusion's right-click component → Save As Mesh / STL.
- Master script syntax-checked, not executed inside Fusion 360 here; send exact API traceback if adjustment needed.
