
#include "networklayer.h"

#include <regex>

#include "../ah.h"
#include "../components/has_name.h"
#include "../engine/input_utilities.h"
#include "../engine/toastmanager.h"
#include "../local_ui.h"
#include "../network/network.h"

std::unique_ptr<network::Info> network_info;

using namespace ui;

bool validate_ip(const std::string& ip) {
    const static std::regex ip_regex(
        R"(^(?:(?:25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(?:25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");
    return std::regex_match(ip, ip_regex);
}

NetworkLayer::NetworkLayer()
    : Layer("Network"),
      ui_context(std::make_shared<ui::UIContext>()),
      lobby_screen("lobby_screen"),
      join_lobby_screen("join_lobby_screen"),
      username_screen("username_screen"),
      network_selection_screen("network_selection_screen") {}

void NetworkLayer::NetworkLayer::onStartup() {
    if (network_info) {
        if (!Settings::get().data.username.empty()) {
            network_info->lock_in_username();
        }
    }
}

NetworkLayer::~NetworkLayer() { network::Info::shutdown_connections(); }

void NetworkLayer::handleInput() {
    if (MenuState::get().is_not(menu::State::Network)) return;

    if (afterhours::input_ext::is_any_button_just_pressed(
            KeyMap::get_valid_inputs(menu::State::UI, InputName::MenuBack))) {
        MenuState::get().go_back();
        return;
    }
}

void NetworkLayer::onUpdate(float dt) {
    // NOTE: this has to go above the checks since it always has to run
    network_info->tick(dt);

    handleInput();
}

void NetworkLayer::handle_announcements() {
    if (!network_info->client) return;

    for (const auto& info : network_info->client->announcements) {
        log_info("Announcement: {}", info.message);
        TOASTS.push_back({.msg = info.message, .timeToShow = 5});
    }
    network_info->client->announcements.clear();
}

void NetworkLayer::draw_username_picker(afterhours::Entity& root,
                                        afterhours_ui::Context& ctx, float) {
    afterhours_ui::svg_text(
        ctx, root, 401, username_screen.rect("UsernameText"),
        translation_lookup(TranslatableString(strings::i18n::USERNAME)), 28.f);

    auto name = username_screen.rect("PlayerUsernameInputText");
    afterhours_ui::text_input(ctx, root, 402, name,
                              Settings::get().data.username,
                              network::MAX_NAME_LENGTH);

    if (afterhours_ui::svg_button(
            ctx, root, 403, username_screen.rect("SaveButton"),
            translation_lookup(TranslatableString(strings::i18n::LOCK_IN)))) {
        network_info->lock_in_username();
        Settings::get().write_save_file();
    }

    if (afterhours_ui::svg_button(
            ctx, root, 404, username_screen.rect("BackButton"),
            translation_lookup(
                TranslatableString(strings::i18n::BACK_BUTTON)))) {
        MenuState::get().go_back();
    }
}

void NetworkLayer::draw_role_selector_screen(afterhours::Entity& root,
                                             afterhours_ui::Context& ctx,
                                             float) {
    auto host_button_text =
        network::LOCAL_ONLY ? strings::i18n::START : strings::i18n::HOST;
    if (afterhours_ui::svg_button(
            ctx, root, 410, network_selection_screen.rect("HostButton"),
            translation_lookup(TranslatableString(host_button_text)))) {
        log_info("Host button clicked - attempting to set role to Host");
        network_info->set_role(network::Info::Role::s_Host);
        log_info("Host button clicked - set_role call completed");
    }

    if (!network::LOCAL_ONLY) {
        if (afterhours_ui::svg_button(
                ctx, root, 411, network_selection_screen.rect("JoinButton"),
                translation_lookup(TranslatableString(strings::i18n::JOIN)))) {
            network_info->set_role(network::Info::Role::s_Client);
        }
    }

    if (afterhours_ui::svg_button(
            ctx, root, 412, network_selection_screen.rect("BackButton"),
            translation_lookup(
                TranslatableString(strings::i18n::BACK_BUTTON)))) {
        MenuState::get().clear_history();
        MenuState::get().transition_to(menu::State::Root);
    }

    {
        afterhours_ui::svg_text(
            ctx, root, 413, network_selection_screen.rect("UsernameText"),
            translation_lookup(TranslatableString(strings::i18n::USERNAME)),
            24.f);

        afterhours_ui::svg_text(
            ctx, root, 414, network_selection_screen.rect("PlayerUsernameText"),
            Settings::get().data.username, 34.f);

        bool show_edit_button =
            network_info->client
                ? network_info->client->remote_players.size() <= 1
                : true;

        if (show_edit_button) {
            if (afterhours_ui::svg_button(
                    ctx, root, 415, network_selection_screen.rect("EditButton"),
                    translation_lookup(
                        TranslatableString(strings::i18n::EDIT)))) {
                network_info->unlock_username();
            }
        }
    }
}

