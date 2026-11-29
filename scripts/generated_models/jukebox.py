"""Jukebox: classic arched-top retro pub jukebox.

Replaces the arcade machine stand-in (and the old chairRounded.obj).
Wood cabinet, arched neon-rimmed top, chrome speaker grille bars,
and a glowing song-selector window on the front (+z).
"""

from common import (Model, arc_profile, box, cbox, cyl, extrude_z,
                    write_model)


def build_model():
    m = Model("jukebox")
    # Plinth base.
    m.add(cbox(0, 0.0, 0, 0.78, 0.12, 0.62), "wood_dark")
    # Lower body cabinet.
    m.add(cbox(0, 0.12, 0, 0.74, 0.64, 0.56), "maroon")
    # Arched top body extruded along z.
    arch = [(-0.37, 0.76)] + arc_profile(0, 0.76, 0.37, 180, 0, 10) + [(0.37, 0.76)]
    m.add(extrude_z(arch, -0.28, 0.28), "maroon")
    # Outer neon tube rim around the arch and sides (front face).
    outer_rim = (
        [(-0.39, 0.14), (-0.39, 0.76)] +
        arc_profile(0, 0.76, 0.39, 180, 0, 10) +
        [(0.39, 0.76), (0.39, 0.14), (0.33, 0.14), (0.33, 0.76)] +
        list(reversed(arc_profile(0, 0.76, 0.33, 180, 0, 10))) +
        [(-0.33, 0.76), (-0.33, 0.14)]
    )
    # Build side neon pillars + top neon arch as simple segments.
    m.add(box(-0.39, 0.14, 0.26, -0.33, 0.76, 0.31), "neon_yellow")
    m.add(box(0.33, 0.14, 0.26, 0.39, 0.76, 0.31), "neon_yellow")
    pts = arc_profile(0, 0.76, 0.36, 180, 0, 10)
    for i in range(len(pts) - 1):
        p0 = (pts[i][0], pts[i][1], 0.285)
        p1 = (pts[i + 1][0], pts[i + 1][1], 0.285)
        m.add(cyl(p0, p1, 0.035, 0.035, 6),
              "neon_red" if i % 2 == 0 else "neon_yellow")
    # Glowing upper display window (record carousel).
    m.add(box(-0.24, 0.68, 0.27, 0.24, 0.96, 0.30), "lamp_glow")
    m.add(cyl((0, 0.82, 0.29), (0, 0.82, 0.315), 0.10, 0.10, 12), "black")
    m.add(cyl((0, 0.82, 0.30), (0, 0.82, 0.32), 0.03, 0.03, 8), "red")
    # Song-selector button strip.
    m.add(box(-0.26, 0.54, 0.27, 0.26, 0.64, 0.31), "cream")
    for x in (-0.18, -0.09, 0.0, 0.09, 0.18):
        m.add(box(x - 0.025, 0.56, 0.30, x + 0.025, 0.61, 0.33), "neon_blue")
    # Lower speaker grille with chrome horizontal bars.
    m.add(box(-0.26, 0.16, 0.27, 0.26, 0.48, 0.30), "black")
    for y in (0.20, 0.26, 0.32, 0.38, 0.44):
        m.add(box(-0.27, y, 0.29, 0.27, y + 0.025, 0.32), "chrome")
    return m


def build():
    return write_model(build_model())


if __name__ == "__main__":
    from common import run
    run(build)
