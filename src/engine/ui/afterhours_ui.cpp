#include <algorithm>
#include <cmath>
#include <memory>

#define AFTER_HOURS_REPLACE_LOGGING
#include "../../log/log.h"
#define AFTER_HOURS_SYSTEM
#define AFTER_HOURS_USE_RAYLIB
#define AFTER_HOURS_ENABLE_E2E_TESTING
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wunused-result"
#include "afterhours/ah.h"
#include "afterhours/src/plugins/e2e_testing/input_injector.h"
#include "afterhours/src/plugins/e2e_testing/test_input.h"
#include "afterhours/src/plugins/key_codes.h"
#include "afterhours/src/plugins/window_manager.h"
#define AFTER_HOURS_IMM_UI
#include "afterhours/src/plugins/toast.h"
#include "afterhours/src/plugins/ui.h"
#include "afterhours/src/plugins/ui/text_input/text_input.h"
#pragma GCC diagnostic pop

#include "../../globals.h"
#include "afterhours_ui.h"

namespace ui {
struct UITheme;
extern UITheme UI_THEME;
}  // namespace ui

namespace afterhours_ui {

namespace {

namespace aui = afterhours::ui;
namespace imm = afterhours::ui::imm;

afterhours::EntityCollection g_ui_host_collection;
afterhours::SystemManager g_ui_systems;
afterhours::SystemManager g_toast_systems;
std::function<void(afterhours::Entity&, Context&)> g_active_builder;
bool g_initialized = false;
struct PendingToast {
    std::string msg;
    int level = 0;
    float duration = 5.f;
};
std::vector<PendingToast> g_pending_toasts;
raylib::Font g_cached_font{};
bool g_has_font = false;
raylib::Color g_theme_font{255, 255, 255, 255};
raylib::Color g_theme_darkfont{40, 40, 40, 255};
raylib::Color g_theme_bg{30, 20, 15, 255};
raylib::Color g_theme_primary{184, 152, 157, 255};
raylib::Color g_theme_secondary{110, 88, 92, 255};
raylib::Color g_theme_accent{240, 210, 110, 255};
raylib::Color g_theme_error{220, 60, 60, 255};

bool g_prev_synth_left_down = false;
int g_open_dropdown_id = -1;
bool g_open_dropdown_seen_this_frame = false;
bool g_dropdown_just_opened_this_frame = false;
raylib::Rectangle g_open_dropdown_bounds{0, 0, 0, 0};

struct ActiveScreenBridge : afterhours::System<> {
    void once(float) override {
        if (!g_active_builder) return;
        auto& coll = aui::UICollectionHolder::get().collection;
        if (!coll.has_singleton<Context>()) return;
        afterhours::Entity& root = coll.get_singleton<Context>().get();
        auto& ctx = root.get<Context>();
        // Keep focus visible from frame 1 so keyboard/gamepad players
        // immediately see which menu button is selected (matching legacy UI).
        ctx.has_interacted = true;
        auto& m = afterhours::testing::input_injector::detail::mouse;
        if (m.active) {
            ctx.mouse.pos = {m.pos.x, m.pos.y};
            const bool down =
                afterhours::testing::input_injector::is_mouse_button_down();
            ctx.mouse.left_down = down;
            ctx.mouse.just_pressed = !g_prev_synth_left_down && down;
            ctx.mouse.just_released = g_prev_synth_left_down && !down;
            g_prev_synth_left_down = down;
        } else {
            g_prev_synth_left_down = false;
        }
        g_open_dropdown_seen_this_frame = false;
        g_dropdown_just_opened_this_frame = false;
        g_active_builder(root, ctx);
        if (g_open_dropdown_id != -1) {
            if (!g_open_dropdown_seen_this_frame) {
                g_open_dropdown_id = -1;
            } else if (!g_dropdown_just_opened_this_frame) {
                const bool esc = raylib::IsKeyPressed(raylib::KEY_ESCAPE);
                const bool outside_click =
                    ctx.mouse.just_pressed &&
                    !raylib::CheckCollisionPointRec(
                        {ctx.mouse.pos.x, ctx.mouse.pos.y},
                        g_open_dropdown_bounds);
                if (esc || outside_click) {
                    g_open_dropdown_id = -1;
                }
            }
        }
    }
};

afterhours::Color to_ah_color(raylib::Color c) {
    return afterhours::Color{c.r, c.g, c.b, c.a};
}

}  // namespace

void set_theme_and_font(raylib::Font font, raylib::Color font_col,
                        raylib::Color darkfont_col, raylib::Color bg_col,
                        raylib::Color primary_col, raylib::Color secondary_col,
                        raylib::Color accent_col, raylib::Color error_col) {
    g_cached_font = font;
    g_has_font = true;
    g_theme_font = font_col;
    g_theme_darkfont = darkfont_col;
    g_theme_bg = bg_col;
    g_theme_primary = primary_col;
    g_theme_secondary = secondary_col;
    g_theme_accent = accent_col;
    g_theme_error = error_col;
    sync_theme();
}

void sync_theme() {
    if (!g_initialized) return;
    afterhours::EntityHelper::ScopedCollection guard(g_ui_host_collection);

    if (g_has_font) {
        if (auto* fm = aui::UICollectionHolder::get()
                           .collection.get_singleton_cmp<aui::FontManager>()) {
            fm->load_font(aui::UIComponent::DEFAULT_FONT, g_cached_font);
        }
    }

    aui::Theme theme;
    theme.font = to_ah_color(g_theme_font);
    theme.darkfont = to_ah_color(g_theme_darkfont);
    theme.font_muted = to_ah_color(g_theme_darkfont);
    theme.background = to_ah_color(g_theme_bg);
    theme.surface = to_ah_color(g_theme_primary);
    theme.primary = to_ah_color(g_theme_primary);
    theme.secondary = to_ah_color(g_theme_secondary);
    theme.accent = to_ah_color(g_theme_accent);
    theme.error = to_ah_color(g_theme_error);
    theme.warning = to_ah_color(g_theme_secondary);
    theme.focus = to_ah_color(g_theme_accent);
    theme.focus_ring_thickness = 3.0f;
    theme.focus_ring_offset = 2.0f;
    theme.focus_ring_contrast = false;
    theme.highlight_mode = aui::HighlightMode::FollowsMostRecentInput;
    theme.roundness = 0.16f;
    theme.segments = 8;
    imm::ThemeDefaults::get().set_theme(theme);
}

void init(int width, int height) {
    if (g_initialized) {
        on_resize(width, height);
        sync_theme();
        return;
    }

    afterhours::EntityHelper::ScopedCollection guard(g_ui_host_collection);
    auto& input_host = g_ui_host_collection.createPermanentEntity();
    afterhours::input::add_singleton_components(
        input_host, aui::default_keymap<aui::DefaultAction>());
    afterhours::input::register_update_systems(g_ui_systems);
    aui::setup_with_resolution<aui::DefaultAction>(
        g_ui_systems,
        afterhours::window_manager::Resolution{.width = width, .height = height},
        std::make_unique<ActiveScreenBridge>());
    aui::register_render_systems<aui::DefaultAction>(g_ui_systems);

    // Register afterhours::toast in the isolated UI host collection.
    afterhours::toast::position = afterhours::toast::Position::BottomRight;
    afterhours::toast::MAX_VISIBLE = 10;
    afterhours::toast::add_singleton_components(input_host);
    afterhours::toast::register_update_systems(g_toast_systems);
    afterhours::toast::register_layout_systems<aui::DefaultAction>(
        g_toast_systems);
    aui::register_render_systems<aui::DefaultAction>(g_toast_systems);

    aui::UICollectionHolder::get().collection.merge_entity_arrays();
    g_ui_host_collection.merge_entity_arrays();

    g_initialized = true;
    sync_theme();
}

void on_resize(int width, int height) {
    if (!g_initialized) return;
    afterhours::EntityHelper::ScopedCollection guard(g_ui_host_collection);
    if (auto* pcr = afterhours::EntityHelper::get_singleton_cmp<
            afterhours::window_manager::ProvidesCurrentResolution>()) {
        pcr->current_resolution.width = width;
        pcr->current_resolution.height = height;
    }
}

void run_screen(float dt,
                std::function<void(afterhours::Entity&, Context&)> build_fn) {
    if (!g_initialized) {
        init(WIN_W(), WIN_H());
    }

    // Bridge scheduled clicks from bypass_helper into afterhours' injector.
    afterhours::testing::input_injector::inject_scheduled_click();
    const bool prev_test_mode =
        afterhours::testing::test_input::detail::test_mode;
    if (afterhours::testing::input_injector::detail::mouse.active) {
        afterhours::testing::test_input::detail::test_mode = true;
    }

    {
        afterhours::EntityHelper::ScopedCollection guard(g_ui_host_collection);
        g_ui_host_collection.merge_entity_arrays();
        aui::UICollectionHolder::get().collection.merge_entity_arrays();
        g_active_builder = std::move(build_fn);
        g_ui_systems.tick(g_ui_host_collection.get_entities_for_mod(), dt);
        g_ui_systems.render(g_ui_host_collection.get_entities_for_mod(), dt);
        g_active_builder = nullptr;
        g_ui_host_collection.cleanup();
    }

    afterhours::testing::test_input::detail::test_mode = prev_test_mode;
    afterhours::testing::input_injector::release_scheduled_click();
}

namespace {

afterhours::Color brass_border_color(uint8_t alpha = 165) {
    return afterhours::Color{g_theme_accent.r, g_theme_accent.g,
                             g_theme_accent.b, alpha};
}

afterhours::Color leather_shadow_color(uint8_t alpha = 155) {
    return afterhours::Color{12, 6, 4, alpha};
}

afterhours::Color text_shadow_color() {
    return afterhours::Color{16, 8, 5, 210};
}

afterhours::Color recessed_well_color() {
    return afterhours::Color{
        static_cast<uint8_t>(std::min(255, int(g_theme_bg.r) + 10)),
        static_cast<uint8_t>(std::min(255, int(g_theme_bg.g) + 8)),
        static_cast<uint8_t>(std::min(255, int(g_theme_bg.b) + 7)), 255};
}

}  // namespace

bool svg_button(Context& ctx, afterhours::Entity& parent, int id,
                const raylib::Rectangle& rect, const std::string& label,
                bool transparent) {
    const float height_ratio = label.size() > 14 ? 0.44f : 0.60f;
    const float font_px =
        std::clamp(rect.height * height_ratio, 14.f, 44.f);
    auto cfg = imm::ComponentConfig{}
                   .with_label(label)
                   .with_absolute_position(rect.x, rect.y)
                   .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                                 aui::pixels(rect.height)})
                   .with_font(aui::UIComponent::DEFAULT_FONT, font_px)
                   .with_alignment(aui::TextAlignment::Center)
                   .with_roundness(0.16f)
                   .with_custom_text_color(to_ah_color(g_theme_font))
                   .with_text_shadow(text_shadow_color(), 1.5f, 1.5f);
    if (transparent) {
        cfg.with_transparent_bg();
    } else {
        cfg.with_color_usage(aui::Theme::Usage::Primary)
            .with_custom_hover_bg(to_ah_color(g_theme_secondary))
            .with_border(brass_border_color(170), 2.0f)
            .with_soft_shadow(0.f, 3.f, 7.f, leather_shadow_color(150));
    }
    auto res = imm::button(ctx, imm::mk(parent, id), cfg);
    return static_cast<bool>(res);
}

