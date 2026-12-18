#pragma once

#include <D2RLPlugin/data_tables.h>
#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/lifecycle_events.h>
#include <D2RLPlugin/native_types.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Units {

inline constexpr uint32_t InvalidUnitId = Lifecycle::InvalidUnitId;

/// Reports the outcome of a UnitService call.
/// @origin d2rloader
/// @since 0.6.0
enum class Result : uint32_t {
	/// D2RLoader completed the requested operation.
	Success          = 0,
	/// A required argument is missing, a structSize is too small, or an input fails validation.
	InvalidArgument  = 1,
	/// The session or required data is unavailable, or a pending change prevents a random roll.
	Unavailable      = 2,
	/// The call came from a thread that is neither the host game thread nor the UI thread. D2RLoader read nothing.
	WrongThread      = 3,
	/// The handle belongs to a game session that ended, or the PlayerHandle or ItemHandle is not known.
	StaleHandle      = 4,
	/// The unit of the handle is not in the copy that the call reads.
	NotFound         = 5,
	/// D2RLoader could not obtain access for the plugin.
	OwnerInactive    = 6,
	/// D2RLoader caught a fault during the call, for example while it wrote plugin memory or ran a callback.
	CallbackFault    = 7,
	/// The unit has another kind than the function needs.
	Unsupported      = 8,
	/// The call needs the host copy, but it came from client scope.
	NotAuthoritative = 9,
	/// The PlayerHandle or ItemHandle belongs to a different plugin or load generation.
	OwnerMismatch    = 10,
};

/// Tells a list function whether to continue.
/// @origin d2rloader
/// @since 0.6.0
enum class Visit : uint32_t {
	/// Visit the next entry.
	Continue = 0,
	/// End the list. The function returns Success.
	Stop     = 1,
};

/// Makes a UnitIdentity without a class ID, for handleFromIdentity.
/// @param type The unit kind.
/// @param id The native unit ID.
/// @since 0.6.0
inline constexpr auto Identity(Lifecycle::UnitType type, uint32_t id) noexcept -> Lifecycle::UnitIdentity {
	return { type, id, Lifecycle::InvalidUnitId, 0 };
}

// Kind bits of UnitQuery::kindMask: 1 << static_cast<uint32_t>(UnitType). Zero selects all six kinds.
inline constexpr uint32_t KindPlayer  = 1U << 0;
inline constexpr uint32_t KindMonster = 1U << 1;
inline constexpr uint32_t KindObject  = 1U << 2;
inline constexpr uint32_t KindMissile = 1U << 3;
inline constexpr uint32_t KindItem    = 1U << 4;
inline constexpr uint32_t KindTile    = 1U << 5;

// UnitQuery::flags
inline constexpr uint32_t SkipPlayerHelpers = 1U << 0;

// UnitInfo::flags
inline constexpr uint32_t UnitClientCopy  = 1U << 0;
inline constexpr uint32_t UnitDeadOrDying = 1U << 1;
inline constexpr uint32_t UnitInTown      = 1U << 2;
inline constexpr uint32_t UnitLocalOnly   = 1U << 3;
inline constexpr uint32_t UnitSelectable  = 1U << 4; // native unit flag Targetable (0x2)
inline constexpr uint32_t UnitAttackable  = 1U << 5; // native unit flag CanBeAttacked (0x4)
inline constexpr uint32_t UnitValidTarget = 1U << 6; // native unit flag IsValidTarget (0x8)
inline constexpr uint32_t UnitMoving      = 1U << 7; // the unit has a dynamic path; preciseX and preciseY come from it

/// A copy of the state of one unit. The plugin sets structSize before the call.
///
/// The client copy of a unit can differ from the host copy, for example in a timer.
/// @origin d2rloader
/// @since 0.6.0
struct UnitInfo {
	/// The size of this structure in bytes. Set it to UnitInfoSize. D2RLoader writes back the size that it filled.
	uint32_t                structSize;
	/// UnitClientCopy, UnitDeadOrDying, UnitInTown, UnitLocalOnly, UnitSelectable, UnitAttackable, UnitValidTarget, and UnitMoving.
	uint32_t                flags;
	/// The unit kind, the native unit ID, and the class ID.
	Lifecycle::UnitIdentity identity;
	/// The native mode number of the unit. Its meaning depends on the kind.
	uint32_t                mode;
	/// The x position in subtiles.
	uint32_t                x;
	/// The y position in subtiles.
	uint32_t                y;
	/// The x position in 16.16 fixed point. Without UnitMoving it is x << 16.
	uint32_t                preciseX;
	/// The y position in 16.16 fixed point. Without UnitMoving it is y << 16.
	uint32_t                preciseY;
	/// The Levels.txt row of the room of the unit, or 0 when the unit has no room.
	uint32_t                levelId;
	/// The act of the unit, from 0.
	uint32_t                act;
	/// The data bank of the unit, for the DataTableService functions.
	DataTables::Bank        bank;
	/// The handle of the owner of a pet or a missile, or InvalidUnitHandle.
	UnitHandle              owner;
	/// The cast group ID of the unit.
	uint32_t                castId;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t                reserved;
};

