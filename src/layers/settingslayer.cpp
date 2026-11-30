
#include "settingslayer.h"

#include "../ah.h"
#include "../engine/input_utilities.h"
#include "../engine/settings.h"

void SettingsLayer::handleInput() {
    // Polling-based Alt+Enter fullscreen toggle (replaces onKeyPressed handler
    // logic) Check for Alt+Enter combo for fullscreen toggle
    bool alt_down = afterhours::input::is_key_down(raylib::KEY_LEFT_ALT) ||
                    afterhours::input::is_key_down(raylib::KEY_RIGHT_ALT);
    bool enter_pressed = afterhours::input::is_key_pressed(raylib::KEY_ENTER);
    bool alt_pressed =
        afterhours::input::is_key_pressed(raylib::KEY_LEFT_ALT) ||
        afterhours::input::is_key_pressed(raylib::KEY_RIGHT_ALT);
    bool enter_down = afterhours::input::is_key_down(raylib::KEY_ENTER);

    bool fs_key_pressed =
        (enter_pressed && alt_down) || (alt_pressed && enter_down);

    if (fs_key_pressed && fullscreen_debounce <= 0) {
        Settings::get().toggle_fullscreen();
        fullscreen_debounce = fullscreen_debounce_reset;
    }

    if (MenuState::get().is_not(menu::State::Settings)) return;

    // Polling-based Escape key for navigation
    if (afterhours::input::is_key_pressed(raylib::KEY_ESCAPE)) {
        if (activeWindow != ActiveWindow::Root) {
            activeWindow = ActiveWindow::Root;
        } else {
            MenuState::get().go_back();
        }
        return;
    }

    // Polling-based gamepad MenuBack
    if (afterhours::input_ext::is_any_button_just_pressed(
            KeyMap::get_valid_inputs(menu::State::UI, InputName::MenuBack))) {
        exit_without_save();
        return;
    }
}

void SettingsLayer::onUpdate(float dt) {
    if (fullscreen_debounce > 0) fullscreen_debounce -= dt;

    handleInput();

    if (MenuState::get().is_not(menu::State::Settings)) return;
    raylib::SetExitKey(raylib::KEY_NULL);
}

void SettingsLayer::save_and_exit() {
    Preload::get().write_keymap();
    Settings::get().write_save_file();
    MenuState::get().go_back();
}

void SettingsLayer::exit_without_save() { MenuState::get().go_back(); }

void SettingsLayer::draw_footer(afterhours::Entity& root,
                                afterhours_ui::Context& ctx, Rectangle footer) {
    if (activeWindow == ActiveWindow::KeyBindings)
        footer = rect::lpad(footer, 10);
    footer = rect::bpad(footer, 30);

    auto [force_save, back, reset_to_default, controls, input_type] =
        rect::vsplit<5>(rect::rpad(footer, 90), 20);

    if (afterhours_ui::svg_button(
            ctx, root, 301, force_save,
            translation_lookup(
                TranslatableString(strings::i18n::EXIT_AND_SAVE)))) {
        save_and_exit();
    }
    if (afterhours_ui::svg_button(
            ctx, root, 302, back,
            translation_lookup(
                TranslatableString(strings::i18n::EXIT_NO_SAVE)))) {
        exit_without_save();
    }

    if (afterhours_ui::svg_button(
            ctx, root, 303, reset_to_default,
            translation_lookup(
                TranslatableString(strings::i18n::RESET_ALL_SETTINGS)))) {
        Settings::get().reset_to_default();
    }

    const auto controls_text = activeWindow == ActiveWindow::Root
                                   ? TranslatableString(strings::i18n::CONTROLS)
                                   : TranslatableString(strings::i18n::GENERAL);

    if (afterhours_ui::svg_button(ctx, root, 304, controls,
                                  translation_lookup(controls_text))) {
        switch (activeWindow) {
            default:
            case ActiveWindow::Root:
                activeWindow = ActiveWindow::KeyBindings;
                break;
            case ActiveWindow::KeyBindings:
                activeWindow = ActiveWindow::Root;
                break;
        }
    }

    if (activeWindow == ActiveWindow::Root) return;

    if (afterhours_ui::svg_button(
            ctx, root, 305, input_type,
            translation_lookup(TranslatableString(
                selected_input_type == InputType::Gamepad
                    ? strings::i18n::GAMEPAD
                    : strings::i18n::KEYBOARD)))) {
        switch (selected_input_type) {
            case Keyboard:
                selected_input_type = InputType::Gamepad;
                break;
            case Gamepad:
                selected_input_type = InputType::Keyboard;
                break;
            case GamepadWithAxis:
                break;
        }
    }
}

