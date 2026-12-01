#pragma once

#include "../engine/layer.h"
#include "../engine/trie.h"
#include "../engine/ui/afterhours_ui.h"

using namespace ui;

// TODO add support for customizing keymap

// TODO is there a way to automatically build this UI based on the
// settings::data format?
// (though some settings probably dont need to show)

struct SettingsLayer : public Layer {
    enum ActiveWindow {
        Root = 0,
        KeyBindings = 1,
    } activeWindow = ActiveWindow::Root;

    enum class CaptureState : int { Idle = 0, Capturing = 1 };

    struct KeyBindingPopup {
        CaptureState capture_state = CaptureState::Idle;
        menu::State state = menu::State::UI;
        InputName input = InputName::Pause;

        [[nodiscard]] bool is_capturing() const {
            return capture_state == CaptureState::Capturing;
        }
    } key_binding_popup;

    InputType selected_input_type = InputType::Keyboard;

    Trie keyBindingTrie;
    std::array<std::pair<InputName, std::string_view>,
               magic_enum::enum_count<InputName>()>
        keyInputNames;
    std::vector<std::pair<InputName, AnyInputs>> keyInputValues;

    std::shared_ptr<ui::UIContext> ui_context;
    bool windowSizeDropdownState = false;
    int windowSizeDropdownIndex = 0;

    float fullscreen_debounce = 0.f;
    float fullscreen_debounce_reset = 0.100f;

    SettingsLayer() : Layer("Settings") {
        ui_context = std::make_shared<ui::UIContext>();

        keyInputNames = magic_enum::enum_entries<InputName>();
        for (const auto& kv : keyInputNames) {
            keyBindingTrie.add(std::string(kv.second));
            keyInputValues.push_back(std::make_pair(
                kv.first,
                KeyMap::get_valid_inputs(menu::State::Game, kv.first)));
        }
    }

    virtual ~SettingsLayer() {
        // also write the keymap on exit
        Preload::get().write_keymap();
    }

    void handleInput();
    virtual void onUpdate(float dt) override;

    void save_and_exit();
    void exit_without_save();

    void draw_footer(afterhours::Entity& root, afterhours_ui::Context& ctx,
                     Rectangle footer);
    void draw_base_screen(afterhours::Entity& root, afterhours_ui::Context& ctx,
                          float);

    virtual void onDraw(float dt) override;

    void draw_column(Rectangle column, int index, Rectangle screen);
    void draw_keybinding_screen(float dt);
};
