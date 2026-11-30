#pragma once

#include "../../../ah.h"
#include "../../../components/can_hold_item.h"
#include "../../../components/has_day_night_timer.h"
#include "../../../components/has_rope_to_item.h"
#include "../../../components/is_item.h"
#include "../../../components/is_solid.h"
#include "../../../components/model_renderer.h"
#include "../../../engine/pathfinder.h"
#include "../../../engine/statemanager.h"
#include "../../../entities/entity_helper.h"
#include "../../../entities/entity_type.h"
#include "../../../vec_util.h"
#include "../../core/system_manager.h"

namespace system_manager {

struct ProcessHasRopeSystem
    : public afterhours::System<CanHoldItem, HasRopeToItem> {
    virtual ~ProcessHasRopeSystem() = default;

    virtual bool should_run(const float) override {
        if (!GameState::get().is_game_like()) return false;
        try {
            Entity& sophie = EntityHelper::getNamedEntity(NamedEntity::Sophie);
            const HasDayNightTimer& hastimer = sophie.get<HasDayNightTimer>();
            // Don't run during transitions to avoid spawners creating entities
            // before transition logic completes
            if (hastimer.needs_to_process_change()) return false;
            return hastimer.is_bar_open();
        } catch (...) {
            return false;
        }
    }

    virtual void for_each_with(Entity& entity, CanHoldItem& chi,
                               HasRopeToItem& hrti, float) override {
        // No need to have rope if spout is put away
        if (chi.is_holding_item()) {
            hrti.clear();
            return;
        }

        // Find the player who is holding __OUR__ spout

        OptEntity player;
        for (const std::shared_ptr<Entity>& e : SystemManager::get().oldAll) {
            if (!e) continue;
            // only route to players
            if (!check_type(*e, EntityType::Player)) continue;
            const CanHoldItem& e_chi = e->get<CanHoldItem>();
            if (!e_chi.is_holding_item()) continue;
            OptEntity held_opt = e_chi.const_item();
            if (!held_opt) continue;
            const Item& i = held_opt.asE();
            // that are holding spouts
            if (!check_type(i, EntityType::SodaSpout)) continue;
            // that match the one we were holding
            if (i.id != chi.last_id()) continue;
            player = *e;
        }
        if (!player) return;

        auto pos = player->get<Transform>().as2();

        // If we moved more then regenerate
        if (vec::distance(pos, hrti.goal()) > TILESIZE) {
            hrti.clear();
        }

        // Already generated
        if (hrti.was_generated()) return;

        auto new_path = pathfinder::find_path(entity.get<Transform>().as2(),
                                              pos, [](vec2) { return true; });

        std::vector<vec2> extended_path;
        std::optional<vec2> prev;
        for (auto p : new_path) {
            if (prev.has_value()) {
                extended_path.push_back(vec::lerp(prev.value(), p, 0.33f));
                extended_path.push_back(vec::lerp(prev.value(), p, 0.66f));
                extended_path.push_back(vec::lerp(prev.value(), p, 0.99f));
            }
            extended_path.push_back(p);
            prev = p;
        }

        for (size_t idx = 0; idx < extended_path.size(); ++idx) {
            const vec2 p = extended_path[idx];
            Entity& item =
                EntityHelper::createItem(EntityType::SodaSpout, vec::to3(p));
            item.get<IsItem>().set_held_by(EntityType::Player, player->id);
            item.addComponent<IsSolid>();
            if (item.has<ModelRenderer>()) {
                item.get<ModelRenderer>().update_model_name("soda_hose");
            }
            // Orient each hose segment along the path tangent.
            vec2 dir{0.f, 1.f};
            if (idx + 1 < extended_path.size()) {
                dir = extended_path[idx + 1] - p;
            } else if (idx > 0) {
                dir = p - extended_path[idx - 1];
            }
            if (dir.x * dir.x + dir.y * dir.y > 1e-5f) {
                const float yaw_deg =
                    std::atan2(dir.x, dir.y) * (180.f / 3.14159265f);
                item.get<Transform>().update_face_direction(yaw_deg);
            }
            hrti.add(item);
        }
        hrti.mark_generated(pos);
    }
};

}  // namespace system_manager