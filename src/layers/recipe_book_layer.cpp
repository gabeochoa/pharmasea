
#include "recipe_book_layer.h"

#include "../ah.h"
#include "../components/is_progression_manager.h"
#include "../dataclass/ingredient.h"
#include "../engine/input_utilities.h"
#include "../engine/ui/afterhours_ui.h"
#include "../engine/ui/theme.h"
#include "../entities/entity_helper.h"
#include "../entities/entity_query.h"
#include "../libraries/recipe_library.h"
#include "../libraries/texture_atlas.h"
#include "../libraries/texture_library.h"
#include "base_game_renderer.h"

OptEntity get_ipm_entity() {
    return EntityQuery().whereHasComponent<IsProgressionManager>().gen_first();
}

int num_recipes() {
    auto ent = get_ipm_entity();
    if (!ent) {
        log_info("no num ent");
        return 0;
    }
    const IsProgressionManager& ipm = ent->get<IsProgressionManager>();
    return (int) ipm.enabled_drinks().count();
}

Drink get_drink_for_selected_id(int selected_recipe) {
    auto ent = get_ipm_entity();
    if (!ent) {
        return Drink::coke;
    }
    if (num_recipes() == 0) {
        return Drink::coke;
    }

    const IsProgressionManager& ipm = ent->get<IsProgressionManager>();
    const DrinkSet drinks = ipm.enabled_drinks();

    size_t drink_index =
        bitset_utils::index_of_nth_set_bit(drinks, selected_recipe + 1);

    return magic_enum::enum_value<Drink>(drink_index);
}

void RecipeBookLayer::onDrawUI(float dt) {
    const auto window = Rectangle{0, 0, WIN_WF(), WIN_HF()};
    auto content = rect::tpad(window, 50);
    content = rect::lpad(content, 0);
    content = rect::rpad(content, 30);

    auto left = rect::rpad(content, 30);
    auto right = rect::lpad(content, 30);

    left = rect::tpad(left, 10);
    left = rect::lpad(left, 10);
    left = rect::bpad(left, 90);
    left = rect::rpad(left, 90);

    right = rect::tpad(right, 10);
    right = rect::rpad(right, 90);
    right = rect::bpad(right, 90);

    // Gather game-world recipe data before entering afterhours_ui's
    // ScopedCollection (G-M10).
    Drink drink = get_drink_for_selected_id(selected_recipe);
    const std::string icon_name = get_icon_name_for_drink(drink);
    const std::string drink_title = get_string_for_drink(drink);
    const int total_recipes = num_recipes();
    std::vector<std::string> ing_names;
    auto ingredients = get_recipe_for_drink(drink);
    bitset_utils::for_each_enabled_bit(ingredients, [&](size_t bit) {
        if (static_cast<int>(ing_names.size()) >= MAX_VISIBLE_IGS)
            return bitset_utils::ForEachFlow::Break;
        Ingredient ig = magic_enum::enum_value<Ingredient>(bit);
        ing_names.push_back(get_string_for_ingredient(ig));
        return bitset_utils::ForEachFlow::NormalFlow;
    });

    auto title = rect::bpad(right, 20);
    title = rect::lpad(title, 5);
    auto description = rect::tpad(right, 20);
    description = rect::lpad(description, 10);
    const auto igs = rect::hsplit<MAX_VISIBLE_IGS>(description);

    auto index_rect = rect::tpad(content, 80);
    index_rect = rect::lpad(index_rect, 10);
    index_rect = rect::rpad(index_rect, 20);
    const std::string page_str =
        fmt::format("{:2}/{}", selected_recipe + 1, total_recipes);

    afterhours_ui::run_screen(
        dt, [&](afterhours::Entity& root, afterhours_ui::Context& ctx) {
            afterhours_ui::panel(ctx, root, 601, content,
                                 ui::UI_THEME.background);
            afterhours_ui::panel(ctx, root, 602, right, ui::UI_THEME.secondary);
            afterhours_ui::svg_text(ctx, root, 603, title, drink_title, 28.f,
                                    true);
            for (size_t i = 0; i < ing_names.size(); i++) {
                afterhours_ui::svg_text(ctx, root, 610 + static_cast<int>(i),
                                        igs[i], ing_names[i], 20.f);
            }
            afterhours_ui::svg_text(ctx, root, 604, index_rect, page_str, 20.f);
        });

    // Draw drink icon from drinks_atlas centered 1:1 inside the left panel.
    if (TextureAtlasLibrary::get().contains("drinks_atlas")) {
        const auto& atlas = TextureAtlasLibrary::get().get("drinks_atlas");
        if (atlas.contains(icon_name)) {
            const float side = std::min(left.width, left.height);
            const Rectangle icon_rect{left.x + (left.width - side) * 0.5f,
                                      left.y + (left.height - side) * 0.5f,
                                      side, side};
            raylib::DrawTexturePro(atlas.texture,
                                   atlas.get_source_rect(icon_name), icon_rect,
                                   {0, 0}, 0.f, raylib::WHITE);
        }
    }
}
