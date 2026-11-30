#pragma once

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "raylib.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wshadow"
#include "afterhours/src/drawing_helpers.h"
#include "afterhours/src/plugins/e2e_testing/e2e_testing.h"
#include "afterhours/src/plugins/e2e_testing/perf_commands.h"
#include "afterhours/src/plugins/e2e_testing/state_commands.h"
#include "afterhours/src/plugins/settings_table.h"
#pragma GCC diagnostic pop
#include "../../client_server_comm.h"
#include "../../components/can_hold_item.h"
#include "../../components/can_order_drink.h"
#include "../../components/has_day_night_timer.h"
#include "../../components/has_load_save_mode.h"
#include "../../components/is_ai_controlled.h"
#include "../../components/is_bank.h"
#include "../../components/is_progression_manager.h"
#include "../../components/is_round_settings_manager.h"
#include "../../components/is_customer.h"
#include "../../components/is_drink.h"
#include "../../components/is_floor_marker.h"
#include "../../components/is_store_spawned.h"
#include "../../components/is_trigger_area.h"
#include "../../components/model_renderer.h"
#include "../../building_locations.h"
#include "../../entities/entity_query.h"
#include "../../globals.h"
#include "../../network/network.h"
#include "../../save_game/save_game.h"
#include "../app.h"
#include "../log.h"
#include "../runtime_globals.h"
#include "../settings.h"
#include "../statemanager.h"
#include "../toastmanager.h"
#include "../../libraries/model_library.h"
#include "../../system/core/system_manager.h"
#include "../../system/rendering/rendering_system.h"