void NetworkLayer::draw_connected_screen(afterhours::Entity& root,
                                         afterhours_ui::Context& ctx, float) {
    {
        afterhours_ui::svg_text(ctx, root, 420, lobby_screen.rect("LobbyText"),
                                "Lobby", 24.f);

        Rectangle lobby_area = lobby_screen.rect("LobbyPlayersText");

        int num_players =
            std::max(1, (int) network_info->client->remote_players.size());

        float min_name_height = lobby_screen.scale_to_resolution(32.f);
        float max_name_height = lobby_screen.scale_to_resolution(64.f);
        float height_per = std::min(
            max_name_height,
            std::max(min_name_height, lobby_area.height / num_players));

        Rectangle player_name{lobby_area.x, lobby_area.y, lobby_area.width,
                              height_per};

        auto remote_players = network_info->client->remote_players;
        int pid = 450;

        if (!network_info->is_host() && remote_players.empty()) {
            afterhours_ui::svg_text(ctx, root, pid++, player_name,
                                    Settings::get().data.username, 28.f);
            player_name.y += height_per;
        }

        for (const auto& kv : network_info->client->remote_players) {
            afterhours_ui::svg_text(
                ctx, root, pid++, player_name,
                fmt::format("{}({})", kv.second->get<HasName>().name(),
                            kv.first),
                28.f);
            player_name.y += height_per;
        }
    }

    {
        if (network_info->is_host()) {
            if (afterhours_ui::svg_button(
                    ctx, root, 421, lobby_screen.rect("StartButton"),
                    translation_lookup(
                        TranslatableString(strings::i18n::START)))) {
                MenuState::get().transition_to(menu::State::Game);
                GameState::get().transition_to_lobby();
                network_info->send_current_menu_state();
            }
        }

        auto disconnect_text = network::LOCAL_ONLY ? strings::i18n::BACK_BUTTON
                                                   : strings::i18n::DISCONNECT;
        if (afterhours_ui::svg_button(
                ctx, root, 422, lobby_screen.rect("DisconnectButton"),
                translation_lookup(TranslatableString(disconnect_text)))) {
            if (network::LOCAL_ONLY) {
                MenuState::get().clear_history();
                MenuState::get().transition_to(menu::State::Root);
            } else {
                network::Info::reset_connections();
            }
        }
    }

    {
        afterhours_ui::svg_text(ctx, root, 423, lobby_screen.rect("IPAddrText"),
                                "IP Address", 24.f);

        auto ip = should_show_host_ip ? network::my_remote_ip_address
                                      : "***.***.***.***";
        afterhours_ui::svg_text(ctx, root, 424,
                                lobby_screen.rect("IPAddrValueText"), ip, 24.f);

        strings::i18n show_hide_host_ip_text = should_show_host_ip
                                                   ? strings::i18n::HIDE_IP
                                                   : strings::i18n::SHOW_IP;
        if (afterhours_ui::svg_button(
                ctx, root, 425, lobby_screen.rect("ShowHideButton"),
                translation_lookup(
                    TranslatableString(show_hide_host_ip_text)))) {
            should_show_host_ip = !should_show_host_ip;
        }

        if (afterhours_ui::svg_button(
                ctx, root, 426, lobby_screen.rect("CopyButton"),
                translation_lookup(
                    TranslatableString(strings::i18n::COPY_IP)))) {
            ext::set_clipboard_text(my_ip_address.c_str());
        }
    }

    {
        afterhours_ui::svg_text(
            ctx, root, 427, lobby_screen.rect("UsernameText"),
            translation_lookup(TranslatableString(strings::i18n::USERNAME)),
            24.f);

        afterhours_ui::svg_text(ctx, root, 428,
                                lobby_screen.rect("PlayerUsernameText"),
                                Settings::get().data.username, 34.f);

        bool show_edit_button =
            network_info->client
                ? network_info->client->remote_players.size() <= 1
                : true;

        if (show_edit_button) {
            if (afterhours_ui::svg_button(
                    ctx, root, 429, lobby_screen.rect("EditButton"),
                    translation_lookup(
                        TranslatableString(strings::i18n::EDIT)))) {
                network_info->unlock_username();
            }
        }
    }
}

