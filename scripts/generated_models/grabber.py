"""Grabber arm / filtered grabber arm.

A low belt (the conveyer the grabber is built on in code) with a
vertical post at the back, a horizontal arm reaching over the belt,
and a two-finger claw. The filtered variant adds a funnel over the
belt and a green accent, so the two no longer read as the same belt
in different colours only.
"""

from common import (Model, box, cbox, cyl, move, rot_z, write_model)


def _grabber(name, accent, funnel):
    m = Model(name)
    # Belt: dark slab with side rails, running along z.
    m.add(box(-0.42, 0.02, -0.48, 0.42, 0.16, 0.48), "rubber")
    m.add(box(-0.48, 0.10, -0.48, -0.40, 0.24, 0.48), "metal_dark")
    m.add(box(0.40, 0.10, -0.48, 0.48, 0.24, 0.48), "metal_dark")
    for z in (-0.36, -0.12, 0.12, 0.36):
        m.add(cyl((-0.40, 0.09, z), (0.40, 0.09, z), 0.035, 0.035, 8),
              "steel")
    m.add(box(-0.30, 0.16, -0.42, 0.30, 0.18, 0.42), "grey_dark")
    # Post at the back (-z), arm reaching forward over the belt.
    m.add(cbox(0, 0.16, -0.38, 0.16, 0.72, 0.16), "metal_dark")
    m.add(box(-0.09, 0.80, -0.38, 0.09, 0.92, 0.30), accent)
    m.add(box(-0.07, 0.78, -0.38, 0.07, 0.88, 0.28), "metal_dark")
    # Claw: two angled fingers + gripper pads, hanging at the arm tip.
    for side in (-1, 1):
        finger = box(-0.05, 0.55, 0.22, 0.05, 0.80, 0.30)
        finger = rot_z(finger, -14 * side, about=(0, 0.80, 0.26))
        finger = move(finger, (side * 0.10, 0, 0))
        m.add(finger, "steel")
        m.add(box(side * 0.10 - 0.05, 0.48, 0.20, side * 0.10 + 0.05, 0.56,
                  0.30), "rubber")
    m.add(cyl((0, 0.80, 0.26), (0, 0.62, 0.26), 0.04, 0.04, 8), "steel")
    if funnel:
        # Filter funnel straddling the belt, wider than the claw.
        m.add(cyl((0, 0.62, -0.02), (0, 0.30, -0.02), 0.30, 0.14, 10),
              "green_dark")
        m.add(cyl((0, 0.62, -0.02), (0, 0.68, -0.02), 0.30, 0.30, 10),
              "green")
    m.add(box(-0.48, 0.0, -0.48, 0.48, 0.04, 0.48), "metal_dark")
    return m


def build():
    return (write_model(_grabber("grabber_arm", "red", False)) +
            write_model(_grabber("filtered_grabber_arm", "green", True)))


if __name__ == "__main__":
    from common import run
    run(build)