namespace e2e_manager {

namespace {

namespace testing = afterhours::testing;
namespace fs = std::filesystem;

testing::E2ERunner runner;
afterhours::SystemManager pack;
bool pack_ready = false;
bool active = false;
bool finish_handled = false;
std::string current_script;

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}

bool is_op(const std::string& s) {
    return s == "==" || s == "=" || s == "!=" || s == ">=" || s == "<=" ||
           s == ">" || s == "<";
}

bool apply_op(const std::string& op, long actual, long expected) {
    if (op == "==" || op == "=") return actual == expected;
    if (op == "!=") return actual != expected;
    if (op == ">=") return actual >= expected;
    if (op == "<=") return actual <= expected;
    if (op == ">") return actual > expected;
    if (op == "<") return actual < expected;
    return false;
}

bool parse_op_count(const std::vector<std::string>& args, size_t start,
                    std::string& op, long& count) {
    op = "==";
    size_t i = start;
    if (i < args.size() && is_op(args[i])) {
        op = args[i];
        i++;
    }
    if (i >= args.size()) return false;
    try {
        count = std::stol(args[i]);
    } catch (...) {
        return false;
    }
    return true;
}

struct EvalResult {
    bool pass = false;
    bool malformed = false;
    std::string message;
};

const std::vector<afterhours::SettingField<settings::Data>>&
setting_table() {
    static const std::vector<afterhours::SettingField<settings::Data>> fields =
        afterhours::settings_fields<settings::Data>(
            afterhours::setting_field("username", &settings::Data::username),
            afterhours::setting_field("lang_name", &settings::Data::lang_name),
            afterhours::setting_field("master_volume",
                                      &settings::Data::master_volume),
            afterhours::setting_field("music_volume",
                                      &settings::Data::music_volume),
            afterhours::setting_field("sound_volume",
                                      &settings::Data::sound_volume),
            afterhours::setting_field("vsync_enabled",
                                      &settings::Data::vsync_enabled),
            afterhours::setting_field("enable_postprocessing",
                                      &settings::Data::enable_postprocessing),
            afterhours::setting_field("enable_lighting",
                                      &settings::Data::enable_lighting),
            afterhours::setting_field("isFullscreen",
                                      &settings::Data::isFullscreen));
    return fields;
}

EvalResult mismatch(std::string msg) {
    return EvalResult{.pass = false, .malformed = false, .message = msg};
}
EvalResult malformed(std::string msg) {
    return EvalResult{.pass = false, .malformed = true, .message = msg};
}
EvalResult passed() { return EvalResult{.pass = true}; }

EvalResult eval_expect(testing::PendingE2ECommand& cmd) {
    if (cmd.name == "expect_menu_state") {
        if (cmd.args.empty())
            return malformed("expect_menu_state requires a state name");
        std::string actual = std::string(MenuState::get().tostring());
        if (actual == cmd.args[0]) return passed();
        return mismatch("expected menu state " + cmd.args[0] + " but was " +
                        actual);
    }
    if (cmd.name == "expect_game_state") {
        if (cmd.args.empty())
            return malformed("expect_game_state requires a state name");
        std::string actual = std::string(GameState::get().tostring());
        if (actual == cmd.args[0]) return passed();
        return mismatch("expected game state " + cmd.args[0] + " but was " +
                        actual);
    }
    if (cmd.name == "expect_day") {
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 0, op, expected))
            return malformed("expect_day requires [op] <n>");
        OptEntity e = EQ().whereHasComponent<HasDayNightTimer>().gen_first();
        if (!e.valid()) return mismatch("no HasDayNightTimer entity");
        long actual = e->get<HasDayNightTimer>().days_passed();
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected day " + op + " " +
                        std::to_string(expected) + " but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_phase") {
        if (cmd.args.empty()) return malformed("expect_phase requires day|night");
        OptEntity e = EQ().whereHasComponent<HasDayNightTimer>().gen_first();
        if (!e.valid()) return mismatch("no HasDayNightTimer entity");
        const HasDayNightTimer& t = e->get<HasDayNightTimer>();
        std::string want = to_lower(cmd.args[0]);
        if (want != "day" && want != "night")
            return malformed("expect_phase requires day|night");
        bool is_day_phase = t.is_bar_closed();
        if (want == "day" && is_day_phase) return passed();
        if (want == "night" && !is_day_phase) return passed();
        return mismatch(std::string("expected phase ") + want + " but was " +
                        (is_day_phase ? "day" : "night"));
    }
    if (cmd.name == "expect_entity") {
        if (cmd.args.empty()) return malformed("expect_entity requires a set name");
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 1, op, expected))
            return malformed("expect_entity requires <Set> [op] <count>");
        std::string set_name = to_lower(cmd.args[0]);
        long actual = -1;
        if (set_name == "customer" || set_name == "customers") {
            actual = static_cast<long>(
                EQ().whereHasComponent<IsCustomer>().gen().size());
        } else if (set_name == "drink" || set_name == "drinks") {
            actual = static_cast<long>(
                EQ().whereHasComponent<IsDrink>().gen().size());
        } else if (set_name == "furniture") {
            actual = static_cast<long>(
                EQ().whereHasComponent<CanHoldItem>().gen().size());
        } else if (set_name == "player" || set_name == "players") {
            actual = static_cast<long>(
                EQ().whereType(EntityType::Player).gen().size());
        } else {
            return malformed("unknown entity set '" + cmd.args[0] +
                             "' (want Customer|Drink|Furniture|Player)");
        }
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected " + cmd.args[0] + " count " + op + " " +
                        std::to_string(expected) + " but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_modeltest") {
        // Top-level museum exhibits in the ModelTest building:
        // furniture (CanHoldItem) plus the two held-item-less
        // exhibits, Face and Vomit. Held drinks/items on tables
        // and the BackToLobby trigger area are not counted.
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 0, op, expected))
            return malformed("expect_modeltest requires [op] <count>");
        long actual = 0;
        RefEntities ents = EQ().getAllInRange(MODEL_TEST_BUILDING.min(),
                                             MODEL_TEST_BUILDING.max());
        for (Entity& e : ents) {
            // Face has no CanHoldItem; FastForward removes its
            // CanHoldItem in make_fast_forward(); HandTruck has
            // CanHoldFurniture instead of CanHoldItem.
            if (!e.is_missing<CanHoldItem>() ||
                e.hasTag(EntityType::Face) ||
                e.hasTag(EntityType::Vomit) ||
                e.hasTag(EntityType::FastForward) ||
                e.hasTag(EntityType::HandTruck))
                actual++;
        }
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected modeltest exhibits " + op + " " +
                        std::to_string(expected) + " but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_toasts_drawn") {
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 0, op, expected))
            return malformed("expect_toasts_drawn requires [op] <count>");
        long actual = static_cast<long>(TOASTS_DRAWN_LAST_FRAME);
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected toasts drawn " + op + " " +
                        std::to_string(expected) + " but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_world_labels") {
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 0, op, expected))
            return malformed("expect_world_labels requires [op] <count>");
        long actual = static_cast<long>(
            system_manager::g_world_labels_drawn_last);
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected world labels drawn " + op + " " +
                        std::to_string(expected) + " but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_models_loaded") {
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 0, op, expected))
            return malformed("expect_models_loaded requires [op] <count>");
        long actual =
            ENABLE_MODELS ? static_cast<long>(ModelLibrary::get().size()) : 0;
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected models loaded " + op + " " +
                        std::to_string(expected) + " but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_order") {
        if (cmd.args.size() < 2)
            return malformed("expect_order requires <State> [op] <count>");
        std::string want = cmd.args[0];
        CanOrderDrink::OrderState state;
        if (want == "NeedsReset") {
            state = CanOrderDrink::OrderState::NeedsReset;
        } else if (want == "Ordering") {
            state = CanOrderDrink::OrderState::Ordering;
        } else if (want == "DrinkingNow") {
            state = CanOrderDrink::OrderState::DrinkingNow;
        } else if (want == "DoneDrinking") {
            state = CanOrderDrink::OrderState::DoneDrinking;
        } else {
            return malformed("unknown order state '" + want + "'");
        }
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 1, op, expected))
            return malformed("expect_order requires <State> [op] <count>");
        long actual = 0;
        RefEntities ents = EQ().whereHasComponent<CanOrderDrink>().gen();
        for (Entity& e : ents) {
            if (e.get<CanOrderDrink>().order_state == state) actual++;
        }
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected " + std::to_string(expected) +
                        " customers in " + want + " (" + op + ") but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_served") {
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 0, op, expected))
            return malformed("expect_served requires [op] <count>");
        long actual = 0;
        RefEntities ents = EQ(SystemManager::get().oldAll)
                               .whereHasComponent<CanOrderDrink>()
                               .gen();
        if (ents.empty()) {
            ents = EQ().whereHasComponent<CanOrderDrink>().gen();
        }
        for (Entity& e : ents) {
            if (e.get<CanOrderDrink>().num_drinks_drank() > 0) actual++;
        }
        static long served_high_water = 0;
        if (actual > served_high_water) served_high_water = actual;
        actual = served_high_water;
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected served customers " + op + " " +
                        std::to_string(expected) + " but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_drinks" || cmd.name == "expect_upgrades") {
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 0, op, expected))
            return malformed(cmd.name + " requires [op] <count>");
        OptEntity sophie = EQ().whereType(EntityType::Sophie).gen_first();
        if (!sophie.valid()) return mismatch("no Sophie entity");
        long actual = 0;
        if (cmd.name == "expect_drinks") {
            if (!sophie->has<IsProgressionManager>())
                return mismatch("Sophie missing IsProgressionManager");
            actual = static_cast<long>(
                sophie->get<IsProgressionManager>().enabled_drinks().count());
        } else {
            if (!sophie->has<IsRoundSettingsManager>())
                return mismatch("Sophie missing IsRoundSettingsManager");
            actual = static_cast<long>(
                sophie->get<IsRoundSettingsManager>()
                    .config.num_unique_upgrades_unlocked());
        }
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected " + cmd.name + " " + op + " " +
                        std::to_string(expected) + " but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_money" || cmd.name == "expect_cart" ||
        cmd.name == "expect_withdrawals") {
        std::string op;
        long expected = 0;
        if (!parse_op_count(cmd.args, 0, op, expected))
            return malformed(cmd.name + " requires [op] <amount>");
        OptEntity e = EQ().whereHasComponent<IsBank>().gen_first();
        if (!e.valid()) return mismatch("no IsBank entity");
        const IsBank& bank = e->get<IsBank>();
        long actual = 0;
        if (cmd.name == "expect_money") {
            actual = bank.balance();
        } else if (cmd.name == "expect_cart") {
            actual = bank.cart();
        } else {
            for (const IsBank::Transaction& t : bank.get_transactions()) {
                if (t.amount < 0) actual++;
            }
        }
        if (apply_op(op, actual, expected)) return passed();
        return mismatch("expected " + cmd.name + " " + op + " " +
                        std::to_string(expected) + " but was " +
                        std::to_string(actual));
    }
    if (cmd.name == "expect_save_slot") {
        if (cmd.args.empty())
            return malformed("expect_save_slot requires a slot number");
        int slot = 0;
        try {
            slot = std::stoi(cmd.args[0]);
        } catch (...) {
            return malformed("expect_save_slot needs a number");
        }
        std::optional<save_game::SaveGameHeader> header =
            save_game::SaveGameManager::read_header(
                save_game::SaveGameManager::slot_path(slot));
        if (header.has_value()) return passed();
        return mismatch("no valid save header in slot " + cmd.args[0] +
                        " yet");
    }
    if (cmd.name == "expect_no_save_slot") {
        if (cmd.args.empty())
            return malformed("expect_no_save_slot requires a slot number");
        int slot = 0;
        try {
            slot = std::stoi(cmd.args[0]);
        } catch (...) {
            return malformed("expect_no_save_slot needs a number");
        }
        std::optional<save_game::SaveGameHeader> header =
            save_game::SaveGameManager::read_header(
                save_game::SaveGameManager::slot_path(slot));
        if (!header.has_value()) return passed();
        return mismatch("slot " + cmd.args[0] + " still has a valid save");
    }
    if (cmd.name == "expect_delete_mode") {
        if (cmd.args.empty())
            return malformed("expect_delete_mode requires on|off");
        std::string want = to_lower(cmd.args[0]);
        if (want != "on" && want != "off")
            return malformed("expect_delete_mode requires on|off");
        OptEntity e = EQ().whereHasComponent<HasLoadSaveMode>().gen_first();
        if (!e.valid()) return mismatch("no HasLoadSaveMode entity");
        bool actual = e->get<HasLoadSaveMode>().is_delete_mode();
        if (actual == (want == "on")) return passed();
        return mismatch("expected delete mode " + want + " but was " +
                        (actual ? "on" : "off"));
    }
    if (cmd.name == "expect_furniture_near") {
        if (cmd.args.size() < 2)
            return malformed("expect_furniture_near requires <x> <z>");
        float tx = 0.f;
        float tz = 0.f;
        try {
            tx = std::stof(cmd.args[0]);
            tz = std::stof(cmd.args[1]);
        } catch (...) {
            return malformed("expect_furniture_near needs numbers");
        }
        RefEntities ents = EQ().whereHasComponent<CanHoldItem>().gen();
        for (Entity& e : ents) {
            vec2 pos = e.get<Transform>().as2();
            float dx = pos.x - tx;
            float dz = pos.y - tz;
            if (dx * dx + dz * dz <= 2.5f * 2.5f) return passed();
        }
        return mismatch("no furniture within 2.5 of (" + cmd.args[0] +
                        ", " + cmd.args[1] + ")");
    }
    if (cmd.name == "expect_setting") {
        if (cmd.args.size() < 2)
            return malformed("expect_setting requires <field> <value>");
        const std::string& field_name = cmd.args[0];
        const auto* field =
            afterhours::find_setting(setting_table(), field_name);
        if (!field)
            return malformed("unknown setting field '" + field_name + "'");
        const settings::Data& d = Settings::get().data;
        settings::Data probe = d;
        std::string err;
        if (!field->set_string(probe, cmd.args[1], err)) {
            return malformed(err);
        }
        const std::string expected = field->to_string(probe);
        const std::string actual = field->to_string(d);
        if (field->kind == afterhours::SettingKind::Float) {
            if (std::fabs(std::stof(actual) - std::stof(expected)) < 0.001f)
                return passed();
        } else if (actual == expected) {
            return passed();
        }
        return mismatch("expected setting " + field_name + " == " + expected +
                        " but was " + actual);
    }
    return malformed("unknown expect command '" + cmd.name + "'");
}

