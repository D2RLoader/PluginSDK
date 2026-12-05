#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Lifecycle {

using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidHandle = 0;

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unsupported     = 2,
	Unavailable     = 3,
	Conflict        = 4,
	NotFound        = 5,
	Busy            = 6,
	OwnerInactive   = 7,
	OwnerMismatch   = 8,
	StaleHandle     = 9,
	CallbackFault   = 10,
};

enum class GameplayEventKind : uint32_t {
	GameJoined         = 1,
	GameLeft           = 2,
	LocalPlayerReady   = 3,
	ActChanged         = 4,
	LevelChanged       = 5,
	PlayerResurrected  = 6,
	PlayerLevelChanged = 7,
	QuestCompleted     = 8,
	TownChanged        = 9,
};

// Values match D2R's native unit types. Invalid marks an identity that is not
// available, such as a death with no direct killer.
enum class UnitType : uint32_t {
	Player  = 0,
	Monster = 1,
	Object  = 2,
	Missile = 3,
	Item    = 4,
	Tile    = 5,
	Deleted = 6,
	Invalid = 0xFFFFFFFFU,
};

inline constexpr uint32_t InvalidUnitId = 0xFFFFFFFFU;

struct UnitIdentity {
	UnitType type;
	uint32_t id;
	uint32_t classId;
	uint32_t reserved;
};

// revision starts at 1 and changes after every completed data-table load. The
// event pointer is valid only until the listener returns.
struct DataTablesLoadedEvent {
	uint32_t structSize;
	uint32_t flags;
	uint64_t revision;
};

using DataTablesLoadedCallback = void(__cdecl*)(const PluginContext* context, const DataTablesLoadedEvent* event, void* userData) noexcept;

// Register during D2RLoaderLoadPlugin. Listeners run synchronously on the game
// thread in registration order, after stock tables, plugin tables, and loader
// post-processing finish. Keep the callback short. A plugin may register more
// than one listener, and D2RLoader removes them all on unload.
struct DataTablesLoadedListener {
	uint32_t                 structSize;
	uint32_t                 flags;
	DataTablesLoadedCallback callback;
	void*                    userData;
};

struct GameplayEvent {
	uint32_t          structSize;
	uint32_t          flags;
	GameplayEventKind kind;
	uint32_t          playerId;
	uint64_t          sessionGeneration;
	int32_t           previousValue;
	int32_t           currentValue;
	uint32_t          difficulty;
	uint32_t          questRecordId;
};

// Gameplay listeners run on the UI thread in registration order. ActChanged
// uses the zero-based act number in previousValue/currentValue. LevelChanged
// uses level ids. PlayerLevelChanged uses character levels. QuestCompleted is
// emitted when PrimaryGoalDone changes from zero to one; difficulty is 0 for
// Normal, 1 for Nightmare, or 2 for Hell, and questRecordId is the zero-based
// quest state row. Existing completions are baselined when the player becomes
// ready. Initial ActChanged/LevelChanged events use -1 as previousValue.
// TownChanged comes after the LevelChanged event that caused it. Its
// currentValue is 1 in an act town (level ids 1, 40, 75, 103, 109) and 0
// outside. The first TownChanged after LocalPlayerReady uses -1 as
// previousValue. A level change that does not enter or leave a town sends no
// TownChanged. A loader without this kind returns Unsupported when the
// listener registers. Fields not used by an event are zero. A new
// sessionGeneration also invalidates player and item handles from the old game.

using GameplayEventCallback = void(__cdecl*)(const PluginContext* context, const GameplayEvent* event, void* userData) noexcept;

struct GameplayEventListener {
	uint32_t              structSize;
	uint32_t              flags;
	GameplayEventKind     kind;
	uint32_t              reserved;
	GameplayEventCallback callback;
	void*                 userData;
};

// Register one listener for each wanted event during D2RLoaderLoadPlugin.
// D2RLoader removes them on plugin unload.

struct MonsterDeathEvent {
	uint32_t     structSize;
	uint32_t     flags;
	uint32_t     gameId;
	uint32_t     difficulty;
	int32_t      levelId;
	uint32_t     reserved;
	UnitIdentity monster;
	UnitIdentity killer;
};

using MonsterDeathCallback = void(__cdecl*)(const PluginContext* context, const MonsterDeathEvent* event, void* userData) noexcept;

