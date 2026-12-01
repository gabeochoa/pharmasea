
#pragma once

#include <functional>
#include <iostream>
#include <stack>
#include <vector>

#include "log.h"
#include "singleton.h"

template<typename T>
struct StateManager2 {
    // TODO(threading): Today this is a process-wide singleton and the host runs
    // a dedicated server thread. That means `MenuState`/`GameState` can be
    // read on the server thread (e.g. for state packets) while being mutated
    // on the main thread (UI/input/client receive), which is a data race.
    //
    // Planned fix (Option B): make the server thread NOT touch this singleton.
    // Instead, send state transitions main->server via a queue, and keep a
    // server-local cached copy for packet emission. This preserves "client is
    // king in menus, host is king in game" without sharing the same object
    // across threads.
    [[nodiscard]] T read() const { return state; }
    [[nodiscard]] T previous() const { return prev.top(); }

    T go_back() {
        log_info("going from {} to {}", state, prev.top());
        state = prev.top();
        prev.pop();
        return state;
    }

    void clear_history() {
        while (!prev.empty()) prev.pop();
    }

    [[nodiscard]] bool is(T s) const { return state == s; }
    [[nodiscard]] bool is_not(T s) const { return state != s; }
    [[nodiscard]] inline std::string_view tostring() const {
        return magic_enum::enum_name(state);
    }

    void register_on_change(const std::function<void(T, T)>& nfunc) {
        on_change_action_list.push_back(nfunc);
    }

    void set(T ns) {
        if (state == ns) return;
        log_info("trying to set state to {} (was {})", ns, state);
        prev.push(state);
        state = ns;

        // Note: this is just for dev to figure out if
        //       we have any issues in our logic that allows circular visits
        if (prev.size() >= 10) {
            log_warn("prev state getting large: {}", prev.size());
            // TODO at some point we could condense the results if there is a
            // loop
        }

        call_on_change(ns, prev.top());
    }

    virtual T default_value() const = 0;

    void reset() {
        clear_history();
        set(default_value());
    }

    virtual ~StateManager2() {}

   private:
    void call_on_change(T ns, T os) {
        for (const auto& func : on_change_action_list) {
            if (func) func(ns, os);
        }
    }

    std::stack<T> prev;
    std::vector<std::function<void(T, T)>> on_change_action_list;
    T state;
};

namespace menu {
enum struct State {
    Root = 0,
    About = 1,
    Network = 2,
    Settings = 3,
    Game = 4,

    UI = 99,
};

inline std::ostream& operator<<(std::ostream& os, const State& state) {
    os << "Menu::State " << magic_enum::enum_name(state);
    return os;
}

}  // namespace menu

SINGLETON_FWD(MenuState)
struct MenuState : public StateManager2<menu::State> {
    SINGLETON(MenuState)

    virtual menu::State default_value() const override {
        return menu::State::Root;
    }

    [[nodiscard]] bool is_in_menu() const { return is_not(menu::State::Game); }
    [[nodiscard]] bool in_game() const { return is(menu::State::Game); }

    [[nodiscard]] static constexpr bool is_legal_transition(
        menu::State from, menu::State to) {
        if (from == to) return true;
        switch (from) {
            case menu::State::Root:
                return to == menu::State::Network ||
                       to == menu::State::Settings ||
                       to == menu::State::About;
            case menu::State::Network:
                return to == menu::State::Game || to == menu::State::Root;
            case menu::State::Settings:
                return to == menu::State::Root;
            case menu::State::Game:
                return to == menu::State::Settings ||
                       to == menu::State::Root;
            case menu::State::About:
                return to == menu::State::Root;
            case menu::State::UI:
                return false;
        }
        return false;
    }

    [[nodiscard]] static constexpr bool is_host_sync_legal(
        menu::State from, menu::State to) {
        return from == menu::State::Network && to == menu::State::Game;
    }

