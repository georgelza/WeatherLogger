"""
Fusion 360 — single-design enclosure generator (v0.17.2.9)

Creates ALL design objects (matching enclosure_v0.17.2.9.step and the old v0.17.2 object list)
in ONE active Fusion 360 Design document, so they live in one project file when saved as e.g.
enclosure/enclosure_v0.17.2.9.f3d:

  Case_Main_v0.17.2.9       base, walls (main-bay outer lip +0.5 mm outward = 2.0 wall), divider,
                          switch wall, battery floor, spine, master-lid support tubes,
                          4 fixed carrier bosses + pilots (unchanged), wire slots
  MountingBoard_v0.17.2.9   variable 2.0 mm flat carrier plate + 4 main case holes only (NO studs/bosses; PCB holes drilled with PCB guide, washer+nut underneath)
  MasterLid_v0.17.2.9       single L-shaped 3.5 mm lid, vents, counterbored long-screw holes
  BatteryLid_v0.17.2.9      3.5 mm sliding battery end cap
  PCB_Board_Reference       PCB board + measured mounting holes (separate component)
  D1Mini_Reference          D1 Mini envelope (separate component)
  USB_Port_Reference        USB port envelope (separate component)
  BME280_Reference          BME280 envelope (separate component)
  DS3231_RTC_Reference      DS3231 RTC envelope (separate component)
  Battery_Link_Strip_Reference  0.5 mm copper link strip in lid recess
  Battery_Cell_1..4         four AA cell reference cylinders (separate components)

HOW TO USE:
  1. In Fusion 360: File > New > Design (a new empty Fusion Design document).
  2. Utilities > Scripts and Add-Ins > Python > Create New Script (or add this folder), paste this file.
  3. Run the script. It creates all 14 components above in THIS ONE active design document.
  4. File > Save As → save the single Design as enclosure/enclosure_v0.17.2.9.f3d (or your preferred name).
  5. Edit Fusion User Parameters prefixed "mb_" via Modify > Change Parameters, then re-run the script
     to rebuild all components from the updated parameters.

All coordinates are enclosure coordinates in mm (converted to Fusion cm internally):
  X = width -1.5..75 (main-bay outer lip 0.5 mm wider outward: wall X=-1.5..0.5,
  interior/lid edge stays X0.5; existing mounting holes/bosses stay at original X/Y),
  Y = length 0..110 (front/USB=0), Z = height 0..22 (bottom=0).
"""

import adsk.core
import adsk.fusion
import traceback

DEFAULTS = [
    ('mb_plate_x0', 2.00, 'Carrier plate left X'),
    ('mb_plate_x1', 37.00, 'Carrier plate right X'),
    ('mb_plate_y0', 7.50, 'Carrier plate front Y'),
    ('mb_plate_y1', 88.50, 'Carrier plate back Y'),
    ('mb_corner_chamfer', 1.50, 'Carrier corner chamfer'),
    ('mb_plate_z', 3.50, 'Carrier plate bottom Z'),
    ('mb_plate_thk', 2.00, 'Carrier plate thickness'),
    ('mb_base_top_z', 1.50, 'Case base top Z'),
    ('mb_case_hole_d', 3.40, 'Carrier case screw clearance diameter'),
    ('mb_case_hole_inset_x', 4.50, 'Carrier case hole X inset'),
    ('mb_case_hole_inset_y', 3.80, 'Carrier case hole Y inset'),
    ('mb_pcb_x0', 2.42, 'PCB board left X'),
    ('mb_pcb_y0', 14.70, 'PCB board front Y'),
    ('mb_pcb_left_dx', 2.70, 'Left PCB hole X from board front-left'),
    ('mb_pcb_left_dy', 35.90, 'Left PCB hole Y from board front-left'),
    ('mb_pcb_right_dx', 30.46, 'Right PCB hole X from board front-left'),
    ('mb_pcb_right_dy', 30.35, 'Right PCB hole Y from board front-left'),
    ('mb_wall_t', 1.50, 'Case outer wall / base thickness'),
    ('mb_height', 22.00, 'Case outer height'),
    ('mb_lid_thk', 3.50, 'Master lid and battery lid thickness'),
    ('mb_lid_cb_depth', 2.30, 'Lid screw-head counterbore depth'),
    ('mb_lid_cb_d', 6.00, 'Lid screw-head counterbore diameter'),
    ('mb_lid_screw_d', 3.20, 'Lid screw clearance diameter'),
    ('mb_case_boss_d', 5.60, 'Fixed case carrier boss OD'),
    ('mb_case_boss_h', 2.00, 'Fixed case carrier boss height'),
    ('mb_case_pilot_d', 2.50, 'Case boss pilot hole diameter'),
    ('mb_case_pilot_depth', 3.30, 'Case boss pilot depth'),
]

