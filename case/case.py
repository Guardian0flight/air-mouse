"""
Shire Air Mouse - wand case for the Waveshare ESP32-S3-Touch-LCD-1.69.

Parametric CadQuery model. Two parts, joined with 6 x M2x10 screws:
  top shell  - front face the screen sits on (board drops through), choc switch plate, side openings
  back tray  - floor with the battery bay and an engraved elven leaf

Coordinates: X across the remote, Y along it (screen end is +Y), Z through it
(back = 0, front face = H). The screen glass is centred on X=0, Y=0.

Run:  python case.py        -> out/air_mouse_case.step, out/*_top.stl, out/*_tray.stl
"""
import math
import cadquery as cq

# ---------------- measurements (mm) - adjust to your parts ----------------
# Board (Waveshare drawing, turned upright: buttons on the right, USB-C on the left)
GLASS_W, GLASS_H = 33.13, 41.13       # cover glass outline
ACTIVE_W, ACTIVE_H = 27.97, 32.63     # lit display area
GLASS_R = 5.3                         # glass corner radius (measured off the Waveshare drawing)
FRAME_W, FRAME_H = 31.04, 39.78       # metal frame under the glass (measured 1.222" x 1.566")
FRAME_R = 4.6                         # its corner radius (estimate: glass corners, ~1 mm inset)
# Test fit: the recess corners come in 0.025" at the apex. A corner arc's apex sits
# r*(sqrt(2)-1) in from the square corner, so that's a radius increase of 0.025"/(sqrt(2)-1).
CORNER_EXTRA = 0.025 * 25.4 / (math.sqrt(2) - 1)
PCB_W, PCB_H = 29.83, 37.12           # PCB behind the glass
SCREEN_T = 1.65                       # glass + display layer, the part wider than the PCB (measured 0.065")
GLASS_RECESS = 0.5                    # screen sits in a shallow recess on the front, standing proud by the rest
BOARD_T = 10.8                        # glass front to tallest part on the back (measured 0.424")
USB_Y = -0.66 + 2.0 - 0.05 * 25.4     # USB-C centre along Y (left edge); test fits: +2 mm, then 0.05" back toward the bottom
USB_DEPTH = 8.1                       # glass front to USB-C centre (measured 0.318")
USB_DZ = 1.0                          # test fit: USB-C opening raised 1 mm toward the screen face
SIDE_BTN_DEPTH = 8.1                  # glass front to centre of PWR/BOOT/RST (measured 0.318")
PWR_Y, BOOT_Y, RST_Y = 9.24, 0.04, -8.46  # side buttons along Y (right edge): PWR is the top one
PWR_DZ = 1.0                          # test fit: PWR pad + nub raised 1 mm toward the screen face

# Battery (MakerFocus 3000 mAh, 103665: 65 x 36 x 10, some listings 67 x 36 x 12)
BAT_L, BAT_W, BAT_T = 67.0, 36.0, 12.0
BAT_CLEAR = 1.0

# Choc v1 switches
CHOC_CUT = 13.9                       # plate cut-out (13.8 nominal + print tolerance)
CHOC_PLATE = 1.3                      # plate thickness the clips expect
SW_LR_Y, SW_LR_DX = -36.0, 9.25       # Left/Right row
SW_AIR_Y = -56.0                      # Air toggle

# Shell
W = 44.0                              # width
H = 17.0                              # depth (back to front)
WALL = 2.0
SKIN = 1.6                            # front skin
FLOOR = 2.0
ARC_Y = 10.0                          # centre of the rounded top (hobbit-door arch)
Y_BOT = -142.0                        # bottom end of the remote
R_END = 10.0                          # bottom corner radius
Z_SPLIT = 4.5                         # where top shell and tray meet
LIP = 1.5                             # alignment lip depth
ENGRAVE = 0.5

