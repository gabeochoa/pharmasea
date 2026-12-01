
#pragma once

#include "../ah.h"
#include "../engine.h"
#include "../engine/input_helper.h"
#include "../engine/input_utilities.h"
#include "../engine/layer.h"
#include "../engine/ui/afterhours_ui.h"
#include "../engine/ui/ui.h"
#include "../external_include.h"

using namespace ui;

struct BasePauseLayer : public Layer {
    std::shared_ptr<ui::UIContext> ui_context;
    game::State enabled_state;

    BasePauseLayer(const char* name, game::State e_state)
        : Layer(name), enabled_state(e_state) {
        ui_context = std::make_shared<ui::UIContext>();
    }
    virtual ~BasePauseLayer() {}

    void handleInput() {
        if (GameState::get().is_not(enabled_state)) return;

        // Polling-based pause toggle (replaces
        // onKeyPressed/onGamepadButtonPressed handlers) Uses input_helper to
        // properly handle consumed inputs
        if (input_helper::was_pressed(InputName::Pause)) {
            input_helper::consume_pressed(InputName::Pause);
            GameState::get().go_back();
            return;
        }
    }

    virtual void onUpdate(float) override { handleInput(); }

    void reset_network();

    void draw_upgrades(Rectangle window, Rectangle rect);

    virtual void onDraw(float dt) override {
        // Note: theres no pausing outside the game, so dont render
        if (!MenuState::s_in_game()) return;

        if (GameState::get().is_not(enabled_state)) return;

        // NOTE: We specifically dont clear background
        // because people are used to pause menu being an overlay

        auto window = Rectangle{0, 0, WIN_WF(), WIN_HF()};

        auto content = rect::tpad(window, 33);
        content = rect::bpad(content, 66);
        content = rect::lpad(content, 5);
        content = rect::rpad(content, 80);

        auto body = rect::rpad(content, 30);
        auto upgrades = rect::lpad(content, 20);

        // Draw upgrade icons (still using legacy ui::image/hoverable for now).
        {
            using namespace ui;
            begin(ui_context, dt);
            draw_upgrades(window, upgrades);
            end();
        }

        body = rect::rpad(body, 60);
        auto [continue_button, settings, config, quit] =
            rect::hsplit<4>(body, 20);

        afterhours_ui::run_screen(
            dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
                if (afterhours_ui::svg_button(
                        ctx, root, 1, continue_button,
                        translation_lookup(
                            TranslatableString(strings::i18n::CONTINUE)))) {
                    GameState::get().go_back();
                    return;
                }
                if (afterhours_ui::svg_button(
                        ctx, root, 2, settings,
                        translation_lookup(
                            TranslatableString(strings::i18n::Settings)))) {
                    MenuState::get().transition_to(menu::State::Settings);
                    return;
                }
                if (afterhours_ui::svg_button(
                        ctx, root, 3, config,
                        translation_lookup(
                            TranslatableString(strings::i18n::QUIT)))) {
                    reset_network();
                    return;
                }
                const auto debug_mode_on = globals::debug_ui_enabled();
                if (debug_mode_on &&
                    afterhours_ui::svg_button(ctx, root, 4, quit,
                                              "RELOAD CONFIGS")) {
                    Preload::get().reload_config();
                }
            });
    }
};

struct PauseLayer : public BasePauseLayer {
    PauseLayer() : BasePauseLayer("Pause", game::State::Paused) {}
    virtual ~PauseLayer() {}
};