void handle_expect(testing::PendingE2ECommand& cmd) {
    EvalResult r = eval_expect(cmd);
    if (r.pass) {
        cmd.consume();
    } else if (r.malformed) {
        cmd.fail(r.message);
    } else {
        cmd.retry_with(r.message);
    }
}

bool capture_png_to(const fs::path& out) {
    // AH-11: one upstream readback (unflipped texture, flip baked in)
    // instead of LoadImageFromTexture + a manual vertical flip.
    const auto capture = afterhours::read_texture_rgba(
        App::get().get_main_texture(), std::nullopt, true);
    if (!capture) return false;
    raylib::Image image{};
    image.data = const_cast<void*>(
        static_cast<const void*>(capture->pixels.data()));
    image.width = capture->width;
    image.height = capture->height;
    image.mipmaps = 1;
    image.format = raylib::PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    int file_size = 0;
    unsigned char* png_data =
        raylib::ExportImageToMemory(image, ".png", &file_size);
    // Do not UnloadImage: the pixels are owned by `capture`, which
    // lives until after the export above.
    if (png_data == nullptr || file_size <= 0) return false;
    std::ofstream file(out, std::ios::binary);
    if (!file.is_open()) {
        raylib::MemFree(png_data);
        return false;
    }
    file.write(reinterpret_cast<const char*>(png_data), file_size);
    raylib::MemFree(png_data);
    return file.good();
}

