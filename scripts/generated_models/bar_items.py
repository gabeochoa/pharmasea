"""Held bar items that were joke placeholders or duplicates:

- soda_spout: bar soda sprayer gun (replaces banana.obj)
- champagne / champagne_open: foil-necked bottle, closed and popped
  (replaces mussel.obj / musselOpen.obj)
- beer_pitcher: glass pitcher of amber beer with foam head (replaces
  shared sodaBottle.obj)
- drink: clean empty pub glass (replaces eggCup.obj)
"""

from common import (Model, blob, box, cbox, cyl, write_model)


def _soda_spout():
    m = Model("soda_spout")
    # Black ergonomic pistol-grip handle.
    m.add(cyl((0, 0.0, -0.06), (0, 0.34, -0.02), 0.055, 0.05, 8), "black")
    # Hose collar at bottom of handle.
    m.add(cyl((0, 0.0, -0.06), (0, 0.06, -0.06), 0.065, 0.065, 8), "chrome")
    # Head housing extending forward (+z).
    m.add(box(-0.075, 0.30, -0.08, 0.075, 0.42, 0.20), "steel")
    # Coloured soda selection buttons on top of the head.
    for i, (bx, bz, col) in enumerate([
        (-0.035, 0.02, "red"), (0.035, 0.02, "blue"),
        (-0.035, 0.10, "yellow"), (0.035, 0.10, "green"),
    ]):
        m.add(cbox(bx, 0.42, bz, 0.045, 0.03, 0.045), col)
    # Downward sprayer nozzle tip at front (+z).
    m.add(cyl((0, 0.30, 0.16), (0, 0.20, 0.16), 0.04, 0.028, 8), "chrome")
    return m


def _soda_hose():
    """Flexible braided bar soda-gun hose segment (oriented along +z)."""
    m = Model("soda_hose")
    # Dark braided rubber core cylinder lying horizontally along Z.
    m.add(cyl((0, 0.08, -0.22), (0, 0.08, 0.22), 0.068, 0.068, 10), "black")
    # Rounded end joints so corners/turns connect seamlessly without gaps.
    m.add(blob((0, 0.08, -0.22), (0.072, 0.072, 0.072), jitter=0.0), "black")
    m.add(blob((0, 0.08, 0.22), (0.072, 0.072, 0.072), jitter=0.0), "black")
    # Ribbed stainless-steel flex-sheath rings along the hose.
    for z in (-0.15, -0.05, 0.05, 0.15):
        m.add(cyl((0, 0.08, z - 0.022), (0, 0.08, z + 0.022),
                  0.078, 0.078, 10), "steel")
    return m


def _champagne(opened):
    m = Model("champagne_open" if opened else "champagne")
    # Dark green champagne bottle body + shoulder + neck.
    m.add(cyl((0, 0.0, 0), (0, 0.34, 0), 0.11, 0.11, 10), "green_dark")
    m.add(cyl((0, 0.34, 0), (0, 0.48, 0), 0.11, 0.045, 10), "green_dark")
    m.add(cyl((0, 0.48, 0), (0, 0.62, 0), 0.045, 0.042, 10), "green_dark")
    # Cream + gold label band on body.
    m.add(cyl((0, 0.12, 0), (0, 0.28, 0), 0.115, 0.115, 10), "cream")
    m.add(cyl((0, 0.26, 0), (0, 0.29, 0), 0.117, 0.117, 10), "gold")
    if not opened:
        # Gold foil wrapper + domed cork cap.
        m.add(cyl((0, 0.50, 0), (0, 0.64, 0), 0.048, 0.050, 10), "gold")
        m.add(cyl((0, 0.64, 0), (0, 0.68, 0), 0.052, 0.040, 10), "gold")
    else:
        # Torn foil collar + foam crest bursting out of the open neck.
        m.add(cyl((0, 0.50, 0), (0, 0.56, 0), 0.049, 0.049, 10), "gold")
        m.add(cyl((0, 0.61, 0), (0, 0.65, 0), 0.048, 0.048, 10), "green_dark")
        m.add(blob((0, 0.72, 0), (0.09, 0.08, 0.09),
                   seed=41, subdiv=1, jitter=0.16), "white")
        m.add(blob((0.05, 0.80, 0.03), (0.06, 0.05, 0.06),
                   seed=43, subdiv=1, jitter=0.16), "cream")
    return m


def _beer_pitcher():
    m = Model("beer_pitcher")
    # Heavy glass base.
    m.add(cyl((0, 0.0, 0), (0, 0.06, 0), 0.16, 0.17, 12), "glass")
    # Amber beer body inside pitcher.
    m.add(cyl((0, 0.06, 0), (0, 0.44, 0), 0.17, 0.19, 12), "amber")
    # Thick white foam head at top.
    m.add(cyl((0, 0.44, 0), (0, 0.53, 0), 0.19, 0.20, 12), "white")
    m.add(cyl((0, 0.52, 0), (0, 0.55, 0), 0.20, 0.19, 12), "cream")
    # Pouring spout lip on front (+z).
    m.add(box(-0.05, 0.46, 0.17, 0.05, 0.56, 0.24), "glass")
    # Sturdy D-shaped handle on back (-z).
    m.add(box(-0.035, 0.42, -0.30, 0.035, 0.47, -0.17), "glass")
    m.add(box(-0.035, 0.12, -0.30, 0.035, 0.17, -0.16), "glass")
    m.add(box(-0.035, 0.12, -0.31, 0.035, 0.47, -0.25), "glass")
    return m


def _empty_drink():
    m = Model("drink")
    # Clean tapered pub pint glass (empty, light blue-white glass).
    m.add(cyl((0, 0.0, 0), (0, 0.06, 0), 0.10, 0.105, 10), "glass_dark")
    m.add(cyl((0, 0.06, 0), (0, 0.36, 0), 0.105, 0.135, 10), "glass")
    m.add(cyl((0, 0.34, 0), (0, 0.37, 0), 0.136, 0.136, 10), "white")
    return m


def build():
    return (
        write_model(_soda_spout()) +
        write_model(_soda_hose()) +
        write_model(_champagne(False)) +
        write_model(_champagne(True)) +
        write_model(_beer_pitcher()) +
        write_model(_empty_drink())
    )


if __name__ == "__main__":
    from common import run
    run(build)