# Screws (M2 x 10 self-tapping into printed bosses)
SCREWS = [(-8.5, 23.5), (8.5, 23.5), (-15.0, -60.0), (15.0, -60.0), (-12.0, -137.0), (12.0, -137.0)]
BOSS_D, PILOT_D, CLEAR_D, HEAD_D, HEAD_DEPTH = 5.0, 1.7, 2.3, 4.2, 1.4

GLASS_FRONT_Z = H - GLASS_RECESS + SCREEN_T  # the screen sits on top of the case
BAT_Y0 = -64.0                        # battery bay top end


def outline_sketch(inset):
    """Body outline (round top, rounded bottom corners), shrunk by `inset`."""
    r = W / 2 - inset
    yb = Y_BOT + inset
    return (cq.Sketch()
            .push([(0, ARC_Y)]).circle(r).reset()
            .push([(0, (ARC_Y + yb) / 2)]).rect(2 * r, ARC_Y - yb).reset()
            .clean()
            .vertices("<Y").fillet(max(0.5, R_END - inset)))


def outline(inset, z0, z1):
    """The outline as a prism from z0 to z1."""
    return cq.Workplane("XY").workplane(offset=z0).placeSketch(outline_sketch(inset)).extrude(z1 - z0)


def taper(inset0, z0, inset1, z1):
    """Solid that shrinks from the outline at `inset0` (z0) to `inset1` (z1)."""
    return (cq.Workplane("XY").workplane(offset=z0)
            .placeSketch(outline_sketch(inset0), outline_sketch(inset1).moved(cq.Location(cq.Vector(0, 0, z1 - z0))))
            .loft())


def box(cx, cy, z0, sx, sy, sz, r=0):
    b = cq.Workplane("XY").workplane(offset=z0).center(cx, cy).rect(sx, sy)
    b = b.extrude(sz)
    if r > 0:
        b = b.edges("|Z").fillet(r)
    return b


def cyl(cx, cy, z0, d, h):
    return cq.Workplane("XY").workplane(offset=z0).center(cx, cy).circle(d / 2).extrude(h)


def leaf(cx, cy, length, width, z0, depth, angle=90, outline_w=None):
    """Elven leaf (broad base, long tapering tip) pointing along `angle` degrees.
    Solid for engraving: the full leaf, or just its outline band if outline_w is set."""
    pts = []
    n = 24
    for i in range(n + 1):
        t = i / n
        hw = math.sin((t ** 0.75) * math.pi) * width / 2
        pts.append((t * length, hw))
    for i in range(n - 1, 0, -1):
        t = i / n
        hw = math.sin((t ** 0.75) * math.pi) * width / 2
        pts.append((t * length, -hw))
    a = math.radians(angle)
    ca, sa = math.cos(a), math.sin(a)
    pts = [(cx + x * ca - y * sa, cy + x * sa + y * ca) for x, y in pts]
    wp = cq.Workplane("XY").workplane(offset=z0)
    solid = wp.polyline(pts).close().extrude(depth)
    if outline_w:
        inner = wp.polyline(pts).close().offset2D(-outline_w).extrude(depth)
        solid = solid.cut(inner)
    # midrib and side veins
    def groove(x0, y0, x1, y1, w=0.6):
        X0, Y0 = cx + x0 * ca - y0 * sa, cy + x0 * sa + y0 * ca
        X1, Y1 = cx + x1 * ca - y1 * sa, cy + x1 * sa + y1 * ca
        L = math.hypot(X1 - X0, Y1 - Y0)
        g = (cq.Workplane("XY").workplane(offset=z0).center((X0 + X1) / 2, (Y0 + Y1) / 2)
             .rect(L, w).extrude(depth)
             .rotate(((X0 + X1) / 2, (Y0 + Y1) / 2, 0), ((X0 + X1) / 2, (Y0 + Y1) / 2, 1),
                     math.degrees(math.atan2(Y1 - Y0, X1 - X0))))
        return g
    veins = groove(length * 0.04, 0, length * 0.9, 0)
    for k in range(1, 6):
        t = 0.12 + k * 0.13
        reach = width * 0.36 * (1 - t * 0.5)
        fwd = length * 0.09
        for s in (-1, 1):
            veins = veins.union(groove(length * t, 0, length * t + fwd, s * reach, 0.5))
    if outline_w:
        return solid.union(veins)
    return solid  # full leaf pocket (veins would be lost in it)