void svg_text(Context& ctx, afterhours::Entity& parent, int id,
              const raylib::Rectangle& rect, const std::string& label,
              float font_size_px, bool accent_color) {
    const float font_px = font_size_px > 0.f
                              ? font_size_px
                              : std::clamp(rect.height * 0.55f, 18.f, 56.f);
    const auto text_col =
        accent_color ? to_ah_color(g_theme_accent) : to_ah_color(g_theme_font);
    auto cfg = imm::ComponentConfig{}
                   .with_label(label)
                   .with_absolute_position(rect.x, rect.y)
                   .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                                 aui::pixels(rect.height)})
                   .with_font(aui::UIComponent::DEFAULT_FONT, font_px)
                   .with_alignment(aui::TextAlignment::Left)
                   .with_transparent_bg()
                   .with_custom_text_color(text_col)
                   .with_text_shadow(text_shadow_color(), 1.5f, 1.5f);
    imm::div(ctx, imm::mk(parent, id), cfg);
}

void label_box(Context& ctx, afterhours::Entity& parent, int id,
               const raylib::Rectangle& rect, const std::string& label,
               float font_size_px) {
    const float font_px = font_size_px > 0.f
                              ? font_size_px
                              : std::clamp(rect.height * 0.62f, 16.f, 40.f);
    auto cfg = imm::ComponentConfig{}
                   .with_label(label)
                   .with_absolute_position(rect.x, rect.y)
                   .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                                 aui::pixels(rect.height)})
                   .with_font(aui::UIComponent::DEFAULT_FONT, font_px)
                   .with_alignment(aui::TextAlignment::Center)
                   .with_roundness(0.14f)
                   .with_custom_background(
                       afterhours::Color{g_theme_bg.r, g_theme_bg.g,
                                         g_theme_bg.b, 232})
                   .with_border(brass_border_color(200), 2.5f)
                   .with_soft_shadow(0.f, 5.f, 12.f, leather_shadow_color(175))
                   .with_custom_text_color(to_ah_color(g_theme_accent))
                   .with_text_shadow(text_shadow_color(), 1.5f, 1.5f);
    imm::div(ctx, imm::mk(parent, id), cfg);
}

