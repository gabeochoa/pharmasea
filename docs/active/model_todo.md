# Model to-do list

Tracks procedural models generated under `resources/models/generated/`
(scripts in `scripts/generated_models/`, orchestrator
`scripts/make_generated_models.py`, offscreen preview
`scripts/preview_generated_models.py`) so it is always clear which
models are ours vs KayKit (`resources/models/kaykit/`) vs Kenney
(`resources/models/kennynl/`).

## Done (generated in `resources/models/generated/`)

### Automation & machines
- [x] `grabber` -> `grabber_arm.gltf` (belt + red arm + two-finger claw)
- [x] `filtered_grabber` -> `filtered_grabber_arm.gltf` (belt + green arm + claw + filter funnel)
- [x] `squirter` -> `squirter.gltf` (pressure tank + gauge + red valve + brass nozzle)
- [x] `draft_tap` -> `draft_tap.gltf` (bar plinth + drip tray + twin brass tap tower)
- [x] `register` -> `register.gltf` (bar plinth + brass/charcoal cash register + keypad + screen)
- [x] `jukebox` -> `jukebox.gltf` (arched maroon jukebox + neon rim + record window + chrome grille)
- [x] `mop_holder` -> `mop_holder.gltf` (rolling yellow mop bucket + orange wringer)

### Holders & floor props
- [x] `champagne_holder` -> `champagne_holder.gltf` (silver ice bucket on brass/wood pedestal)
- [x] `single_alcohol` -> `single_alcohol.gltf` (wooden bottle pedestal with brass coaster & rail)
- [x] `vomit` -> `vomit.gltf` (lumpy yellow-green puddle)

### Held items & drinks
- [x] `mop` -> `mop.gltf` (wooden handle + yarn head)
- [x] `soda_spout` -> `soda_spout.gltf` (bar soda gun with 4 coloured buttons)
- [x] `champagne` -> `champagne.gltf` (dark green foil-topped bottle)
- [x] `champagne_open` -> `champagne_open.gltf` (uncorked bottle with foam crest)
- [x] `beer_pitcher` -> `beer_pitcher.gltf` (glass pitcher with amber beer & foam head)
- [x] `drink` -> `drink.gltf` (clean empty pub pint glass)
- [x] `moscow_mule` -> `moscow_mule.gltf` (copper mug + brass handle + lime wedge)
- [x] `cranberry_juice` -> `cranberry_juice.gltf` (ruby juice carafe)
- [x] `pina_juice` -> `pina_juice.gltf` (golden pineapple juice carafe)
- [x] `old_fashioned` -> `old_fashioned.gltf` (rocks glass + ice cube + orange peel)
- [x] `whiskey_sour` -> `whiskey_sour.gltf` (rocks glass + lemon wheel + cherry)
- [x] `pina_colada` -> `pina_colada.gltf` (hurricane glass + pineapple wedge + straw)

## Remaining backlog (optional polish)

### Shared drink glasses (still sharing KayKit `cup.gltf` x4 / `Vampire_Goblet.gltf` x4)
- [ ] `screwdriver` — tall highball glass with orange juice + orange slice (currently `cup.gltf`)
- [ ] `long_island` — tall iced-tea glass with cola tint + lemon wedge (currently `cup.gltf`)
- [ ] `vodka_tonic` — highball glass with clear tonic + lime wedge (currently `cup.gltf`)
- [ ] `gin_and_tonic` — balloon/highball glass with cucumber/lime (currently `cup.gltf`)
- [ ] `margarita` — salted-rim margarita glass with lime wedge (currently `Vampire_Goblet.gltf`)
- [ ] `cosmo` — pink martini glass with lime twist (currently `Vampire_Goblet.gltf`)
- [ ] `mai_tai` — tiki tumbler with mint & lime (currently `Vampire_Goblet.gltf`)
- [ ] `daiquiri` — coupe glass with pale lime drink (currently `Vampire_Goblet.gltf`)
- [ ] `beer` — pint glass with foam head (currently shares `sodaBottle.obj` with `coke`)

### Other placeholders / planned features
- [ ] `simple_syrup` (item) — clear syrup squeeze bottle (currently Kenney `bottleMusterd.obj`)
- [ ] `cupboard` / `open_cupboard` — glass-front pub dish cabinet (currently Kenney `box.obj`/`boxOpen.obj`)
- [ ] `soda_fountain` — modern multi-nozzle bar fountain (currently Kenney `vending-machine.obj`)
- [ ] `wall` / `door` — currently coloured boxes in-world (low priority until art pass)
- [ ] Cleanup dead entries in `models.json`: `medicine_cabinet`, `pill_dispenser`, `cointreau`

## Commands

```sh
# Regenerate all procedural models + palette
python3 scripts/make_generated_models.py

# Render offscreen 3/4 contact sheet of all generated models
python3 scripts/preview_generated_models.py

# Verify all models in-engine via the museum E2E
sh tests/e2e/run_modeltest_audit.sh
```
