#include "afterhours_systems.h"

#include "../core/system_manager.h"
#include "afterhours/src/plugins/sound_system.h"

// Layered input system for polling-based input
#include "../../game_actions.h"
#include "../../input_mapping_setup.h"

namespace {

// AH-06: thin InstallablePlugin adapters so the two existing
// register_update_systems calls go through PluginContext::use, in
// the same order and with the same systems as before. Neither plugin
// changes behaviour; the adapter is the migration surface if either
// gains a TimerPlugin-style install() upstream.
struct SoundSystemPlugin {
    void install(afterhours::PluginContext& ctx) const {
        afterhours::sound_system::register_update_systems(ctx.systems);
    }
};
static_assert(afterhours::InstallablePlugin<SoundSystemPlugin>);

struct LayeredInputPlugin {
    void install(afterhours::PluginContext& ctx) const {
        afterhours::layered_input<menu::State>::register_update_systems(
            ctx.systems);
    }
};
static_assert(afterhours::InstallablePlugin<LayeredInputPlugin>);

}  // namespace

void SystemManager::register_afterhours_systems() {
    register_sixtyfps_systems();
    register_gamelike_systems();
    register_modeltest_systems();
    register_inround_systems();
    register_planning_systems();
    register_render_systems();

    afterhours::PluginContext ctx(systems);
    ctx.use(SoundSystemPlugin{}).use(LayeredInputPlugin{});
}
