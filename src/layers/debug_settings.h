#pragma once

#include "../engine/constexpr_containers.h"
#include "../engine/input_helper.h"
#include "../engine/input_utilities.h"
#include "../engine/runtime_globals.h"
#include "../engine/ui/afterhours_ui.h"
#include "base_game_renderer.h"

constexpr size_t CHOOSABLE_STATES = (magic_enum::enum_count<game::State>()  //
                                     - 1  // InMenu
);

constexpr CEMap<int, game::State, CHOOSABLE_STATES> choosable_game_states = {{{
    {2, game::State::InGame},
    {7, game::State::ModelTest},
    {1, game::State::Lobby},
}}};

struct DebugSettingsLayer : public BaseGameRendererLayer {
    bool should_show_overlay = false;
    bool debug_ui_enabled = false;
    bool no_clip_enabled = false;
    bool skip_ingredient_match = false;

    DebugSettingsLayer() : BaseGameRendererLayer("DebugSettings") {
        sync_globals();
    }

    void sync_globals() {
        globals::set_debug_ui_enabled(debug_ui_enabled);
        globals::set_no_clip_enabled(no_clip_enabled);
        globals::set_skip_ingredient_match(skip_ingredient_match);
    }

    virtual ~DebugSettingsLayer() {}

    virtual bool shouldSkipRender() override { return !shouldRender(); }
    bool shouldRender() { return should_show_overlay; }

    void handleInput() {
        // Polling-based debug toggles (replaces
        // onKeyPressed/onGamepadButtonPressed handlers)

        // Toggle debug UI
        if (input_helper::was_pressed(InputName::ToggleDebug)) {
            debug_ui_enabled = !debug_ui_enabled;
            sync_globals();
        }

        // Toggle no-clip
        if (input_helper::was_pressed(InputName::ToggleNetworkView)) {
            no_clip_enabled = !no_clip_enabled;
            sync_globals();
        }

        // Toggle skip ingredient match
        if (input_helper::was_pressed(InputName::SkipIngredientMatch)) {
            skip_ingredient_match = !skip_ingredient_match;
            sync_globals();
        }

        // Toggle debug settings overlay
        if (input_helper::was_pressed(InputName::ToggleDebugSettings)) {
            should_show_overlay = !should_show_overlay;
        }

        // Close overlay with Pause key when showing - consume to prevent
        // GameLayer from also pausing
        if (should_show_overlay && baseShouldRender()) {
            if (input_helper::was_pressed(InputName::Pause)) {
                input_helper::consume_pressed(InputName::Pause);
                should_show_overlay = false;
            }
        }
    }

    virtual void onUpdate(float) override { handleInput(); }

    void draw_game_state_controls(afterhours::Entity& root,
                                  afterhours_ui::Context& ctx,
                                  Rectangle container) {
        std::vector<std::string> val;
        for (const auto& kv : choosable_game_states) {
            val.push_back(
                std::string(magic_enum::enum_name<game::State>(kv.second)));
        }

        size_t selected = 0;
        {
            int state_value = static_cast<int>(
                magic_enum::enum_integer<game::State>(GameState::get().read()));
            size_t i = 0;
            for (const auto& kv : choosable_game_states) {
                if (kv.first == state_value) {
                    selected = i;
                    break;
                }
                i++;
            }
        }

        auto [game_state_label, game_state_dropdown, _a] =
            rect::vsplit<3>(container, 10);

        afterhours_ui::svg_text(ctx, root, 210, game_state_label, "Game State",
                                20.f);
        if (afterhours_ui::dropdown(ctx, root, 211, game_state_dropdown, val,
                                    selected)) {
            if (selected < choosable_game_states.data.size() && selected != 3) {
                GameState::get().set(choosable_game_states.data[selected].second);
            }
        }
    }

    virtual void onDraw(float dt) override {
        if (!baseShouldRender()) return;
        onDrawUI(dt);
    }

    virtual void onDrawUI(float dt) override {
        if (!no_clip_enabled) {
            DrawTextEx(Preload::get().font, "Press = to enable no-clip",
                       vec2{200, 90}, 20, 0, BLUE);
        } else {
            DrawTextEx(Preload::get().font, "NO CLIP ENABLED", vec2{200, 90},
                       20, 0, RED);
        }

        if (!debug_ui_enabled) {
            DrawTextEx(Preload::get().font, "Press \\ to toggle debug UI",
                       vec2{200, 70}, 20, 0, RED);
            return;
        }

        auto window = Rectangle{0, 0, WIN_WF(), WIN_HF()};
        window = rect::bpad(window, 50);

        auto content = rect::lpad(window, 10);
        content = rect::rpad(content, 90);

        const auto [_a, debug_mode, no_clip, skip_ingredient_check, game_state,
                    enabled_drinks, _b] = rect::hsplit<7>(content, 10);

        afterhours_ui::run_screen(
            dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
                {
                    auto [label, control] = rect::vsplit(debug_mode, 30);
                    control = rect::rpad(control, 10);
                    afterhours_ui::svg_text(ctx, root, 201, label, "Debug Mode",
                                            20.f);
                    if (afterhours_ui::checkbox(ctx, root, 202, control,
                                                debug_ui_enabled)) {
                        sync_globals();
                    }
                }
                {
                    auto [label, control] = rect::vsplit(no_clip, 30);
                    control = rect::rpad(control, 10);
                    afterhours_ui::svg_text(ctx, root, 203, label, "No Clip",
                                            20.f);
                    if (afterhours_ui::checkbox(ctx, root, 204, control,
                                                no_clip_enabled)) {
                        sync_globals();
                    }
                }
                {
                    auto [label, control] =
                        rect::vsplit(skip_ingredient_check, 30);
                    control = rect::rpad(control, 10);
                    afterhours_ui::svg_text(ctx, root, 205, label,
                                            "Skip Ingredient Check", 20.f);
                    if (afterhours_ui::checkbox(ctx, root, 206, control,
                                                skip_ingredient_match)) {
                        sync_globals();
                    }
                }
                draw_game_state_controls(root, ctx, game_state);
            });
    }
};