struct MonsterDeathListener {
	uint32_t             structSize;
	uint32_t             flags;
	MonsterDeathCallback callback;
	void*                userData;
};

// Monster-death listeners run synchronously on the authoritative server thread
// after D2R processes the normal drop. They are observation-only and should
// return quickly. monster is always the dead monster. killer is D2R's direct
// killer and may be a player, monster, missile, or another unit type. Its type
// is Invalid and its ids are InvalidUnitId when no killer is available. levelId
// is -1 when the monster has no level. Event pointers are valid only until the
// listener returns.

struct CharacterCreatedEvent {
	uint32_t     structSize;
	uint32_t     flags;
	PlayerHandle player;
	uint32_t     playerId;
	uint32_t     classId;
	uint32_t     level;
	uint32_t     reserved;
};

using CharacterCreatedCallback = void(__cdecl*)(const PluginContext* context, const CharacterCreatedEvent* event, void* userData) noexcept;

struct CharacterCreatedListener {
	uint32_t                 structSize;
	uint32_t                 flags;
	CharacterCreatedCallback callback;
	void*                    userData;
};

// Character-created listeners run synchronously on the authoritative game
// thread when D2R sets up a new character. They run after D2R gives the
// charstats.txt start items and before the character's first save. A loaded
// character does not send this event. player belongs to the receiving plugin,
// and ItemService calls with it work during the callback. When ItemService
// calls or the InventoryService quantity and durability setters in the
// callback create or change items of this player, the client gets those items
// when the character joins, together with the charstats.txt start items, not
// at the call. The character has no room yet, so a create with a Ground
// destination returns Unavailable. classId is the
// zero-based PlayerClass row. level is the character level, at least 1. The
// event pointer is valid only until the listener returns.

inline constexpr uint32_t DataTablesLoadedEventSize            = static_cast<uint32_t>(sizeof(DataTablesLoadedEvent));
inline constexpr uint32_t DataTablesLoadedEventRequiredSize    = static_cast<uint32_t>(offsetof(DataTablesLoadedEvent, revision) + sizeof(uint64_t));
inline constexpr uint32_t DataTablesLoadedListenerSize         = static_cast<uint32_t>(sizeof(DataTablesLoadedListener));
inline constexpr uint32_t DataTablesLoadedListenerRequiredSize = static_cast<uint32_t>(offsetof(DataTablesLoadedListener, userData) + sizeof(void*));
inline constexpr uint32_t GameplayEventSize                    = static_cast<uint32_t>(sizeof(GameplayEvent));
inline constexpr uint32_t GameplayEventRequiredSize            = GameplayEventSize;
inline constexpr uint32_t GameplayEventListenerSize            = static_cast<uint32_t>(sizeof(GameplayEventListener));
inline constexpr uint32_t GameplayEventListenerRequiredSize    = GameplayEventListenerSize;
inline constexpr uint32_t MonsterDeathEventSize                = static_cast<uint32_t>(sizeof(MonsterDeathEvent));
inline constexpr uint32_t MonsterDeathEventRequiredSize        = MonsterDeathEventSize;
inline constexpr uint32_t MonsterDeathListenerSize             = static_cast<uint32_t>(sizeof(MonsterDeathListener));
inline constexpr uint32_t MonsterDeathListenerRequiredSize     = MonsterDeathListenerSize;
inline constexpr uint32_t CharacterCreatedEventSize            = static_cast<uint32_t>(sizeof(CharacterCreatedEvent));
inline constexpr uint32_t CharacterCreatedEventRequiredSize    = CharacterCreatedEventSize;
inline constexpr uint32_t CharacterCreatedListenerSize         = static_cast<uint32_t>(sizeof(CharacterCreatedListener));
inline constexpr uint32_t CharacterCreatedListenerRequiredSize = CharacterCreatedListenerSize;

