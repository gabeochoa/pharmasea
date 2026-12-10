#!/usr/bin/env python3
"""Build pharmasea's procedural low-poly glTF models.

Writes .gltf + .bin + generated_palette.png into resources/models/generated/.
Pure Python plus Pillow. Each model group lives in scripts/generated_models/.

Usage (from repo root):
    python3 scripts/make_generated_models.py            # build every model
    python3 scripts/make_generated_models.py jukebox    # build one module
"""

import importlib
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                "generated_models"))

MODULES = [
    "grabber",
    "squirter",
    "jukebox",
    "mop_holder",
    "draft_tap",
    "register",
    "holders",
    "vomit",
    "mop",
    "bar_items",
    "cupboard",
    "drinks",
    "ingredients",
]


def main(names):
    from common import print_report
    unknown = [n for n in names if n not in MODULES]
    if unknown:
        print("unknown module: %s (choose from: %s)" % (
            ", ".join(unknown), " ".join(MODULES)))
        return 1
    report = []
    for name in names or MODULES:
        report += importlib.import_module(name).build()
    print_report(report)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