fs::path script_dir() {
    if (current_script.empty()) return fs::path("tests/e2e");
    fs::path p(current_script);
    return p.has_parent_path() ? p.parent_path() : fs::path("tests/e2e");
}

struct WalkState {
    bool running = false;
    vec2 target{0.f, 0.f};
    float elapsed = 0.f;
    float timeout_s = 30.f;
    float arrival_radius = 0.45f;
    int line = -1;
};
WalkState walk_state;

int key_code(const std::string& name) {
    return afterhours::key_from_name(name);
}

void set_move_key(const char* name, bool down) {
    int code = key_code(name);
    if (code <= 0) return;
    if (down) {
        testing::input_injector::set_key_down(code);
    } else {
        testing::input_injector::set_key_up(code);
    }
}

void release_move_keys() {
    set_move_key("W", false);
    set_move_key("A", false);
    set_move_key("S", false);
    set_move_key("D", false);
}

void register_custom_commands(afterhours::SystemManager& sm) {
    testing::register_command(sm, "key",
                              [](testing::PendingE2ECommand& cmd) {
        if (cmd.args.empty()) {
            cmd.fail("key requires a key name");
            return;
        }
        int code = afterhours::key_from_name(cmd.args[0]);
        if (code == 0) {
            cmd.fail("unknown key '" + cmd.args[0] + "'");
            return;
        }
        testing::input_injector::set_key_down(code);
        log_info("e2e: key {} (code {})", cmd.args[0], code);
        cmd.consume();
    });


    auto expect = [](testing::PendingE2ECommand& cmd) { handle_expect(cmd); };
    // AH-15: prove the runner knows which script is running, via the
    // new current_script() API (index/path/stem name).
    testing::register_command(
        sm, "expect_script", [](testing::PendingE2ECommand& cmd) {
            if (cmd.args.empty()) {
                cmd.fail("expect_script requires a script stem name");
                return;
            }
            const auto info = runner.current_script();
            if (!info) {
                cmd.fail("expect_script: no current script");
                return;
            }
            if (info->name == cmd.args[0]) {
                cmd.consume();
            } else {
                cmd.retry_with("expected script '" + cmd.args[0] +
                               "', running '" + info->name + "'");
            }
        });
    testing::register_command(sm, "expect_menu_state", expect);
    testing::register_command(sm, "expect_game_state", expect);
    testing::register_command(sm, "expect_day", expect);
    testing::register_command(sm, "expect_phase", expect);
    testing::register_command(sm, "expect_entity", expect);
    testing::register_command(sm, "expect_modeltest", expect);
    testing::register_command(sm, "expect_toasts_drawn", expect);
    testing::register_command(sm, "expect_world_labels", expect);
    testing::register_command(sm, "expect_models_loaded", expect);
    testing::register_command(sm, "expect_order", expect);
    testing::register_command(sm, "expect_served", expect);
    testing::register_command(sm, "expect_drinks", expect);
    testing::register_command(sm, "expect_upgrades", expect);
    testing::register_command(sm, "expect_money", expect);
    testing::register_command(sm, "expect_cart", expect);
    testing::register_command(sm, "expect_withdrawals", expect);
    testing::register_command(sm, "expect_save_slot", expect);
    testing::register_command(sm, "expect_no_save_slot", expect);
    testing::register_command(sm, "expect_delete_mode", expect);
    testing::register_command(sm, "expect_furniture_near", expect);
    testing::register_command(sm, "expect_setting", expect);

    testing::register_command(
        sm, "walk_to", [](testing::PendingE2ECommand& cmd) {
            if (cmd.args.size() < 2) {
                cmd.fail("walk_to requires <x> <z> [timeout_s] "
                         "[arrival_radius]");
                return;
            }
            if (!walk_state.running || walk_state.line != cmd.line_number) {
                try {
                    walk_state.target = vec2{std::stof(cmd.args[0]),
                                             std::stof(cmd.args[1])};
                } catch (...) {
                    cmd.fail("walk_to needs numeric coordinates");
                    return;
                }
                walk_state.timeout_s = 3600.f;
                walk_state.arrival_radius = 0.45f;
                if (cmd.args.size() >= 3) {
                    try {
                        walk_state.timeout_s = std::stof(cmd.args[2]);
                    } catch (...) {
                    }
                }
                // Optional arrival radius: collision can hold the
                // player ~0.5-1.0 tiles short of a point in a 1-tile
                // corridor between furniture rows; a 1.0 radius still
                // frames the exhibit for a screenshot.
                if (cmd.args.size() >= 4) {
                    try {
                        walk_state.arrival_radius =
                            std::stof(cmd.args[3]);
                    } catch (...) {
                    }
                }
                walk_state.elapsed = 0.f;
                walk_state.line = cmd.line_number;
                walk_state.running = true;
            }
            Map* map = globals::world_map();
            if (!map || map->local_players_NOT_SERIALIZED.empty()) {
                walk_state.running = false;
                release_move_keys();
                cmd.fail("walk_to found no local player");
                return;
            }
            Entity& player = *map->local_players_NOT_SERIALIZED[0];
            vec2 pos = player.get<Transform>().as2();
            float dx = walk_state.target.x - pos.x;
            float dz = walk_state.target.y - pos.y;
            float dist = std::sqrt(dx * dx + dz * dz);
            if (dist < walk_state.arrival_radius) {
                release_move_keys();
                walk_state.running = false;
                log_info("e2e: walk_to arrived at ({:.1f}, {:.1f})", pos.x,
                         pos.y);
                cmd.consume();
                return;
            }
            float deadline = walk_state.timeout_s;
            if (cmd.wait_until_seconds > 0.f) {
                deadline = std::min(deadline, cmd.wait_until_seconds);
            }
            walk_state.elapsed += 1.f / 60.f;
            if (walk_state.elapsed >= deadline) {
                release_move_keys();
                walk_state.running = false;
                cmd.fail("walk_to timed out at (" + std::to_string(pos.x) +
                         ", " + std::to_string(pos.y) + ")");
                return;
            }
            set_move_key("D", dx > 0.3f);
            set_move_key("A", dx < -0.3f);
            set_move_key("S", dz > 0.3f);
            set_move_key("W", dz < -0.3f);
            cmd.retry_with("walking to (" + cmd.args[0] + ", " +
                           cmd.args[1] + ")");
        });

    testing::register_command(
        sm, "expect_debug", [](testing::PendingE2ECommand& cmd) {
            bool want = cmd.args.empty() || cmd.args[0] != "false";
            bool actual = globals::debug_ui_enabled();
            if (actual == want) {
                cmd.consume();
            } else {
                cmd.retry_with(std::string("expected debug_ui ") +
                               (want ? "on" : "off"));
            }
        });

    testing::register_command(
        sm, "ffwd_phase", [](testing::PendingE2ECommand& cmd) {
            static bool running = false;
            static float elapsed = 0.f;
            static int line = -1;
            if (cmd.args.empty()) {
                cmd.fail("ffwd_phase requires day|night");
                return;
            }
            std::string want = to_lower(cmd.args[0]);
            if (want != "day" && want != "night") {
                cmd.fail("ffwd_phase requires day|night");
                return;
            }
            if (!running || line != cmd.line_number) {
                running = true;
                elapsed = 0.f;
                line = cmd.line_number;
            }
            auto release = []() {
                int code = afterhours::key_from_name("R");
                if (code > 0) testing::input_injector::set_key_up(code);
            };
            OptEntity e =
                EQ().whereHasComponent<HasDayNightTimer>().gen_first();
            if (!e.valid()) {
                running = false;
                release();
                cmd.fail("ffwd_phase found no HasDayNightTimer entity");
                return;
            }
            const HasDayNightTimer& t = e->get<HasDayNightTimer>();
            bool is_day_phase = t.is_bar_closed();
            if ((want == "day" && is_day_phase) ||
                (want == "night" && !is_day_phase)) {
                running = false;
                release();
                cmd.consume();
                return;
            }
            float deadline = cmd.wait_until_seconds > 0.f
                                 ? cmd.wait_until_seconds * 0.95f
                                 : 300.f;
            elapsed += 1.f / 60.f;
            if (elapsed >= deadline) {
                running = false;
                release();
                cmd.fail("ffwd_phase timed out waiting for " + want);
                return;
            }
            int code = afterhours::key_from_name("R");
            if (code > 0) testing::input_injector::set_key_down(code);
            cmd.retry_with("fast-forwarding to " + want);
        });

    testing::register_command(
        sm, "save_slot", [](testing::PendingE2ECommand& cmd) {
            if (cmd.args.empty()) {
                cmd.fail("save_slot requires a slot number");
                return;
            }
            int slot = 0;
            try {
                slot = std::stoi(cmd.args[0]);
            } catch (...) {
                cmd.fail("save_slot needs a number");
                return;
            }
            if (!network_info || !network_info->client) {
                cmd.fail("save_slot requires an active network client");
                return;
            }
            network_info->client->send_save_slot_request(slot);
            log_info("e2e: queued save_slot {} request", slot);
            cmd.consume();
        });

    testing::register_command(
        sm, "set_setting", [](testing::PendingE2ECommand& cmd) {
            if (cmd.args.size() < 2) {
                cmd.fail("set_setting requires <field> <value>");
                return;
            }
            const auto* field =
                afterhours::find_setting(setting_table(), cmd.args[0]);
            if (!field) {
                cmd.fail("unknown setting field '" + cmd.args[0] + "'");
                return;
            }
            std::string err;
            if (!field->set_string(Settings::get().data, cmd.args[1], err)) {
                cmd.fail(err);
                return;
            }
            cmd.consume();
        });

    testing::register_command(sm, "save_settings",
                              [](testing::PendingE2ECommand& cmd) {
                                  Settings::get().write_save_file();
                                  cmd.consume();
                              });
    testing::register_command(sm, "reload_settings",
                              [](testing::PendingE2ECommand& cmd) {
                                  Settings::get().load_save_file();
                                  cmd.consume();
                              });
    testing::register_command(sm, "stop_bypass",
                              [](testing::PendingE2ECommand& cmd) {
                                  BYPASS_MENU = false;
                                  cmd.consume();
                              });
    testing::register_command(sm, "push_toast",
                              [](testing::PendingE2ECommand& cmd) {
                                  if (cmd.args.size() < 2) {
                                      cmd.fail(
                                          "push_toast requires <info|warning|error> <text>");
                                      return;
                                  }
                                  AnnouncementType t = AnnouncementType::Message;
                                  const std::string kind = to_lower(cmd.args[0]);
                                  if (kind == "warning" || kind == "warn") {
                                      t = AnnouncementType::Warning;
                                  } else if (kind == "error" || kind == "err") {
                                      t = AnnouncementType::Error;
                                  }
                                  std::string msg;
                                  for (size_t i = 1; i < cmd.args.size(); ++i) {
                                      if (i > 1) msg += ' ';
                                      msg += cmd.args[i];
                                  }
                                  TOASTS.push_back({.msg = msg,
                                                    .type = t,
                                                    .timeToShow = 5.f});
                                  cmd.consume();
                              });
}