// PlayerInfo::flags
inline constexpr uint32_t PlayerLocal      = 1U << 0;
inline constexpr uint32_t PlayerHardcore   = 1U << 1;
inline constexpr uint32_t PlayerHasUnit    = 1U << 2;
inline constexpr uint32_t PlayerClientCopy = 1U << 3;

inline constexpr uint32_t MaxPlayerNameBytes = 64; // UTF-8 with terminating zero

/// A copy of the state of one player. The plugin sets structSize before the call.
/// @origin d2rloader
/// @since 0.6.0
struct PlayerInfo {
	/// The size of this structure in bytes. Set it to PlayerInfoSize. D2RLoader writes back the size that it filled.
	uint32_t     structSize;
	/// PlayerLocal, PlayerHardcore, PlayerHasUnit, and PlayerClientCopy.
	uint32_t     flags;
	/// The handle of the player unit. InvalidUnitHandle when PlayerHasUnit is not set.
	UnitHandle   unit;
	/// A PlayerHandle that the calling plugin owns. InvalidPlayerHandle when PlayerHasUnit is not set or D2RLoader could not make it.
	PlayerHandle player;
	/// The character name, UTF-8 with a terminating zero.
	char         name[MaxPlayerNameBytes];
	/// The character class.
	uint32_t     classId;
	/// The character level.
	uint32_t     level;
	/// The party ID, or InvalidPartyId when the player has no party.
	uint32_t     partyId;
	/// The client ID of the player. Host scope only. InvalidUnitId otherwise.
	uint32_t     clientId;
	/// The native unit ID of the player, also for a roster entry without a unit.
	uint32_t     unitId;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t     reserved;
};

inline constexpr uint32_t InvalidPartyId = 0xFFFFFFFFU;

// MonsterInfo::typeFlags
inline constexpr uint32_t MonsterUnique      = 1U << 0;
inline constexpr uint32_t MonsterSuperUnique = 1U << 1;
inline constexpr uint32_t MonsterChampion    = 1U << 2;
inline constexpr uint32_t MonsterMinion      = 1U << 3;
inline constexpr uint32_t MonsterPossessed   = 1U << 4;
inline constexpr uint32_t MonsterGhostly     = 1U << 5;

/// A copy of the monster state of one unit. The plugin sets structSize before the call.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterInfo {
	/// The size of this structure in bytes. Set it to MonsterInfoSize. D2RLoader writes back the size that it filled.
	uint32_t structSize;
	/// MonsterUnique, MonsterSuperUnique, MonsterChampion, MonsterMinion, MonsterPossessed, and MonsterGhostly.
	/// A possessed or a ghostly monster is a champion that got the MonUMod row "possessed" or "ghostly".
	uint32_t typeFlags;
	/// The SuperUniques.txt row, or InvalidUnitId when the monster is not a super unique.
	uint32_t superUniqueId;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t reserved;
	/// Up to nine MonUMod.txt row IDs in stock order. The first zero ends the list.
	/// Read this field only when structSize is at least MonsterInfoUniqueModifiersFieldEnd.
	uint8_t  uniqueModifiers[9];
	uint8_t  reserved2[3];
	/// The act in the matching Hireling.txt row, or zero when the monster is not a hireling.
	/// Read this field only when structSize is at least MonsterInfoHirelingActFieldEnd.
	uint32_t hirelingAct;
};

/// Selects the units for forEachUnit. The plugin fills it.
/// @origin d2rloader
/// @since 0.6.0
struct UnitQuery {
	/// The size of this structure in bytes. Set it to UnitQuerySize.
	uint32_t   structSize;
	/// Zero includes all matching units. SkipPlayerHelpers excludes player units with the player body state (7)
	/// or the shared stash state (186) in the copy that the call reads. Death alone does not exclude a player.
	uint32_t   flags;
	/// KindPlayer, KindMonster, KindObject, KindMissile, KindItem, and KindTile. Zero selects all six kinds.
	uint32_t   kindMask;
	/// The class ID, or InvalidUnitId for each class.
	uint32_t   classId;
	/// Selects the pets and missiles of this owner. InvalidUnitHandle selects all units.
	UnitHandle owner;
	/// The center of the radius. InvalidUnitHandle uses centerX, centerY, and levelId.
	UnitHandle center;
	/// The x center in subtiles when center is InvalidUnitHandle.
	uint32_t   centerX;
	/// The y center in subtiles when center is InvalidUnitHandle.
	uint32_t   centerY;
	/// The Levels.txt row that contains centerX and centerY when center is InvalidUnitHandle.
	uint32_t   levelId;
	/// The radius in subtiles. Zero: no distance filter.
	uint32_t   radius;
};

