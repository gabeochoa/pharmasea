"""Distinct drink & juice models to eliminate remaining duplicates:

- moscow_mule: copper mug with handle & lime wedge (replaces shared can.obj)
- cranberry_juice: red juice carafe (replaces shared can.obj)
- pina_juice: golden pineapple juice cup (replaces shared lemonHalf.obj)
- old_fashioned: short rocks glass with ice cube & orange peel
- whiskey_sour: rocks glass with lemon wheel & cherry
- pina_colada: tall hurricane glass with cream drink, pineapple wedge & straw
"""

from common import (Model, box, cbox, cyl, write_model)


def _moscow_mule():
    m = Model("moscow_mule")
    # Copper mug body.
    m.add(cyl((0, 0.0, 0), (0, 0.32, 0), 0.13, 0.135, 12), "copper")
    m.add(cyl((0, 0.29, 0), (0, 0.33, 0), 0.138, 0.138, 12), "gold")
    # Ice / ginger beer inside top.
    m.add(cyl((0, 0.27, 0), (0, 0.31, 0), 0.12, 0.12, 10), "cream")
    # Brass handle on the side (+x).
    m.add(box(0.12, 0.24, -0.025, 0.22, 0.28, 0.025), "brass")
    m.add(box(0.12, 0.07, -0.025, 0.22, 0.11, 0.025), "brass")
    m.add(box(0.18, 0.07, -0.025, 0.22, 0.28, 0.025), "brass")
    # Lime wedge perched on the rim.
    m.add(cbox(-0.11, 0.31, 0.0, 0.08, 0.09, 0.05), "green")
    return m


def _cranberry_juice():
    m = Model("cranberry_juice")
    # Small ruby-red juice carafe with narrow neck.
    m.add(cyl((0, 0.0, 0), (0, 0.24, 0), 0.13, 0.12, 10), "ruby")
    m.add(cyl((0, 0.24, 0), (0, 0.34, 0), 0.12, 0.075, 10), "red")
    m.add(cyl((0, 0.34, 0), (0, 0.40, 0), 0.075, 0.09, 10), "glass")
    return m


def _pina_juice():
    m = Model("pina_juice")
    # Bright golden pineapple juice carafe with green leaf accent.
    m.add(cyl((0, 0.0, 0), (0, 0.24, 0), 0.13, 0.12, 10), "neon_yellow")
    m.add(cyl((0, 0.24, 0), (0, 0.34, 0), 0.12, 0.075, 10), "yellow")
    m.add(cyl((0, 0.34, 0), (0, 0.40, 0), 0.075, 0.09, 10), "glass")
    m.add(cbox(0.08, 0.34, 0.0, 0.07, 0.07, 0.04), "green")
    return m


def _old_fashioned():
    m = Model("old_fashioned")
    # Heavy-bottomed short rocks glass with amber whiskey.
    m.add(cyl((0, 0.0, 0), (0, 0.07, 0), 0.13, 0.13, 10), "glass")
    m.add(cyl((0, 0.07, 0), (0, 0.24, 0), 0.13, 0.14, 10), "amber")
    m.add(cyl((0, 0.24, 0), (0, 0.28, 0), 0.14, 0.145, 10), "glass")
    # Big ice cube + orange peel twist.
    m.add(cbox(-0.02, 0.20, 0.0, 0.11, 0.10, 0.11), "white")
    m.add(cbox(0.09, 0.26, 0.04, 0.07, 0.09, 0.04), "orange")
    return m


def _whiskey_sour():
    m = Model("whiskey_sour")
    # Rocks glass with frothy lemon-yellow whiskey sour, lemon wheel + cherry.
    m.add(cyl((0, 0.0, 0), (0, 0.06, 0), 0.12, 0.12, 10), "glass")
    m.add(cyl((0, 0.06, 0), (0, 0.24, 0), 0.12, 0.135, 10), "yellow")
    m.add(cyl((0, 0.24, 0), (0, 0.28, 0), 0.135, 0.138, 10), "white")
    # Cherry + lemon slice on top.
    m.add(cbox(-0.04, 0.27, 0.02, 0.065, 0.065, 0.065), "ruby")
    m.add(cbox(0.08, 0.27, -0.02, 0.08, 0.08, 0.03), "neon_yellow")
    return m


def _pina_colada():
    m = Model("pina_colada")
    # Tall stemmed hurricane glass with creamy tropical drink + straw.
    m.add(cyl((0, 0.0, 0), (0, 0.04, 0), 0.11, 0.06, 10), "glass")
    m.add(cyl((0, 0.04, 0), (0, 0.12, 0), 0.035, 0.035, 8), "glass")
    m.add(cyl((0, 0.12, 0), (0, 0.28, 0), 0.06, 0.15, 12), "cream")
    m.add(cyl((0, 0.28, 0), (0, 0.44, 0), 0.15, 0.11, 12), "ivory")
    m.add(cyl((0, 0.44, 0), (0, 0.49, 0), 0.11, 0.14, 12), "white")
    # Pineapple wedge + pink straw.
    m.add(cbox(0.11, 0.46, 0.0, 0.09, 0.09, 0.04), "neon_yellow")
    m.add(cyl((-0.02, 0.44, 0.0), (-0.09, 0.62, 0.03), 0.016, 0.016, 6),
          "pink")
    return m


def build():
    return (
        write_model(_moscow_mule()) +
        write_model(_cranberry_juice()) +
        write_model(_pina_juice()) +
        write_model(_old_fashioned()) +
        write_model(_whiskey_sour()) +
        write_model(_pina_colada())
    )


if __name__ == "__main__":
    from common import run
    run(build)
