
#include "app.h"

#include <algorithm>
#include <cmath>

#define ENABLE_TRACING 1
#include "tracy.h"
//
#include "keymap.h"
#include "raylib.h"
//

#include "afterhours/src/plugins/screen_transition.h"

#include "../globals.h"
#include "../libraries/shader_library.h"
#include "log.h"
#include "settings.h"
#include "statemanager.h"
#include "simulated_input/simulated_input.h"

// Layered input system
#include "../game_actions.h"
#include "../input_mapping_persistence.h"
#include "../input_mapping_setup.h"
#include "input_helper.h"

#ifdef AFTER_HOURS_ENABLE_MCP
#include <afterhours/src/plugins/mcp_server.h>
#include "afterhours/src/gestures_macos.h"

#include <condition_variable>

extern bool MCP_ENABLED;

namespace {

// AH-13: one screen transition, driven by the pause edge. The
// transition snapshots the previous frame's mainRT and draws over
// the incoming frame; it is skipped headless and under E2E (where
// screenshots must be deterministic). present_render_texture /
// resize_render_target are NOT used: pharmasea owns its own mainRT
// and never initialises the afterhours graphics backend in windowed
// mode, so graphics::get_render_texture() has no texture to present
// or resize there. Wiring those would mean moving mainRT onto the
// backend texture; recorded as the follow-up in the todo.
afterhours::ScreenTransition screen_transition;
bool screen_transition_pending = false;
bool last_paused_state = false;

}  // namespace

namespace {
struct ScreenshotState {
    std::mutex mutex;
    std::condition_variable cv;
    bool requested = false;
    bool ready = false;
    std::vector<uint8_t> data;
};

ScreenshotState& screenshot_state() {
    static ScreenshotState state;
    return state;
}

std::vector<uint8_t> capture_screenshot_png_main_thread() {
    App& app = App::get();
    raylib::Image image = raylib::LoadImageFromTexture(app.get_main_texture());
    if (image.data == nullptr) {
        return {};
    }
    raylib::ImageFlipVertical(&image);

    int file_size = 0;
    unsigned char* png_data =
        raylib::ExportImageToMemory(image, ".png", &file_size);
    raylib::UnloadImage(image);

    if (png_data == nullptr || file_size <= 0) {
        return {};
    }

    std::vector<uint8_t> result(png_data, png_data + file_size);
    raylib::MemFree(png_data);
    return result;
}

std::vector<uint8_t> capture_screenshot_png() {
    auto& state = screenshot_state();
    std::unique_lock<std::mutex> lock(state.mutex);
    state.requested = true;
    state.ready = false;
    state.data.clear();
    state.cv.notify_all();

    if (!state.cv.wait_for(lock, std::chrono::milliseconds(2000),
                           [&state] { return state.ready; })) {
        state.requested = false;
        return {};
    }
    return state.data;
}

void process_screenshot_request_if_needed() {
    auto& state = screenshot_state();
    std::unique_lock<std::mutex> lock(state.mutex);
    if (!state.requested || state.ready) {
        return;
    }
    lock.unlock();

    std::vector<uint8_t> data = capture_screenshot_png_main_thread();

    lock.lock();
    state.data = std::move(data);
    state.ready = true;
    state.requested = false;
    lock.unlock();
    state.cv.notify_all();
}

void init_mcp_server() {
    if (!MCP_ENABLED) {
        return;
    }

    afterhours::mcp::MCPConfig config;
    config.get_screen_size = []() { return std::make_pair(WIN_W(), WIN_H()); };
    config.capture_screenshot = capture_screenshot_png;
    config.mouse_move = [](int x, int y) {
        raylib::Rectangle rect{static_cast<float>(x), static_cast<float>(y),
                               1.0f, 1.0f};
        input_injector::schedule_mouse_click_at(rect);
    };
    config.mouse_click = [](int x, int y, int /* button */) {
        raylib::Rectangle rect{static_cast<float>(x), static_cast<float>(y),
                               1.0f, 1.0f};
        input_injector::schedule_mouse_click_at(rect);
        input_injector::inject_scheduled_click();
    };
    config.key_down = [](int keycode) {
        input_injector::set_key_down(keycode);
    };
    config.key_up = [](int keycode) { input_injector::set_key_up(keycode); };

    afterhours::mcp::init(config);
}
}  // namespace
#endif