/// Tells which part the process has in the current game.
/// @origin d2rloader
/// @since 0.6.0
enum class SessionRole : uint32_t {
	/// No game session is active.
	None              = 0,
	/// A single-player game. The process has the host and the client.
	SinglePlayer      = 1,
	/// The host of a multiplayer game. The process has the host and its own client.
	MultiplayerHost   = 2,
	/// A client that joined the game of another process.
	MultiplayerClient = 3,
};

// SessionInfo::flags
inline constexpr uint32_t SessionExpansion     = 1U << 0;
inline constexpr uint32_t SessionHardcore      = 1U << 1;
inline constexpr uint32_t SessionNoLocalPlayer = 1U << 2;
inline constexpr uint32_t SessionHostFields    = 1U << 3;
inline constexpr uint32_t SessionClientCopy    = 1U << 4;

/// A copy of the state of the current game. The plugin sets structSize before the call.
/// @origin d2rloader
/// @since 0.6.0
struct SessionInfo {
	/// The size of this structure in bytes. Set it to SessionInfoSize. D2RLoader writes back the size that it filled.
	uint32_t         structSize;
	/// SessionExpansion, SessionHardcore, SessionNoLocalPlayer, SessionHostFields, and SessionClientCopy.
	uint32_t         flags;
	/// Changes with each new game. Each UnitHandle of an older generation is stale.
	uint64_t         generation;
	/// The part that the process has in the game.
	SessionRole      role;
	/// The difficulty, from 0 (Normal) to 2 (Hell).
	uint32_t         difficulty;
	/// The data bank of the game.
	DataTables::Bank bank;
	/// The frame counter of the read copy.
	uint32_t         frame;
	/// The number of living players. Valid only with SessionHostFields.
	uint32_t         playerCount;
	/// The /players value. Valid only with SessionHostFields.
	uint32_t         playerCountSetting;
};

/// Receives one player of forEachPlayer.
/// @param context The context of the plugin that called forEachPlayer.
/// @param info A copy of the player. It is valid only during this call.
/// @param userData The pointer that the plugin gave to forEachPlayer.
/// @retval Continue Visit the next player, if any.
/// @retval Stop End the list. forEachPlayer returns Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using PlayerCallback = Visit(__cdecl*)(const PluginContext* context, const PlayerInfo* info, void* userData) noexcept;

/// Receives one unit of forEachUnit. Do not create or remove a unit here.
/// @param context The context of the plugin that called forEachUnit.
/// @param info A copy of the unit. It is valid only during this call.
/// @param userData The pointer that the plugin gave to forEachUnit.
/// @retval Continue Visit the next matching unit, if any.
/// @retval Stop End the list. forEachUnit returns Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using UnitCallback = Visit(__cdecl*)(const PluginContext* context, const UnitInfo* info, void* userData) noexcept;

/// Receives the host game and one player for the duration of a withNativePlayer call.
///
/// Do not keep either pointer or pass it to another thread. The SDK does not define their layouts.
/// Native layouts can change between builds. Use the service functions to change game state.
/// @param context The plugin context passed to withNativePlayer.
/// @param game The current host game. It is not null.
/// @param player The host unit of the requested player. It is not null.
/// @param userData The pointer passed to withNativePlayer. It can be null.
/// @side server
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using NativePlayerCallback = void(__cdecl*)(const PluginContext* context, Native::Game* game, Native::Unit* player, void* userData) noexcept;

/// Receives the physical unit found by withNativeUnit on the calling side.
///
/// These pointers do not keep objects alive. Never store or transfer them. Use them before reentry, including
/// callPreviousFunction. Stop using them on removal, invalidation or callback return, whichever comes first.
/// @param context The plugin context passed to withNativeUnit.
/// @param game The host game, or null on the client.
/// @param unit The current physical unit. It is not null.
/// @param userData The pointer passed to withNativeUnit. It can be null.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using NativeUnitCallback = void(__cdecl*)(const PluginContext* context, Native::Game* game, Native::Unit* unit, void* userData) noexcept;

