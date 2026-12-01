"""All distinct pub cocktail & juice carafe models (smooth low-poly)."""

from common import (Model, box, cbox, cyl, write_model)


def _highball(name, liq_bot, liq_top, ice=True, straw=None,
              citrus=None, mint=False):
    m = Model(name)
    m.add(cyl((0, 0.0, 0), (0, 0.05, 0), 0.11, 0.11, 8), "glass")
    m.add(cyl((0, 0.05, 0), (0, 0.22, 0), 0.11, 0.125, 8), liq_bot)
    m.add(cyl((0, 0.22, 0), (0, 0.36, 0), 0.125, 0.135, 8), liq_top)
    m.add(cyl((0, 0.36, 0), (0, 0.40, 0), 0.135, 0.14, 8), "glass")
    if ice:
        m.add(cbox(-0.03, 0.31, 0.02, 0.08, 0.07, 0.08), "white")
        m.add(cbox(0.04, 0.33, -0.03, 0.07, 0.06, 0.07), "glass")
    if straw:
        m.add(cyl((0.02, 0.36, 0.0), (0.09, 0.54, 0.02), 0.016, 0.016, 6), straw)
    if citrus:
        m.add(cbox(-0.12, 0.37, 0.0, 0.09, 0.09, 0.035), citrus)
    if mint:
        m.add(cbox(0.03, 0.39, 0.04, 0.09, 0.05, 0.06), "green")
        m.add(cbox(-0.04, 0.40, -0.04, 0.08, 0.04, 0.05), "neon_green")
    return m


def _coupe(name, liq_col, garnish=None, salted=False, v_cone=False):
    m = Model(name)
    # Foot & stem
    m.add(cyl((0, 0.0, 0), (0, 0.035, 0), 0.11, 0.05, 8), "glass")
    m.add(cyl((0, 0.035, 0), (0, 0.20, 0), 0.028, 0.028, 6), "glass")
    if v_cone:
        m.add(cyl((0, 0.20, 0), (0, 0.36, 0), 0.03, 0.17, 8), liq_col)
        m.add(cyl((0, 0.36, 0), (0, 0.39, 0), 0.17, 0.185, 8), "glass")
    else:
        m.add(cyl((0, 0.20, 0), (0, 0.27, 0), 0.04, 0.155, 8), liq_col)
        m.add(cyl((0, 0.27, 0), (0, 0.35, 0), 0.155, 0.165, 8), liq_col)
        m.add(cyl((0, 0.35, 0), (0, 0.38, 0), 0.165, 0.17, 8),
              "white" if salted else "glass")
    if garnish:
        m.add(cbox(0.14, 0.36, 0.0, 0.085, 0.085, 0.035), garnish)
    return m


def _beer():
    m = Model("beer")
    # Chunky pub pint mug with golden amber beer + frothy white foam crown.
    m.add(cyl((0, 0.0, 0), (0, 0.05, 0), 0.135, 0.135, 8), "glass")
    m.add(cyl((0, 0.05, 0), (0, 0.31, 0), 0.135, 0.14, 8), "amber")
    m.add(cyl((0, 0.31, 0), (0, 0.38, 0), 0.145, 0.13, 8), "cream")
    m.add(cyl((0, 0.38, 0), (0, 0.42, 0), 0.12, 0.08, 8), "white")
    # Mug handle (+x)
    m.add(box(0.12, 0.25, -0.025, 0.22, 0.29, 0.025), "glass")
    m.add(box(0.12, 0.08, -0.025, 0.22, 0.12, 0.025), "glass")
    m.add(box(0.18, 0.08, -0.025, 0.22, 0.29, 0.025), "glass")
    return m


def _mai_tai():
    m = Model("mai_tai")
    # Squat tiki rocks glass with sunset orange/amber rum, lime & cherry.
    m.add(cyl((0, 0.0, 0), (0, 0.05, 0), 0.13, 0.13, 8), "glass")
    m.add(cyl((0, 0.05, 0), (0, 0.18, 0), 0.13, 0.14, 8), "red")
    m.add(cyl((0, 0.18, 0), (0, 0.29, 0), 0.14, 0.145, 8), "orange")
    m.add(cyl((0, 0.29, 0), (0, 0.32, 0), 0.145, 0.148, 8), "glass")
    m.add(cbox(-0.04, 0.30, 0.02, 0.065, 0.065, 0.065), "ruby")
    m.add(cbox(0.11, 0.30, 0.0, 0.08, 0.08, 0.035), "green")
    return m


def _moscow_mule():
    m = Model("moscow_mule")
    m.add(cyl((0, 0.0, 0), (0, 0.32, 0), 0.13, 0.135, 8), "copper")
    m.add(cyl((0, 0.29, 0), (0, 0.33, 0), 0.138, 0.138, 8), "gold")
    m.add(cyl((0, 0.27, 0), (0, 0.31, 0), 0.12, 0.12, 8), "cream")
    m.add(box(0.12, 0.24, -0.025, 0.22, 0.28, 0.025), "brass")
    m.add(box(0.12, 0.07, -0.025, 0.22, 0.11, 0.025), "brass")
    m.add(box(0.18, 0.07, -0.025, 0.22, 0.28, 0.025), "brass")
    m.add(cbox(-0.11, 0.31, 0.0, 0.08, 0.09, 0.05), "green")
    return m