void panel(Context& ctx, afterhours::Entity& parent, int id,
           const raylib::Rectangle& rect, raylib::Color bg) {
    auto cfg = imm::ComponentConfig{}
                   .with_absolute_position(rect.x, rect.y)
                   .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                                 aui::pixels(rect.height)})
                   .with_custom_background(to_ah_color(bg))
                   .with_border(brass_border_color(195), 2.5f)
                   .with_soft_shadow(0.f, 6.f, 14.f, leather_shadow_color(185))
                   .with_roundness(0.12f);
    imm::div(ctx, imm::mk(parent, id), cfg);
}

bool checkbox(Context& ctx, afterhours::Entity& parent, int id,
              const raylib::Rectangle& rect, bool& value) {
    const float font_px = std::clamp(rect.height * 0.6f, 16.f, 36.f);
    auto cfg = imm::ComponentConfig{}
                   .with_absolute_position(rect.x, rect.y)
                   .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                                 aui::pixels(rect.height)})
                   .with_font(aui::UIComponent::DEFAULT_FONT, font_px)
                   .with_color_usage(aui::Theme::Usage::Primary)
                   .with_custom_hover_bg(to_ah_color(g_theme_secondary))
                   .with_border(brass_border_color(170), 2.0f)
                   .with_soft_shadow(0.f, 2.f, 5.f, leather_shadow_color(140))
                   .with_roundness(0.16f)
                   .with_custom_text_color(to_ah_color(g_theme_accent));
    auto res = imm::checkbox(ctx, imm::mk(parent, id), value, cfg);
    return static_cast<bool>(res);
}