using HandleFromIdentityFn = Result(__cdecl*)(const PluginContext* context, const Lifecycle::UnitIdentity* identity, UnitHandle* handle) noexcept;
using HandleFromPlayerFn   = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, UnitHandle* handle) noexcept;
using HandleFromItemFn     = Result(__cdecl*)(const PluginContext* context, ItemHandle item, UnitHandle* handle) noexcept;
using HandleFromNativeFn   = Result(__cdecl*)(const PluginContext* context, const Native::Unit* unit, UnitHandle* handle) noexcept;
using ToPlayerHandleFn     = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, PlayerHandle* player) noexcept;
using ToItemHandleFn       = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, ItemHandle* item) noexcept;
using GetUnitInfoFn        = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, UnitInfo* info) noexcept;
using GetPlayerInfoFn      = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, PlayerInfo* info) noexcept;
using GetMonsterInfoFn     = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, MonsterInfo* info) noexcept;
using GetLocalPlayerFn     = Result(__cdecl*)(const PluginContext* context, UnitHandle* unit) noexcept;
using ForEachPlayerFn      = Result(__cdecl*)(const PluginContext* context, PlayerCallback callback, void* userData, uint32_t* count) noexcept;
using ForEachUnitFn        = Result(__cdecl*)(const PluginContext* context, const UnitQuery* query, UnitCallback callback, void* userData, uint32_t* count) noexcept;
using GetSessionInfoFn     = Result(__cdecl*)(const PluginContext* context, SessionInfo* info) noexcept;
using RollUnitRandomFn     = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t range, uint32_t* value) noexcept;
using IsMonsterOfTypeFn    = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t type, bool* matches) noexcept;
using WithNativePlayerFn   = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, NativePlayerCallback callback, void* userData) noexcept;
using WithNativeUnitFn     = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, NativeUnitCallback callback, void* userData) noexcept;

inline constexpr uint32_t UnitInfoSize                       = static_cast<uint32_t>(sizeof(UnitInfo));
inline constexpr uint32_t UnitInfoRequiredSize               = UnitInfoSize;
inline constexpr uint32_t PlayerInfoSize                     = static_cast<uint32_t>(sizeof(PlayerInfo));
inline constexpr uint32_t PlayerInfoRequiredSize             = PlayerInfoSize;
inline constexpr uint32_t MonsterInfoSize                    = static_cast<uint32_t>(sizeof(MonsterInfo));
inline constexpr uint32_t MonsterInfoRequiredSize            = 16;
inline constexpr uint32_t MonsterInfoUniqueModifiersFieldEnd = static_cast<uint32_t>(offsetof(MonsterInfo, uniqueModifiers) + sizeof(MonsterInfo::uniqueModifiers));
inline constexpr uint32_t MonsterInfoHirelingActFieldEnd     = static_cast<uint32_t>(offsetof(MonsterInfo, hirelingAct) + sizeof(uint32_t));
inline constexpr uint32_t UnitQuerySize                      = static_cast<uint32_t>(sizeof(UnitQuery));
inline constexpr uint32_t UnitQueryRequiredSize              = UnitQuerySize;
inline constexpr uint32_t SessionInfoSize                    = static_cast<uint32_t>(sizeof(SessionInfo));
inline constexpr uint32_t SessionInfoRequiredSize            = SessionInfoSize;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Visit) == sizeof(uint32_t));
static_assert(sizeof(SessionRole) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<UnitInfo> && std::is_trivially_copyable_v<UnitInfo>);
static_assert(std::is_standard_layout_v<PlayerInfo> && std::is_trivially_copyable_v<PlayerInfo>);
static_assert(std::is_standard_layout_v<MonsterInfo> && std::is_trivially_copyable_v<MonsterInfo>);
static_assert(std::is_standard_layout_v<UnitQuery> && std::is_trivially_copyable_v<UnitQuery>);
static_assert(std::is_standard_layout_v<SessionInfo> && std::is_trivially_copyable_v<SessionInfo>);
static_assert(sizeof(UnitInfo) == 72);
static_assert(offsetof(UnitInfo, identity) == 8);
static_assert(offsetof(UnitInfo, mode) == 24);
static_assert(offsetof(UnitInfo, preciseX) == 36);
static_assert(offsetof(UnitInfo, levelId) == 44);
static_assert(offsetof(UnitInfo, bank) == 52);
static_assert(offsetof(UnitInfo, owner) == 56);
static_assert(offsetof(UnitInfo, castId) == 64);
static_assert(sizeof(PlayerInfo) == 112);
static_assert(offsetof(PlayerInfo, unit) == 8);
static_assert(offsetof(PlayerInfo, player) == 16);
static_assert(offsetof(PlayerInfo, name) == 24);
static_assert(offsetof(PlayerInfo, classId) == 88);
static_assert(offsetof(PlayerInfo, partyId) == 96);
static_assert(offsetof(PlayerInfo, clientId) == 100);
static_assert(offsetof(PlayerInfo, unitId) == 104);
static_assert(sizeof(MonsterInfo) == 32);
static_assert(offsetof(MonsterInfo, superUniqueId) == 8);
static_assert(offsetof(MonsterInfo, uniqueModifiers) == MonsterInfoRequiredSize);
static_assert(offsetof(MonsterInfo, hirelingAct) == 28);
static_assert(sizeof(UnitQuery) == 48);
static_assert(offsetof(UnitQuery, owner) == 16);
static_assert(offsetof(UnitQuery, center) == 24);
static_assert(offsetof(UnitQuery, centerX) == 32);
static_assert(offsetof(UnitQuery, radius) == 44);
static_assert(sizeof(SessionInfo) == 40);
static_assert(offsetof(SessionInfo, generation) == 8);
static_assert(offsetof(SessionInfo, role) == 16);
static_assert(offsetof(SessionInfo, bank) == 24);
static_assert(offsetof(SessionInfo, playerCountSetting) == 36);

}

