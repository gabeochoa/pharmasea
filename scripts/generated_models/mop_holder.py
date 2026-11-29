"""Mop holder: a janitor mop bucket with wringer on casters.

Replaces Kenney's lampSquareCeiling.obj. Fits in 1x1 tile, open top
with water surface and a yellow side wringer with handle.
"""

from common import (Model, box, cbox, cyl, write_model)


def build_model():
    m = Model("mop_holder")
    # Four caster wheels at corners.
    for sx in (-0.26, 0.26):
        for sz in (-0.22, 0.22):
            m.add(cyl((sx, 0.05, sz - 0.04), (sx, 0.05, sz + 0.04),
                      0.05, 0.05, 8), "black")
    # Bucket base and tapered body.
    m.add(cbox(0, 0.08, 0, 0.62, 0.06, 0.54), "grey_dark")
    # Outer walls (hollow look via recessed water surface).
    m.add(box(-0.32, 0.14, -0.26, 0.32, 0.54, -0.20), "yellow")
    m.add(box(-0.32, 0.14, 0.20, 0.32, 0.54, 0.26), "yellow")
    m.add(box(-0.32, 0.14, -0.20, -0.26, 0.54, 0.20), "yellow")
    m.add(box(0.26, 0.14, -0.20, 0.32, 0.54, 0.20), "yellow")
    # Water inside bucket.
    m.add(box(-0.26, 0.14, -0.20, 0.26, 0.42, 0.20), "glass")
    # Wringer box mounted on the back rim (-z).
    m.add(cbox(0, 0.48, -0.18, 0.46, 0.22, 0.20), "orange")
    # Wringer lever arm.
    m.add(cyl((0.23, 0.58, -0.18), (0.36, 0.80, -0.18), 0.025, 0.025, 8),
          "steel")
    m.add(cyl((0.36, 0.80, -0.18), (0.38, 0.84, -0.18), 0.04, 0.04, 8),
          "black")
    # Wire bail handle resting along front edge.
    m.add(box(-0.34, 0.52, -0.02, 0.34, 0.55, 0.02), "steel")
    return m


def build():
    return write_model(build_model())


if __name__ == "__main__":
    from common import run
    run(build)
