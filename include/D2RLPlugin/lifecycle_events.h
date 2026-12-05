#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Lifecycle {

/// Identifies a listener that D2RLoader registered for the plugin. Use it with the matching unregister function.
/// InvalidHandle does not identify a listener.
/// @origin d2rloader
/// @since 0.2.0
using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidHandle = 0;

/// Reports the outcome of registering or removing a lifecycle listener.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader registered the listener and wrote its handle, or removed the listener.
	Success         = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument = 1,
	/// The listener requests an unsupported event kind or has nonzero flags or reserved fields.
	Unsupported     = 2,
	/// An internal exception prevented the operation.
	Unavailable     = 3,
	/// An operation conflict. The listener functions do not currently return this value.
	Conflict        = 4,
	/// No registration of the requested listener type matches the handle.
	NotFound        = 5,
	/// The plugin is already active. Register listeners during D2RLoaderLoadPlugin.
	Busy            = 6,
	/// D2RLoader could not obtain access to the plugin for this operation.
	OwnerInactive   = 7,
	/// The listener belongs to a different plugin.
	OwnerMismatch   = 8,
	/// A handle that is no longer valid. The listener functions do not currently return this value.
	StaleHandle     = 9,
	/// A structured exception occurred during the call, for example while reading a listener or writing its handle.
	CallbackFault   = 10,
};

/// Selects one of the local gameplay events that D2RLoader observes on the client.
/// @origin d2rloader
/// @since 0.2.0
enum class GameplayEventKind : uint32_t {
	/// D2RLoader observed a new client game session. The event does not include a player ID.
	GameJoined         = 1,
	/// The previous client game session ended. The event describes the session that ended.
	GameLeft           = 2,
	/// D2RLoader found the local player unit. D2RLoader reports the initial act after this event.
	LocalPlayerReady   = 3,
	/// Reports the initial act or a change in the local player's act.
	ActChanged         = 4,
	/// Reports the first known area or a change in the local player's area. The first event waits until the area is known.
	LevelChanged       = 5,
	/// The local player changed from Death or Dead to another animation mode.
	PlayerResurrected  = 6,
	/// The local player's character level changed. The first known character level does not send an event.
	PlayerLevelChanged = 7,
	/// A quest's PrimaryGoalDone flag changed from zero to one.
	/// D2RLoader records existing completions when the local player becomes ready or the quest data first becomes available.
	QuestCompleted     = 8,
	/// Reports the initial town status or a change in town status. It follows the LevelChanged that caused it.
	/// Later area changes with the same town status do not send this event.
	/// @since 0.4.0
	TownChanged        = 9,
};

/// Identifies the kind of unit in a unit identity. The unit values match D2R's native unit types.
/// @origin game
/// @since 0.3.0
enum class UnitType : uint32_t {
	/// A player character unit.
	Player  = 0,
	/// A monster unit.
	Monster = 1,
	/// A game object unit.
	Object  = 2,
	/// A missile unit, for example a projectile that directly caused a death.
	Missile = 3,
	/// An item unit.
	Item    = 4,
	/// A map tile unit.
	Tile    = 5,
	/// D2R's deleted unit type.
	Deleted = 6,
	/// D2RLoader uses this value when no unit identity is available, for example when a death has no direct killer.
	Invalid = 0xFFFFFFFFU,
};

inline constexpr uint32_t InvalidUnitId = 0xFFFFFFFFU;

/// Holds a copy of a unit's identity. D2RLoader fills it from the game unit without exposing a pointer to that unit.
/// @origin d2rloader
/// @since 0.3.0
struct UnitIdentity {
	/// The native unit type, or UnitType::Invalid if no unit is available.
	UnitType type;
	/// The native unit ID, or InvalidUnitId if no unit is available.
	uint32_t id;
	/// The native class ID for this unit type, or InvalidUnitId if no unit is available.
	uint32_t classId;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t reserved;
};

/// Reports a completed data-table load. D2RLoader fills this structure for the listener.
/// The event pointer is valid only until the listener returns.
/// @origin d2rloader
/// @since 0.2.0
struct DataTablesLoadedEvent {
	/// The size in bytes. D2RLoader sets it to DataTablesLoadedEventSize.
	uint32_t structSize;
	/// Load event flags. D2RLoader sets this field to zero.
	uint32_t flags;
	/// The load revision. It starts at 1 and increases after each completed data-table load.
	uint64_t revision;
};

