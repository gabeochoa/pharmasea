# Network Performance Plan

Context: periodic `Map` snapshots over GameNetworkingSockets were
previously **30,413 bytes** uncompressed at 20 Hz, causing GNS to reject
them as unreliable, upgrade every snapshot to **reliable**, fragment
each into 27 UDP packets (`SNP_SendPacket(x27)`), and stall the GNS
service lock for 6–11 ms.

## Done

1. **Exclude static `Wall`s from periodic snapshots (`Option 1`)**
   - `snapshot_blob::ScopedDynamicOnlySnapshot` (`src/serialization/world_snapshot_blob.h/.cpp`)
     emits v5 dynamic-only snapshots without `EntityType::Wall`.
   - `decode_into_current_world()` preserves existing `Wall` entities on
     the client when decoding v5, while keeping v4 (full world, including
     save files) 100% backward-compatible.
   - `Server::send_map_state()` (`src/network/server.cpp`) hashes the
     active wall IDs (`compute_wall_hash()`) and automatically sends a
     full reliable v4 snapshot whenever walls change (initial map gen,
     LoadSaveRoom, seed change, save load) or a new client joins.
2. **Compress `world_blob` with `zlib` (`Option 2`)**
   - `encode_current_world()` compresses payloads with `compress2(..., Z_BEST_SPEED)`
     and wraps them in a `"ZLB1"` + `uint32_t raw_size` envelope when
     smaller; `decode_into_current_world()` transparently accepts both
     compressed and legacy uncompressed blobs.
3. **Fix tick rates & skip unchanged snapshots (`Option 3`)**
   - `next_player_rare_tick_reset` lowered from `1/100` (100 Hz) to
     `1/2` (2 Hz) in `src/network/server.h`.
   - Periodic unreliable snapshots compare against `last_sent_map_buffer`
     and skip sending when byte-identical, with a 1-second (20-tick)
     keepalive resend so any client that dropped an unreliable packet
     still converges.

Verified over real GNS loopback UDP (`--e2e` without `--local`) in
`ModelTest` with all 64 exhibits spawned: **zero**
`Trying to send a very large ... unreliable message` warnings.

---

## Next / Future Options

### Option 4: Active-building / interest-area filtering
- **Idea:** Only serialize entities inside the building(s) where at
  least one player currently stands, plus global singletons (`Sophie`,
  `CustomerSpawner`, etc.).
- **Why:** In `InGame` (Bar), clients don't need Lobby furniture,
  Progression triggers, or ModelTest exhibits; in `ModelTest`, they
  don't need Bar/Store furniture.
- **Expected win:** Another **−40% to −60%** reduction in snapshot size
  with minimal complexity (filter by `building.is_inside(pos)`).

### Option 5: Delta snapshots with checksum + client-requested full resync
- **Idea:** Instead of sending every dynamic entity every tick, send
  only what changed since the previous tick, guarded by a world
  checksum so drift self-heals automatically:
  1. **Server tracks per-entity snapshot hash** (`entity_id -> uint64_t hash`
     of its serialized bytes from the last broadcast).
  2. Each tick, build a **delta packet**:
     - `base_seq` / `seq` (monotonic snapshot sequence number)
     - `changed_entities`: only entities whose serialized hash changed
       (or are newly created)
     - `removed_ids`: entity IDs present last tick that are now gone
     - `world_checksum`: FNV-1a (or CRC32 from `zlib`) over sorted
       `(entity_id, entity_hash)` pairs for the full dynamic world
  3. **Client applies the delta** by patching only `changed_entities`
     and removing `removed_ids` (instead of `replace_all_entities()`),
     then recomputes `world_checksum`.
  4. **Self-healing fallback:** If `client_checksum != delta.world_checksum`
     (or `delta.base_seq != client_last_seq`, e.g. dropped UDP packet),
     the client sends a tiny `RequestFullSnapshot` reliable packet to
     the server, and the server replies to *that* client with a full
     reliable v4 snapshot (rate-limited, e.g. at most once per 250ms).
- **Why this is great:**
  - **No manual dirty flags** needed across 50+ systems — hashing each
    entity's serialized bytes (or per-entity dirty bit where cheap)
    cannot miss a component mutation.
  - **Tiny wire size** (~200–800 bytes/tick during active gameplay,
    fits in a single UDP packet).
  - **Zero silent desyncs** — any missed packet or hash mismatch
    automatically triggers a full resync.

### Bonus cleanup
- **Silence empty trigger-area log spam:**
  `Rendering trigger area with empty text string: id... pos(110,-0.5,-25)`
  (`src/system/rendering/rendering_system.cpp:716,963`) fires every
  frame for `ModelTest_BackToLobby` when its text hasn't been populated
  yet; rate-limit or warn once per entity ID instead of per frame.
