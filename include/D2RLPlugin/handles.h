#pragma once

#include <cstdint>

namespace D2RL {

// These handles never contain native game pointers. They belong to the plugin
// that received them, and a new game session makes them stale.
/// Identifies a player to the plugin that received this handle from D2RLoader.
///
/// The handle is not a native pointer or game unit ID. It becomes stale when the session changes or the player is gone.
/// InvalidPlayerHandle (zero) does not identify a player.
/// @origin d2rloader
/// @since 0.2.0
using PlayerHandle = uint64_t;
/// Identifies an item to the plugin that received this handle from D2RLoader.
///
/// The handle is not a native pointer or game unit ID. It becomes stale when the session changes or the item is gone.
/// InvalidItemHandle (zero) does not identify an item.
/// @origin d2rloader
/// @since 0.2.0
using ItemHandle   = uint64_t;

inline constexpr PlayerHandle InvalidPlayerHandle = 0;
inline constexpr ItemHandle   InvalidItemHandle   = 0;

static_assert(sizeof(PlayerHandle) == sizeof(uint64_t));
static_assert(sizeof(ItemHandle) == sizeof(uint64_t));

}
