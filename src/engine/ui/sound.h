
#pragma once

#include "../../globals.h"
#include "../../strings.h"
#include "afterhours/src/plugins/audio_helpers.h"
#include "afterhours/src/plugins/sound_system.h"

// Helper wrappers for cleaner sound/music API access
// Usage: Sounds::play(strings::sounds::SoundId::CLICK)
//        Music::play(strings::music::THEME)

struct Sounds {
    static afterhours::sound_system::SoundLibrary& get() {
        return afterhours::sound_system::SoundLibrary::get();
    }

    static void play(strings::sounds::SoundId id) {
        if (!ENABLE_SOUND) return;
        get().play(strings::sounds::to_name(id));
    }

    static void play(const char* name) {
        if (!ENABLE_SOUND) return;
        get().play(name);
    }

    static void play_random_match(const std::string& prefix) {
        if (!ENABLE_SOUND) return;
        get().play_random_match(prefix);
    }
};

struct Music {
    static afterhours::sound_system::MusicLibrary& get() {
        return afterhours::sound_system::MusicLibrary::get();
    }

    // TODO music stops playing when you grab title bar
    static void play(const std::string& name) {
        auto& m = get().get(name);
        if (!raylib::IsMusicStreamPlaying(m)) {
            afterhours::PlayMusicStream(m);
        }
    }

    static raylib::Music& stream(const std::string& name) {
        return get().get(name);
    }

    // AH-09: upstream music-stream wrappers. Pause/resume keep the
    // stream position (raylib resumes from where it paused); play()
    // above must not be used to resume, since a paused stream reports
    // not-playing and PlayMusicStream restarts it from the top.
    static void pause(const std::string& name) {
        if (get().contains(name)) {
            afterhours::PauseMusicStream(get().get(name));
        }
    }

    static void resume(const std::string& name) {
        if (get().contains(name)) {
            afterhours::ResumeMusicStream(get().get(name));
        }
    }

    static void set_pitch(const std::string& name, float pitch) {
        if (get().contains(name)) {
            afterhours::SetMusicPitch(get().get(name), pitch);
        }
    }

    static void set_pan(const std::string& name, float pan) {
        if (get().contains(name)) {
            afterhours::SetMusicPan(get().get(name), pan);
        }
    }

    static float time_played(const std::string& name) {
        if (!get().contains(name)) return 0.f;
        return afterhours::GetMusicTimePlayed(get().get(name));
    }

    static void seek(const std::string& name, float position) {
        if (get().contains(name)) {
            afterhours::SeekMusicStream(get().get(name), position);
        }
    }
};

namespace ui {

namespace sounds {
inline void select() { Sounds::play(strings::sounds::SoundId::SELECT); }
inline void click() { Sounds::play(strings::sounds::SoundId::CLICK); }
}  // namespace sounds

}  // namespace ui