// Each function reads the copy of the scope that calls it. On the host game thread
// it reads the host copy. On the UI thread it reads the client copy. Another thread
// gets WrongThread, and D2RLoader reads nothing. The client copy of a unit can differ
// from the host copy, for example in a state stat that the host does not send.
struct UnitService {
	static constexpr ServiceId Id         = ServiceId::Unit;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Gives the handle of the unit with a copied identity.
	///
	/// D2RLoader looks the unit up in the copy of the calling scope. It checks the class ID unless it is InvalidUnitId.
	/// Units::Identity(type, id) makes an identity without a class ID.
	/// A later lookup by ID can find a different unit. Keep the handle if the exact unit matters.
	/// @param context The plugin context. It cannot be null.
	/// @param identity The unit kind, the unit ID, and the class ID or InvalidUnitId. It cannot be null.
	/// @param handle Receives the handle. It cannot be null.
	/// @retval Success handle has the handle of the unit.
	/// @retval InvalidArgument context, identity, or handle is null, or the kind is not Player to Tile.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval NotFound No unit has this kind and ID in the read copy, or its class ID differs.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read identity, read the unit, or wrote handle.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::HandleFromIdentityFn handleFromIdentity;

	/// Gives the unit handle of a PlayerHandle that this plugin owns.
	/// @param context The plugin context. It cannot be null.
	/// @param player A PlayerHandle of this plugin.
	/// @param handle Receives the handle. It cannot be null.
	/// @retval Success handle has the handle of the player unit.
	/// @retval NotFound The pending player does not belong to the current host game, or the game lists another player
	/// with the same ID. This also applies when the current item change hides the player.
	/// @retval StaleHandle The player handle is unknown, its session ended, or its player is not in the read copy.
	/// @retval OwnerMismatch The player handle belongs to a different plugin or load generation.
	/// @retval InvalidArgument context or handle is null, or player is InvalidPlayerHandle.
	/// @retval Unavailable No game session is active, or D2RLoader could not access the player handle table.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it checked the pending player, read the unit, or wrote handle.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::HandleFromPlayerFn handleFromPlayer;

	/// Gives the unit handle of an ItemHandle that this plugin owns.
	/// @param context The plugin context. It cannot be null.
	/// @param item An ItemHandle of this plugin.
	/// @param handle Receives the handle. It cannot be null.
	/// @retval Success handle has the handle of the item unit.
	/// @retval InvalidArgument context or handle is null, or item is InvalidItemHandle.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval NotFound The item is hidden during preparation or a tracked gold pile is absent from the read copy.
	/// @retval StaleHandle The item record is missing, its session ended, its seeds no longer match or an ordinary
	/// item is absent. Discarding a prepared pile removes its ItemHandle record.
	/// @retval OwnerMismatch The item handle belongs to a different plugin or load generation.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or wrote handle.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::HandleFromItemFn handleFromItem;

	/// Gives the handle of a native unit that a callback gave to the plugin.
	///
	/// Call it only during that callback, while the pointer is valid.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The native unit of the callback. It cannot be null.
	/// @param handle Receives the handle. It cannot be null.
	/// @retval Success handle has the handle of the unit.
	/// @retval NotFound The pending player does not belong to the current host game, or the game lists another player
	/// with the same ID. This also applies to a hidden unit or an unmatched prepared pile or missile.
	/// @retval StaleHandle The session changed while D2RLoader checked the pending player.
	/// @retval InvalidArgument context, unit, or handle is null, or the unit kind is not Player to Tile.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it checked the pending player, read unit, or wrote handle.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::HandleFromNativeFn handleFromNative;

	/// Gives a PlayerHandle of this plugin for a player unit, for the functions of the other services.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of a player unit.
	/// @param player Receives the PlayerHandle. It cannot be null.
	/// @retval Success player has a PlayerHandle that this plugin owns.
	/// @retval InvalidArgument context or player is null, or unit is InvalidUnitHandle.
	/// @retval Unavailable No game session is active, or D2RLoader could not make the PlayerHandle.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval Unsupported The unit is not a player.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or wrote player.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::ToPlayerHandleFn toPlayerHandle;