void NetworkLayer::draw_ip_input_screen(afterhours::Entity& root,
                                        afterhours_ui::Context& ctx, float) {
    {
        afterhours_ui::svg_text(
            ctx, root, 430, join_lobby_screen.rect("IPAddrText"),
            translation_lookup(TranslatableString(strings::i18n::ENTER_IP)),
            24.f);

        auto control = join_lobby_screen.rect("IPAddrInput");
        afterhours_ui::text_input(ctx, root, 431, control,
                                  network_info->host_ip_address(), 15);
    }

    {
        if (afterhours_ui::svg_button(
                ctx, root, 432, join_lobby_screen.rect("LoadLastUsedButton"),
                translation_lookup(
                    TranslatableString(strings::i18n::LOAD_LAST_IP)))) {
            network_info->host_ip_address() = Settings::get().last_used_ip();
        }

        if (afterhours_ui::svg_button(
                ctx, root, 433, join_lobby_screen.rect("ConnectButton"),
                translation_lookup(TranslatableString(strings::i18n::START)))) {
            Settings::get().update_last_used_ip_address(
                network_info->host_ip_address());
            network_info->lock_in_ip();
            Settings::get().write_save_file();
        }
    }

    {
        afterhours_ui::svg_text(
            ctx, root, 434, join_lobby_screen.rect("UsernameText"),
            translation_lookup(TranslatableString(strings::i18n::USERNAME)),
            24.f);

        afterhours_ui::svg_text(ctx, root, 435,
                                join_lobby_screen.rect("PlayerUsernameText"),
                                Settings::get().data.username, 34.f);

        if (afterhours_ui::svg_button(
                ctx, root, 436, join_lobby_screen.rect("EditButton"),
                translation_lookup(TranslatableString(strings::i18n::EDIT)))) {
            network_info->unlock_username();
        }
    }
}

