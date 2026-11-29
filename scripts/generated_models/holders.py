"""Bottle holders that previously had no model (coloured boxes):

- champagne_holder: silver ice bucket on a wooden tripod/pedestal stand.
- single_alcohol: compact wooden bar pedestal with a brass bottle rail.
"""

from common import (Model, box, cbox, cyl, write_model)


def _champagne_holder():
    m = Model("champagne_holder")
    # Weighted circular pedestal base and stem.
    m.add(cyl((0, 0.0, 0), (0, 0.06, 0), 0.28, 0.24, 12), "wood_dark")
    m.add(cyl((0, 0.06, 0), (0, 0.50, 0), 0.06, 0.05, 10), "brass")
    # Collar plate supporting the bucket.
    m.add(cyl((0, 0.48, 0), (0, 0.53, 0), 0.18, 0.22, 12), "steel")
    # Tapered silver ice bucket.
    m.add(cyl((0, 0.53, 0), (0, 0.88, 0), 0.19, 0.27, 12), "chrome")
    # Rolled rim + side ring handles.
    m.add(cyl((0, 0.85, 0), (0, 0.90, 0), 0.27, 0.29, 12), "steel")
    for side in (-1, 1):
        m.add(cbox(side * 0.29, 0.72, 0, 0.06, 0.08, 0.10), "gold")
    # Crushed ice bed visible on top.
    m.add(cyl((0, 0.84, 0), (0, 0.88, 0), 0.24, 0.24, 10), "white")
    for cx, cz in ((-0.08, 0.06), (0.09, -0.05), (0.02, 0.10), (-0.07, -0.08)):
        m.add(cbox(cx, 0.86, cz, 0.08, 0.06, 0.08), "glass")
    return m


def _single_alcohol():
    m = Model("single_alcohol")
    # Compact wooden bottle display cabinet / pedestal (fits 1x1 tile,
    # low enough that the KayKit bottle on top stands out clearly).
    m.add(cbox(0, 0.0, 0, 0.72, 0.08, 0.72), "wood_dark")
    m.add(cbox(0, 0.08, 0, 0.64, 0.46, 0.64), "wood")
    m.add(cbox(0, 0.54, 0, 0.76, 0.07, 0.76), "wood_dark")
    # Recessed brass bottle coaster pad in the centre.
    m.add(cyl((0, 0.61, 0), (0, 0.635, 0), 0.24, 0.24, 12), "brass")
    # Low brass corner posts and rail around the back/sides.
    for sx in (-0.31, 0.31):
        for sz in (-0.31, 0.31):
            m.add(cyl((sx, 0.61, sz), (sx, 0.73, sz), 0.02, 0.02, 6), "gold")
    m.add(box(-0.32, 0.70, -0.32, 0.32, 0.73, -0.29), "gold")
    m.add(box(-0.32, 0.70, -0.31, -0.29, 0.73, 0.31), "gold")
    m.add(box(0.29, 0.70, -0.31, 0.32, 0.73, 0.31), "gold")
    return m


def build():
    return write_model(_champagne_holder()) + write_model(_single_alcohol())


if __name__ == "__main__":
    from common import run
    run(build)