/// Receives notice that D2RLoader finished loading and processing the data tables.
///
/// D2RLoader calls the listener inline on the thread that loads the tables, including during startup.
/// That thread owns the loaded tables.
/// @param context The context of the plugin that registered the data-table listener.
/// @param event The completed load and its revision. The event pointer is valid only during the call.
/// @param userData The pointer supplied in DataTablesLoadedListener. It may be null.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.2.0
using DataTablesLoadedCallback = void(__cdecl*)(const PluginContext* context, const DataTablesLoadedEvent* event, void* userData) noexcept;

/// Describes a listener for completed data-table loads. The plugin fills it and registers it during D2RLoaderLoadPlugin.
///
/// D2RLoader calls listeners in registration order on the thread that loads the tables. It calls them inline after it
/// loads stock and plugin tables and finishes processing those tables. Keep each callback short.
/// A plugin can register more than one listener. D2RLoader removes them all when the plugin unloads.
/// @origin d2rloader
/// @since 0.2.0
struct DataTablesLoadedListener {
	/// The size in bytes. Set it to DataTablesLoadedListenerSize. It must be at least DataTablesLoadedListenerRequiredSize.
	uint32_t                 structSize;
	/// Listener flags. Set this field to zero for a data-table notification.
	uint32_t                 flags;
	/// The function to call after a completed data-table load. It cannot be null.
	DataTablesLoadedCallback callback;
	/// The plugin pointer to pass to the data-table callback. It may be null.
	void*                    userData;
};

/// Holds one local gameplay notification. D2RLoader fills this structure for the listener.
///
/// The event pointer is valid only until the listener returns. See kind for the meaning of its values.
/// @origin d2rloader
/// @since 0.2.0
struct GameplayEvent {
	/// The size in bytes. D2RLoader sets it to GameplayEventSize.
	uint32_t          structSize;
	/// Gameplay event flags. D2RLoader sets this field to zero.
	uint32_t          flags;
	/// The kind of event that occurred. It also determines which fields have a value for that event.
	GameplayEventKind kind;
	/// The native local player unit ID. GameLeft gives the last observed player ID, if available.
	/// GameJoined, or GameLeft without an available player ID, uses InvalidUnitId.
	uint32_t          playerId;
	/// Identifies the session described by the event. GameLeft carries the generation of the old session.
	/// A new generation makes player and item handles from the old session invalid.
	uint64_t          sessionGeneration;
	/// The prior zero-based act number, area level ID, character level, or town status, according to kind.
	/// The first ActChanged, LevelChanged, and TownChanged for the player use -1. Other kinds that do not use it give zero.
	int32_t           previousValue;
	/// The new zero-based act number for ActChanged, native area level ID for LevelChanged, or level for PlayerLevelChanged.
	/// TownChanged uses 1 for a town and 0 outside. Stock town level IDs are 1, 40, 75, 103, and 109.
	/// D2RLoader also recognizes registered towns. Kinds that do not use this field give zero.
	int32_t           currentValue;
	/// For QuestCompleted, the quest difficulty: 0 for Normal, 1 for Nightmare, or 2 for Hell. Other kinds give zero.
	uint32_t          difficulty;
	/// The zero-based quest state row for QuestCompleted. Other kinds give zero.
	uint32_t          questRecordId;
};


/// Receives a gameplay event of the kind the plugin registered. D2RLoader calls listeners in registration order.
/// @param context The context of the plugin that registered the gameplay listener.
/// @param event The gameplay event. It is valid only during the call.
/// @param userData The pointer supplied in GameplayEventListener. It may be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.2.0
using GameplayEventCallback = void(__cdecl*)(const PluginContext* context, const GameplayEvent* event, void* userData) noexcept;

/// Describes one gameplay listener. Register one structure per event kind during D2RLoaderLoadPlugin.
/// D2RLoader removes the listeners when the plugin unloads.
/// @origin d2rloader
/// @since 0.2.0
struct GameplayEventListener {
	/// The size in bytes. Set it to GameplayEventListenerSize. It must be at least GameplayEventListenerRequiredSize.
	uint32_t              structSize;
	/// Gameplay listener flags. Registration rejects nonzero values.
	uint32_t              flags;
	/// The event kind to receive. Registration returns Unsupported for an unknown kind, such as TownChanged on older versions.
	GameplayEventKind     kind;
	/// Reserved for future use. Registration requires zero.
	uint32_t              reserved;
	/// The function to call for the selected gameplay event. It cannot be null.
	GameplayEventCallback callback;
	/// The plugin pointer to pass with each matching gameplay event. It may be null.
	void*                 userData;
};


