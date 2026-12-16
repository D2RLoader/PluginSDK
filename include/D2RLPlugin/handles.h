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

/// Identifies a player, a monster, an object, a missile, an item, or a tile.
///
/// The handle is not a native pointer. It holds no owner: a plugin can keep it and give it to another plugin.
/// D2RLoader finds the unit again at each call. In host scope a call reads the host copy of the unit, and in client
/// scope the client copy. A handle of a game that ended gives StaleHandle. A handle whose unit is not in the read copy
/// gives NotFound. On a client this can change: a unit that comes into range again has the same handle.
/// InvalidUnitHandle (zero) does not identify a unit.
/// @origin d2rloader
/// @since 0.6.0
using UnitHandle = uint64_t;

inline constexpr PlayerHandle InvalidPlayerHandle = 0;
inline constexpr ItemHandle   InvalidItemHandle   = 0;
inline constexpr UnitHandle   InvalidUnitHandle   = 0;

static_assert(sizeof(PlayerHandle) == sizeof(uint64_t));
static_assert(sizeof(ItemHandle) == sizeof(uint64_t));
static_assert(sizeof(UnitHandle) == sizeof(uint64_t));

}