PCB_X0, PCB_X1 = 2.42, 36.58
PCB_Y0, PCB_Y1 = 14.70, 80.00
PCB_Z0, PCB_Z1 = 5.50, 7.10
PCB_TOP = 15.50
DIV_X0, DIV_X1 = 37.50, 39.00
SWW_Y0, SWW_Y1 = 96.00, 97.50   # main compartment shortened 5mm for lid slide clearance
REC_Y1 = 112.50
BAT_LID_Y0 = 106.50
BAT_FLOOR_Z = 3.50
CELL_X1, CELL_X2, CELL_R = 46.0, 66.5, 7.0
CELL_ZC = BAT_FLOOR_Z + CELL_R
CELL_Y0, CELL_YM, CELL_Y1 = 5.5, 56.0, 106.5
ROW2_Y0, ROW2_YM, ROW2_Y1 = 1.5, 52.0, 102.5
PLATE_Y0, PLATE_Y1 = 106.50, 108.00
SPINE_X0, SPINE_X1 = 53.25, 59.25
SPINE_C = 56.25
XL, XIN = -1.5, 0.5   # main-bay outer lip widened 0.5 mm outward: 2.0 mm wall, inner face X0.5
SW_XS = [12.0, 27.5]
LED_X = 19.75
LONG_SCREWS = [(4.5, 5.2), (4.5, 93.0), (SPINE_C, 7.0), (SPINE_C, 98.0)]  # front-left complete counterbore rim + carrier clearance
TUBE_RADII = [2.1, 2.5, 2.5, 2.5]  # front-left slimmed to clear fixed carrier edge Y7.5
LID_POLY = [(0.5, 1.5), (73.5, 1.5), (73.5, BAT_LID_Y0), (37.5, BAT_LID_Y0), (37.5, SWW_Y1), (0.5, SWW_Y1)]


def get_or_add_params(design):
    vals = {}
    up = design.userParameters
    for name, default_mm, desc in DEFAULTS:
        existing = None
        try:
            existing = up.itemByName(name)
        except Exception:
            existing = None
        if existing is None:
            try:
                inp = adsk.core.ValueInput.createByString('{} mm'.format(default_mm))
                up.add(name, inp, 'mm', desc)
                vals[name] = float(default_mm)
            except Exception:
                inp = adsk.core.ValueInput.createByReal(default_mm / 10.0)
                up.add(name, inp, 'mm', desc)
                vals[name] = float(default_mm)
        else:
            vals[name] = float(existing.value) * 10.0
    return vals


def clear_managed_components(design):
    root = design.rootComponent
    occs = root.occurrences
    for i in range(occs.count - 1, -1, -1):
        occ = occs.item(i)
        if occ.component.name in MANAGED:
            occ.deleteMe()


def new_component(design, name):
    occ = design.rootComponent.occurrences.addNewComponent(adsk.core.Matrix3D.create())
    occ.component.name = name
    return occ.component


def sketch_pt(sketch, x, y, z):
    return sketch.modelToSketchSpace(
        adsk.core.Point3D.create(x / 10.0, y / 10.0, z / 10.0))


