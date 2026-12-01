"""Draft tap: wooden pub counter plinth with brass beer tap tower.

Replaces Kenney's barrel.obj. Counter base, stainless drip tray,
twin-tap brass T-tower with black tap handles.
"""

from common import (Model, box, cbox, cyl, write_model)


def build_model():
    m = Model("draft_tap")
    # Counter cabinet base.
    m.add(cbox(0, 0.0, 0, 0.86, 0.56, 0.78), "wood_dark")
    # Wood bar countertop overhanging slightly.
    m.add(cbox(0, 0.56, 0, 0.92, 0.08, 0.84), "wood")
    # Stainless steel drip tray on front half of counter.
    m.add(cbox(0, 0.64, 0.16, 0.56, 0.03, 0.24), "chrome")
    m.add(cbox(0, 0.66, 0.16, 0.50, 0.015, 0.18), "grey_dark")
    # Central brass tower column.
    m.add(cyl((0, 0.64, -0.10), (0, 1.04, -0.10), 0.08, 0.075, 10), "brass")
    # Horizontal T-bar head.
    m.add(cyl((-0.24, 1.02, -0.10), (0.24, 1.02, -0.10), 0.055, 0.055, 10),
          "brass")
    # Two faucets + angled tap handles.
    for x in (-0.14, 0.14):
        # Faucet snout pointing forward (+z) and down.
        m.add(cyl((x, 1.00, -0.06), (x, 1.00, 0.08), 0.025, 0.022, 8), "gold")
        m.add(cyl((x, 1.00, 0.08), (x, 0.91, 0.08), 0.02, 0.015, 8), "gold")
        # Tap handle lever rising up.
        m.add(cyl((x, 1.02, 0.02), (x, 1.24, 0.06), 0.016, 0.030, 8), "black")
        m.add(cyl((x, 1.22, 0.06), (x, 1.26, 0.068), 0.032, 0.028, 8), "amber")
    return m


def build():
    return write_model(build_model())


if __name__ == "__main__":
    from common import run
    run(build)
