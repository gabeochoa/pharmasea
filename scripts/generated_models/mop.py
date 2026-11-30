"""Mop (item): a wooden handle with a yarn head.

Replaces the Kenney floor lamp. Drawn upright like every other
held item; the head is a block with hanging strands so it reads as
a mop from the side and from above.
"""

from common import (Model, box, cbox, cyl, write_model)


def build_model():
    m = Model("mop")
    # Handle.
    m.add(cyl((0, 0.20, 0), (0, 0.95, 0), 0.028, 0.028, 8), "wood")
    m.add(cyl((0, 0.90, 0), (0, 0.95, 0), 0.04, 0.04, 8), "wood_dark")
    # Head block the handle passes through.
    m.add(cbox(0, 0.14, 0, 0.30, 0.10, 0.14), "cloth_cream")
    # Hanging strands.
    for i, x in enumerate((-0.12, -0.06, 0.0, 0.06, 0.12)):
        h = 0.13 if i % 2 == 0 else 0.10
        m.add(box(x - 0.025, 0.01, -0.05, x + 0.025, 0.01 + h, 0.05),
              "straw" if i % 2 else "cloth_cream")
    # A damp patch at the very bottom.
    m.add(box(-0.10, 0.0, -0.04, 0.10, 0.02, 0.04), "grey_dark")
    return m


def _make_mop_buddy() -> Model:
    """Roomba-style smooth low-poly floor-mopping disc robot."""
    m = Model("mop_buddy")
    # Blue microfiber mop cloth pad tucked under the rear base
    m.add(cyl((0, 0.0, -0.05), (0, 0.035, -0.05), 0.34, 0.34, 8), "cyan")
    # Dark rubber wrap-around bumper ring
    m.add(cyl((0, 0.035, 0), (0, 0.14, 0), 0.38, 0.38, 8), "charcoal")
    # Matte cream/silver top shell disc
    m.add(cyl((0, 0.14, 0), (0, 0.19, 0), 0.36, 0.32, 8), "white")
    # Center glowing cyan status ring & power button
    m.add(cyl((0, 0.19, 0), (0, 0.215, 0), 0.12, 0.11, 8), "screen_glow")
    m.add(cyl((0, 0.215, 0), (0, 0.23, 0), 0.06, 0.06, 8), "charcoal")
    # Front bumper sensor bar (+z)
    m.add(cbox(0, 0.08, 0.36, 0.22, 0.05, 0.06), "black")
    m.add(cbox(-0.06, 0.095, 0.39, 0.04, 0.03, 0.02), "neon_blue")
    m.add(cbox(0.06, 0.095, 0.39, 0.04, 0.03, 0.02), "neon_blue")
    return m


def build():
    return write_model(build_model()) + write_model(_make_mop_buddy())


if __name__ == "__main__":
    from common import run
    run(build)