bool dropdown(Context& ctx, afterhours::Entity& parent, int id,
              const raylib::Rectangle& rect,
              const std::vector<std::string>& options, size_t& selected) {
    const float font_px = std::clamp(rect.height * 0.54f, 15.f, 32.f);
    if (options.empty()) {
        // G-M08: render a muted disabled stub instead of a blank gap when
        // options are empty (e.g. headless resolution list).
        auto stub_cfg =
            imm::ComponentConfig{}
                .with_label("Auto")
                .with_absolute_position(rect.x, rect.y)
                .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                              aui::pixels(rect.height)})
                .with_font(aui::UIComponent::DEFAULT_FONT, font_px)
                .with_alignment(aui::TextAlignment::Center)
                .with_custom_background(recessed_well_color())
                .with_border(brass_border_color(85), 1.5f)
                .with_roundness(0.16f)
                .with_custom_text_color(
                    afterhours::Color{g_theme_font.r, g_theme_font.g,
                                      g_theme_font.b, 120});
        imm::div(ctx, imm::mk(parent, id), stub_cfg);
        return false;
    }

    if (selected >= options.size()) selected = 0;
    const bool is_open = (g_open_dropdown_id == id);
    const std::string trigger_label =
        fmt::format("{} {}", options[selected], is_open ? "^" : "v");

    auto trigger_cfg =
        imm::ComponentConfig{}
            .with_label(trigger_label)
            .with_absolute_position(rect.x, rect.y)
            .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                          aui::pixels(rect.height)})
            .with_font(aui::UIComponent::DEFAULT_FONT, font_px)
            .with_alignment(aui::TextAlignment::Center)
            .with_color_usage(aui::Theme::Usage::Primary)
            .with_custom_hover_bg(to_ah_color(g_theme_secondary))
            .with_border(brass_border_color(is_open ? 235 : 170), 2.0f)
            .with_soft_shadow(0.f, 3.f, 6.f, leather_shadow_color(145))
            .with_roundness(0.16f)
            .with_custom_text_color(to_ah_color(g_theme_font))
            .with_text_shadow(text_shadow_color(), 1.2f, 1.2f);

    if (imm::button(ctx, imm::mk(parent, id), trigger_cfg)) {
        if (is_open) {
            g_open_dropdown_id = -1;
        } else {
            g_open_dropdown_id = id;
            g_dropdown_just_opened_this_frame = true;
        }
    }

    if (g_open_dropdown_id != id) {
        return false;
    }

    g_open_dropdown_seen_this_frame = true;
    const float row_h = std::clamp(rect.height, 28.f, 40.f);
    const float list_h = row_h * static_cast<float>(options.size());
    const bool open_above =
        (rect.y + rect.height + list_h + 12.f > static_cast<float>(WIN_H())) &&
        (rect.y - list_h >= 8.f);
    const float list_y =
        open_above ? (rect.y - list_h - 4.f) : (rect.y + rect.height + 4.f);

    // Combined hit bounds for outside-click dismissal
    const float top_y = std::min(rect.y, list_y);
    const float bot_y = std::max(rect.y + rect.height, list_y + list_h);
    g_open_dropdown_bounds =
        raylib::Rectangle{rect.x, top_y, rect.width, bot_y - top_y};

    // Backing leather card behind the dropdown options at overlay layer
    auto tray_bg =
        imm::ComponentConfig{}
            .with_absolute_position(rect.x - 2.f, list_y - 2.f)
            .with_size(aui::ComponentSize{aui::pixels(rect.width + 4.f),
                                          aui::pixels(list_h + 4.f)})
            .with_custom_background(recessed_well_color())
            .with_border(brass_border_color(220), 2.0f)
            .with_soft_shadow(0.f, 6.f, 14.f, leather_shadow_color(200))
            .with_roundness(0.12f)
            .with_render_layer(59);
    imm::div(ctx, imm::mk(parent, id * 100 + 99), tray_bg);

    bool changed = false;
    for (size_t i = 0; i < options.size(); ++i) {
        const float iy = list_y + static_cast<float>(i) * row_h;
        const bool is_sel = (i == selected);
        auto opt_cfg =
            imm::ComponentConfig{}
                .with_label(options[i])
                .with_absolute_position(rect.x, iy)
                .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                              aui::pixels(row_h)})
                .with_font(aui::UIComponent::DEFAULT_FONT, font_px)
                .with_alignment(aui::TextAlignment::Center)
                .with_custom_background(
                    is_sel ? to_ah_color(g_theme_secondary)
                           : recessed_well_color())
                .with_custom_hover_bg(to_ah_color(g_theme_primary))
                .with_roundness(0.08f)
                .with_custom_text_color(is_sel ? to_ah_color(g_theme_accent)
                                               : to_ah_color(g_theme_font))
                .with_text_shadow(text_shadow_color(), 1.0f, 1.0f)
                .with_render_layer(60);
        if (imm::button(ctx, imm::mk(parent, id * 100 + static_cast<int>(i)),
                        opt_cfg)) {
            selected = i;
            g_open_dropdown_id = -1;
            changed = true;
        }
    }
    return changed;
}