def offset_plane(comp, z_mm):
    planes = comp.constructionPlanes
    pin = planes.createInput()
    pin.setByOffset(comp.xYConstructionPlane, adsk.core.ValueInput.createByReal(z_mm / 10.0))
    return planes.add(pin)


def add_circle(sketch, x, y, z, r):
    sk = sketch.sketchCurves.sketchCircles
    sk.addByCenterRadius(sketch_pt(sketch, x, y, z), r / 10.0)


def extrude(comp, prof, dist_mm, op):
    return comp.features.extrudeFeatures.addSimple(
        prof, adsk.core.ValueInput.createByReal(dist_mm / 10.0), op)


def add_cyl(comp, x, y, z0, z1, r, op):
    pl = offset_plane(comp, z0)
    sk = comp.sketches.add(pl)
    add_circle(sk, x, y, z0, r)
    if sk.profiles.count:
        extrude(comp, sk.profiles.item(0), z1 - z0, op)


def add_box(comp, x0, x1, y0, y1, z0, z1, op):
    pl = offset_plane(comp, z0)
    sk = comp.sketches.add(pl)
    pts = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    p = [sketch_pt(sk, x, y, z0) for x, y in pts]
    ln = sk.sketchCurves.sketchLines
    for i in range(4):
        ln.addByTwoPoints(p[i], p[(i + 1) % 4])
    if sk.profiles.count:
        extrude(comp, sk.profiles.item(0), z1 - z0, op)


def cut_cyl(comp, x, y, z0, z1, r):
    add_cyl(comp, x, y, z0, z1, r, adsk.fusion.FeatureOperations.CutFeatureOperation)


def offset_plane_y(comp, y_mm):
    planes = comp.constructionPlanes
    pin = planes.createInput()
    o = adsk.core.Point3D.create(0.0, y_mm / 10.0, 0.0)
    px = adsk.core.Point3D.create(1.0, y_mm / 10.0, 0.0)
    pz = adsk.core.Point3D.create(0.0, y_mm / 10.0, 1.0)
    pin.setByThreePoints(o, px, pz)
    return planes.add(pin)


def add_cyl_y(comp, x, z, y0, y1, r, op):
    yc = 0.5 * (y0 + y1)
    pl = offset_plane_y(comp, yc)
    sk = comp.sketches.add(pl)
    add_circle(sk, x, yc, z, r)
    if sk.profiles.count:
        ext = comp.features.extrudeFeatures
        inp = ext.createInput(sk.profiles.item(0), op)
        inp.setSymmetricExtent(adsk.core.ValueInput.createByReal(abs(y1 - y0) / 10.0), True)
        ext.add(inp)


def cut_polygon(comp, pts, z0, depth):
    pl = offset_plane(comp, z0)
    sk = comp.sketches.add(pl)
    p = [sketch_pt(sk, x, y, z0) for x, y in pts]
    ln = sk.sketchCurves.sketchLines
    for i in range(len(p)):
        ln.addByTwoPoints(p[i], p[(i + 1) % len(p)])
    if sk.profiles.count:
        extrude(comp, sk.profiles.item(0), depth,
                adsk.fusion.FeatureOperations.CutFeatureOperation)