void register_diagnostics(afterhours::SystemManager& sm) {
    testing::register_command(sm, "whereami",
                              [](testing::PendingE2ECommand& cmd) {
        Map* map = globals::world_map();
        if (map && !map->local_players_NOT_SERIALIZED.empty()) {
            Entity& player = *map->local_players_NOT_SERIALIZED[0];
            vec2 pos = player.get<Transform>().as2();
            std::string facing = std::string(magic_enum::enum_name(
                player.get<Transform>().face_direction()));
            fmt::print(stderr,
                       "whereami: player at ({:.2f}, {:.2f}) facing {}\n",
                       pos.x, pos.y, facing);
        } else {
            log_warn("e2e: whereami found no local player");
        }
        cmd.consume();
    });

    testing::register_command(sm, "whereami_server",
                              [](testing::PendingE2ECommand& cmd) {
        RefEntities players =
            EQ(SystemManager::get().oldAll).whereType(EntityType::Player).gen();
        for (Entity& p : players) {
            vec2 pos = p.get<Transform>().as2();
            std::string facing = std::string(
                magic_enum::enum_name(p.get<Transform>().face_direction()));
            fmt::print(stderr,
                       "whereami_server: player at ({:.2f}, {:.2f}) facing "
                       "{}\n",
                       pos.x, pos.y, facing);
        }
        if (players.empty()) {
            fmt::print(stderr, "whereami_server: no server players\n");
        }
        cmd.consume();
    });

    testing::register_command(sm, "orders",
                              [](testing::PendingE2ECommand& cmd) {
        RefEntities ents = EQ().whereHasComponent<CanOrderDrink>().gen();
        for (Entity& e : ents) {
            const CanOrderDrink& cod = e.get<CanOrderDrink>();
            std::string ai = "?";
            if (e.has<IsAIControlled>()) {
                ai = std::string(
                    magic_enum::enum_name(
                        e.get<IsAIControlled>().state_value()));
            }
            fmt::print(stderr, "order: drink={} state={} ai={} drank={}\n",
                       magic_enum::enum_name(cod.order()),
                       magic_enum::enum_name(cod.order_state), ai,
                       cod.num_drinks_drank());
        }
        cmd.consume();
    });

    testing::register_command(sm, "holding",
                              [](testing::PendingE2ECommand& cmd) {
        Map* map = globals::world_map();
        Entity* found = nullptr;
        if (map) {
            for (std::shared_ptr<Entity>& p :
                 map->local_players_NOT_SERIALIZED) {
                if (p && !p->is_missing<CanHoldItem>() &&
                    p->get<CanHoldItem>().item().valid()) {
                    found = p.get();
                    break;
                }
            }
            if (!found) {
                for (std::shared_ptr<Entity>& p :
                     map->remote_players_NOT_SERIALIZED) {
                    if (p && !p->is_missing<CanHoldItem>() &&
                        p->get<CanHoldItem>().item().valid()) {
                        found = p.get();
                        break;
                    }
                }
            }
        }
        if (!found) {
            RefEntities players = EQ().whereType(EntityType::Player).gen();
            for (Entity& p : players) {
                if (!p.is_missing<CanHoldItem>() &&
                    p.get<CanHoldItem>().item().valid()) {
                    found = &p;
                    break;
                }
            }
        }
        if (!found) {
            fmt::print(stderr, "holding: <empty>\n");
            cmd.consume();
            return;
        }
        Entity& item = found->get<CanHoldItem>().item().asE();
        std::string label = "Unknown";
        for (size_t i = 0; i < magic_enum::enum_count<EntityType>(); i++) {
            EntityType t = magic_enum::enum_value<EntityType>(i);
            if (item.hasTag(t)) {
                label = std::string(magic_enum::enum_name(t));
                break;
            }
        }
        std::string drink = "none";
        if (item.has<IsDrink>() &&
            item.get<IsDrink>().underlying.has_value()) {
            drink = std::string(magic_enum::enum_name(
                item.get<IsDrink>().underlying.value()));
        }
        fmt::print(stderr, "holding: {} drink={}\n", label, drink);
        cmd.consume();
    });

    testing::register_command(sm, "dump_entities",
                              [](testing::PendingE2ECommand& cmd) {
        auto dump_from = [](RefEntities ents) {
            for (Entity& e : ents) {
                vec2 pos = e.get<Transform>().as2();
                std::string label = "Unknown";
                for (size_t i = 0; i < magic_enum::enum_count<EntityType>();
                     i++) {
                    EntityType t = magic_enum::enum_value<EntityType>(i);
                    if (e.hasTag(t)) {
                        label = std::string(magic_enum::enum_name(t));
                        break;
                    }
                }
                std::string held = "empty";
                if (!e.is_missing<CanHoldItem>()) {
                    OptEntity item_opt = e.get<CanHoldItem>().item();
                    if (item_opt.valid()) {
                        Entity& item = item_opt.asE();
                        held = "Unknown";
                        for (size_t j = 0;
                             j < magic_enum::enum_count<EntityType>(); j++) {
                            EntityType t =
                                magic_enum::enum_value<EntityType>(j);
                            if (item.hasTag(t)) {
                                held = std::string(magic_enum::enum_name(t));
                                break;
                            }
                        }
                        if (item.has<IsDrink>() &&
                            item.get<IsDrink>().underlying.has_value()) {
                            held += "(" +
                                    std::string(magic_enum::enum_name(
                                        item.get<IsDrink>()
                                            .underlying.value())) +
                                    ")";
                        }
                    }
                }
                fmt::print(stderr, "dump: {} at ({:.1f}, {:.1f}) holding {}\n",
                           label, pos.x, pos.y, held);
            }
        };
        dump_from(EQ().whereHasComponent<CanHoldItem>().gen());
        RefEntities ff = EQ().whereType(EntityType::FastForward).gen();
        for (Entity& e : ff) {
            vec2 pos = e.get<Transform>().as2();
            fmt::print(stderr, "dump: FastForward at ({:.1f}, {:.1f})\n",
                       pos.x, pos.y);
        }
        cmd.consume();
    });

    testing::register_command(sm, "dump_modeltest",
                              [](testing::PendingE2ECommand& cmd) {
        // Manifest of what the museum actually spawned, for auditing
        // against the layout in Map::generate_model_test_map(): one
        // line per entity in the building, in spawn order, with the
        // model it will render (or `box` for the coloured-box fallback).
        RefEntities ents = EQ().getAllInRange(MODEL_TEST_BUILDING.min(),
                                             MODEL_TEST_BUILDING.max());
        for (Entity& e : ents) {
            vec2 pos = e.get<Transform>().as2();
            std::string label = "Unknown";
            for (size_t i = 0; i < magic_enum::enum_count<EntityType>(); i++) {
                EntityType t = magic_enum::enum_value<EntityType>(i);
                if (e.hasTag(t)) {
                    label = std::string(magic_enum::enum_name(t));
                    break;
                }
            }
            std::string model = "box";
            if (!e.is_missing<ModelRenderer>()) {
                const ModelRenderer& r = e.get<ModelRenderer>();
                model = r.exists() ? ("model:" + r.name())
                                   : ("missing-info:" + r.name());
            }
            fmt::print(stderr, "modeltest: {} at ({:.1f}, {:.1f}) {}\n",
                       label, pos.x, pos.y, model);
        }
        fmt::print(stderr, "modeltest: total {} entities in building\n",
                   static_cast<int>(ents.size()));
        cmd.consume();
    });

    testing::register_command(sm, "dump_walls",
                              [](testing::PendingE2ECommand& cmd) {
        RefEntities ents = EQ().whereType(EntityType::Wall).gen();
        for (Entity& e : ents) {
            vec2 pos = e.get<Transform>().as2();
            fmt::print(stderr, "wall: ({:.1f}, {:.1f})\n", pos.x, pos.y);
        }
        cmd.consume();
    });

    testing::register_command(sm, "dump_store",
                              [](testing::PendingE2ECommand& cmd) {
        RefEntities ents = EQ(EntityHelper::get_server_collection())
                               .whereHasComponent<IsStoreSpawned>()
                               .gen();
        for (Entity& e : ents) {
            vec2 pos = e.get<Transform>().as2();
            std::string label = "Unknown";
            int price = -1;
            for (size_t i = 0; i < magic_enum::enum_count<EntityType>(); i++) {
                EntityType t = magic_enum::enum_value<EntityType>(i);
                if (e.hasTag(t)) {
                    label = std::string(magic_enum::enum_name(t));
                    price = get_price_for_entity_type(t);
                    break;
                }
            }
            fmt::print(stderr, "store: {} price={} at ({:.1f}, {:.1f})\n",
                       label, price, pos.x, pos.y);
        }
        cmd.consume();
    });

    testing::register_command(sm, "dump_areas",
                              [](testing::PendingE2ECommand& cmd) {
        RefEntities markers = EQ()
                                  .include_store_entities()
                                  .whereHasComponent<IsFloorMarker>()
                                  .gen();
        for (Entity& e : markers) {
            vec2 pos = e.get<Transform>().as2();
            fmt::print(stderr, "marker: {} at ({:.1f}, {:.1f})\n",
                       magic_enum::enum_name(e.get<IsFloorMarker>().type),
                       pos.x, pos.y);
        }
        RefEntities triggers = EQ()
                                   .include_store_entities()
                                   .whereHasComponent<IsTriggerArea>()
                                   .gen();
        for (Entity& e : triggers) {
            vec2 pos = e.get<Transform>().as2();
            fmt::print(stderr, "trigger: {} at ({:.1f}, {:.1f})\n",
                       magic_enum::enum_name(e.get<IsTriggerArea>().type),
                       pos.x, pos.y);
        }
        cmd.consume();
    });
}

}  // namespace