	/// Gives an ItemHandle of this plugin for an item unit, for the functions of the other services.
	///
	/// The ItemHandle checks the seed of the item as the other item handles do.
	/// For a new gold pile, a handle issued during preparation stays valid when that pile enters the game.
	/// If D2RLoader discards the pile, the ItemHandle becomes stale. A new pile needs a new handle.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of an item unit.
	/// @param item Receives the ItemHandle. It cannot be null.
	/// @retval Success item has an ItemHandle that this plugin owns.
	/// @retval InvalidArgument context or item is null, or unit is InvalidUnitHandle.
	/// @retval Unavailable No game session is active, or D2RLoader could not make the ItemHandle.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval Unsupported The unit is not an item.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or wrote item.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::ToItemHandleFn toItemHandle;

	/// Copies the state of a unit: identity, mode, flags, position, level, act, owner, data bank, and cast ID.
	///
	/// A host callback can read a new gold pile or missile while D2RLoader prepares an item change. Until the
	/// unit enters the game, only matching reads can see it. When published, it keeps the UnitHandle you received.
	/// If the unit is discarded, this call gives NotFound in this game and StaleHandle in a later game.
	/// A local client can use the same handle only while it has a matching copy. Reuse of a unit ID does not
	/// make a discarded handle valid again.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param info Receives the copy. Set structSize to UnitInfoSize. It cannot be null.
	/// @retval Success info has the copy.
	/// @retval InvalidArgument context or info is null, unit is InvalidUnitHandle, or structSize is less than UnitInfoRequiredSize.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or info, or wrote info.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::GetUnitInfoFn getUnitInfo;

	/// Copies the state of a player: name, class, level, party, and client ID.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of a player unit.
	/// @param info Receives the copy. Set structSize to PlayerInfoSize. It cannot be null.
	/// @retval Success info has the copy.
	/// @retval InvalidArgument context or info is null, unit is InvalidUnitHandle, or structSize is less than PlayerInfoRequiredSize.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval Unsupported The unit is not a player.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or info, or wrote info.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::GetPlayerInfoFn getPlayerInfo;

	/// Copies the type flags, super unique row, unique modifiers, and hireling act of a monster.
	/// D2RLoader writes at most the number of bytes supplied in info.structSize.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of a monster unit.
	/// @param info Receives the copy. Set structSize to MonsterInfoSize. It cannot be null.
	/// @retval Success info has the copy.
	/// @retval InvalidArgument context or info is null, unit is InvalidUnitHandle, or structSize is less than MonsterInfoRequiredSize.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval Unsupported The unit is not a monster, or it has no monster data.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or info, or wrote info.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::GetMonsterInfoFn getMonsterInfo;

	/// Gives the handle of the player of the local client.
	///
	/// In host scope the handle reads the host copy of that player.
	/// @param context The plugin context. It cannot be null.
	/// @param unit Receives the handle. It cannot be null.
	/// @retval Success unit has the handle of the local player.
	/// @retval InvalidArgument context or unit is null.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval NotFound The process has no local player, or the host has no copy of it.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the player or wrote unit.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::GetLocalPlayerFn getLocalPlayer;

	/// Calls callback one time for each player of the game, before it returns.
	///
	/// Host scope lists the players of the host game. Client scope lists the roster of the client, also a player
	/// whose unit is out of range: then PlayerHasUnit is not set and unit is InvalidUnitHandle.
	/// @param context The plugin context. It cannot be null.
	/// @param callback Receives each player. It cannot be null.
	/// @param userData A value that D2RLoader passes to callback unchanged. It can be null.
	/// @param count Receives the number of visited players. It can be null.
	/// @retval Success The list ended, also when callback returned Stop.
	/// @retval InvalidArgument context or callback is null.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault callback faulted or returned an unknown value, or D2RLoader caught a fault while it read a player or wrote count.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::ForEachPlayerFn forEachPlayer;

	/// Calls callback one time for each unit of the read copy that matches the query, before it returns.
	///
	/// A query with a radius searches only the rooms near the center. callback must not create or remove a unit.
	/// SkipPlayerHelpers uses the same state check as forEachPlayer on the host. On a client, forEachUnit checks
	/// local units only. It does not read the roster.
	/// @param context The plugin context. It cannot be null.
	/// @param query The filter. Set structSize to UnitQuerySize and flags to zero or SkipPlayerHelpers. It cannot be null.
	/// @param callback Receives each unit. It cannot be null.
	/// @param userData A value that D2RLoader passes to callback unchanged. It can be null.
	/// @param count Receives the number of visited units. It can be null.
	/// @retval Success The list ended, also when callback returned Stop.
	/// @retval InvalidArgument context, query, or callback is null, structSize is less than UnitQueryRequiredSize,
	/// or flags contains an unknown bit.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle query.owner or query.center belongs to a game session that ended.
	/// @retval NotFound query.owner or query.center is not in the read copy.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault callback faulted or returned an unknown value, or D2RLoader caught a fault while it read a unit or query, or wrote count.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::ForEachUnitFn forEachUnit;