    bool transition_to(menu::State next) {
        const bool legal = is_legal_transition(read(), next);
        if (!legal) {
            log_warn("MenuState illegal transition {} -> {}", tostring(),
                     magic_enum::enum_name(next));
        }
        set(next);
        return legal;
    }

    [[nodiscard]] static bool s_in_game() { return MenuState::get().in_game(); }
    [[nodiscard]] static bool s_is_game(menu::State ms) {
        return ms == menu::State::Game;
    }
};

namespace game {
enum State {
    InMenu = 0,
    Lobby = 1,
    InGame = 2,
    Paused = 4,
    ModelTest = 7,
    LoadSaveRoom = 8,
};

inline std::ostream& operator<<(std::ostream& os, const State& state) {
    os << "Game::State " << magic_enum::enum_name(state);
    return os;
}

}  // namespace game

SINGLETON_FWD(GameState)
struct GameState : public StateManager2<game::State> {
    SINGLETON(GameState)

    virtual game::State default_value() const override {
        return game::State::InMenu;
    }

    [[nodiscard]] static constexpr bool is_legal_transition(
        game::State from, game::State to) {
        if (from == to) return true;
        switch (from) {
            case game::State::InMenu:
                return to == game::State::Lobby;
            case game::State::Lobby:
                return to == game::State::InGame ||
                       to == game::State::ModelTest ||
                       to == game::State::LoadSaveRoom ||
                       to == game::State::Paused;
            case game::State::InGame:
                // The lobby trigger areas are physically reachable
                // from InGame (the lobby building is not unloaded), so
                // entering the ModelTest museum from there must be
                // legal too; previously this warned and relied on
                // transition_to() applying the state anyway.
                return to == game::State::Lobby ||
                       to == game::State::Paused ||
                       to == game::State::ModelTest;
            case game::State::ModelTest:
                return to == game::State::Lobby ||
                       to == game::State::InGame ||
                       to == game::State::Paused;
            case game::State::LoadSaveRoom:
                return to == game::State::Lobby ||
                       to == game::State::InGame ||
                       to == game::State::Paused;
            case game::State::Paused:
                return false;
        }
        return false;
    }

    bool transition_to(game::State next) {
        const bool legal = is_legal_transition(read(), next);
        if (!legal) {
            log_warn("GameState illegal transition {} -> {}", tostring(),
                     magic_enum::enum_name(next));
        }
        set(next);
        return legal;
    }

    game::State pause() {
        if (is_paused()) {
            return go_back();
        }
        transition_to(game::State::Paused);
        return read();
    }

    [[nodiscard]] bool is_paused() const { return is(game::State::Paused); }

    [[nodiscard]] bool is_paused_in(game::State s) const {
        return is(game::State::Paused) && previous() == s;
    }

    [[nodiscard]] bool is_update_state(game::State s) const {
        return s != game::State::Paused && s != game::State::InMenu;
    }

    [[nodiscard]] bool should_update() const { return is_update_state(read()); }

    // Basically we want to know if the prev state was an updatable state
    // this is so that if we are paused we can still render whats underneath
    [[nodiscard]] bool should_prev_update() const {
        if (read() != game::State::Paused) return false;
        return is_update_state(previous());
    }

    [[nodiscard]] bool is_lobby_like() const { return is(game::State::Lobby); }

    // This means whether or not we should run certain things like:
    // - world timer
    // - pipe matching
    // - map validation
    [[nodiscard]] bool is_game_like() const { return is(game::State::InGame); }

    [[nodiscard]] bool should_render_timer() const {
        return is(game::State::InGame);
    }

    void transition_to_game() { transition_to(game::State::InGame); }
    void transition_to_lobby() { transition_to(game::State::Lobby); }
    void transition_to_model_test() {
        transition_to(game::State::ModelTest);
    }
    void transition_to_load_save_room() {
        transition_to(game::State::LoadSaveRoom);
    }
};