void SettingsLayer::draw_base_screen(afterhours::Entity& root,
                                     afterhours_ui::Context& ctx, float) {
    auto window = Rectangle{0, 0, WIN_WF(), WIN_HF()};
    auto content = rect::tpad(window, 14);
    content = rect::lpad(content, 8);
    auto footer_content = rect::lpad(rect::tpad(window, 20), 10);
    auto [_old_rows, footer] = rect::hsplit(footer_content, 80);

    // Two-page open leather menu layout
    const float margin_x = WIN_WF() * 0.08f;
    const float gap_x = 28.f;
    const float card_top = WIN_HF() * 0.12f;
    const float card_h = WIN_HF() * 0.68f;
    const float card_w = (WIN_WF() - margin_x * 2.f - gap_x) * 0.5f;

    const Rectangle left_card{margin_x, card_top, card_w, card_h};
    const Rectangle right_card{margin_x + card_w + gap_x, card_top, card_w,
                               card_h};

    afterhours_ui::panel(ctx, root, 308, left_card,
                         raylib::Color{56, 36, 33, 255});
    afterhours_ui::panel(ctx, root, 309, right_card,
                         raylib::Color{56, 36, 33, 255});

    // Column headers
    const float hdr_h = 44.f;
    const float pad_x = 24.f;
    const float pad_y = 18.f;
    afterhours_ui::svg_text(
        ctx, root, 306,
        Rectangle{left_card.x + pad_x, left_card.y + pad_y,
                  left_card.width - pad_x * 2.f, hdr_h},
        "Audio & General", 28.f, true);
    afterhours_ui::svg_text(
        ctx, root, 307,
        Rectangle{right_card.x + pad_x, right_card.y + pad_y,
                  right_card.width - pad_x * 2.f, hdr_h},
        "Display & Video", 28.f, true);

    const Rectangle left_body{left_card.x + pad_x,
                              left_card.y + pad_y + hdr_h + 8.f,
                              left_card.width - pad_x * 2.f,
                              left_card.height - pad_y * 2.f - hdr_h - 14.f};
    const Rectangle right_body{right_card.x + pad_x,
                               right_card.y + pad_y + hdr_h + 8.f,
                               right_card.width - pad_x * 2.f,
                               right_card.height - pad_y * 2.f - hdr_h - 14.f};

    // Left column: 6 audio & general rows
    {
        auto [master_vol, music_vol, sfx_vol, ui_theme, resolution, language] =
            rect::hsplit<6>(left_body, 14);

        auto row_parts = [](Rectangle row) {
            const float label_w = row.width * 0.44f;
            const float gap = 14.f;
            const float ctrl_h = std::min(row.height, 36.f);
            const float ctrl_y = row.y + (row.height - ctrl_h) * 0.5f;
            return std::pair<Rectangle, Rectangle>{
                Rectangle{row.x, row.y, label_w, row.height},
                Rectangle{row.x + label_w + gap, ctrl_y,
                          row.width - label_w - gap, ctrl_h}};
        };

        {
            auto [label, control] = row_parts(master_vol);
            afterhours_ui::svg_text(
                ctx, root, 310, label,
                translation_lookup(
                    TranslatableString(strings::i18n::MASTER_VOLUME)),
                21.f);
            float val = Settings::get().data.master_volume;
            if (afterhours_ui::slider(ctx, root, 311, control, val)) {
                Settings::get().update_master_volume(val);
            }
        }

        {
            auto [label, control] = row_parts(music_vol);
            afterhours_ui::svg_text(
                ctx, root, 312, label,
                translation_lookup(
                    TranslatableString(strings::i18n::MUSIC_VOLUME)),
                21.f);
            float val = Settings::get().data.music_volume;
            if (afterhours_ui::slider(ctx, root, 313, control, val)) {
                Settings::get().update_music_volume(val);
            }
        }

        {
            auto [label, control] = row_parts(sfx_vol);
            afterhours_ui::svg_text(
                ctx, root, 314, label,
                translation_lookup(
                    TranslatableString(strings::i18n::SOUND_VOLUME)),
                21.f);
            float val = Settings::get().data.sound_volume;
            if (afterhours_ui::slider(ctx, root, 315, control, val)) {
                Settings::get().update_sound_volume(val);
            }
        }

        {
            auto [label, control] = row_parts(ui_theme);
            afterhours_ui::svg_text(
                ctx, root, 316, label,
                translation_lookup(TranslatableString(strings::i18n::THEME)),
                21.f);
            size_t idx = static_cast<size_t>(
                std::max(0, Settings::get().get_ui_theme_selected_index()));
            if (afterhours_ui::dropdown(
                    ctx, root, 317, control,
                    Settings::get().get_ui_theme_options(), idx)) {
                Settings::get().update_theme_from_index(static_cast<int>(idx));
            }
        }

        {
            auto [label, control] = row_parts(resolution);
            afterhours_ui::svg_text(
                ctx, root, 318, label,
                translation_lookup(
                    TranslatableString(strings::i18n::RESOLUTION)),
                21.f);
            size_t idx = static_cast<size_t>(
                std::max(0, Settings::get().get_current_resolution_index()));
            if (afterhours_ui::dropdown(ctx, root, 319, control,
                                        Settings::get().resolution_options(),
                                        idx)) {
                Settings::get().update_resolution_from_index(
                    static_cast<int>(idx));
            }
        }

        {
            auto [label, control] = row_parts(language);
            afterhours_ui::svg_text(
                ctx, root, 320, label,
                translation_lookup(TranslatableString(strings::i18n::LANGUAGE)),
                21.f);
            size_t idx = static_cast<size_t>(
                std::max(0, Settings::get().get_current_language_index()));
            if (afterhours_ui::dropdown(ctx, root, 321, control,
                                        Settings::get().language_options(),
                                        idx)) {
                Settings::get().update_language_from_index(
                    static_cast<int>(idx));
            }
        }
    }

    // Right column: 7 display & video checkboxes
    {
        auto [streamer, postprocessing, lighting, snapCamera, vsync, fullscreen,
              borderless] = rect::hsplit<7>(right_body, 12);

        auto check_parts = [](Rectangle row) {
            const float box_w = 56.f;
            const float box_h = std::min(row.height, 34.f);
            const float box_y = row.y + (row.height - box_h) * 0.5f;
            const float gap = 14.f;
            return std::pair<Rectangle, Rectangle>{
                Rectangle{row.x, row.y, row.width - box_w - gap, row.height},
                Rectangle{row.x + row.width - box_w, box_y, box_w, box_h}};
        };

        {
            auto [label, control] = check_parts(streamer);
            afterhours_ui::svg_text(
                ctx, root, 322, label,
                translation_lookup(
                    TranslatableString(strings::i18n::SHOW_SAFE_BOX)),
                21.f);
            bool val = Settings::get().data.show_streamer_safe_box;
            if (afterhours_ui::checkbox(ctx, root, 323, control, val)) {
                Settings::get().update_streamer_safe_box(val);
            }
        }

        {
            auto [label, control] = check_parts(postprocessing);
            afterhours_ui::svg_text(
                ctx, root, 324, label,
                translation_lookup(
                    TranslatableString(strings::i18n::ENABLE_PPS)),
                21.f);
            bool val = Settings::get().data.enable_postprocessing;
            if (afterhours_ui::checkbox(ctx, root, 325, control, val)) {
                Settings::get().update_post_processing_enabled(val);
            }
        }

        {
            auto [label, control] = check_parts(lighting);
            afterhours_ui::svg_text(
                ctx, root, 326, label,
                translation_lookup(
                    TranslatableString(strings::i18n::ENABLE_LIGHTING)),
                21.f);
            bool val = Settings::get().data.enable_lighting;
            if (afterhours_ui::checkbox(ctx, root, 327, control, val)) {
                Settings::get().update_lighting_enabled(val);
            }
        }

        {
            auto [label, control] = check_parts(snapCamera);
            afterhours_ui::svg_text(
                ctx, root, 328, label,
                translation_lookup(
                    TranslatableString(strings::i18n::SNAP_CAMERA)),
                21.f);
            bool val = Settings::get().data.snapCameraTo90;
            if (afterhours_ui::checkbox(ctx, root, 329, control, val)) {
                Settings::get().data.snapCameraTo90 = val;
            }
        }

        {
            auto [label, control] = check_parts(fullscreen);
            afterhours_ui::svg_text(
                ctx, root, 330, label,
                translation_lookup(
                    TranslatableString(strings::i18n::FULLSCREEN)),
                21.f);
            bool val = Settings::get().data.isFullscreen;
            if (afterhours_ui::checkbox(ctx, root, 331, control, val)) {
                Settings::get().update_fullscreen(val);
            }
        }

        {
            auto [label, control] = check_parts(borderless);
            afterhours_ui::svg_text(ctx, root, 332, label, "Borderless window",
                                    21.f);
            bool val = Settings::get().borderless_windowed;
            if (afterhours_ui::checkbox(ctx, root, 333, control, val)) {
                Settings::get().update_borderless_windowed(val);
            }
        }

        {
            auto [label, control] = check_parts(vsync);
            afterhours_ui::svg_text(
                ctx, root, 334, label,
                translation_lookup(
                    TranslatableString(strings::i18n::VSYNC_ENABLED)),
                21.f);
            bool val = Settings::get().data.vsync_enabled;
            if (afterhours_ui::checkbox(ctx, root, 335, control, val)) {
                Settings::get().data.vsync_enabled = val;
                if (Settings::get().data.vsync_enabled) {
                    raylib::SetWindowState(raylib::FLAG_VSYNC_HINT);
                    log_info("VSync enabled via settings UI");
                } else {
                    raylib::ClearWindowState(raylib::FLAG_VSYNC_HINT);
                    log_info("VSync disabled via settings UI");
                }
            }
        }
    }

    // Footer
    draw_footer(root, ctx, footer);
}