bool slider(Context& ctx, afterhours::Entity& parent, int id,
            const raylib::Rectangle& rect, float& value) {
    auto cfg = imm::ComponentConfig{}
                   .with_absolute_position(rect.x, rect.y)
                   .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                                 aui::pixels(rect.height)})
                   .with_color_usage(aui::Theme::Usage::Accent)
                   .with_border(brass_border_color(150), 1.5f)
                   .with_soft_shadow(0.f, 2.f, 5.f, leather_shadow_color(130))
                   .with_roundness(0.18f);
    auto res = imm::slider(ctx, imm::mk(parent, id), value, cfg);
    return static_cast<bool>(res);
}

bool text_input(Context& ctx, afterhours::Entity& parent, int id,
                const raylib::Rectangle& rect, std::string& text,
                size_t max_len) {
    const float font_px = std::clamp(rect.height * 0.55f, 16.f, 36.f);
    auto cfg = imm::ComponentConfig{}
                   .with_absolute_position(rect.x, rect.y)
                   .with_size(aui::ComponentSize{aui::pixels(rect.width),
                                                 aui::pixels(rect.height)})
                   .with_font(aui::UIComponent::DEFAULT_FONT, font_px)
                   .with_custom_background(recessed_well_color())
                   .with_border(brass_border_color(185), 2.0f)
                   .with_soft_shadow(0.f, 2.f, 6.f, leather_shadow_color(150))
                   .with_roundness(0.14f)
                   .with_custom_text_color(to_ah_color(g_theme_font));
    auto res = afterhours::text_input::text_input(ctx, imm::mk(parent, id),
                                                  text, cfg);
    if (max_len > 0 && text.size() > max_len) {
        text.resize(max_len);
    }
    return static_cast<bool>(res);
}