def build_mounting_board(design, P, name):
    comp = new_component(design, name)
    x0, x1 = P['mb_plate_x0'], P['mb_plate_x1']
    y0, y1 = P['mb_plate_y0'], P['mb_plate_y1']
    c = min(P['mb_corner_chamfer'], min(x1 - x0, y1 - y0) / 3.0)
    zp, zt = P['mb_plate_z'], P['mb_plate_z'] + P['mb_plate_thk']
    # plate
    pl = offset_plane(comp, zp)
    sk = comp.sketches.add(pl)
    sk.name = 'PlateOutline'
    pts = [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c),
           (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)]
    p = [sketch_pt(sk, x, y, zp) for x, y in pts]
    ln = sk.sketchCurves.sketchLines
    for i in range(len(p)):
        ln.addByTwoPoints(p[i], p[(i + 1) % len(p)])
    extrude(comp, sk.profiles.item(0), P['mb_plate_thk'],
            adsk.fusion.FeatureOperations.NewBodyFeatureOperation)
    case_holes = [
        (x0 + P['mb_case_hole_inset_x'], y0 + P['mb_case_hole_inset_y']),
        (x1 - P['mb_case_hole_inset_x'], y0 + P['mb_case_hole_inset_y']),
        (x0 + P['mb_case_hole_inset_x'], y1 - P['mb_case_hole_inset_y']),
        (x1 - P['mb_case_hole_inset_x'], y1 - P['mb_case_hole_inset_y']),
    ]
    # case clearance holes through plate
    skh = comp.sketches.add(offset_plane(comp, zp))
    for hx, hy in case_holes:
        add_circle(skh, hx, hy, zp, P['mb_case_hole_d'] / 2.0)
    for i in range(skh.profiles.count):
        extrude(comp, skh.profiles.item(i), P['mb_plate_thk'] + 1.0,
                adsk.fusion.FeatureOperations.CutFeatureOperation)
    # Flat plate only: NO underside studs/bosses and NO PCB holes modelled.
    # Drill PCB->carrier holes using the PCB as a guide; fasten with washer + nut on the far side.
    if comp.bRepBodies.count:
        comp.bRepBodies.item(0).name = 'CarrierPlate'
    return comp


def build_case(design, P, name):
    comp = new_component(design, name)
    t = P['mb_wall_t']
    H = P['mb_height']
    W, L = 75.0, 110.0
    N = adsk.fusion.FeatureOperations.NewBodyFeatureOperation
    J = adsk.fusion.FeatureOperations.JoinFeatureOperation
    ov = 0.05
    # L-shaped base: left bay (PCB + switch recess) stops at switch wall back face Y97.5; battery side full length Y110
    add_box(comp, XL, DIV_X0, 0, SWW_Y1, 0, t, N)           # base left bay, outer lip widened to X-1.5
    add_box(comp, DIV_X0, W, 0, L, 0, t, J)                 # base right/battery side
    # outer walls (overlap base slightly for union)
    add_box(comp, XL, XIN, 0, SWW_Y1, t - ov, H, J)         # widened left/outer lip 2.0 mm wall (inner face X0.5)
    add_box(comp, W - t, W, 0, L, t - ov, H, J)             # right wall
    add_box(comp, XIN, W - t, 0, t, t - ov, H, J)           # front wall
    # divider, switch wall, battery floor, battery spine (NO back wall left bay, NO inner back-stop wall)
    add_box(comp, DIV_X0, DIV_X1, t, BAT_LID_Y0, t - ov, H - P['mb_lid_thk'], J)
    add_box(comp, XIN, DIV_X0, SWW_Y0, SWW_Y1, t - ov, H - P['mb_lid_thk'], J)
    add_box(comp, DIV_X1, W - t, t, BAT_LID_Y0, t - ov, BAT_FLOOR_Z, J)
    add_box(comp, SPINE_X0, SPINE_X1, t, BAT_LID_Y0, t - ov, H - P['mb_lid_thk'], J)
    add_box(comp, DIV_X0, W, 104.0, L, 0.0, 2.5, J)   # bottom sill/channel block at battery back
    # Master-lid support tubes (top at 18.5); front-left slightly slimmer for carrier clearance
    for (tx, ty), tr in zip(LONG_SCREWS, TUBE_RADII):
        add_cyl(comp, tx, ty, t - ov, H - P['mb_lid_thk'], tr, J)
    # Fixed carrier bosses on base top (z1.5..3.5) + pilot holes
    x0, x1 = P['mb_plate_x0'], P['mb_plate_x1']
    y0, y1 = P['mb_plate_y0'], P['mb_plate_y1']
    cb_pts = [
        (x0 + P['mb_case_hole_inset_x'], y0 + P['mb_case_hole_inset_y']),
        (x1 - P['mb_case_hole_inset_x'], y0 + P['mb_case_hole_inset_y']),
        (x0 + P['mb_case_hole_inset_x'], y1 - P['mb_case_hole_inset_y']),
        (x1 - P['mb_case_hole_inset_x'], y1 - P['mb_case_hole_inset_y']),
    ]
    bd = P['mb_case_boss_d'] / 2.0
    bz1 = t + P['mb_case_boss_h']
    for bx, by in cb_pts:
        add_cyl(comp, bx, by, t - ov, bz1, bd, J)
    # pilot holes Ø2.5 x 3.3 deep from boss top (leaves 0.2 base floor)
    pz0 = max(0.0, bz1 - P['mb_case_pilot_depth'])
    for bx, by in cb_pts:
        cut_cyl(comp, bx, by, pz0, bz1 + 0.1, P['mb_case_pilot_d'] / 2.0)
    # Wire pass-through cutouts at deep/front end of battery bay:
    C = adsk.fusion.FeatureOperations.CutFeatureOperation
    # 1) through central battery-channel spine: 2 mm high x 3 mm horizontal (Y)
    add_box(comp, SPINE_X0 - 0.5, SPINE_X1 + 0.5, 2.0, 5.0, 3.5, 5.5, C)
    # 2) through battery/main divider X37.5..39: 3 mm high x 2 mm horizontal (Y)
    add_box(comp, DIV_X0 - 0.5, DIV_X1 + 0.5, 2.25, 4.25, 3.5, 6.5, C)
    # Upward-open U-channel slot at battery back bottom: X37.0..73.5, Y107.15..109.35, Z0.75..2.6
    add_box(comp, 37.0, 73.5, 107.15, 109.35, 0.75, 2.6, C)
    # Switch / LED panel holes through switch wall Y96-97.5 at Z11
    for sx in SW_XS:
        add_cyl_y(comp, sx, 11.0, SWW_Y0 - 0.4, SWW_Y1 + 0.4, 3.1, C)
    add_cyl_y(comp, LED_X, 11.0, SWW_Y0 - 0.4, SWW_Y1 + 0.4, 1.55, C)
    # Only upper battery-lid screw pilot retained at Z15.5 (lower screw removed); Ø2.5 into spine/backstop
    add_cyl_y(comp, SPINE_C, 15.5, BAT_LID_Y0 - 4.5, BAT_LID_Y0 + 0.15, 1.25, C)
    if comp.bRepBodies.count:
        comp.bRepBodies.item(0).name = 'CaseMain'
    return comp


