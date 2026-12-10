# KayKit sources

Models under this directory are from **The Complete KayKit Collection v7**
(KayKit, https://kaykit.itch.io / kaylousberg.itch.io), copied from the
local checkout at `~/p/The Complete KayKit Collection v7` (see
`License.txt` in this directory). Each subfolder is one KayKit pack;
the `.gltf`/`.glb` files are loaded directly by the engine's glTF
loader (`src/engine/gltf_loader.cpp`) — no OBJ conversion, so
multi-mesh models keep all their parts. The `.png` beside each model
is its texture atlas; the loader resolves it relative to the `.gltf`,
so glTF + `.bin` + texture must stay together.

| Subfolder | Pack | Files used |
| --- | --- | --- |
| `platformer/blue`, `red`, `green` | KayKit Platformer Pack 1.0 | `conveyor_2x4x1_{blue,red,green}`, `pipe_straight_A_blue` |
| `mixedbag` | KayKit Mixed Bag 1 | `guitar_A`, `toolcart`, `arcademachine_A`, `slushy_machine_blue`, `cup` |
| `dungeon` | KayKit Dungeon Pack 1.1 | `bar_straight_A` |
| `restaurant` | KayKit Restaurant Bits 1.0 | `icecream_machine`, `jar_A_small` |
| `furniture` | KayKit Furniture Bits 1.0 | `table_small`, `cabinet_medium` |
| `boardgame` | KayKit Board Game Bits 1.0 | `hourglass` |
| `resource` | KayKit Resource Bits 1.0 | `Food_Basket_A_Empty` |
| `vampire` | KayKit Mystery Monthly Series 5, Vampire (Oct 2024) | `Vampire_Goblet` |
| `robot` | KayKit Mystery Monthly Series 4, Robot (Jun 2024) | `Robot_One.glb`, `Robot_ChargingStation` |
| (root) | KayKit Dungeon Pack 1.1 (bottles, pre-existing) | `bottle_*`, `character_bear/dog/duck/rogue` |

Colour variants of the Platformer conveyor share one texture atlas
(`platformer_texture.png`); the colour comes from the material's
`baseColorFactor`, so the same PNG is copied into each colour folder.
