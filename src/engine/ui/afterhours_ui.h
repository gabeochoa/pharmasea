#pragma once

#include <functional>
#include <string>
#include <vector>

#include "raylib.h"

namespace afterhours {
struct Entity;
namespace ui {
enum class DefaultAction;
template<typename InputAction>
struct UIContext;
}  // namespace ui
}  // namespace afterhours

namespace afterhours_ui {

using Context = afterhours::ui::UIContext<afterhours::ui::DefaultAction>;

// Initialize the isolated afterhours::ui EntityCollection, SystemManager,
// FontManager, and ThemeDefaults. Call once after Preload::get() has loaded
// fonts and UI_THEME.
void init(int width, int height);

// Update the UI resolution singleton when the window resizes.
void on_resize(int width, int height);

// Push pharmasea's font and UI_THEME colours into afterhours::ui.
void set_theme_and_font(raylib::Font font, raylib::Color font_col,
                        raylib::Color darkfont_col, raylib::Color bg_col,
                        raylib::Color primary_col, raylib::Color secondary_col,
                        raylib::Color accent_col, raylib::Color error_col);

// Re-sync cached theme & font into afterhours::ui's ThemeDefaults/FontManager.
void sync_theme();

// Run one complete afterhours::ui frame (pre-update -> build_fn ->
// post-update/layout -> render) inside the isolated UI EntityCollection.
// Safe to call from any Layer::onDraw(dt) while unmigrated layers still
// use the legacy ui:: namespace.
void run_screen(float dt,
                std::function<void(afterhours::Entity&, Context&)> build_fn);

// Convenience helpers matching pharmasea's SVGRenderer button/text rects.
bool svg_button(Context& ctx, afterhours::Entity& parent, int id,
                const raylib::Rectangle& rect, const std::string& label,
                bool transparent = false);

void svg_text(Context& ctx, afterhours::Entity& parent, int id,
              const raylib::Rectangle& rect, const std::string& label,
              float font_size_px = 0.f, bool accent_color = false);

// Dark-backed label banner (used by RoundEndReasonLayer, etc.).
void label_box(Context& ctx, afterhours::Entity& parent, int id,
               const raylib::Rectangle& rect, const std::string& label,
               float font_size_px = 0.f);

// Solid rounded background panel.
void panel(Context& ctx, afterhours::Entity& parent, int id,
           const raylib::Rectangle& rect, raylib::Color bg);

bool checkbox(Context& ctx, afterhours::Entity& parent, int id,
              const raylib::Rectangle& rect, bool& value);

bool dropdown(Context& ctx, afterhours::Entity& parent, int id,
              const raylib::Rectangle& rect,
              const std::vector<std::string>& options, size_t& selected);

bool slider(Context& ctx, afterhours::Entity& parent, int id,
            const raylib::Rectangle& rect, float& value);

bool text_input(Context& ctx, afterhours::Entity& parent, int id,
                const raylib::Rectangle& rect, std::string& text,
                size_t max_len = 0);

// Queue a toast into afterhours::toast (level: 0=info, 1=warning, 2=error).
void push_toast(const std::string& msg, int level, float duration = 5.f);

// Tick and render active afterhours::toast entities; returns count drawn.
int draw_toasts(float dt);

}  // namespace afterhours_ui
