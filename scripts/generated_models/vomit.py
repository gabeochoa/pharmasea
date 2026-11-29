"""Vomit: a lumpy yellow-green puddle on the floor.

Replaces Kenney's pizza.obj. Flat-squashed irregular blobs with a
couple of stray droplets around the edge.
"""

from common import (Model, blob, write_model)


def build_model():
    m = Model("vomit")
    # Main puddle.
    m.add(blob((0.0, 0.03, 0.0), (0.44, 0.05, 0.40),
               seed=11, subdiv=1, jitter=0.20), "vomit")
    # Overlapping brighter pool in centre.
    m.add(blob((0.08, 0.045, -0.05), (0.28, 0.045, 0.24),
               seed=19, subdiv=1, jitter=0.18), "sick_yellow")
    # Chunky bits + splatters around perimeter.
    m.add(blob((-0.12, 0.05, 0.08), (0.14, 0.05, 0.13),
               seed=23, subdiv=1, jitter=0.15), "sick_green")
    m.add(blob((0.36, 0.02, 0.26), (0.10, 0.025, 0.09),
               seed=31, subdiv=1, jitter=0.15), "vomit")
    m.add(blob((-0.34, 0.02, -0.24), (0.09, 0.025, 0.11),
               seed=37, subdiv=1, jitter=0.15), "sick_green")
    return m


def build():
    return write_model(build_model())


if __name__ == "__main__":
    from common import run
    run(build)