inline void init() {
    if (!E2E_ENABLED) return;

    if (!pack_ready) {
        register_custom_commands(pack);
        register_diagnostics(pack);
        testing::register_builtin_handlers(pack);
        testing::perf_commands::set_provider({
            .get_fps =
                []() -> std::optional<float> {
                if (!App::get().frame_stats_ready()) return std::nullopt;
                return App::get().avg_fps();
            },
            .get_p99_ms =
                []() -> std::optional<float> {
                return App::get().p99_frame_ms();
            },
            .top_entries = [](int) { return std::vector<testing::perf_commands::PerfEntry>{}; },
        });
        testing::perf_commands::register_perf_commands(pack);
        testing::state_commands::register_state(
            "menu", []() { return std::string(MenuState::get().tostring()); });
        testing::state_commands::register_state(
            "game", []() { return std::string(GameState::get().tostring()); });
        testing::state_commands::register_state("day", []() {
            OptEntity e = EQ().whereHasComponent<HasDayNightTimer>().gen_first();
            if (!e.valid()) return std::string{};
            return std::to_string(e->get<HasDayNightTimer>().days_passed());
        });
        testing::state_commands::register_state("phase", []() {
            OptEntity e = EQ().whereHasComponent<HasDayNightTimer>().gen_first();
            if (!e.valid()) return std::string{};
            return std::string(
                e->get<HasDayNightTimer>().is_bar_closed() ? "day" : "night");
        });
        testing::state_commands::register_state_commands(pack);
        testing::register_unknown_handler(pack);
        testing::register_cleanup(pack);
        pack_ready = true;
    }

    // AH-15: script-boundary reset. walk_state is per-script state
    // owned by the custom walk_to command; without this, a script
    // ending mid-walk leaked a running walk (and held keys) into the
    // next script. The callback fires with the NEXT script's info.
    runner.set_reset_callback(
        [](const testing::E2ERunner::ScriptInfo& next) {
            walk_state = WalkState{};
            release_move_keys();
            log_info("e2e: next script '{}' (index {})", next.name,
                     next.index);
        });

    runner.set_timeout(1800.f);
    if (!E2E_RESULTS_JSON.empty()) {
        runner.set_results_path(E2E_RESULTS_JSON);
    }
    runner.set_screenshot_callback([](const std::string& name) {
        fs::path out = script_dir() / (name + ".png");
        bool ok = capture_png_to(out);
        if (ok) log_info("e2e: screenshot -> {}", out.string());
        return ok;
    });

    if (!E2E_DIR.empty()) {
        runner.load_scripts_from_directory(E2E_DIR);
        current_script = E2E_DIR;
    } else if (!E2E_SCRIPT.empty()) {
        runner.load_script(E2E_SCRIPT);
        current_script = E2E_SCRIPT;
    }

    if (!runner.has_commands()) {
        log_warn("E2E: no commands loaded, disabling");
        E2E_ENABLED = false;
        E2E_EXIT_CODE = 1;
        return;
    }

    active = true;
    log_info("E2E: runner loaded (dir={}, script={})", E2E_DIR, E2E_SCRIPT);
}