	/// Copies the state of the current game: generation, role, difficulty, data bank, frame, and the host player counts.
	/// @param context The plugin context. It cannot be null.
	/// @param info Receives the copy. Set structSize to SessionInfoSize. It cannot be null.
	/// @retval Success info has the copy.
	/// @retval InvalidArgument context or info is null, or structSize is less than SessionInfoRequiredSize.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the game or info, or wrote info.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::GetSessionInfoFn getSessionInfo;

	/// Gives a random value from 0 to range minus 1 and advances the seed of the unit as a native roll does.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of a host unit.
	/// @param range The number of possible values. It cannot be zero.
	/// @param value Receives the value. It cannot be null.
	/// @retval Success value has the roll, and the seed of the unit advanced.
	/// @retval InvalidArgument context or value is null, unit is InvalidUnitHandle, or range is zero.
	/// @retval Unavailable No game session is active, or a pending change reserves this unit's seed. In the
	/// second case, value is zero and the seed did not advance.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval NotAuthoritative The call came from the UI thread. The seed did not change.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the host copy.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or wrote value.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.6.0
	Units::RollUnitRandomFn rollUnitRandom;

	/// Tests the MonType.txt type of a monster, including its parent types.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of a monster unit.
	/// @param type The MonType.txt row in the unit's table bank. Row zero never matches.
	/// @param matches Receives the result. It cannot be null.
	/// @retval Success matches has the result.
	/// @retval InvalidArgument context or matches is null, unit is InvalidUnitHandle, or type is outside the table.
	/// @retval Unavailable No game session or monster type table is available.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval Unsupported The unit is not a monster, or it has no monster class data.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or wrote matches.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Units::IsMonsterOfTypeFn isMonsterOfType;

	/// Calls the plugin once with the native host game and player before this function returns.
	///
	/// The pointers expire when the callback returns. This function never supplies a client copy.
	/// @param context The plugin context. It cannot be null.
	/// @param player A PlayerHandle that this plugin owns.
	/// @param callback The function to call. It cannot be null.
	/// @param userData A pointer for the callback. It can be null.
	/// @retval Success The callback returned normally.
	/// @retval InvalidArgument context or callback is null, or player is InvalidPlayerHandle.
	/// @retval OwnerMismatch Another plugin or an earlier load of this plugin owns the handle.
	/// @retval StaleHandle The handle is unknown, the session changed, or the player is gone.
	/// @retval NotFound The host player is hidden, belongs to another game, or no longer matches the handle.
	/// @retval Unsupported The unit is a player body or a shared stash helper.
	/// @retval Unavailable The host game or the player handle table is unavailable.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval CallbackFault D2RLoader caught a fault while resolving the player or running the callback.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Units::WithNativePlayerFn withNativePlayer;

	/// Looks up a unit on the calling side and calls the plugin once before returning. The callback gets the physical
	/// unit, never a private preview of a pending change.
	///
	/// An ordinary handle identifies a kind and ID in a session. A later lookup can find a replacement with the same
	/// ID. Use the native fields of SkillCall or MissileCall for the original arguments, including an unlinked missile.
	/// The pointers do not keep objects alive. Never store or transfer them. Use them before reentry or removal.
	/// @param context The plugin context. It cannot be null.
	/// @param unit A UnitHandle from the current session. It can come from another plugin.
	/// @param callback The synchronous visitor. It cannot be null.
	/// @param userData An optional pointer for the callback.
	/// @retval Success The callback returned normally.
	/// @retval InvalidArgument context or callback is null, or unit is invalid.
	/// @retval NotFound The physical unit is absent, hidden, ambiguous or inconsistent with an active call.
	/// @retval StaleHandle The session changed or a tracked handle is stale.
	/// @retval Unavailable No game is active on the calling side.
	/// @retval OwnerInactive The plugin is not active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault during lookup or in the callback.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Units::WithNativeUnitFn withNativeUnit;
};