def build_master_lid(design, P, name):
    comp = new_component(design, name)
    H = P['mb_height']
    lt = P['mb_lid_thk']
    zb = H - lt
    N = adsk.fusion.FeatureOperations.NewBodyFeatureOperation
    # L-shaped plate
    pl = offset_plane(comp, zb)
    sk = comp.sketches.add(pl)
    p = [sketch_pt(sk, x, y, zb) for x, y in LID_POLY]
    ln = sk.sketchCurves.sketchLines
    for i in range(len(p)):
        ln.addByTwoPoints(p[i], p[(i + 1) % len(p)])
    extrude(comp, sk.profiles.item(0), lt, N)
    # vents over BME: 3 slots x 7.5/11/14.5, width1.8, Y53..75
    for vx in (6.0, 9.4, 12.8, 16.2):
        cut_polygon(comp, [(vx - 0.9, 53), (vx + 0.9, 53), (vx + 0.9, 75), (vx - 0.9, 75)],
                    zb, lt + 1.0)
    # 4 long-screw clearance holes + counterbores
    skc = comp.sketches.add(offset_plane(comp, zb))
    for sx, sy in LONG_SCREWS:
        add_circle(skc, sx, sy, zb, P['mb_lid_screw_d'] / 2.0)
    for i in range(skc.profiles.count):
        extrude(comp, skc.profiles.item(i), lt + 1.0,
                adsk.fusion.FeatureOperations.CutFeatureOperation)
    zcb = H - P['mb_lid_cb_depth']
    skcb = comp.sketches.add(offset_plane(comp, zcb))
    for sx, sy in LONG_SCREWS:
        add_circle(skcb, sx, sy, zcb, P['mb_lid_cb_d'] / 2.0)
    for i in range(skcb.profiles.count):
        extrude(comp, skcb.profiles.item(i), P['mb_lid_cb_depth'] + 0.5,
                adsk.fusion.FeatureOperations.CutFeatureOperation)
    if comp.bRepBodies.count:
        comp.bRepBodies.item(0).name = 'MasterLid'
    return comp