void push_toast(const std::string& msg, int level, float duration) {
    g_pending_toasts.push_back(
        PendingToast{.msg = msg, .level = level, .duration = duration});
}

int draw_toasts(float dt) {
    if (!g_initialized) {
        init(WIN_W(), WIN_H());
    }

    auto& ui_coll = aui::UICollectionHolder::get().collection;
    afterhours::EntityHelper::ScopedCollection guard(g_ui_host_collection);
    g_ui_host_collection.merge_entity_arrays();
    ui_coll.merge_entity_arrays();

    // Flush any queued toasts into afterhours::toast entities.
    if (!g_pending_toasts.empty() && ui_coll.has_singleton<Context>()) {
        auto& ctx = ui_coll.get_singleton<Context>().get().get<Context>();
        ctx.theme = imm::ThemeDefaults::get().get_theme();
        for (const auto& pt : g_pending_toasts) {
            if (pt.level == 1) {
                afterhours::toast::send_warning(ctx, pt.msg, pt.duration);
            } else if (pt.level == 2) {
                afterhours::toast::send_error(ctx, pt.msg, pt.duration);
            } else {
                afterhours::toast::send_info(ctx, pt.msg, pt.duration);
            }
        }
        g_pending_toasts.clear();
        g_ui_host_collection.merge_entity_arrays();
    }

    // Count active (non-expired) toasts before rendering.
    int active_count = 0;
    for (const auto& sp : g_ui_host_collection.get_entities()) {
        if (sp && !sp->cleanup && sp->has<afterhours::toast::Toast>() &&
            !sp->get<afterhours::toast::Toast>().is_expired()) {
            active_count++;
        }
    }
    if (active_count == 0) {
        g_ui_host_collection.cleanup();
        return 0;
    }

    if (ui_coll.has_singleton<Context>()) {
        auto& ctx = ui_coll.get_singleton<Context>().get().get<Context>();
        ctx.render_cmds.clear();
    }

    g_toast_systems.tick(g_ui_host_collection.get_entities_for_mod(), dt);
    g_toast_systems.render(g_ui_host_collection.get_entities_for_mod(), dt);
    g_ui_host_collection.cleanup();
    return active_count;
}

}  // namespace afterhours_ui
