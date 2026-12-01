#pragma once

#include <cstdint>
#include <string>

namespace afterhours {
struct Entity;
}  // namespace afterhours

// Pointer-free snapshot encode/decode helpers.
//
// Goal: keep save-game + network payloads free of pointer-linking contexts by
// serializing an explicit snapshot surface into a byte blob.
namespace snapshot_blob {

// Hard caps to avoid pathological allocations from corrupt data.
constexpr std::uint32_t MaxWorldSnapshotBytes = 64u * 1024u * 1024u;  // 64 MiB
constexpr std::uint32_t MaxEntitySnapshotBytes = 2u * 1024u * 1024u;  // 2 MiB

// Serialize the current (thread-local) entity collection into a byte blob.
// Compresses with zlib ("ZLB1") when smaller. When ScopedDynamicOnlySnapshot
// is active on the calling thread, static EntityType::Wall entities are
// omitted so periodic network syncs stay small.
[[nodiscard]] std::string encode_current_world();

// RAII guard: while in scope on the current thread, encode_current_world()
// omits static EntityType::Wall entities (clients preserve their existing
// walls on decode).
struct ScopedDynamicOnlySnapshot {
    bool prev = false;
    ScopedDynamicOnlySnapshot();
    ~ScopedDynamicOnlySnapshot();
    ScopedDynamicOnlySnapshot(const ScopedDynamicOnlySnapshot&) = delete;
    ScopedDynamicOnlySnapshot& operator=(const ScopedDynamicOnlySnapshot&) =
        delete;
};

// Deserialize a world blob into the current (thread-local) entity list.
// Accepts both "ZLB1"-compressed and legacy uncompressed blobs, and both
// full (v4) and dynamic-only (v5, preserves existing Wall entities) snapshots.
// Returns false on decode errors.
[[nodiscard]] bool decode_into_current_world(const std::string& blob);

// Serialize just one entity into a byte blob (used by unit tests).
[[nodiscard]] std::string encode_entity(const afterhours::Entity& entity);

// Deserialize an entity blob into an existing entity (clears components first).
// Returns false on decode errors.
[[nodiscard]] bool decode_into_entity(afterhours::Entity& entity,
                                      const std::string& blob);

}  // namespace snapshot_blob
