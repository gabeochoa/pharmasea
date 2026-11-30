# Afterhours UI Migration

Migrating pharmasea off its legacy custom immediate-mode UI (`src/engine/ui/ui.h`, `focus.h`, `ui.cpp`, `autolayout.h`) onto `afterhours::ui`.

## Architecture

- **`src/engine/ui/afterhours_ui.h/.cpp`**: Hosts `afterhours::ui` inside its own isolated `afterhours::EntityCollection` + `afterhours::SystemManager` so UI entities never mix into pharmasea's serialized game entity collection.
- Syncs `Preload::get().font` into `afterhours::ui::FontManager` and `ui::UI_THEME` into `ThemeDefaults`, updates resolution on resize (`App::update`), and exposes `afterhours_ui::run_screen(dt, builder)` + `svg_button` / `svg_text` helpers so layers can be migrated one by one without breaking unmigrated layers.

## Migration Checklist

### Done
- [x] `afterhours_ui` host bridge (`src/engine/ui/afterhours_ui.h/.cpp`)
- [x] `MenuLayer` (`src/layers/menulayer.h`) — Root main menu
- [x] `AboutLayer` (`src/layers/aboutlayer.h`) — About screen
- [x] `PauseLayer` (`src/layers/pauselayer.h`) — Pause menu buttons (upgrade grid still uses legacy `ui::image` until migrated)
- [x] `ToastLayer` (`src/layers/toastlayer.h`) — Migrated to `afterhours::toast`
- [x] `RoundEndReasonLayer` (`src/layers/round_end_reason_layer.h`) — Night round-end banner
- [x] `DebugSettingsLayer` (`src/layers/debug_settings.h`) — Debug checkboxes & game-state dropdown
- [x] `SettingsLayer` (`src/layers/settingslayer.h/.cpp`) — Base settings (sliders, dropdowns, checkboxes) + footer buttons (keybind capture columns blocked on G-M06)
- [x] `NetworkLayer` (`src/layers/networklayer.h/.cpp`) — Username text_input, Role selector, Lobby, Join IP input
- [x] `GameDebugLayer` (`src/layers/gamedebuglayer.cpp`) — Debug state/player/round info overlay
- [x] `RecipeBookLayer` (`src/layers/recipe_book_layer.h/.cpp`) — Recipe pages + drink atlas icon
- [x] `SeedManagerLayer` (`src/layers/seedmanagerlayer.cpp`) — Seed popup modal (panel + text_input + Randomize/Save buttons)

### Remaining layers
- [ ] `UITestLayer` (`src/layers/uitestlayer.h`) — dev-only test layer, remove once legacy `ui::` is retired
- [ ] `ui_rendering_system.cpp` — in-game HUD (`render_round_timer`, `render_store`, `render_animated_transactions`)
- [ ] Delete legacy `src/engine/ui/{ui.h,ui.cpp,focus.h,ui_context.h,ui_internal.h,ui_input_manager.h,ui_render_textures.h,autolayout.h,callback_registry.h,element_result.h,state.h,widget.h}` once all layers above are migrated.