def _cranberry_juice():
    m = Model("cranberry_juice")
    m.add(cyl((0, 0.0, 0), (0, 0.24, 0), 0.13, 0.12, 8), "ruby")
    m.add(cyl((0, 0.24, 0), (0, 0.34, 0), 0.12, 0.075, 8), "red")
    m.add(cyl((0, 0.34, 0), (0, 0.40, 0), 0.075, 0.09, 8), "glass")
    return m


def _pina_juice():
    m = Model("pina_juice")
    m.add(cyl((0, 0.0, 0), (0, 0.24, 0), 0.13, 0.12, 8), "neon_yellow")
    m.add(cyl((0, 0.24, 0), (0, 0.34, 0), 0.12, 0.075, 8), "yellow")
    m.add(cyl((0, 0.34, 0), (0, 0.40, 0), 0.075, 0.09, 8), "glass")
    m.add(cbox(0.08, 0.34, 0.0, 0.07, 0.07, 0.04), "green")
    return m


def _old_fashioned():
    m = Model("old_fashioned")
    m.add(cyl((0, 0.0, 0), (0, 0.07, 0), 0.13, 0.13, 8), "glass")
    m.add(cyl((0, 0.07, 0), (0, 0.24, 0), 0.13, 0.14, 8), "amber")
    m.add(cyl((0, 0.24, 0), (0, 0.28, 0), 0.14, 0.145, 8), "glass")
    m.add(cbox(-0.02, 0.20, 0.0, 0.11, 0.10, 0.11), "white")
    m.add(cbox(0.09, 0.26, 0.04, 0.07, 0.09, 0.04), "orange")
    return m


def _whiskey_sour():
    m = Model("whiskey_sour")
    m.add(cyl((0, 0.0, 0), (0, 0.06, 0), 0.12, 0.12, 8), "glass")
    m.add(cyl((0, 0.06, 0), (0, 0.24, 0), 0.12, 0.135, 8), "yellow")
    m.add(cyl((0, 0.24, 0), (0, 0.28, 0), 0.135, 0.138, 8), "white")
    m.add(cbox(-0.04, 0.27, 0.02, 0.065, 0.065, 0.065), "ruby")
    m.add(cbox(0.08, 0.27, -0.02, 0.08, 0.08, 0.03), "neon_yellow")
    return m


def _pina_colada():
    m = Model("pina_colada")
    m.add(cyl((0, 0.0, 0), (0, 0.04, 0), 0.11, 0.06, 8), "glass")
    m.add(cyl((0, 0.04, 0), (0, 0.12, 0), 0.035, 0.035, 6), "glass")
    m.add(cyl((0, 0.12, 0), (0, 0.28, 0), 0.06, 0.15, 8), "cream")
    m.add(cyl((0, 0.28, 0), (0, 0.44, 0), 0.15, 0.11, 8), "ivory")
    m.add(cyl((0, 0.44, 0), (0, 0.49, 0), 0.11, 0.14, 8), "white")
    m.add(cbox(0.11, 0.46, 0.0, 0.09, 0.09, 0.04), "neon_yellow")
    m.add(cyl((-0.02, 0.44, 0.0), (-0.09, 0.62, 0.03), 0.016, 0.016, 6), "pink")
    return m


def build():
    return (
        write_model(_highball("coke", "bark", "wood_dark", ice=True,
                              straw="red", citrus="yellow")) +
        write_model(_beer()) +
        write_model(_highball("rum_and_coke", "bark", "leather", ice=True,
                              citrus="green")) +
        write_model(_coupe("margarita", "neon_green", garnish="green",
                           salted=True)) +
        write_model(_coupe("cosmo", "pink", garnish="green", v_cone=True)) +
        write_model(_coupe("daiquiri", "cream", garnish="green")) +
        write_model(_mai_tai()) +
        write_model(_highball("mojito", "emerald", "neon_green", ice=True,
                              straw="green", citrus="green", mint=True)) +
        write_model(_highball("gin_and_tonic", "glass", "cyan", ice=True,
                              citrus="green")) +
        write_model(_highball("vodka_tonic", "glass", "white", ice=True,
                              citrus="yellow")) +
        write_model(_highball("screwdriver", "orange", "yellow", ice=True,
                              citrus="orange")) +
        write_model(_highball("long_island", "wood_dark", "amber", ice=True,
                              straw="yellow", citrus="yellow")) +
        write_model(_moscow_mule()) +
        write_model(_cranberry_juice()) +
        write_model(_pina_juice()) +
        write_model(_old_fashioned()) +
        write_model(_whiskey_sour()) +
        write_model(_pina_colada())
    )