/// Holds a snapshot of the monster death. D2RLoader fills it before processing the drop and delivers it after the drop.
/// The event pointer is valid only until the listener returns.
/// @origin d2rloader
/// @since 0.3.0
struct MonsterDeathEvent {
	/// The size in bytes. D2RLoader sets it to MonsterDeathEventSize.
	uint32_t     structSize;
	/// Death event flags. D2RLoader sets this field to zero.
	uint32_t     flags;
	/// The native ID of the game in which the monster died.
	uint32_t     gameId;
	/// The native difficulty of that game: 0 for Normal, 1 for Nightmare, or 2 for Hell.
	uint32_t     difficulty;
	/// The native area level ID of the monster, or -1 if no level is available.
	int32_t      levelId;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t     reserved;
	/// The identity of the dead monster. Its type is always UnitType::Monster.
	UnitIdentity monster;
	/// The identity of D2R's direct killer. It can be a player, monster, missile, or another unit type.
	/// If no killer is available, its type is UnitType::Invalid and its unit and class IDs are InvalidUnitId.
	UnitIdentity killer;
};

/// Observes a monster death after D2R processes the normal drop.
/// D2RLoader calls the listener inline on the authoritative server thread. Use it only to observe the death.
/// Return quickly.
/// @param context The context of the plugin that registered the monster-death listener.
/// @param event The death event. It is valid only during the call.
/// @param userData The pointer supplied in MonsterDeathListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.3.0
using MonsterDeathCallback = void(__cdecl*)(const PluginContext* context, const MonsterDeathEvent* event, void* userData) noexcept;

/// Describes a monster-death listener. The plugin fills it and registers it during D2RLoaderLoadPlugin.
/// D2RLoader removes the listener when the plugin unloads.
/// @origin d2rloader
/// @since 0.3.0
struct MonsterDeathListener {
	/// The size in bytes. Set it to MonsterDeathListenerSize. It must be at least MonsterDeathListenerRequiredSize.
	uint32_t             structSize;
	/// Monster-death listener flags. Set this field to zero before registration.
	uint32_t             flags;
	/// The function to call after D2R processes a monster's normal drop. It cannot be null.
	MonsterDeathCallback callback;
	/// The plugin pointer to pass with each monster-death event. It may be null.
	void*                userData;
};


/// Reports the creation of a new character. D2RLoader fills this structure for the listener.
/// The event pointer is valid only until the listener returns.
/// @origin d2rloader
/// @since 0.4.0
struct CharacterCreatedEvent {
	/// The size in bytes. D2RLoader sets it to CharacterCreatedEventSize.
	uint32_t     structSize;
	/// Character creation event flags. D2RLoader sets this field to zero.
	uint32_t     flags;
	/// The new character's handle for the receiving plugin. Use it with ItemService during the callback.
	PlayerHandle player;
	/// The native unit ID of the new character.
	uint32_t     playerId;
	/// The new character's zero-based PlayerClass row.
	uint32_t     classId;
	/// The new character's level. D2RLoader reports at least 1.
	uint32_t     level;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t     reserved;
};

/// Receives a new character during server setup. D2RLoader does not send this event for a loaded character.
///
/// D2RLoader calls the listener inline after D2R gives the charstats.txt start items and before the first save.
/// ItemService changes and InventoryService quantity and durability changes reach the client when the character joins,
/// together with the charstats.txt start items. The character has no room yet. Creating an item with a Ground
/// destination returns Unavailable.
/// @param context The context of the plugin that registered the character-created listener.
/// @param event The new character and its player handle for this plugin. The event pointer is valid only during the call.
/// @param userData The pointer supplied in CharacterCreatedListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using CharacterCreatedCallback = void(__cdecl*)(const PluginContext* context, const CharacterCreatedEvent* event, void* userData) noexcept;

/// Describes a listener for new characters. The plugin fills it and registers it during D2RLoaderLoadPlugin.
/// D2RLoader removes the listener when the plugin unloads.
/// @origin d2rloader
/// @since 0.4.0
struct CharacterCreatedListener {
	/// The size in bytes. Set it to CharacterCreatedListenerSize. It must be at least CharacterCreatedListenerRequiredSize.
	uint32_t                 structSize;
	/// Character-created listener flags. Use zero for registration.
	uint32_t                 flags;
	/// The function to call during new character setup. It cannot be null.
	CharacterCreatedCallback callback;
	/// The plugin pointer to pass to the new character callback. It may be null.
	void*                    userData;
};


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
