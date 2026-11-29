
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
    using namespace ui;
    begin(ui_context, dt);

    auto window = Rectangle{0, 0, WIN_WF(), WIN_HF()};
    auto [l_col, _] = rect::vsplit(window, 20);
    // AH-03: horizontal-only inset in CSS order (top, right, bottom,
    // left); Sides is {top, left, bottom, right} internally, so the
    // css() factory is what keeps left/right from swapping.
    auto l_col_padded = afterhours::rect::pad(
        l_col, afterhours::rect::Sides::css(0.f, 12.f, 0.f, 12.f));

    auto [_ping_game_version, menu_state, player_info, round_info,
          _bottom_padding] = rect::hsplit<5>(l_col_padded, 20);

    {
        auto [menu_div, game_div] = rect::hsplit<2>(menu_state, 10);
        text(Widget{menu_div},
             NO_TRANSLATE(std::string(MenuState::get().tostring())));
        text(Widget{game_div},
             NO_TRANSLATE(std::string(GameState::get().tostring())));
    }

    // Player Info
    {
        if (map_ptr) {
            OptEntity player = map_ptr->get_remote_with_cui();
            if (player) {
                EntityID furniture_id =
                    player->get<CanHoldFurniture>().is_holding()
                        ? player->get<CanHoldFurniture>().held_id()
                        : -1;
                OptEntity furniture =
                    EntityHelper::getEntityForID(furniture_id);

                auto [id_div, position_div, holding_div, item_div] =
                    rect::hsplit<4>(player_info, 10);

                text(Widget{id_div},
                     NO_TRANSLATE(fmt::format("{}", (player->id))));
                text(Widget{position_div},
                     NO_TRANSLATE(
                         fmt::format("{}", (player->get<Transform>().pos()))));
                text(Widget{holding_div},
                     NO_TRANSLATE(fmt::format(
                         "holding furniture?: {}",
                         furniture ? str(get_entity_type(**furniture))
                                   : "Empty")));
                text(Widget{item_div},
                     NO_TRANSLATE(fmt::format(
                         "holding item?: {}",
                         player->get<CanHoldItem>().is_holding_item()
                             ? ([&]() -> std::string {
                                   OptEntity held_opt =
                                       player->get<CanHoldItem>().const_item();
                                   if (!held_opt) return std::string("Missing");
                                   return std::string(
                                       str(get_entity_type(held_opt.asE())));
                               }())
                             : "Empty")));
            } else {
                text(Widget{player_info},
                     NO_TRANSLATE("No matching player found"));
            }
        } else {
            text(Widget{player_info}, NO_TRANSLATE("Map not valid"));
        }
    }

    // Round Info
    if (SystemManager::get().is_bar_closed()) {
        if (map_ptr) {
            const HasDayNightTimer& hasTimer =
                EntityQuery()
                    .whereType(EntityType::Sophie)
                    .gen_first()
                    ->get<HasDayNightTimer>();

            auto [round_time_div, round_spawn_div, drinks_div,
                  ingredients_div] = rect::hsplit<4>(round_info, 10);

            text(Widget{round_time_div},
                 NO_TRANSLATE(fmt::format("Round Length: {:.0f}/{}",
                                          hasTimer.get_current_length(),
                                          hasTimer.get_total_length())));

            {
                auto [num_spawned, countdown] =
                    rect::hsplit<2>(round_spawn_div);

                OptEntity opt_spawner =
                    EntityQuery()
                        .whereType(EntityType::CustomerSpawner)
                        .gen_first();

                Entity& spawner = opt_spawner.asE();

                const IsSpawner& iss = spawner.get<IsSpawner>();
                text(Widget{num_spawned},
                     NO_TRANSLATE(fmt::format("Num Spawned: {} / {}",
                                              iss.get_num_spawned(),
                                              iss.get_max_spawned())));
            }
        } else {
            text(Widget{round_info}, NO_TRANSLATE("Map not valid"));
        }
    }

    end();
}
