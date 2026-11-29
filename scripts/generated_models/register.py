"""Register: pub counter with an old-school cash register on top.

Replaces the bare Dungeon bar_straight_A stand-in. Wooden counter
base, brass/charcoal cash register with cash drawer, slanted key
pad, and raised price-display flag.
"""

from common import (Model, box, cbox, write_model)


def build_model():
    m = Model("register")
    # Wooden counter plinth.
    m.add(cbox(0, 0.0, 0, 0.88, 0.56, 0.78), "wood_dark")
    m.add(cbox(0, 0.56, 0, 0.94, 0.07, 0.84), "wood")
    # Cash drawer at bottom of register.
    m.add(cbox(0, 0.63, 0.02, 0.54, 0.12, 0.46), "charcoal")
    m.add(box(-0.08, 0.66, 0.25, 0.08, 0.71, 0.28), "brass")
    # Register body rising behind the keypad.
    m.add(cbox(0, 0.75, -0.06, 0.48, 0.24, 0.28), "brass")
    # Slanted keypad ramp (stepped rows of keys).
    for row, (y, z) in enumerate([(0.76, 0.18), (0.81, 0.13), (0.86, 0.08)]):
        m.add(box(-0.20, y, z - 0.03, 0.20, y + 0.04, z + 0.03), "metal_dark")
        for kx in (-0.14, -0.05, 0.05, 0.14):
            m.add(box(kx - 0.025, y + 0.03, z - 0.02,
                      kx + 0.025, y + 0.055, z + 0.02),
                  "ivory" if row < 2 else "green")
    # Raised display housing with glowing price readout.
    m.add(cbox(0, 0.99, -0.08, 0.34, 0.15, 0.12), "charcoal")
    m.add(box(-0.13, 1.02, -0.02, 0.13, 1.11, -0.01), "screen_glow")
    m.add(box(-0.13, 1.02, -0.15, 0.13, 1.11, -0.14), "screen_glow")
    # Receipt roll sticking out the side.
    m.add(box(0.20, 0.96, -0.08, 0.28, 1.08, -0.02), "paper")
    return m


def build():
    return write_model(build_model())


if __name__ == "__main__":
    from common import run
    run(build)
