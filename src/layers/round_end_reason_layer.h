
#pragma once

#include "../components/collects_customer_feedback.h"
#include "../components/collects_user_input.h"
#include "../components/has_day_night_timer.h"
#include "../components/transform.h"
#include "../engine/runtime_globals.h"
#include "../engine/ui/afterhours_ui.h"
#include "../entities/entity.h"
#include "../entities/entity_helper.h"
#include "../entities/entity_query.h"
#include "../map.h"
#include "base_game_renderer.h"

struct RoundEndReasonLayer : public BaseGameRendererLayer {
    RoundEndReasonLayer() : BaseGameRendererLayer("RoundEndReason") {}

    virtual ~RoundEndReasonLayer() {}

    OptEntity get_timer_entity() {
        return EntityQuery().whereHasComponent<HasDayNightTimer>().gen_first();
    }

    OptEntity get_player_entity() {
        // TODO why doesnt this work?
        // return EntityHelper::getFirstWithComponent<CollectsUserInput>();
        auto* map_ptr = globals::world_map();
        if (!map_ptr) return {};
        return map_ptr->get_remote_with_cui();
    }

    virtual bool shouldSkipRender() override { return !shouldRender(); }

    bool shouldRender() {
        if (!GameState::get().should_render_timer()) return false;

        auto entity = get_timer_entity();
        if (!entity) return false;
        // const HasDayNightTimer& ht = entity->get<HasDayNightTimer>();
        const CollectsCustomerFeedback& feedback =
            entity->get<CollectsCustomerFeedback>();

        const auto debug_mode_on = globals::debug_ui_enabled();
        if (debug_mode_on) return true;

        if (feedback.block_state_change_reasons.any()) {
            return true;
        }
        return false;
    }

    virtual void onDraw(float dt) override {
        if (!baseShouldRender()) return;
        onDrawUI(dt);
    }

    virtual void onDrawUI(float dt) override {
        auto window = Rectangle{0, 0, WIN_WF(), WIN_HF()};
        auto content = rect::tpad(window, 5);
        content = rect::lpad(content, 20);
        content = rect::rpad(content, 75);
        content = rect::bpad(content, 80);

        auto entity = get_timer_entity();
        if (!entity) return;
        const CollectsCustomerFeedback& feedback =
            entity->get<CollectsCustomerFeedback>();

        auto reason_spots = rect::hsplit<
            CollectsCustomerFeedback::WaitingReason::WaitingReasonLast>(content,
                                                                        10);
        const int max_reason_index = 0;

        std::vector<TranslatableString> active_reasons;
        std::vector<std::optional<vec2>> active_locations;
        for (int i = 1;
             i < CollectsCustomerFeedback::WaitingReason::WaitingReasonLast;
             i++) {
            if (feedback.read_reason(i)) {
                active_reasons.push_back(feedback.text_reason(i));
                active_locations.push_back(feedback.reason_location(i));
            }
        }
        if (active_reasons.empty()) return;

        afterhours_ui::run_screen(
            dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
                for (int i = 0;
                     i < static_cast<int>(active_reasons.size()) &&
                     i <= max_reason_index;
                     i++) {
                    afterhours_ui::label_box(
                        ctx, root, 100 + i * 2, reason_spots[i],
                        translation_lookup(active_reasons[i]));

                    OptEntity player = get_player_entity();
                    std::optional<vec2> possible_location = active_locations[i];
                    if (player && possible_location.has_value()) {
                        vec2 player_location = player->get<Transform>().as2();
                        vec2 location = vec2{possible_location.value().x,
                                             possible_location.value().y};
                        vec2 diff{fabs(player_location.x - location.x),
                                  fabs(player_location.y - location.y)};
                        const auto location_text =
                            fmt::format("{}", vec::snap(diff));

                        Rectangle loc_rect = reason_spots[i];
                        loc_rect.x += loc_rect.width;
                        loc_rect.width = 100.f;
                        afterhours_ui::label_box(ctx, root, 101 + i * 2,
                                                 loc_rect, location_text);
                    }
                }
            });
    }
};
