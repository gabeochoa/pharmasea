#pragma once

#include "../engine.h"
#include "../engine/toastmanager.h"
#include "../engine/ui/afterhours_ui.h"
#include "../external_include.h"
#include "base_game_renderer.h"

struct ToastLayer : public BaseGameRendererLayer {
    ToastLayer() : BaseGameRendererLayer("Toasts") {}

    virtual void onUpdate(float) override {
        // Drain legacy TOASTS queue into afterhours::toast.
        for (const auto& t : TOASTS) {
            int level = 0;
            if (t.type == AnnouncementType::Warning) level = 1;
            if (t.type == AnnouncementType::Error) level = 2;
            afterhours_ui::push_toast(t.msg, level, t.timeToShow);
        }
        TOASTS.clear();
    }

    virtual bool shouldSkipRender() override { return false; }

    virtual void onDraw(float dt) override {
        if (!baseShouldRender()) {
            TOASTS_DRAWN_LAST_FRAME = 0;
            return;
        }
        TOASTS_DRAWN_LAST_FRAME = afterhours_ui::draw_toasts(dt);
    }

    virtual void onDrawUI(float) override {}
};