def door_frame():
    """Hobbit-door stone surround engraved around the screen (front face)."""
    z0 = H - ENGRAVE
    R_OUT = W / 2 - 3.2                  # outer edge of the stonework
    Y_STEP = -26.0                       # doorstep line
    cuts = None

    def add(c):
        nonlocal cuts
        cuts = c if cuts is None else cuts.union(c)

    # outer arch groove: round top + straight sides down to the step
    arch = (cq.Sketch().push([(0, ARC_Y)]).circle(R_OUT).reset()
            .push([(0, (ARC_Y + Y_STEP) / 2)]).rect(2 * R_OUT, ARC_Y - Y_STEP).reset().clean())
    arch_in = (cq.Sketch().push([(0, ARC_Y)]).circle(R_OUT - 0.7).reset()
               .push([(0, (ARC_Y + Y_STEP + 0.7) / 2)]).rect(2 * (R_OUT - 0.7), ARC_Y - Y_STEP - 0.7).reset().clean())
    ring = (cq.Workplane("XY").workplane(offset=z0).placeSketch(arch).extrude(ENGRAVE + 1)
            .cut(cq.Workplane("XY").workplane(offset=z0).placeSketch(arch_in).extrude(ENGRAVE + 1)))
    add(ring)
    # doorstep
    add(box(0, Y_STEP - 1.6, z0, 2 * R_OUT, 0.7, ENGRAVE + 1))
    # stone joints radiating around the arch
    for deg in range(10, 180, 17):
        a = math.radians(deg)
        r0, r1 = R_OUT - 5.5, R_OUT
        mx, my = math.cos(a) * (r0 + r1) / 2, ARC_Y + math.sin(a) * (r0 + r1) / 2
        j = box(mx, my, z0, r1 - r0, 0.6, ENGRAVE + 1).rotate((mx, my, 0), (mx, my, 1), deg)
        add(j)
    # a little knob, as hobbit doors have one in the middle: here, below the screen
    knob = cyl(0, -23.3, z0, 3.2, ENGRAVE + 1).cut(cyl(0, -23.3, z0, 1.8, ENGRAVE + 1))
    add(knob)
    # keep the engraving clear of the screen recess
    return cuts.cut(box(0, 0, z0 - 1, GLASS_W + 1.6, GLASS_H + 1.6, ENGRAVE + 3, GLASS_R + 0.8))


