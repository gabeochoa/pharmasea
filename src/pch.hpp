#pragma once

// Standard library bundle used widely
#include <cmath>

#include "std_include.h"

// tl::expected - stable header-only library
#include <expected.hpp>
// Alias tl::expected into std namespace for afterhours compatibility
#ifndef __cpp_lib_expected
#define __cpp_lib_expected 1
namespace std {
using tl::expected;
using tl::unexpected;
}  // namespace std
#endif

// fmt (header-only usage)
#ifndef FMT_HEADER_ONLY
#define FMT_HEADER_ONLY
#endif
#include <fmt/format.h>
#include <fmt/ostream.h>
#include <fmt/xchar.h>

// afterhours JSON (yyjson-backed)
#include <afterhours/src/plugins/json.h>

// bitsery adapters/traits
#include "zpp_bits_include.h"

// magic_enum with widened range for raylib keycodes
#ifndef MAGIC_ENUM_RANGE_MAX
#define MAGIC_ENUM_RANGE_MAX 400
#endif
#include <magic_enum/magic_enum.hpp>

// argh CLI
#include <argh.h>

// bring logging macros early so vendor afterhours sees replacements
#ifndef AFTER_HOURS_REPLACE_LOGGING
#define AFTER_HOURS_REPLACE_LOGGING
#endif
#ifndef AFTER_HOURS_REPLACE_VALIDATE
#define AFTER_HOURS_REPLACE_VALIDATE
#endif
#include "log/log.h"

// raylib wrapped in namespace with type aliases (vec2, vec3, Color, etc.)
// Also includes afterhours color plugin
#include "engine/graphics.h"

// Full afterhours ECS (Entity, System, EntityHelper, etc.)
// This is used in nearly all components and systems
#include "ah.h"