inline auto HasDataTablesLoadedEventField(const DataTablesLoadedEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasDataTablesLoadedListenerField(const DataTablesLoadedListener* listener, uint32_t fieldEndOffset) noexcept -> bool {
	return listener != nullptr && listener->structSize >= fieldEndOffset;
}

inline auto HasGameplayEventField(const GameplayEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasGameplayEventListenerField(const GameplayEventListener* listener, uint32_t fieldEndOffset) noexcept -> bool {
	return listener != nullptr && listener->structSize >= fieldEndOffset;
}

inline auto HasMonsterDeathEventField(const MonsterDeathEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasMonsterDeathListenerField(const MonsterDeathListener* listener, uint32_t fieldEndOffset) noexcept -> bool {
	return listener != nullptr && listener->structSize >= fieldEndOffset;
}

inline auto HasCharacterCreatedEventField(const CharacterCreatedEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasCharacterCreatedListenerField(const CharacterCreatedListener* listener, uint32_t fieldEndOffset) noexcept -> bool {
	return listener != nullptr && listener->structSize >= fieldEndOffset;
}

using RegisterDataTablesLoadedListenerFn   = Result(__cdecl*)(const PluginContext* context, const DataTablesLoadedListener* listener, ListenerHandle* handle) noexcept;
using UnregisterDataTablesLoadedListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterGameplayEventListenerFn      = Result(__cdecl*)(const PluginContext* context, const GameplayEventListener* listener, ListenerHandle* handle) noexcept;
using UnregisterGameplayEventListenerFn    = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterMonsterDeathListenerFn       = Result(__cdecl*)(const PluginContext* context, const MonsterDeathListener* listener, ListenerHandle* handle) noexcept;
using UnregisterMonsterDeathListenerFn     = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterCharacterCreatedListenerFn   = Result(__cdecl*)(const PluginContext* context, const CharacterCreatedListener* listener, ListenerHandle* handle) noexcept;
using UnregisterCharacterCreatedListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

static_assert(sizeof(ListenerHandle) == sizeof(uint64_t));
static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(GameplayEventKind) == sizeof(uint32_t));
static_assert(sizeof(UnitType) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<DataTablesLoadedEvent>);
static_assert(std::is_trivially_copyable_v<DataTablesLoadedEvent>);
static_assert(std::is_standard_layout_v<DataTablesLoadedListener>);
static_assert(std::is_trivially_copyable_v<DataTablesLoadedListener>);
static_assert(std::is_standard_layout_v<GameplayEvent> && std::is_trivially_copyable_v<GameplayEvent>);
static_assert(std::is_standard_layout_v<GameplayEventListener> && std::is_trivially_copyable_v<GameplayEventListener>);
static_assert(std::is_standard_layout_v<UnitIdentity> && std::is_trivially_copyable_v<UnitIdentity>);
static_assert(std::is_standard_layout_v<MonsterDeathEvent> && std::is_trivially_copyable_v<MonsterDeathEvent>);
static_assert(std::is_standard_layout_v<MonsterDeathListener> && std::is_trivially_copyable_v<MonsterDeathListener>);
static_assert(offsetof(DataTablesLoadedEvent, structSize) == 0);
static_assert(offsetof(DataTablesLoadedEvent, flags) == 4);
static_assert(offsetof(DataTablesLoadedEvent, revision) == 8);
static_assert(DataTablesLoadedEventRequiredSize == 16);
static_assert(sizeof(DataTablesLoadedEvent) == 16);
static_assert(offsetof(DataTablesLoadedListener, structSize) == 0);
static_assert(offsetof(DataTablesLoadedListener, flags) == 4);
static_assert(offsetof(DataTablesLoadedListener, callback) == 8);
static_assert(offsetof(DataTablesLoadedListener, userData) == 16);
static_assert(DataTablesLoadedListenerRequiredSize == 24);
static_assert(sizeof(DataTablesLoadedListener) == 24);
static_assert(sizeof(GameplayEvent) == 40);
static_assert(sizeof(GameplayEventListener) == 32);
static_assert(sizeof(UnitIdentity) == 16);
static_assert(offsetof(MonsterDeathEvent, monster) == 24);
static_assert(offsetof(MonsterDeathEvent, killer) == 40);
static_assert(sizeof(MonsterDeathEvent) == 56);
static_assert(sizeof(MonsterDeathListener) == 24);
static_assert(std::is_standard_layout_v<CharacterCreatedEvent> && std::is_trivially_copyable_v<CharacterCreatedEvent>);
static_assert(std::is_standard_layout_v<CharacterCreatedListener> && std::is_trivially_copyable_v<CharacterCreatedListener>);
static_assert(offsetof(CharacterCreatedEvent, player) == 8);
static_assert(offsetof(CharacterCreatedEvent, playerId) == 16);
static_assert(offsetof(CharacterCreatedEvent, classId) == 20);
static_assert(offsetof(CharacterCreatedEvent, level) == 24);
static_assert(sizeof(CharacterCreatedEvent) == 32);
static_assert(sizeof(CharacterCreatedListener) == 24);

}

// The character-created functions are optional. Check them with
// HasLifecycleServiceField(service, LifecycleServiceCharacterCreatedFieldEnd).
struct LifecycleService {
	static constexpr ServiceId Id         = ServiceId::Lifecycle;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                        serviceSize;
	uint32_t                                        serviceVersion;
	/// Registers a listener for each completed data-table load, including reloads.
	///
	/// D2RLoader calls listeners in registration order on the thread that loads the tables, after it loads stock and
	/// plugin tables and finishes its processing. Keep the callback short. Check the state of each custom table you own.
	/// The revision starts at 1 and increases after each completed load.
	/// The event pointer is valid until the callback returns.
	/// You can register more than one listener. D2RLoader removes the listeners when the plugin unloads.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags is not zero.
	/// @retval Busy The plugin is already active. Register during D2RLoaderLoadPlugin.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize in bytes is below
	/// DataTablesLoadedListenerRequiredSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, such as when it read listener or wrote handle.
	/// @side shared
	/// @thread any
	/// @when load
	/// @since 0.2.0
	Lifecycle::RegisterDataTablesLoadedListenerFn   registerDataTablesLoadedListener;
	/// Removes a data-table load listener owned by the calling plugin.
	///
	/// The call waits for running callbacks to finish. A callback can remove its own listener without waiting.
	/// @param context The non-null plugin context.
	/// @param handle The handle returned by registerDataTablesLoadedListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a registered data-table load listener.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during removal.
	/// @retval CallbackFault A structured exception occurred during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Lifecycle::UnregisterDataTablesLoadedListenerFn unregisterDataTablesLoadedListener;
	/// Registers a listener for one kind of local gameplay event.
	///
	/// Events cover joining and leaving a game, local player readiness, changes to act, area, town status, and character
	/// level, quest completion, and resurrection.
	///
	/// D2RLoader calls listeners in registration order on the UI thread. The event pointer is valid until the callback
	/// returns. Register a listener for each kind you need. D2RLoader removes the listeners when the plugin unloads.
	///
	/// ActChanged uses zero-based act numbers. LevelChanged uses area IDs. Their initial previousValue is -1.
	/// LocalPlayerReady comes before those events. The first LevelChanged waits until the area is known.
	/// TownChanged follows the LevelChanged that caused it. Its currentValue is 1 in an act town and 0 outside.
	/// The first TownChanged after LocalPlayerReady has previousValue -1. Later area changes with the same town status
	/// do not send TownChanged. PlayerLevelChanged uses character levels.
	///
	/// QuestCompleted reports a change of PrimaryGoalDone from false to true, with the difficulty and zero-based quest
	/// state row. Existing completions do not send an event when the local player becomes ready.
	/// A new sessionGeneration makes player and item handles from the previous game invalid.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description, including the event kind. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero, or kind is not supported.
	/// @retval Busy The plugin is already active. Register during D2RLoaderLoadPlugin.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize in bytes is below
	/// GameplayEventListenerRequiredSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, such as when it read listener or wrote handle.
	/// @side client
	/// @thread any
	/// @when load
	/// @since 0.2.0
	Lifecycle::RegisterGameplayEventListenerFn      registerGameplayEventListener;
	/// Removes a gameplay listener owned by the calling plugin.
	///
	/// The call waits for running callbacks to finish. A callback can remove its own listener without waiting.
	/// @param context The non-null plugin context.
	/// @param handle The handle returned by registerGameplayEventListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a registered gameplay listener.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during removal.
	/// @retval CallbackFault A structured exception occurred during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Lifecycle::UnregisterGameplayEventListenerFn    unregisterGameplayEventListener;
	/// Registers a listener for monster deaths after D2R processes the normal drop.
	///
	/// D2RLoader calls the listener on the server thread. Use the callback only to observe the death and return quickly.
	/// The event contains copies of the game ID, level ID, monster identity, and direct killer identity. The killer can
	/// be a player, a monster, a missile, or another unit type. If there is no killer, its type is UnitType::Invalid and
	/// its ID and class ID are InvalidUnitId. levelId is -1 when no level is available.
	/// The event pointer is valid until the callback returns. D2RLoader removes the listener when the plugin unloads.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags is not zero.
	/// @retval Busy The plugin is already active. Register during D2RLoaderLoadPlugin.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize in bytes is below
	/// MonsterDeathListenerRequiredSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, such as when it read listener or wrote handle.
	/// @side server
	/// @thread any
	/// @when load
	/// @since 0.3.0
	Lifecycle::RegisterMonsterDeathListenerFn       registerMonsterDeathListener;
	/// Removes a monster-death listener owned by the calling plugin.
	///
	/// The call waits for running callbacks to finish. A callback can remove its own listener without waiting.
	/// @param context The non-null plugin context.
	/// @param handle The handle returned by registerMonsterDeathListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a registered monster-death listener.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during removal.
	/// @retval CallbackFault A structured exception occurred during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Lifecycle::UnregisterMonsterDeathListenerFn     unregisterMonsterDeathListener;
	/// Registers a listener for the creation of a new character. Loading an existing character does not send this event.
	///
	/// D2RLoader calls the listener on the server game thread after D2R gives the character its charstats.txt start items
	/// and before the first save. The event's player handle belongs to the receiving plugin. Use it with ItemService
	/// during the callback to give more start items. Item changes, including quantity and durability changes from
	/// InventoryService, reach the client when the character joins. The character has no room yet, so creating an item
	/// with a Ground destination returns Unavailable. The event pointer is valid until the callback returns.
	///
	/// Check support with HasLifecycleServiceField and LifecycleServiceCharacterCreatedFieldEnd before calling.
	/// D2RLoader removes the listener when the plugin unloads.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags is not zero.
	/// @retval Busy The plugin is already active. Register during D2RLoaderLoadPlugin.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize in bytes is below
	/// CharacterCreatedListenerRequiredSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, such as when it read listener or wrote handle.
	/// @side server
	/// @thread any
	/// @when load
	/// @since 0.4.0
	Lifecycle::RegisterCharacterCreatedListenerFn   registerCharacterCreatedListener;
	/// Removes a character-created listener owned by the calling plugin.
	///
	/// Check support with HasLifecycleServiceField and LifecycleServiceCharacterCreatedFieldEnd before calling.
	/// The call waits for running callbacks to finish. A callback can remove its own listener without waiting.
	/// @param context The non-null plugin context.
	/// @param handle The handle returned by registerCharacterCreatedListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a registered character-created listener.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during removal.
	/// @retval CallbackFault A structured exception occurred during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Lifecycle::UnregisterCharacterCreatedListenerFn unregisterCharacterCreatedListener;
};

inline constexpr uint32_t LifecycleServiceSize         = static_cast<uint32_t>(sizeof(LifecycleService));
inline constexpr uint32_t LifecycleServiceRequiredSize = static_cast<uint32_t>(offsetof(LifecycleService, unregisterMonsterDeathListener) + sizeof(Lifecycle::UnregisterMonsterDeathListenerFn));
inline constexpr uint32_t LifecycleServiceCharacterCreatedFieldEnd
	= static_cast<uint32_t>(offsetof(LifecycleService, unregisterCharacterCreatedListener) + sizeof(Lifecycle::UnregisterCharacterCreatedListenerFn));

inline auto HasLifecycleServiceField(const LifecycleService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == LifecycleService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<LifecycleService>);
static_assert(std::is_trivially_copyable_v<LifecycleService>);
static_assert(offsetof(LifecycleService, serviceSize) == 0);
static_assert(offsetof(LifecycleService, serviceVersion) == 4);
static_assert(offsetof(LifecycleService, registerDataTablesLoadedListener) == 8);
static_assert(offsetof(LifecycleService, unregisterDataTablesLoadedListener) == 16);
static_assert(offsetof(LifecycleService, registerGameplayEventListener) == 24);
static_assert(offsetof(LifecycleService, unregisterGameplayEventListener) == 32);
static_assert(offsetof(LifecycleService, registerMonsterDeathListener) == 40);
static_assert(offsetof(LifecycleService, unregisterMonsterDeathListener) == 48);
static_assert(offsetof(LifecycleService, registerCharacterCreatedListener) == 56);
static_assert(offsetof(LifecycleService, unregisterCharacterCreatedListener) == 64);
static_assert(LifecycleServiceRequiredSize == 56);
static_assert(LifecycleServiceCharacterCreatedFieldEnd == 72);
static_assert(sizeof(LifecycleService) == 72);

}