def build():
    # ---- solid body, hollowed ----
    body = outline(0, 0, H)
    body = body.edges(">Z").fillet(3.0).edges("<Z").fillet(1.6)
    body = body.cut(outline(WALL, FLOOR, H - SKIN))

    # ---- front: the screen sits on top in a shallow recess; the board drops through ----
    body = body.cut(box(0, 0, H - GLASS_RECESS, GLASS_W + 0.4, GLASS_H + 0.4, GLASS_RECESS + 1, GLASS_R + 0.2 + CORNER_EXTRA))
    # hole sized to the metal frame under the glass (it's wider than the PCB), so the board drops right in
    body = body.cut(box(0, 0, H - SKIN - 1, FRAME_W + 0.6, FRAME_H + 0.6, SKIN + 2, FRAME_R + 0.3 + CORNER_EXTRA))

    # ---- choc switches: cut-outs, thinned to plate thickness from inside ----
    for (x, y) in [(-SW_LR_DX, SW_LR_Y), (SW_LR_DX, SW_LR_Y), (0, SW_AIR_Y)]:
        body = body.cut(box(x, y, H - SKIN - 1, CHOC_CUT, CHOC_CUT, SKIN + 2))
        body = body.cut(box(x, y, H - SKIN - 1, 15.6, 15.6, 1 + SKIN - CHOC_PLATE))

    # ---- side openings ----
    usb_z = GLASS_FRONT_Z - USB_DEPTH + USB_DZ
    usb = (cq.Workplane("YZ").workplane(offset=-W / 2 - 1).center(USB_Y, usb_z)
           .rect(12.6, 7.0).extrude(WALL + 3).edges("|X").fillet(3.0))
    body = body.cut(usb)

    btn_z = GLASS_FRONT_Z - SIDE_BTN_DEPTH
    for y in (BOOT_Y, RST_Y):  # pin holes: press with a paperclip
        body = body.cut(cq.Workplane("YZ").workplane(offset=W / 2 - WALL - 1).center(y, btn_z)
                        .circle(0.9).extrude(WALL + 2))
    # PWR: a long, thin flexing tab in the wall. It hangs from its top edge, has a raised
    # pad outside to press, and a nub inside that pushes the board's button.
    tab_w, slot, tab_t = 7.0, 0.7, 1.2
    z_bot = Z_SPLIT + 1.2                 # free edge stays above the split line
    z_top = H - SKIN - 1.4                # hinge just under the front skin
    tab_h = z_top - z_bot
    x_in = W / 2 - WALL - 0.5
    for s in (-1, 1):
        body = body.cut(box(x_in + 1.5, PWR_Y + s * (tab_w / 2 + slot / 2), z_bot, WALL + 2, slot, tab_h))
    body = body.cut(box(x_in + 1.5, PWR_Y, z_bot - slot, WALL + 2, tab_w + 2 * slot, slot))
    # thin the tab from inside so it flexes easily
    thin = WALL - tab_t
    body = body.cut(box(W / 2 - WALL + thin / 2 - 0.01, PWR_Y, z_bot - 0.01, thin + 0.02, tab_w, tab_h + 0.02))
    tab_inner = W / 2 - tab_t
    # Test fit: the first nub (tip at x=16.1) stopped 0.075" (1.9 mm) short of the button,
    # so the button face is at about x=14.2. Stop ~0.25 mm short of it.
    PWR_FACE_X = 16.115 - 1.9
    # Later fit: the 1.1 mm thin pin on the tip was removed, so the nub ends at the oval face.
    nub_end = PWR_FACE_X + 0.25 + 1.1
    pwr_z = btn_z + PWR_DZ
    # oval nub, taller than wide, so small height differences still hit the button
    body = body.union(cq.Workplane("YZ").workplane(offset=nub_end).center(PWR_Y, pwr_z)
                      .ellipse(1.4, 2.2).extrude(tab_inner - nub_end + 0.2))
    # raised pad on the outside, so the button is easy to find and press
    pad = (cq.Workplane("YZ").workplane(offset=W / 2 - 0.3).center(PWR_Y, pwr_z)
           .circle(2.75).extrude(1.7).faces(">X").edges().fillet(0.7))
    body = body.union(pad)

    # ---- screw bosses ----
    for (x, y) in SCREWS:
        body = body.union(cyl(x, y, FLOOR - 0.01, BOSS_D, H - SKIN - FLOOR + 0.02))
    for (x, y) in SCREWS:
        body = body.cut(cyl(x, y, Z_SPLIT, PILOT_D, H - SKIN - Z_SPLIT - 0.6))
        body = body.cut(cyl(x, y, -1, CLEAR_D, Z_SPLIT + 1))
        body = body.cut(cyl(x, y, -1, HEAD_D, HEAD_DEPTH + 1))

    # ---- battery bay: end stop rib in the tray ----
    body = body.union(box(0, BAT_Y0 + 0.75, FLOOR - 0.01, BAT_W + 2, 1.5, 4.0))

    # ---- decoration ----
    body = body.cut(door_frame())
    body = body.cut(leaf(0, -88.0, 20, 9, H - ENGRAVE, ENGRAVE + 1, angle=90, outline_w=0.7))  # front, below Air
    body = body.cut(leaf(0, -128.0, 74, 30, -1, ENGRAVE + 1, angle=90, outline_w=0.8))       # back of the handle

    # ---- split into top shell and tray, with an alignment lip ----
    big = 400
    top = body.intersect(box(0, -60, Z_SPLIT, big, big, H + 5))
    tray = body.intersect(box(0, -60, -5, big, big, Z_SPLIT + 5))
    lip = outline(WALL, Z_SPLIT - LIP, Z_SPLIT + 0.01).cut(outline(WALL + 1.0, Z_SPLIT - LIP - 1, Z_SPLIT + 1))
    # Sloped support ring above the lip, joining it to the inside of the wall, so the lip
    # isn't hanging free (and prints without overhang with the top shell face-down).
    LIP_SUPPORT = 1.2
    support = (outline(WALL, Z_SPLIT, Z_SPLIT + LIP_SUPPORT)
               .cut(taper(WALL + 1.0, Z_SPLIT, WALL - 0.01, Z_SPLIT + LIP_SUPPORT)))
    lip = lip.union(support)
    for (x, y) in SCREWS:
        lip = lip.cut(cyl(x, y, -5, BOSS_D + 0.8, 20))
    lip = lip.cut(box(W / 2 - WALL, PWR_Y, -5, 6, 10, 20))  # keep clear of the PWR tab
    lip = lip.cut(cq.Workplane("YZ").workplane(offset=-W / 2 - 1).center(USB_Y, usb_z)
                  .rect(13.4, 7.8).extrude(WALL + 4))
    top = top.union(lip)
    tray = tray.cut(outline(WALL - 0.15, Z_SPLIT - LIP - 0.2, Z_SPLIT + 1)
                    .cut(outline(WALL + 1.15, Z_SPLIT - LIP - 2, Z_SPLIT + 2)))
    return top, tray