inline void update(float dt) {
    if (!active || finish_handled) return;

    {
        afterhours::EntityCollection& isolated =
            afterhours::EntityHelper::get().default_collection;
        afterhours::EntityHelper::ScopedCollection guard(isolated);
        runner.tick(dt);
        pack.tick(isolated.get_entities_for_mod(), dt);
        isolated.cleanup();
    }

    if (!runner.is_finished()) return;

    finish_handled = true;
    active = false;
    bool failed = runner.has_failed();
    E2E_EXIT_CODE = failed ? 1 : 0;

    if (failed) {
        std::string stem = "e2e";
        std::vector<testing::ScriptResult> results = runner.results();
        for (const testing::ScriptResult& r : results) {
            if (!r.passed) {
                stem = fs::path(r.path).stem().string();
                break;
            }
        }
        fs::path out = script_dir() / (stem + "_FAIL.png");
        if (capture_png_to(out)) {
            log_info("e2e: failure screenshot -> {}", out.string());
        } else {
            log_warn("e2e: failure screenshot failed for {}", out.string());
        }
    }

    if (App::get().frame_stats_ready()) {
        auto p99 = App::get().p99_frame_ms();
        log_info("e2e: frame stats avg {:.1f} fps, avg {:.2f} ms, "
                 "p99 {:.2f} ms, max {:.2f} ms",
                 App::get().avg_fps(), App::get().avg_frame_ms(),
                 p99.value_or(-1.f), App::get().max_frame_ms());
    }

    runner.print_results();
    App::get().close();
}

}  // namespace e2e_manager
