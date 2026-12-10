"""Pub wooden glassware cupboards (replaces kennynl box.obj / boxOpen.obj).

- cupboard: closed warm-oak bar cabinet with double brass-knobbed doors
  and a clean stack of pub glasses on the counter top.
- open_cupboard: same cabinet with the front doors swung open, revealing
  an interior glass shelf.
"""

from common import Model, box, cbox, cyl, rot_y, write_model


def _make_cupboard(is_open: bool) -> Model:
    m = Model("open_cupboard" if is_open else "cupboard")

    # Full-tile pub cabinet carcass (0.92 x 0.88 x 0.88)
    # Kick plinth at base
    m.add(cbox(0.0, 0.0, 0.0, 0.86, 0.08, 0.82), "wood_dark")
    # Main cabinet shell: back, left, right, bottom, middle shelf
    m.add(box(-0.44, 0.08, -0.42, 0.44, 0.82, -0.34), "wood_dark")  # back
    m.add(box(-0.44, 0.08, -0.34, -0.36, 0.82, 0.40), "wood_dark")  # left
    m.add(box(0.36, 0.08, -0.34, 0.44, 0.82, 0.40), "wood_dark")    # right
    m.add(box(-0.36, 0.08, -0.34, 0.36, 0.16, 0.40), "wood")        # bottom
    m.add(box(-0.36, 0.44, -0.34, 0.36, 0.50, 0.34), "wood")        # mid shelf

    # Thick overhanging oak countertop
    m.add(cbox(0.0, 0.82, 0.0, 0.94, 0.08, 0.92), "plank")
    # Subtle brass trim lip along top front edge
    m.add(box(-0.47, 0.82, 0.44, 0.47, 0.86, 0.47), "brass")

    # Interior glasses on middle shelf (visible when open)
    if is_open:
        for gx in (-0.20, 0.0, 0.20):
            m.add(cyl((gx, 0.50, -0.04), (gx, 0.72, -0.04), 0.065, 0.08, 8),
                  "glass")
            m.add(cyl((gx, 0.16, -0.04), (gx, 0.36, -0.04), 0.065, 0.08, 8),
                  "glass")

    # Double front doors (+z)
    if not is_open:
        # Left & right closed panel doors
        m.add(box(-0.38, 0.14, 0.38, -0.02, 0.78, 0.44), "wood")
        m.add(box(0.02, 0.14, 0.38, 0.38, 0.78, 0.44), "wood")
        # Brass door knobs
        m.add(cbox(-0.08, 0.46, 0.46, 0.05, 0.09, 0.05), "brass")
        m.add(cbox(0.08, 0.46, 0.46, 0.05, 0.09, 0.05), "brass")
    else:
        # Left door swung open outward (-65 deg about left hinge)
        ldoor = box(-0.38, 0.14, 0.38, -0.02, 0.78, 0.43)
        lknob = cbox(-0.08, 0.46, 0.45, 0.05, 0.09, 0.05)
        m.add(rot_y(ldoor, -65, about=(-0.38, 0.0, 0.40)), "wood")
        m.add(rot_y(lknob, -65, about=(-0.38, 0.0, 0.40)), "brass")
        # Right door swung open outward (+65 deg about right hinge)
        rdoor = box(0.02, 0.14, 0.38, 0.38, 0.78, 0.43)
        rknob = cbox(0.08, 0.46, 0.45, 0.05, 0.09, 0.05)
        m.add(rot_y(rdoor, 65, about=(0.38, 0.0, 0.40)), "wood")
        m.add(rot_y(rknob, 65, about=(0.38, 0.0, 0.40)), "brass")

    # Subtle rubber bar mat on top counter (the game renders the live cup on top)
    m.add(cbox(0.0, 0.90, -0.02, 0.70, 0.02, 0.64), "rubber")

    return m


def _make_alcohol_cabinet() -> Model:
    """Pub wooden alcohol cabinet matching single_alcohol (oak + brass bottle rail)."""
    m = Model("alcohol_cabinet")
    # Matching dark-oak plinth + full cabinet body (0.94 x 0.90 x 0.92)
    m.add(cbox(0.0, 0.0, 0.0, 0.88, 0.08, 0.84), "wood_dark")
    m.add(cbox(0.0, 0.08, 0.0, 0.86, 0.72, 0.82), "wood_dark")
    # Double front cabinet doors with brass knobs
    m.add(box(-0.37, 0.14, 0.39, -0.02, 0.74, 0.44), "wood")
    m.add(box(0.02, 0.14, 0.39, 0.37, 0.74, 0.44), "wood")
    m.add(cbox(-0.08, 0.44, 0.46, 0.05, 0.09, 0.05), "brass")
    m.add(cbox(0.08, 0.44, 0.46, 0.05, 0.09, 0.05), "brass")
    # Overhanging plank countertop
    m.add(cbox(0.0, 0.80, 0.0, 0.94, 0.08, 0.92), "plank")
    # Recessed brass bottle-tray wells (matching single_alcohol's coaster top)
    m.add(cyl((-0.20, 0.88, 0.0), (-0.20, 0.90, 0.0), 0.17, 0.17, 8), "brass")
    m.add(cyl((0.20, 0.88, 0.0), (0.20, 0.90, 0.0), 0.17, 0.17, 8), "brass")
    # Signature 3-sided brass gallery rail around top (matching single_alcohol)
    for px, pz in [(-0.42, -0.40), (0.42, -0.40), (-0.42, 0.38), (0.42, 0.38)]:
        m.add(cbox(px, 0.88, pz, 0.04, 0.16, 0.04), "brass")
    m.add(box(-0.44, 1.01, -0.42, 0.44, 1.05, -0.38), "brass")  # back rail
    m.add(box(-0.44, 1.01, -0.40, -0.40, 1.05, 0.40), "brass")  # left rail
    m.add(box(0.40, 1.01, -0.40, 0.44, 1.05, 0.40), "brass")    # right rail
    return m