void NetworkLayer::draw_screen(float dt) {
    if (network_info->missing_username()) {
        username_screen.draw_background();
        bool do_save = false;
        bool do_back = false;
        afterhours_ui::run_screen(
            dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
                afterhours_ui::svg_text(
                    ctx, root, 401, username_screen.rect("UsernameText"),
                    translation_lookup(
                        TranslatableString(strings::i18n::USERNAME)),
                    28.f);

                auto name = username_screen.rect("PlayerUsernameInputText");
                afterhours_ui::text_input(ctx, root, 402, name,
                                          Settings::get().data.username,
                                          network::MAX_NAME_LENGTH);

                if (afterhours_ui::svg_button(
                        ctx, root, 403, username_screen.rect("SaveButton"),
                        translation_lookup(
                            TranslatableString(strings::i18n::LOCK_IN)))) {
                    do_save = true;
                }

                if (afterhours_ui::svg_button(
                        ctx, root, 404, username_screen.rect("BackButton"),
                        translation_lookup(
                            TranslatableString(strings::i18n::BACK_BUTTON)))) {
                    do_back = true;
                }
            });
        if (do_save) {
            network_info->lock_in_username();
            Settings::get().write_save_file();
        } else if (do_back) {
            MenuState::get().go_back();
        }
        return;
    }

    if (network_info->missing_role()) {
        network_selection_screen.draw_background();
        bool do_host = false;
        bool do_join = false;
        bool do_back = false;
        bool do_edit = false;
        afterhours_ui::run_screen(
            dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
                auto host_button_text = network::LOCAL_ONLY
                                            ? strings::i18n::START
                                            : strings::i18n::HOST;
                if (afterhours_ui::svg_button(
                        ctx, root, 410,
                        network_selection_screen.rect("HostButton"),
                        translation_lookup(
                            TranslatableString(host_button_text)))) {
                    do_host = true;
                }
                if (!network::LOCAL_ONLY) {
                    if (afterhours_ui::svg_button(
                            ctx, root, 411,
                            network_selection_screen.rect("JoinButton"),
                            translation_lookup(
                                TranslatableString(strings::i18n::JOIN)))) {
                        do_join = true;
                    }
                }
                if (afterhours_ui::svg_button(
                        ctx, root, 412,
                        network_selection_screen.rect("BackButton"),
                        translation_lookup(
                            TranslatableString(strings::i18n::BACK_BUTTON)))) {
                    do_back = true;
                }
                afterhours_ui::svg_text(
                    ctx, root, 413,
                    network_selection_screen.rect("UsernameText"),
                    translation_lookup(
                        TranslatableString(strings::i18n::USERNAME)),
                    24.f);
                afterhours_ui::svg_text(
                    ctx, root, 414,
                    network_selection_screen.rect("PlayerUsernameText"),
                    Settings::get().data.username, 34.f);
                bool show_edit_button =
                    network_info->client
                        ? network_info->client->remote_players.size() <= 1
                        : true;
                if (show_edit_button &&
                    afterhours_ui::svg_button(
                        ctx, root, 415,
                        network_selection_screen.rect("EditButton"),
                        translation_lookup(
                            TranslatableString(strings::i18n::EDIT)))) {
                    do_edit = true;
                }
            });
        // Execute network/world mutations OUTSIDE run_screen's ScopedCollection
        // so Server/Map creation doesn't touch the UI entity collection (G-M10).
        if (do_host) {
            log_info("Host button clicked - attempting to set role to Host");
            network_info->set_role(network::Info::Role::s_Host);
            log_info("Host button clicked - set_role call completed");
        } else if (do_join) {
            network_info->set_role(network::Info::Role::s_Client);
        } else if (do_back) {
            MenuState::get().clear_history();
            MenuState::get().transition_to(menu::State::Root);
        } else if (do_edit) {
            network_info->unlock_username();
        }
        return;
    }

    if (network_info->has_set_ip()) {
        lobby_screen.draw_background();
        bool do_start = false;
        bool do_disconnect = false;
        bool do_edit = false;
        afterhours_ui::run_screen(
            dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
                draw_connected_screen(root, ctx, dt);
                // Re-check deferred actions via state flags set in
                // draw_connected_screen? Handle cleanly here:
                (void) do_start;
                (void) do_disconnect;
                (void) do_edit;
            });
        return;
    }

    join_lobby_screen.draw_background();
    afterhours_ui::run_screen(
        dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
            draw_ip_input_screen(root, ctx, dt);
        });
}

void NetworkLayer::NetworkLayer::onDraw(float dt) {
    if (MenuState::get().is_not(menu::State::Network)) return;

    ext::clear_background(ui::UI_THEME.background);
    draw_screen(dt);
    handle_announcements();
}
