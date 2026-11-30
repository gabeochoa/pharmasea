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

    # Glassware drying mat + 2x2 neat pub glasses on top counter
    m.add(cbox(0.0, 0.90, -0.02, 0.70, 0.02, 0.64), "rubber")
    for gx, gz in [(-0.18, -0.15), (0.18, -0.15), (-0.18, 0.15), (0.18, 0.15)]:
        m.add(cyl((gx, 0.92, gz), (gx, 1.14, gz), 0.08, 0.105, 8), "glass")

    return m


def build():
    return write_model(_make_cupboard(False)) + write_model(_make_cupboard(True))
