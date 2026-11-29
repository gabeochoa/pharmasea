#pragma once

#include <cmath>
#include <memory>

#include "../components/has_name.h"
#include "../engine/assert.h"
#include "afterhours/src/drawing_helpers.h"
#include "afterhours/src/plugins/impostor_atlas.h"
#include "afterhours/src/plugins/input_system.h"
#include "afterhours/src/plugins/math_helpers.h"
#include "afterhours/src/random_engine.h"
#include "afterhours/src/rect.h"

namespace tests {

// NOTE: these use VALIDATE (not M_TEST_*) throughout because the M_*
// macros break on arguments containing commas or comparison expressions
// (their failure-print does `cout << x << op_string << y`).

// AH-02: generation bumps on membership change, is stable otherwise.
inline void test_component_generation() {
    const std::size_t before = afterhours::component_generation<HasName>();
    auto entity = std::make_shared<Entity>();
    entity->addComponent<HasName>();
    VALIDATE(afterhours::component_generation<HasName>() > before,
             "adding a component must bump its generation");
    const std::size_t after_add = afterhours::component_generation<HasName>();
    // A plain field write through get<T>() is not detectable and must not
    // bump the generation (membership only, per upstream docs).
    entity->get<HasName>().update("generation-probe");
    VALIDATE(afterhours::component_generation<HasName>() == after_add,
             "field write must not bump generation");
    entity->toggleComponent<HasName>(false);
    VALIDATE(afterhours::component_generation<HasName>() > after_add,
             "removing a component must bump its generation");
}

// AH-03: Sides::css is CSS order (top, right, bottom, left); the struct
// itself stores {top, left, bottom, right}.
inline void test_sides_css() {
    const auto sides = afterhours::rect::Sides::css(1.f, 2.f, 3.f, 4.f);
    VALIDATE(sides.top == 1.f, "css top");
    VALIDATE(sides.right == 2.f, "css right must not swap with left");
    VALIDATE(sides.bottom == 3.f, "css bottom");
    VALIDATE(sides.left == 4.f, "css left must not swap with right");
    const raylib::Rectangle rect{10.f, 20.f, 100.f, 80.f};
    const auto padded = afterhours::rect::pad(rect, sides);
    VALIDATE(padded.x == 14.f, "pad moves x by left");
    VALIDATE(padded.y == 21.f, "pad moves y by top");
    VALIDATE(padded.width == 94.f, "pad shrinks width by left+right");
    VALIDATE(padded.height == 76.f, "pad shrinks height by top+bottom");
}

// AH-01: pixel radius round-trips through the roundness fraction.
inline void test_roundness_for_px() {
    const raylib::Rectangle rect{0.f, 0.f, 100.f, 40.f};
    const float r = afterhours::roundness_for_px(rect, 10.f);
    VALIDATE(r == 0.5f, "10px on a 40px short side is roundness 0.5");
    const float zero = afterhours::roundness_for_px(rect, 0.f);
    VALIDATE(zero == 0.f, "0px is square");
}

// AH-04: math helpers.
inline void test_math_helpers() {
    const float s0 = afterhours::math::smoothstep(0.f, 1.f, 0.f);
    const float s1 = afterhours::math::smoothstep(0.f, 1.f, 1.f);
    const float sm = afterhours::math::smoothstep(0.f, 1.f, 0.5f);
    VALIDATE(s0 == 0.f, "smoothstep 0");
    VALIDATE(s1 == 1.f, "smoothstep 1");
    VALIDATE(sm == 0.5f, "smoothstep midpoint");
    VALIDATE(std::abs(afterhours::math::wrap_angle(4.f)) <= 3.14159265f + 1e-6f,
             "wrap_angle stays in [-pi, pi]");
    const float la = afterhours::math::lerp_angle(0.f, 6.2831853f, 0.5f);
    VALIDATE(std::abs(la) < 1e-4f,
             "lerp_angle takes the short way around the circle");
}

// AH-05: stateless noise is deterministic, salted, and in [0, 1).
inline void test_stateless_noise() {
    const float a = afterhours::random::hash01(3, 7, 42);
    const float a2 = afterhours::random::hash01(3, 7, 42);
    const float b = afterhours::random::hash01(3, 7, 43);
    VALIDATE(a == a2, "hash01 deterministic");
    VALIDATE(a >= 0.f && a < 1.f, "hash01 in [0, 1)");
    VALIDATE(b != a, "salt changes hash01");
    const float v1 = afterhours::random::value_noise(1.5f, 2.5f, 9);
    const float v2 = afterhours::random::value_noise(1.5f, 2.5f, 9);
    VALIDATE(v1 == v2, "value_noise deterministic");
}

// AH-08: MultiClick streaks, and resets on timeout / slop.
inline void test_multi_click() {
    afterhours::input::MultiClick clicks;
    const raylib::Vector2 origin{0.f, 0.f};
    const raylib::Vector2 near{1.f, 1.f};
    const raylib::Vector2 far{100.f, 100.f};
    VALIDATE(clicks.update(true, origin, 0.0f) == 1, "first click");
    VALIDATE(clicks.update(true, near, 0.2f) == 2, "second click streaks");
    VALIDATE(clicks.update(true, near, 1.0f) == 1, "timeout resets streak");
    VALIDATE(clicks.update(true, far, 1.1f) == 1, "slop resets streak");
    VALIDATE(clicks.update(false, origin, 1.2f) == 0, "no press reports 0");
}

// AH-14: impostor packing is deterministic regardless of input order.
inline void test_impostor_atlas_pack() {
    const std::vector<afterhours::impostor_atlas::AtlasItem> items = {
        {"b", 32, 32}, {"a", 32, 32}};
    const auto packed = afterhours::impostor_atlas::pack(items, 64, 64, 0);
    VALIDATE(packed.has_value(), "atlas must pack");
    const auto reversed = afterhours::impostor_atlas::pack(
        {{"a", 32, 32}, {"b", 32, 32}}, 64, 64, 0);
    VALIDATE(reversed.has_value(), "reversed atlas must pack");
    VALIDATE(packed->find("a")->x == reversed->find("a")->x,
             "pack is order-independent for a");
    const auto oversize =
        afterhours::impostor_atlas::pack({{"too-big", 128, 128}}, 64, 64, 0);
    VALIDATE(!oversize.has_value(),
             "oversize item rejects the whole atlas, not a partial one");
}

// AH-14 (data side): billboard basis faces the eye and quad_point
// maps plane coords through it.
inline void test_billboard_basis() {
    const afterhours::Vector3Type center{0.f, 0.f, 0.f};
    const afterhours::Vector3Type eye{0.f, 0.f, 10.f};
    const auto basis =
        afterhours::impostor_atlas::billboard_basis(center, eye, 1.f);
    VALIDATE(std::abs(basis.right.x - 1.f) < 1e-5f,
             "billboard right faces +x when eye is on +z");
    VALIDATE(std::abs(basis.up.y - 1.f) < 1e-5f, "billboard up faces +y");
    VALIDATE(std::abs(basis.forward.z - 1.f) < 1e-5f,
             "billboard forward points at the eye");
    const auto corner =
        afterhours::impostor_atlas::quad_point(center, basis, 1.f, 0.f);
    VALIDATE(std::abs(corner.x - basis.half_size) < 1e-5f,
             "quad_point x is right * half_size");
}

inline void test_afterhours_onboarding() {
    test_component_generation();
    test_sides_css();
    test_roundness_for_px();
    test_math_helpers();
    test_stateless_noise();
    test_multi_click();
    test_impostor_atlas_pack();
    test_billboard_basis();
}

}  // namespace tests
