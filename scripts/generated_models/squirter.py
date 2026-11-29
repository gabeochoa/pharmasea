"""Squirter: a squat pressure tank with a nozzle arm.

Replaces the Kenney coffee machine. A steel tank on a base cabinet,
a brass nozzle pointing at the front (+z) where drinks sit, a
pressure gauge on the front face, and a red valve wheel on top.
"""

from common import (Model, box, cbox, cyl, write_model)


def build_model():
    m = Model("squirter")
    # Base cabinet and tank.
    m.add(cbox(0, 0.0, 0, 0.62, 0.30, 0.55), "metal_dark")
    m.add(cbox(0, 0.28, -0.05, 0.52, 0.42, 0.42), "steel")
    m.add(cyl((0, 0.70, -0.05), (0, 0.86, -0.05), 0.24, 0.24, 12), "steel")
    m.add(cyl((0, 0.84, -0.05), (0, 0.90, -0.05), 0.10, 0.16, 12), "red")
    # Valve wheel on top of the tank.
    m.add(cyl((0, 0.90, -0.05), (0, 0.96, -0.05), 0.03, 0.03, 8), "iron")
    m.add(box(-0.14, 0.94, -0.11, 0.14, 0.97, 0.01), "red")
    # Gauge: a disc on the front face.
    m.add(cyl((0, 0.52, 0.17), (0, 0.52, 0.24), 0.09, 0.09, 12), "cream")
    m.add(cyl((0, 0.52, 0.21), (0, 0.52, 0.25), 0.05, 0.05, 12), "red_dark")
    # Nozzle arm: out the front, then down, with a brass tip.
    m.add(cyl((0, 0.66, 0.16), (0, 0.66, 0.42), 0.05, 0.05, 8), "brass")
    m.add(cyl((0, 0.66, 0.42), (0, 0.48, 0.42), 0.04, 0.03, 8), "brass")
    m.add(cyl((0, 0.48, 0.42), (0, 0.42, 0.42), 0.05, 0.05, 8), "metal_dark")
    # Drip tray under the nozzle.
    m.add(box(-0.14, 0.30, 0.28, 0.14, 0.34, 0.50), "grey_dark")
    # Side vents.
    for y in (0.08, 0.14, 0.20):
        m.add(box(-0.32, y, -0.20, -0.31, y + 0.03, 0.20), "black")
        m.add(box(0.31, y, -0.20, 0.32, y + 0.03, 0.20), "black")
    return m


def build():
    return write_model(build_model())


if __name__ == "__main__":
    from common import run
    run(build)