def build_battery_lid(design, P, name):
    comp = new_component(design, name)
    H = P['mb_height']
    lt = P['mb_lid_thk']
    N = adsk.fusion.FeatureOperations.NewBodyFeatureOperation
    C = adsk.fusion.FeatureOperations.CutFeatureOperation
    add_box(comp, DIV_X0, 75.0 - P['mb_wall_t'], BAT_LID_Y0, 110.0, 2.5, H, N)
    # bottom tongue slips down into upward-open case channel (X37.5..73.5, Y107.25..109.25, Z0.8..2.6)
    add_box(comp, DIV_X0, 75.0 - P['mb_wall_t'], 107.25, 109.25, 0.80, 2.6,
            adsk.fusion.FeatureOperations.JoinFeatureOperation)
    # 0.5 mm deep recess in inner face for the copper strip joining the two battery rows
    add_box(comp, 42.0, 70.5, BAT_LID_Y0, BAT_LID_Y0 + 0.5, 8.5, 12.5, C)
    # Only upper battery-lid screw retained at X56.25, Z15.5: Ø3.2 clearance + Ø6.0 x 2.3 outer counterbore
    add_cyl_y(comp, SPINE_C, 15.5, BAT_LID_Y0 - 0.2, 110.2, 1.6, C)
    add_cyl_y(comp, SPINE_C, 15.5, 110.0 - 2.3, 110.2, 3.0, C)
    if comp.bRepBodies.count:
        comp.bRepBodies.item(0).name = 'BatteryLid'
    return comp


def build_link_strip_reference(design, P, name):
    comp = new_component(design, name)
    N = adsk.fusion.FeatureOperations.NewBodyFeatureOperation
    add_box(comp, 42.0, 70.5, BAT_LID_Y0, BAT_LID_Y0 + 0.5, 8.5, 12.5, N)
    if comp.bRepBodies.count:
        comp.bRepBodies.item(0).name = 'BatteryLinkStrip'
    return comp


def build_box_reference(design, name, x0, x1, y0, y1, z0, z1):
    comp = new_component(design, name)
    N = adsk.fusion.FeatureOperations.NewBodyFeatureOperation
    add_box(comp, x0, x1, y0, y1, z0, z1, N)
    if comp.bRepBodies.count:
        comp.bRepBodies.item(0).name = name
    return comp


def build_pcb_board_reference(design, P, name):
    comp = new_component(design, name)
    N = adsk.fusion.FeatureOperations.NewBodyFeatureOperation
    add_box(comp, PCB_X0, PCB_X1, PCB_Y0, PCB_Y1, PCB_Z0, PCB_Z1, N)
    # measured mounting holes
    pcb_holes = [
        (P['mb_pcb_x0'] + P['mb_pcb_left_dx'], P['mb_pcb_y0'] + P['mb_pcb_left_dy']),
        (P['mb_pcb_x0'] + P['mb_pcb_right_dx'], P['mb_pcb_y0'] + P['mb_pcb_right_dy']),
    ]
    for hx, hy in pcb_holes:
        cut_cyl(comp, hx, hy, PCB_Z0 - 0.1, PCB_Z1 + 0.2, 1.6)
    if comp.bRepBodies.count:
        comp.bRepBodies.item(0).name = 'PCB_Board_Reference'
    return comp