App App::instance;
bool App::created = false;

void App::create(const AppSettings& pt) {
    if (created) {
        log_error("Trying to create App twice");
        return;
    }
    new (&instance) App(pt);
    created = true;
}

App& App::get() {
    if (!created) {
        log_error("trying to fetch app but none was created");
    }
    return instance;
}

void App::start_post_processing() {
    if (!Settings::get().data.enable_postprocessing) return;
    auto post_processing_shader = ShaderLibrary::get().get("post_processing");
    raylib::BeginShaderMode(post_processing_shader);
}

void App::end_post_processing() {
    if (!Settings::get().data.enable_postprocessing) return;
    raylib::EndShaderMode();
}

App::App(const AppSettings& settings) {
    // This goes above Init since that loves to spew errors
    afterhours::graphics::set_trace_log_level(settings.logLevel);
    //
    width = settings.width;
    height = settings.height;
    use_headless = settings.headless;

    if (use_headless) {
        // No window at all (upstream headless GL backend); drawing
        // goes to the backend's render texture, read via mainRT.
        afterhours::graphics::Config cfg;
        cfg.display = afterhours::graphics::DisplayMode::Headless;
        cfg.width = width;
        cfg.height = height;
        cfg.target_fps = settings.fps;
        cfg.title = settings.title;
        if (headless_backend.init(cfg)) {
            mainRT = headless_backend.get_render_texture();
        } else {
            log_warn("headless backend failed, falling back to window");
            use_headless = false;
        }
    }

    if (!use_headless) {
        raylib::SetTargetFPS(settings.fps);
        raylib::InitWindow(width, height, settings.title);
        afterhours::gestures::install_pinch_monitor();
        mainRT = raylib::LoadRenderTexture(width, height);
    }

    KeyMap::create();
}

void App::loadLayers(const std::vector<Layer*>& layers) {
    for (auto it = layers.rbegin(); it != layers.rend(); ++it) {
        layerstack[++max_layer] = *it;
    }
    log_info("Loaded {} layers", max_layer);
}

App::~App() {
    screen_transition.shutdown();
    if (use_headless) {
        headless_backend.shutdown();
    } else {
        UnloadRenderTexture(mainRT);
    }
    // TODO do we need to / can we remove mainRT from globals
}

void App::close() { running = false; }

void App::note_frame(float dt) {
    frame_stats.add(dt);
    frame_times[frame_time_next] = dt * 1000.f;
    frame_time_next = (frame_time_next + 1) % (int) frame_times.size();
    if (frame_time_count < (int) frame_times.size()) frame_time_count++;
}

std::optional<float> App::p99_frame_ms() const {
    if (frame_time_count == 0) return std::nullopt;
    std::array<float, 1024> sorted = frame_times;
    std::sort(sorted.begin(), sorted.begin() + frame_time_count);
    int idx = (int) std::ceil(0.99f * (float) frame_time_count) - 1;
    return sorted[std::clamp(idx, 0, frame_time_count - 1)];
}

void App::run() {
#ifdef ENABLE_TRACING
    log_info("Tracing is enabled");
#else
    log_info("Tracing is not enabled");
#endif

    for (Layer* layer : layerstack) {
        if (layer) layer->onStartup();
    }

#ifdef AFTER_HOURS_ENABLE_MCP
    init_mcp_server();
#endif

    running = true;
#ifndef NDEBUG
    float step_credit = 0.f;
#endif
    auto last_tick = std::chrono::high_resolution_clock::now();
    while (running && (use_headless || !raylib::WindowShouldClose())) {
        float dt = raylib::GetFrameTime();
        if (use_headless) {
            // No window clock headless; use real elapsed time.
            auto now = std::chrono::high_resolution_clock::now();
            dt = std::chrono::duration<float>(now - last_tick).count();
            last_tick = now;
            if (dt > 0.1f) dt = 0.1f;
        }
        note_frame(dt);
        int steps = 1;
#ifndef NDEBUG
        // E2E time-scale: substep the update, draw once.
        if (E2E_ENABLED && E2E_TIME_SCALE > 1.f) {
            step_credit += E2E_TIME_SCALE;
            steps = (int) step_credit;
            step_credit -= (float) steps;
        }
#endif
        for (int i = 0; i < steps; i++) update(dt);
        draw(dt);
    }

#ifdef AFTER_HOURS_ENABLE_MCP
    if (MCP_ENABLED) {
        afterhours::mcp::shutdown();
    }
#endif

    simulated_input::stop();
    if (!use_headless) raylib::CloseWindow();
}

