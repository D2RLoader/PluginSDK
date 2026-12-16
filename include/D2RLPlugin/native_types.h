#pragma once

// Named types for the native game objects that D2RLoader gives to a callback.
// The SDK only declares these types and never defines them. A pointer of such a
// type is valid only during the callback that gave it. A plugin gets a
// UnitHandle from a Native::Unit pointer with UnitService::handleFromNative.

namespace D2RL::Native {

/// A game unit: a player, a monster, an object, a missile, an item, or a tile.
///
/// The SDK does not define the layout. Use UnitService to read a unit.
/// @origin game
/// @since 0.6.0
struct Unit;

/// The game of the host, with its units, rooms, and settings.
///
/// The SDK does not define the layout. It exists only in host scope.
/// @origin game
/// @since 0.6.0
struct Game;

/// A room of a level that the game has loaded, with the units that stand in it.
///
/// The SDK does not define the layout.
/// @origin game
/// @since 0.6.0
struct ActiveRoom;

/// A level of the game map, one row of Levels.txt in one game.
///
/// The SDK does not define the layout.
/// @origin game
/// @since 0.6.0
struct DrlgLevel;

/// The connection of one player to the game of the host.
///
/// The SDK does not define the layout. It exists only in host scope.
/// @origin game
/// @since 0.6.0
struct Client;

/// The game state of the local client while it is in a game, also when the process is not the host.
///
/// The SDK does not define the layout.
/// @origin game
/// @since 0.6.0
struct RuntimeGame;

/// The damage of one hit, before the game applies it to the target.
///
/// The SDK does not define the layout.
/// @origin game
/// @since 0.6.0
struct DamageData;

}