def build_battery_cell_reference(design, name, x, y0, y1, z, r):
    comp = new_component(design, name)
    N = adsk.fusion.FeatureOperations.NewBodyFeatureOperation
    add_cyl_y(comp, x, z, y0, y1, r, N)
    if comp.bRepBodies.count:
        comp.bRepBodies.item(0).name = name
    return comp


MANAGED = [
    'Case_Main_v0.17.2.9', 'MountingBoard_v0.17.2.9', 'MasterLid_v0.17.2.9',
    'BatteryLid_v0.17.2.9', 'PCB_Board_Reference', 'D1Mini_Reference',
    'USB_Port_Reference', 'BME280_Reference', 'DS3231_RTC_Reference',
    'Battery_Link_Strip_Reference', 'Battery_Cell_1', 'Battery_Cell_2',
    'Battery_Cell_3', 'Battery_Cell_4',
]


def run(context):
    ui = None
    try:
        app = adsk.core.Application.get()
        ui = app.userInterface
        if app.activeDocument is None:
            app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
        design = adsk.fusion.Design.cast(app.activeProduct)
        if design is None:
            ui.messageBox('Open/create a Fusion 360 Design document first, then run this script.')
            return
        P = get_or_add_params(design)
        # Clear previous generated components once, then rebuild all in this single Design
        clear_managed_components(design)
        build_mounting_board(design, P, 'MountingBoard_v0.17.2.9')
        build_case(design, P, 'Case_Main_v0.17.2.9')
        build_master_lid(design, P, 'MasterLid_v0.17.2.9')
        build_battery_lid(design, P, 'BatteryLid_v0.17.2.9')
        build_link_strip_reference(design, P, 'Battery_Link_Strip_Reference')
        build_pcb_board_reference(design, P, 'PCB_Board_Reference')
        build_box_reference(design, 'D1Mini_Reference', 5.0, 29.0, 16.0, 48.5, PCB_Z1 - 0.1, 15.3)
        build_box_reference(design, 'USB_Port_Reference', 12.5, 21.5, 13.0, 16.0, 8.7, 12.3)
        build_box_reference(design, 'BME280_Reference', 4.0, 17.5, 51.5, 77.0, PCB_Z1 - 0.1, 11.8)
        build_box_reference(design, 'DS3231_RTC_Reference', 18.5, 35.8, 51.5, 77.0, PCB_Z1 - 0.1, 12.2)
        build_battery_cell_reference(design, 'Battery_Cell_1', CELL_X1, CELL_Y0, CELL_YM, CELL_ZC, CELL_R)
        build_battery_cell_reference(design, 'Battery_Cell_2', CELL_X1, CELL_YM, CELL_Y1, CELL_ZC, CELL_R)
        build_battery_cell_reference(design, 'Battery_Cell_3', CELL_X2, ROW2_Y0, ROW2_YM, CELL_ZC, CELL_R)
        build_battery_cell_reference(design, 'Battery_Cell_4', CELL_X2, ROW2_YM, ROW2_Y1, CELL_ZC, CELL_R)
        ui.messageBox(
            'Enclosure v0.17.2.9 built in the current Design document (all 14 objects):\n'
            '  Case_Main_v0.17.2.9\n'
            '  MountingBoard_v0.17.2.9\n'
            '  MasterLid_v0.17.2.9\n'
            '  BatteryLid_v0.17.2.9\n'
            '  PCB_Board_Reference\n'
            '  D1Mini_Reference\n'
            '  USB_Port_Reference\n'
            '  BME280_Reference\n'
            '  DS3231_RTC_Reference\n'
            '  Battery_Link_Strip_Reference\n'
            '  Battery_Cell_1..4\n\n'
            'Save this single document as enclosure/enclosure_v0.17.2.9.f3d.\n'
            'Edit mb_* User Parameters and re-run to rebuild.'
        )
    except Exception:
        if ui:
            ui.messageBox('Enclosure script failed:\n{}'.format(traceback.format_exc()))
        else:
            raise