void SettingsLayer::onDraw(float dt) {
    if (MenuState::get().is_not(menu::State::Settings)) return;
    ext::clear_background(ui::UI_THEME.background);

    switch (activeWindow) {
        default:
        case ActiveWindow::Root:
            afterhours_ui::run_screen(
                dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
                    draw_base_screen(root, ctx, dt);
                });
            break;
        case ActiveWindow::KeyBindings:
            draw_keybinding_screen(dt);
            break;
    }
}

void SettingsLayer::draw_column(Rectangle column, int index, Rectangle screen) {
    // NOTE: we only draw the first N, each state only has N inputs
    // today but if you want all then use this

    constexpr int num_inputs = magic_enum::enum_count<InputName>();
    constexpr int num_per_col = 12;  // (int) (num_inputs / 2.f);

    auto key_rects_1 = rect::hsplit<num_per_col>(column, 15);

    const auto _get_label_for_key =
        [](menu::State state,
           InputName name) -> tl::expected<std::string, std::string> {
        const auto key = afterhours::input_ext::get_first_key(
            KeyMap::get_valid_inputs(state, name));
        if (!key.has_value())
            return tl::unexpected("input not used in this state");
        return afterhours::input_ext::name_for_input(key.value());
    };

    const auto _get_label_for_gamepad =
        [](menu::State state,
           InputName name) -> tl::expected<std::string, std::string> {
        const auto button = afterhours::input_ext::get_first_button(
            KeyMap::get_valid_inputs(state, name));
        if (!button.has_value())
            return tl::unexpected("input not used in this state");
        return afterhours::input_ext::name_for_input(button.value());
    };
    const auto _get_label =
        [=, *this](menu::State state,
                   InputName name) -> tl::expected<std::string, std::string> {
        switch (selected_input_type) {
            case Keyboard:
                return _get_label_for_key(state, name);
            case Gamepad:
                return _get_label_for_gamepad(state, name);
            case GamepadWithAxis:
                // TODO
                log_error("idk how to handle axis right now");
                break;
        }
        return tl::unexpected("input not used in this state");
    };

    const auto _get_icon_for_key =
        [](menu::State state,
           InputName name) -> tl::expected<std::string, std::string> {
        const auto key = afterhours::input_ext::get_first_key(
            KeyMap::get_valid_inputs(state, name));
        if (!key.has_value())
            return tl::unexpected("input not used in this state");
        auto icon = afterhours::input_ext::icon_for_input(key.value());
        if (icon.empty()) return tl::unexpected("icon not found");
        return icon;
    };

    const auto _get_icon_for_gamepad =
        [](menu::State state,
           InputName name) -> tl::expected<std::string, std::string> {
        const auto button = afterhours::input_ext::get_first_button(
            KeyMap::get_valid_inputs(state, name));
        if (!button.has_value())
            return tl::unexpected("input not used in this state");
        return afterhours::input_ext::icon_for_input(button.value());
    };

    const auto _get_icon =
        // TODO
        [=, *this](menu::State state,
                   InputName name) -> tl::expected<std::string, std::string> {
        switch (selected_input_type) {
            case Keyboard:
                return _get_icon_for_key(state, name);
            case Gamepad:
                return _get_icon_for_gamepad(state, name);
            case GamepadWithAxis:
                // TODO
                return tl::unexpected("input not used in this state");
        }
    };

    const auto _keys_for_state = [=, *this](
                                     menu::State state,
                                     std::array<Rectangle, num_per_col> rects,
                                     int starting_index = 0) {
        int rendering_index = 0;
        for (int i = starting_index; i < num_inputs; i++) {
            const auto kv = keyInputNames[i];

            bool has_icon = false;
            auto checkbox_content = _get_icon(state, kv.first);
            if (!checkbox_content.has_value()) {
                checkbox_content = _get_label(state, kv.first);
                if (!checkbox_content.has_value()) {
                    log_trace("{} => {}", kv.second, checkbox_content.error());
                    continue;
                }
            } else {
                has_icon = true;
            }

            // TODO we have more inptus than items in col
            // if we go
            if (rendering_index >= num_per_col) {
                continue;
            }

            auto [label, remap_button] =
                rect::vsplit<2>(rects[rendering_index], 10);

            rendering_index++;

            text(Widget{label},
                 TODO_TRANSLATE(util::space_between_caps(kv.second),
                                TodoReason::KeyName));

            if (auto result =
                    checkbox(Widget{remap_button},
                             CheckboxData{.content = checkbox_content.value(),
                                          .content_is_icon = has_icon});
                result) {
                // TODO disabling popup for now
                //
                /*
                key_binding_popup =
                    KeyBindingPopup{.capture_state =
                                        result.as<bool>()
                                            ? CaptureState::Capturing
                                            : CaptureState::Idle,
                                    .state = state,
                                    .input = kv.first};
                                    */
            }
        }
    };

    if (index == 0) {
        _keys_for_state(menu::State::UI, key_rects_1);
    } else if (index == 1) {
        _keys_for_state(menu::State::Game, key_rects_1, 1);
    }

    // TODO pressing UI keys when this popup is open still uses them

    if (key_binding_popup.is_capturing()) {
        auto [_t, middle, _b] = rect::hsplit<3>(screen);
        auto [_l, popup, _r] = rect::vsplit<3>(middle);
        if (auto windowresult = window(Widget{popup, -10}); windowresult) {
            auto [label, input] = rect::hsplit<2>(popup);

            text(Widget{label, windowresult.as<int>()},
                 TODO_TRANSLATE(util::space_between_caps(magic_enum::enum_name(
                                    key_binding_popup.input)),
                                TodoReason::KeyName));

            bool has_icon = false;
            auto input_descr =
                _get_icon(key_binding_popup.state, key_binding_popup.input);
            if (!input_descr.has_value()) {
                input_descr = _get_label(key_binding_popup.state,
                                         key_binding_popup.input);
            } else {
                has_icon = true;
            }

            if (input_descr.has_value()) {
                if (auto control_result = control_input_field(
                        Widget{input, windowresult.as<int>()},
                        TextfieldData{.content = input_descr.value(),
                                      .content_is_icon = has_icon});
                    control_result) {
                    KeyMap::get().set_mapping(key_binding_popup.state,
                                              key_binding_popup.input,
                                              control_result.as<AnyInput>());
                }
            }
        }
    }
}

void SettingsLayer::draw_keybinding_screen(float dt) {
    auto screen = Rectangle{0, 0, WIN_WF(), WIN_HF()};
    auto content = rect::tpad(screen, 20);

    auto [body, footer] = rect::hsplit(content, 80);

    // Keybinding columns still use legacy control_input_field (G-M06 in
    // afterhours_gaps.md: afterhours::ui has no keybind-capture widget yet).
    {
        begin(ui_context, dt);
        body = rect::bpad(body, 95);
        constexpr int num_cols = 2;
        auto columns = rect::vsplit<num_cols>(body);

        for (size_t i = 0; i < columns.size(); i++) {
            columns[i] = rect::hpad(columns[i], 10);
            draw_column(columns[i], (int) i, screen);
        }
        end();
    }

    // Footer buttons run on afterhours::ui
    afterhours_ui::run_screen(
        dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
            draw_footer(root, ctx, footer);
        });
}