inline constexpr uint32_t UnitServiceSize                       = static_cast<uint32_t>(sizeof(UnitService));
inline constexpr uint32_t UnitServiceRequiredSize               = 120;
inline constexpr uint32_t UnitServiceHandleFromIdentityFieldEnd = static_cast<uint32_t>(offsetof(UnitService, handleFromIdentity) + sizeof(Units::HandleFromIdentityFn));
inline constexpr uint32_t UnitServiceHandleFromPlayerFieldEnd   = static_cast<uint32_t>(offsetof(UnitService, handleFromPlayer) + sizeof(Units::HandleFromPlayerFn));
inline constexpr uint32_t UnitServiceHandleFromItemFieldEnd     = static_cast<uint32_t>(offsetof(UnitService, handleFromItem) + sizeof(Units::HandleFromItemFn));
inline constexpr uint32_t UnitServiceHandleFromNativeFieldEnd   = static_cast<uint32_t>(offsetof(UnitService, handleFromNative) + sizeof(Units::HandleFromNativeFn));
inline constexpr uint32_t UnitServiceToPlayerHandleFieldEnd     = static_cast<uint32_t>(offsetof(UnitService, toPlayerHandle) + sizeof(Units::ToPlayerHandleFn));
inline constexpr uint32_t UnitServiceToItemHandleFieldEnd       = static_cast<uint32_t>(offsetof(UnitService, toItemHandle) + sizeof(Units::ToItemHandleFn));
inline constexpr uint32_t UnitServiceGetUnitInfoFieldEnd        = static_cast<uint32_t>(offsetof(UnitService, getUnitInfo) + sizeof(Units::GetUnitInfoFn));
inline constexpr uint32_t UnitServiceGetPlayerInfoFieldEnd      = static_cast<uint32_t>(offsetof(UnitService, getPlayerInfo) + sizeof(Units::GetPlayerInfoFn));
inline constexpr uint32_t UnitServiceGetMonsterInfoFieldEnd     = static_cast<uint32_t>(offsetof(UnitService, getMonsterInfo) + sizeof(Units::GetMonsterInfoFn));
inline constexpr uint32_t UnitServiceGetLocalPlayerFieldEnd     = static_cast<uint32_t>(offsetof(UnitService, getLocalPlayer) + sizeof(Units::GetLocalPlayerFn));
inline constexpr uint32_t UnitServiceForEachPlayerFieldEnd      = static_cast<uint32_t>(offsetof(UnitService, forEachPlayer) + sizeof(Units::ForEachPlayerFn));
inline constexpr uint32_t UnitServiceForEachUnitFieldEnd        = static_cast<uint32_t>(offsetof(UnitService, forEachUnit) + sizeof(Units::ForEachUnitFn));
inline constexpr uint32_t UnitServiceGetSessionInfoFieldEnd     = static_cast<uint32_t>(offsetof(UnitService, getSessionInfo) + sizeof(Units::GetSessionInfoFn));
inline constexpr uint32_t UnitServiceRollUnitRandomFieldEnd     = static_cast<uint32_t>(offsetof(UnitService, rollUnitRandom) + sizeof(Units::RollUnitRandomFn));
inline constexpr uint32_t UnitServiceIsMonsterOfTypeFieldEnd    = static_cast<uint32_t>(offsetof(UnitService, isMonsterOfType) + sizeof(Units::IsMonsterOfTypeFn));
inline constexpr uint32_t UnitServiceWithNativePlayerFieldEnd   = static_cast<uint32_t>(offsetof(UnitService, withNativePlayer) + sizeof(Units::WithNativePlayerFn));
inline constexpr uint32_t UnitServiceWithNativeUnitFieldEnd     = static_cast<uint32_t>(offsetof(UnitService, withNativeUnit) + sizeof(Units::WithNativeUnitFn));

inline auto HasUnitServiceField(const UnitService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == UnitService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<UnitService> && std::is_trivially_copyable_v<UnitService>);
static_assert(offsetof(UnitService, handleFromIdentity) == 8);
static_assert(offsetof(UnitService, handleFromPlayer) == 16);
static_assert(offsetof(UnitService, handleFromItem) == 24);
static_assert(offsetof(UnitService, handleFromNative) == 32);
static_assert(offsetof(UnitService, toPlayerHandle) == 40);
static_assert(offsetof(UnitService, toItemHandle) == 48);
static_assert(offsetof(UnitService, getUnitInfo) == 56);
static_assert(offsetof(UnitService, getPlayerInfo) == 64);
static_assert(offsetof(UnitService, getMonsterInfo) == 72);
static_assert(offsetof(UnitService, getLocalPlayer) == 80);
static_assert(offsetof(UnitService, forEachPlayer) == 88);
static_assert(offsetof(UnitService, forEachUnit) == 96);
static_assert(offsetof(UnitService, getSessionInfo) == 104);
static_assert(offsetof(UnitService, rollUnitRandom) == 112);
static_assert(UnitServiceRollUnitRandomFieldEnd == 120);
static_assert(offsetof(UnitService, isMonsterOfType) == 120);
static_assert(offsetof(UnitService, withNativePlayer) == 128);
static_assert(UnitServiceWithNativePlayerFieldEnd == 136);
static_assert(offsetof(UnitService, withNativeUnit) == 136);
static_assert(UnitServiceWithNativeUnitFieldEnd == 144);
static_assert(sizeof(UnitService) == 144);

}