void App::update(float dt) {
    TRACY_ZONE_SCOPED;

    // Check for resolution changes via window_manager component
    if (!use_headless) {
        auto current_resolution =
            afterhours::window_manager::fetch_current_resolution();
        if (!(current_resolution == last_resolution)) {
            log_trace("Resolution changed from {}x{} to {}x{}",
                      last_resolution.width, last_resolution.height,
                      current_resolution.width, current_resolution.height);

            width = current_resolution.width;
            height = current_resolution.height;
            last_resolution = current_resolution;

            __WIN_W = width;
            __WIN_H = height;

            UnloadRenderTexture(mainRT);
            mainRT = raylib::LoadRenderTexture(width, height);
        }
    }

#ifdef AFTER_HOURS_ENABLE_MCP
    if (MCP_ENABLED) {
        afterhours::mcp::update();
        input_injector::update_key_hold(dt);
    }
#endif

    // AH-13: pause-edge detection for the screen transition. The
    // snapshot must come from the previous frame's mainRT, so only
    // arm it here; draw() begins it before rendering the new frame.
    if (!use_headless && !E2E_ENABLED) {
        const bool paused = GameState::get().is(game::State::Paused);
        if (paused != last_paused_state) {
            last_paused_state = paused;
            screen_transition.set_kind(
                paused ? afterhours::TransitionKind::FadeToBlack
                         : afterhours::TransitionKind::CrossDissolve);
            screen_transition_pending = true;
        }
    }

    // Reset per-frame synthetic input state before polling
    input_injector::reset_frame();

    // Poll input for all states (menu and game)
    input_helper::poll(dt);

    for (Layer* layer : layerstack) {
        if (layer) layer->onUpdate(dt);
    }

    // Replay recorded input and handle bypass injections/holds
    simulated_input::update(dt);
}

void App::draw(float dt) {
    TRACY_ZONE_SCOPED;

    // AH-13: snapshot the outgoing frame before the incoming one is
    // drawn into mainRT. Guarded to the same conditions as the arming
    // above, and to a live transition texture of the current size.
    if (screen_transition_pending && !use_headless && !E2E_ENABLED) {
        screen_transition_pending = false;
        screen_transition.init(width, height);
        screen_transition.begin(mainRT.texture);
    }

    draw_all_to_texture(dt);
#ifdef AFTER_HOURS_ENABLE_MCP
    if (MCP_ENABLED) {
        process_screenshot_request_if_needed();
    }
#endif
    render_to_screen();

#ifdef AFTER_HOURS_ENABLE_MCP
    if (MCP_ENABLED) {
        input_injector::release_scheduled_click();
    }
#endif

    TRACY_FRAME_MARK("app::loop");
}

void App::draw_all_to_texture(float dt) {
    TRACY_ZONE_SCOPED;

    raylib::BeginTextureMode(mainRT);
    for (Layer* layer : layerstack) {
        if (layer) layer->onDraw(dt);
    }
    raylib::EndTextureMode();
}

void App::render_to_screen() {
    TRACY_ZONE_SCOPED;
    if (use_headless) return;

    raylib::BeginDrawing();
    {
        App::start_post_processing();
        {
            DrawTextureRec(mainRT.texture, {0, 0, width * 1.f, -height * 1.f},
                           {0, 0}, WHITE);
        }
        App::end_post_processing();
        // AH-13: overlay the transition over the presented frame, in
        // the same full-window dest the blit above uses.
        if (screen_transition.active()) {
            screen_transition.draw(
                Rectangle{0.f, 0.f, (float) width, (float) height});
            screen_transition.tick(raylib::GetFrameTime());
        }
    }
    raylib::EndDrawing();
}
