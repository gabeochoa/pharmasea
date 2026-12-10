#pragma once

#include <afterhours/src/plugins/json.h>

#include "../engine/assert.h"
#include "../engine/keymap.h"
#include "../input_mapping_persistence.h"

namespace tests {

inline void test_keymap_json() {
    // 1. KeyMap full-map round-trip (covers Keyboard, Gamepad, and
    //    GamepadAxisWithDir variants plus numeric enum encoding).
    auto& km = KeyMap::get();
    afterhours::Json original = km.serializeFullMap();
    VALIDATE(original.is_object() && !original.empty(),
             "serializeFullMap should produce a non-empty JSON object");

    std::string dumped = original.dump(4);
    afterhours::Json reparsed = afterhours::Json::parse(dumped);
    km.deserializeFullMap(reparsed);
    afterhours::Json after_roundtrip = km.serializeFullMap();
    VALIDATE(after_roundtrip == original,
             "KeyMap JSON round-trip should preserve all bindings");

    // 2. Layered input-mapping persistence round-trip + legacy fallback.
    afterhours::ProvidesLayeredInputMapping<menu::State> src;
    const int action_fwd = static_cast<int>(InputName::PlayerForward);
    const int action_back = static_cast<int>(InputName::PlayerBack);
    src.layers[menu::State::Game][action_fwd] = {
        afterhours::input::KeyCode{raylib::KEY_W},
        afterhours::input::GamepadButton{
            raylib::GAMEPAD_BUTTON_LEFT_FACE_UP},
    };
    src.layers[menu::State::Game][action_back] = {
        afterhours::input::GamepadAxisWithDir{raylib::GAMEPAD_AXIS_LEFT_Y, 1},
    };

    afterhours::Json encoded = game::serialize_input_mappings(src);
    afterhours::Json decoded_json = afterhours::Json::parse(encoded.dump(2));

    afterhours::ProvidesLayeredInputMapping<menu::State> dst;
    game::deserialize_input_mappings(dst, decoded_json);
    VALIDATE(dst.layers[menu::State::Game][action_fwd].size() == 2,
             "layered input round-trip should keep both forward bindings");
    VALIDATE(dst.layers[menu::State::Game][action_back].size() == 1,
             "layered input round-trip should keep axis binding");

    // Legacy {type, value} object fallback in game::json_to_anyinput.
    afterhours::Json legacy_key =
        afterhours::Json::parse(R"({"type":"key","value":87})");
    auto decoded_key = game::json_to_anyinput(legacy_key);
    VALIDATE(std::holds_alternative<afterhours::input::KeyChord>(decoded_key) &&
                 std::get<afterhours::input::KeyChord>(decoded_key).key == 87,
             "legacy key JSON object should decode to KeyChord(87)");

    afterhours::Json legacy_axis =
        afterhours::Json::parse(R"({"type":"axis","axis":1,"dir":-1})");
    auto decoded_axis = game::json_to_anyinput(legacy_axis);
    VALIDATE(
        std::holds_alternative<afterhours::input::GamepadAxisWithDir>(
            decoded_axis) &&
            std::get<afterhours::input::GamepadAxisWithDir>(decoded_axis)
                    .dir == -1,
        "legacy axis JSON object should decode to GamepadAxisWithDir");
}

}  // namespace tests
