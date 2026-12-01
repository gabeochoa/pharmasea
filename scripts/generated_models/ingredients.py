"""Distinct smooth low-poly juice carafes, mixers, and spirit bottles.

Replaces cut fruit halves for juices, mustard bottle for simple_syrup,
and identical grey untextured KayKit bottles for all spirits.
"""

from common import Model, blob, cbox, cyl, write_model


def _juice_carafe(name, body_col, neck_col, garnish_col=None):
    m = Model(name)
    m.add(cyl((0, 0.0, 0), (0, 0.24, 0), 0.13, 0.12, 8), body_col)
    m.add(cyl((0, 0.24, 0), (0, 0.34, 0), 0.12, 0.075, 8), neck_col)
    m.add(cyl((0, 0.34, 0), (0, 0.40, 0), 0.075, 0.09, 8), "glass")
    if garnish_col:
        m.add(cbox(0.08, 0.34, 0.0, 0.065, 0.065, 0.035), garnish_col)
    return m


def _coconut_cream():
    m = Model("coconut_cream")
    # Squat cream tin/jar with warm coconut-brown label band & white lid.
    m.add(cyl((0, 0.0, 0), (0, 0.30, 0), 0.145, 0.145, 8), "cream")
    m.add(cyl((0, 0.08, 0), (0, 0.21, 0), 0.15, 0.15, 8), "wood")
    m.add(cyl((0, 0.30, 0), (0, 0.35, 0), 0.152, 0.152, 8), "white")
    return m


def _simple_syrup():
    m = Model("simple_syrup")
    # Clear swing-top syrup bottle with glossy white cap & brass wire collar.
    m.add(cyl((0, 0.0, 0), (0, 0.28, 0), 0.12, 0.12, 8), "glass")
    m.add(cyl((0, 0.09, 0), (0, 0.22, 0), 0.124, 0.124, 8), "cream")
    m.add(cyl((0, 0.28, 0), (0, 0.39, 0), 0.12, 0.055, 8), "glass")
    m.add(cyl((0, 0.39, 0), (0, 0.47, 0), 0.055, 0.055, 8), "glass")
    m.add(cyl((0, 0.44, 0), (0, 0.46, 0), 0.065, 0.065, 8), "brass")
    m.add(cyl((0, 0.47, 0), (0, 0.52, 0), 0.062, 0.052, 8), "white")
    return m


def _spirit_bottle(name, body_col, label_col, cap_col,
                   r=0.12, body_h=0.30, neck_h=0.18, square=False):
    m = Model(name)
    if square:
        m.add(cbox(0, 0.0, 0, r * 1.9, body_h, r * 1.9), body_col)
        m.add(cbox(0, body_h * 0.26, 0, r * 1.96, body_h * 0.46, r * 1.96),
              label_col)
        m.add(cyl((0, body_h, 0), (0, body_h + 0.08, 0), r * 0.9, 0.05, 8),
              body_col)
    else:
        m.add(cyl((0, 0.0, 0), (0, body_h, 0), r, r, 8), body_col)
        m.add(cyl((0, body_h * 0.26, 0), (0, body_h * 0.72, 0),
                  r + 0.005, r + 0.005, 8), label_col)
        m.add(cyl((0, body_h, 0), (0, body_h + 0.09, 0), r, 0.048, 8), body_col)
    neck_top = body_h + 0.08 + neck_h
    m.add(cyl((0, body_h + 0.08, 0), (0, neck_top, 0), 0.048, 0.048, 8),
          body_col)
    m.add(cyl((0, neck_top, 0), (0, neck_top + 0.065, 0), 0.056, 0.052, 8),
          cap_col)
    return m


def _cranberries():
    """Cluster of plump stemless ruby-red cranberries in a low wooden dish."""
    m = Model("cranberries")
    # Low rustic wooden punnet/dish
    m.add(cyl((0, 0.0, 0), (0, 0.09, 0), 0.16, 0.19, 8), "wood")
    # Mound of stemless ruby/red cranberries (distinct from stemmed cherries!)
    berries = [
        (-0.07, 0.12, -0.05, "ruby"),
        (0.07, 0.12, -0.05, "red"),
        (-0.08, 0.12, 0.06, "red"),
        (0.08, 0.12, 0.06, "ruby"),
        (0.0, 0.12, 0.0, "ruby"),
        (-0.04, 0.19, 0.02, "red"),
        (0.05, 0.19, -0.02, "ruby"),
        (0.0, 0.24, 0.01, "ruby"),
    ]
    for bx, by, bz, col in berries:
        m.add(blob((bx, by, bz), (0.065, 0.058, 0.065), subdiv=0, jitter=0.0),
              col)
    # Two small dark-green cranberry leaves tucked at the rim
    m.add(cbox(-0.14, 0.13, 0.0, 0.08, 0.025, 0.05), "green_dark")
    m.add(cbox(0.14, 0.13, -0.03, 0.08, 0.025, 0.05), "green")
    return m


def build():
    return (
        # Juices & Mixers
        write_model(_cranberries()) +
        write_model(_juice_carafe("lemon_juice", "neon_yellow", "yellow", "yellow")) +
        write_model(_juice_carafe("lime_juice", "neon_green", "green", "green")) +
        write_model(_juice_carafe("orange_juice", "orange", "amber", "orange")) +
        write_model(_coconut_cream()) +
        write_model(_simple_syrup()) +
        # Distinct Spirit Bottles
        write_model(_spirit_bottle("rum", "wood_dark", "red", "gold",
                                   r=0.145, body_h=0.28, neck_h=0.16)) +
        write_model(_spirit_bottle("tequila", "gold", "green", "wood",
                                   r=0.15, body_h=0.27, neck_h=0.14)) +
        write_model(_spirit_bottle("vodka", "glass", "sapphire", "chrome",
                                   r=0.11, body_h=0.38, neck_h=0.18)) +
        write_model(_spirit_bottle("whiskey", "amber", "cream", "wood_dark",
                                   r=0.125, body_h=0.32, neck_h=0.14,
                                   square=True)) +
        write_model(_spirit_bottle("gin", "teal", "cream", "brass",
                                   r=0.12, body_h=0.36, neck_h=0.16)) +
        write_model(_spirit_bottle("triplesec", "copper", "orange", "gold",
                                   r=0.145, body_h=0.28, neck_h=0.16)) +
        write_model(_spirit_bottle("cointreau", "wood", "ruby", "gold",
                                   r=0.125, body_h=0.30, neck_h=0.14,
                                   square=True)) +
        write_model(_spirit_bottle("bitters", "maroon", "paper", "yellow",
                                   r=0.095, body_h=0.24, neck_h=0.12)) +
        write_model(_spirit_bottle("alcohol", "green_dark", "tan", "wood",
                                   r=0.125, body_h=0.32, neck_h=0.16))
    )