def _make_pnumatic_pipe() -> Model:
    """Clear glass pneumatic tube with brass top & bottom flange collars."""
    m = Model("pnumatic_pipe")
    # Bottom & top brass flange rings
    m.add(cyl((0, 0.0, 0), (0, 0.12, 0), 0.42, 0.40, 8), "brass")
    m.add(cyl((0, 0.88, 0), (0, 1.00, 0), 0.40, 0.42, 8), "brass")
    # Smooth clear glass tube cylinder (rendered translucent in-game)
    m.add(cyl((0, 0.12, 0), (0, 0.88, 0), 0.34, 0.34, 8, caps=False), "glass")
    return m


def _make_fast_forward() -> Model:
    """Wide, chunky low-poly pub hourglass filling the 1x1 tile width."""
    m = Model("fast_forward")
    # Wide dark-oak base & top plates
    m.add(cyl((0, 0.0, 0), (0, 0.09, 0), 0.44, 0.42, 8), "wood_dark")
    m.add(cyl((0, 0.91, 0), (0, 1.00, 0), 0.42, 0.44, 8), "wood_dark")
    # 4 brass corner frame rods
    for px, pz in [(-0.34, -0.34), (0.34, -0.34), (-0.34, 0.34), (0.34, 0.34)]:
        m.add(cyl((px, 0.09, pz), (px, 0.91, pz), 0.032, 0.032, 6), "brass")
    # Wide upper & lower glass cones meeting at a narrow center waist
    m.add(cyl((0, 0.09, 0), (0, 0.50, 0), 0.36, 0.06, 8), "glass")
    m.add(cyl((0, 0.50, 0), (0, 0.91, 0), 0.06, 0.36, 8), "glass")
    # Golden sand mound in bottom cone + sand remaining in top cone
    m.add(cyl((0, 0.10, 0), (0, 0.34, 0), 0.31, 0.07, 8), "gold")
    m.add(cyl((0, 0.54, 0), (0, 0.72, 0), 0.07, 0.22, 8), "gold")
    # Brass center waist collar
    m.add(cyl((0, 0.47, 0), (0, 0.53, 0), 0.095, 0.095, 8), "brass")
    return m


def _make_hand_truck() -> Model:
    """Classic vertical red steel package hand-truck / dolly with toe-plate & wheels."""
    m = Model("hand_truck")
    # Flat steel bottom toe-plate extending forward (+z)
    m.add(box(-0.34, 0.04, -0.04, 0.34, 0.08, 0.44), "steel")
    # Two vertical red tubular side rails at rear (-z)
    for x in (-0.28, 0.28):
        m.add(cyl((x, 0.06, -0.08), (x, 1.02, -0.18), 0.036, 0.036, 6), "red")
        # Curved top push handles extending slightly back (-z)
        m.add(cyl((x, 1.02, -0.18), (x, 1.06, -0.34), 0.036, 0.036, 6), "black")
    # Top crossbar + 3 horizontal support slats
    for y, z in [(0.26, -0.10), (0.50, -0.125), (0.74, -0.15), (0.98, -0.175)]:
        m.add(cyl((-0.28, y, z), (0.28, y, z), 0.026, 0.026, 6), "red")
    # Rear axle + two chunky black rubber wheels with steel hubs
    m.add(cyl((-0.38, 0.14, -0.22), (0.38, 0.14, -0.22), 0.028, 0.028, 6),
          "metal_dark")
    for wx in (-0.36, 0.36):
        m.add(cyl((wx - 0.045, 0.14, -0.22), (wx + 0.045, 0.14, -0.22),
                  0.14, 0.14, 8), "rubber")
        m.add(cyl((wx - 0.052, 0.14, -0.22), (wx + 0.052, 0.14, -0.22),
                  0.06, 0.06, 8), "steel")
    return m


def build():
    return (
        write_model(_make_cupboard(False)) +
        write_model(_make_cupboard(True)) +
        write_model(_make_alcohol_cabinet()) +
        write_model(_make_pnumatic_pipe()) +
        write_model(_make_fast_forward()) +
        write_model(_make_hand_truck())
    )
