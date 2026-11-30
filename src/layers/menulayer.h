#pragma once

#include "../engine.h"
#include "../engine/app.h"
#include "../engine/svg_renderer.h"
#include "../engine/ui/afterhours_ui.h"
#include "../engine/ui/sound.h"
#include "../engine/ui/theme.h"
#include "../engine/util.h"
#include "../external_include.h"
#include "../local_ui.h"

struct MenuLayer : public Layer {
    SVGRenderer svg;

    MenuLayer()
        : Layer(strings::menu::MENU), svg(SVGRenderer("main_menu")) {}

    virtual ~MenuLayer() {}

    void play_music() {
        if (ENABLE_SOUND) {
            Music::play(strings::music::THEME);
        }
    }

    virtual void onUpdate(float) override {
        if (MenuState::get().is_in_menu()) play_music();
        if (MenuState::get().is_not(menu::State::Root)) return;
        raylib::SetExitKey(raylib::KEY_ESCAPE);
    }

    virtual void onDraw(float dt) override {
        if (MenuState::get().is_not(menu::State::Root)) return;
        ext::clear_background(ui::UI_THEME.background);

        svg.draw_background();

        afterhours_ui::run_screen(
            dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
                afterhours_ui::svg_text(
                    ctx, root, 1, svg.rect("Title"),
                    translation_lookup(TranslatableString(strings::GAME_NAME)),
                    52.f, true);

                if (afterhours_ui::svg_button(
                        ctx, root, 2, svg.rect("PlayButton"),
                        translation_lookup(
                            TranslatableString(strings::i18n::Play)))) {
                    MenuState::get().transition_to(menu::State::Network);
                }

                if (afterhours_ui::svg_button(
                        ctx, root, 3, svg.rect("SettingsButton"),
                        translation_lookup(
                            TranslatableString(strings::i18n::Settings)))) {
                    MenuState::get().transition_to(menu::State::Settings);
                }

                if (afterhours_ui::svg_button(
                        ctx, root, 4, svg.rect("AboutButton"),
                        translation_lookup(
                            TranslatableString(strings::i18n::About)))) {
                    MenuState::get().transition_to(menu::State::About);
                }

                if (afterhours_ui::svg_button(
                        ctx, root, 5, svg.rect("ExitButton"),
                        translation_lookup(
                            TranslatableString(strings::i18n::Exit)))) {
                    App::get().close();
                }

                if (afterhours_ui::svg_button(ctx, root, 6, svg.rect("discord"),
                                              "", /*transparent=*/true)) {
                    util::open_url(strings::urls::DISCORD);
                }

                if (afterhours_ui::svg_button(ctx, root, 7,
                                              svg.rect("itch-white"), "",
                                              /*transparent=*/true)) {
                    util::open_url(strings::urls::ITCH);
                }
            });
    }
};
