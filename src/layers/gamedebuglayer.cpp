
#include "gamedebuglayer.h"

#include "../drawing_util.h"
#include "../engine/runtime_globals.h"
#include "../external_include.h"
//
#include "../engine.h"
#include "../globals.h"
#include "../map.h"
#include "../preload.h"
//

#include "../camera.h"
#include "../components/can_hold_furniture.h"
#include "../components/can_hold_item.h"
#include "../components/collects_user_input.h"
#include "../components/has_day_night_timer.h"
#include "../components/is_progression_manager.h"
#include "../components/is_spawner.h"
#include "../engine/layer.h"
#include "../engine/statemanager.h"
#include "../engine/ui/afterhours_ui.h"
#include "../entities/entity_helper.h"
#include "../entities/entity_query.h"
#include "../system/core/system_manager.h"
#include "raylib.h"

#include "afterhours/src/rect.h"

void GameDebugLayer::onUpdate(float) {}
void GameDebugLayer::onDraw(float dt) {
    if (!MenuState::s_in_game()) return;
    if (GameState::get().is(game::State::Paused)) return;

    bool debug_ui = globals::debug_ui_enabled();
    if (!debug_ui) return;
    draw_debug_ui(dt);
}

void GameDebugLayer::draw_debug_ui(float dt) {
    auto* map_ptr = globals::world_map();

    auto window = Rectangle{0, 0, WIN_WF(), WIN_HF()};
    auto [l_col, _] = rect::vsplit(window, 20);
    auto l_col_padded = afterhours::rect::pad(
        l_col, afterhours::rect::Sides::css(0.f, 12.f, 0.f, 12.f));

    auto [_ping_game_version, menu_state, player_info, round_info,
          _bottom_padding] = rect::hsplit<5>(l_col_padded, 20);

    // Gather text strings before entering afterhours_ui's ScopedCollection
    // so EntityQuery queries the game world collection (G-M10).
    const std::string menu_str(MenuState::get().tostring());
    const std::string game_str(GameState::get().tostring());

    std::string p_id_str, p_pos_str, p_furn_str, p_item_str, p_fallback;
    bool has_player = false;
    if (map_ptr) {
        OptEntity player = map_ptr->get_remote_with_cui();
        if (player) {
            has_player = true;
            EntityID furniture_id =
                player->get<CanHoldFurniture>().is_holding()
                    ? player->get<CanHoldFurniture>().held_id()
                    : -1;
            OptEntity furniture = EntityHelper::getEntityForID(furniture_id);
            p_id_str = fmt::format("{}", player->id);
            p_pos_str = fmt::format("{}", player->get<Transform>().pos());
            p_furn_str = fmt::format(
                "holding furniture?: {}",
                furniture ? str(get_entity_type(**furniture)) : "Empty");
            p_item_str = fmt::format(
                "holding item?: {}",
                player->get<CanHoldItem>().is_holding_item()
                    ? ([&]() -> std::string {
                          OptEntity held_opt =
                              player->get<CanHoldItem>().const_item();
                          if (!held_opt) return std::string("Missing");
                          return std::string(
                              str(get_entity_type(held_opt.asE())));
                      }())
                    : "Empty");
        } else {
            p_fallback = "No matching player found";
        }
    } else {
        p_fallback = "Map not valid";
    }

    bool show_round = SystemManager::get().is_bar_closed();
    std::string round_len_str, round_spawn_str, round_fallback;
    if (show_round) {
        if (map_ptr) {
            OptEntity sophie =
                EntityQuery().whereType(EntityType::Sophie).gen_first();
            OptEntity opt_spawner = EntityQuery()
                                        .whereType(EntityType::CustomerSpawner)
                                        .gen_first();
            if (sophie) {
                const HasDayNightTimer& hasTimer =
                    sophie->get<HasDayNightTimer>();
                round_len_str =
                    fmt::format("Round Length: {:.0f}/{}",
                                hasTimer.get_current_length(),
                                hasTimer.get_total_length());
            }
            if (opt_spawner) {
                const IsSpawner& iss = opt_spawner.asE().get<IsSpawner>();
                round_spawn_str =
                    fmt::format("Num Spawned: {} / {}", iss.get_num_spawned(),
                                iss.get_max_spawned());
            }
        } else {
            round_fallback = "Map not valid";
        }
    }

    afterhours_ui::run_screen(
        dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
            {
                auto [menu_div, game_div] = rect::hsplit<2>(menu_state, 10);
                afterhours_ui::svg_text(ctx, root, 501, menu_div, menu_str,
                                        18.f);
                afterhours_ui::svg_text(ctx, root, 502, game_div, game_str,
                                        18.f);
            }
            if (has_player) {
                auto [id_div, position_div, holding_div, item_div] =
                    rect::hsplit<4>(player_info, 10);
                afterhours_ui::svg_text(ctx, root, 503, id_div, p_id_str, 16.f);
                afterhours_ui::svg_text(ctx, root, 504, position_div, p_pos_str,
                                        16.f);
                afterhours_ui::svg_text(ctx, root, 505, holding_div, p_furn_str,
                                        16.f);
                afterhours_ui::svg_text(ctx, root, 506, item_div, p_item_str,
                                        16.f);
            } else {
                afterhours_ui::svg_text(ctx, root, 507, player_info, p_fallback,
                                        18.f);
            }
            if (show_round) {
                if (!round_fallback.empty()) {
                    afterhours_ui::svg_text(ctx, root, 508, round_info,
                                            round_fallback, 18.f);
                } else {
                    auto [round_time_div, round_spawn_div, _d, _ig] =
                        rect::hsplit<4>(round_info, 10);
                    if (!round_len_str.empty()) {
                        afterhours_ui::svg_text(ctx, root, 509, round_time_div,
                                                round_len_str, 16.f);
                    }
                    if (!round_spawn_str.empty()) {
                        auto [num_spawned, _cd] =
                            rect::hsplit<2>(round_spawn_div);
                        afterhours_ui::svg_text(ctx, root, 510, num_spawned,
                                                round_spawn_str, 16.f);
                    }
                }
            }
        });
}