if __name__ == "__main__":
    import os
    here = os.path.dirname(os.path.abspath(__file__))
    out = os.path.join(here, "out")
    os.makedirs(out, exist_ok=True)
    top, tray = build()
    asm = cq.Assembly()
    asm.add(top, name="top_shell", color=cq.Color(0.25, 0.42, 0.17))
    asm.add(tray, name="back_tray", color=cq.Color(0.42, 0.27, 0.14))
    asm.save(os.path.join(out, "air_mouse_case.step"))
    cq.exporters.export(top, os.path.join(out, "air_mouse_case_top.step"))
    cq.exporters.export(tray, os.path.join(out, "air_mouse_case_tray.step"))
    # STL for printing: top shell flipped face-down, tray as-is (back on the bed)
    cq.exporters.export(top.rotate((0, 0, 0), (0, 1, 0), 180), os.path.join(out, "air_mouse_case_top.stl"),
                        tolerance=0.02, angularTolerance=0.1)
    cq.exporters.export(tray, os.path.join(out, "air_mouse_case_tray.stl"), tolerance=0.02, angularTolerance=0.1)
    # Fit-test piece: just the head and the Left/Right switch row of the top shell
    test = top.intersect(box(0, 0, -5, 100, 2 * 48, 40)).rotate((0, 0, 0), (0, 1, 0), 180)
    cq.exporters.export(test, os.path.join(out, "fit_test_head.stl"), tolerance=0.02, angularTolerance=0.1)
    bb = top.union(tray).val().BoundingBox()
    print(f"size: {bb.xlen:.1f} x {bb.ylen:.1f} x {bb.zlen:.1f} mm")
    print("volume: top %.1f cm3, tray %.1f cm3" % (top.val().Volume() / 1000, tray.val().Volume() / 1000))
